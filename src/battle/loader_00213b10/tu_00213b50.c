#include "common/bcopy.h"
#include "common/types.h"
#include "game/army_records.h"
#include "game/battle_clash.h"
#include "game/battle_image_record.h"
#include "game/battle_predicates.h"
#include "game/battle_record_flag.h"
#include "game/battle_recruitment.h"
#include "game/battle_roster_side_one.h"
#include "game/battle_roster_types.h"
#include "game/battle_scene.h"
#include "game/battle_scene_steps.h"
#include "game/character_equipment_preview.h"
#include "game/character_record.h"
#include "game/class_field_lookups.h"
#include "game/combat_draw_commands.h"
#include "game/cutscene_panels.h"
#include "game/dialogue_text.h"
#include "game/image_1f_view.h"
#include "game/indexed_record_lookup.h"
#include "game/record_name_selection.h"
#include "game/sound_channel_table.h"
#include "game/sound_mix_calls.h"

typedef double f64;

typedef struct BattleChildSprite {
    u8 pad_00[4];
    s32 field_04;
    s32 field_08;
    s32 field_0C;
    u8 pad_10[0x0C];
    u16 field_1C;
    u16 field_1E;
    u16 field_20;
    u8 pad_22[6];
    u16 field_28;
    u16 field_2A;
    u16 field_2C;
    u8 pad_2E[6];
    u16 field_34;
} BattleChildSprite;

enum {
    BATTLE_ROSTER_CAPACITY = 20,
    SQUAD_MEMBER_COUNT = 5,
    CLASS_FIGHTER = 2,
    CLASS_AMAZON = 4,
    BATTLE_FLAG_PROMOTED = 0x800,
    INVALID_MEMBER_INDEX = 0xFF,
    SOLDIER_RESERVE_OFFSET = 0xC5,
    MAX_LEADER_PROMOTION_BONUS = 99
};

enum {
    EQUIPMENT_SLOT_COUNT = 4,
    INVENTORY_CAPACITY = 0x116,
    INVENTORY_COUNT_LIMIT = 99
};

enum {
    PLAYER_SQUAD_LIMIT = 30,
    BATTLE_RESULT_WIN = 0,
    BATTLE_RESULT_LOSS = 1,
    BATTLE_RESULT_DRAW = 2,
    BATTLE_RESULT_FLAG_FORCE_LOSS = 0x400,
    SQUAD_STATE_SPECIAL_WIN = 7,
    LEADER_EXEMPT_CLASS_FIRST = 81,
    LEADER_EXEMPT_CLASS_COUNT = 3,
    MAX_SQUAD_UNITY = 99
};

struct Opt1F {
    u8 unk0[4];
    s16 flag;
};

extern SoundChannel g_bgm_sound_channel;
extern u8 D_801E5AC0[];
extern u8 D_801E5AD8[];
extern u8 D_801969BA[];
extern u8 g_player_soldier_hp_table[];
extern u8 D_801936A7;
extern const double D_801E6658;
extern u8 D_801936E0;
extern float D_801976E0;
extern float D_801976EC;
extern u8 D_800EB1F0[];
extern u8 D_801E5C70[];

static const char D_801E6694[20];
static const f64 D_801E66A8 __attribute__((aligned(4)));
static const f64 D_801E66B0 __attribute__((aligned(4)));
static const f64 D_801E66B8 __attribute__((aligned(4)));
static const u8 D_801E66C0[8];
static const u8 D_801E66C8[8];

extern u16 D_800E8100;
extern u16 D_800E8700;
extern u8 D_800E9C12;
extern s32 D_801CE8C4;
extern u8 D_801CE902[];
extern s16 D_801CE904[];
extern u8 D_80197207[];
extern struct Opt1F D_801CE900[];
extern u16 D_801939B8[];
extern u8 D_801939CC;
extern u8 D_800E9C0E;
extern u8 D_801CEAAB;
extern s8 D_801CEAAC;
extern s8 D_801CEAAD;
extern s8 D_801CEAAE;
extern u16 D_801D0758;
extern s16 D_801D075A;
extern s16 D_801D075C;
extern s16 D_801D075E;
extern s16 D_801D0760;

int func_0020BF7C(void);
int func_0020BF8C(void);
void *battle_roster_lookup_actor(unsigned index);
void memset_00023780(void *destination, int count);
int func_0020F9AC(int item);
u8 func_8016C048(void);
void func_8016C0C8(u8 member_index);
int func_0020D444(int hp, int max_hp);
int func_0020D490(int max_hp, int count);
void func_002248B0(u8 *record, int class_id);
void func_001F0F6C(void *child);
void func_001F102C(void *child);
void bzero(void *destination, s32 size);
s32 D_801C8E30(u8 *u);
s32 D_801C8AEC(void);
s32 D_801C8AFC(void);
s32 D_801C8ADC(void);
u8 *D_801C9380(void);
s32 D_801CC51C(s32 flag);
int D_8016B6FC(int);
void *resource_dma_read(void *buffer, u32 key);
void *resource_free(void *pointer);
int rand(void);
int func_0020BF6C(void);
int func_0020DA30(int position, float angle);
int func_0020C180(int class_id);
int battle_formation_column_to_world_z(int column);
int battle_formation_row_to_world_x(int row);
float func_001FF7EC(short x, short z);
int D_801C8D24(void *u);
u8 *D_801C8FE8(u32);
s32 D_801C8DF4(u8 *u);
void func_0020BD5C(int state);
u8 *battle_find_side_legion_desc(int side);
void *func_80070F30(unsigned int size);
void *func_800712C4(void *pointer);
void func_801EFAAC(void);
void battle_roster_write_back_members(void);
void func_00208DC8(void *channel, s32 request);
s32 func_0020F80C(void);
u32 battle_command_next_offset(u32 offset);
s32 event_flag_test(s16);
void func_00054e24(s32, u16, s16, s16, s16, s16, s16, s16, s16, s16);
Panel *func_00055114(s32, u16, s32, s32, s16, s16, s16, s16, s16, s16, s16, s16);
struct Opt1F *func_001F21A4(s32 i);
int func_000238B0(char *buffer, const char *format, ...);
unsigned char *func_0002C950(unsigned char *destination, const unsigned char *source);
void *func_001F0A9C(s32);
void func_001F913C(Size1F *, s32, s32);
void func_0004ef34(void *, s32, s32);
void func_000577a0(s32, s32);
void func_0020019C(void);
s32 func_0020BFE4(void);

#define STAGE (*(u8 *)0x801936A7)
#define SQUAD_LEADER(i) (((u8 *)0x801971F2)[(i) * 25])
#define CLASS(i) (((CharacterRecord *)0x80195560)[i].primary_class_id)

int battle_is_special_encounter(void)
{
    int class_id = CLASS(SQUAD_LEADER(g_battle_side1_source.squad_index));
    if (func_0020BF7C() || func_0020BF8C())
        return 0;
    if (class_id == 0x87)
        return 1;
    if (g_battle_side1_source.squad_index == 31) {
        switch (STAGE) {
        case 0x27:
        case 0x2D:
        case 0x2E:
        case 0x2F:
        case 0x34:
        case 0x3C:
            return 1;
        }
    }
    if (STAGE == 0x3B && (unsigned)(*(u8 *)0x801976E8 - 30) < 5)
        return 1;
    return *(u8 *)0x801976E8 == 30;
}

#define PLAY(id) D_800EA6B0(&g_bgm_sound_channel, id, 10)

static void battle_play_bgm(void)
{
    int class_id = CLASS(SQUAD_LEADER((&g_battle_side0_source)[1].squad_index));
    int special = battle_is_special_encounter();
    int i;
    if (class_id == 0x87) {
        PLAY(31);
    } else if (special) {
        /* The first two lists contain stage and class pairs. */
        for (i = 0; (unsigned)i < 22; i++)
            if (STAGE == D_801E5AC0[i * 2] &&
                class_id == D_801E5AC0[i * 2 + 1]) {
                PLAY(29);
                return;
            }
        for (i = 0; (unsigned)i < 24; i++)
            if (STAGE == D_801E5AD8[i * 2] &&
                class_id == D_801E5AD8[i * 2 + 1]) {
                PLAY(30);
                return;
            }
        PLAY(28);
    } else {
        int legion_flags = 0x80;
        BattleSideSource *group = &g_battle_side0_source;
        u8 *squads = D_801969BA;
        int offset = 0;
        for (i = 0; i < 10; squads += 11, i++, offset += 11) {
            u8 *slot;
            if ((((u8 *)0x801969B9)[offset] & 0x81) == legion_flags) {
                int group_index = group->squad_index;
                slot = squads;
                do {
                    if (*slot == group_index) {
                        PLAY(27);
                        return;
                    }
                } while (++slot < squads + 5);
            }
        }
        PLAY(26);
    }
}

/* Direct-address views preserve the zero-relocation loads/stores in the accepted object. */
#define PLAYER_CHARACTER_TABLE_DIRECT ((CharacterRecord56 *)0x80193BC0U)
#define PLAYER_SOLDIER_STATE_DIRECT ((u8 *)0x80191010U)

static inline BattleRosterRecord *find_promotable_soldier(void)
{
    int index;

    for (index = 0; index < BATTLE_ROSTER_CAPACITY; index++) {
        BattleRosterRecord *actor = battle_roster_lookup_actor(index);
        if (!battle_actor_is_absent_or_has_flag_0(actor) &&
            !battle_actor_is_side_one(actor) &&
            !battle_actor_has_flag_1(actor) &&
            !battle_actor_has_flag_12(actor) &&
            battle_actor_secondary_class_is_one(actor)) {
            return actor;
        }
    }
    return 0;
}

static inline int find_empty_player_character_slot_direct(void)
{
    int slot;

    for (slot = 1; slot < CHARACTER_TABLE_CAPACITY; slot++) {
        if (!PLAYER_CHARACTER_TABLE_DIRECT[slot].record.primary_class_id) {
            return slot;
        }
    }
    return 0;
}

static inline BattleRosterRecord **battle_scene_actor_slot(BattleRosterRecord **slot)
{
    return slot;
}

