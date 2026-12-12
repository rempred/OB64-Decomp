#include "common/types.h"
#include "game/army_records.h"
#include "game/battle_clash.h"
#include "game/battle_predicates.h"
#include "game/battle_record_flag.h"
#include "game/battle_roster_record.h"
#include "game/battle_roster_types.h"
#include "game/battle_scene.h"
#include "game/character_display_records.h"
#include "game/class_field_lookups.h"
#include "game/equipment_data.h"

typedef float f32;

typedef struct BattleObj {
    u8 unk00[0x18];
    s32 unk18;
    u8 unk1C[0x28];
    s32 unk44;
} BattleObj;

typedef struct {
    u8 unk00[0x11];
    u8 cls;
    u8 baseCls;
    u8 level;
    u8 gender;
    u16 maxHp;
    u16 hp;
    u8 element;
    u8 alignment;
    u16 str;
    u16 vit;
    u16 intl;
    u16 men;
    u16 agi;
    u16 dex;
    u8 luck;
    u16 items[4];
    u8 fatigue;
    u8 status;
} Character;

typedef struct {
    Character c;
    u8 unk34[4];
} PlayerChar;

typedef struct BattleChild {
    u8 unknown00[0x18];
    s32 resource_18;
    u8 unknown1C[0x28];
    s32 resource_44;
} BattleChild;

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

typedef struct {
    unsigned char mode;
    unsigned char unk1[3];
    unsigned char flags;
} BattleMode;

extern s8 D_801F69D0[11][2];
extern s8 D_801F69E8[11][2];
extern s8 D_801F6A00[];
extern s8 D_801F6A04[7][2];
extern const double D_801F6CD0;
extern PlayerChar D_80193BC0_copy[];
extern Character D_80195560_copy[];
extern signed char g_battle_element_affinity_table[][5];
extern const double D_801F6D10;
extern const double D_801F6D18;
extern s8 g_battle_attack_row_modifiers[][3];
extern BattleMode D_801976D9;
extern unsigned char D_801976E9;
extern signed char D_801F6A44[][7];
extern s8 g_battle_terrain_movement_modifiers[7][27];
extern const double D_801F6D90;
extern const double D_801F6D98;
extern const double D_801F6DD8;
extern const double D_801F6DE0;
extern u8 D_801976DD;

s32 D_801C8B68(BattleRosterRecord *u);
s32 D_801C8AEC(void);
s32 D_801C8AFC(void);
s32 D_801C8C74(BattleRosterRecord *u);
s32 D_801C8E30(BattleRosterRecord *u);
s32 D_801C8E9C(BattleRosterRecord *u);
BattleRosterRecord *D_801C8FE8(s32 i);
u16 D_801C8FB8(void *u);
s32 D_8016F5E0(s32 a);
s32 D_8016FB50(u16 a, u16 b, u16 c, u16 d);
u8 *battle_get_active_side_legion_desc(int side);
int func_0020D444(int hp, int max_hp);
u8 *D_801E14C0(s32 side);
s32 func_0002CBCC(void);
s32 D_801C8C3C(void *u);
void *D_801CA2E0(unsigned int lane, s32 row);
s32 rand(void);
s32 battle_compute_physical_attack_power(BattleRosterRecord *a, BattleRosterRecord *b);
s32 battle_compute_dexterity_attack_power(BattleRosterRecord *a, BattleRosterRecord *b);
s32 battle_compute_magic_attack_power(BattleRosterRecord *a, BattleRosterRecord *b);
int battle_roster_find_actor_index(void *actor);
s32 D_801C8BC0(u8 a, u8 b);
void *battle_roster_lookup_actor(unsigned int index);
s32 D_801CA038(void *record, s32 amount);
u8 D_801C9FA4(s32 a);
s32 battle_actor_has_flag_10(void *actor_record);
s32 D_801BE138(s32 a, s32 new_secondary_class_id, s32 c, s32 d);
void D_801E15E0(u8 *actor_record, s32 new_secondary_class_id);
s32 func_0022257C(void *resource, s32 command, s32 *out);
void func_0021D25C(s32, s32, void *, s32, s32);
void func_0021D230(s32, s32, void *, s32);
u8 battle_formation_row_to_rank(s32);
s32 func_002015C8(s32, s32, s32, s32);
void func_002248B0(u8 *, s32);
s32 D_801C8AC0(s32 center_position);
f32 vec3_distance(f32 *center_position, f32 *actor_position);
s32 D_8016E458(s32 formation_group);
int D_801C8D84(BattleRosterRecord *actor);
s32 D_8016F580(s32 id);
u8 D_8016F598(s32 id);
s32 D_801C8B84(BattleRosterRecord *u);
BattleRosterRecord *D_801C9380(void);
BattleRosterRecord *D_801C92F8(void);
unsigned short battle_actor_find_weapon(void *);

