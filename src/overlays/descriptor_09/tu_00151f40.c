#include "game/character_equipment.h"
#include "game/character_record.h"
#include "game/combat_draw_commands.h"
#include "game/icon_coordinate.h"
#include "game/ovl09_draw.h"
/* Keep the unused scenario views separate from the character and display records. */
#define g_player_character_records D_80193BC0
#include "game/scenario_item_views.h"
#undef g_player_character_records

typedef struct {
    u16 w;
    u16 h;
    s16 s;
    s16 t;
} Icon151;

typedef struct {
    s32 cms;
    s32 cmt;
    s32 masks;
    s32 maskt;
} TexMode151;

typedef float f32;

typedef struct {
    f32 v[3];
} Mult151;

extern CombatDrawCommand *gTitleCardDisplayListCursor;
extern Icon151 D_80213180[];
extern TexMode151 D_80213588[];
extern u16 g_player_soldier_hp_table[];
extern AlternateEquipmentStatAdjustment D_80213088;
extern s8 (*D_80213054[])(u16 v);
extern CharacterRecord56 D_80193BC0_copy[];
extern CharacterRecord D_80195560_copy[];
extern u16 (*D_80213068[])(u8 cls, u8 base);
extern Mult151 D_80214CC4;
extern Mult151 D_80214CD0;
extern u8 *D_801F0B90;
extern u8 D_80210258[];
extern u8 D_80213648[];

u8 D_8016D3A4(s32 primary_class_id, s32 secondary_class_id);
u8 D_8016D3F8(s32 primary_class_id, s32 secondary_class_id);
unsigned char D_8016D2FC(int, int);
unsigned char D_8016D350(int, int);

s16 func_00152BB4(s32 side, s32 idx, s32 k);
void func_00152C6C(u8 table_mode, u8 character_index, u8 *cls, u8 *secondary_class_out);
u16 func_00152CD8(u8 table_mode, u8 character_index, u8 equipment_slot);
static u16 func_00152E8C(u8 table_mode, u8 character_index, u8 selector);

#define COORD(v) ((s16)((v) << 2))
#define CLAMPED(v) (COORD(v) > 0 ? COORD(v) : 0)
#define CORNER(x, y) (COMBAT_DRAW_FIELD(CLAMPED(x), 12, 12) | COMBAT_DRAW_FIELD(CLAMPED(y), 0, 12))
#define MIN_ZERO(v) ((v) < 0 ? (v) : 0)
#define CLIP_OFFSET(v) MIN_ZERO(((int)COORD(v) * 1024) >> 7)
#define CLIP_X(v) (COORD(v) < 0 ? CLIP_OFFSET(v) : 0)

#define ICON_PAIR(a, b) { \
    CombatDrawCommand *command = gTitleCardDisplayListCursor++; \
    command->first = (a); \
    command->second = (b); \
}

void func_00151F40(s32 x, s32 y, s32 index) {
    Icon151 *icon = &D_80213180[(u16)index];

    ICON_PAIR(0xE7000000, 0);
    ICON_PAIR(0xE4000000 | COMBAT_DRAW_FIELD(CLAMPED(x + icon->w), 12, 12) |
        COMBAT_DRAW_FIELD(CLAMPED(y + icon->h), 0, 12), CORNER(x, y));
    ICON_PAIR(0xE1000000,
        COMBAT_DRAW_FIELD((icon->s << 5) - CLIP_X(x), 16, 16) |
        COMBAT_DRAW_FIELD((icon->t << 5) - (((y) << 2) < 0 ? CLIP_OFFSET(y) : 0), 0, 16));
    ICON_PAIR(0xF1000000, 0x04000400);
    ICON_PAIR(0xE7000000, 0);
}

#define ICON_TILE_MODE(prefix) ((prefix) | COMBAT_DRAW_FIELD(settings->cmt, 18, 2) | \
                        COMBAT_DRAW_FIELD(settings->maskt, 14, 4) | \
                        COMBAT_DRAW_FIELD(settings->cms, 8, 2) | \
                        COMBAT_DRAW_FIELD(settings->masks, 4, 4))
#define ICON_ROW_WORDS (1 > width / 16 ? 1 : width / 16)
#define ICON_LAST_WORD (((width * height + 3) >> 2) - 1)

