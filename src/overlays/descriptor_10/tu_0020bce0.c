#include "common/types.h"
#include "game/army_records.h"
#include "game/battle_callbacks.h"
#include "game/battle_clash.h"
#include "game/battle_position_lookup.h"
#include "game/battle_predicates.h"
#include "game/battle_record_flag.h"
#include "game/battle_roster_record.h"
#include "game/battle_roster_side_one.h"
#include "game/battle_roster_types.h"
#include "game/battle_scene.h"
#include "game/battle_scene_color.h"
#include "game/battle_scene_units.h"
#include "game/boot_archive_record.h"
#include "game/character_record.h"
#include "game/class_field_lookups.h"
#include "game/combat_selector.h"
#include "game/combat_types.h"
#include "game/equipment_data.h"
#include "game/resource_arena.h"
#include "game/scene_projection.h"

typedef void (*Callback)(s16);

typedef union DrawMatrix {
    unsigned int words[16];
    double alignment;
} DrawMatrix;

typedef struct Fx20B {
    BattleChildCallback fn;
    u8 unk04[0x10];
    u8 b14;
    u8 unk15[0x1F];
    s16 h34;
    u8 unk36[0xA];
    u8 *owner;
    s32 w44;
    u8 unk48[0x48];
    struct Fx20B *head;
} Fx20B;

typedef struct SupplementActor SupplementActor;

typedef struct SupplementChild SupplementChild;

struct SupplementChild {
    BattleChildCallback callback;
    unsigned char field_04[0x10];
    unsigned char field_14, field_15[0x1F];
    short field_34;
    unsigned char field_36[10];
    SupplementActor *actor;
    int resource;
    unsigned char field_48[0x44];
    unsigned char field_8C, field_8D[3];
    SupplementChild *primary;
};

struct SupplementActor {
    SupplementChild *child0, *child1, *child2, *child3, *child4, *child5;
    unsigned char field_18[8];
    u16 hp, max_hp, field_24[9];
    u16 equipment_slot_0, equipment_slot_1, equipment_slot_2, equipment_slot_3;
    unsigned char field_3E[2];
    u32 flags, field_44;
    int primary_class_id, secondary_class_id, resource, formation_column, formation_row;
    int x, y, z, field_68, field_6C, action_limit;
    unsigned char field_74[0x24];
    int screen_x, screen_y;
    unsigned char field_A0[11], field_AB, field_AC;
};

typedef struct SupplementBoundsRecord {
    unsigned char field_00[0x40];
    u32 flags;
    int field_44, field_48, field_4C, resource;
} SupplementBoundsRecord;

typedef struct CombatPoseBounds {
    int low04, low08, high04, high08;
} CombatPoseBounds;

typedef struct {
    u16 next;
    u16 a;
    u16 b;
    u8 unk06[2];
    s32 c;
    u8 unk0C[0x78];
} Node20B;

typedef struct {
    int words[20];
} Func0020F3D4Block;

typedef struct {
    s16 b[4];
} Tint20B;

extern BattleCallbacks D_801CFC74;
extern s8 D_801CFC70;
extern s32 D_801CE8FC;
extern const int D_801CEDFC[6];
static const double D_801D05B0;
static const double D_801D05B8;
static const double D_801D05C0;
static const double D_801D05C8;
static const double D_801D05D0;
static const double D_801D05D8;
extern const u8 D_801CFC98[];
extern const u8 D_801CFCA4[];
extern const u8 D_801CFCB0[];
void *D_801D0824;
extern Node20B *D_801D0708;
extern s16 g_battle_effect_free_head;
extern u16 g_battle_effect_active_head;
extern u16 g_battle_effect_active_tail;
extern Node20B *g_battle_effect_pool;
s32 D_801D0834;
static const double SIDE1_REMAP_BANDS[6];
static const double SIDE0_REMAP_BANDS[6];
static const ResourceArchiveTemplate D_801D0640;

int D_8016E230(int,int,int);
int D_8016E458(int);
unsigned char D_8016E470(int,int,int,int,unsigned short);
unsigned char D_8016E50C(unsigned char *,int,int,int,unsigned char,unsigned short,unsigned short,unsigned short,unsigned short);
int D_8016F5E0(int);
u8 D_8016DE1C(s32 a, s32 b);
u8 func_00195410_helper(s32 id);
void guTranslate(void *matrix, float x, float y, float z);
void guScale(void *matrix, float x, float y, float z);
extern void func_00028740(void *, void *, void *);
extern void func_00023018(void *, float, float, float);
extern void guMtxL2F(float [4][4], DrawMatrix *);
extern u32 func_002050AC(u32 handle, u32 directoryIndex, u32 selected,
                         u8 *out0, u8 *out1, u8 *out2);
void func_80093380(void *destination, u32 bytes);
extern float func_001BC35C(short, short);
extern int func_002015C8(int, int, int, int);
extern u32 func_00204F34(int, int, int, int, u32, u32,
                       unsigned char *, unsigned char *, unsigned char *);
extern CombatPoseBounds func_00205378(int, int);
extern void func_00023780(void *destination, u32 size);
extern void func_001F0F6C(void *node);
extern void func_001F102C(void *node);
extern void func_001F114C(void *actor);
extern u8 class_get_leadership(int primary_class, int secondary_class);
extern void func_00207658(int *sources, int *contexts, int *flag8s, int *flag10s, int *variants, u32 count);
extern void func_002073CC(int kind, int param);
extern int battle_class_has_status_immunity(int primary_class, int secondary_class, int mode);
extern void battle_load_lookup_tables(void);
extern void battle_free_lookup_tables(void);
void bzero(void *destination, int bytes);
void *func_00001330(unsigned int);
void *func_000016C4(void *p);
u32 D_8009DAF4(u32 id);
void *D_8009DBB8(void *dst, unsigned int id);
u32 func_0000ABE0(const u8 *p);
u32 func_0000A510(u8 *dst, const u8 *src);

unsigned char battle_formation_row_to_rank(int index);
unsigned short battle_actor_find_weapon(void *object);
void *battle_roster_lookup_actor(unsigned int actor_index);
static inline u8 *func_0020F2A8(s32 a, s32 x, s32 y, s32 z);
s32 func_0020D444(s32 a, s32 b);
void func_0020FC7C(BattleRosterRecord *actor);

void func_0020BCE0(void) {
    D_801D0810 = &D_801CFC74;
}

s32 func_0020BCF4(void) {
    if (D_801D0810->f0 != ((void *)0)) {
        return D_801D0810->f0();
    }
    return 1;
}

void func_0020BD2C(s32 frame_address) {
    if (D_801D0810->f1 != ((void *)0)) {
        D_801D0810->f1(frame_address);
    }
}

void func_0020BD5C(s32 selector) {
    if (D_801D0810->f2 != ((void *)0)) {
        D_801D0810->f2(selector);
    }
}

void func_0020BD8C(s32 value)
{
    Callback callback = (*(BattleCallbacks **)0x801D0810)->f3;

    if (callback != 0) {
        callback((s16)value);
    } else {
        D_801CFC70 = 0;
    }
}

void func_0020BDCC(s16 value, s32 argument) {
    if (D_801D0810->f4 != ((void *)0)) {
        D_801D0810->f4(value, argument);
    }
}

s32 func_0020BDFC(BattleRosterRecord *u) {
    u8 a;
    u8 k;
    u8 t;
    if (D_801D0810->f5 != ((void *)0)) {
        return D_801D0810->f5(u);
    }
    if (u->primary_class_id.word == 0x101) {
        return u->element;
    }
    a = (unsigned char)D_8016E230((unsigned char)(u->primary_class_id.word),(unsigned char)(u->secondary_class_id.word),(unsigned char)(battle_formation_row_to_rank(u->formation_row)));
    k = (unsigned char)D_8016E458((unsigned char)(a));
    if ((u8)(k - 3) < 2 || k == 5) {
        if ((u8)(a - 0x31) < 2) {
            return u->element;
        }
        if (a == 0x91) {
            t = (unsigned char)D_8016F5E0((unsigned short)(battle_actor_find_weapon(u)));
            if (t >= 15) {
                return u->element;
            }
            return t;
        }
        D_8016E50C(&a,(unsigned char)(u->primary_class_id.word),(unsigned char)(u->secondary_class_id.word),(unsigned char)(a),(unsigned char)(u->element),(unsigned short)(u->equipment_slot_0),(unsigned short)(u->equipment_slot_1),(unsigned short)(u->equipment_slot_2),(unsigned short)(u->equipment_slot_3));
    }
    return D_8016E470(a, u->equipment_slot_0, u->equipment_slot_1, u->equipment_slot_2, u->equipment_slot_3);
}

int battle_formation_column_to_world_z(int arg0) {
    return (arg0 - 1) * 0x26;
}

int battle_formation_row_to_world_x(int arg0) {
    return (arg0 - 4) * 0x26;
}

int func_0020BF6C(void)
{
    return *(unsigned char *)0x801976D8 & 0x40;
}

int func_0020BF7C(void)
{
    return *(unsigned char *)0x801976D8 & 8;
}

int func_0020BF8C(void)
{
    return *(unsigned short *)0x80197B60;
}

int func_0020BF98(void)
{
    return *(unsigned char *)0x80197B62;
}