s32 battle_compute_alignment_delta(BattleRosterRecord *a, BattleRosterRecord *b) {
    s32 da;
    s32 dl;
    u32 i;
    u32 j;
    s32 v;
    if ((a == ((void *)0)) | (b == ((void *)0))) {
        return 0;
    }
    if (D_801C8AEC() != 0 || D_801C8AFC() != 0 || (u32)(a->primary_class_id.word - 0x51) < 3 || D_801C8B68(a) != 0 ||
        D_801C8C74(a) != 0 || D_801C8C74(b) != 0) {
        return 0;
    }
    if (g_battle_side0_source.squad_index >= 30) {
        return 0;
    }
    da = a->alignment - b->alignment;
    for (i = 0; i < 11; i++) {
        if (da >= D_801F69D0[i][0]) {
            da = D_801F69D0[i][1];
            break;
        }
    }
    dl = a->level - b->level;
    for (j = 0; j < 11; j++) {
        if (dl <= D_801F69E8[j][0]) {
            dl = D_801F69E8[j][1];
            break;
        }
    }
    da += dl + D_801F6A00[(*(s32 *)((u8 *)(g_battle_scene_context) + (0x1C0)))];
    if (da > 5) {
        da = 5;
    }
    if (da < -5) {
        da = -5;
    }
    v = a->alignment + da;
    if (v < 0) {
        v = 0;
    }
    if (v > 100) {
        v = 100;
    }
    return v - a->alignment;
}

void battle_adjust_side_zero_alignments(void) {
    BattleRosterRecord *u;
    s32 n;
    s32 sum;
    s32 i;
    u32 k;
    s32 v;
    s32 d;
    if (D_801C8AEC() == 0 && D_801C8AFC() == 0) {
        n = 0;
        if (g_battle_side0_source.squad_index < 30) {
            sum = 0;
            for (i = 0; i < 20; i++) {
                u = D_801C8FE8(i);
                if (u != ((void *)0) && D_801C8B68(u) == 0 && D_801C8C74(u) == 0) {
                    n++;
                    sum += u->alignment;
                }
            }
            if (n != 0) {
                sum /= n;
                for (i = 0; i < 20; i++) {
                    u = D_801C8FE8(i);
                    if (D_801C8E30(u) == 0 && D_801C8B68(u) == 0 && D_801C8C74(u) == 0 &&
                        D_801C8E9C(u) == 0) {
                        d = sum - u->alignment;
                        for (k = 0; k < 7; k++) {
                            if (d >= D_801F6A04[k][0]) {
                                v = D_801F6A04[k][1] + u->alignment;
                                if (v < 0) {
                                    v = 0;
                                }
                                if (v > 100) {
                                    v = 100;
                                }
                                u->alignment = v;
                                break;
                            }
                        }
                    }
                }
            }
        }
    }
}

int func_00233568(void *record) {
    BattleRosterRecord *u = record;
    s32 r;
    s32 k;
    r = (u16)D_8016FB50(u->equipment_slot_0, u->equipment_slot_1, u->equipment_slot_2, u->equipment_slot_3);
    if (r == 0) {
        r = D_801C8FB8(u);
        if (r == 0) {
            goto none;
        }
    }
    k = D_8016F5E0((u16)r);
    if ((u8)k == 8) {
    none:
        k = u->element;
    }
    return (u8)k;
}

