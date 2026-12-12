#include "common/types.h"
#include "game/battle_dispatch_descriptor.h"
#include "game/battle_position_lookup.h"
#include "game/battle_predicates.h"
#include "game/battle_record_flag.h"
#include "game/battle_roster_record.h"
#include "game/battle_roster_types.h"
#include "game/character_equipment_preview.h"
#include "game/class_comparison.h"
#include "game/equipment_data.h"
#include "game/loader_scene.h"

typedef struct BattleObj {
    u8 unk00[0x18];
    s32 unk18;
    u8 unk1C[0x28];
    s32 unk44;
} BattleObj;

typedef struct {
    u8 cls;
    u8 to;
    u8 str;
    u8 vit;
    u8 kind;
} ClassChange22;

typedef struct BattleUnit {
    struct BattleObj *obj;
    u8 unk04[0x1C];
    u16 hp;
    u16 maxHp;
    u16 str;
    u16 vit;
    u8 unk28[6];
    u16 dex;
    u8 unk30;
    u8 unk31[2];
    u8 unk33;
    u8 unk34[2];
    u16 items[4];
    u8 unk3E;
    u8 unk3F;
    u32 flags;
    u8 unk44[4];
    s32 unk48;
    s32 cls;
    s32 unk50;
    s32 lane;
    s32 unk58;
    u8 unk5C[0xC];
    s32 target;
    s32 actsUsed;
    s32 actsMax;
    u8 unk74[4];
    u8 actionKind;
    u8 unk79[3];
    s32 attack;
    s32 unk80;
    u8 unk84[0x10];
    s32 unk94;
    u8 unk98[0x60];
} BattleUnit;

typedef struct FormationOffset {
    int column;
    int row;
} FormationOffset;

typedef struct FormationSearch {
    int column;
    int row;
    BattleRosterRecord *pattern9_actors[10];
    BattleRosterRecord *pattern10_actors[10];
} FormationSearch;

typedef struct BattleActionEntry {
    u8 prefix[2];
    u8 header[8];
    u8 tail[6];
} BattleActionEntry;

typedef struct ResolutionRecord {
    u8 bytes[5];
} ResolutionRecord;

typedef int (*Comparator)(const void *, const void *);

extern ClassChange22 D_801F6A78[5];
extern u8 D_801936E0;
extern const FormationOffset D_801F6A94[];
extern const FormationOffset D_801F6ABC[];
extern const FormationOffset D_801F6ADC[];
extern const u8 D_801F6B24[];
extern const u8 D_801F6B2C[];
extern const u8 D_801F6B34[];
extern const u8 D_801F6B3C[];
extern const u8 D_801F6B40[];
extern const u8 D_801F6B4C[];
extern const unsigned char *D_801F6B80[];
extern const unsigned char *D_801F6BCC[];
extern BattleActionEntry g_battle_action_table[];

int rand(void);
u16 D_801C8FB8(void *record);
s32 D_8016F580(s32 equipment_id);
u8 D_8016F598(s32 equipment_id);
s32 D_801CD19C(s32 a, s32 cls, s32 flag);
s32 D_801C8B84(BattleRosterRecord *u);
unsigned int D_8016DF88(int, int);
unsigned int D_8016DFDC(int, int);
unsigned int D_8016E030(int, int);
unsigned int D_8016E084(int, int);
s32 D_801C8AEC(void);
s32 D_801C8AFC(void);
int D_8016B6FC(int);
void *battle_roster_lookup_actor(unsigned int actor_index);
int battle_roster_find_actor_index(void *actor);
unsigned int func_00022e60(void);
void func_00023780(void *destination, unsigned int size);
int D_801BDFBC(u8 action);
int D_801BE0C0(int action_value);
int D_801C8F24(void *actor);
int D_801C8ED4(int action_value);
int D_801C8BC0(u8 actor_index, u8 target_index);
int D_801CA038(void *actor, int cap);
int D_801CA384(void *actor);
BattleRosterRecord *battle_select_highest_threat_candidate(BattleRosterRecord *actor, BattleRosterRecord **candidates, int count, u8 mode);
int battle_compute_dexterity_attack_power(BattleRosterRecord *actor, BattleRosterRecord *target);
int battle_compute_magic_attack_power(BattleRosterRecord *actor, BattleRosterRecord *target);
void func_002101DC(void *base, int count, int size, Comparator compare);
int func_001F0F5C(const void *left, const void *right);
u8 func_00201538(int id);
int func_00210820(u8 *keys, int count);
int func_00210730(u8 *keys, int count);
int func_0021079C(u8 *keys, int count, u8 *mode);
s32 D_801C8B08(BattleUnit *actor);

int func_00239B74(const void *left, const void *right);
int func_00239B84(const void *left, const void *right);

/* Roll a chance based on the difference between the two actors' luck. */
int battle_actor_roll_luck_advantage(BattleRosterRecord *source, BattleRosterRecord *target)
{
    int chance = (source->luck - target->luck) / 2 + 5;
    if (chance > 0) {
        return rand() % 100 < chance;
    }
    return 0;
}