u8 func_0020BFA4(BattleUnit *u) {
    BattleSideSource *p;
    if (u == ((void *)0)) {
        return 0;
    }
    p = battle_actor_is_side_zero(u) ? &g_battle_side0_source : (&g_battle_side0_source + 1);
    return p->flags & 2;
}

int func_0020BFE4(void) {
    return *(unsigned char *)0x800E9C12 == 1;
}

inline int battle_actor_is_side_one(void *record)
{
    if (record == 0) {
        return 0;
    }

    return (((BattleRosterRecord *)record)->battle_flags >> 8) & 1;
}

int battle_actor_is_side_zero(void *object)
{
    if (object == 0) {
        return 0;
    }

    return ((((BattleRosterRecord *)object)->battle_flags >> 8) ^ 1) & 1;
}

int battle_actor_has_flag_10(void *object)
{
    if (object == 0) {
        return 0;
    }

    return (((BattleRosterRecord *)object)->battle_flags >> 10) & 1;
}

static inline int battle_actor_is_side_zero_inline(void *record) {
    if (record == ((void *)0)) {
        return 0;
    }

    return ((((BattleRosterRecord *)record)->battle_flags >> 8) ^ 1) & 1;
}

s32 func_0020C050(u8 a, u8 b) {
    return battle_actor_is_side_zero_inline(battle_roster_lookup_actor(a)) ^ battle_actor_is_side_zero_inline(battle_roster_lookup_actor(b));
}

inline s32 battle_actor_has_flag_12(void *record) {
    BattleRosterRecord *u = record;
    if (u == ((void *)0)) {
        return 0;
    }
    return (u->battle_flags >> 12) & 1;
}

inline int battle_actor_has_flag_9(void *record)
{
    if (record == 0) {
        return 0;
    }
    return (((const BattleRosterRecord *)record)->battle_flags >> 9) & 1;
}

inline s32 battle_actor_secondary_class_is_one(void *record) {
    if (record == ((void *)0)) {
        return 0;
    }
    return ((const BattleRosterRecord *)record)->secondary_class_id.word == 1;
}

/* The roster views share the owner-context word at +0x4C. */
s32 func_0020C120(void *row)
{
    s32 ownerContext;
    s32 paired;

    if (row == 0) {
        return 0;
    }
    ownerContext = ((const BattleRosterRecord *)row)->secondary_class_id.word;
    /* Keep the null return and the ordinary-context default separate for KMC. */
    paired = 0;
    /* Retail evaluates the first two equality tests before branching. */
    if (((ownerContext == 10) | (ownerContext == 25)) || ownerContext == 123) {
        paired = 1;
    }
    return paired;
}

int battle_actor_secondary_class_is_71_or_72(BattleRosterRecord *record)
{
    if (record == 0) {
        return 0;
    }
    return (unsigned int)record->secondary_class_id.word - 0x47U < 2U;
}

/* Whether value is one of 0x2D to 0x30. */
s32 func_0020C180(s32 value)
{
    s32 result = 0;

    if ((u32)(value - 0x2D) < 2 || value == 0x2F || value == 0x30) {
        result = 1;
    }
    return result;
}

/* Keep the argument as the row carrier; a pointer local changes KMC null-branch layout. */
s32 battle_actor_secondary_class_is_45_to_48(void *u) {
    s32 c;
    s32 r;
    if (u == ((void *)0)) {
        return 0;
    }
    c = ((BattleRosterRecord *)u)->secondary_class_id.word;
    r = 0;
    if ((u32)(c - 45) < 2 || c == 47) {
        r = 1;
    } else if (c == 48) {
        r = 1;
    }
    return r;
}

s32 func_0020C1F8(BattleUnit *u) {
    if (u == ((void *)0)) {
        return 0;
    }
    return (u32)(u->cls - 2) < 0x22;
}

s32 func_0020C214(BattleUnit *u) {
    s32 c;
    s32 r;
    if (u == ((void *)0)) {
        return 0;
    }
    c = u->cls;
    r = 0;
    if ((u32)(c - 56) < 13) {
        r = 1;
    } else if (c == 164) {
        r = 1;
    }
    return r;
}

s32 func_0020C24C(void *record) {
    BattleUnit *u;
    s32 c;
    s32 r;
    if (record == ((void *)0)) {
        return 0;
    }
    u = record;
    c = u->unk48;
    r = 0;
    if ((u32)(c - 135) < 2) {
        r = 1;
    } else if (c == 161) {
        r = 1;
    }
    return r;
}

s32 func_0020C284(void *record) {
    if (record == ((void *)0)) {
        return 0;
    }
    return D_8016DE1C(((const BattleRosterRecord *)record)->primary_class_id.bytes.low, ((const BattleRosterRecord *)record)->secondary_class_id.bytes.low) == 2;
}

inline s32 battle_actor_is_absent_or_has_flag_0(void *u) {
    if (u == ((void *)0)) {
        return 1;
    }
    return (((BattleRosterRecord *)u)->battle_flags) & 1;
}

s32 battle_actor_has_flag_5(void *record) {
    BattleRosterRecord *u = record;
    if (u == ((void *)0)) {
        return 0;
    }
    return (u->battle_flags >> 5) & 1;
}

s32 battle_actor_has_flag_3(void *record) {
    if (record == ((void *)0)) {
        return 0;
    }
    return (((const BattleRosterRecord *)record)->battle_flags >> 3) & 1;
}

s32 battle_actor_has_flag_2(void *record) {
    if (record == ((void *)0)) {
        return 0;
    }
    return (((const BattleRosterRecord *)record)->battle_flags >> 2) & 1;
}

inline int battle_actor_has_flag_1(void *record)
{
    if (record == 0) {
        return 0;
    }
    return (((const BattleRosterRecord *)record)->battle_flags >> 1) & 1;
}

s32 battle_actor_has_flag_4(void *record) {
    BattleRosterRecord *u = record;
    if (u == ((void *)0)) {
        return 0;
    }
    return (u->battle_flags >> 4) & 1;
}

/* Whether value is one of 0x20 to 0x23, or 0x67. */
s32 func_0020C364(s32 value)
{
    s32 result = 0;

    if ((u32)(value - 0x20) < 2 || value == 0x22) {
        result = 1;
    } else if (value == 0x23 || value == 0x67) {
        result = 1;
    }
    return result;
}

int func_0020C3A8(int value)
{
    return value == 0xC;
}

/* Keep the argument as the row carrier; a pointer local enlarges the KMC frame. */
s32 func_0020C3B4(void *u) {
    s32 r;
    if ((u8)(func_00195410_helper(((BattleRosterRecord *)u)->equipment_slot_0) - 14) < 2) {
        r = 1;
    } else if ((u8)(func_00195410_helper(((BattleRosterRecord *)u)->equipment_slot_1) - 14) < 2) {
        r = 1;
    } else if ((u8)(func_00195410_helper(((BattleRosterRecord *)u)->equipment_slot_2) - 14) < 2) {
        r = 1;
    } else {
        r = (u8)(func_00195410_helper(((BattleRosterRecord *)u)->equipment_slot_3) - 14) < 2;
    }
    return r;
}

unsigned short battle_actor_find_weapon(void *object)
{
    unsigned short *fields = (unsigned short *)object;

    return equipment_find_weapon(fields[0x1B], fields[0x1C], fields[0x1D], fields[0x1E]);
}

/* Look up one of the 20 scene roster slots with a nonzero primary class word. */
void *battle_roster_lookup_actor(unsigned int actor_index)
{
    unsigned int roster_byte_offset;
    unsigned char *scene_bytes;

    if (actor_index >= 20) {
        goto fail;
    }

    scene_bytes = (unsigned char *)g_battle_scene_context;
    roster_byte_offset = actor_index * 0xF8;
    if (((BattleRosterRecord *)(scene_bytes + roster_byte_offset + 0x1C4))->primary_class_id.word == 0) {
        goto fail;
    }

    return &scene_bytes[roster_byte_offset + 0x1C4];

fail:
    return 0;
}

void func_0020C4B8(int x, int y, int z, int *outX, int *outY)
{
    float output[2];
    float point[3];
    float matrix[4][4];
    float first[3];
    float second[3];
    float third[3];
    DrawMatrix scaleMatrix;
    DrawMatrix translationMatrix;
    DrawMatrix combinedMatrix;
    float scale;

    guTranslate(&translationMatrix, (float)x, (float)y, (float)z);
    guScale(&scaleMatrix, 0.63f, 0.63f, 0.63f);
    func_00028740(&scaleMatrix, &translationMatrix, &translationMatrix);
    func_00023018(&combinedMatrix, *(float *)0x801CE8EC,
                 *(float *)0x801CE8F0, *(float *)0x801CE8F4);
    func_00028740(&combinedMatrix, &translationMatrix, &scaleMatrix);
    scale = *(float *)0x801D06FC;
    guScale(&translationMatrix, scale, scale, scale);
    func_00028740(&scaleMatrix, &translationMatrix, &combinedMatrix);
    /* Chained stores retain the shared floating zero across guMtxL2F.
     * Separate assignments instead use integer zero stores in this compiler.
     */
    output[0] = output[1] = 0.0f;
    point[0] = point[2] = 0.0f;
    point[1] = 30.0f;
    guMtxL2F(matrix, &combinedMatrix);
    first[0] = *(float *)0x801D0730;
    first[1] = *(float *)0x801D083C;
    first[2] = *(float *)0x801D0700;
    second[0] = *(float *)0x801D0720;
    second[1] = *(float *)0x801D072C;
    second[2] = *(float *)0x801D0704;
    third[2] = third[0] = 0.0f;
    third[1] = 1.0f;
    func_00210200(output, point, matrix, first, second, third,
                  *(float *)0x801D0710);
    if (outX != 0) {
        *outX = (int)output[0];
    }
    if (outY != 0) {
        *outY = 240 - (int)output[1];
    }
}