int battle_count_legion_support_soldiers(int side)
{
    BattleSideSource *source;
    BattleSoldierPool *pool;
    LegionRecord *support;
    u8 *member;
    u8 *end;
    int total;

    if (side == 0) {
        source = &g_battle_side0_source;
        pool = &g_player_soldier_pool;
    } else {
        source = &g_battle_side1_source;
        pool = &g_scenario_soldier_pool;
    }

    support = (LegionRecord *)battle_get_active_side_legion_desc(side);
    if (support && support->squads[0] != source->squad_index &&
        __builtin_fabs((double)source->distance) < D_801F6CD0) {
        total = 0;
        member = D_801971F2[support->squads[0]].members;
        end = member + 5;
        do {
            int index = *member;
            /* Zero is an empty slot. Soldier IDs begin at 100. */
            if (index == 0) {
                continue;
            }
            if (index < 100) {
                continue;
            }
            index -= 100;
            if (pool->hp[index] && !(pool->status_flags[index] & 4)) {
                total += func_0020D444(pool->hp[index], pool->max_hp);
            }
        } while (++member < end);
        return total;
    }
    return 0;
}

/* Compare the first members' intelligence, favoring the side with a record when only one exists. */
s32 battle_choose_legion_support_first_side(void) {
    u8 *first_source = D_801E14C0(0);
    u8 *second_source = D_801E14C0(1);
    if (first_source != ((void *)0) && second_source == ((void *)0)) {
        return 0;
    }
    if (first_source == ((void *)0) && second_source != ((void *)0)) {
        return 1;
    }
    return D_80193BC0_copy[g_squad_records[first_source[2]].members[0]].c.intl < D_80195560_copy[g_squad_records[second_source[2]].members[0]].intl;
}

s32 func_002337E4(BattleRosterRecord **out, s32 start, s32 lane) {
    BattleRosterRecord **p;
    BattleRosterRecord *c;
    BattleRosterRecord *r;
    BattleRosterRecord *l;
    s32 n;
    s32 row;
    s32 far;
    n = 0;
    l = ((void *)0);
    r = ((void *)0);
    c = ((void *)0);
    row = start;
    p = out;
    for (;;) {
        if (c == ((void *)0)) {
            c = D_801CA2E0(lane, row);
            if (D_801C8E30(c) || D_801C8C3C(c)) {
                c = ((void *)0);
            }
            if (c != ((void *)0)) {
                *p++ = c;
                n++;
            }
        }
        if (r == ((void *)0) && l == ((void *)0)) {
            r = D_801CA2E0(lane + 1, row);
            l = D_801CA2E0(lane - 1, row);
            if (D_801C8E30(r) || D_801C8C3C(r)) {
                r = ((void *)0);
            }
            if (D_801C8E30(l) || D_801C8C3C(l)) {
                l = ((void *)0);
            }
            if (r != ((void *)0) && l != ((void *)0)) {
                if (func_0002CBCC() & 1) {
                    *p++ = r;
                    *p++ = l;
                } else {
                    *p++ = l;
                    *p++ = r;
                }
                n += 2;
            } else if (r != ((void *)0)) {
                *p++ = r;
                n++;
            } else if (l != ((void *)0)) {
                *p++ = l;
                n++;
            }
        } else if (r == ((void *)0)) {
            r = D_801CA2E0(lane + 1, row);
            if (D_801C8E30(r) || D_801C8C3C(r)) {
                r = ((void *)0);
            }
            if (r != ((void *)0)) {
                *p++ = r;
                n++;
            }
        } else if (l == ((void *)0)) {
            l = D_801CA2E0(lane - 1, row);
            if (D_801C8E30(l) || D_801C8C3C(l)) {
                l = ((void *)0);
            }
            if (l != ((void *)0)) {
                *p++ = l;
                n++;
            }
        }
        if (c != ((void *)0) && r != ((void *)0) && l != ((void *)0)) {
            break;
        }
        if (start == 0) {
            if (++row >= 3) {
                break;
            }
        } else if (start == 2) {
            if (--row < 0) {
                break;
            }
        } else if (start == 6) {
            if (++row >= 9) {
                break;
            }
        } else if (--row < 6) {
            break;
        }
    }
    if (n == 0 && lane != 1) {
        far = lane == 0 ? 2 : 0;
        row = start;
        for (;;) {
            c = D_801CA2E0(far, row);
            if (D_801C8E30(c) || D_801C8C3C(c)) {
                c = ((void *)0);
            }
            if (c != ((void *)0)) {
                out[n] = c;
                n++;
                break;
            }
            if (start == 0) {
                if (++row >= 3) {
                    break;
                }
            } else if (start == 2) {
                if (--row < 0) {
                    break;
                }
            } else if (start == 6) {
                if (++row >= 9) {
                    break;
                }
            } else if (--row < 6) {
                break;
            }
        }
    }
    return n;
}