static inline void copy_child_transform(BattleRosterRecord *replacement, BattleRosterRecord *soldier)
{
    ((BattleChildSprite *)replacement->primary_children[0])->field_04 =
        ((BattleChildSprite *)replacement->secondary_children[0])->field_04 =
            ((BattleChildSprite *)soldier->primary_children[0])->field_04;
    ((BattleChildSprite *)replacement->primary_children[0])->field_08 =
        ((BattleChildSprite *)replacement->secondary_children[0])->field_08 =
            ((BattleChildSprite *)soldier->primary_children[0])->field_08;
    ((BattleChildSprite *)replacement->primary_children[0])->field_0C =
        ((BattleChildSprite *)replacement->secondary_children[0])->field_0C =
            ((BattleChildSprite *)soldier->primary_children[0])->field_0C;
    ((BattleChildSprite *)replacement->primary_children[0])->field_1C =
        ((BattleChildSprite *)replacement->secondary_children[0])->field_1C =
            ((BattleChildSprite *)soldier->primary_children[0])->field_1C;
    ((BattleChildSprite *)replacement->primary_children[0])->field_1E =
        ((BattleChildSprite *)replacement->secondary_children[0])->field_1E =
            ((BattleChildSprite *)soldier->primary_children[0])->field_1E;
    ((BattleChildSprite *)replacement->primary_children[0])->field_20 =
        ((BattleChildSprite *)replacement->secondary_children[0])->field_20 =
            ((BattleChildSprite *)soldier->primary_children[0])->field_20;
    ((BattleChildSprite *)replacement->primary_children[0])->field_28 =
        ((BattleChildSprite *)replacement->secondary_children[0])->field_28 =
            ((BattleChildSprite *)soldier->primary_children[0])->field_28;
    ((BattleChildSprite *)replacement->primary_children[0])->field_2A =
        ((BattleChildSprite *)replacement->secondary_children[0])->field_2A =
            ((BattleChildSprite *)soldier->primary_children[0])->field_2A;
    ((BattleChildSprite *)replacement->primary_children[0])->field_2C =
        ((BattleChildSprite *)replacement->secondary_children[0])->field_2C =
            ((BattleChildSprite *)soldier->primary_children[0])->field_2C;
}

static void battle_promote_soldier_to_character(void)
{
    BattleRosterRecord *soldier = find_promotable_soldier();
    BattleRosterRecord *leader;
    BattleRosterRecord *replacement;
    CharacterRecord56 *character;
    int destination;
    int gender;
    int record_offset;
    int name_index;
    SquadRecord *squad;
    unsigned index;

    destination = find_empty_player_character_slot_direct();
    leader = battle_roster_find_first_side_zero_with_flag_9();
    gender = g_player_character_records[leader->member_index].record.gender;
    record_offset = destination * (int)sizeof(*character);
    character = (CharacterRecord56 *)(record_offset + (u32)g_player_character_records);
    memset_00023780(character, sizeof(*character));
    if (func_0020F9AC(25)) {
        gender ^= 1;
    }
    {
        int offset = destination * (int)sizeof(*character);
        CharacterRecord56 *entry = character;

        if (!gender) {
            entry->record.secondary_class_id = CLASS_FIGHTER;
        } else {
            entry->record.secondary_class_id = CLASS_AMAZON;
        }
        /* The class transfer reads the selected byte back before writing both fields. */
        ((CharacterRecord56 *)((u8 *)PLAYER_CHARACTER_TABLE_DIRECT + offset))->record.primary_class_id =
            entry->record.secondary_class_id =
                ((volatile CharacterRecord56 *)entry)->record.secondary_class_id;
    }

    name_index = destination;
    g_player_character_records[destination].field_34 = func_8016C048();
    character_init_stats_to_level(&g_player_character_records[destination].record,
                                  g_player_character_records[0].record.level);
    character_assign_name(0, name_index);
    func_8016C0C8(name_index);

    for (index = 0; (int)index < BATTLE_ROSTER_CAPACITY; index++) {
        unsigned squad_slot;

        replacement = &g_battle_scene_context->roster[index];
        if (replacement->primary_class_id.word) {
            continue;
        }
        battle_roster_init_actor_from_army_member(replacement, destination);
        replacement->formation_row = soldier->formation_row;
        replacement->formation_column = soldier->formation_column;
        func_0020CBDC(replacement, 0);
        copy_child_transform(replacement, soldier);
        func_002248B0((u8 *)replacement, replacement->secondary_class_id.word);
        func_001F0F6C(replacement->primary_children[0]);
        func_001F102C(replacement->secondary_children[0]);
        soldier->battle_flags |= BATTLE_FLAG_PROMOTED;
        replacement->battle_flags |= BATTLE_FLAG_PROMOTED;
        ((BattleChildSprite *)replacement->primary_children[0])->field_34 =
            ((BattleChildSprite *)replacement->secondary_children[0])->field_34 = 0;
        ((u16 *)g_player_soldier_hp_table)[soldier->member_index] = soldier->hp =
            func_0020D490(soldier->max_hp, func_0020D444(soldier->hp, soldier->max_hp) - 1);
        *battle_scene_actor_slot(&g_battle_scene_context->slot_6050.promoted_soldier) = soldier;
        *battle_scene_actor_slot(&g_battle_scene_context->promoted_replacement) = replacement;

        squad = &g_squad_records[g_battle_side0_source.squad_index];
        for (squad_slot = 0; squad_slot < SQUAD_MEMBER_COUNT; squad_slot++) {
            if (squad->members[squad_slot] == soldier->member_index) {
                break;
            }
        }
        squad->members[squad_slot] = replacement->member_index;
        ((u16 *)g_player_soldier_hp_table)[soldier->member_index] = 0;
        PLAYER_SOLDIER_STATE_DIRECT[soldier->member_index] = 0;
        g_player_soldier_hp_table[SOLDIER_RESERVE_OFFSET] +=
            func_0020D444(soldier->hp, soldier->max_hp);
        soldier->member_index = INVALID_MEMBER_INDEX;
        break;
    }

    g_player_character_records[leader->member_index].field_37 = 0;
    g_player_character_records[leader->member_index].field_36 += 20;
    if (g_player_character_records[leader->member_index].field_36 >= 100) {
        g_player_character_records[leader->member_index].field_36 = MAX_LEADER_PROMOTION_BONUS;
    }
}

static inline s32 find_empty_player_character_slot(void)
{
    s32 index;

    for (index = 1; index < CHARACTER_TABLE_CAPACITY; index++) {
        if (g_player_character_records[index].record.primary_class_id == 0) {
            return index;
        }
    }
    return 0;
}

/* Copy the first side-one actor's scenario member into the player army. */
void battle_recruit_side_one_member(void)
{
    BattleRosterRecord *actor = (BattleRosterRecord *)battle_roster_find_first_side_one();
    CharacterRecord56 *destination;
    InventoryEntry *inventory;
    u16 equipment[EQUIPMENT_SLOT_COUNT];
    u16 *equipment_slots;
    u32 slot;
    s32 destination_index;
    u8 class_id;
    u32 default_equipment;

    destination_index = find_empty_player_character_slot();
    destination = &g_player_character_records[destination_index];
    bzero(destination, sizeof(*destination));
    bcopy(&g_scenario_character_records[actor->member_index], destination, sizeof(CharacterRecord));
    g_player_character_records[destination_index].field_34 = func_8016C048();
    func_8016C0C8((u8)destination_index);

    equipment[0] = actor->equipment_slot_0;
    equipment[1] = actor->equipment_slot_1;
    equipment[2] = actor->equipment_slot_2;
    equipment[3] = actor->equipment_slot_3;

    class_id = actor->secondary_class_id.bytes.low;
    default_equipment = class_get_default_equipment_slot_0(class_id, class_id);
    if (equipment[0] == (u16)default_equipment) {
        g_player_character_records[destination_index].record.equipment_slot_0 = 0;
    }
    class_id = actor->secondary_class_id.bytes.low;
    default_equipment = class_get_default_equipment_slot_1(class_id, class_id);
    if (equipment[1] == (u16)default_equipment) {
        g_player_character_records[destination_index].record.equipment_slot_1 = 0;
    }
    class_id = actor->secondary_class_id.bytes.low;
    default_equipment = class_get_default_equipment_slot_2(class_id, class_id);
    if (equipment[2] == (u16)default_equipment) {
        g_player_character_records[destination_index].record.equipment_slot_2 = 0;
    }
    class_id = actor->secondary_class_id.bytes.low;
    default_equipment = class_get_default_equipment_slot_3(class_id, class_id);
    /* KMC schedules the loop initializer in the final comparison's delay slot. */
    slot = 0;
    if (equipment[3] == (u16)default_equipment) {
        g_player_character_records[destination_index].record.equipment_slot_3 = 0;
    }

    equipment_slots = equipment;
    inventory = g_equipment_inventory;
    for (; (u16)slot < EQUIPMENT_SLOT_COUNT; slot++) {
        u16 equipment_id = equipment_slots[(u16)slot];
        u32 inventory_index;

        if (equipment_id == 0) {
            continue;
        }

        inventory_index = inventory_find_equipment_index(equipment_id);
        if ((u16)inventory_index < INVENTORY_CAPACITY) {
            u32 total_count = g_equipment_inventory[(u16)inventory_index].total_count;

            if (total_count < INVENTORY_COUNT_LIMIT) {
                u32 updated_total = total_count + 1;

                inventory[(u16)inventory_index].total_count = updated_total;
            }
            inventory[(u16)inventory_index].equipped_count =
                g_equipment_inventory[(u16)inventory_index].equipped_count + 1;
        } else {
            for (inventory_index = 0; (u16)inventory_index < INVENTORY_CAPACITY; inventory_index++) {
                if (g_equipment_inventory[(u16)inventory_index].equipment_id == 0) {
                    u16 added_equipment = equipment_slots[(u16)slot];

                    g_equipment_inventory[(u16)inventory_index].total_count = 1;
                    g_equipment_inventory[(u16)inventory_index].equipped_count = 1;
                    g_equipment_inventory[(u16)inventory_index].equipment_id = added_equipment;
                    break;
                }
            }
        }
    }
}