s32 func_00237890(void *source, void *target)
{
    u8 infliction_mask;
    u8 protection_mask;
    u16 equipment_id = D_801C8FB8(source);
    infliction_mask = 0;
    protection_mask = 0;
    if (equipment_id != 0) {
        infliction_mask = D_8016F580((u16)equipment_id);
    }
    if (((BattleRosterRecord *)target)->equipment_slot_0 != 0) {
        protection_mask = D_8016F598(((BattleRosterRecord *)target)->equipment_slot_0);
    }
    if (((BattleRosterRecord *)target)->equipment_slot_1 != 0) {
        protection_mask |= D_8016F598(((BattleRosterRecord *)target)->equipment_slot_1);
    }
    if (((BattleRosterRecord *)target)->equipment_slot_2 != 0) {
        protection_mask |= D_8016F598(((BattleRosterRecord *)target)->equipment_slot_2);
    }
    if (((BattleRosterRecord *)target)->equipment_slot_3 != 0) {
        protection_mask |= D_8016F598(((BattleRosterRecord *)target)->equipment_slot_3);
    }
    if (D_801CD19C(((BattleRosterRecord *)target)->primary_class_id.word, ((BattleRosterRecord *)target)->secondary_class_id.word, 4)) {
        protection_mask |= 2;
    }
    if (D_801CD19C(((BattleRosterRecord *)target)->primary_class_id.word, ((BattleRosterRecord *)target)->secondary_class_id.word, 8)) {
        protection_mask |= 4;
    }
    if (D_801CD19C(((BattleRosterRecord *)target)->primary_class_id.word, ((BattleRosterRecord *)target)->secondary_class_id.word, 2)) {
        protection_mask |= 8;
    }
    if (D_801CD19C(((BattleRosterRecord *)target)->primary_class_id.word, ((BattleRosterRecord *)target)->secondary_class_id.word, 0x10)) {
        protection_mask |= 0x20;
    }
    infliction_mask &= ~protection_mask;
    return infliction_mask;
}

s32 func_002379AC(s32 effect, void *record)
{
    u8 protection_mask = 0;
    s32 result;
    if (((BattleRosterRecord *)record)->equipment_slot_0 != 0) {
        protection_mask = D_8016F598(((BattleRosterRecord *)record)->equipment_slot_0);
    }
    if (((BattleRosterRecord *)record)->equipment_slot_1 != 0) {
        protection_mask |= D_8016F598(((BattleRosterRecord *)record)->equipment_slot_1);
    }
    if (((BattleRosterRecord *)record)->equipment_slot_2 != 0) {
        protection_mask |= D_8016F598(((BattleRosterRecord *)record)->equipment_slot_2);
    }
    if (((BattleRosterRecord *)record)->equipment_slot_3 != 0) {
        protection_mask |= D_8016F598(((BattleRosterRecord *)record)->equipment_slot_3);
    }
    if (D_801CD19C(((BattleRosterRecord *)record)->primary_class_id.word, ((BattleRosterRecord *)record)->secondary_class_id.word, 4)) {
        protection_mask |= 2;
    }
    if (D_801CD19C(((BattleRosterRecord *)record)->primary_class_id.word, ((BattleRosterRecord *)record)->secondary_class_id.word, 8)) {
        protection_mask |= 4;
    }
    if (D_801CD19C(((BattleRosterRecord *)record)->primary_class_id.word, ((BattleRosterRecord *)record)->secondary_class_id.word, 2)) {
        protection_mask |= 8;
    }
    if (D_801CD19C(((BattleRosterRecord *)record)->primary_class_id.word, ((BattleRosterRecord *)record)->secondary_class_id.word, 0x10)) {
        protection_mask |= 0x20;
    }
    switch ((u32)effect) {
        case 4:
            result = protection_mask & 2;
            break;
        case 3:
            result = protection_mask & 8;
            break;
        case 8:
            result = protection_mask & 4;
            break;
        case 10:
            result = protection_mask & 0x20;
            break;
        default:
            return 1;
    }
    if (result != 0) {
        result = 0;
    } else {
        result = 1;
    }
    return result;
}