void func_0020C6C4(u8 *t, s32 *prev, s32 *last) {
    u8 c;
    u8 d1;
    u8 d2;
    s32 i = 0;
    u8 r;
    *last = 0;
    *prev = 0;
    for (;;) {
        r = func_002050AC((*(u32 *)((u8 *)(t) + (0))), (t[0x48] & 1) ? 0x58 : 0x26, i, &c, &d1, &d2);
        if (r == 0) {
            break;
        }
        i++;
        if (r == 1) {
            *prev = *last;
            *last = c;
        }
    }
}

static inline BattleRosterRecord *battle_roster_lookup_actor_inline(u32 actor_index) {
    u8 *scene_bytes = (u8 *)g_battle_scene_context;
    s32 roster_byte_offset;
    if (actor_index < 20) {
        roster_byte_offset = actor_index * 0xF8;
        if (((BattleRosterRecord *)(scene_bytes + roster_byte_offset + 0x1C4))->primary_class_id.word != 0) {
            return (BattleRosterRecord *)(scene_bytes + (roster_byte_offset + 0x1C4));
        }
    }
    return ((void *)0);
}

BattleRosterRecord *battle_roster_find_first_side_one_with_flag_9(void) {
    s32 actor_index;
    BattleRosterRecord *actor;
    for (actor_index = 0; actor_index < 20; actor_index++) {
        actor = battle_roster_lookup_actor_inline(actor_index);
        if (battle_actor_is_side_one(actor) && battle_actor_has_flag_9(actor)) {
            return actor;
        }
    }
    return ((void *)0);
}

BattleRosterRecord *battle_roster_find_first_side_zero_with_flag_9(void) {
    s32 actor_index;
    BattleRosterRecord *actor;
    for (actor_index = 0; actor_index < 20; actor_index++) {
        actor = battle_roster_lookup_actor_inline(actor_index);
        if (battle_actor_is_side_zero_inline(actor) && battle_actor_has_flag_9(actor)) {
            return actor;
        }
    }
    return ((void *)0);
}

/* Find the first actor with battle flag bit 8 set. */
BattleUnit *battle_roster_find_first_side_one(void) {
    s32 actor_index;
    BattleUnit *actor;
    for (actor_index = 0; actor_index < 20; actor_index++) {
        actor = (BattleUnit *)battle_roster_lookup_actor_inline(actor_index);
        if (battle_actor_is_side_one(actor)) {
            return actor;
        }
    }
    return ((void *)0);
}

static inline int actor_has_secondary_class_one(BattleRosterRecord *actor)
{
    if (!actor) {
        return 0;
    }
    return actor->secondary_class_id.word == 1;
}

/* Initialize a battle actor from a scenario roster member. */
void battle_roster_init_actor_from_scenario_member(BattleRosterRecord *actor, int member_index)
{
    CharacterRecord *scenario_character = &g_scenario_character_records[member_index];
    u32 secondary_class_id;

    func_80093380(actor, sizeof(*actor));
    actor->primary_class_id.word = scenario_character->primary_class_id;
    secondary_class_id = scenario_character->secondary_class_id;
    actor->member_index = member_index;
    actor->secondary_class_id.word = secondary_class_id;
    actor->level = scenario_character->level;
    actor->element = scenario_character->element;
    actor->max_hp = scenario_character->max_hp;
    actor->hp = scenario_character->hp;
    actor->strength = scenario_character->strength;
    actor->vitality = scenario_character->vitality;
    actor->intelligence = scenario_character->intelligence;
    actor->mentality = scenario_character->mentality;
    actor->agility = scenario_character->agility;
    actor->dexterity = scenario_character->dexterity;
    actor->luck = scenario_character->luck;
    /* Keep a reference copy of the starting alignment. */
    actor->alignment = actor->reference_alignment = scenario_character->alignment;
    actor->equipment_slot_0 = scenario_character->equipment_slot_0;
    actor->equipment_slot_1 = scenario_character->equipment_slot_1;
    actor->equipment_slot_2 = scenario_character->equipment_slot_2;
    actor->equipment_slot_3 = scenario_character->equipment_slot_3;
    actor->fatigue = scenario_character->fatigue;
    if (actor_has_secondary_class_one(actor)) {
        actor->fatigue = 0;
    }
    if (scenario_character->status_flags & 2) {
        actor->battle_flags |= 0x200;
    }
    if (scenario_character->status_flags & 4) {
        actor->battle_flags |= 2;
    }
    actor->battle_flags |= 0x500;
}

void func_0020CA68(u8 *o, s32 k, s32 dx, s32 dy, s32 dz) {
    Fx20B *a;
    Fx20B *b;
    a = (Fx20B *)func_0020F2A8(((BattleRosterRecord *)o)->body_resource_key, (*(s32 *)((u8 *)(o) + (0x5C))) + dx, (*(s32 *)((u8 *)(o) + (0x60))) + dy,
                                          (*(s32 *)((u8 *)(o) + (0x64))) + dz);
    a->b14 = 0;
    ((BattleRosterRecord *)o)->primary_children[k] = a;
    b = (Fx20B *)func_0020F2A8(((BattleRosterRecord *)o)->body_resource_key, (*(s32 *)((u8 *)(o) + (0x5C))) + dx, (*(s32 *)((u8 *)(o) + (0x60))) + dy,
                                          (*(s32 *)((u8 *)(o) + (0x64))) + dz);
    b->b14 = 0;
    ((BattleRosterRecord *)o)->secondary_children[k] = b;
    b->owner = o;
    a->fn = func_001F7148;
    a->owner = o;
    b->fn = func_001F89B4;
    a->h34 = 0xFF;
    b->h34 = D_801CE8FC;
    a->w44 = b->w44 = ((BattleRosterRecord *)o)->body_resource_key;
    b->head = a;
    a->head = a;
}

void func_0020CB64(BattleUnit *u, BattleUnit *t) {
    u32 f;
    if (t != ((void *)0)) {
        if (u != t) {
            if (t->cls == 33) {
                f = t->flags;
                if (!(f & 1)) {
                    if (!((f >> 1) & 1)) {
                        u->actsMax = (u8)D_8016E338((u8)u->unk48, (u8)u->cls, battle_formation_row_to_rank(u->unk58)) + 1;
                    }
                }
            }
        }
    }
}

static __inline__ int flag8(SupplementActor *actor)
{
    return actor ? (actor->flags >> 8) & 1 : 0;
}

static __inline__ int flag8clear(SupplementActor *actor)
{
    if (!actor) return 0;
    return ((actor->flags >> 8) ^ 1) & 1;
}

static __inline__ int flag1(SupplementActor *actor)
{
    if (!actor) return 0;
    return (actor->flags >> 1) & 1;
}

static __inline__ int kind1(SupplementActor *actor)
{
    if (!actor) return 0;
    return actor->secondary_class_id == 1;
}

static __inline__ int offset_kind(SupplementActor *actor)
{
    if (!actor) return 0;
    {
        int value = actor->secondary_class_id;
        int result = 0;
        if (((value == 0xA) | (value == 0x19)) || value == 0x7B) result = 1;
        return result;
    }
}

#define set_pair_mode(slots, number) { \
    SupplementChild *first = (slots)->child0; \
    SupplementChild *second = (slots)->child3; \
    int value = (number); \
    second->field_8C = value; \
    first->field_8C = value; \
}

/* Coordinate additions retain the low 32 bits before the signed call ABI. */
#define COORD(field, delta) ((int)((u32)actor->field + (u32)(delta)))

static __inline__ SupplementChild *allocate_child(int resource, int x, int y, int z)
{
    SupplementChild *child = (SupplementChild *)func_0020F2A8(resource, x, y, z);
    child->field_14 = 0;
    return child;
}

static __inline__ void finish_pair(SupplementActor *actor,
    SupplementChild *primary, SupplementChild *secondary,
    BattleChildCallback primary_callback, BattleChildCallback secondary_callback,
    int primary_effect_factor, int secondary_effect_factor)
{
    secondary->actor = actor;
    primary->actor = actor;
    primary->callback = primary_callback;
    secondary->callback = secondary_callback;
    primary->field_34 = primary_effect_factor;
    secondary->field_34 = secondary_effect_factor;
    secondary->resource = actor->resource;
    primary->resource = secondary->resource;
    secondary->primary = primary;
    primary->primary = primary;
}

/* The loop keeps the primary callback as a parameter and the other constants
 * local to preserve the measured temporary lifetimes. */
static __inline__ void finish_loop_pair(SupplementActor *actor,
    SupplementChild *primary, SupplementChild *secondary,
    BattleChildCallback primary_callback,
    int secondary_effect_factor)
{
    secondary->actor = actor;
    primary->actor = actor;
    primary->callback = primary_callback;
    secondary->callback = func_001F89B4;
    primary->field_34 = 255;
    secondary->field_34 = secondary_effect_factor;
    secondary->resource = actor->resource;
    primary->resource = secondary->resource;
    secondary->primary = primary;
    primary->primary = primary;
}