void func_001520E0(void *palette, void *image, u16 width, u16 height, u16 mode) {
    TexMode151 *settings = &D_80213588[mode];

    ICON_PAIR(0xFD100000, (u32)palette);
    ICON_PAIR(0xE8000000, 0);
    ICON_PAIR(0xF5000100, 0x07000000);
    ICON_PAIR(0xE6000000, 0);
    ICON_PAIR(0xF0000000, 0x0703C000);
    ICON_PAIR(0xE7000000, 0);

    ICON_PAIR(0xFD500000, (u32)image);

    ICON_PAIR(0xF5500000, ICON_TILE_MODE(0x07000000));
    ICON_PAIR(0xE6000000, 0);
    ICON_PAIR(0xF3000000, 0x07000000 |
        COMBAT_DRAW_FIELD(ICON_LAST_WORD < 2047 ? ICON_LAST_WORD : 2047, 12, 12) |
        COMBAT_DRAW_FIELD((2048 + ICON_ROW_WORDS - 1) / ICON_ROW_WORDS, 0, 12));
    ICON_PAIR(0xE7000000, 0);
    ICON_PAIR(0xF5400000 | COMBAT_DRAW_FIELD(((width >> 1) + 7) >> 3, 9, 9), ICON_TILE_MODE(0));
    ICON_PAIR(0xF2000000, COMBAT_DRAW_FIELD((width - 1) << 2, 12, 12) |
                           COMBAT_DRAW_FIELD((height - 1) << 2, 0, 12));
}

#undef ICON_TILE_MODE
#undef ICON_ROW_WORDS
#undef ICON_LAST_WORD

void func_0015239C(u32 pal) {
    ICON_PAIR(0xFD100000, pal);
    ICON_PAIR(0xE8000000, 0);
    ICON_PAIR(0xF5000100, 0x07000000);
    ICON_PAIR(0xE6000000, 0);
    ICON_PAIR(0xF0000000, 0x073FC000);
    ICON_PAIR(0xE7000000, 0);
}

void func_00152448(u32 pal) {
    ICON_PAIR(0xFD100000, pal);
    ICON_PAIR(0xE8000000, 0);
    ICON_PAIR(0xF5000100, 0x07000000);
    ICON_PAIR(0xE6000000, 0);
    ICON_PAIR(0xF0000000, 0x0703C000);
    ICON_PAIR(0xE7000000, 0);
}

void func_001524F4(s32 x0, s32 y0, s32 x1, s32 y1) {
    ICON_PAIR(0xE7000000, 0);
    ICON_PAIR(0xED000000 |
        COMBAT_DRAW_FIELD((s32)((f32)(x0 < 0 ? 0 : x0) * 4.0f), 12, 12) |
        COMBAT_DRAW_FIELD((s32)((f32)(y0 < 0 ? 0 : y0) * 4.0f), 0, 12),
        COMBAT_DRAW_FIELD((s32)((f32)(x1 == 320 ? 319 : x1) * 4.0f), 12, 12) |
        COMBAT_DRAW_FIELD((s32)((f32)(y1 == 240 ? 239 : y1) * 4.0f), 0, 12));
    ICON_PAIR(0xE7000000, 0);
}

u16 func_00152638(u8 member)
{
    /* Retail reserves an eight-byte leaf frame without accessing it. */
    u8 frame_padding[8];
    u16 step = D_80190F82.pool.maximum / 3U;
    s32 remaining = g_player_soldier_hp_table[member];
    u16 groups = 0;

    do {
        remaining -= step;
        groups++;
    } while ((remaining > 0) & (groups < 3U));
    if (groups > 3U) groups = 3;
    return groups;
}

static inline s16 equipment_class_adjustment(u8 record_pool, u8 member_index)
{
    u8 primary_class;
    u8 secondary_class;
    s16 adjustment = 0;
    s32 slot;

    func_00152C6C(record_pool, member_index, &primary_class, &secondary_class);
    for (slot = 1; slot < 5; slot++) {
        adjustment += D_80213088(func_00152CD8(record_pool, member_index, slot));
    }
    return adjustment;
}

u16 func_001526AC(u8 record_pool, s32 member_index)
{
    CharacterRecord *record;
    u8 raw_index = member_index;
    u8 index = raw_index < 100 ? raw_index : 0;
    u8 primary_class;
    u8 secondary_class;
    float vitality;
    float strength;
    float class_coefficient;
    s16 equipment_adjustment;
    float value;
    float class_adjustment;

    if (record_pool == 0) {
        record = &g_player_character_records[index].record;
    } else {
        record = &g_scenario_character_records[index];
    }
    primary_class = record->primary_class_id;
    secondary_class = record->secondary_class_id;
    vitality = record->vitality + func_00152BB4(record_pool, index, 1);
    strength = record->strength + func_00152BB4(record_pool, index, 0);
    class_coefficient = D_8016D3A4(primary_class, secondary_class);
    equipment_adjustment = equipment_class_adjustment(record_pool, index);

    value = class_coefficient / 20.0f * (vitality + 25.0f) / 25.0f
        * (strength + 100.0f) / 100.0f;
    class_adjustment = g_class_records[record->secondary_class_id].physical_resistance
        + equipment_adjustment;
    return value * (class_adjustment + 50.0f) / 75.0f;
}