s32 battle_find_triggered_class_change(BattleRosterRecord *actor, s32 kind)
{
    u32 change;
    u16 equipment[4];
    u16 slot;
    u16 inventory_index;
    if (D_801C8AEC() != 0) {
        return 0;
    }
    if (D_801C8AFC() != 0) {
        return 0;
    }
    if (D_801936E0 != 0) {
        return 0;
    }
    for (change = 0; change < 5; change++) {
        if (D_801F6A78[change].cls != actor->secondary_class_id.word) {
            continue;
        }
        if (D_801F6A78[change].kind != kind) {
            continue;
        }
        if (D_801F6A78[change].str > actor->strength) {
            continue;
        }
        if (D_801F6A78[change].vit > actor->vitality) {
            continue;
        }
        if (D_801C8B84(actor)) {
            equipment[0] = (u16)D_8016DF88(D_801F6A78[change].to, D_801F6A78[change].to);
            equipment[1] = (u16)D_8016DFDC(D_801F6A78[change].to, D_801F6A78[change].to);
            equipment[2] = (u16)D_8016E030(D_801F6A78[change].to, D_801F6A78[change].to);
            equipment[3] = (u16)D_8016E084(D_801F6A78[change].to, D_801F6A78[change].to);
            for (slot = 0; slot < 4; slot++) {
                if (equipment[slot] == 0) {
                    continue;
                }
                inventory_index = (u16)D_8016B6FC((u16)(equipment[slot]));
                if (inventory_index >= EQUIPMENT_INVENTORY_CHECK_LIMIT) {
                    return 0;
                }
                if (equipment[slot] == (u16)D_8016DF88((u8)(actor->secondary_class_id.word), (u8)(actor->secondary_class_id.word))) {
                    continue;
                }
                if (equipment[slot] == (u16)D_8016DFDC((u8)(actor->secondary_class_id.word), (u8)(actor->secondary_class_id.word))) {
                    continue;
                }
                if (equipment[slot] == (u16)D_8016E030((u8)(actor->secondary_class_id.word), (u8)(actor->secondary_class_id.word))) {
                    continue;
                }
                if (equipment[slot] == (u16)D_8016E084((u8)(actor->secondary_class_id.word), (u8)(actor->secondary_class_id.word))) {
                    continue;
                }
                if (equipment[slot] == actor->equipment_slot_0 || equipment[slot] == actor->equipment_slot_1 || equipment[slot] == actor->equipment_slot_2 ||
                    equipment[slot] == actor->equipment_slot_3) {
                    continue;
                }
                if (g_equipment_inventory[inventory_index].total_count <= g_equipment_inventory[inventory_index].equipped_count) {
                    return 0;
                }
            }
        }
        return D_801F6A78[change].to;
    }
    return 0;
}

void battle_target_to_formation_pos(s32 actor_index, s32 *out_formation_column, s32 *out_formation_row)
{
    if (actor_index < 20) {
        BattleRosterRecord *actor = battle_roster_lookup_actor(actor_index);
        *out_formation_column = actor->formation_column;
        *out_formation_row = actor->formation_row;
    } else if (actor_index < 47) {
        actor_index -= 20;
        *out_formation_column = actor_index % 3;
        *out_formation_row = actor_index / 3;
    } else if (actor_index < 87) {
        actor_index -= 47;
        *out_formation_column = actor_index % 4;
        *out_formation_row = actor_index / 4;
    } else {
        *out_formation_column = -1;
        *out_formation_row = -1;
    }
}

u8 *func_00237E18(u8 *p, s32 i)
{
  s32 new_var;
  return (u8 *) ((i * 3) + (new_var = (s32) (p + 0x14)));
}

static inline void resolve_small_grid_position(int target, FormationSearch *search)
{
    if (target < 20) {
        BattleRosterRecord *actor = battle_roster_lookup_actor(target);
        int column = actor->formation_column;
        int row = actor->formation_row;
        search->column = column;
        search->row = row;
    } else {
        search->column = (target - 20) % 3;
        search->row = (target - 20) / 3;
    }
}

static inline void resolve_large_grid_position(int target, FormationSearch *search)
{
    if (target < 20) {
        BattleRosterRecord *actor = battle_roster_lookup_actor(target);
        int column = actor->formation_column;
        int row = actor->formation_row;
        search->column = column;
        search->row = row;
    } else if (target < 87) {
        search->column = (target - 47) % 4;
        search->row = (target - 47) / 4;
    } else {
        search->column = -1;
        search->row = -1;
    }
}

static inline void append_target(BattleDispatchDescriptor *packet, int actor_id, u8 weight_byte)
{
    packet->ids[packet->count] = actor_id;
    packet->bytes[packet->count] = weight_byte;
    packet->halfwords[packet->count] = 0;
    packet->count++;
}