BattleRosterRecord *battle_select_highest_threat_candidate(BattleRosterRecord *self, BattleRosterRecord **candidates, s32 candidate_count, u8 mode) {
    s32 best_score = -9999;
    s32 best_index = -1;
    s32 candidate_index;
    s32 score;
    for (candidate_index = 0; candidate_index < candidate_count; candidate_index++) {
        score = battle_compute_physical_attack_power(candidates[candidate_index], ((void *)0)) + battle_compute_magic_attack_power(candidates[candidate_index], ((void *)0)) +
            battle_compute_dexterity_attack_power(candidates[candidate_index], ((void *)0));
        score *= candidates[candidate_index]->action_limit - candidates[candidate_index]->actions_used;
        score++;
        if (mode != 0 && battle_actor_has_flag_1(candidates[candidate_index])) {
            score = 0;
        } else if (mode == 8 && battle_actor_has_flag_3(candidates[candidate_index])) {
            score = 0;
        } else if (mode == 10 && battle_actor_has_flag_4(candidates[candidate_index])) {
            score = 0;
        } else if (mode == 4 && battle_actor_has_flag_2(candidates[candidate_index])) {
            score = 0;
        }
        if (score == best_score) {
            best_score = score - (rand() & 1);
        }
        if (best_score < score) {
            best_score = score;
            best_index = candidate_index;
        }
    }
    if (best_index < 0) {
        return ((void *)0);
    }
    return candidates[best_index];
}

static inline BattleRosterRecord *first_flagged_or_random(BattleRosterRecord **rows, int count)
{
    BattleRosterRecord **slot;
    int index;

    for (index = 0; index < count; index++) {
        slot = &rows[index];
        if (battle_actor_has_flag_9(*slot)) {
            goto found;
        }
    }
    if (count <= 0) {
        return 0;
    }
    return rows[rand() % count];
    /* Keep the successful slot return after the random fallback in KMC. */
found:
    return *slot;
}

BattleRosterRecord *func_00233D0C(BattleRosterRecord *source, BattleRosterRecord **rows, int count)
{
    switch ((unsigned int)func_0020D814(source)) {
    case 0:
        return rows[rand() % count];
    case 1: {
        int index;
        int highest_hp = -9999;
        int best_index = -1;

        for (index = 0; index < count; index++) {
            int hp = rows[index]->hp;
            if (highest_hp < hp) {
                highest_hp = hp;
                best_index = index;
            }
        }
        if (best_index >= 0) {
            return rows[best_index];
        }
        return 0;
    }
    case 2:
        return first_flagged_or_random(rows, count);
    case 3: {
        int index;
        int best_score = -9999;
        int best_index = -1;

        for (index = 0; index < count; index++) {
            int score = battle_resolve_single_attack_amount(source, rows[index], 0, 0, 0);
            if (best_score < score) {
                best_score = score;
                best_index = index;
            }
        }
        if (best_index >= 0) {
            return rows[best_index];
        }
        return 0;
    }
    }
    return 0;
}