#define FINISH_PAIR() finish_pair(actor, primary, secondary, func_001F7148, func_001F89B4, 255, secondary_effect_factor)

/* Both calls reload actor coordinates; a shared captured position would hide
 * the allocator's opportunity to change them between calls. */
#define ALLOC_PAIR(slot, dx, dy, dz) { \
    SupplementChild *primary, *secondary; \
    int secondary_effect_factor; \
    primary = allocate_child(actor->resource, COORD(x, dx), COORD(y, dy), COORD(z, dz)); \
    ((SupplementChild **)actor)[(slot)] = primary; \
    secondary = allocate_child(actor->resource, COORD(x, dx), COORD(y, dy), COORD(z, dz)); \
    secondary_effect_factor = D_801CE8FC; \
    ((SupplementChild **)actor)[(slot) + 3] = secondary; \
    FINISH_PAIR(); \
}

/* Populate an actor's position, class resources, equipment defaults and child pairs. */
void func_0020CBDC(BattleRosterRecord *record, int mode)
{
    SupplementActor *actor = (SupplementActor *)record;
    int screen_x, screen_y;
    int formation_row = actor->formation_row;
    int primary_class_id = actor->primary_class_id;
    int secondary_class_id = actor->secondary_class_id;
    int formation_column = actor->formation_column;
    int action_limit, secondary_effect_factor;
    SupplementChild *primary, *secondary;
    SupplementChild **cursor, **end;

    action_limit = class_get_row_attack_count((unsigned char)primary_class_id, (unsigned char)secondary_class_id,
                            (unsigned char)battle_formation_row_to_rank(formation_row));
    actor->x = (int)(((u32)formation_row - 4u) * 38u);
    actor->action_limit = (unsigned char)action_limit;
    actor->field_AC = 255;
    actor->field_AB = 255;
    actor->z = (int)(((u32)formation_column - 1u) * 38u);
    actor->y = (int)func_001BC35C(*(short *)((unsigned char *)actor + 0x5E),
                                 (short)actor->z);
    actor->resource = func_002015C8(primary_class_id, secondary_class_id, flag8(actor), flag8(actor));
    if (!actor->equipment_slot_0) actor->equipment_slot_0 = class_get_default_equipment_slot_0((unsigned char)primary_class_id, (unsigned char)secondary_class_id);
    if (!actor->equipment_slot_1) actor->equipment_slot_1 = class_get_default_equipment_slot_1((unsigned char)primary_class_id, (unsigned char)secondary_class_id);
    if (!actor->equipment_slot_2) actor->equipment_slot_2 = class_get_default_equipment_slot_2((unsigned char)primary_class_id, (unsigned char)secondary_class_id);
    if (!actor->equipment_slot_3) actor->equipment_slot_3 = class_get_default_equipment_slot_3((unsigned char)primary_class_id, (unsigned char)secondary_class_id);
    func_0020C4B8(actor->x, actor->y, actor->z, &screen_x, &screen_y);
    actor->screen_x = screen_x;
    actor->screen_y = screen_y;

    if (kind1(actor)) {
        int pair_index = 0;
        int pair_count = func_0020D444(actor->hp, actor->max_hp);
        while (pair_index < pair_count) {
            /* Shared indexed addresses retain one cursor per array. */
            const int *offsets = D_801CEDFC + pair_index * 2;
            SupplementActor *slots = (SupplementActor *)((unsigned char *)actor + pair_index * 4);
            SupplementChild *primary, *secondary;
            int secondary_effect_factor;
            int dx = offsets[0], dz = offsets[1];
            primary = allocate_child(actor->resource, COORD(x, dx), actor->y, COORD(z, dz));
            slots->child0 = primary;
            secondary = allocate_child(actor->resource, COORD(x, dx), actor->y, COORD(z, dz));
            secondary_effect_factor = D_801CE8FC;
            slots->child3 = secondary;
            finish_loop_pair(actor, primary, secondary, func_001F7148, secondary_effect_factor);
            if (!mode) {
                set_pair_mode(slots, 2);
            }
            pair_index++;
        }
    } else if (offset_kind(actor)) {
        SupplementChild *primary, *secondary;
        int dx, dz;
        if (flag8clear(actor)) { dx = -8; dz = 8; }
        else { dx = 8; dz = -8; }
        ALLOC_PAIR(0, 0, 0, 0);
        ALLOC_PAIR(1, dx, 0, dz);
        set_pair_mode((SupplementActor *)((unsigned char *)actor + 4), 3);
    } else if (actor->primary_class_id == 0x87) {
        if (!mode) {
            ALLOC_PAIR(0, 0, 0, 0);
        } else {
            int previous_world_z = actor->z;
            actor->z = (int)((u32)previous_world_z + 10u);
            primary = allocate_child(actor->resource, COORD(x, 1), COORD(y, 57),
                                    (int)((u32)previous_world_z + 48u));
            actor->child0 = primary;
            secondary = allocate_child(actor->resource, COORD(x, 1), COORD(y, 57), COORD(z, 38));
            secondary_effect_factor = D_801CE8FC;
            actor->child3 = secondary;
            FINISH_PAIR();
            actor->child0->field_8C = 1;
            ALLOC_PAIR(1, 1, 57, -38);
            actor->child1->field_8C = 1;
            actor->flags |= 0x1000;
        }
        actor->flags |= 0x800;
    } else {
        int kind = actor->primary_class_id;
        if (kind == 0x88) goto shifted_pair;
        if (kind != 0xA1) goto base_pair;
shifted_pair:
        ALLOC_PAIR(0, 0, 0, 0);
        ALLOC_PAIR(1, -38, 0, 0);
        actor->child1->field_8C = 1;
        actor->flags |= 0x800;
        goto children_done;
base_pair:
        ALLOC_PAIR(0, 0, 0, 0);
        set_pair_mode(actor, 2);
    }
children_done:
    /* Retained slots participate even when this branch created fewer pairs. */
    cursor = (SupplementChild **)actor;
    end = cursor + 3;
    do {
        if (*cursor) {
            int selected = flag1(actor);
            func_001F0E64((struct Func001F0E64Record *)((unsigned char *)*cursor + 0x44),
                           selected ? 38u : 0u);
        }
        cursor++;
    } while (cursor < end);
}

unsigned char battle_formation_row_to_rank(int index)
{
    return *(unsigned char *)((signed char *)(index + 0x801D0000) - 0x374);
}

s32 func_0020D444(s32 a, s32 b) {
    s32 q = b / 3;
    s32 n = 0;
    while (a > 0) {
        a -= q;
        n++;
    }
    a = 3;
    if (n < 4) {
        a = n;
    }
    return a;
}

s32 func_0020D490(s32 a, s32 b) {
    s32 q;
    q = a / 3;
    if (b == 3) {
        return a;
    } else {
        return q * b;
    }
}

static __inline__ int is_secondary_class_one(BattleRosterRecord *actor)
{
    if (!actor) return 0;
    return actor->secondary_class_id.word == 1;
}

static __inline__ int active_groups(int hp, int max_hp)
{
    int third = max_hp / 3;
    int groups = 0;
    int capped;

    while (hp > 0) {
        hp -= third;
        groups++;
    }
    capped = 3;
    if (groups < 4) capped = groups;
    groups = capped;
    return groups;
}

static __inline__ int group_capacity(int max_hp, int groups)
{
    int third = max_hp / 3;
    if (groups == 3) return max_hp;
    return third * groups;
}

int func_0020D4C8(void *record, int amount)
{
    BattleRosterRecord *actor = record;
    int cap;

    if (is_secondary_class_one(actor)) {
        int max_hp = actor->max_hp;
        int groups = active_groups(actor->hp, max_hp);
        cap = group_capacity(max_hp, groups);
    } else {
        cap = actor->max_hp;
    }
    if (cap < actor->hp + amount) amount = cap - actor->hp;
    return amount;
}

static __inline__ int bounds_flag(SupplementBoundsRecord *record, int bit)
{
    if (!record) return 0;
    return (record->flags >> bit) & 1;
}

int func_0020D590(SupplementBoundsRecord *record)
{
    CombatPoseBounds bounds;
    unsigned char output;
    u32 index = 0;
    u32 result;
    if (record->field_48 == 0x101) return 0x26;
    for (;;) {
        result = func_00204F34(record->field_48, record->field_4C,
                              bounds_flag(record, 10), bounds_flag(record, 8),
                              0, index, &output, 0, 0);
        if ((unsigned char)result == 1) break;
        index++;
    }
    bounds = func_00205378(record->resource, output);
    return (int)(0u - (u32)bounds.low08);
}

/* Find the roster index of the first eligible actor at this formation position. */
s32 battle_roster_find_actor_index_at_position(u32 formation_column, s32 formation_row) {
    s32 actor_index;
    BattleRosterRecord *actor;
    if (formation_column >= 3 || formation_row < 0) {
        return -1;
    }
    if (formation_row >= 9) {
        return -1;
    }
    for (actor_index = 0; actor_index < 20; actor_index++) {
        actor = battle_roster_lookup_actor_inline(actor_index);
        if (actor != ((void *)0) && !(actor->battle_flags & 1) && actor->formation_column == formation_column && actor->formation_row == formation_row) {
            return actor_index;
        }
    }
    return -1;
}

s32 func_0020D6F8(void *first, void *second) {
    BattleRosterRecord *a = first;
    BattleRosterRecord *b = second;
    s32 r = a->formation_column > b->formation_column;
    if (battle_actor_is_side_one(a)) {
        r = !r;
    }
    return r;
}