void battle_expand_target_pattern(BattleDispatchDescriptor *packet, int pattern, int target)
{
    FormationSearch search;
    BattleRosterRecord *actor;
    unsigned int i;

    if (target < 0) {
        return;
    }

    if (target < 20) {
        int column;
        int row;
        actor = battle_roster_lookup_actor(target);
        column = actor->formation_column;
        row = actor->formation_row;
        search.column = column;
        search.row = row;
    } else if (target < 47) {
        resolve_small_grid_position(target, &search);
    } else {
        resolve_large_grid_position(target, &search);
    }

    switch (pattern) {
    case 1:
        actor = battle_roster_find_actor_at_position(search.column, search.row);
        if (!battle_actor_is_absent_or_has_flag_0(actor)) {
            packet->ids[packet->count] = battle_roster_find_actor_index(actor);
        } else {
            packet->ids[packet->count] = target;
        }
        packet->bytes[packet->count] = 0;
        packet->halfwords[packet->count] = 0;
        packet->count++;
        break;
    case 2:
        for (i = 0; i < 5; i++) {
            actor = battle_roster_find_actor_at_position(
                search.column + D_801F6A94[i].column,
                search.row + D_801F6A94[i].row);
            if (!battle_actor_is_absent_or_has_flag_0(actor)) {
                append_target(packet, battle_roster_find_actor_index(actor), D_801F6B24[i]);
            }
        }
        break;
    case 3:
        for (i = 0; i < 5; i++) {
            actor = battle_roster_find_actor_at_position(
                search.column + D_801F6A94[i].column,
                search.row + D_801F6A94[i].row);
            if (!battle_actor_is_absent_or_has_flag_0(actor)) {
                append_target(packet, battle_roster_find_actor_index(actor), D_801F6B2C[i]);
            }
        }
        break;
    case 5:
        for (i = 0; i < 9; i++) {
            actor = battle_roster_find_actor_at_position(
                search.column + D_801F6ADC[i].column,
                search.row + D_801F6ADC[i].row);
            if (!battle_actor_is_absent_or_has_flag_0(actor)) {
                append_target(packet, battle_roster_find_actor_index(actor), D_801F6B40[i]);
            }
        }
        break;
    case 6:
        for (i = 0; i < 9; i++) {
            actor = battle_roster_find_actor_at_position(
                search.column + D_801F6ADC[i].column,
                search.row + D_801F6ADC[i].row);
            if (!battle_actor_is_absent_or_has_flag_0(actor)) {
                append_target(packet, battle_roster_find_actor_index(actor), D_801F6B4C[i]);
            }
        }
        break;
    case 11:
        for (i = 0; i < 9; i++) {
            actor = battle_roster_find_actor_at_position(
                search.column + D_801F6ADC[i].column,
                search.row + D_801F6ADC[i].row);
            if (!battle_actor_is_absent_or_has_flag_0(actor)) {
                append_target(packet, battle_roster_find_actor_index(actor), 0);
            }
        }
        break;
    case 8:
        actor = battle_roster_find_actor_at_position(search.column, search.row);
        if (!battle_actor_is_absent_or_has_flag_0(actor)) {
            packet->ids[packet->count] = battle_roster_find_actor_index(actor);
        } else {
            packet->ids[packet->count] = target;
        }
        packet->bytes[packet->count] = 6;
        packet->halfwords[packet->count] = 0;
        packet->count++;
        break;
    case 9: {
        int candidate_count = 0;
        int draw;
        int total_weight;

        for (i = 0; i < 9; i++) {
            actor = battle_roster_find_actor_at_position(
                search.column + D_801F6ADC[i].column,
                search.row + D_801F6ADC[i].row);
            if (!battle_actor_is_absent_or_has_flag_0(actor)) {
                search.pattern9_actors[candidate_count++] = actor;
            }
        }
        total_weight = (candidate_count - 1) * 15 + 40;
        for (draw = 0; draw < 6; draw++) {
            int roll = (int)func_00022e60() % total_weight;

            if (roll < 40) {
                actor = search.pattern9_actors[0];
            } else {
                actor = search.pattern9_actors[1 + (roll - 40) / 15];
            }
            append_target(packet, battle_roster_find_actor_index(actor), 0);
        }
        break;
    }
    case 10: {
        int candidate_count = 0;
        int draw;
        int total_weight;

        for (i = 0; i < 9; i++) {
            actor = battle_roster_find_actor_at_position(
                search.column + D_801F6ADC[i].column,
                search.row + D_801F6ADC[i].row);
            if (!battle_actor_is_absent_or_has_flag_0(actor)) {
                search.pattern10_actors[candidate_count++] = actor;
            }
        }
        total_weight = (candidate_count - 1) * 15 + 40;
        for (draw = 0; draw < 6; draw++) {
            int roll = (int)func_00022e60() % total_weight;

            if (roll < 40) {
                actor = search.pattern10_actors[0];
            } else {
                actor = search.pattern10_actors[1 + (roll - 40) / 15];
            }
            append_target(packet, battle_roster_find_actor_index(actor), 0);
        }
        break;
    }
    case 4:
    case 7:
        if (target < 47) {
            for (i = 0; i < 5; i++) {
                actor = battle_roster_find_actor_at_position(
                    search.column + D_801F6A94[i].column,
                    search.row + D_801F6A94[i].row);
                if (!battle_actor_is_absent_or_has_flag_0(actor)) {
                    append_target(packet, battle_roster_find_actor_index(actor), D_801F6B34[i]);
                }
            }
        } else {
            for (i = 0; i < 4; i++) {
                actor = battle_roster_find_actor_at_position(
                    search.column + D_801F6ABC[i].column,
                    search.row + D_801F6ABC[i].row);
                if (!battle_actor_is_absent_or_has_flag_0(actor)) {
                    append_target(packet, battle_roster_find_actor_index(actor), D_801F6B3C[i]);
                }
            }
        }
        break;
    }
}

