#include "game/character_equipment.h"
#include "game/character_record.h"
#include "game/icon_coordinate.h"
#include "game/ovl09_draw.h"
/* Keep the unused scenario views separate from the character and display records. */
#define g_player_character_records D_80193BC0
#include "game/scenario_item_views.h"
#undef g_player_character_records

typedef struct {
    u32 w0;
    u32 w1;
} Gfx;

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
    u8 pad[4];
} PlayerChar;

typedef struct {
    f32 v[3];
} Mult151;

extern Gfx *gTitleCardDisplayListCursor;
extern Icon151 D_80213180[];
extern TexMode151 D_80213588[];
extern u16 g_player_soldier_hp_table[];
extern AlternateEquipmentStatAdjustment D_80213088;
extern s8 (*D_80213054[])(u16 v);
extern PlayerChar D_80193BC0_copy[];
extern Character D_80195560_copy[];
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

void func_00151F40(s32 x, s32 y, s32 k) {
    Icon151 *e = &D_80213180[(u16)k];
    { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; };
    { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE4) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)((x + e->w) << 2)) > (0) ? ((s16)((x + e->w) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)((y + e->h) << 2)) > (0) ? ((s16)((y + e->h) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); _g->w1 = ((unsigned int)(((unsigned int)((0)) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)(x << 2)) > (0) ? ((s16)(x << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)(y << 2)) > (0) ? ((s16)(y << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)((0xE1)) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = (unsigned int)((((unsigned int)(((unsigned int)(((e->s << 5) - (((s16)(x << 2) < 0) ? (((s16)(1 << 10) < 0) ? ((((((s16)(x << 2) * (s16)(1 << 10)) >> 7)) > (0) ? ((((s16)(x << 2) * (s16)(1 << 10)) >> 7)) : (0))) : ((((((s16)(x << 2) * (s16)(1 << 10)) >> 7)) < (0) ? ((((s16)(x << 2) * (s16)(1 << 10)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)(((e->t << 5) - (((y << 2) < 0) ? (((s16)(1 << 10) < 0) ? ((((((s16)(y << 2) * (s16)(1 << 10)) >> 7)) > (0) ? ((((s16)(y << 2) * (s16)(1 << 10)) >> 7)) : (0))) : ((((((s16)(y << 2) * (s16)(1 << 10)) >> 7)) < (0) ? ((((s16)(y << 2) * (s16)(1 << 10)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (0))))); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)((0xF1)) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = (unsigned int)((((unsigned int)(((unsigned int)((1 << 10)) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)((1 << 10)) & ((0x01 << (16)) - 1)) << (0))))); }; };
    { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; };
}

void func_001520E0(void *pal, void *img, u16 w, u16 h, u16 mode) {
    TexMode151 *m = &D_80213588[mode];
    { { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xFD) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)((1) - 1) & ((0x01 << (12)) - 1)) << (0))); _g->w1 = (unsigned int)(pal); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE8) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)((256 + (((0) & 0xf) * 16))) & ((0x01 << (9)) - 1)) << (0))); _g->w1 = ((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE6) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xF0) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = ((unsigned int)(((unsigned int)((7)) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((15)) & ((0x01 << (10)) - 1)) << (14))); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; } };
    { { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xFD) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)((1) - 1) & ((0x01 << (12)) - 1)) << (0))); _g->w1 = (unsigned int)(img); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (0))); _g->w1 = ((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(m->cmt) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(m->maskt) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(m->cms) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(m->masks) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE6) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = (((unsigned int)(((unsigned int)(0xF3) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (0)))); _g->w1 = (((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(((((((w) * (h) + 3) >> 2) - 1) < (2047) ? ((((w) * (h) + 3) >> 2) - 1) : (2047)))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((1 << 11) + ((1) > (((w) / 16)) ? (1) : (((w) / 16))) - 1) / ((1) > (((w) / 16)) ? (1) : (((w) / 16))))) & ((0x01 << (12)) - 1)) << (0)))); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)(((((w) >> 1) + 7) >> 3)) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (0))); _g->w1 = ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(m->cmt) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(m->maskt) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(m->cms) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(m->masks) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xF2) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (0))); _g->w1 = ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(((w) - 1) << 2) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)(((h) - 1) << 2) & ((0x01 << (12)) - 1)) << (0))); } };
}

