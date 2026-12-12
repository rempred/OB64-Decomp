#include "game/army_records.h"
#include "game/battle_clash.h"
#include "game/battle_record_flag.h"
#include "game/battle_roster_record.h"
#include "game/battle_scene.h"
#include "game/boot_command_stream.h"
#include "game/class_field_lookups.h"
#include "game/combat_selector.h"
#include "game/ovl04_window_records.h"
#include "game/ovl16_callbacks.h"
#include "game/ovl16_members.h"
#include "game/ovl16_task.h"
#include "game/scene_projection.h"
#include "game/sound_channel_services.h"
#include "game/sound_channel_table.h"

typedef BattleRosterRecord RosterRow;

typedef struct {
    u8 unk00[0x36];
    u16 items[4];
    u8 unk3E[2];
    u32 flags;
    u8 unk44[4];
    s32 unk48;
    s32 cls;
    u8 unk50[4];
    s32 unk54;
    s32 unk58;
    u8 unk5C[0x14];
    s32 actsMax;
} BattleUnit;

typedef float f32;

typedef struct {
    f32 x;
    f32 y;
} Scroll27;

typedef struct {
    u8 unk0[8];
    u8 unk8;
} Flags27A;

typedef struct {
    u32 w0;
    u32 w1;
} Gfx;

typedef struct {
    s32 m[16];
} Mtx27;

typedef struct {
    s16 v[8];
} Vtx27;

typedef struct {
    void *p0;
    void *p4;
    Mtx27 *mtx;
    void *pC;
    Vtx27 *vtx;
} FbSet27;

typedef struct {
    u8 *spr;
    u8 unk04[0x2C];
    u8 *spr2;
    u8 unk34[0x50];
    s16 transX;
    s16 transY;
    s16 scaleX;
    s16 scaleY;
    u8 unk8C[0x14];
} Battle27;

typedef struct {
    s16 vscale[4];
    s16 vtrans[4];
} Vp27;

typedef struct {
    Task27 *menu;
    Task27 *scroll;
} MenuChildren;

typedef struct {
    BattleRosterRecord *base;
    BattleRosterRecord *target;
    u8 source[2];
    u8 destination[2];
    s16 code;
} Effect;

typedef struct {
    u8 prefix[0x1C4];
    BattleRosterRecord first;
    BattleRosterRecord members[5];
} SceneRows;

extern BattleRosterRecord *D_8022D134[];
extern u8 D_80193BD3;

static s32 D_8022C5CC[] = {
    1, 5, 0, 6, 10, 10, 11, 10, 8, 12, 5, 11,
    10, 11, 11, 13, 11, 9, 15, 22, 15, 19, 16, 13,
    21, 11, 18, 15, 16, 16, 17, 14, 47, 25, 26, 24,
    30, 33, 8, 16, 15, 26, 28, 28, 4, 4, 5, 8,
    26, 5, 10, 13, 3, 15, 10, 8, 13, 13, 13, 13,
    14, 14, 19, 19, 19, 19, 20, 20, 13, 18, 13, 18,
    15, 20, 13, 18, 0, 15, 21, 26, 0, 0, 0, 14,
    19, 14, 20, 33, 32, 18, 19, 23, 23, 30, 26, 26,
    30,
};

extern BattleRosterRecord *D_8022D130[];
extern u8 D_801CA534[];
extern u8 g_player_character_records[];
extern Scroll27 D_801D0774;
extern s32 D_800C6D60;
extern s8 *D_800C47F0[];
extern u16 D_800E9BE4[];
extern u8 D_8022C5C4;
extern u8 D_801976DA;
extern u8 D_800E9C0A[];
extern f32 D_801CE8EC;
extern f32 D_801CE8F0;
extern f32 D_801CE8F4;
extern s32 D_801CEAB0;
extern Gfx *gTitleCardDisplayListCursor;
extern Battle27 D_801D0770;
extern u16 gCardMatrixCount;
extern u16 D_800E79E0;
extern Mtx27 *D_801969B0;
extern Vtx27 *D_80197178;
extern Vp27 D_8022C860;
extern Vp27 D_8022C870;
extern u8 D_801CEAA8;
extern u8 D_801CEAA9;
extern u8 D_801CEAAA;
extern s32 D_8022C5C8;

static u16 D_8022D0F0;
static s16 D_8022D0F2;

s32 D_8022D0E4;
Task27 *D_8022D148;
u8 *D_8022D150[5];

extern s32 D_80196A6C[];
extern s16 D_8022C880[];
extern u8 D_800EB0B0[];
extern u8 D_800EB1F0[];
extern u8 *D_801CE8BC;
extern char D_8022D0D0[];
extern char D_8022CBA0[];
extern const u8 *D_8018F500;
extern char *D_8018F504;
extern void *D_8022C890;

u8 class_get_leadership(int, int);
void memset_00023780(void *, int);
void func_001F0F6C(void *);
void func_001F102C(void *);
void func_001F114C(void *);
void func_0020CB64(BattleUnit *, BattleUnit *);
u16 battle_actor_find_weapon(void *);
int battle_actor_has_flag_10(void *);
s32 func_002015C8(s32, s32, s32, s32);
void func_00207658(s32 *, s32 *, s32 *, s32 *, s32 *, u32);
void func_002073CC(s32, s32);
s32 D_801AD9D4(void *, s32);
s32 D_801C8E30(u8 **u);
u8 **D_801C8FE8(s32 i);
s32 ui_set_scroll_window(s32 callback, s16 x, s16 y, s16 height, u16 flags);
void *func_00001330(unsigned int size);
void bzero(void *p, s32 n);
void D_80179018(void);
void D_801B7E9C(void);
void D_801BC5FC(void);
void D_801BC640(void);
void D_801BE71C(void);
void D_801C1A94(void);
void D_801C1D90(void);
void D_801C22D0(s32 n);
void D_801C2310(void);
void D_8020B030(void);
void func_0027FC24(void);
void *func_000016C4(void *p);
void D_801BE894(void);
void D_800EA76C(void);
void D_8020B098(void);
void D_801BBC78(void);
void D_801B0020(void);
void D_801C1D98(void);
void D_801C1A9C(void);
void D_801C234C(void);
void func_0027FCF0(void);
s32 D_801B5934(void);
s32 D_801B5940(void);
void D_801B8F2C(u8 *o);
void D_801BB58C(u8 *pp);
void D_801BB87C(u8 *pp);
void D_8020E4A0(void);
void D_8020E3A0(u16 a);
void D_801B574C(u8 a);
void D_801B0300(void);
void D_8022BF68(void);
int sprintf(char *, const char *, ...);
Task27 *func_00280D28(void);
Task27 *func_00280398(void);
s16 func_002803B8(void *);
void *battle_roster_lookup_actor(u32);
s32 func_0005c110(s32);
void func_0005c090(s32, s32);
void func_0027FAFC(s16);
s32 func_0027F968(void);
void func_0025FC94(s32, u8 *, u8 *, u8 *);
void func_0003fcfc(void);
void func_0003fd74(SoundChannel *channel, s32 value);
void func_001FFE80(void);
void battle_scene_sort_draw_queue(void);
void func_0025FCB4(void);
void D_801CBF44(void);