static s32 battle_can_promote_soldier_to_character(void) {
    u8 *u = D_801C9380();
    u16 ids[4];
    s32 n;
    s32 i;
    u8 g;
    u8 cl;
    u16 k;
    if (D_801C8E30(u)) {
        return 0;
    }
    if (g_player_character_records[u[0xF6]].field_37 < 100) {
        return 0;
    }
    g_player_character_records[u[0xF6]].field_37 = 99;
    if (D_801C8AEC()) {
        return 0;
    }
    if (D_801C8AFC()) {
        return 0;
    }
    if (D_801C8ADC()) {
        return 0;
    }
    for (i = 1, n = 0; i < 100; i++) {
        n += g_player_character_records[i].record.primary_class_id != 0;
    }
    if (n >= 94 || (D_801936A7 == 0x27 && g_battle_side1_source.squad_index == 0x1F)) {
        return 0;
    }
    g = g_player_character_records[u[0xF6]].record.gender;
    if (D_801CC51C(0x19)) {
        g ^= 1;
    }
    if (g == 0) {
        cl = 2;
    } else {
        cl = 4;
    }
    ids[0] = D_8016DF88(cl, cl);
    ids[1] = D_8016DFDC(cl, cl);
    ids[2] = D_8016E030(cl, cl);
    ids[3] = D_8016E084(cl, cl);
    for (k = 0; k < 4; k++) {
        if (ids[k] != 0) {
            u16 s = D_8016B6FC(ids[k]);
            if (s >= 0x117) {
                return 0;
            }
            if (!(g_equipment_inventory[s].total_count > g_equipment_inventory[s].equipped_count)) {
                return 0;
            }
        }
    }
    return 1;
}

static inline int lookup_value(int class_id)
{
    u8 *resource = resource_dma_read(0, 0x31D32C);
    u8 *table = resource + *(s32 *)resource;
    int offset;

    for (offset = 0; table[offset] != 0xFF; offset += 2) {
        if (table[offset] == class_id) {
            break;
        }
    }
    offset = table[offset + 1];
    resource_free(resource);
    return offset;
}

static int func_00214750(int first_class, int second_class)
{
    int first = lookup_value(first_class);
    int second = lookup_value(second_class);

    if (!first_class) {
        return 0;
    }
    if (first == 99) {
        return 60;
    }
    if (first == second) {
        return 80;
    }
    if (first - second > 0) {
        if (first - second == 1) {
            goto adjacent;
        }
        return 30;
    }
    if (first != second - 1) {
        return 30;
    }
adjacent:
    return 60;
}

void func_0021488C(u8 class_id, u8 *first, u8 *second, u8 *third)
{
    u8 *resource = resource_dma_read(0, 0x31D32C);
    u8 *table = resource + ((s32 *)resource)[1];
    int offset;

    for (offset = 0; table[offset] != 0xFF; offset += 4) {
        if (table[offset] == class_id) {
            break;
        }
    }
    if (first) {
        *first = table[offset + 1];
    }
    if (second) {
        *second = table[offset + 2];
    }
    if (third) {
        *third = table[offset + 3];
    }
    resource_free(resource);
}

static inline void lookup_class_values(u8 class_id, u8 *first, u8 *second, u8 *third)
{
    u8 *resource = resource_dma_read(0, 0x31D32C);
    u8 *table = resource + ((s32 *)resource)[1];
    int offset;

    for (offset = 0; table[offset] != 0xFF; offset += 4) {
        if (table[offset] == class_id) {
            break;
        }
    }
    if (first) {
        *first = table[offset + 1];
    }
    if (second) {
        *second = table[offset + 2];
    }
    if (third) {
        *third = table[offset + 3];
    }
    resource_free(resource);
}

int battle_roll_persuasion_outcome(void)
{
    BattleRosterRecord *leader;
    int index;
    u8 hp_target, chance;

    if (D_801936E0) {
        return 0;
    }
    leader = battle_roster_find_first_side_zero_with_flag_9();
    for (index = 0; index < 20; index++) {
        BattleRosterRecord *actor = battle_roster_lookup_actor(index);
        float class_chance, adjustment;
        float roll;

        if (battle_actor_is_absent_or_has_flag_0(actor) || battle_actor_has_flag_1(actor) ||
            battle_actor_has_flag_3(actor) || battle_actor_has_flag_2(actor) ||
            !battle_actor_is_side_one(actor)) {
            continue;
        }
        class_chance = func_00214750(leader ? leader->secondary_class_id.word : 0,
                                     actor->secondary_class_id.word);
        lookup_class_values(actor->primary_class_id.bytes.low, &hp_target, 0, &chance);
        adjustment = __builtin_fabs((double)(hp_target - (float)actor->hp / actor->max_hp)) * D_801E6658;

        roll = rand() % 100;
        class_chance += adjustment;
        if (roll < class_chance) {
            return 0;
        }
        roll = rand() % 100;
        if (roll < (float)chance) {
            return 2;
        }
        return 1;
    }
    return 3;
}

int battle_actor_can_trigger_persuasion(void *record)
{
    BattleRosterRecord *actor = record;
    u8 threshold;

    if (!func_0020BF6C() || battle_actor_is_absent_or_has_flag_0(actor) ||
        battle_actor_is_side_zero(actor) || battle_actor_has_flag_1(actor) ||
        battle_actor_has_flag_3(actor) || battle_actor_has_flag_2(actor)) {
        return 0;
    }
    lookup_class_values(actor->primary_class_id.bytes.low, 0, &threshold, 0);
    return actor->hp * 100 / actor->max_hp <= threshold;
}

static inline int already_present(int member_index, int side)
{
    int index;
    for (index = 0; index < 20; index++) {
        BattleRosterRecord *actor = battle_roster_lookup_actor(index);
        if ((side ? battle_actor_is_side_one(actor) : battle_actor_is_side_zero(actor)) &&
            actor->member_index == member_index)
            return 1;
    }
    return 0;
}

static inline void position_actor(BattleRosterRecord *actor)
{
    actor->world_x = battle_formation_row_to_world_x(actor->formation_row);
    actor->world_z = battle_formation_column_to_world_z(actor->formation_column);
    *(int *)actor->world_y_bytes = (int)func_001FF7EC((short)actor->world_x, (short)actor->world_z);
}

void battle_roster_stage_regenerating_members(void)
{
    int slot, index;
    CharacterRecord *character = 0;
    for (slot = 0; slot < 5; slot++) {
        unsigned group = g_battle_side0_source.squad_index;
        u8 *squad = (u8 *)&g_squad_records[group];
        u8 *member = squad + slot;
        int position;
        if (!member[2])
            continue;
        if (group >= 30)
            break;
        character = &g_player_character_records[member[2]].record;
        position = func_0020DA30(((u8 *)g_battle_command_stream + slot)[0x836], D_801976E0);
        if (!character->hp && func_0020C180(character->secondary_class_id)) {
            u8 *current_member;
            index = 0;
            current_member = member;
            for (; index < 20; index++) {
                BattleRosterRecord *actor = &g_battle_scene_context->roster[index];
                int column = 2 - (u8)((u8)position % 3);
                if (already_present(current_member[2], 0) || actor->primary_class_id.word)
                    continue;
                battle_roster_init_actor_from_army_member(actor, current_member[2]);
                actor->formation_row = 8 - (u8)((u8)position / 3);
                actor->formation_column = column;
                ((u8 *)actor)[0xAC] = 0xFF;
                ((u8 *)actor)[0xAB] = 0xFF;
                actor->battle_flags = (actor->battle_flags & ~0x500u) | 1;
                position_actor(actor);
            }
        }
    }

    for (slot = 0; slot < 5; slot++) {
        unsigned group = g_battle_side1_source.squad_index;
        u8 *squad = (u8 *)&g_squad_records[group];
        u8 *member = squad + slot;
        int position;
        if (!member[2])
            continue;
        if (group >= 30)
            character = &g_scenario_character_records[member[2]];
        position = func_0020DA30(((u8 *)g_battle_command_stream + slot)[0x84F], D_801976EC);
        if (!character->hp && func_0020C180(character->secondary_class_id)) {
            u8 *current_member;
            index = 0;
            current_member = member;
            for (; index < 20; index++) {
                BattleRosterRecord *actor = &g_battle_scene_context->roster[index];
                int column = (u8)((u8)position % 3);
                if (already_present(current_member[2], 1) || actor->primary_class_id.word)
                    continue;
                battle_roster_init_actor_from_scenario_member(actor, current_member[2]);
                actor->formation_row = (u8)((u8)position / 3);
                actor->formation_column = column;
                ((u8 *)actor)[0xAC] = 0xFF;
                ((u8 *)actor)[0xAB] = 0xFF;
                actor->battle_flags = actor->battle_flags | 0x501;
                position_actor(actor);
                break;
            }
        }
    }
}

s32 func_00215134(u8 *u) {
    s32 n = 0;
    s32 i;
    for (i = 0; i < 20; i++) {
        u8 *o = D_801C8FE8(i);
        if ((o != ((void *)0)) & (o != u)) {
            if ((*(s32 *)((u8 *)(u) + (0x54))) == (*(s32 *)((u8 *)(o) + (0x54)))) {
                n += (*(s32 *)((u8 *)(u) + (0x58))) == (*(s32 *)((u8 *)(o) + (0x58)));
            }
            if (D_801C8DF4(o) && !D_801C8E30(o)) {
                s32 ox = (*(s32 *)((u8 *)(o) + (0x54)));
                s32 ux = (*(s32 *)((u8 *)(u) + (0x54)));
                if (ux == ox - 1) {
                    n += (*(s32 *)((u8 *)(u) + (0x58))) == (*(s32 *)((u8 *)(o) + (0x58))) - 1;
                }
                if (ux == ox + 1) {
                    n += (*(s32 *)((u8 *)(u) + (0x58))) == (*(s32 *)((u8 *)(o) + (0x58))) - 1;
                }
                if (ux == ox - 1) {
                    n += (*(s32 *)((u8 *)(u) + (0x58))) == (*(s32 *)((u8 *)(o) + (0x58)));
                }
                if (ux == ox + 1) {
                    n += (*(s32 *)((u8 *)(u) + (0x58))) == (*(s32 *)((u8 *)(o) + (0x58)));
                }
                if (ux == ox - 1) {
                    n += (*(s32 *)((u8 *)(u) + (0x58))) == (*(s32 *)((u8 *)(o) + (0x58))) + 1;
                }
                if (ux == ox + 1) {
                    n += (*(s32 *)((u8 *)(u) + (0x58))) == (*(s32 *)((u8 *)(o) + (0x58))) + 1;
                }
            }
        }
        if (n != 0) {
            if (!D_801C8D24(u)) {
                n = 0;
                continue;
            }
            if (!D_801C8E30(o)) {
                return 1;
            }
            if ((*(s32 *)((u8 *)(o) + (0x68))) == 1) {
                return 1;
            }
            n = 0;
            (*(s32 *)((u8 *)(o) + (0x68))) = 1;
        }
    }
    return 0;
}