/* Return the selected candidate's roster index, or -1 if there are no candidates. */
int func_00233ED4(BattleRosterRecord *actor) {
    BattleRosterRecord *candidates[6];
    int candidate_count = func_002337E4(candidates, (-(battle_actor_is_side_zero(actor) == 0) & 6) | 2, actor->formation_column);
    if (candidate_count != 0) {
        return battle_roster_find_actor_index(func_00233D0C(actor, candidates, candidate_count));
    }
    return -1;
}

/* Pick a candidate from the actor's column and return its roster index. */
int func_00233F38(BattleRosterRecord *actor) {
    BattleRosterRecord *candidates[6];
    int candidate_count = func_002337E4(candidates, (battle_actor_is_side_zero(actor) == 0) << 3, actor->formation_column);
    if (candidate_count != 0) {
        return battle_roster_find_actor_index(func_00233D0C(actor, candidates, candidate_count));
    }
    return -1;
}

/* Pick a candidate from the actor's column and return its roster index. */
int func_00233F94(BattleRosterRecord *actor) {
    BattleRosterRecord *candidates[6];
    int candidate_count = func_002337E4(candidates, (battle_actor_is_side_zero(actor) == 0) << 3, actor->formation_column);
    if (candidate_count == 0) {
        return -1;
    }
    return battle_roster_find_actor_index(func_00233D0C(actor, candidates, candidate_count));
}

static inline BattleRosterRecord *choose_candidate(BattleRosterRecord *actor,
                                                   BattleRosterRecord **rows,
                                                   int count, unsigned char mode)
{
    BattleRosterRecord **slot;
    int index;

    switch ((unsigned int)func_0020D814(actor)) {
    case 0:
    case 1:
    case 3:
        return battle_select_highest_threat_candidate(actor, rows, count, mode);
    /* KMC places this return before the flag scan in the inlined selector. */
    found:
        return *slot;
    case 2:
        for (index = 0; index < count; index++) {
            slot = &rows[index];
            if (battle_actor_has_flag_9(*slot)) {
                goto found;
            }
        }
        return battle_select_highest_threat_candidate(actor, rows, count, mode);
    }
    return 0;
}

int func_00233FF4(BattleRosterRecord *actor, unsigned char mode)
{
    BattleRosterRecord *rows[6];
    int count = func_002337E4(rows, (!battle_actor_is_side_zero(actor)) << 3, actor->formation_column);

    if (count == 0) {
        return -1;
    }
    return battle_roster_find_actor_index(choose_candidate(actor, rows, count, mode));
}

s32 func_002340EC(void *record) {
    BattleRosterRecord *actor = record;
    s32 actor_index = battle_roster_find_actor_index(actor);
    s32 best_score = -1;
    s32 best_index = -1;
    s32 candidate_index;
    BattleRosterRecord *candidate;
    s32 score;
    for (candidate_index = 0; candidate_index < 20; candidate_index++) {
        candidate = battle_roster_lookup_actor(candidate_index);
        if (candidate == ((void *)0)) {
            continue;
        }
        if (battle_actor_is_absent_or_has_flag_0(candidate)) {
            continue;
        }
        if (battle_actor_has_flag_12(candidate)) {
            continue;
        }
        if (D_801C8BC0(actor_index, candidate_index)) {
            continue;
        }
        if (battle_actor_secondary_class_is_45_to_48(candidate)) {
            continue;
        }
        score = D_801CA038(candidate, 999);
        score = score * 100 / (candidate->hp + score);
        if (best_score == score) {
            best_score -= rand() & 1;
        }
        if (best_score < score) {
            best_score = score;
            best_index = candidate_index;
        }
    }
    return best_index;
}