static s32 battle_actor_has_clear_front_lane(BattleRosterRecord *actor)
{
    if (battle_actor_is_side_zero(actor)) {
        if (actor->formation_row == 6) {
            return 1;
        }
        if (actor->formation_row == 7) {
            return battle_actor_is_absent_or_has_flag_0(battle_roster_find_actor_at_position(actor->formation_column, 6)) != 0;
        }
        if (actor->formation_row == 8) {
            if (!battle_actor_is_absent_or_has_flag_0(battle_roster_find_actor_at_position(actor->formation_column, 7))) {
                return 0;
            }
            return battle_actor_is_absent_or_has_flag_0(battle_roster_find_actor_at_position(actor->formation_column, 6)) != 0;
        }
    } else {
        if (actor->formation_row == 2) {
            return 1;
        }
        if (actor->formation_row == 1) {
            return battle_actor_is_absent_or_has_flag_0(battle_roster_find_actor_at_position(actor->formation_column, 2)) != 0;
        }
        if (actor->formation_row == 0) {
            if (!battle_actor_is_absent_or_has_flag_0(battle_roster_find_actor_at_position(actor->formation_column, 1))) {
                return 0;
            }
            return battle_actor_is_absent_or_has_flag_0(battle_roster_find_actor_at_position(actor->formation_column, 2)) != 0;
        }
    }
    return 1;
}

static inline void formation_position(int target, int *column, int *row)
{
    if (target < 20) {
        BattleRosterRecord *actor = battle_roster_lookup_actor(target);
        int actor_column = actor->formation_column;
        int actor_row = actor->formation_row;
        *column = actor_column;
        *row = actor_row;
    } else if (target < 47) {
        target -= 20;
        *column = target % 3;
        *row = target / 3;
    } else if (target < 87) {
        target -= 47;
        *column = target % 4;
        *row = target / 4;
    } else {
        *column = -1;
        *row = -1;
    }
}

static inline int formation_target(BattleRosterRecord *actor)
{
    int row_offset = actor->formation_row * 3;
    int column_base = actor->formation_column + 20;
    return row_offset + column_base;
}

#define ELIGIBLE_ACTOR(a) ((a) && !battle_actor_is_absent_or_has_flag_0(a) && !battle_actor_has_flag_12(a))

int battle_choose_best_pattern_target(int target, int pattern_value, int side, int action_value)
{
    unsigned char pattern = pattern_value;
    unsigned char action = action_value;
    BattleRosterRecord *actor;
    const unsigned char *candidates;
    int position, column, row;
    int cross_weight, square_weight;
    unsigned int best_score;
    int i;
    int best_target;

    if (target < 0)
        return -1;
    actor = battle_roster_lookup_actor(target);
    if ((unsigned char)(pattern - 1) < 2 || pattern == 3 ||
        (unsigned char)(pattern - 8) < 2 || pattern == 10)
        return formation_target(actor);
    if ((unsigned char)(pattern - 5) < 2 || pattern == 11 || pattern == 12)
        return side ? 24 : 42;

    position = formation_target(actor);
    cross_weight = 1;
    square_weight = action != 0x3A;
    if (position < 38) {
        int index = position - 20;
        candidates = D_801F6B80[index];
    } else {
        int index = position - 38;
        candidates = D_801F6BCC[index];
    }
    best_score = 0;
    best_target = -1;
    for (i = 0; candidates[i] != 0xFF; i++) {
        unsigned int score = 0;
        if (candidates[i] < 47) {
            formation_position(candidates[i], &column, &row);
            actor = battle_roster_find_actor_at_position(column, row);
            if (ELIGIBLE_ACTOR(actor))
                score += cross_weight * 4;
            actor = battle_roster_find_actor_at_position(column - 1, row);
            if (ELIGIBLE_ACTOR(actor))
                score += cross_weight * 2;
            actor = battle_roster_find_actor_at_position(column + 1, row);
            if (ELIGIBLE_ACTOR(actor))
                score += cross_weight * 2;
            actor = battle_roster_find_actor_at_position(column, row - 1);
            if (ELIGIBLE_ACTOR(actor))
                score += cross_weight * 2;
            actor = battle_roster_find_actor_at_position(column, row + 1);
            if (ELIGIBLE_ACTOR(actor))
                score += cross_weight * 2;
            if (best_score < score) {
                best_score = score;
                best_target = candidates[i];
            }
        } else {
            formation_position(candidates[i], &column, &row);
            actor = battle_roster_find_actor_at_position(column, row);
            if (ELIGIBLE_ACTOR(actor))
                score += square_weight * 3;
            actor = battle_roster_find_actor_at_position(column - 1, row);
            if (ELIGIBLE_ACTOR(actor))
                score += square_weight * 3;
            actor = battle_roster_find_actor_at_position(column, row - 1);
            if (ELIGIBLE_ACTOR(actor))
                score += square_weight * 3;
            actor = battle_roster_find_actor_at_position(column - 1, row - 1);
            if (ELIGIBLE_ACTOR(actor))
                score += square_weight * 3;
            if (best_score < score) {
                best_score = score;
                best_target = candidates[i];
            }
        }
    }
    return best_target;
}