static void func_0027CD40(void);
static void func_0027CDE0(void);
static void func_0027CE10(void);

#define CHILD_FIELD(type, child, offset) (*(type *)((u8 *)(child) + (offset)))

inline s32 func_0027a020(s16 slot) {
    SquadRecord *sq = &g_squad_records[g_battle_side0_source.squad_index];
    u8 m = sq->members[slot];
    if (m < 100) {
        return 0;
    }
    return m - 99;
}

const u8 *func_0027A06C(s16 i) {
    if (D_8022D134[i]->secondary_class_id.word == 1) {
        return D_8016E1DC(1, 1);
    }
    return D_8022D150[i];
}

s32 func_0027A0BC(s16 slot)
{
    u8 *primary = 0;
    u8 *secondary = 0;
    s16 member;
    SquadRecord *squad;
    u8 encoded;
    s16 level = 0;
    s32 amount = 0;
    s32 rate = 0;
    s32 remainder;

    if (D_8022D150[slot] == 0) {
        return -1;
    }
    squad = &g_squad_records[g_battle_side0_source.squad_index];
    encoded = squad->members[slot];
    if (encoded < 100) {
        member = 0;
    } else {
        member = encoded - 99;
    }
    if (member == 0) {
        primary = D_8022D150[slot];
    } else {
        secondary = D_8022D150[slot];
    }
    if (primary != 0) {
        if (primary[0x33] & 4) {
            rate = 4;
        }
        if (*(u16 *)(primary + 0x18) == 0) {
            rate = 27;
        }
        level = primary[0x11];
        amount = primary[0x13];
    } else if (secondary != 0) {
        if ((secondary + member)[0xF3] & 4) {
            rate = 4;
        }
        level = 1;
        amount = D_80193BD3;
    }
    if (rate == 0) {
        return 0;
    }
    if (level > 0) {
        level--;
    }
    rate = D_8022C5CC[level] * (amount + rate);
    remainder = rate % 10;
    if (remainder >= 5) {
        rate -= remainder;
        return rate + 10;
    }
    return rate - remainder;
}

s32 func_0027A23C(s16 slot)
{
    u8 *primary = 0;
    u8 *secondary = 0;
    s16 member;
    SquadRecord *squad;
    u8 encoded;

    if (D_8022D150[slot] == 0) {
        return -1;
    }
    squad = &g_squad_records[g_battle_side0_source.squad_index];
    encoded = squad->members[slot];
    if (encoded < 100) {
        member = 0;
    } else {
        member = encoded - 99;
    }
    if (member == 0) {
        primary = D_8022D150[slot];
    } else {
        secondary = D_8022D150[slot];
    }
    if (primary != 0) {
        if (*(u16 *)(primary + 0x18) == 0) {
            return 1;
        }
        if (primary[0x33] & 4) {
            return 2;
        }
    } else if (secondary != 0 && ((secondary + member)[0xF3] & 4)) {
        return 2;
    }
    return 0;
}

void func_0027A320(s16 slot)
{
    u8 *primary = 0;
    u8 *secondary = 0;
    s16 member;
    SquadRecord *squad;
    u8 encoded;
    BattleRosterRecord *record;
    s16 index;

    if (D_8022D150[slot] == 0) {
        return;
    }
    squad = &g_squad_records[g_battle_side0_source.squad_index];
    encoded = squad->members[slot];
    if (encoded < 100) {
        member = 0;
    } else {
        member = encoded - 99;
    }
    if (member == 0) {
        primary = D_8022D150[slot];
    } else {
        secondary = D_8022D150[slot];
    }
    record = D_8022D134[slot];
    if (primary != 0) {
        if (*(u16 *)(primary + 0x18) == 0) {
            *(u16 *)(primary + 0x18) = 1;
            record->hp = 1;
        }
        if (primary[0x33] & 4) {
            primary[0x33] &= ~4;
            record->battle_flags &= ~2;
        }
    } else if (secondary != 0 && ((secondary + member)[0xF3] & 4)) {
        (secondary + member)[0xF3] &= ~4;
        record->battle_flags &= ~2;
    }
    for (index = 0; (u16)index < 3; index++) {
        if (record->primary_children[index] != 0) {
            func_001F0E64((Func001F0E64Record *)((u8 *)record->primary_children[index] + 0x44), 0x25);
        }
    }
}

static inline s16 member_part(s16 slot)
{
    SquadRecord *squad = &g_squad_records[g_battle_side0_source.squad_index];
    u8 id = squad->members[(s16)slot];
    s16 part;
    if (id < 100) part = 0;
    else part = id - 99;
    return part;
}