/* Return the scene roster index for the supplied actor, or -1. */
s32 battle_roster_find_actor_index(void *actor) {
    s32 actor_index;
    BattleSceneContext *scene;
    if (actor == ((void *)0)) {
        return -1;
    }
    scene = g_battle_scene_context;
    for (actor_index = 0; actor_index < 20; actor_index++) {
        if (&scene->roster[actor_index] == actor) {
            return actor_index;
        }
    }
    return -1;
}

/* Return the first eligible actor at this formation position. */
void *battle_roster_find_actor_at_position(u32 formation_column, s32 formation_row) {
    s32 actor_index;
    BattleRosterRecord *actor;
    if (formation_column >= 3 || formation_row < 0) {
        return ((void *)0);
    }
    if (formation_row >= 9) {
        return ((void *)0);
    }
    for (actor_index = 0; actor_index < 20; actor_index++) {
        actor = battle_roster_lookup_actor_inline(actor_index);
        if (actor != ((void *)0) && !(actor->battle_flags & 1) && actor->formation_column == formation_column && actor->formation_row == formation_row) {
            return actor;
        }
    }
    return ((void *)0);
}

s32 func_0020D814(void *record) {
    if (battle_actor_is_side_zero_inline(record)) {
        return *(s32 *)((u8 *)g_battle_scene_context + 0x1C0);
    }
    return g_squad_records[(&g_battle_side0_source)[1].squad_index].field_17;
}

/* Initialize a battle actor from an Army roster member, including experience. */
void battle_roster_init_actor_from_army_member(BattleRosterRecord *actor, s32 member_index)
{
    CharacterRecord56 *army_character;
    s32 secondary_class_id;
    s32 has_secondary_class_one;
    u8 alignment;

    army_character = &g_player_character_records[member_index];
    func_00023780(actor, sizeof(*actor));
    actor->primary_class_id.word = army_character->record.primary_class_id;
    secondary_class_id = army_character->record.secondary_class_id;
    actor->member_index = member_index;
    actor->secondary_class_id.word = secondary_class_id;
    actor->level = army_character->record.level;
    actor->element = army_character->record.element;
    actor->max_hp = army_character->record.max_hp;
    actor->hp = army_character->record.hp;
    actor->strength = army_character->record.strength;
    actor->vitality = army_character->record.vitality;
    actor->intelligence = army_character->record.intelligence;
    actor->mentality = army_character->record.mentality;
    actor->agility = army_character->record.agility;
    actor->dexterity = army_character->record.dexterity;
    actor->luck = army_character->record.luck;
    alignment = army_character->record.alignment;
    actor->reference_alignment = alignment;
    actor->alignment = alignment;
    actor->equipment_slot_0 = army_character->record.equipment_slot_0;
    actor->equipment_slot_1 = army_character->record.equipment_slot_1;
    actor->equipment_slot_2 = army_character->record.equipment_slot_2;
    actor->equipment_slot_3 = army_character->record.equipment_slot_3;
    actor->fatigue = army_character->record.fatigue;

    if (actor == 0) {
        has_secondary_class_one = 0;
    } else {
        has_secondary_class_one = actor->secondary_class_id.word == 1;
    }
    if (has_secondary_class_one) {
        actor->fatigue = 0;
    }
    if (army_character->record.status_flags & 2) {
        actor->battle_flags |= 0x200;
    }
    if (army_character->record.status_flags & 4) {
        actor->battle_flags |= 2;
    }
    actor->experience = army_character->experience;
}

int func_0020D9C4(void *descriptor)
{
    int i;
    for (i = 0; i < *(int *)((unsigned char *)g_battle_scene_context + 0x52BC); i++) {
        void *child = ((void **)((unsigned char *)descriptor + 0xC0))[i];
        BattleChildCallback callback = *(BattleChildCallback *)child;
        callback(child);
    }
    return 1;
}

int func_0020DA30(int position, float angle)
{
    u8 index = position;
    double boundary = D_801D05B0;
    if (angle >= boundary) {
        boundary = D_801D05B8;
        if (angle < boundary) return D_801CFC98[index];
    } else {
        boundary = D_801D05C0;
    }
    if (angle >= boundary) {
        boundary = D_801D05C8;
        if (angle < boundary) return D_801CFCA4[index];
    } else {
        boundary = D_801D05D0;
    }
    if (angle >= boundary && angle < D_801D05D8) return D_801CFCB0[index];
    return index;
}

/* Direct-address resident views (preserve zero symbol relocations). */
#define BATTLE_CLASH_DESCRIPTOR ((BattleClashDescriptor *)0x801976D8U)
#define BATTLE_SESSION_FLAGS (*(u16 *)0x80197B60U)
#define FORMATION_REMAP_TABLE_0 ((const u8 *)0x801CFC98U)
#define FORMATION_REMAP_TABLE_1 ((const u8 *)0x801CFCA4U)
#define FORMATION_REMAP_TABLE_2 ((const u8 *)0x801CFCB0U)

static inline void init_actor_from_player_character(BattleRosterRecord *actor,
                                                    CharacterRecord56 *character,
                                                    u32 member_index)
{
    CharacterRecord56 *source = character;
    u8 copied_alignment;
    int secondary_class_id;
    int is_secondary_class_one;

    func_00023780(actor, sizeof(*actor));
    actor->primary_class_id.word = source->record.primary_class_id;
    secondary_class_id = source->record.secondary_class_id;
    actor->member_index = member_index;
    actor->secondary_class_id.word = secondary_class_id;
    actor->level = source->record.level;
    actor->element = source->record.element;
    actor->max_hp = source->record.max_hp;
    actor->hp = source->record.hp;
    actor->strength = source->record.strength;
    actor->vitality = source->record.vitality;
    actor->intelligence = source->record.intelligence;
    actor->mentality = source->record.mentality;
    actor->agility = source->record.agility;
    actor->dexterity = source->record.dexterity;
    actor->luck = source->record.luck;
    copied_alignment = source->record.alignment;
    actor->reference_alignment = copied_alignment;
    actor->alignment = copied_alignment;
    actor->equipment_slot_0 = source->record.equipment_slot_0;
    actor->equipment_slot_1 = source->record.equipment_slot_1;
    actor->equipment_slot_2 = source->record.equipment_slot_2;
    actor->equipment_slot_3 = source->record.equipment_slot_3;
    actor->fatigue = source->record.fatigue;
    if (!actor) {
        is_secondary_class_one = 0;
    } else {
        is_secondary_class_one = actor->secondary_class_id.word == 1;
    }
    if (is_secondary_class_one) {
        actor->fatigue = 0;
    }
    if (source->record.status_flags & 2) {
        actor->battle_flags |= 0x200;
    }
    if (source->record.status_flags & 4) {
        actor->battle_flags |= 2;
    }
    actor->experience = source->experience;
}

/* Each search observes presence, side, and enable in their original order. */
static inline BattleRosterRecord *find_peer_leader(int inverse_side)
{
    u8 *base = (u8 *)g_battle_scene_context;
    u8 *scan = base;
    u32 search = 0;
    int search_offset = 0;

    do {
        BattleRosterRecord *peer = 0;
        int side;
        int enabled;

        if (search < 20) {
            int present = ((BattleRosterRecord *)(scan + 0x1C4))->primary_class_id.word;
            if (present) {
                int actor_offset = search_offset + 0x1C4;
                peer = (BattleRosterRecord *)(base + actor_offset);
            }
        }
        if (!peer) {
            side = 0;
        } else {
            side = ((peer->battle_flags >> 8) ^ inverse_side) & 1;
        }
        if (side) {
            if (!peer) {
                enabled = 0;
            } else {
                enabled = (peer->battle_flags >> 9) & 1;
            }
            if (enabled) {
                return peer;
            }
        }
        scan += sizeof(BattleRosterRecord);
        search++;
        search_offset += sizeof(BattleRosterRecord);
    } while ((int)search < 20);

    return 0;
}

static inline void apply_peer_attack_bonus(BattleRosterRecord *actor, int inverse_side)
{
    BattleRosterRecord *peer = find_peer_leader(inverse_side);

    if (!peer) {
        return;
    }
    if (actor == peer) {
        return;
    }
    if (peer->secondary_class_id.word != 0x21) {
        return;
    }
    if (peer->battle_flags & 1) {
        return;
    }
    if ((peer->battle_flags >> 1) & 1) {
        return;
    }

    actor->action_limit =
        (u8)class_get_row_attack_count(actor->primary_class_id.bytes.low,
                                       actor->secondary_class_id.bytes.low,
                                       battle_formation_row_to_rank(actor->formation_row) & 0xFF) + 1;
}

/* Queue submission consumes the pointer slots, not their target objects. */
static inline void submit_actor_child_slot(BattleRosterRecord *actor, int slot_index)
{
    if (actor->primary_children[slot_index]) {
        func_001F0F6C(actor->primary_children[slot_index]);
    }
    if (actor->secondary_children[slot_index]) {
        func_001F102C(actor->secondary_children[slot_index]);
    }
}

static inline BattleRosterRecord *scene_actor(u32 index, int offset)
{
    u8 *scene;

    if (index >= 20) {
        return 0;
    }
    scene = (u8 *)g_battle_scene_context;
    if (!((BattleRosterRecord *)(scene + offset + 0x1C4))->primary_class_id.word) {
        return 0;
    }
    return (BattleRosterRecord *)(scene + (offset + 0x1C4));
}