u16 func_00152930(u8 record_pool, s32 member_index)
{
    CharacterRecord *record;
    u8 raw_index = member_index;
    u8 index = raw_index < 100 ? raw_index : 0;
    u8 primary_class;
    u8 secondary_class;
    float mentality;
    float intelligence;
    float class_coefficient;
    s16 equipment_adjustment;
    float value;
    float class_adjustment;

    if (record_pool == 0) {
        record = &g_player_character_records[index].record;
    } else {
        record = &g_scenario_character_records[index];
    }
    primary_class = record->primary_class_id;
    secondary_class = record->secondary_class_id;
    mentality = record->mentality + func_00152BB4(record_pool, index, 3);
    intelligence = record->intelligence + func_00152BB4(record_pool, index, 2);
    class_coefficient = D_8016D3F8(primary_class, secondary_class);
    equipment_adjustment = equipment_class_adjustment(record_pool, index);

    value = class_coefficient / 20.0f * (mentality + 25.0f) / 25.0f
        * (intelligence + 100.0f) / 100.0f;
    class_adjustment = g_class_records[record->secondary_class_id].physical_resistance
        + equipment_adjustment;
    return value * (class_adjustment + 50.0f) / 75.0f;
}

s16 func_00152BB4(s32 side, s32 member_index, s32 stat_index) {
    u8 cls;
    u8 base;
    s16 sum = 0;
    s32 slot;
    func_00152C6C(side, member_index, &cls, &base);
    for (slot = 1; slot < 5; slot++) {
        sum += (s8)D_80213054[(u8)stat_index](func_00152CD8(side, member_index, slot));
    }
    return sum;
}

/* Read the two class IDs from the selected persistent character. */
void func_00152C6C(u8 table_mode, u8 character_index, u8 *primary_class_out, u8 *secondary_class_out)
{
  CharacterRecord *character;
  if (character_index >= 100)
  {
    character_index = 0;
  }
  if (!table_mode)
  {
    character = &D_80193BC0_copy[character_index].record;
  }
  else
  {
    character = &D_80195560_copy[character_index];
  }
  *primary_class_out = character->primary_class_id;
  *secondary_class_out = character->secondary_class_id;
}

/* Read an equipment slot with a class-default fallback. */
u16 func_00152CD8(u8 table_mode, u8 character_index, u8 equipment_slot) {
    CharacterRecord *character;
    u16 equipment_id;
    u8 cls;
    u8 secondary_class_id;
    if (table_mode == 0) {
        character = &D_80193BC0_copy[character_index].record;
    } else {
        character = &D_80195560_copy[character_index];
    }
    cls = character->primary_class_id;
    secondary_class_id = character->secondary_class_id;
    equipment_id = 0;
    switch (equipment_slot) {
        case 1:
            equipment_id = character->equipment_slot_0;
            break;
        case 2:
            equipment_id = character->equipment_slot_1;
            break;
        case 3:
            equipment_id = character->equipment_slot_2;
            break;
        case 4:
            equipment_id = character->equipment_slot_3;
            break;
    }
    if (equipment_id == 0 && (equipment_slot != 0 & equipment_slot < 5)) {
        equipment_id = D_80213068[equipment_slot](cls, secondary_class_id);
    }
    return equipment_id;
}

s16 func_00152DEC(u8 side, u8 member_index, u8 stat_index) {
    s16 sum = 0;
    s32 slot;
    for (slot = 1; slot < 5; slot++) {
        sum += D_80213054[stat_index](func_00152E8C(side, member_index, slot));
    }
    return sum;
}

/* Read the selected class default through the class lookup table. */
static u16 func_00152E8C(u8 table_mode, u8 character_index, u8 selector) {
    CharacterRecord *character;
    if (table_mode == 0) {
        character = &D_80193BC0_copy[character_index].record;
    } else {
        character = &D_80195560_copy[character_index];
    }
    return D_80213068[selector](character->primary_class_id, character->secondary_class_id);
}