void func_0015239C(u32 pal) {
    Gfx *g;
    g = gTitleCardDisplayListCursor++;
    g->w0 = 0xFD100000;
    g->w1 = pal;
    g = gTitleCardDisplayListCursor++;
    g->w0 = 0xE8000000;
    g->w1 = 0;
    g = gTitleCardDisplayListCursor++;
    g->w0 = 0xF5000100;
    g->w1 = 0x07000000;
    g = gTitleCardDisplayListCursor++;
    g->w0 = 0xE6000000;
    g->w1 = 0;
    g = gTitleCardDisplayListCursor++;
    g->w0 = 0xF0000000;
    g->w1 = 0x073FC000;
    g = gTitleCardDisplayListCursor++;
    g->w0 = 0xE7000000;
    g->w1 = 0;
}

void func_00152448(u32 pal) {
    Gfx *g;
    g = gTitleCardDisplayListCursor++;
    g->w0 = 0xFD100000;
    g->w1 = pal;
    g = gTitleCardDisplayListCursor++;
    g->w0 = 0xE8000000;
    g->w1 = 0;
    g = gTitleCardDisplayListCursor++;
    g->w0 = 0xF5000100;
    g->w1 = 0x07000000;
    g = gTitleCardDisplayListCursor++;
    g->w0 = 0xE6000000;
    g->w1 = 0;
    g = gTitleCardDisplayListCursor++;
    g->w0 = 0xF0000000;
    g->w1 = 0x0703C000;
    g = gTitleCardDisplayListCursor++;
    g->w0 = 0xE7000000;
    g->w1 = 0;
}