/* Keep the ordinal conversion: it retains GCC's unused predicate slot while
 * the zero-based caller counter shares its register with the later scans. */
static inline BattleRosterRecord *scene_actor_ordinal(u32 visit, int offset)
{
    u8 *scene;

    visit--;
    if (visit >= 20) {
        return 0;
    }
    scene = (u8 *)g_battle_scene_context;
    if (!((BattleRosterRecord *)(scene + offset + 0x1C4))->primary_class_id.word) {
        return 0;
    }
    return (BattleRosterRecord *)(scene + (offset + 0x1C4));
}

/* Adjacent half-open bands reuse the boundary already loaded on that path. */
static inline u8 remap_formation_token(float position, u8 input, const double *bands)
{
    double boundary = bands[0];

    if (position >= boundary) {
        boundary = bands[1];
        if (position < boundary) {
            return FORMATION_REMAP_TABLE_0[input];
        }
    } else {
        boundary = bands[2];
    }

    if (position >= boundary) {
        boundary = bands[3];
        if (position < boundary) {
            return FORMATION_REMAP_TABLE_1[input];
        }
    } else {
        boundary = bands[4];
    }

    if (position >= boundary && position < bands[5]) {
        return FORMATION_REMAP_TABLE_2[input];
    }

    return input;
}

static inline u8 token_column(u8 token)
{
    return (u32)token % 3;
}

static inline u8 token_row(u8 token)
{
    return (u32)token / 3;
}

static inline int actor_has_flag_9_inline(BattleRosterRecord *actor)
{
    if (!actor) {
        return 0;
    }
    return (actor->battle_flags >> 9) & 1;
}

void battle_roster_build_scene_actors(int selector)
{
    int sources[18];
    int contexts[18];
    u32 resources[18];
    int variants[18];
    int flag10s[18];
    int flag8s[18];
    int leadership_latch;
    int actor_count;
    int slot;
    int index;
    BattleRosterRecord *actor;
    SquadRecord *squad;
    CharacterRecord *member_record;
    BattleSoldierPool *soldier_pool;
    /* The member index, resource count and final roster counter reuse one word.
     * Keep the separate byte load for the character initializer argument. */
    u32 member_index_or_count;
    u8 token;
    u32 actor_or_resource_index;

    g_battle_scene_context->root_node.callback = func_0020D9C4;
    g_battle_scene_context->root_node.coord_x = -0x11D0;
    g_battle_scene_context->root_node.coord_y = -0x11D0;
    g_battle_scene_context->root_node.coord_z = -0x11D0;
    func_001F0F6C(&g_battle_scene_context->root_node);
    actor_count = 0;
    leadership_latch = 0;

    if (BATTLE_CLASH_DESCRIPTOR->terrain) {
        for (slot = 0; slot < 5; slot++) {
            u8 squad_index = BATTLE_CLASH_DESCRIPTOR->side1.squad_index;
            u8 member_index;
            u8 member_index_arg;

            squad = &g_squad_records[squad_index];
            member_index = squad->members[slot];
            if (member_index) {
                float position;

                actor = &g_battle_scene_context->roster[actor_count];
                if (squad_index < 30) {
                    member_record = &g_player_character_records[member_index].record;
                    soldier_pool = &g_player_soldier_pool;
                } else {
                    member_record = &g_scenario_character_records[member_index];
                    soldier_pool = &g_scenario_soldier_pool;
                }

                position = BATTLE_CLASH_DESCRIPTOR->side1.angle;
                token = remap_formation_token(position, squad->positions[slot], SIDE1_REMAP_BANDS);
                member_index_arg = squad->members[slot];
                member_index_or_count = member_index_arg;
                if (member_index_or_count < 100) {
                    if ((member_record->hp != 0) | (selector != 0)) {
                        if (BATTLE_CLASH_DESCRIPTOR->side1.squad_index < 30) {
                            init_actor_from_player_character(
                                actor, &g_player_character_records[member_index_or_count], member_index_or_count);
                        } else {
                            battle_roster_init_actor_from_scenario_member(actor, member_index_arg);
                        }
                        if (!g_battle_scene_context->field_6084 && (actor->battle_flags & 2)) {
                            func_00023780(actor, sizeof(*actor));
                            continue;
                        }
                        if (actor->primary_class_id.word == 0x87 ||
                            actor->primary_class_id.word == 0x88 ||
                            actor->primary_class_id.word == 0xA1) {
                            token = squad->positions[slot];
                        }
                        actor->battle_flags |= 0x500;
                        actor->formation_column = token_column(token);
                        actor->formation_row = token_row(token);
                        func_0020CBDC(actor, 0);
                        apply_peer_attack_bonus(actor, 0);
                        if (actor->primary_class_id.word == 0x87) {
                            for (index = 0; index < 3; index++) {
                                submit_actor_child_slot(actor, index);
                            }
                            actor_count++;
                            actor = &g_battle_scene_context->roster[actor_count];
                            battle_roster_init_actor_from_scenario_member(actor, squad->members[slot]);
                            actor->formation_column = token_column(token);
                            actor->formation_row = token_row(token);
                            func_0020CBDC(actor, 1);
                            actor->action_limit = 0;
                            actor->actions_used = 0;
                        }
                        if (actor_has_flag_9_inline(actor) &&
                            (class_get_leadership(actor->primary_class_id.bytes.low,
                                                  actor->secondary_class_id.bytes.low) & 0xFF) == 2) {
                            leadership_latch = 1;
                        }
                    }
                } else {
                    if (soldier_pool->hp[member_index_or_count - 100]) {
                        if (BATTLE_CLASH_DESCRIPTOR->side1.squad_index < 30) {
                            init_actor_from_player_character(actor, &g_player_character_records[0], 0);
                        } else {
                            battle_roster_init_actor_from_scenario_member(actor, 0);
                        }
                        if (!g_battle_scene_context->field_6084 && (actor->battle_flags & 2)) {
                            func_00023780(actor, sizeof(*actor));
                            continue;
                        }
                        actor->battle_flags |= 0x500;
                        actor->formation_column = token_column(token);
                        actor->formation_row = token_row(token);
                        actor->member_index = squad->members[slot];
                        actor->hp = soldier_pool->hp[actor->member_index - 100];
                        actor->max_hp = soldier_pool->max_hp;
                        if (soldier_pool->status_flags[actor->member_index - 100] & 4) {
                            actor->battle_flags |= 2;
                        }
                        func_0020CBDC(actor, leadership_latch);
                        apply_peer_attack_bonus(actor, 0);
                    }
                }
                for (index = 0; index < 3; index++) {
                    submit_actor_child_slot(actor, index);
                }
                actor_count++;
            }
        }
    }

    {
        int roster_index = actor_count;
        leadership_latch = 0;

        for (slot = 0; slot < 5; slot++) {
            u8 squad_index = BATTLE_CLASH_DESCRIPTOR->side0.squad_index;
            u8 member_index;
            u8 member_index_arg;

            squad = &g_squad_records[squad_index];
            member_index = squad->members[slot];
            if (member_index) {
                float position;

                if (BATTLE_SESSION_FLAGS & 0x8000) {
                    if (slot != 0) {
                        continue;
                    }
                }
                actor = &g_battle_scene_context->roster[roster_index];
                if (squad_index < 30) {
                    member_record = &g_player_character_records[member_index].record;
                    soldier_pool = &g_player_soldier_pool;
                } else {
                    member_record = &g_scenario_character_records[member_index];
                    soldier_pool = &g_scenario_soldier_pool;
                }

                position = BATTLE_CLASH_DESCRIPTOR->side0.angle;
                token = remap_formation_token(position, squad->positions[slot], SIDE0_REMAP_BANDS);
                member_index_arg = squad->members[slot];
                member_index_or_count = member_index_arg;
                if (member_index_or_count < 100) {
                    if ((member_record->hp != 0) | (selector != 0)) {
                        if (BATTLE_CLASH_DESCRIPTOR->side0.squad_index < 30) {
                            init_actor_from_player_character(
                                actor, &g_player_character_records[member_index_or_count], member_index_or_count);
                        } else {
                            battle_roster_init_actor_from_scenario_member(actor, member_index_arg);
                        }
                        if (!g_battle_scene_context->field_6084 && (actor->battle_flags & 2)) {
                            func_00023780(actor, sizeof(*actor));
                            continue;
                        }
                        actor->battle_flags &= ~0x500;
                        actor->formation_column = 2 - token_column(token);
                        actor->formation_row = 8 - token_row(token);
                        func_0020CBDC(actor, 0);
                        apply_peer_attack_bonus(actor, 1);
                        if (actor_has_flag_9_inline(actor) &&
                            (class_get_leadership(actor->primary_class_id.bytes.low,
                                                  actor->secondary_class_id.bytes.low) & 0xFF) == 2) {
                            leadership_latch = 1;
                        }
                    }
                } else {
                    if (soldier_pool->hp[member_index_or_count - 100]) {
                        if (BATTLE_CLASH_DESCRIPTOR->side0.squad_index < 30) {
                            init_actor_from_player_character(actor, &g_player_character_records[0], 0);
                        } else {
                            battle_roster_init_actor_from_scenario_member(actor, 0);
                        }
                        if (!g_battle_scene_context->field_6084 && (actor->battle_flags & 2)) {
                            func_00023780(actor, sizeof(*actor));
                            continue;
                        }
                        actor->battle_flags &= ~0x500;
                        actor->formation_column = 2 - token_column(token);
                        actor->formation_row = 8 - token_row(token);
                        actor->member_index = squad->members[slot];
                        actor->hp = soldier_pool->hp[actor->member_index - 100];
                        actor->max_hp = soldier_pool->max_hp;
                        if (soldier_pool->status_flags[actor->member_index - 100] & 4) {
                            actor->battle_flags |= 2;
                        }
                        func_0020CBDC(actor, leadership_latch);
                        apply_peer_attack_bonus(actor, 1);
                    }
                }
                for (index = 0; index < 3; index++) {
                    submit_actor_child_slot(actor, index);
                }
                roster_index++;
            }
        }
    }

    member_index_or_count = 0;
    {
        int sort_offset = 0;

        for (actor_or_resource_index = 0; actor_or_resource_index < 20;
             actor_or_resource_index++, sort_offset += sizeof(BattleRosterRecord)) {
            actor = scene_actor_ordinal(actor_or_resource_index + 1U, sort_offset);
            if (actor) {
                u32 key;
                u32 shift;
                int context;
                int variant;
                int flag10;
                int flag8;

                variant = equipment_find_weapon(actor->equipment_slot_0, actor->equipment_slot_1,
                                                actor->equipment_slot_2, actor->equipment_slot_3) & 0xFFFF;
                flag8 = (actor->battle_flags >> 8) & 1;
                flag10 = (actor->battle_flags >> 10) & 1;
                for (index = 0; index < member_index_or_count; index++) {
                    if (actor->primary_class_id.word == sources[index] && variant == variants[index] &&
                        flag10 == flag10s[index] && flag8 == flag8s[index]) {
                        break;
                    }
                }
                if (index < member_index_or_count) {
                    continue;
                }

                key = func_002015C8(actor->primary_class_id.word, actor->secondary_class_id.word, flag10, flag8);
                for (index = 0; index < member_index_or_count; index++) {
                    if (key < resources[index]) {
                        break;
                    }
                }
                for (shift = member_index_or_count; index < shift; shift--) {
                    sources[shift] = sources[shift - 1];
                    contexts[shift] = contexts[shift - 1];
                    resources[shift] = resources[shift - 1];
                    variants[shift] = variants[shift - 1];
                    flag10s[shift] = flag10s[shift - 1];
                    flag8s[shift] = flag8s[shift - 1];
                }
                sources[shift] = actor->primary_class_id.word;
                context = actor->secondary_class_id.word;
                member_index_or_count++;
                resources[shift] = key;
                variants[shift] = variant;
                flag10s[shift] = flag10;
                flag8s[shift] = flag8;
                contexts[shift] = context;
            }
        }
    }

    if (member_index_or_count) {
        actor_or_resource_index = 0;
        while (actor_or_resource_index < member_index_or_count) {
            u32 run = 1;

            /* Retail compares run with the total count even after actorIndex advances. */
            while (run < member_index_or_count &&
                   resources[actor_or_resource_index + run] == resources[actor_or_resource_index]) {
                run++;
            }
            func_00207658(sources + actor_or_resource_index, contexts + actor_or_resource_index,
                          flag8s + actor_or_resource_index, flag10s + actor_or_resource_index,
                          variants + actor_or_resource_index, run);
            actor_or_resource_index += run;
        }

        func_002073CC(5, 0);
        battle_load_lookup_tables();

        {
            int policy_offset;
            BattleRosterRecord *policy_actor;

            member_index_or_count = 0;
            policy_offset = 0;
            do {
                policy_actor = scene_actor(member_index_or_count, policy_offset);
                if (policy_actor && !((policy_actor->battle_flags >> 1) & 1) &&
                    !battle_class_has_status_immunity(policy_actor->primary_class_id.word, policy_actor->secondary_class_id.word, 4)) {
                    int side = battle_actor_is_side_zero(policy_actor);
                    BattleSideSource *side_setup = &g_battle_side1_source;

                    if (side) {
                        side_setup--;
                    }
                    if (side_setup->flags & 2) {
                        policy_actor->battle_flags |= 4;
                        func_0020FC7C(policy_actor);
                    }
                }
                member_index_or_count++;
                policy_offset += sizeof(BattleRosterRecord);
            } while ((int)member_index_or_count < 20);
        }

        battle_free_lookup_tables();

        {
            int update_offset;
            BattleRosterRecord *update_actor;

            actor_or_resource_index = 0;
            update_offset = 0;
            do {
                update_actor = scene_actor(actor_or_resource_index, update_offset);
                if (update_actor) {
                    index = 0;
                    do {
                        func_001F114C(update_actor);
                        index++;
                    } while (index < 10);
                }
                actor_or_resource_index++;
                update_offset += sizeof(BattleRosterRecord);
            } while ((int)actor_or_resource_index < 20);
        }
    }
}