void func_0027A488(void)
{
    s32 classes[18];
    s32 variants[18];
    u32 keys[18];
    s32 tags[18];
    s32 flagsA[18];
    s32 flagsB[18];
    s32 member_slot;
    u32 actorIndex = 0;
    s32 final_actor_index;
    s32 child_index;
    s32 special;
    SquadRecord *squad;
    RosterRow *actor;
    RosterRow *candidate;
    RosterRow *current;
    u32 count;
    u32 actor_or_resource_index;
    u32 index;
    u32 shift;
    u32 key;
    s32 tag;
    s32 resource_flag_a;
    s32 resource_flag_b;
    u32 run;

    BattleSceneContext *scene = g_battle_scene_context;
    BattleSceneContext *rosterBase;
    scene->root_node.callback = (int (*)(void *))D_801CA534;
    scene->root_node.coord_x = -4560;
    scene->root_node.coord_y = -4560;
    scene->root_node.coord_z = -4560;
    func_001F0F6C(&scene->root_node);
    rosterBase = g_battle_scene_context;
    actor = D_8022D130[actorIndex] = rosterBase->roster;
    memset_00023780(actor, sizeof(*actor));
    actor->member_index = 0;
    actor->primary_class_id.word = 77;
    actor->level = 1;
    actor->secondary_class_id.word = 77;
    actor->max_hp = 1;
    actor->hp = 1;
    actor->strength = 1;
    actor->vitality = 1;
    actor->intelligence = 1;
    actor->mentality = 1;
    actor->agility = 1;
    actor->dexterity = 1;
    actor->element = 1;
    actor->luck = 1;
    actor->alignment = 1;
    actor->equipment_slot_0 = 123;
    actor->equipment_slot_1 = 0;
    actor->equipment_slot_2 = 0;
    actor->equipment_slot_3 = 0;
    actor->experience = 0;
    actor->battle_flags |= 0x200;
    D_8022D130[actorIndex]->battle_flags |= 0x100;
    D_8022D130[actorIndex]->formation_column = 0;
    D_8022D130[actorIndex]->formation_row = 0;
    func_0020CBDC(D_8022D130[actorIndex], 0);
    for (child_index = 0; child_index < 3; child_index++) {
        if (D_8022D130[actorIndex]->primary_children[child_index]) func_001F0F6C(D_8022D130[actorIndex]->primary_children[child_index]);
        if (D_8022D130[actorIndex]->secondary_children[child_index]) func_001F102C(D_8022D130[actorIndex]->secondary_children[child_index]);
    }
    special = 0;
    actorIndex++;
    for (member_slot = 0; member_slot < 5; member_slot++, actorIndex++) {
        u8 position;
        s16 part;
        squad = &g_squad_records[g_battle_side0_source.squad_index];
        if (squad->members[member_slot] == 0) {
            D_8022D150[member_slot] = 0;
            D_8022D130[actorIndex] = 0;
            continue;
        }
        *(RosterRow *volatile *)&D_8022D130[actorIndex] = &g_battle_scene_context->roster[actorIndex];
        /* The first side's index overlaps the squad selector at 0x801976DC. */
        if (g_battle_clash_descriptor.side0.squad_index < 30) {
            part = member_part(member_slot);
            D_8022D150[member_slot] = part == 0 ?
                g_player_character_records + squad->members[member_slot] * 0x38 : (u8 *)&g_player_soldier_pool;
        }
        position = squad->positions[member_slot];
        if (member_slot == 0) position = 7;
        part = member_part(member_slot);
        if (part == 0) {
            if (g_battle_side0_source.squad_index < 30) battle_roster_init_actor_from_army_member(D_8022D130[actorIndex], squad->members[member_slot]);
            D_8022D130[actorIndex]->battle_flags &= ~0x500;
            D_8022D130[actorIndex]->formation_column = 2 - (u8)(position % 3);
            D_8022D130[actorIndex]->formation_row = 8 - (u8)(position / 3);
            func_0020CBDC(D_8022D130[actorIndex], 0);
            if (battle_actor_has_flag_9(D_8022D130[actorIndex]) &&
                class_get_leadership(D_8022D130[actorIndex]->primary_class_id.bytes.low,
                               D_8022D130[actorIndex]->secondary_class_id.bytes.low) == 2) special = 1;
        } else {
            u8 *member;
            if (g_battle_side0_source.squad_index < 30) battle_roster_init_actor_from_army_member(D_8022D130[actorIndex], 0);
            member = D_8022D150[member_slot];
            D_8022D130[actorIndex]->battle_flags &= ~0x500;
            D_8022D130[actorIndex]->formation_column = 2 - (u8)(position % 3);
            D_8022D130[actorIndex]->formation_row = 8 - (u8)(position / 3);
            D_8022D130[actorIndex]->member_index = squad->members[member_slot];
            D_8022D130[actorIndex]->hp = *(u16 *)((s32)member + ((s32)part << 1) + 2);
            D_8022D130[actorIndex]->max_hp = *(u16 *)(member + 2);
            if ((member + part)[0xF3] & 4) D_8022D130[actorIndex]->battle_flags |= 2;
            func_0020CBDC(D_8022D130[actorIndex], special);
            func_0020CB64((BattleUnit *)D_8022D130[actorIndex],
                          (BattleUnit *)battle_roster_find_first_side_zero_with_flag_9());
        }
        for (child_index = 0; child_index < 3; child_index++) {
            if (D_8022D130[actorIndex]->primary_children[child_index]) func_001F0F6C(D_8022D130[actorIndex]->primary_children[child_index]);
            if (D_8022D130[actorIndex]->secondary_children[child_index]) func_001F102C(D_8022D130[actorIndex]->secondary_children[child_index]);
        }
    }
    count = 0;
    for (actor_or_resource_index = 0; actor_or_resource_index < 6; actor_or_resource_index++) {
        candidate = D_8022D130[actor_or_resource_index];
        if (!candidate) continue;
        tag = battle_actor_find_weapon(candidate);
        resource_flag_b = battle_actor_is_side_one(D_8022D130[actor_or_resource_index]);
        resource_flag_a = battle_actor_has_flag_10(D_8022D130[actor_or_resource_index]);
        for (index = 0; index < count; index++) {
            if (D_8022D130[actor_or_resource_index]->primary_class_id.word == classes[index] && tag == tags[index] &&
                resource_flag_a == flagsA[index] && resource_flag_b == flagsB[index]) break;
        }
        if (index < count) continue;
        index = 0;
        key = func_002015C8(D_8022D130[actor_or_resource_index]->primary_class_id.word, D_8022D130[actor_or_resource_index]->secondary_class_id.word, resource_flag_a, resource_flag_b);
        for (; index < count; index++) {
            if (key < keys[index]) break;
        }
        for (shift = count; shift > index; shift--) {
            classes[shift] = classes[shift - 1];
            variants[shift] = variants[shift - 1];
            keys[shift] = keys[shift - 1];
            tags[shift] = tags[shift - 1];
            flagsA[shift] = flagsA[shift - 1];
            flagsB[shift] = flagsB[shift - 1];
        }
        classes[shift] = D_8022D130[actor_or_resource_index]->primary_class_id.word;
        variants[shift] = D_8022D130[actor_or_resource_index]->secondary_class_id.word;
        keys[shift] = key;
        tags[shift] = tag;
        flagsA[shift] = resource_flag_a;
        flagsB[shift] = resource_flag_b;
        count++;
    }

    if (count) {
        for (actor_or_resource_index = 0; actor_or_resource_index < count; actor_or_resource_index += run) {
            for (run = 1; run < count; run++) {
                if (keys[actor_or_resource_index + run] != keys[actor_or_resource_index]) break;
            }
            func_00207658(&classes[actor_or_resource_index], &variants[actor_or_resource_index],
                &flagsB[actor_or_resource_index], &flagsA[actor_or_resource_index], &tags[actor_or_resource_index], run);
        }
        func_002073CC(5, 0);
        for (final_actor_index = 0; final_actor_index < 6; final_actor_index++) {
            current = D_8022D130[final_actor_index];
            if (current) func_001F114C(current);
        }
    }
}