void func_001524F4(s32 x0, s32 y0, s32 x1, s32 y1) {
    { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; };
    {
        Gfx *_g = gTitleCardDisplayListCursor++;
        _g->w0 = 0xED000000 | ((unsigned int)(((unsigned int)((s32)((f32)(x0 < 0 ? 0 : x0) * 4.0f)) & ((0x01 << (12)) - 1)) << (12))) |
                 ((unsigned int)(((unsigned int)((s32)((f32)(y0 < 0 ? 0 : y0) * 4.0f)) & ((0x01 << (12)) - 1)) << (0)));
        _g->w1 = ((unsigned int)(((unsigned int)((s32)((f32)(x1 == 320 ? 319 : x1) * 4.0f)) & ((0x01 << (12)) - 1)) << (12))) |
                 ((unsigned int)(((unsigned int)((s32)((f32)(y1 == 240 ? 239 : y1) * 4.0f)) & ((0x01 << (12)) - 1)) << (0)));
    }
    { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; };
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

s16 func_00152BB4(s32 side, s32 idx, s32 k) {
    u8 cls;
    u8 base;
    s16 sum = 0;
    s32 i;
    func_00152C6C(side, idx, &cls, &base);
    for (i = 1; i < 5; i++) {
        sum += (s8)D_80213054[(u8)k](func_00152CD8(side, idx, i));
    }
    return sum;
}

/* Read the two class IDs from the selected persistent character. */
void func_00152C6C(u8 table_mode, u8 character_index, u8 *cls, u8 *secondary_class_out)
{
  Character *character;
  if (character_index >= 100)
  {
    character_index = 0;
  }
  if (!table_mode)
  {
    character = &D_80193BC0_copy[character_index].c;
  }
  else
  {
    character = &D_80195560_copy[character_index];
  }
  *cls = character->cls;
  *secondary_class_out = character->baseCls;
}

/* Read an equipment slot with a class-default fallback. */
u16 func_00152CD8(u8 table_mode, u8 character_index, u8 equipment_slot) {
    Character *character;
    u16 equipment_id;
    u8 cls;
    u8 secondary_class_id;
    if (table_mode == 0) {
        character = &D_80193BC0_copy[character_index].c;
    } else {
        character = &D_80195560_copy[character_index];
    }
    cls = character->cls;
    secondary_class_id = character->baseCls;
    equipment_id = 0;
    switch (equipment_slot) {
        case 1:
            equipment_id = character->items[0];
            break;
        case 2:
            equipment_id = character->items[1];
            break;
        case 3:
            equipment_id = character->items[2];
            break;
        case 4:
            equipment_id = character->items[3];
            break;
    }
    if (equipment_id == 0 && (equipment_slot != 0 & equipment_slot < 5)) {
        equipment_id = D_80213068[equipment_slot](cls, secondary_class_id);
    }
    return equipment_id;
}

s16 func_00152DEC(u8 side, u8 idx, u8 k) {
    s16 sum = 0;
    s32 i;
    for (i = 1; i < 5; i++) {
        sum += D_80213054[k](func_00152E8C(side, idx, i));
    }
    return sum;
}

/* Read the selected class default through the class lookup table. */
static u16 func_00152E8C(u8 table_mode, u8 character_index, u8 selector) {
    Character *character;
    if (table_mode == 0) {
        character = &D_80193BC0_copy[character_index].c;
    } else {
        character = &D_80195560_copy[character_index];
    }
    return D_80213068[selector](character->cls, character->baseCls);
}

/* Read an equipment slot directly from the persistent character. */
u16 func_00152F0C(u8 table_mode, u8 character_index, u8 equipment_slot) {
    Character *character;
    u16 equipment_id;
    if (table_mode == 0) {
        character = &D_80193BC0_copy[character_index].c;
    } else {
        character = &D_80195560_copy[character_index];
    }
    equipment_id = 0;
    switch (equipment_slot) {
        case 1:
            equipment_id = character->items[0];
            break;
        case 2:
            equipment_id = character->items[1];
            break;
        case 3:
            equipment_id = character->items[2];
            break;
        case 4:
            equipment_id = character->items[3];
            break;
    }
    return equipment_id;
}

static inline s16 ItemBonus151(u8 side, u8 idx, u8 k) {
    u8 cls;
    u8 base;
    s16 sum = 0;
    s32 i;
    func_00152C6C(side, idx, &cls, &base);
    for (i = 1; i < 5; i++) {
        sum += (s8)D_80213054[k](func_00152CD8(side, idx, i));
    }
    return sum;
}

u16 func_00152FBC(u8 side, u8 n, u8 kind) {
    Mult151 m = D_80214CC4;
    Character *c;
    u8 idx;
    u8 cls;
    u8 base;
    f32 dex;
    f32 vit;
    f32 bonus;
    u16 r;
    idx = n < 100 ? n : 0;
    if (side == 0) {
        c = &D_80193BC0_copy[idx].c;
    } else {
        c = &D_80195560_copy[idx];
    }
    cls = c->cls;
    base = c->baseCls;
    dex = c->dex;
    vit = c->vit + ItemBonus151(side, idx, 5);
    bonus = ItemBonus151(side, idx, 0);
    r = ((unsigned char)D_8016D2FC((unsigned char)(cls),(unsigned char)(base)) + bonus) / 20.0f * (dex + 50.0f) / 50.0f * (vit + 100.0f) / 100.0f;
    return r * m.v[kind];
}

u16 func_001532B0(u8 side, u8 n, u8 kind) {
    Mult151 m = D_80214CC4;
    Character *c;
    u8 idx;
    u8 cls;
    u8 base;
    f32 str;
    f32 dex;
    f32 bonus;
    u16 r;
    idx = n < 100 ? n : 0;
    if (side == 0) {
        c = &D_80193BC0_copy[idx].c;
    } else {
        c = &D_80195560_copy[idx];
    }
    cls = c->cls;
    base = c->baseCls;
    str = c->str;
    dex = c->dex + ItemBonus151(side, idx, 5);
    bonus = ItemBonus151(side, idx, 0);
    r = ((unsigned char)D_8016D2FC((unsigned char)(cls),(unsigned char)(base)) + bonus) / 20.0f * (str + 50.0f) / 50.0f * (dex + 100.0f) / 100.0f;
    return r * m.v[kind];
}

u16 func_001535A4(u8 side, u8 n, u8 kind) {
    Mult151 m = D_80214CD0;
    Character *c;
    u8 idx;
    u8 cls;
    u8 base;
    f32 intl;
    f32 men;
    f32 bonus;
    u16 r;
    idx = n < 100 ? n : 0;
    if (side == 0) {
        c = &D_80193BC0_copy[idx].c;
    } else {
        c = &D_80195560_copy[idx];
    }
    cls = c->cls;
    base = c->baseCls;
    intl = c->intl;
    men = c->men + ItemBonus151(side, idx, 3);
    bonus = ItemBonus151(side, idx, 2);
    r = ((unsigned char)D_8016D350((unsigned char)(cls),(unsigned char)(base)) + bonus) / 20.0f * (intl + 50.0f) / 50.0f * (men + 100.0f) / 100.0f;
    return r * m.v[kind];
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
    Gfx *g = gTitleCardDisplayListCursor++;
    g->w0 = 0xDE000000;
    g->w1 = (u32)D_80213648;
    func_001520E0(D_80210258, D_801F0B90 + 0x948, 0x40, 0x40, 2);
}