#define ACTOR_TARGET_INDEX(actor) (*(int *)(actor)->target_actor_index_bytes)

static inline BattleRosterRecord *choose_priority_target(BattleRosterRecord *actor,
                                                         BattleRosterRecord **candidates,
                                                         int count, u8 mode)
{
    int i;
    BattleRosterRecord **cursor;

    switch ((unsigned int)D_801CA384(actor)) {
    case 0:
    case 1:
    case 3:
        return battle_select_highest_threat_candidate(actor, candidates, count, mode);
    found_priority:
        return *cursor;
    case 2:
        for (i = 0; i < count; i++) {
            cursor = &candidates[i];
            if (battle_actor_has_flag_9(*cursor)) {
                goto found_priority;
            }
        }
        return battle_select_highest_threat_candidate(actor, candidates, count, mode);
    }
    return 0;
}

static inline void select_standard_target(BattleRosterRecord *actor, BattleDispatchDescriptor *packet)
{
    BattleRosterRecord *candidates[6];
    u8 mode = packet->header[1];
    BattleRosterRecord *chosen;

    if (mode == 8 || mode == 10 || mode == 4) {
        u8 selected_mode = packet->header[1];
        int count = func_002337E4(candidates, (!battle_actor_is_side_zero(actor)) << 3, actor->formation_column);
        if (count != 0) {
            chosen = choose_priority_target(actor, candidates, count, selected_mode);
            goto assign_target;
        } else {
            ACTOR_TARGET_INDEX(actor) = -1;
        }
    } else {
        int count = func_002337E4(candidates, (!battle_actor_is_side_zero(actor)) << 3, actor->formation_column);
        if (count != 0) {
            chosen = func_00233D0C(actor, candidates, count);
        assign_target:
            ACTOR_TARGET_INDEX(actor) = battle_roster_find_actor_index(chosen);
        } else {
            ACTOR_TARGET_INDEX(actor) = -1;
        }
    }
}

void battle_build_action_target_packet(BattleDispatchDescriptor *packet, u8 action, BattleRosterRecord *actor)
{
    u8 action_value;
    u8 pattern;

    func_00023780(packet, sizeof(*packet));
    packet->header[0] = g_battle_action_table[action].header[0];
    packet->header[1] = g_battle_action_table[action].header[1];
    packet->header[2] = g_battle_action_table[action].header[2];
    packet->header[3] = g_battle_action_table[action].header[3];
    packet->header[4] = g_battle_action_table[action].header[4];
    packet->header[5] = g_battle_action_table[action].header[5];
    packet->header[6] = g_battle_action_table[action].header[6];
    packet->header[7] = g_battle_action_table[action].header[7];
    ACTOR_TARGET_INDEX(actor) = -1;
    if (packet->header[0] == 0) {
        return;
    }

    action_value = D_801BDFBC(action);
    if ((u8)attack_get_category(action) == 3) {
        pattern = D_801BE0C0(action_value);
    } else {
        switch (packet->header[0]) {
        case 2:
            pattern = 6;
            break;
        case 3:
            pattern = 2;
            break;
        case 4:
            pattern = 12;
            break;
        case 5:
            pattern = 10;
            break;
        case 6:
            pattern = 5;
            break;
        case 1:
        case 7:
        case 8:
        case 9:
        case 10:
        default:
            pattern = 1;
            break;
        }
    }
    packet->header[8] = pattern;

    if (pattern == 14) {
        int i;

        for (i = 0; i < 20; i++) {
            BattleRosterRecord *candidate = battle_roster_lookup_actor(i);
            if (!battle_actor_is_absent_or_has_flag_0(candidate) &&
                battle_actor_is_side_zero(actor) == battle_actor_is_side_zero(candidate)) {
                ACTOR_TARGET_INDEX(actor) = i;
                packet->count = 1;
                packet->ids[0] = i;
                ((u8 *)packet->values)[0] = 0;
                return;
            }
        }
        return;
    }

    if (pattern == 12) {
        int i;

        for (i = 0; i < 20; i++) {
            BattleRosterRecord *candidate = battle_roster_lookup_actor(i);
            if (battle_actor_is_absent_or_has_flag_0(candidate) ||
                battle_actor_is_side_zero(actor) == battle_actor_is_side_zero(candidate)) {
                continue;
            }
            if (actor->formation_column == candidate->formation_column && !battle_actor_has_clear_front_lane(candidate)) {
                continue;
            }
            packet->ids[packet->count] = i;
            if (D_801C8F24(candidate)) {
                packet->halfwords[packet->count] = 1;
            } else {
                packet->halfwords[packet->count] = 2;
            }
            packet->count++;
        }
        return;
    }

    if (D_801C8ED4(action_value)) {
        int actor_index = battle_roster_find_actor_index(actor);
        int best_score = -1;
        int best_index = -1;
        int i;

        for (i = 0; i < 20; i++) {
            BattleRosterRecord *candidate = battle_roster_lookup_actor(i);
            int score;

            if (!candidate || battle_actor_is_absent_or_has_flag_0(candidate) ||
                battle_actor_has_flag_12(candidate) || D_801C8BC0(actor_index, i) ||
                battle_actor_secondary_class_is_45_to_48(candidate)) {
                continue;
            }
            score = D_801CA038(candidate, 999);
            score = score * 100 / (candidate->hp + score);
            if (best_score == score) {
                best_score -= rand() & 1;
            }
            if (best_score < score) {
                best_score = score;
                best_index = i;
            }
        }
        ACTOR_TARGET_INDEX(actor) = best_index;
        ACTOR_TARGET_INDEX(actor) = battle_choose_best_pattern_target(
            ACTOR_TARGET_INDEX(actor), pattern, !battle_actor_is_side_zero(actor), action_value);
    } else if ((u8)(pattern - 5) < 2) {
        ACTOR_TARGET_INDEX(actor) = battle_actor_is_side_zero(actor) ? 24 : 42;
    } else {
        select_standard_target(actor, packet);
        ACTOR_TARGET_INDEX(actor) = battle_choose_best_pattern_target(
            ACTOR_TARGET_INDEX(actor), pattern, battle_actor_is_side_zero(actor), action_value);
    }

    battle_expand_target_pattern(packet, pattern, ACTOR_TARGET_INDEX(actor));
}