static void func_0027AC44(void) {
    s32 i;
    u32 k;
    u8 **u;
    for (i = 0; i < 20; i++) {
        u = D_801C8FE8(i);
        if (u == ((void *)0)) {
            continue;
        }
        if (i == 0) {
            for (k = 0; k < 3; k++) {
                if (u[k] != ((void *)0)) {
                    D_801AD9D4(u[k] + 0x44, 0);
                }
            }
        } else if ((*(s32 *)((u8 *)(u) + (0x40))) & 2) {
            for (k = 0; k < 3; k++) {
                if (u[k] != ((void *)0)) {
                    D_801AD9D4(u[k] + 0x44, 0x26);
                }
            }
        } else if ((*(u16 *)((u8 *)(u) + (0x20))) == 0) {
            for (k = 0; k < 3; k++) {
                if (u[k] != ((void *)0)) {
                    D_801AD9D4(u[k] + 0x44, 0x20);
                    (*(s16 *)((u8 *)(u[k]) + (0x34))) = 0;
                }
                if (u[k + 3] != ((void *)0)) {
                    (*(s16 *)((u8 *)(u[k + 3]) + (0x34))) = 0;
                }
            }
        } else if (D_801C8E30(u) == 0) {
            for (k = 0; k < 3; k++) {
                if (u[k] != ((void *)0)) {
                    D_801AD9D4(u[k] + 0x44, 8);
                    if (i == 1) {
                        (*(u16 *)((u8 *)(u[k]) + (0x1C))) -= 50;
                    }
                }
                if (u[k + 3] != ((void *)0)) {
                    if (i == 1) {
                        (*(u16 *)((u8 *)(u[k + 3]) + (0x1C))) -= 50;
                    }
                }
            }
        }
    }
}

static inline void set_text(s32 slot, u16 text, u8 flag4, u8 flag8)
{
    u32 flags;
    s16 high = (text / 256) | 0x80;

    g_state_slot_records[slot].unk89 = text;
    g_state_slot_records[slot].unk88 = high;
    flags = flag4 ? 4 : 0;
    if (flag8) flags |= 8;
    g_state_slot_records[slot].unk8A = flags;
}

static inline void set_geometry(s32 slot, u8 windowId, u16 x, u16 y, u16 targetX, u16 targetY,
                                s16 packed, u8 lowByte)
{
    g_state_slot_records[slot].unk8C = x >> 8;
    g_state_slot_records[slot].unk8D = x;
    g_state_slot_records[slot].unk8F = windowId;
    g_state_slot_records[slot].unk90[1] = 8;
    g_state_slot_records[slot].unk90[2] = (u32)packed >> 8;
    g_state_slot_records[slot].unk90[3] = lowByte;
    g_state_slot_records[slot].unk94 = y >> 8;
    g_state_slot_records[slot].unk95 = y;
    g_state_slot_records[slot].unk8E = targetX >> 8;
    g_state_slot_records[slot].unk90[0] = targetX;
    g_state_slot_records[slot].unk8B = targetY;
}

s32 func_0027ADD4(u8 windowId, u16 text, u16 x, u16 y,
                  u16 targetX, u16 targetY, s16 packed, u8 flag4, u8 flag8)
{
    u16 lowWord = packed;
    s32 slot = ui_set_scroll_window((s32)func_000E5968, 0, 0, 0, 0);

    memset_00023780(&g_state_slot_records[slot].unk88, 16);
    set_text(slot, text, flag4, flag8);
    set_geometry(slot, windowId, x, y, targetX, targetY, packed, lowWord);
    return slot;
}