static inline int check_side_zero_leader_eligible(void)
{
    BattleRosterRecord *leader;

    if (func_0020BF7C() || func_0020BF8C()) {
        return 0;
    }
    leader = battle_roster_find_first_side_zero_with_flag_9();
    if ((leader && !leader->hp) || battle_actor_has_flag_1(leader)) {
        if ((unsigned)(leader->primary_class_id.word - LEADER_EXEMPT_CLASS_FIRST) < LEADER_EXEMPT_CLASS_COUNT &&
            (unsigned)(leader->secondary_class_id.word - LEADER_EXEMPT_CLASS_FIRST) < LEADER_EXEMPT_CLASS_COUNT) {
            return 0;
        }
    }
    return 1;
}

void battle_set_result_phase(int state)
{
    int index;
    int own_count;
    int enemy_count;
    BattleRosterRecord *leader;
    BattleRosterRecord *actor;
    LegionRecord *legion;

    switch (state) {
    case 0:
    case 1:
    case 4:
    case 5:
    case 6:
    case 10:
    case 11:
    case 12:
        break;
    case 2:
        func_000118c4(1, 0x7FFF);
        battle_play_bgm();
        {
            BattleSceneContext *scene = g_battle_scene_context;
            g_battle_command_stream->length = 0;
            scene->field_608D = 0;
        }
        g_battle_scene_context->field_01B0 = 0;
        g_battle_scene_context->field_01AC = 259.0f;
        if (func_0020F9AC(31)) {
            g_battle_scene_context->field_01AC = 259.0f;
            g_battle_scene_context->field_01B0 = 3;
        }
        break;
    case 3:
        if (!g_battle_scene_context->result_code) {
            D_800EA6B0(&g_bgm_sound_channel, 33, 10);
        } else {
            D_800EA6B0(&g_bgm_sound_channel, 32, 10);
        }
        break;
    case 7:
        if (!check_side_zero_leader_eligible()) {
            func_0020BD5C(3);
            return;
        }
        break;
    case 8:
        if (battle_can_promote_soldier_to_character()) {
            battle_promote_soldier_to_character();
        } else {
            func_0020BD5C(7);
            return;
        }
        break;
    case 9:
        own_count = 0;
        leader = battle_roster_find_first_side_one_with_flag_9();
        enemy_count = 0;
        for (index = 0; index < BATTLE_ROSTER_CAPACITY; index++) {
            actor = battle_roster_lookup_actor(index);
            if (!actor || battle_actor_has_flag_12(actor) ||
                battle_actor_is_absent_or_has_flag_0(actor) ||
                battle_actor_has_flag_1(actor)) {
                continue;
            }
            if (battle_actor_is_side_zero(actor)) {
                own_count++;
            } else {
                enemy_count++;
            }
        }
        if (battle_is_special_encounter() && leader) {
            if (!leader->hp || battle_actor_has_flag_1(leader)) {
                g_battle_scene_context->result_code = BATTLE_RESULT_WIN;
            } else {
                g_battle_scene_context->result_code = BATTLE_RESULT_LOSS;
            }
        } else if (!enemy_count && !own_count) {
            g_battle_scene_context->result_code = BATTLE_RESULT_DRAW;
        } else if (!enemy_count && own_count != 0) {
            g_battle_scene_context->result_code = BATTLE_RESULT_WIN;
        } else if (enemy_count != 0 && !own_count) {
            g_battle_scene_context->result_code = BATTLE_RESULT_LOSS;
        } else if (g_squad_records[g_battle_side0_source.squad_index].field_18 !=
                       g_squad_records[g_battle_side1_source.squad_index].field_18 &&
                   g_squad_records[g_battle_side0_source.squad_index].field_18 == SQUAD_STATE_SPECIAL_WIN) {
            g_battle_scene_context->result_code = BATTLE_RESULT_WIN;
        } else if (g_squad_records[g_battle_side0_source.squad_index].field_18 !=
                       g_squad_records[g_battle_side1_source.squad_index].field_18 &&
                   g_squad_records[g_battle_side1_source.squad_index].field_18 == SQUAD_STATE_SPECIAL_WIN) {
            g_battle_scene_context->result_code = BATTLE_RESULT_LOSS;
        } else if (g_squad_records[g_battle_side0_source.squad_index].field_18 ==
                       g_squad_records[g_battle_side1_source.squad_index].field_18 &&
                   g_squad_records[g_battle_side0_source.squad_index].field_18 == SQUAD_STATE_SPECIAL_WIN) {
            g_battle_scene_context->result_code = BATTLE_RESULT_DRAW;
        } else if (g_battle_scene_context->side0_score < g_battle_scene_context->side1_score) {
            g_battle_scene_context->result_code = BATTLE_RESULT_WIN;
        } else if (g_battle_scene_context->side1_score < g_battle_scene_context->side0_score) {
            g_battle_scene_context->result_code = BATTLE_RESULT_LOSS;
        } else {
            g_battle_scene_context->result_code = BATTLE_RESULT_DRAW;
        }
        if (g_battle_scene_context->result_flags & BATTLE_RESULT_FLAG_FORCE_LOSS) {
            g_battle_scene_context->result_code = BATTLE_RESULT_LOSS;
        }
        if (g_battle_scene_context->forced_result_mode) {
            if (g_battle_scene_context->forced_result_mode == 1) {
                g_battle_scene_context->result_code = BATTLE_RESULT_LOSS;
            }
            if (g_battle_scene_context->forced_result_mode == 2) {
                g_battle_scene_context->result_code = BATTLE_RESULT_WIN;
            }
            if (g_battle_scene_context->forced_result_mode == 3) {
                g_battle_scene_context->result_code = BATTLE_RESULT_WIN;
            }
        }
        if (!g_battle_scene_context->result_code) {
            int soldiers;
            BattleRosterRecord *commander;

            legion = (LegionRecord *)battle_find_side_legion_desc(0);
            commander = battle_roster_find_first_side_zero_with_flag_9();
            if (g_battle_side0_source.squad_index < PLAYER_SQUAD_LIMIT) {
                int unity = g_squad_records[g_battle_side0_source.squad_index].field_0C + 5;
                if (unity >= 100) {
                    unity = MAX_SQUAD_UNITY;
                }
                g_squad_records[g_battle_side0_source.squad_index].field_0C = unity;
            }
            if (!battle_actor_is_absent_or_has_flag_0(commander) &&
                !battle_actor_has_flag_1(commander) &&
                !func_0020BF7C() && !func_0020BF8C() && !func_0020BF6C() &&
                (!legion || legion->squads[0] != g_battle_side0_source.squad_index)) {
                soldiers = 0;
                for (index = 0; index < BATTLE_ROSTER_CAPACITY; index++) {
                    actor = battle_roster_lookup_actor(index);
                    if (battle_actor_is_side_zero(actor) &&
                        !battle_actor_is_absent_or_has_flag_0(actor) &&
                        !battle_actor_has_flag_1(actor) &&
                        battle_actor_secondary_class_is_one(actor)) {
                        soldiers += func_0020D444(actor->hp, actor->max_hp);
                    }
                }
                soldiers *= 2;
                if (func_0020F9AC(24)) {
                    soldiers *= 2;
                }
                g_player_character_records[commander->member_index].field_37 += soldiers;
            }
        }
        func_0020BD5C(5);
        return;
    }

    g_battle_scene_context->result_phase = state;
    g_battle_scene_context->phase_timer = 0;
}

void func_002158E4(void)
{
    register BattleSceneContext *owner;
    u8 saved_value;
    BattleSceneContext *snapshot;

    snapshot = func_80070F30(sizeof(*snapshot));
    owner = g_battle_scene_context;
    /* KMC scheduling workaround: keep these identical operations in both
     * arms. A full null test propagates zero into the copy argument and
     * leaves a branch; this bit test disappears and preserves retail order.
     * The bit has no inferred meaning, and both paths perform the same work.
     */
    if ((unsigned int)owner & 1) {
        g_battle_command_stream->length = 0;
        func_00023460(owner, snapshot, sizeof(*snapshot));
        saved_value = g_battle_command_stream->resolution_byte;
    } else {
        g_battle_command_stream->length = 0;
        func_00023460(owner, snapshot, sizeof(*snapshot));
        saved_value = g_battle_command_stream->resolution_byte;
    }

    func_801EFAAC();
    g_battle_command_stream->resolution_byte = saved_value;
    func_00023460(snapshot->roster, g_battle_scene_context->roster, sizeof(snapshot->roster));
    func_00023460(snapshot->field_1524, g_battle_scene_context->field_1524, sizeof(snapshot->field_1524));
    func_00023460(&snapshot->root_node, &g_battle_scene_context->root_node,
                  sizeof(snapshot->root_node) + sizeof(snapshot->field_5134));
    func_00023460(snapshot->field_52C0, g_battle_scene_context->field_52C0, sizeof(snapshot->field_52C0));
    g_battle_scene_context->field_56C0 = snapshot->field_56C0;
    func_800712C4(snapshot);
    battle_roster_write_back_members();
}