static inline void collect_attack_powers(BattleRosterRecord *first, BattleRosterRecord *second,
                                         BattleRosterRecord *third, BattleRosterRecord *target,
                                         int *power0, int *power1, int *power2)
{
    int highest;
    int middle;
    int lowest;
    int swap;

    if ((u32)(first->action_kind - 4) < 2) {
        highest = first != (void *)0 ? battle_compute_dexterity_attack_power(first, target) : 0;
        middle = second != (void *)0 ? battle_compute_dexterity_attack_power(second, target) : 0;
        lowest = third != (void *)0 ? battle_compute_dexterity_attack_power(third, target) : 0;
    } else {
        highest = first != (void *)0 ? battle_compute_magic_attack_power(first, target) : 0;
        middle = second != (void *)0 ? battle_compute_magic_attack_power(second, target) : 0;
        lowest = third != (void *)0 ? battle_compute_magic_attack_power(third, target) : 0;
    }

    if (highest < middle) {
        swap = highest;
        highest = middle;
        middle = swap;
        if (middle < lowest) {
            swap = middle;
            middle = lowest;
            lowest = swap;
            /* Retail binary omits braces here, executing the final swap unconditionally. */
            if (highest < middle) {
                swap = highest;
            }
            highest = middle;
            middle = swap;
        }
    } else if (middle < lowest) {
        swap = middle;
        middle = lowest;
        lowest = swap;
        /* Retail binary omits braces here, executing the final swap unconditionally. */
        if (highest < middle) {
            swap = highest;
        }
        highest = middle;
        middle = swap;
    }

    *power0 = highest;
    *power1 = middle;
    *power2 = lowest;
}

static inline int compute_combined_attack_amount(BattleRosterRecord *actor, BattleRosterRecord *target,
                                                 int base_power, int flags)
{
    return battle_compute_attack_amount(actor, target, (float)base_power, 0, 0, flags);
}