static void func_0027AF88(s16 k, s16 *r) {
    u8 *u = (u8 *)D_8022D130[k];
    f32 *sx = &D_801D0774.x;
    if (*sx > 0.0f) {
        r[0] = (*(s32 *)((u8 *)(u) + (0x98))) + *sx + 5.0f;
        r[1] = (*(s32 *)((u8 *)(u) + (0x9C))) - D_801D0774.y - 12.0f;
        r[2] = (*(s32 *)((u8 *)(u) + (0x98))) + *sx + 5.0f;
        r[3] = (*(s32 *)((u8 *)(u) + (0x9C))) - D_801D0774.y - 60.0f;
    } else {
        r[0] = (*(s32 *)((u8 *)(u) + (0x98))) + *sx;
        r[1] = (*(s32 *)((u8 *)(u) + (0x9C))) - D_801D0774.y + 16.0f;
        r[2] = (*(s32 *)((u8 *)(u) + (0x98))) + *sx + 55.0f;
        r[3] = (*(s32 *)((u8 *)(u) + (0x9C))) - D_801D0774.y + 55.0f;
    }
}

static void func_0027B110(void) {
    s16 i;
    s8 y;
    for (i = 0; i < D_800C6D60; i++) {
        y = D_800C47F0[i][3];
        if (y < -15) {
            D_800E9BE4[i] = (D_800E9BE4[i] & ~0x800) | 0x400;
        } else if (y >= 26) {
            D_800E9BE4[i] = (D_800E9BE4[i] & ~0x400) | 0x800;
        }
    }
}

static s32 func_0027B1B4(void) {
    s16 *cur = (*(s16 * *)((u8 *)(D_8022C5C0) + (0xC)));
    s16 target = (*(s16 *)((u8 *)(D_8022C5C0) + (0x10)));
    s16 step = (*(s16 *)((u8 *)(D_8022C5C0) + (0x12)));
    s16 delta;
    if (cur != ((void *)0)) {
        s16 d = target - *cur;
        if (d == 0) {
            return 1;
        }
        if (d > 0) {
            delta = target / step;
        } else {
            delta = -((0xFF - target) / step);
        }
        *cur += delta;
        if (delta < 0) {
            if (*cur <= target) {
                *cur = target;
                return 1;
            }
        } else if (*cur >= target) {
            *cur = target;
            return 1;
        }
    }
    return 0;
}

void func_0027B2EC(void) {
    BattleSceneContext *buf;
    Ovl16State *state;
    u8 flag;
    u8 *st;
    f32 x, y, z;
    D_801CEAB0 = 0x29;
    D_801BE71C();
    buf = func_00001330(sizeof(*buf));
    g_battle_scene_context = buf;
    bzero(buf, sizeof(*buf));
    g_battle_command_stream = (BattleCommandStream *)g_battle_scene_context->field_57E0;
    g_battle_scene_context->field_6084 = 1;
    state = func_00001330(0x48);
    D_8022C5C0 = state;
    bzero(state, 0x48);
    st = (u8 *)D_8022C5C0;
    (*(s16 *)((u8 *)(st) + (4))) = 0xFF;
    (*(s32 *)((u8 *)(st) + (0))) = 0;
    (*(s32 *)((u8 *)(st) + (8))) = 0;
    (*(u8 *)((u8 *)(st) + (0x14))) = D_801976DA;
    x = D_801CE8EC;
    y = D_801CE8F0;
    z = D_801CE8F4;
    D_801976DA = 0x18;
    (*(f32 *)((u8 *)(st) + (0x18))) = x;
    (*(f32 *)((u8 *)(st) + (0x1C))) = y;
    (*(f32 *)((u8 *)(st) + (0x20))) = z;
    flag = ((Flags27A *)D_800E9C0A)->unk8;
    ((Flags27A *)D_800E9C0A)->unk8 = 1;
    D_8022C5C4 = flag;
    func_0027CD40();
    func_0027FC24();
    D_801C1D90();
    D_801C1A94();
    D_801C2310();
    D_801C22D0(2);
    D_801BC5FC();
    D_801BC640();
    D_801B7E9C();
    D_801AEA90();
    D_8020B030();
    func_0027A488();
    D_80179018();
    func_0027AC44();
    (*(s32 *)((u8 *)(D_8022C5C0) + (0))) = 0;
}

void func_0027B450(void) {
    if (g_battle_scene_context != ((void *)0)) {
        D_801BE894();
        func_0027FCF0();
        func_0027CDE0();
        if (D_8022C5C0 != ((void *)0)) {
            f32 x, y, z;
            D_801976DA = ((u8 *)D_8022C5C0)[0x14];
            x = *(f32 *)((u8 *)D_8022C5C0 + 0x18);
            y = *(f32 *)((u8 *)D_8022C5C0 + 0x1C);
            z = *(f32 *)((u8 *)D_8022C5C0 + 0x20);
            D_800E9C0A[8] = D_8022C5C4;
            D_801CE8EC = x;
            D_801CE8F0 = y;
            D_801CE8F4 = z;
            func_000016C4(D_8022C5C0);
            D_8022C5C0 = ((void *)0);
        }
        D_800EA76C();
        D_80079618(-0x11);
        D_8020B098();
        D_801BBC78();
        D_801B0020();
        D_801C1D98();
        D_801C1A9C();
        D_801C234C();
        func_000016C4(g_battle_scene_context);
        g_battle_scene_context = ((void *)0);
    }
}