/* Update an actor's class, default equipment, action limit and body resource. */
inline void battle_roster_change_actor_secondary_class(void *actor_record, s32 new_secondary_class_id) {
    BattleRosterRecord *actor = actor_record;
    BattleObj *primary_child;
    s32 body_resource_key;
    s32 resource_flag;
    if (actor->secondary_class_id.word == actor->primary_class_id.word) {
        actor->primary_class_id.word = new_secondary_class_id;
    }
    actor->secondary_class_id.word = new_secondary_class_id;
    actor->equipment_slot_0 = D_8016DF88((u8)actor->primary_class_id.word, (u8)new_secondary_class_id);
    actor->equipment_slot_1 = D_8016DFDC((u8)actor->primary_class_id.word, (u8)new_secondary_class_id);
    actor->equipment_slot_2 = D_8016E030((u8)actor->primary_class_id.word, (u8)new_secondary_class_id);
    actor->equipment_slot_3 = D_8016E084((u8)actor->primary_class_id.word, (u8)new_secondary_class_id);
    actor->action_limit = (u8)D_8016E338((u8)actor->primary_class_id.word, (u8)actor->secondary_class_id.word, D_801C9FA4(actor->formation_row));
    resource_flag = battle_actor_is_side_one(actor);
    body_resource_key = D_801BE138(actor->primary_class_id.word, new_secondary_class_id, resource_flag, battle_actor_has_flag_10(actor));
    primary_child = actor->primary_children[0];
    actor->body_resource_key = body_resource_key;
    primary_child->unk44 = body_resource_key;
    primary_child->unk18 = body_resource_key;
    D_801E15E0((u8 *)actor, new_secondary_class_id);
}

static inline void change_secondary_class(BattleRosterRecord *actor, int new_class)
{
    BattleChild *child;
    int resource_flag;
    int resource_key;

    if (actor->secondary_class_id.word == actor->primary_class_id.word) {
        actor->primary_class_id.word = new_class;
    }
    actor->secondary_class_id.word = new_class;
    actor->equipment_slot_0 = D_8016DF88(actor->primary_class_id.bytes.low, (u8)new_class);
    actor->equipment_slot_1 = D_8016DFDC(actor->primary_class_id.bytes.low, (u8)new_class);
    actor->equipment_slot_2 = D_8016E030(actor->primary_class_id.bytes.low, (u8)new_class);
    actor->equipment_slot_3 = D_8016E084(actor->primary_class_id.bytes.low, (u8)new_class);
    actor->action_limit = (u8)D_8016E338(actor->primary_class_id.bytes.low,
                                          actor->secondary_class_id.bytes.low,
                                          battle_formation_row_to_rank(actor->formation_row));
    resource_flag = battle_actor_is_side_one(actor);
    resource_key = func_002015C8(actor->primary_class_id.word, new_class,
                              resource_flag, battle_actor_has_flag_10(actor));
    child = actor->primary_children[0];
    actor->body_resource_key = resource_key;
    child->resource_44 = resource_key;
    child->resource_18 = resource_key;
    func_002248B0((u8 *)actor, new_class);
}

void func_0023431C(BattleRosterRecord *actor, int time, int new_class)
{
    int slot;
    u8 *resource = (u8 *)actor->primary_children[0] + 0x44;

    time += func_0022257C(resource, 0x11, 0);
    time += func_0022257C(resource, 0x12, 0);
    for (slot = 0; slot < 20; ++slot) {
        BattleRosterRecord *row = &g_battle_scene_context->roster[slot];
        if (row->primary_class_id.word == 0) {
            break;
        }
    }
    func_0021D25C(0x39, time, actor, new_class, slot);
    func_0021D230(0x3A, time + 35, actor, slot);
    change_secondary_class(actor, new_class);
    actor->scheduled_time = time + 35;
}

s32 battle_actor_scaled_distance_from_center_row(BattleRosterRecord *actor, s32 divisor) {
    f32 center_position[3];
    f32 actor_position[3];
    center_position[0] = D_801C8AC0(4);
    center_position[1] = 0.0f;
    center_position[2] = 0.0f;
    actor_position[0] = D_801C8AC0(actor->formation_row);
    actor_position[1] = 0.0f;
    actor_position[2] = 0.0f;
    return vec3_distance(center_position, actor_position) / divisor;
}

float func_00234544(unsigned int element, BattleRosterRecord *actor)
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

    if (element == 5) {
        return (actor->alignment - 50) * D_801F6D10;
    }
    if (element == 6) {
        return (50 - actor->alignment) * D_801F6D18;
    }
    return g_battle_element_affinity_table[element][actor->element];
}