/* Read an equipment slot directly from the persistent character. */
u16 func_00152F0C(u8 table_mode, u8 character_index, u8 equipment_slot) {
    CharacterRecord *character;
    u16 equipment_id;
    if (table_mode == 0) {
        character = &D_80193BC0_copy[character_index].record;
    } else {
        character = &D_80195560_copy[character_index];
    }
    equipment_id = 0;
    switch (equipment_slot) {
        case 1:
            equipment_id = character->equipment_slot_0;
            break;
        case 2:
            equipment_id = character->equipment_slot_1;
            break;
        case 3:
            equipment_id = character->equipment_slot_2;
            break;
        case 4:
            equipment_id = character->equipment_slot_3;
            break;
    }
    return equipment_id;
}

static inline s16 equipment_stat_bonus(u8 side, u8 member_index, u8 stat_index) {
    u8 cls;
    u8 base;
    s16 sum = 0;
    s32 slot;
    func_00152C6C(side, member_index, &cls, &base);
    for (slot = 1; slot < 5; slot++) {
        sum += (s8)D_80213054[stat_index](func_00152CD8(side, member_index, slot));
    }
    return sum;
}

u16 func_00152FBC(u8 side, u8 member, u8 kind) {
    Mult151 multipliers = D_80214CC4;
    CharacterRecord *character;
    u8 index;
    u8 primary_class;
    u8 secondary_class;
    f32 dex;
    f32 vit;
    f32 bonus;
    u16 result;
    index = member < PLAYER_CHARACTER_TABLE_COUNT ? member : 0;
    if (side == 0) {
        character = &D_80193BC0_copy[index].record;
    } else {
        character = &D_80195560_copy[index];
    }
    primary_class = character->primary_class_id;
    secondary_class = character->secondary_class_id;
    dex = character->dexterity;
    vit = character->vitality + equipment_stat_bonus(side, index, 5);
    bonus = equipment_stat_bonus(side, index, 0);
    result = (D_8016D2FC(primary_class, secondary_class) + bonus) / 20.0f
        * (dex + 50.0f) / 50.0f * (vit + 100.0f) / 100.0f;
    return result * multipliers.v[kind];
}

u16 func_001532B0(u8 side, u8 member, u8 kind) {
    Mult151 multipliers = D_80214CC4;
    CharacterRecord *character;
    u8 index;
    u8 primary_class;
    u8 secondary_class;
    f32 str;
    f32 dex;
    f32 bonus;
    u16 result;
    index = member < PLAYER_CHARACTER_TABLE_COUNT ? member : 0;
    if (side == 0) {
        character = &D_80193BC0_copy[index].record;
    } else {
        character = &D_80195560_copy[index];
    }
    primary_class = character->primary_class_id;
    secondary_class = character->secondary_class_id;
    str = character->strength;
    dex = character->dexterity + equipment_stat_bonus(side, index, 5);
    bonus = equipment_stat_bonus(side, index, 0);
    result = (D_8016D2FC(primary_class, secondary_class) + bonus) / 20.0f
        * (str + 50.0f) / 50.0f * (dex + 100.0f) / 100.0f;
    return result * multipliers.v[kind];
}

u16 func_001535A4(u8 side, u8 member, u8 kind) {
    Mult151 multipliers = D_80214CD0;
    CharacterRecord *character;
    u8 index;
    u8 primary_class;
    u8 secondary_class;
    f32 intl;
    f32 men;
    f32 bonus;
    u16 result;
    index = member < PLAYER_CHARACTER_TABLE_COUNT ? member : 0;
    if (side == 0) {
        character = &D_80193BC0_copy[index].record;
    } else {
        character = &D_80195560_copy[index];
    }
    primary_class = character->primary_class_id;
    secondary_class = character->secondary_class_id;
    intl = character->intelligence;
    men = character->mentality + equipment_stat_bonus(side, index, 3);
    bonus = equipment_stat_bonus(side, index, 2);
    result = (D_8016D350(primary_class, secondary_class) + bonus) / 20.0f
        * (intl + 50.0f) / 50.0f * (men + 100.0f) / 100.0f;
    return result * multipliers.v[kind];
}

u16 func_00153898(s32 alternate, s32 member, u8 stat)
{
    CharacterRecord *character;
    u16 value;
    u8 raw = member;
    u8 index = raw < 100 ? raw : 0;

    if ((u8)alternate == 0) character = &g_player_character_records[index].record;
    else character = &g_scenario_character_records[index];

    value = 0;
    switch (stat) {
    case 0: value = character->strength; break;
    case 1: value = character->vitality; break;
    case 2: value = character->intelligence; break;
    case 3: value = character->mentality; break;
    case 4: value = character->agility; break;
    case 5: value = character->dexterity; break;
    }
    return value;
}

void func_0015394C(void) {
    ICON_PAIR(0xDE000000, (u32)D_80213648);
    func_001520E0(D_80210258, D_801F0B90 + 0x948, 0x40, 0x40, 2);
}