void func_0027B538(FbSet27 *fb) {
    D_801969B0 = fb->mtx + gCardMatrixCount;
    D_80197178 = fb->vtx + D_800E79E0;
    { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE7000000); _g->w1 = (0); };
    D_8022C860.vtrans[0] = D_801D0770.transX + 0x280;
    D_8022C860.vtrans[1] = D_801D0770.transY + 0x1E0;
    D_8022C860.vscale[0] = D_801D0770.scaleX + 0x280;
    D_8022C860.vscale[1] = D_801D0770.scaleY + 0x1E0;
    { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xDC080008); _g->w1 = ((u32)&D_8022C870); };
    if (D_801B5934()) {
        D_801B8F2C((u8 *)&D_801D0770.spr);
        D_801BB58C((u8 *)&D_801D0770.spr);
    }
    D_8020E4A0();
    D_8020E3A0(1);
    D_801B574C(D_801CEAA8);
    D_8022BF68();
    { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE7000000); _g->w1 = (0); };
    { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE7000000); _g->w1 = (0); };
    { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE3000A01); _g->w1 = (0); };
    { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE7000000); _g->w1 = (0); };
    D_801B0300();
    D_801B574C(D_801CEAA9);
    if (D_801B5940()) {
        D_801B8F2C((u8 *)&D_801D0770.spr2);
        D_801BB87C((u8 *)&D_801D0770.spr2);
    }
    D_8020E3A0(2);
    D_801B574C(D_801CEAAA);
    { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xDC080008); _g->w1 = ((u32)&D_8022C870); };
    { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE7000000); _g->w1 = (0); };
    { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xFCFFFFFF); _g->w1 = (0xFFFDF6FB); };
    { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE200001C); _g->w1 = (0x00504240); };
    { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xFA000000); _g->w1 = (((u8 *)D_8022C5C0)[5]); };
    { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE7000000); _g->w1 = (0); };
    { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE44FC3BC); _g->w1 = (0); };
    { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE1000000); _g->w1 = (0); };
    { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xF1000000); _g->w1 = (0); };
    { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE7000000); _g->w1 = (0); };
    { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE7000000); _g->w1 = (0); };
    gCardMatrixCount += D_801969B0 - (fb->mtx + gCardMatrixCount);
    D_800E79E0 += D_80197178 - (fb->vtx + D_800E79E0);
}

static inline s16 menu_message(Task27 *task)
{
    s16 message = func_0027CFD4((Find27 *)task);
    if (message == 0) return 0;
    switch (message) {
    case 0x109:
        task->state = 0x102;
        return 0x102;
    case 0x10C:
        task->state = 0x103;
        return 0;
    case 0x10D:
        task->state = 0x103;
        return 0;
    case 0x10A:
        task->state = 0x106;
        return 0x11A;
    case 0x10B:
        task->state = 0x106;
        return 0x106;
    }
    return message;
}

static inline s16 scroll_message(Task27 *task, s16 next)
{
    s16 message = func_0027CFD4((Find27 *)task);
    if (message == 0) return 0;
    if (message == 0x105) {
        task->state = next;
        return 1;
    }
    return message;
}

static inline int has_marked_actor(void)
{
    s16 index;
    for (index = 0; index < 20; index++) {
        BattleRosterRecord *actor = battle_roster_lookup_actor(index);
        if (actor) {
            if (!actor->hp) return 1;
            if (actor->battle_flags & 2) return 1;
        }
    }
    return 0;
}

static inline void show_text(u8 window, u16 message, s16 *rect)
{
    func_0027AF88(0, rect);
    D_8022D0E4 = func_0027ADD4(window, message, (u16)rect[0], (u16)rect[1],
                               (u16)rect[2], (u16)rect[3], 0xB6, 0, 0);
}

static inline s16 text_finished(u8 window)
{
    if ((u8)func_000fa314(window) == 1) return 1;
    if ((u8)func_000fa314(window) == 3) return 1;
    return 0;
}

static inline void wait_for(Task27 *task, s16 delay, s16 next)
{
    task->hE = delay;
    task->hC = next;
    task->state = 0;
}

static inline void select_children(s32 selector)
{
    s16 index;
    for (index = 0; (u16)index < 3; index++) {
        u8 *child = ((BattleRosterRecord *)(D_801CE8BC + 0x1C4))->primary_children[index];
        if (child) func_001F0E64((Func001F0E64Record *)(child + 0x44), selector);
    }
}

static inline void init_alpha_steps(Effect *effect)
{
    u32 index;
    BattleRosterRecord *actor;
    {
        BattleRosterRecord *target = effect->target;
        CHILD_FIELD(s32, target, 0x8C) = CHILD_FIELD(s32, target, 0x84);
    }
    actor = effect->target;
    for (index = 0; index < 3; index++) {
        if (actor->primary_children[index]) {
            CHILD_FIELD(s32, actor->primary_children[index], 0x94) = 255 / CHILD_FIELD(s32, actor, 0x84);
        }
    }
}

static inline void start_effect(Effect *effect, Task27 *menu, Task27 *task)
{
    u32 index;
    BattleRosterRecord *actor;
    s16 slot = func_002803B8(menu);
    SceneRows *scene = (SceneRows *)D_801CE8BC;
    effect->source[0] = 0;
    effect->source[1] = 255;
    effect->destination[0] = slot + 1;
    effect->destination[1] = 255;
    effect->base = &scene->first;
    effect->target = (BattleRosterRecord *)((u32)((s16)slot * (s32)sizeof(BattleRosterRecord)) + (u32)scene + 0x2BC);
    if ((s16)func_0027A23C(slot) == 2) {
        effect->code = 0x85;
        CHILD_FIELD(s32, effect->target, 0x84) = 5;
        task->state = 0x12D;
    } else {
        effect->code = 0x86;
        CHILD_FIELD(s32, effect->target, 0x84) = 50;
        task->state = 0x12C;
    }
    init_alpha_steps(effect);
    actor = effect->base;
    for (index = 0; index < 3; index++) {
        if (actor->primary_children[index] && CHILD_FIELD(s16, actor->primary_children[index], 0x34) != 255) {
            CHILD_FIELD(s16, actor->primary_children[index], 0x34) = 255;
            CHILD_FIELD(s16, actor->secondary_children[index], 0x34) = 63;
        }
    }
    func_0025FC94(effect->code, effect->source, effect->destination, 0);
}

static inline s16 advance_effect(BattleRosterRecord *actor)
{
    u32 index;
    for (index = 0; index < 3U; index++) {
        u8 *child = actor->primary_children[index];
        u8 *peer = actor->secondary_children[index];
        if (child) {
            s16 alpha = CHILD_FIELD(s16, child, 0x34);
            if (alpha != 255) {
                alpha += CHILD_FIELD(s32, child, 0x94);
                CHILD_FIELD(s16, child, 0x34) = alpha;
                CHILD_FIELD(s16, peer, 0x34) = (s16)alpha / 4;
                if (CHILD_FIELD(s16, child, 0x34) > 255) {
                    CHILD_FIELD(s16, child, 0x34) = 255;
                    CHILD_FIELD(s16, peer, 0x34) = 63;
                }
            }
        }
    }
    if (--CHILD_FIELD(s32, actor, 0x84) <= 0) return 1;
    return 0;
}