static void func_002159D0(void)
{
    s32 cmd_offset;
    s32 selected_offset;
    s32 type_38;
    s32 type_41;
    s32 type_16;
    s32 cmd_type;
    u8 loop_type;
    u8 saved_stream_byte;
    u8 *cmd_entry;
    BattleSceneContext *allocation;
    BattleSceneContext *snapshot;
    BattleCommandStream *stream_ptr;
    BattleCommandStream *stream_base;
    u8 *size_entry;
    BattleCommandStream *selected_stream;
    BattleSceneContext *scene_ctx;
    BattleSceneContext *first_marker_ctx;

    selected_offset = -1;
    if (g_battle_command_stream->length != 0) {
        goto block_2;
    }
    allocation = func_80070F30(sizeof(*allocation));
    /* Keep the clear as a word-array element for KMC memory classification.
     * Loading the copy owner directly here avoids an intervening store between
     * its temporary load and argument move. The allocator still runs first.
     */
    ((s32 *)g_battle_command_stream)[0x205] = 0;
    func_00023460(g_battle_scene_context, snapshot = allocation, sizeof(*snapshot));
    saved_stream_byte = g_battle_command_stream->resolution_byte;
    func_801EFAAC();
    g_battle_command_stream->resolution_byte = saved_stream_byte;
    func_00023460(snapshot->roster, g_battle_scene_context->roster, sizeof(snapshot->roster));
    func_00023460(snapshot->field_1524, g_battle_scene_context->field_1524, sizeof(snapshot->field_1524));
    func_00023460(&snapshot->root_node, &g_battle_scene_context->root_node,
                  sizeof(snapshot->root_node) + sizeof(snapshot->field_5134));
    func_00023460(snapshot->field_52C0, g_battle_scene_context->field_52C0, sizeof(snapshot->field_52C0));
    g_battle_scene_context->field_56C0 = snapshot->field_56C0;
    func_800712C4(snapshot);
    battle_roster_write_back_members();
block_2:
    if (func_0020F80C() != 0) {
        goto block_24;
    }
    cmd_offset = (s32)g_battle_command_stream->cursor;
    if (cmd_offset < 0) {
        goto block_24;
    }
    type_38 = 0x38;
    type_16 = 0x16;
    type_41 = 0x41;
loop_5:
    stream_base = g_battle_command_stream;
    cmd_entry = (u8 *)stream_base + cmd_offset;
    cmd_type = cmd_entry[0x10];
    if (stream_base->wait_limit < cmd_entry[0x11]) {
        goto block_7;
    }
    selected_offset = -1;
    goto block_23;
block_7:
    if (selected_offset >= 0) {
        goto block_9;
    }
    selected_offset = cmd_offset;
    goto block_11;
block_9:
block_11:
    if (cmd_type == type_38) {
        goto block_23;
    }
    if (cmd_type < 0x39U) {
        if (cmd_type == type_16) {
            goto block_store_type_38;
        }
    } else {
        loop_type = (u8)cmd_type;
        for (;;) {
            if (loop_type != type_41) {
                goto block_20;
            }
            goto block_23;
        }
    }
    goto block_20;
block_store_type_38:
    cmd_entry[0x10] = type_38;
    goto block_19;
block_19:
    size_entry = (u8 *)g_battle_command_stream + cmd_offset;
    size_entry[0x13] = (u8)(size_entry[0x13] + 4);
    goto block_23;
block_20:
    if (D_801E5C70[cmd_type] != 3) {
        goto block_22;
    }
    g_battle_command_stream->commands[cmd_offset] = 0x1E;
    goto block_23;
block_22:
    {
        u8 *field_ptr;

        g_battle_command_stream->commands[cmd_offset] = type_38;
        field_ptr = (u8 *)g_battle_command_stream + cmd_offset;
        field_ptr[0x13] = D_801E5C70[cmd_type];
    }
block_23:
    cmd_offset = (s32)battle_command_next_offset((u32)cmd_offset);
    if (cmd_offset >= 0) {
        goto loop_5;
    }
block_24:
    if (selected_offset < 0) {
        goto block_28;
    }
    g_battle_command_stream->commands[selected_offset] = 0x41;
    stream_ptr = g_battle_command_stream;
    stream_ptr->commands[selected_offset + 1] = stream_ptr->wait_limit;
    selected_stream = g_battle_command_stream;
    {
        s32 selected;

        selected = (s32)selected_stream->cursor;
        if (selected == selected_offset) {
            goto block_27;
        }
        selected_stream->commands[selected_offset + 2] = 0;
    }
block_27:
    first_marker_ctx = g_battle_scene_context;
    first_marker_ctx->field_606E[first_marker_ctx->field_6072] = 2;
    goto block_after_marker;
block_28:
    if (func_0020BF7C() != 0) {
        goto block_30;
    }
    if (func_0020BF8C() == 0) {
        goto block_33;
    }
block_30:
    scene_ctx = g_battle_scene_context;
    if (scene_ctx->field_6086 != 0) {
        goto block_33;
    }
    scene_ctx->field_606E[scene_ctx->field_6072] = 9;
block_after_marker:
    g_battle_scene_context->field_6073 = 0;
    func_00208DC8(D_800EB1F0, 0);
    g_battle_scene_context->field_608C = 1;
    return;
block_33:
    g_battle_scene_context->field_606E[0] = 0;
    g_battle_scene_context->field_6072 = 0;
    g_battle_scene_context->field_608C = 0;
    return;
}