s8 func_00234614(BattleUnit *actor) {
    u8 formation_group = D_801C9FA4(actor->unk58);
    return g_battle_attack_row_modifiers[(u8)D_8016E458(((u8 *)actor)[0x7F])][formation_group];
}

s32 func_0023466C(BattleUnit *actor, BattleUnit *target) {
    s32 result = 0;
    if (D_801C8D84((BattleRosterRecord *)target)) {
        if (actor->cls == 20) {
            result = 5;
        } else {
            u8 first = D_8016F580(actor->items[0]);
            u8 second = D_8016F580(actor->items[1]);
            u8 third = D_8016F580(actor->items[2]);
            u8 fourth = D_8016F580(actor->items[3]);
            if ((first | second | third | fourth) & 1) {
                result = 5;
            }
        }
    }
    return result;
}

s32 func_00234714(BattleUnit *actor, BattleUnit *target) {
    s32 result = 0;
    if (D_801C8D84((BattleRosterRecord *)actor)) {
        if (target->cls == 20) {
            result = 5;
        } else if ((D_8016F598(target->items[0]) | D_8016F598(target->items[1]) | D_8016F598(target->items[2]) |
                    D_8016F598(target->items[3])) & 1) {
            result = 5;
        }
    }
    return result;
}

s32 battle_compute_leader_class_bonus(BattleRosterRecord *u) {
    BattleRosterRecord *o;
    if (D_801C8B84(u)) {
        o = D_801C9380();
    } else {
        o = D_801C92F8();
    }
    if (D_801C8E30(o)) {
        return 0;
    }
    if (D_801C8E9C(u)) {
        return 0;
    }
    switch ((u32)o->secondary_class_id.word) {
        case 0x09:
            if ((u32)(u->secondary_class_id.word - 0x45) < 8) {
                return 10;
            }
            goto b;
        case 0x18:
        case 0x5A:
            if ((u32)(u->secondary_class_id.word - 0x45) < 8) {
                return 15;
            }
        case 0x0A:
        b:
            if ((u32)(u->secondary_class_id.word - 0x4E) < 3) {
                return 10;
            }
            goto c;
        case 0x19:
        case 0x7B:
            if ((u32)(u->secondary_class_id.word - 0x4E) < 3) {
                return 15;
            }
        case 0x0E:
        c:
            if ((u32)(u->secondary_class_id.word - 0x38) < 13) {
                return 10;
            }
            goto d;
        case 0x1D:
            if ((u32)(u->secondary_class_id.word - 0x38) < 13) {
                return 15;
            }
        case 0x2B:
        case 0x36:
        d:
            switch ((u32)u->secondary_class_id.word) {
                case 0x31:
                case 0x34:
                case 0x35:
                case 0x37:
                    return 10;
            }
            break;
        case 0x74:
            switch ((u32)u->secondary_class_id.word) {
                case 0x31:
                case 0x34:
                case 0x35:
                case 0x37:
                    return 15;
            }
            return 0;
    }
    return 0;
}

int func_002349D0(BattleRosterRecord *actor)
{
    unsigned char mode = (D_801976D9.mode & 0x80) ? 15 : D_801976D9.mode;

    if (mode != 15 && mode != 19)
        return 0;
    if (battle_actor_is_side_zero(actor) && (D_801976D9.flags & 8))
        return 3;
    if (battle_actor_is_side_one(actor) && (D_801976E9 & 8))
        return 3;
    return 0;
}

int func_00234A88(BattleRosterRecord *actor)
{
    unsigned char element = attack_get_effective_element((unsigned char)actor->action_id,
                                         actor->equipment_slot_0, actor->equipment_slot_1,
                                         actor->equipment_slot_2, actor->equipment_slot_3);
    unsigned char row = equipment_get_element(battle_actor_find_weapon(actor));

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
    return D_801F6A44[row][element];
}

static inline float battle_attack_element_adjustment(u32 element, BattleRosterRecord *actor)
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
        return (actor->alignment - 50) * D_801F6D90;
    }
    if (element == 6) {
        return (50 - actor->alignment) * D_801F6D98;
    }
    return g_battle_element_affinity_table[element][actor->element];
}