s32 func_0027B8C0(u16 message, Task27 *task)
{
    MenuChildren *children = (MenuChildren *)((u8 *)task + 0x18);
    s16 rect[4];
    s16 result;
    s16 slot;
    s16 index;
    Effect *effect;
    switch (message) {
    case 0x11:
        func_0027CF50(task);
        break;
    case 0x10:
        *(s16 **)task->unk00 = D_8022C880;
        func_800EA6B0((SoundChannel *)D_800EB0B0, 55, 10);
        children->menu = 0;
        children->scroll = 0;
        func_000fa56c();
        children->scroll = func_00280D28();
        task->state = 0x100;
        break;
    case 0x100:
        if (scroll_message(children->scroll, 0x105)) {
            children->menu = func_00280398();
            wait_for(task, 21, 0x12F);
        }
        break;
    case 0x103:
        if (has_marked_actor()) wait_for(task, 12, 0x111);
        else if (!func_0005c110(19)) wait_for(task, 12, 0x10D);
        else wait_for(task, 12, 0x118);
        break;
    case 0x104:
        result = menu_message(children->menu);
        if (result) task->state = result;
        break;
    case 0x102:
        if (scroll_message(children->scroll, 0x105)) task->state = 0x105;
        break;
    case 0x105:
        result = menu_message(children->menu);
        if (result) wait_for(task, 12, result);
        break;
    case 0x106:
        scroll_message(children->scroll, 0x102);
        task->state = 0x101;
        break;
    case 0x101:
        if (scroll_message(children->scroll, 0x105)) task->state = 0x11F;
        break;
    case 0x109:
        show_text(0, 0, rect);
        task->state = 0x10A;
        /* Fall through. */
    case 0x10A:
        if (text_finished(0)) task->state = 0x10B;
        break;
    case 0x10B:
        show_text(0, 1, rect);
        task->state = 0x10C;
        /* Fall through. */
    case 0x10C:
        if (text_finished(0)) task->state = 0x103;
        break;
    case 0x10D:
        show_text(0, 2, rect);
        task->state = 0x10E;
        /* Fall through. */
    case 0x10E:
        if (text_finished(0)) task->state = 0x130;
        break;
    case 0x10F:
        show_text(0, 9, rect);
        task->state = 0x110;
        /* Fall through. */
    case 0x110:
        if (text_finished(0)) {
            menu_message(children->menu);
            task->state = 0x105;
        }
        break;
    case 0x111:
        show_text(0, 3, rect);
        task->state = 0x112;
        /* Fall through. */
    case 0x112:
        if ((u8)func_000fa314(0) == 2) {
            func_0027FAFC(1);
            task->state = 0x113;
        }
        break;
    case 0x113:
        D_8022C5C8 = (s16)func_0027F968();
        if (D_8022C5C8) wait_for(task, 9, 0x114);
        break;
    case 0x114:
        g_state_slot_records[D_8022D0E4].unk8A |= 2;
        task->state = 0x115;
        break;
    case 0x115:
        if (text_finished(0)) {
            if (D_8022C5C8 == 1) task->state = 0x116;
            else if (D_8022C5C8 == 2) task->state = 0x128;
        }
        break;
    case 0x116:
        show_text(0, 6, rect);
        task->state = 0x117;
        /* Fall through. */
    case 0x117:
        if (text_finished(0)) {
            scroll_message(children->scroll, 0x104);
            task->state = 0x104;
        }
        break;
    case 0x118:
        show_text(0, 4, rect);
        task->state = 0x119;
        /* Fall through. */
    case 0x119:
        if (text_finished(0)) task->state = 0x128;
        break;
    case 0x11A:
        slot = func_002803B8(children->menu);
        sprintf(D_8022D0D0, D_8022CBA0, (s16)func_0027A0BC(slot));
        D_8018F500 = D_8022D134[slot]->secondary_class_id.word == 1 ? class_get_name(1, 1) : D_8022D150[slot];
        D_8018F504 = D_8022D0D0;
        show_text(1, 10, rect);
        task->state = 0x11B;
        /* Fall through. */
    case 0x11B:
        if ((u8)func_000fa314(1) == 2) {
            func_0027FAFC(0);
            task->state = 0x11C;
        }
        break;
    case 0x11C:
        D_8022C5C8 = (s16)func_0027F968();
        if (D_8022C5C8) wait_for(task, 9, 0x11D);
        break;
    case 0x11D:
        g_state_slot_records[D_8022D0E4].unk8A |= 2;
        task->state = 0x11E;
        break;
    case 0x11E:
        if (text_finished(1)) {
            if (D_8022C5C8 == 1) task->state = 0x121;
            else if (D_8022C5C8 == 2) task->state = 0x104;
        }
        break;
    case 0x11F:
        if (scroll_message(children->scroll, 0x105)) {
            show_text(1, 7, rect);
            task->state = 0x120;
        }
        break;
    case 0x120:
        if (text_finished(1)) task->state = 0x128;
        break;
    case 0x121:
        show_text(0, 11, rect);
        task->state = 0x122;
        /* Fall through. */
    case 0x122:
        if (text_finished(0)) {
            slot = func_002803B8(children->menu);
            { s32 *balance = D_80196A6C; *balance = *balance - func_0027A0BC(slot); }
            if ((s16)func_0027A23C(slot) == 2) task->state = 0x124; else task->state = 0x123;
        }
        break;
    case 0x124:
        show_text(1, 13, rect);
        task->state = 0x125;
        break;
    case 0x123:
        show_text(1, 12, rect);
        task->state = 0x125;
        break;
    case 0x125:
        if (text_finished(1)) {
            select_children(40);
            wait_for(task, 42, 0x12A);
        }
        break;
    case 0x126:
        show_text(1, 14, rect);
        task->state = 0x127;
        /* Fall through. */
    case 0x127:
        if (text_finished(1)) {
            select_children(0);
            for (index = 0; index < 90; index++) func_001F114C(D_801CE8BC + 0x1C4);
            if (has_marked_actor()) task->state = 0x104; else task->state = 0x106;
        }
        break;
    case 0x128:
        if (!func_0005c110(19)) {
            task->state = 0x10D;
            break;
        }
        show_text(1, 5, rect);
        task->state = 0x129;
        /* Fall through. */
    case 0x129:
        if (text_finished(1)) wait_for(task, 9, 0x130);
        break;
    case 0x12A:
        func_0003fb94((SoundChannel *)D_800EB1F0, 0x2DD);
        wait_for(task, 24, 0x12B);
        break;
    case 0x12B:
        effect = (Effect *)((u8 *)D_8022C5C0 + 0x28);
        start_effect(effect, children->menu, task);
        break;
    case 0x12C: wait_for(task, 75, 0x12E); break;
    case 0x12D: wait_for(task, 48, 0x12E); break;
    case 0x12E:
        effect = (Effect *)((u8 *)D_8022C5C0 + 0x28);
        slot = func_002803B8(children->menu);
        if (advance_effect(effect->target)) {
            func_0027A320(slot);
            wait_for(task, 30, 0x126);
        }
        break;
    case 0x107:
        func_0005c090(19, 1);
        if (children->menu) children->menu->state = 0x108;
        func_000fa56c();
        task->state = 0x108;
        break;
    case 0x108: task->state = 0x11; break;
    case 0x12F:
    case 0x130: break;
    }
    return 0;
}