void func_00215CF0(void)
{
    u8 msg_buf[0x100];
    s32 sfx_request;
    s32 panel_slot;
    s32 menu_x_offset;
    s32 squad_record_offset;
    s32 alloc_size;
    s32 dialog_id;
    s32 box_left;
    s32 box_top;
    s32 menu_top;
    s32 item_slot;
    s32 cursor_slot;
    s32 table_offset;
    s8 selected_row;
    u16 buttons_pressed;
    u16 buttons_repeat;
    u16 item_buttons;
    u16 dpad_repeat;
    u32 panel_selection;
    u32 confirm_selection;
    u8 menu_choice;
    u8 saved_stream_byte_a;
    u8 saved_stream_byte_b;
    u8 next_cursor;
    u8 next_depth;
    u8 cur_cursor;
    s32 menu_state;
    u8 help_cursor;
    u8 menu_mode;
    u8 next_state_val;
    u8 *state_slot;
    BattleSceneContext *scene_ctx_copy;
    BattleSceneContext *scene_ctx_item;
    BattleSceneContext *scene_ctx_s2;
    BattleSceneContext *scene_ctx;
    BattleSceneContext *snapshot_retreat;
    Panel *item_panel;
    BattleSceneContext *snapshot_resume;
    BattleSceneContext *scene_ctx_tactic;
    BattleSceneContext *scene_ctx_alt;
    BattleSceneContext *scene_ctx_s4;
    Panel *tactic_panel;
    BattleSceneContext *scene_ctx_use;
    PanelContent *panel_content;
    BattleSceneContext *scene_ctx_reset;
    BattleSceneContext *scene_ctx_persuade;
    BattleSceneContext *scene_ctx_flee;
    BattleSceneContext *scene_ctx_cost;
    BattleSceneContext *scene_ctx_equip;
    BattleSceneContext *scene_ctx_clear;
    BattleSceneContext *scene_ctx_cancel;
    u8 *state_slot_s2;
    BattleSceneContext *scene_ctx_s11;
    BattleSceneContext *scene_ctx_pop4;
    BattleSceneContext *scene_ctx_pop5;
    BattleSceneContext *scene_ctx_pop6;
    void *sfx_channel;
    u8 *push_ctx;

    scene_ctx = g_battle_scene_context;
    state_slot = (u8 *)scene_ctx + scene_ctx->field_6072;
    menu_state = ((BattleSceneContext *)state_slot)->field_606E[0];
    if (menu_state >= 2U) {
        goto state_2;
    }
    if (menu_state != 0) {
        goto block_10;
    }
    if ((D_800E8100 & 0x8010) && (g_battle_side0_source.squad_index < 0x1EU)) {
        ((BattleSceneContext *)state_slot)->field_606E[0] = 1U;
        g_battle_scene_context->field_608B = 0U;
        goto block_10;
    }
    if (!(D_800E8100 & 0x2020)) {
        D_801CE8C4 = 1;
        return;
    }
    scene_ctx_alt = g_battle_scene_context;
    ((BattleSceneContext *)((u8 *)scene_ctx_alt + scene_ctx_alt->field_6072))->field_606E[0] = 1;
    g_battle_scene_context->field_608B = 1U;
block_10:
    func_002159D0();
    return;
state_2:
    if (menu_state != 2) {
        goto state_3;
    }
    if (D_801CE8C4 == 0) {
        func_0021AE6C(1.0f, 0);
        g_battle_scene_context->field_608C = 0;
        scene_ctx_s2 = g_battle_scene_context;
        menu_mode = scene_ctx_s2->field_608B;
        if (menu_mode == 0) {
            state_slot_s2 = (u8 *)scene_ctx_s2 + scene_ctx_s2->field_6072;
            ((BattleSceneContext *)state_slot_s2)->field_606E[0] = (u8)(((BattleSceneContext *)state_slot_s2)->field_606E[0] + 1);
        } else if (menu_mode == 1) {
            ((BattleSceneContext *)((u8 *)scene_ctx_s2 + scene_ctx_s2->field_6072))->field_606E[0] = 0xB;
            func_00055114(0x20003, 0xA, D_800E9C12 == 0, -2, 0x78, 0x75, 0xC8, 0x87, 0x50, 0x6B, 0xF0, 0x91);
        }
        goto block_123;
    }
    return;
state_3:
    if (menu_state != 3) {
        goto state_4;
    }
    buttons_pressed = D_800E8100;
    if (buttons_pressed & 0x4000) {
        ((BattleSceneContext *)state_slot)->field_606E[0] = 0U;
        g_battle_scene_context->field_6072 = 0U;
        D_801CE8C4 = 1;
        func_00208DC8(D_800EB1F0, 1);
        alloc_size = sizeof(BattleSceneContext);
        goto block_122;
    }
    buttons_repeat = D_800E8700;
    if (buttons_repeat & 0x200) {
        next_cursor = scene_ctx->field_6073;
        if (next_cursor == 0) {
            next_cursor = 2;
        } else {
            next_cursor -= 1;
        }
        goto block_25;
    }
    if (buttons_repeat & 0x100) {
        cur_cursor = scene_ctx->field_6073;
        if (cur_cursor < 2U) {
            next_cursor = cur_cursor + 1;
block_25:
            scene_ctx->field_6073 = next_cursor;
        } else {
            scene_ctx->field_6073 = 0U;
        }
        func_00208DC8(D_800EB1F0, 2);
        return;
    }
    if (!(buttons_pressed & 0x8000)) {
        goto block_54;
    }
    {
        menu_choice = scene_ctx->field_6073;
        if (menu_choice == 0) {
            if (func_0020BF6C() != 0) {
                g_battle_scene_context->field_606E[0] = 0;
                g_battle_scene_context->field_6072 = 0U;
                func_00208DC8(D_800EB1F0, 0);
                scene_ctx_persuade = g_battle_scene_context;
                scene_ctx_persuade->field_01B0--;
                if ((f64)scene_ctx_persuade->field_01AC == D_801E66A8) {
                    scene_ctx_persuade->field_01AC = 0.0f;
                }
                func_0020BD5C(6);
                return;
            }
            if (g_battle_scene_context->field_01B0 != 0) {
                if (panel_find_by_id(0xA) == 0) {
                    scene_ctx_tactic = g_battle_scene_context;
                    menu_x_offset = scene_ctx_tactic->field_6073 * 0x12;
                    menu_top = 0x6D;
                    func_00055114(0x20000, 0xA, *(s8 *)&scene_ctx_tactic->field_01B4[0xF], -2, menu_x_offset + 0x85, menu_top, menu_x_offset + 0x97, 0x83, 0x72, 0x55, 0xCE, 0x9B);
                    push_ctx = (u8 *)g_battle_scene_context;
                    next_state_val = ((BattleSceneContext *)push_ctx)->field_6072;
                    sfx_channel = D_800EB1F0;
                    sfx_request = 0;
                    next_state_val += 1;
                    ((BattleSceneContext *)push_ctx)->field_6072 = next_state_val;
                    push_ctx += next_state_val & 0xFF;
                    next_state_val = 4;
                    goto block_95;
                }
            } else {
                goto block_48;
            }
        } else if (menu_choice == 1) {
            if ((u32)scene_ctx->field_01B0 >= 2U) {
                if (D_801936E0 != 0) {
                    if (panel_find_by_id(0x10B) == 0) {
                        dialog_id = 0x31033;
                        panel_slot = 0xB;
                        box_top = 0x6D;
                        box_left = (g_battle_scene_context->field_6073 * 0x12) + 0x85;
                        func_00054e24(dialog_id, panel_slot, box_left, box_top, box_left + 0x12, 0x83, 0x1E, 0x1E, 0x122, 0x46);
                        goto block_after_93;
                    }
                } else {
                    g_battle_scene_context->field_606E[0] = 0;
                    g_battle_scene_context->field_6072 = 0U;
                    func_00208DC8(D_800EB1F0, 0);
                    scene_ctx_flee = g_battle_scene_context;
                    scene_ctx_flee->field_01B0 -= 2;
                    if ((f64)scene_ctx_flee->field_01AC == D_801E66B0) {
                        scene_ctx_flee->field_01AC = 0.0f;
                    }
                    g_battle_scene_context->forced_result_mode = 1;
                    D_801CE8C4 = (s32)menu_choice;
                    snapshot_retreat = func_80070F30(sizeof(*snapshot_retreat));
                    /* KMC workaround: this word-array clear and direct owner
                     * argument restore retail instruction order at this site.
                     * The allocator still precedes the owner read.
                     */
                    ((s32 *)g_battle_command_stream)[0x205] = 0;
                    func_00023460(g_battle_scene_context, snapshot_retreat, sizeof(*snapshot_retreat));
                    saved_stream_byte_a = g_battle_command_stream->resolution_byte;
                    func_801EFAAC();
                    g_battle_command_stream->resolution_byte = saved_stream_byte_a;
                    func_00023460(snapshot_retreat->roster, g_battle_scene_context->roster, sizeof(snapshot_retreat->roster));
                    func_00023460(snapshot_retreat->field_1524, g_battle_scene_context->field_1524, sizeof(snapshot_retreat->field_1524));
                    func_00023460(&snapshot_retreat->root_node, &g_battle_scene_context->root_node,
                                  sizeof(snapshot_retreat->root_node) + sizeof(snapshot_retreat->field_5134));
                    func_00023460(snapshot_retreat->field_52C0, g_battle_scene_context->field_52C0, sizeof(snapshot_retreat->field_52C0));
                    g_battle_scene_context->field_56C0 = snapshot_retreat->field_56C0;
                    func_800712C4(snapshot_retreat);
                    battle_roster_write_back_members();
                    func_0020BD5C(1);
                    return;
                }
            } else {
                goto block_48;
            }
        } else {
            item_slot = 0;
            if ((u32)scene_ctx->field_01B0 >= 3U) {
                goto block_50;
            }
block_48:
            func_00208DC8(D_800EB1F0, 7);
            return;
block_49:
            g_battle_scene_context->field_57DC = item_slot;
            goto block_53;
block_50:
            table_offset = 0;
            g_battle_scene_context->field_57DC = 0;
loop_51:
            if (event_flag_test(*(s16 *)((u8 *)D_801CE904 + table_offset)) != 0) {
                goto block_49;
            }
            item_slot += 1;
            table_offset += 6;
            if (item_slot < 6) {
                goto loop_51;
            }
block_53:
            scene_ctx_item = g_battle_scene_context;
            *(s32 *)scene_ctx_item->field_57D8 = 0xFF;
            next_depth = scene_ctx_item->field_6072 + 1;
            scene_ctx_item->field_6072 = next_depth;
            scene_ctx_item->field_606E[next_depth & 0xFF] = 7;
            func_00208DC8(D_800EB1F0, 0);
            return;
        }
    }
    return;
block_54:
    if (!(buttons_pressed & 0x1000)) {
        return;
    }
    if (panel_find_by_id(0x10B) != 0) {
        return;
    }
    menu_top = 0x6D;
    help_cursor = g_battle_scene_context->field_6073;
    box_left = (help_cursor * 0x12) + 0x85;
    if (help_cursor != 0) {
        goto block_58;
    }
    if (func_0020BF6C() != 0) {
        goto block_59;
    }
block_58:
    dialog_id = (g_battle_scene_context->field_6073 + 0x32) | 0x31000;
    goto block_60;
block_59:
    dialog_id = 0x31035;
block_60:
    panel_slot = 0xB;
    func_00054e24(dialog_id, panel_slot, box_left, menu_top, box_left + 0x12, menu_top + 0x16, 0x1E, 0x1E, 0x122, 0x46);
    goto block_after_93;
    return;
state_4:
    if (menu_state != 4) {
        goto state_5;
    }
    panel_selection = g_panel_list->fieldD4;
    if (panel_selection == -2U) {
        ((BattleSceneContext *)state_slot)->field_606E[0] = 6U;
        return;
    }
    if (panel_selection < 4U) {
        *(u32 *)&scene_ctx->field_01B4[0xC] = panel_selection;
        squad_record_offset = g_battle_side0_source.squad_index * 0x19;
        if (D_80197207[squad_record_offset] != panel_selection) {
            D_80197207[squad_record_offset] = (s8)panel_selection;
            scene_ctx_cost = g_battle_scene_context;
            scene_ctx_cost->field_01B0--;
            if ((f64)scene_ctx_cost->field_01AC == D_801E66B8) {
                scene_ctx_cost->field_01AC = 0.0f;
            }
        }
        scene_ctx_s4 = g_battle_scene_context;
        scene_ctx_s4->field_606E[scene_ctx_s4->field_6072] = 0xA;
        return;
    }
    if ((D_800E8100 & 0x1000) && (panel_find_by_id(0x10C) == 0)) {
        tactic_panel = panel_find_by_id(0x100A);
        if (tactic_panel != 0) {
            panel_slot = 0xC;
            selected_row = (s8)tactic_panel->field22;
            box_left = 0x78;
            dialog_id = (selected_row + 0xF) | 0x32000;
            box_top = (selected_row * 0x14) + 0x5F;
            func_00054e24(dialog_id, panel_slot, box_left, box_top, 0xC8, box_top, 0x1E, 0x1E, 0x122, 0x46);
            goto block_after_93;
        }
        scene_ctx_pop4 = g_battle_scene_context;
        scene_ctx_pop4->field_6072 = scene_ctx_pop4->field_6072 - 1;
        return;
    }
    return;
state_5:
    if (menu_state != 5) {
        goto state_6;
    }
    if (panel_find_by_id(0x10C) != 0) {
        return;
    }
    if (panel_find_by_id(0x10B) != 0) {
        return;
    }
    scene_ctx_pop5 = g_battle_scene_context;
    scene_ctx_pop5->field_6072 = scene_ctx_pop5->field_6072 - 1;
    return;
state_6:
    if (menu_state != 6) {
        goto state_7;
    }
    if (panel_find_by_id(0x100A) != 0) {
        return;
    }
    scene_ctx_pop6 = g_battle_scene_context;
    scene_ctx_pop6->field_6072 = scene_ctx_pop6->field_6072 - 1;
    return;
state_7:
    if (menu_state != 7) {
        goto state_8_or_later;
    }
    item_buttons = D_800E8100;
    if (item_buttons & 0x8000) {
        if (func_001F21A4((u8)scene_ctx->field_57DC) != 0) {
            scene_ctx_equip = g_battle_scene_context;
            *(s32 *)scene_ctx_equip->field_57D8 = 0;
            *(s16 *)scene_ctx_equip->field_6076 = (s16)((u8)scene_ctx_equip->field_57DC | 0x8000);
            func_00208DC8(D_800EB1F0, 0);
            scene_ctx_use = g_battle_scene_context;
            scene_ctx_use->field_6072 = 0U;
            scene_ctx_clear = g_battle_scene_context;
            scene_ctx_use->field_01B0 = 0;
            scene_ctx_use->field_01AC = 0.0f;
            scene_ctx_clear->field_606E[scene_ctx_clear->field_6072] = 0;
            alloc_size = sizeof(BattleSceneContext);
            D_801CE8C4 = 1;
            goto block_122;
        }
        if (panel_find_by_id(0x10B) == 0) {
            func_00054e24(0x46077, 0xB, 0x96, 0x28, 0xAA, 0x3C, 0x1E, 0x1E, 0x122, 0x46);
            item_panel = panel_find_by_id(0x10B);
            func_000238B0((char *)msg_buf, D_801E6694, item_get_name((u8)g_battle_scene_context->field_57DC + 0x27));
            func_0002C950(item_panel->content->text, msg_buf);
            panel_content = item_panel->content;
            panel_content->rows[0] = panel_content->text;
            item_panel->content->field5F5 = 1;
            push_ctx = (u8 *)g_battle_scene_context;
            next_state_val = ((BattleSceneContext *)push_ctx)->field_6072;
            sfx_channel = D_800EB1F0;
            sfx_request = 9;
            next_state_val += 1;
            goto block_94_after_increment;
        }
    } else {
        if (!(item_buttons & 0x4000)) {
            goto block_90;
        }
        *(s32 *)scene_ctx->field_57D8 = 0;
        func_00208DC8(D_800EB1F0, 1);
        scene_ctx_cancel = g_battle_scene_context;
        *(s16 *)scene_ctx_cancel->field_6076 = 0;
        scene_ctx_cancel->field_6072 = scene_ctx_cancel->field_6072 - 1;
        return;
block_90:
        if (!(item_buttons & 0x1000)) {
            goto block_96;
        }
        if (panel_find_by_id(0x10C) != 0) {
            return;
        }
        panel_slot = 0xC;
        box_left = 0x96;
        box_top = 0x28;
        dialog_id = D_801CE902[(u8)g_battle_scene_context->field_57DC * 6] | 0x3F000;
        func_00054e24(dialog_id, panel_slot, box_left, box_top, 0xAA, 0x3C, 0x1E, 0x1E, 0x122, 0x46);
block_after_93:
        push_ctx = (u8 *)g_battle_scene_context;
        sfx_channel = D_800EB1F0;
        sfx_request = 0;
        next_state_val = ((BattleSceneContext *)push_ctx)->field_6072;
        next_state_val += 1;
block_94_after_increment:
        ((BattleSceneContext *)push_ctx)->field_6072 = next_state_val;
        push_ctx += next_state_val & 0xFF;
        next_state_val = 5;
block_95:
        *(u8 *)(push_ctx + 0x606E) = next_state_val;
        func_00208DC8(sfx_channel, sfx_request);
        return;
block_96:
        if (!(D_800E8700 & 0xC00)) {
            return;
        }
        cursor_slot = (u8)g_battle_scene_context->field_57DC;
        table_offset = cursor_slot * 6;
loop_98:
        dpad_repeat = D_800E8700;
        if (dpad_repeat & 0x800) {
            goto block_100;
        }
        goto block_104;
block_100:
        table_offset -= 6;
        if (cursor_slot == 0) {
            goto block_103;
        }
        cursor_slot -= 1;
        goto block_108;
block_103:
        table_offset = 0x1E;
        cursor_slot = 5;
        goto block_108;
block_104:
        if (!(dpad_repeat & 0x400)) {
            goto block_108;
        }
        table_offset += 6;
        if (cursor_slot >= 5) {
            goto block_107;
        }
        cursor_slot += 1;
        goto block_108;
block_107:
        table_offset = 0;
        cursor_slot = 0;
block_108:
        if (event_flag_test(*(s16 *)((u8 *)D_801CE904 + table_offset)) != 0) {
            goto block_110;
        }
        if ((u8)g_battle_scene_context->field_57DC != cursor_slot) {
            goto loop_98;
        }
block_110:
        if ((u8)g_battle_scene_context->field_57DC == cursor_slot) {
            return;
        }
        func_00208DC8(D_800EB1F0, 2);
        g_battle_scene_context->field_57DC = (s8)cursor_slot;
        return;
    }
    return;
state_8_or_later:
    if (menu_state == 8) {
        return;
    }
    if (menu_state == 9) {
        return;
    }
    if (menu_state != 10) {
        goto state_11;
    }
    if (panel_find_by_id(0x100A) == 0) {
        goto block_120;
    }
    return;
state_11:
    if (menu_state != 11) {
        return;
    }
    if (panel_find_by_id(0x100A) != 0) {
        goto state_11_tail;
    }
    scene_ctx_s11 = g_battle_scene_context;
    scene_ctx_s11->field_6072 = (u8)(scene_ctx_s11->field_6072 - 1);
block_120:
    g_battle_scene_context->field_6072 = 0U;
    scene_ctx_reset = g_battle_scene_context;
    scene_ctx_reset->field_606E[scene_ctx_reset->field_6072] = 0;
    alloc_size = sizeof(BattleSceneContext);
    D_801CE8C4 = 1;
block_122:
    snapshot_resume = func_80070F30(alloc_size);
    scene_ctx_copy = g_battle_scene_context;
    /* KMC scheduling workaround: identical operations in both arms.
     * The test disappears; no meaning is assigned to this owner bit.
     */
    if ((u32)scene_ctx_copy & 1) {
        g_battle_command_stream->length = 0;
        func_00023460(scene_ctx_copy, snapshot_resume, sizeof(*snapshot_resume));
        saved_stream_byte_b = g_battle_command_stream->resolution_byte;
    } else {
        g_battle_command_stream->length = 0;
        func_00023460(scene_ctx_copy, snapshot_resume, sizeof(*snapshot_resume));
        saved_stream_byte_b = g_battle_command_stream->resolution_byte;
    }
    func_801EFAAC();
    g_battle_command_stream->resolution_byte = saved_stream_byte_b;
    func_00023460(snapshot_resume->roster, g_battle_scene_context->roster, sizeof(snapshot_resume->roster));
    func_00023460(snapshot_resume->field_1524, g_battle_scene_context->field_1524, sizeof(snapshot_resume->field_1524));
    func_00023460(&snapshot_resume->root_node, &g_battle_scene_context->root_node,
                  sizeof(snapshot_resume->root_node) + sizeof(snapshot_resume->field_5134));
    func_00023460(snapshot_resume->field_52C0, g_battle_scene_context->field_52C0, sizeof(snapshot_resume->field_52C0));
    g_battle_scene_context->field_56C0 = snapshot_resume->field_56C0;
    func_800712C4(snapshot_resume);
block_123:
    battle_roster_write_back_members();
    return;
state_11_tail:
    confirm_selection = g_panel_list->fieldD4;
    if (confirm_selection < 2U) {
        D_800E9C12 = (u8)(confirm_selection == 0);
    }
    return;
}