void func_0020F0BC(void) {
    Node20B *n;
    s32 i;
    D_801D0834 = 16;
    n = func_00001330(0x8E0);
    D_801D0824 = n;
    g_battle_effect_pool = n;
    D_801D0708 = n + D_801D0834;
    for (i = 0; i < D_801D0834; i++) {
        n[i].c = 0;
        n[i].b = 0xFFFF;
        n[i].a = 0xFFFF;
    }
    for (i = 0; i < D_801D0834 - 1; i++) {
        g_battle_effect_pool[i].next = i + 1;
    }
    g_battle_effect_pool[i].next = 0xFFFF;
    bzero(D_801D0708, 0xA0);
    g_battle_effect_free_head = 0;
    g_battle_effect_active_tail = 0xFFFF;
    g_battle_effect_active_head = 0xFFFF;
}

void func_0020F1D8(void) {
    func_000016C4(D_801D0824);
}

void *func_0020F1FC(EffectPosition *effect, int kind, int x, int y, int z)
{
    effect->kind = kind;
    effect->position[0] = effect->initial[0] = x;
    effect->position[2] = effect->initial[2] = z;
    effect->position[1] = effect->initial[1] = y;
    effect->scaled[0] = x * 30;
    effect->scaled[2] = z * 30;
    effect->scaled[1] = y * 30;
    effect->color[0] = func_001FFBFC();
    effect->color[1] = func_001FFCC8();
    effect->color[2] = func_001FFDA4();
    effect->second_color[2] = 255;
    effect->second_color[1] = 255;
    effect->second_color[0] = 255;
    effect->flag = 0;
    return effect;
}

static inline u8 *func_0020F2A8(s32 a, s32 x, s32 y, s32 z) {
    u32 i;
    u8 *p;
    for (i = 0; i < 80; i++) {
        if ((*(s32 *)(((u8 *)g_battle_scene_context + i * 0xC0) + (0x153C))) == 0) {
            break;
        }
    }
    while (i >= 80) {
    }
    p = (u8 *)g_battle_scene_context + ((i * 0xC0) + 0x1524);
    bzero(p, 0xC0);
    (*(s32 *)((u8 *)(p) + (0x18))) = a;
    (*(s16 *)((u8 *)(p) + (0x1C))) = (*(s16 *)((u8 *)(p) + (0x28))) = x;
    (*(s16 *)((u8 *)(p) + (0x20))) = (*(s16 *)((u8 *)(p) + (0x2C))) = z;
    (*(s16 *)((u8 *)(p) + (0x1E))) = (*(s16 *)((u8 *)(p) + (0x2A))) = y;
    (*(s32 *)((u8 *)(p) + (4))) = x * 0x1E;
    (*(s32 *)((u8 *)(p) + (0xC))) = z * 0x1E;
    (*(s32 *)((u8 *)(p) + (8))) = y * 0x1E;
    (*(u8 *)((u8 *)(p) + (0x38))) = func_001FFBFC();
    (*(u8 *)((u8 *)(p) + (0x39))) = func_001FFCC8();
    (*(u8 *)((u8 *)(p) + (0x3A))) = func_001FFDA4();
    (*(u8 *)((u8 *)(p) + (0x3D))) = 0xFF;
    (*(u8 *)((u8 *)(p) + (0x3C))) = 0xFF;
    (*(u8 *)((u8 *)(p) + (0x3B))) = 0xFF;
    (*(u8 *)((u8 *)(p) + (0x37))) = 0;
    return p;
}