static inline s16 next_state(Task27 *task)
{
    s16 message = func_0027CFD4((Find27 *)task);
    if (message == 0) {
        return 0;
    }
    switch (message) {
    case 0x12F:
        if (func_0005c110(19)) {
            task->state = 0x103;
        } else {
            task->state = 0x109;
        }
        return 4;
    case 0x130:
        func_0003fd74((SoundChannel *)D_800EB0B0, 120);
        task->state = 0x107;
        return 5;
    }
    return message;
}

s32 func_0027CB50(void)
{
    s16 state;
    switch (D_8022C5C0->state) {
    case 1:
        return 1;
    case 0:
        D_8022C5C0->task = func_0027CEDC(func_0027B8C0);
        D_8022C5C0->state = 2;
        D_8022C5C0->current = &D_8022C5C0->value;
        D_8022C5C0->target = 10;
        D_8022C5C0->step = 60;
        break;
    case 2:
        if ((s16)func_0027B1B4()) {
            D_8022C5C0->current = &D_8022C5C0->value;
            D_8022C5C0->target = 255;
            D_8022C5C0->step = 60;
            D_8022C5C0->state = 4;
        }
        break;
    case 4:
        state = next_state(D_8022C5C0->task);
        if (state) {
            D_8022C5C0->state = state;
        }
        break;
    case 5:
        if ((s16)func_0027B1B4()) {
            func_0003fcfc();
            D_8022C5C0->state = 1;
        }
        break;
    }
    func_001FFE80();
    func_0027CE10();
    func_0025FCB4();
    battle_scene_sort_draw_queue();
    return 0;
}

s16 func_0027CD0C(void) {
    func_0027B110();
    D_801CBF44();
    return func_0027CB50();
}

static void func_0027CD40(void) {
    Task27 *p;
    s32 i;
    D_8022D0F2 = 5;
    D_8022C890 = func_00001330(0x118);
    D_8022D148 = D_8022C890;
    for (i = 0; i < D_8022D0F2; i++) {
        D_8022D148[i].fn = ((void *)0);
    }
    p = D_8022D148;
    for (i = 1; i < D_8022D0F2; i++) {
        p->next = i;
        p++;
    }
    p->next = 0xFFFF;
}

static void func_0027CDE0(void) {
    if (D_8022C890 != ((void *)0)) {
        func_000016C4(D_8022C890);
        D_8022C890 = ((void *)0);
    }
}

static void func_0027CE10(void) {
    Task27 *t = D_8022D148;
    s32 i;
    for (i = 0; i < D_8022D0F2; i++) {
        Task27 *p = t;
        if (p->fn != ((void *)0)) {
            if (p->state >= 0x10) {
                p->fn(p->state, t);
            } else if (p->state == 0 && p->hE != -1) {
                if (--p->hE <= 0) {
                    p->state = p->hC;
                }
            }
        }
        t++;
    }
}

Task27 *func_0027CEDC(s32 (*fn)(u16, Task27 *)) {
    Task27 *t = ((void *)0);
    if (D_8022D0F0 != 0xFFFF) {
        t = &D_8022D148[D_8022D0F0];
        D_8022D0F0 = t->next;
    }
    if (t != ((void *)0)) {
        t->fn = fn;
        t->h10 = 0;
        fn(0x10, t);
    }
    return t;
}

void func_0027CF50(Task27 *t) {
    t->fn = ((void *)0);
    t->h10 = 0;
    t->next = D_8022D0F0;
    D_8022D0F0 = t - D_8022D148;
}

void func_0027CFAC(void *arg0, signed short arg1) {
    (*(signed short *)((signed char *)(arg0) + (0xE))) = -1;
    (*(signed short *)((signed char *)(arg0) + (0xC))) = arg1;
    (*(signed short *)((signed char *)(arg0) + (4))) = 0;
    (*(signed short *)((signed char *)(arg0) + (0x10))) = 1;
}

void func_0027CFC8(void *state)
{
    *(short *)((unsigned char *)state + 0xE) = 0;
    *(short *)((unsigned char *)state + 0x10) = 0;
}

s16 func_0027CFD4(Find27 *f) {
    s16 i;
    if (f == ((void *)0) || f->list == ((void *)0)) {
        return 0;
    }
    for (i = 0; f->list[i] != 0; i++) {
        if (f->list[i] == f->key) {
            return f->key;
        }
    }
    return 0;
}