#define PAIR COMBAT_DRAW_PAIR
#define ACTIVE(slot) event_flag_test(D_801CE900[slot].flag)
#define SELECTED_57DC ((u8)g_battle_scene_context->field_57DC)
#define XY(x,y) (COMBAT_DRAW_FIELD((x)*4,12,12) | COMBAT_DRAW_FIELD((y)*4,0,12))
#define RECT(x,y) (0xE4000000 | COMBAT_DRAW_FIELD((x)*4,12,12) | COMBAT_DRAW_FIELD((y)*4,0,12))
#define PAL(image) ((u8 *)(image) + (func_00201E08((image)->unk0[3], (image)->w, (image)->h) + 8))
#define LOAD_PAL(address, count) { \
    PAIR(0xFD100000, (u32)(address)); \
    PAIR(0xE8000000, 0); PAIR(0xF5000100, 0x07000000); \
    PAIR(0xE6000000, 0); PAIR(0xF0000000, count); PAIR(0xE7000000, 0); \
}

static void func_00216A38(void)
{
    s32 widths[6];
    s32 count = 0;
    s32 slot, x, y, top;
    Size1F *bar, *frame, *icons, *marker;
    u8 *tiles;
    s32 tile_offset;

    if (!*(s32 *)g_battle_scene_context->field_57D8)
        return;
    bar = func_001F0A9C(0x3A53A0);
    frame = func_001F0A9C(0x3A3DD8);
    icons = func_001F0A9C(0x3A3B42);
    tiles = func_001F0A9C(0x1DF7BF8);
    marker = func_001F0A9C(0x3A55CE);
    for (slot = 0; (u32)slot < 6; slot++) {
        if (ACTIVE(slot)) {
            count++;
            widths[slot] = (168 - D_801939B8[slot]) * bar->w / 168;
            if (!((D_801939CC >> slot) & 1) && widths[slot] == bar->w)
                widths[slot] = 0;
        } else {
            widths[slot] = -1;
        }
    }
    x = (320 - frame->w) / 2;
    top = (209 - count * 17) / 2;
    y = top;
    PAIR(0xE7000000, 0);
    LOAD_PAL(PAL(frame), 0x073FC000);
    func_001F8DDC(frame, 0, 0, frame->w, 24, x, y);
    y += 24;
    for (slot = 0; slot < count; slot++, y += 17) {
        func_001F8DDC(frame, 0, 25, frame->w, 17, x, y);
    }
    PAIR(0xE7000000, 0);
    PAIR(0xE200001C, 0x0F0A4000);
    func_001F8DDC(frame, 0, 43, frame->w, 7, x, y);
    PAIR(0xE200001C, 0x00504240);
    PAIR(0xE7000000, 0);

    y = top + 24;
    for (slot = 0; (u32)slot < 6; slot++) {
        if (ACTIVE(slot)) {
            if (SELECTED_57DC == slot) {
                PAIR(0xFA000000, 0x2020FF80);
                PAIR(0xFCFFFFFF, 0xFFFDF6FB);
                PAIR(0xE7000000, 0);
                PAIR(RECT(x + 96, y + 16), XY(x + 6, y));
                PAIR(0xE1000000, 0);
                PAIR(0xF1000000, 0);
                PAIR(0xE7000000, 0);
                PAIR(0xE7000000, 0);
                PAIR(0xFC119623, 0xFF2FFFFF);
                PAIR(0xFA000000, 0xFFFFFFFF);
                break;
            }
            y += 17;
        }
    }
    slot = 0;

    y = top + 24;
    for (; (u32)slot < 6; slot++) {
        if (ACTIVE(slot)) {
            tile_offset = (slot + 40) * 256;
            if (func_001F21A4(slot)) {
                LOAD_PAL(tiles, 0x073FC000);
                PAIR(0xFD500000, (u32)(tiles + tile_offset));
                PAIR(0xF5500000, 0x07000000);
                PAIR(0xE6000000, 0);
                PAIR(0xF3000000, 0x0707F400);
                PAIR(0xE7000000, 0);
                PAIR(0xF5480400, 0);
                PAIR(0xF2000000, 0x0003C03C);
                PAIR(0xE7000000, 0);
                PAIR(RECT(x + 23, y + 16), XY(x + 7, y));
                PAIR(0xE1000000, 0);
                PAIR(0xF1000000, 0x04000400);
                PAIR(0xE7000000, 0);
            } else {
                LOAD_PAL(PAL(icons), 0x0703C000);
                func_001F8DDC(icons, 0, slot * 16, 16, 16, x + 7, y);
            }
            y += 17;
        }
    }

    y = top + 24;
    for (slot = 0; (u32)slot < 6; slot++) {
        if (ACTIVE(slot)) {
            func_0004fe04((u8 *)(SELECTED_57DC == slot ? D_801E66C0 : D_801E66C8));
            func_0004ef34(item_get_name((u16)(slot + 39)), x + 26, y + 1);
            y += 17;
        }
    }

    y = top + 24;
    for (slot = 0; (u32)slot < 6; slot++) {
        if (ACTIVE(slot)) {
            LOAD_PAL(PAL(bar) + slot * 64, 0x073FC000);
            func_001F8DDC(bar, 0, 0, widths[slot], bar->h, x + 104, y + 5);
            y += 17;
        }
    }
    if (g_battle_scene_context->field_6080 & 0x20) {
        y = top + 24;
        for (slot = 0; (u32)slot < 6; slot++) {
            if (ACTIVE(slot)) {
                if (func_001F21A4(slot)) {
                    LOAD_PAL(PAL(marker), 0x0703C000);
                    func_001F913C(marker, x + 110, y + 4);
                }
                y += 17;
            }
        }
    }

    y = top + 24;
    for (slot = 0; (u32)slot < 6; slot++) {
        if (ACTIVE(slot)) {
            if (SELECTED_57DC == slot) {
                func_000577a0(x - 10, y + 3);
                break;
            }
            y += 17;
        }
    }
}