static inline int battle_attack_equipment_adjustment(BattleRosterRecord *actor, BattleRosterRecord *target)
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

float battle_compute_physical_attack_modifier(BattleRosterRecord *actor, BattleRosterRecord *target)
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
    if (!(D_801976D9.mode & 0x80)) {
        mode = D_801976D9.mode;
    }
    mode %= 27;

    adjustment = g_battle_terrain_movement_modifiers[movement_index][mode];
    adjustment += battle_attack_element_adjustment(element, actor);
    formation = D_801C9FA4(actor->formation_row);
    adjustment += g_battle_attack_row_modifiers[(u8)attack_get_category((u8)actor->action_id)][formation];
    adjustment += battle_attack_equipment_adjustment(actor, target);
    adjustment += battle_compute_leader_class_bonus(actor);

    if (actor == (void *)0 || actor->fatigue < 70) {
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

static inline float battle_defense_element_adjustment(u32 element, BattleRosterRecord *unit)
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
        return (unit->alignment - 50) * D_801F6DD8;
    }
    if (element == 6) {
        return (50 - unit->alignment) * D_801F6DE0;
    }
    return g_battle_element_affinity_table[element][unit->element];
}

static inline int battle_defense_equipment_adjustment(BattleRosterRecord *defender, BattleRosterRecord *attacker)
{
    int result = 0;

    if (D_801C8D84(attacker)) {
        if (defender->secondary_class_id.word == 20) {
            result = 5;
        } else {
            u8 slot0_flags = D_8016F598(defender->equipment_slot_0);
            u8 slot1_flags = D_8016F598(defender->equipment_slot_1);
            u8 slot2_flags = D_8016F598(defender->equipment_slot_2);
            u8 slot3_flags = D_8016F598(defender->equipment_slot_3);

            if ((slot0_flags | slot1_flags | slot2_flags | slot3_flags) & 1) {
                result = 5;
            }
        }
    }
    return result;
}

static inline int battle_mode_adjustment(BattleRosterRecord *target, u8 mode_byte)
{
    u8 mode = (mode_byte & 0x80) ? 15 : mode_byte;

    if (mode != 15 && mode != 19) {
        return 0;
    }
    if (battle_actor_is_side_zero(target) && (D_801976DD & 8)) {
        return 3;
    }
    if (battle_actor_is_side_one(target) && (D_801976E9 & 8)) {
        return 3;
    }
    return 0;
}

float battle_compute_target_defense_modifier(BattleRosterRecord *actor, BattleRosterRecord *target)
{
    u8 element;
    u32 movement_index;
    u32 mode;
    u8 mode_byte;
    float adjustment;
    int fatigue_penalty;

    if (actor == (void *)0) {
        return 0.0f;
    }

    element = attack_get_effective_element((u8)actor->action_id, actor->equipment_slot_0,
                                           actor->equipment_slot_1, actor->equipment_slot_2,
                                           actor->equipment_slot_3);
    movement_index = class_get_movement_type(target->primary_class_id.bytes.low,
                                             target->secondary_class_id.bytes.low);
    movement_index = (movement_index - 1) % 7;

    mode_byte = D_801976D9.mode;
    mode = 15;
    if (!(mode_byte & 0x80)) {
        mode = mode_byte;
    }
    mode %= 27;

    adjustment = g_battle_terrain_movement_modifiers[movement_index][mode];
    adjustment += battle_mode_adjustment(target, mode_byte);
    adjustment += battle_defense_element_adjustment(element, target);
    adjustment += battle_defense_equipment_adjustment(target, actor);
    adjustment += battle_compute_leader_class_bonus(target);

    if (target == (void *)0 || target->fatigue < 70) {
        fatigue_penalty = 0;
    } else if (target->fatigue < 80) {
        fatigue_penalty = 5;
    } else if (target->fatigue < 90) {
        fatigue_penalty = 18;
    } else {
        fatigue_penalty = 40;
    }
    return adjustment - fatigue_penalty;
}