void func_0020F3D4(void)
{
    int roster_byte_offset;
    unsigned int actor_index;
    unsigned int clearIndex;
    unsigned char *actor;
    BattleSceneContext *scene_bytes;
    unsigned char *clear_primary_child;
    unsigned char *child;
    unsigned char *secondary_child;
    unsigned char **primary_slot;
    unsigned char **clear_primary_slot;
    unsigned int value;
    int count;

    actor_index = 0;
    roster_byte_offset = 0;
    do {
        actor = 0;
        if (actor_index < 20U) {
            value = (unsigned int)g_battle_scene_context;
            if (((BattleRosterRecord *)((unsigned char *)value + roster_byte_offset + 0x1C4))->primary_class_id.word != 0) {
                actor = (unsigned char *)value + (roster_byte_offset + 0x1C4);
            }
        }
        if (actor != 0) {
            func_001F114C(actor);
            primary_slot = (unsigned char **)actor;
            do {
                child = *primary_slot;
                if (child != 0) {
                    secondary_child = primary_slot[3];
                    if (secondary_child != 0) {
                        *(Func0020F3D4Block *)(secondary_child + 0x44) =
                            *(Func0020F3D4Block *)(child + 0x44);
                    }
                    child = *primary_slot;
                    if (child != 0) {
                        value = child[0x36];
                        if (value < child[0x37]) {
                            child[0x36] = value + 1;
                        }
                    }
                }
                primary_slot++;
            } while (primary_slot < (unsigned char **)(actor + 0xC));

            child = ((unsigned char **)actor)[6];
            if (child != 0) {
                value = child[0x36];
                if (value < child[0x37]) {
                    child[0x36] = value + 1;
                }
            }
            child = ((unsigned char **)actor)[7];
            if (child != 0) {
                value = child[0x36];
                if (value < child[0x37]) {
                    child[0x36] = value + 1;
                }
            }

            count = *(int *)(actor + 0xA0);
            if (count != 0) {
                count--;
                *(int *)(actor + 0xA0) = count;
                if (count == 0) {
                    clearIndex = 0;
                    clear_primary_slot = (unsigned char **)actor;
                    do {
                        clear_primary_child = *clear_primary_slot;
                        clearIndex++;
                        if (clear_primary_child != 0) {
                            *(short *)(clear_primary_child + 0x32) = 0;
                            *(short *)(clear_primary_child + 0x30) = 0;
                            *(short *)(clear_primary_child + 0x2E) = 0;
                        }
                        clear_primary_slot++;
                    } while (clearIndex < 3U);
                }
            }

            child = ((unsigned char **)actor)[6];
            if (child != 0 && *(short *)(child + 0x48) == 0) {
                *(int *)(child + 0x18) = 0;
                ((unsigned char **)actor)[6] = 0;
            }
            child = ((unsigned char **)actor)[7];
            if (child != 0 && *(short *)(child + 0x48) == 0) {
                *(int *)(child + 0x18) = 0;
                ((unsigned char **)actor)[7] = 0;
            }
        }
        actor_index++;
        roster_byte_offset += 0xF8;
    } while ((int)actor_index < 20);

    scene_bytes = g_battle_scene_context;
    scene_bytes->field_6080++;
}

void *func_0020F5B4(s32 id) {
    s32 size = D_8009DAF4(id);
    u8 *raw = resource_alloc_tree_scan(size);
    void *out;
    D_8009DBB8(raw, id);
    if (raw[2] == '-' && raw[3] == 'l' && raw[4] == 'h') {
        ResourceArchiveInput arc = D_801D0640.input;
        ResourceArchiveRequest req = D_801D0640.request;
        arc.buffer = raw;
        arc.size = size;
        boot_resource_archive_load_many(&arc, &req, 1);
        out = req.buffer;
    } else {
        out = func_00001330(func_0000ABE0(raw));
        func_0000A510(out, raw);
    }
    func_000016C4(raw);
    return out;
}

void *func_0020F6C4(s32 id, s32 k) {
    s32 *index = resource_alloc_tree_scan(D_8009DAF4(id));
    s32 size;
    u8 *raw;
    void *out;
    raw = (u8 *)index;
    D_8009DBB8(raw, id);
    {
        s32 e = index[k];
        func_000016C4(raw);
        size = D_8009DAF4(e);
        raw = resource_alloc_tree_scan(size);
        D_8009DBB8(raw, e);
    }
    if (raw[2] == '-' && raw[3] == 'l' && raw[4] == 'h') {
        ResourceArchiveInput arc = D_801D0640.input;
        ResourceArchiveRequest req = D_801D0640.request;
        arc.buffer = raw;
        arc.size = size;
        boot_resource_archive_load_many(&arc, &req, 1);
        out = req.buffer;
    } else {
        out = func_00001330(func_0000ABE0(raw));
        func_0000A510(out, raw);
    }
    func_000016C4(raw);
    return out;
}

s32 func_0020F80C(void) {
    s32 enemy = 0;
    s32 player = 0;
    s32 actor_index;
    BattleRosterRecord *u;
    for (actor_index = 0; actor_index < 20; actor_index++) {
        u = battle_roster_lookup_actor_inline(actor_index);
        if (battle_actor_is_absent_or_has_flag_0(u)) {
            continue;
        }
        if (battle_actor_has_flag_12(u)) {
            continue;
        }
        if (battle_actor_has_flag_1(u)) {
            continue;
        }
        if (battle_actor_is_side_zero_inline(u)) {
            player++;
        } else {
            enemy++;
        }
    }
    return (player == 0) | (enemy == 0);
}

s32 func_0020F8DC(void) {
    s32 actor_index;
    BattleRosterRecord *u;
    if (func_0020F80C()) {
        return 1;
    }
    for (actor_index = 0; actor_index < 20; actor_index++) {
        u = battle_roster_lookup_actor_inline(actor_index);
        if (battle_actor_is_absent_or_has_flag_0(u)) {
            continue;
        }
        if (battle_actor_has_flag_1(u)) {
            continue;
        }
        if (battle_actor_has_flag_12(u)) {
            continue;
        }
        if (u->actions_used < u->action_limit) {
            return 0;
        }
    }
    return 1;
}

s32 func_0020F9AC(s32 id) {
    SquadRecord *sq = &g_squad_records[g_battle_side0_source.squad_index];
    s32 i;
    for (i = 0; i < 10; i++) {
        if (sq->items[i] == id) {
            return 1;
        }
    }
    return 0;
}

void func_0020FA04(void *unit, s32 kind) {
    u8 *u = unit;
    u8 *p;
    if ((*(u8 * *)((u8 *)(u) + (0x18))) != ((void *)0)) {
        (*(s32 *)((u8 *)((*(u8 * *)((u8 *)(u) + (0x18)))) + (0x18))) = 0;
    }
    if ((*(u8 * *)((u8 *)(u) + (0x1C))) != ((void *)0)) {
        (*(s32 *)((u8 *)((*(u8 * *)((u8 *)(u) + (0x1C)))) + (0x18))) = 0;
    }
    if ((unsigned char)D_8016DE1C((unsigned char)(u[0x4B]),(unsigned char)(u[0x4F])) == 2) {
        kind += 12;
    }
    p = func_0020F2A8(5, 0, 0, 0);
    p[0x14] = 0;
    (*(s16 *)((u8 *)(p) + (0x34))) = 0xFF;
    (*(u8 * *)((u8 *)(p) + (0x40))) = u;
    p[0x8C] = 0;
    (*(u8 * *)((u8 *)(p) + (0x90))) = p;
    (*(s32 *)((u8 *)(p) + (0x44))) = (*(s32 *)((u8 *)(p) + (0x18)));
    *(Tint20B *)(p + 0x36) = *(Tint20B *)((*(u8 * *)((u8 *)(u) + (0))) + 0x36);
    (*(u8 * *)((u8 *)(u) + (0x18))) = p;
    func_001F0E64((Func001F0E64Record *)(p + 0x44), kind);
    p = func_0020F2A8(5, 0, 0, 0);
    p[0x14] = 0;
    (*(s16 *)((u8 *)(p) + (0x34))) = 0xFF;
    (*(u8 * *)((u8 *)(p) + (0x40))) = u;
    p[0x8C] = 0;
    (*(u8 * *)((u8 *)(p) + (0x90))) = p;
    (*(s32 *)((u8 *)(p) + (0x44))) = (*(s32 *)((u8 *)(p) + (0x18)));
    *(Tint20B *)(p + 0x36) = *(Tint20B *)((*(u8 * *)((u8 *)(u) + (0))) + 0x36);
    (*(u8 * *)((u8 *)(u) + (0x1C))) = p;
    func_001F0E64((Func001F0E64Record *)(p + 0x44), kind + 1);
}

static __inline__ int roster_flag(BattleRosterRecord *actor, int bit)
{
    if (!actor) return 0;
    return (actor->battle_flags >> bit) & 1;
}

void func_0020FC7C(BattleRosterRecord *actor)
{
    u32 child_pose_selector = 0;
    int action_code = 0;
    u32 child_index;
    if (roster_flag(actor, 3)) {
        action_code = 9;
        child_pose_selector = 0x20;
    } else if (!roster_flag(actor, 3) && roster_flag(actor, 2)) {
        action_code = 5;
        child_pose_selector = 0x22;
    } else if (!roster_flag(actor, 3) && !roster_flag(actor, 2) && roster_flag(actor, 4)) {
        action_code = 1;
        child_pose_selector = 0;
    }
    if (action_code) {
        func_0020FA04(actor, action_code);
        for (child_index = 0; child_index < 3; child_index++) {
            void *child = actor->primary_children[child_index];
            if (child) {
                func_001F0E64((struct Func001F0E64Record *)((unsigned char *)child + 0x44), child_pose_selector);
            }
        }
    }
}

/* Define these after use so KMC loads the named constants directly. */
static const double D_801D05B0 = 0.208;
static const double D_801D05B8 = 0.375;
static const double D_801D05C0 = 0.375;
static const double D_801D05C8 = 0.625;
static const double D_801D05D0 = 0.625;
static const double D_801D05D8 = 0.791;
static const double SIDE1_REMAP_BANDS[6] = { 0.208, 0.375, 0.375, 0.625, 0.625, 0.791 };
static const double SIDE0_REMAP_BANDS[6] = { 0.208, 0.375, 0.375, 0.625, 0.625, 0.791 };
static const ResourceArchiveTemplate D_801D0640 = { { 0 } };