#define SETUP_DISPLAY_LIST (D_801E5AC0 + 0x30)
#define SELECTED_6073 (g_battle_scene_context->field_6073)
#define PHASE ((u32)g_battle_scene_context->field_01B0)
#define PALETTE_SIZE(img) func_00201E08((img)->siz, (img)->w, (img)->h)
#define LOAD_PALETTE(img, size, tile) { \
    COMBAT_DRAW_PAIR(0xFD100000, (u32)((u8 *)(img) + ((size) + 8))); \
    COMBAT_DRAW_PAIR(0xE8000000, 0); \
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000); \
    COMBAT_DRAW_PAIR(0xE6000000, 0); \
    COMBAT_DRAW_PAIR(0xF0000000, tile); \
    COMBAT_DRAW_PAIR(0xE7000000, 0); \
}

void func_0021765C(void)
{
    u32 state = g_battle_scene_context->field_606E[g_battle_scene_context->field_6072];
    if (((state >= 3) & (state != 9)) && state != 11) {
        BattleImageRecord *symbols = func_001F0A9C(0x3215D6);
        BattleImageRecord *border = func_001F0A9C(0x321B1C);
        BattleImageRecord *caption = func_001F0A9C(0x321288);
        s32 slot;
        COMBAT_DRAW_PAIR(0xDE000000, (u32)SETUP_DISPLAY_LIST);
        for (slot = 0; slot < 3; slot++) {
            u32 intensity = SELECTED_6073 == slot ? 255 : 128;
            s32 slot_offset;
            COMBAT_DRAW_PAIR(0xFA000000, intensity << 24 | intensity << 16 | intensity << 8 | 255);
            LOAD_PALETTE(border, PALETTE_SIZE(border), 0x0703C000);
            slot_offset = slot * 18;
            func_001F8DDC((Size1F *)border, 0, 0, 18, 22, 133 + slot_offset, 109);
            LOAD_PALETTE(symbols, PALETTE_SIZE(symbols), 0x073FC000);
            if (func_0020BF6C()) {
                func_001F8DDC((Size1F *)symbols, slot == 0 ? 48 : slot * 16, 0, 16, 16, 134 + slot * 18, 111);
            } else {
                func_001F8DDC((Size1F *)symbols, slot * 16, 0, 16, 16, 134 + slot * 18, 111);
            }
            if (PHASE < slot + 1) {
                func_001F8DDC((Size1F *)symbols, 64, 0, 16, 16, 134 + (u32)slot * 18, 111);
            }
        }
        if (D_800E9C0E) {
            s32 y = 132;
            s32 size = PALETTE_SIZE(caption);
            s32 x;
            COMBAT_DRAW_PAIR(0xFA000000, 0xFFFFFFFF);
            LOAD_PALETTE(caption, size, 0x0703C000);
            x = 142 + SELECTED_6073 * 18 - caption->w / 2;
            if (func_0020BF6C()) {
                func_001F8DDC((Size1F *)caption, 0, SELECTED_6073 ? SELECTED_6073 * 13 : 39,
                              caption->w, 13, x, y);
            } else {
                func_001F8DDC((Size1F *)caption, 0, SELECTED_6073 * 13, caption->w, 13, x, y);
            }
        }
    }
    func_00216A38();
}

void func_00217BA8(void)
{
    s32 transition_frame;
    BattleRosterRecord *side0_leader;
    BattleRosterRecord *side1_leader;
    s32 frame_count;
    s32 hold_duration;
    u16 right_x;
    u16 left_x;
    u16 *timer_x;
    u8 fade_alpha;
    u8 saved_stream_byte;
    u8 state_byte_side0;
    u8 state_byte_side1;
    BattleSceneContext *scene_ctx_fade;
    BattleSceneContext *scene_ctx_slide;
    BattleSceneContext *scene_ctx_copy;
    BattleSceneContext *snapshot;
    BattleSceneContext *scene_ctx_input;
    BattleSceneContext *scene_ctx_alt;
    BattleSceneContext *scene_ctx_side0;
    BattleSceneContext *scene_ctx_side1;
    BattleSceneContext *scene_ctx;
    u8 *state_slot;

    scene_ctx = g_battle_scene_context;
    if (scene_ctx->phase_timer == 0) {
        D_801D0758 = 0x143;
        D_801D075A = 0x10;
        D_801D075C = -0x83;
        D_801D075E = 0x98;
        D_801D0760 = 0;
        D_801CEAAB = 0;
        D_801CEAAE = 0;
        D_801CEAAD = 0;
        D_801CEAAC = 0;
        scene_ctx->field_6089 = 0U;
        g_battle_scene_context->field_608A = 0U;
        side0_leader = battle_roster_find_first_side_zero_with_flag_9();
        if ((side0_leader != 0) && (battle_actor_has_flag_1(side0_leader) != 0)) {
            scene_ctx_side0 = g_battle_scene_context;
            scene_ctx_side0->field_6089 = (u8)(scene_ctx_side0->field_6089 | 4);
        }
        side1_leader = battle_roster_find_first_side_one_with_flag_9();
        if ((side1_leader != 0) && (battle_actor_has_flag_1(side1_leader) != 0)) {
            scene_ctx_side1 = g_battle_scene_context;
            scene_ctx_side1->field_608A = (u8)(scene_ctx_side1->field_608A | 4);
        }
    }
    frame_count = g_battle_scene_context->phase_timer;
    if (frame_count < 0x10) {
        D_801CEAAB = (u8)(frame_count * 0xC);
        goto block_23;
    }
    if (func_0020BFE4() != 0) {
        hold_duration = 0x3C;
    } else {
        hold_duration = 0x1E;
    }
    scene_ctx_slide = g_battle_scene_context;
    timer_x = &D_801D0758;
    left_x = *timer_x;
    left_x += 0xE;
    left_x -= scene_ctx_slide->phase_timer;
    *timer_x = left_x;
    if ((s16)left_x < 0xAA) {
        *timer_x = 0xAAU;
    }
    right_x = D_801D075C;
    right_x -= 0xE;
    right_x += scene_ctx_slide->phase_timer;
    D_801D075C = right_x;
    if ((s16)right_x >= 0x17) {
        D_801D075C = 0x16U;
    }
    transition_frame = hold_duration + 0x10;
    scene_ctx_slide->flags_604C = scene_ctx_slide->flags_604C | 1;
    if (scene_ctx_slide->phase_timer == transition_frame) {
        snapshot = func_80070F30(sizeof(*snapshot));
        scene_ctx_copy = g_battle_scene_context;
        /* Transfer experiment from 158E4: identical real operations in both
         * arms; the owner bit has no inferred meaning. Keep the owner read
         * after allocation.
         */
        if ((u32)scene_ctx_copy & 1) {
            g_battle_command_stream->length = 0;
            func_00023460(scene_ctx_copy, snapshot, sizeof(*snapshot));
            saved_stream_byte = g_battle_command_stream->resolution_byte;
        } else {
            g_battle_command_stream->length = 0;
            func_00023460(scene_ctx_copy, snapshot, sizeof(*snapshot));
            saved_stream_byte = g_battle_command_stream->resolution_byte;
        }
        func_801EFAAC();
        g_battle_command_stream->resolution_byte = saved_stream_byte;
        func_00023460(snapshot->roster, g_battle_scene_context->roster, sizeof(snapshot->roster));
        func_00023460(snapshot->field_1524, g_battle_scene_context->field_1524, sizeof(snapshot->field_1524));
        func_00023460(&snapshot->root_node, &g_battle_scene_context->root_node,
                      sizeof(snapshot->root_node) + sizeof(snapshot->field_5134));
        func_00023460(snapshot->field_52C0, g_battle_scene_context->field_52C0, sizeof(snapshot->field_52C0));
        g_battle_scene_context->field_56C0 = snapshot->field_56C0;
        func_800712C4(snapshot);
        battle_roster_write_back_members();
        func_0020019C();
    }
    scene_ctx_fade = g_battle_scene_context;
    if (transition_frame < scene_ctx_fade->phase_timer) {
        fade_alpha = D_801CEAAB;
        *(s32 *)((u8 *)scene_ctx_fade + 0x604C) = *(s32 *)((u8 *)scene_ctx_fade + 0x604C) & ~1;
        D_801D0760 = 1;
        if (fade_alpha < 5U) {
            D_801CEAAB = 0U;
        } else {
            D_801CEAAB = (u8)(fade_alpha - 5);
        }
        if (D_801CEAAB == 0) {
            func_0020BD5C(1);
            return;
        }
        goto block_23;
    }
block_23:
    scene_ctx_input = g_battle_scene_context;
    if (scene_ctx_input->phase_timer >= 0x10) {
        if (D_800E8100 & 0x8010) {
            state_slot = (u8 *)scene_ctx_input + scene_ctx_input->field_6072;
            state_byte_side0 = ((BattleSceneContext *)state_slot)->field_606E[0];
            if (((state_byte_side0 != 2) & (state_byte_side0 != 9)) && (g_battle_side0_source.squad_index < 0x1EU)) {
                ((BattleSceneContext *)state_slot)->field_606E[0] = 1U;
                g_battle_scene_context->field_608B = 0;
                goto block_31;
            }
        }
        if (D_800E8100 & 0x2020) {
            scene_ctx_alt = g_battle_scene_context;
            state_slot = (u8 *)scene_ctx_alt + scene_ctx_alt->field_6072;
            state_byte_side1 = ((BattleSceneContext *)state_slot)->field_606E[0];
            if ((state_byte_side1 != 2) & (state_byte_side1 != 9)) {
                ((BattleSceneContext *)state_slot)->field_606E[0] = 1U;
                g_battle_scene_context->field_608B = 1;
block_31:
                func_002159D0();
            }
        }
    }
    g_battle_scene_context->phase_timer = g_battle_scene_context->phase_timer + 1;
}

/* This row starts four bytes before an eight-byte boundary. The linked
 * doubles are eight-byte aligned. Late initializers keep KMC using named loads. */
static const char D_801E6694[20] = "%s cannot be used.";
static const f64 D_801E66A8 __attribute__((aligned(4))) = 260.0;
static const f64 D_801E66B0 __attribute__((aligned(4))) = 260.0;
static const f64 D_801E66B8 __attribute__((aligned(4))) = 260.0;
static const u8 D_801E66C0[8] = "{C6}";
static const u8 D_801E66C8[8] = "{C14}";