void battle_evaluate_combined_attack_amounts(BattleDispatchDescriptor *descriptor, BattleRosterRecord *first,
                                             BattleRosterRecord *second, BattleRosterRecord *third)
{
    int average;
    int target_index;
    int flags = 0;

    if (first != (void *)0) {
        average = func_002361EC(first);
        if (second != (void *)0) {
            average += func_002361EC(second);
            if (third != (void *)0) {
                average += func_002361EC(third);
                average /= 3;
            } else {
                average /= 2;
            }
        }
    } else {
        average = 0;
    }

    if (descriptor->header[1] == 2) {
        flags |= 1;
    }

    for (target_index = 0; target_index < descriptor->count; target_index++) {
        BattleRosterRecord *target;
        int power[3];
        int amount;
        int modifier;

        if (descriptor->ids[target_index] >= 20) {
            continue;
        }
        target = battle_roster_lookup_actor(descriptor->ids[target_index]);
        collect_attack_powers(first, second, third, target, &power[0], &power[1], &power[2]);

        amount = 0;
        switch (descriptor->bytes[target_index]) {
        case 0:
            amount = compute_combined_attack_amount(first, target, power[0], flags);
            break;
        case 1:
            amount = compute_combined_attack_amount(first, target, power[0] / 2, flags);
            break;
        case 2:
            amount = compute_combined_attack_amount(first, target, power[0] + power[1] / 2, flags);
            break;
        case 3:
            amount = compute_combined_attack_amount(first, target, (power[0] + power[1] + power[2]) / 2, flags);
            break;
        case 4:
            amount = compute_combined_attack_amount(first, target, power[0] + power[1], flags);
            break;
        case 5:
            amount = compute_combined_attack_amount(first, target, power[0] + power[1] + power[2] / 2, flags);
            break;
        case 6:
            amount = compute_combined_attack_amount(first, target, power[0] + power[1] + power[2], flags);
            break;
        case 7:
            amount = compute_combined_attack_amount(first, target, (power[0] + power[1]) / 2, flags);
            break;
        case 8:
            amount = compute_combined_attack_amount(first, target, (power[0] + power[1]) / 4, flags);
            break;
        case 9:
            amount = compute_combined_attack_amount(first, target, power[0], flags) / 2;
            break;
        }

        modifier = 0;
        switch (descriptor->halfwords[target_index]) {
        case 0:
            modifier = average;
            break;
        case 1:
            modifier = 0;
            break;
        case 2:
            modifier = 100;
            break;
        }

        descriptor->values[target_index] = amount;
        descriptor->halfwords[target_index] = modifier;
    }
}

/* Each mask routine takes a three-byte key buffer and its active count. */
static inline u8 *gather_eligible(ResolutionRecord *eligible, u8 *keys)
{
    keys[0] = eligible[0].bytes[2];
    keys[1] = eligible[1].bytes[2];
    keys[2] = eligible[2].bytes[2];
    return keys;
}

static inline u8 *gather_selected(ResolutionRecord *selected, u8 *keys)
{
    keys[0] = selected[0].bytes[1];
    keys[1] = selected[1].bytes[1];
    keys[2] = selected[2].bytes[1];
    return keys;
}

u8 func_002397D4(ResolutionRecord *records, u32 count, u8 *out_mode)
{
    ResolutionRecord eligible[3], selected[3];
    u8 keys[3], mode;
    u32 index, stage_count;
    u8 kept, mask, result, second_mask;

    for (index = 0; index < count; index++) {
        records[index].bytes[1] = func_0025FD00(records[index].bytes[0]);
        records[index].bytes[2] = func_00201538(records[index].bytes[0]);
        records[index].bytes[3] = 0;
        records[index].bytes[4] = index;
    }
    stage_count = 0;
    for (index = 0; index < count; index++) {
        u8 kind = records[index].bytes[2];
        if (((kind == 1) | (kind == 3)) || kind == 5) {
            eligible[stage_count++] = records[index];
        }
    }
    if (stage_count < 2) {
        return 0xFF;
    }
    func_002101DC(eligible, stage_count, sizeof(ResolutionRecord), func_00239B84);
    mask = func_00210820(gather_eligible(eligible, keys), stage_count);
    kept = 0;
    func_00023780(selected, sizeof(selected));
    for (index = 0; index < stage_count; index++) {
        if ((mask >> index) & 1) {
            selected[kept++] = eligible[index];
        }
    }
    if (kept < 2) {
        return 0xFF;
    }
    stage_count = kept;
    func_002101DC(selected, kept, sizeof(ResolutionRecord), func_00239B74);
    second_mask = func_00210730(gather_selected(selected, keys), stage_count);
    kept = 0;
    for (index = 0; index < stage_count; index++, second_mask >>= 1) {
        if (second_mask & 1) {
            keys[kept++] = selected[index].bytes[0];
            records[selected[index].bytes[4]].bytes[3] = 1;
        }
    }
    if (kept < 2) {
        return 0xFF;
    }
    func_002101DC(keys, kept, 1, func_001F0F5C);
    result = func_0021079C(keys, kept, &mode);
    if (out_mode) {
        *out_mode = mode;
    }
    return result;
}

s32 func_00239AA4(BattleUnit *actor, u32 flags)
{
    s32 r = 0;
    s32 k = D_801C8B08(actor);
    if (flags & 0x8000) {
        return 0;
    }
    if (battle_actor_is_side_zero(actor) && (flags & 0x400)) {
        r = 1;
    }
    if (battle_actor_is_side_one(actor) && !(flags & 0x400)) {
        r = 1;
    }
    if (k == 0) {
        r = 0;
    }
    if (r) {
        if (k == 0xFF) {
            if (!battle_actor_has_flag_9(actor)) {
                r = 0;
            }
        } else if (!D_8016FF5C(actor->unk48, k)) {
            r = 0;
        }
    }
    return r;
}

int func_00239B74(const void *left, const void *right)
{
    const unsigned char *a = left;
    const unsigned char *b = right;

    return a[1] - b[1];
}

int func_00239B84(const void *left, const void *right)
{
    const unsigned char *a = left;
    const unsigned char *b = right;

    return a[2] - b[2];
}
