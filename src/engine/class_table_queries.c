/*
 * Class data for army organization, character creation and battle calculations.
 *
 * Each query reads a 0x48 byte row in g_class_records. Take the low byte of
 * each class ID. Use the primary row when its related_class_id at +0x45 equals the
 * secondary ID, otherwise use the secondary row. The standalone middle attack ID always
 * comes from the secondary row. None of these queries changes the character or the table.
 *
 * For a class edit, change +0x47 for item capacity, +0x36 for slot locks or +0x3D through
 * +0x40 for battle power. To adjust level gains, edit the growth bytes on the secondary
 * row. character_apply_level_up reads that row directly, even when these paired queries
 * choose the primary. For attack inheritance, see class_get_row_attack_id and
 * class_get_row_attack_count.
 */

#include "game/character_record.h"
#include "game/class_field_lookups.h"
#include "game/equipment_data.h"
#include "game/resident_names.h"

/*
 * Masking narrows each argument without checking table bounds. A secondary ID of zero
 * still participates in the comparison.
 */
/* Keep separate returns so KMC can load each field in the branch that selects it. */
#define RETURN_CLASS_FIELD(primary_id, secondary_id, field) \
    int primary = (primary_id) & 0xFF; \
    int alternate = (secondary_id) & 0xFF; \
    if (g_class_records[primary].related_class_id == alternate) { \
        return g_class_records[primary].field; \
    } \
    return g_class_records[alternate].field

/* === Squad inventory and class traits === */

/*
 * Return one member's item capacity at +0x47. Army organization sums these contributions
 * across occupied formation positions before trimming the ten item slots.
 */
u8 class_get_item_capacity(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, item_capacity);
}

/* Return the element at +0x46. Character initialization rolls 1 to 4 for 0xFF. */
u8 class_get_element(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, element);
}

/* Return the complete slot lock mask at +0x36 for the selected class pair. */
u8 class_get_equipment_slot_lock_mask(int primary_class_id, int secondary_class_id)
{
    /*
     * Menu slots 1 to 4 test bits 0x01, 0x02, 0x04 and 0x08. A set bit blocks changing
     * that slot. A clear bit still leaves the equipment presence check.
     */
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, field_36);
}

/* === Battle power coefficients === */

/* Return the +0x3D base shared by physical and dexterity attack power. */
u8 class_get_physical_attack_coefficient(int primary_class_id, int secondary_class_id)
{
    /* Battle adds weapon strength or summed dexterity bonuses before dividing by 6.0. */
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, field_3D[0]);
}

/* Return the +0x3E base. Magic power starts at (base + gear intelligence) / 6.0. */
u8 class_get_magic_attack_coefficient(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, field_3D[1]);
}

/* Return the target's +0x3F physical defense base, scaled by 1/20 in battle. */
u8 class_get_physical_defense_coefficient(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, field_3D[2]);
}

/* Return the target's +0x40 magic defense base, scaled by 1/20 in battle. */
u8 class_get_magic_defense_coefficient(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, field_3D[3]);
}

/* === Base stats and growth === */

/* Return the starting maximum HP halfword at +0x08. */
u16 class_get_base_max_hp(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, base_max_hp);
}

/* Return the +0x0A HP growth byte before rolls and equipment bonuses. */
u8 class_get_max_hp_growth(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, max_hp_growth);
}

/* Return starting strength at +0x0C, before any growth steps. */
u16 class_get_base_strength(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, base_strength);
}

/* Return the +0x0E strength gain before the roll and the shared HP gear bonus. */
u8 class_get_strength_growth(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, strength_growth);
}

/* Return starting vitality from the halfword at +0x10. */
u16 class_get_base_vitality(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, base_vitality);
}

/* Return the class contribution to vitality growth at +0x12. */
u8 class_get_vitality_growth(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, vitality_growth);
}

/* Return starting intelligence from the halfword at +0x14. */
u16 class_get_base_intelligence(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, base_intelligence);
}

/* Return the intelligence growth byte at +0x16 before other bonuses. */
u8 class_get_intelligence_growth(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, intelligence_growth);
}

/* Return starting mentality from the halfword at +0x18. */
u16 class_get_base_mentality(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, base_mentality);
}

/* Return the mentality gain at +0x1A before rolls and gear. */
u8 class_get_mentality_growth(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, mentality_growth);
}

/* Return starting agility from the halfword at +0x1C. */
u16 class_get_base_agility(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, base_agility);
}

/* Return the class contribution to agility growth at +0x1E. */
u8 class_get_agility_growth(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, agility_growth);
}

/* Return starting dexterity from the halfword at +0x20. */
u16 class_get_base_dexterity(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, base_dexterity);
}

/* Return dexterity growth at +0x22, the last of the seven growth bytes. */
u8 class_get_dexterity_growth(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, dexterity_growth);
}

/* Return base luck at +0x23. Initialization writes it after replaying levels. */
u8 class_get_base_luck(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, base_luck);
}

/* Return base alignment at +0x24 for the original class pair at initialization. */
u8 class_get_base_alignment(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, base_alignment);
}

/* === Resistances and movement === */

/* Return physical resistance at +0x25 for element 0. */
u8 class_get_physical_resistance(int primary_class_id, int secondary_class_id)
{
    /*
     * battle_compute_attack_amount adds signed gear bonuses before clamping resistance to
     * 0 through 100. Its elemental cases also add an affinity adjustment.
     */
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, physical_resistance);
}

/* Return air resistance at +0x26 for elements 1, 9 and 13. */
u8 class_get_air_resistance(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, air_resistance);
}

/* Return fire resistance at +0x27 for elements 2, 10 and 14. */
u8 class_get_fire_resistance(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, fire_resistance);
}

/* Return earth resistance at +0x28 for elements 3 and 11. */
u8 class_get_earth_resistance(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, earth_resistance);
}

/* Return water resistance at +0x29 for elements 4 and 12. */
u8 class_get_water_resistance(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, water_resistance);
}

/* Return virtue resistance at +0x2A for element 5, before alignment scaling. */
u8 class_get_virtue_resistance(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, virtue_resistance);
}

/* Return bane resistance at +0x2B for element 6, before alignment scaling. */
u8 class_get_bane_resistance(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, bane_resistance);
}

/*
 * Return the movement code at +0x2C. Battle terrain indexing uses (code - 1) % 7 in
 * unsigned arithmetic.
 */
u8 class_get_movement_type(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, movement_type);
}

/* === Raw formation attacks and unit size === */

/* Return the front attack ID at +0x37. These direct queries pass 0xFF through. */
u8 class_get_front_row_attack_id(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, front_row_attack_id);
}

/* Return the selected class's front attack count at +0x38, independent of its ID. */
u8 class_get_front_row_attack_count(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, front_row_attack_count);
}

/*
 * Return the secondary class's middle attack ID at +0x39. A related primary can supply the
 * middle count even when its own middle ID differs.
 */
u8 class_get_middle_row_attack_id(int primary_class_id, int secondary_class_id)
{
    int alternate_class;
    int entry_offset;
    u8 related_class;

    related_class = g_class_records[primary_class_id & 0xFF].related_class_id;
    alternate_class = secondary_class_id & 0xFF;
    if (related_class != alternate_class) {
        entry_offset = alternate_class * sizeof(CharacterClassRecord);
    } else {
        /* Here related_class equals alternate_class, so both paths reach the same row. */
        entry_offset = related_class * sizeof(CharacterClassRecord);
    }

    return ((CharacterClassRecord *)((u8 *)g_class_records + entry_offset))->middle_row_attack_id;
}

/* Return the middle attack count at +0x3A using the usual class pair test. */
u8 class_get_middle_row_attack_count(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, middle_row_attack_count);
}

/* Return the selected class's rear attack ID at +0x3B without substitution. */
u8 class_get_rear_row_attack_id(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, rear_row_attack_id);
}

/* Return the raw rear attack count at +0x3C, including a possible 0xFF. */
u8 class_get_rear_row_attack_count(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, rear_row_attack_count);
}

/*
 * Return size at +0x04. Formation moves charge two places for size 2 and one otherwise. In
 * func_002190AC, opponent size 0 scales its XP share by 0.8 and size 2 by 1.5.
 */
u8 class_get_unit_size(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, unit_size);
}

/* Element and attack text. Each string starts on a word boundary. */
static const char s_text_80187660[12] = "Physical";
static const char s_text_8018766C[8] = "Wind";
static const char s_text_80187674[8] = "Flame";
static const char s_text_8018767C[8] = "Earth";
static const char s_text_80187684[8] = "Water";
static const char s_text_8018768C[8] = "Virtue";
static const char s_text_80187694[8] = "Bane";
static const char s_text_8018769C[12] = "Drakonite";
static const char s_text_801876A8[12] = "Variable";
static const char s_text_801876B4[12] = "Wind+Flame";
static const char s_text_801876C0[12] = "Flame+Wind";
static const char s_text_801876CC[12] = "Earth+Flame";
static const char s_text_801876D8[12] = "Water+Earth";
static const char s_text_801876E4[12] = "Wind+Bane";
static const char s_text_801876F0[12] = "Flame+Bane";

static const char s_text_801876FC[8] = "Thrust";
static const char s_text_80187704[8] = "Peck";
static const char s_text_8018770C[8] = "Pierce";
static const char s_text_80187714[8] = "Slash";
static const char s_text_8018771C[8] = "Cleave";
static const char s_text_80187724[8] = "Rend";
static const char s_text_8018772C[8] = "Claw";
static const char s_text_80187734[8] = "Bite";
static const char s_text_8018773C[8] = "Strike";
static const char s_text_80187744[8] = "Crush";
static const char s_text_8018774C[8] = "Smash";
static const char s_text_80187754[8] = "Lash";
static const char s_text_8018775C[16] = "Pull Strings";
static const char s_text_8018776C[8] = "Shoot";
static const char s_text_80187774[12] = "Take a Peek";
static const char s_text_80187780[12] = "Flip Over";
static const char s_text_8018778C[12] = "Sonic Boom";
static const char s_text_80187798[12] = "Wind Shot";
static const char s_text_801877A4[20] = "\016Thunder\020cArrow\017";
static const char s_text_801877B8[12] = "Wind Storm";
static const char s_text_801877C4[12] = "Mesmerize";
static const char s_text_801877D0[12] = "Life Drain";
static const char s_text_801877DC[16] = "Throw a Kiss";
static const char s_text_801877EC[20] = "\016Gaze of\020cTerror\017";
static const char s_text_80187800[16] = "Pumpkin Smash";
static const char s_text_80187810[20] = "\016Pumpkin\020cShower\017";
static const char s_text_80187824[8] = "Banish";
static const char s_text_8018782C[8] = "Jihad";
static const char s_text_80187834[16] = "Magic Missile";
static const char s_text_80187844[8] = "Abyss";
static const char s_text_8018784C[20] = "\016Lightning\020cBreath\017";
static const char s_text_80187860[12] = "Fire Breath";
static const char s_text_8018786C[12] = "Acid Breath";
static const char s_text_80187878[16] = "Breath of Cold";
static const char s_text_80187888[16] = "Sacred Breath";
static const char s_text_80187898[16] = "Rotten Breath";
static const char s_text_801878A8[8] = "Petrify";
static const char s_text_801878B0[16] = "Radiant Gale";
static const char s_text_801878C0[16] = "Crimson Note";
static const char s_text_801878D0[12] = "Earthquake";
static const char s_text_801878DC[20] = "\016Clear\020cDisaster\017";
static const char s_text_801878F0[12] = "Divine Ray";
static const char s_text_801878FC[12] = "Evil Dead";
static const char s_text_80187908[12] = "Evocation";
static const char s_text_80187914[12] = "Ninja Art";
static const char s_text_80187920[12] = "Lightning";
static const char s_text_8018792C[16] = "Thunder Flare";
static const char s_text_8018793C[12] = "Shock Bolt";
static const char s_text_80187948[12] = "Thunderbird";
static const char s_text_80187954[12] = "Fireball";
static const char s_text_80187960[12] = "Fire Storm";
static const char s_text_8018796C[20] = "\016Ray of\020cParalysis\017";
static const char s_text_80187980[12] = "Salamander";
static const char s_text_8018798C[12] = "Acid Vapor";
static const char s_text_80187998[12] = "Crag Press";
static const char s_text_801879A4[16] = "Poison Cloud";
static const char s_text_801879B4[8] = "Gnome";
static const char s_text_801879BC[12] = "Ice Blast";
static const char s_text_801879C8[12] = "Ice Field";
static const char s_text_801879D4[16] = "Slumber Mist";
static const char s_text_801879E4[8] = "Fenrir";
static const char s_text_801879EC[8] = "Healing";
static const char s_text_801879F4[16] = "Healing Plus";
static const char s_text_80187A04[16] = "Word of Pain";
static const char s_text_80187A14[12] = "Dark Quest";
static const char s_text_80187A20[12] = "Nightmare";
static const char s_text_80187A2C[12] = "Dark Lore";
static const char s_text_80187A38[8] = "Tempest";
static const char s_text_80187A40[16] = "Annihilation";
static const char s_text_80187A50[16] = "Meteor Strike";
static const char s_text_80187A60[12] = "White Mute";
static const char s_text_80187A6C[12] = "Ionosphere";
static const char s_text_80187A78[12] = "Atmosphere";
static const char s_text_80187A84[12] = "Deep Sleep";
static const char s_text_80187A90[12] = "Plasma Ball";
static const char s_text_80187A9C[16] = "Plasma Storm";
static const char s_text_80187AAC[12] = "Bind Flare";
static const char s_text_80187AB8[12] = "Lava Shot";
static const char s_text_80187AC4[12] = "Lava Flow";
static const char s_text_80187AD0[16] = "Poison Plant";
static const char s_text_80187AE0[16] = "Clay Assault";
static const char s_text_80187AF0[12] = "Blue Spiral";
static const char s_text_80187AFC[12] = "Poison Lime";
static const char s_text_80187B08[8] = "Infest";
static const char s_text_80187B10[8] = "Inferno";
static const char s_text_80187B18[16] = "Black Breeze";
static const char s_text_80187B28[12] = "Dark Blaze";
static const char s_text_80187B34[12] = "Dark Flame";
static const char s_text_80187B40[8] = "Doom";
static const char s_text_80187B48[12] = "Sonic Blast";
static const char s_text_80187B54[12] = "Wind Blast";
static const char s_text_80187B60[12] = "Fire Blast";
static const char s_text_80187B6C[12] = "Earth Blast";
static const char s_text_80187B78[12] = "Aqua Blast";
static const char s_text_80187B84[12] = "Holy Blast";
static const char s_text_80187B90[12] = "Dark Blast";
static const char s_text_80187B9C[12] = "Sonic Blade";
static const char s_text_80187BA8[16] = "Ignis Fatuus";
static const char s_text_80187BB8[16] = "Mirage Slash";
static const char s_text_80187BC8[12] = "Fatal Dance";

s8 *D_80187BD4[] = {
    (s8 *)s_text_80187660, (s8 *)s_text_8018766C,
    (s8 *)s_text_80187674, (s8 *)s_text_8018767C,
    (s8 *)s_text_80187684, (s8 *)s_text_8018768C,
    (s8 *)s_text_80187694, (s8 *)s_text_8018769C,
    (s8 *)s_text_801876A8, (s8 *)s_text_801876B4,
    (s8 *)s_text_801876C0, (s8 *)s_text_801876CC,
    (s8 *)s_text_801876D8, (s8 *)s_text_801876E4,
    (s8 *)s_text_801876F0, (s8 *)g_random_name_resource_keys.text_8018FEB8,
};

/* The first name pointer is the final word of the preceding physical row.
 * Scenario setup writes through the class table at D_8018A9F2. */
CharacterClassRecord g_class_records[] = {
    /* 0 */ {
        (const u8 *)g_random_name_resource_keys.text_80190370, 255, 255, 255, 0,
        65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255, 255, 0, 65535, 65535, 65535, 65535,
        255, 255, 255, 255, 255, 255, 255, { 255, 255, 255, 255 }, 255, 255, 255, 255, 255, 255, 255
    },
    /* 1 */ {
        (const u8 *)g_random_name_resource_keys.text_80190368, 0, 3, 0, 0,
        75, 3, 0, 50, 2, 0, 50, 2, 0, 50, 1, 0, 50, 2, 0, 50, 2, 0, 50, 2, 50,
        50, 50, 50, 50, 50, 50, 50, 50, 2, 0, 73, 153, 0, 0,
        3, 1, 1, 1, 1, 1, 1, { 40, 28, 40, 40 }, 0, 0, 0, 0, 0, 0, 1
    },
    /* 2 */ {
        (const u8 *)g_random_name_resource_keys.text_80190360, 1, 0, 0, 0,
        70, 4, 0, 50, 3, 0, 50, 2, 0, 40, 2, 0, 46, 2, 0, 42, 1, 0, 45, 2, 50,
        50, 45, 50, 50, 50, 50, 50, 50, 2, 0, 1, 159, 135, 220,
        0, 4, 2, 4, 1, 4, 1, { 50, 28, 20, 22 }, 0, 0, 0, 0, 0, 255, 2
    },
    /* 3 */ {
        (const u8 *)g_random_name_resource_keys.text_80190354, 1, 0, 0, 0,
        65, 5, 0, 50, 4, 0, 50, 2, 0, 50, 2, 0, 50, 2, 0, 50, 2, 0, 50, 2, 50,
        50, 50, 50, 50, 50, 50, 50, 50, 2, 0, 2, 168, 142, 222,
        15, 4, 2, 4, 1, 4, 1, { 50, 28, 20, 22 }, 0, 0, 0, 0, 0, 255, 2
    },
    /* 4 */ {
        (const u8 *)g_random_name_resource_keys.text_8019034C, 1, 1, 0, 0,
        65, 3, 0, 50, 3, 0, 45, 1, 0, 45, 2, 0, 48, 2, 0, 50, 2, 0, 52, 2, 50,
        50, 48, 50, 50, 50, 50, 50, 50, 3, 0, 102, 155, 0, 232,
        0, 14, 1, 14, 1, 14, 2, { 48, 28, 20, 23 }, 0, 0, 0, 0, 0, 255, 2
    },
    /* 5 */ {
        (const u8 *)g_random_name_resource_keys.text_80190344, 1, 0, 1, 0,
        95, 4, 0, 70, 4, 0, 65, 3, 0, 55, 2, 0, 61, 3, 0, 52, 3, 0, 60, 2, 50,
        58, 42, 50, 50, 50, 50, 53, 46, 2, 0, 2, 177, 142, 222,
        0, 4, 2, 4, 1, 4, 1, { 55, 31, 25, 24 }, 2, 6, 0, 0, 0, 255, 2
    },
    /* 6 */ {
        (const u8 *)g_random_name_resource_keys.text_80190338, 1, 0, 1, 0,
        95, 4, 0, 70, 4, 0, 65, 4, 0, 55, 2, 0, 61, 3, 0, 52, 3, 0, 60, 2, 48,
        40, 53, 50, 48, 51, 50, 50, 50, 2, 0, 48, 155, 0, 220,
        0, 9, 2, 9, 1, 9, 1, { 58, 29, 28, 23 }, 2, 6, 0, 0, 0, 255, 2
    },
    /* 7 */ {
        (const u8 *)g_random_name_resource_keys.text_80190330, 1, 0, 1, 0,
        95, 3, 0, 70, 4, 0, 65, 2, 0, 55, 2, 0, 61, 4, 0, 52, 4, 0, 60, 4, 50,
        50, 50, 50, 50, 50, 50, 50, 50, 2, 0, 22, 154, 0, 234,
        0, 4, 2, 4, 1, 4, 1, { 54, 37, 20, 24 }, 2, 6, 0, 0, 0, 255, 2
    },
    /* 8 */ {
        (const u8 *)g_random_name_resource_keys.text_80190328, 1, 0, 1, 0,
        100, 4, 0, 74, 3, 0, 68, 4, 0, 58, 2, 0, 64, 3, 0, 54, 2, 0, 63, 2, 50,
        50, 47, 50, 50, 50, 50, 50, 50, 2, 0, 74, 168, 144, 220,
        0, 3, 2, 3, 1, 3, 1, { 50, 34, 30, 22 }, 2, 7, 0, 0, 0, 255, 2
    },
    /* 9 */ {
        (const u8 *)g_random_name_resource_keys.text_8019031C, 1, 0, 1, 0,
        95, 4, 0, 70, 4, 0, 65, 3, 0, 55, 2, 0, 61, 2, 0, 52, 3, 0, 60, 3, 50,
        40, 52, 50, 50, 50, 50, 50, 50, 4, 0, 88, 155, 0, 0,
        0, 12, 2, 12, 2, 12, 1, { 54, 29, 22, 20 }, 2, 6, 0, 0, 0, 255, 2
    },
    /* 10 */ {
        (const u8 *)g_random_name_resource_keys.text_80190310, 1, 0, 1, 0,
        100, 3, 0, 74, 3, 0, 68, 3, 0, 58, 4, 0, 64, 3, 0, 54, 3, 0, 63, 4, 50,
        50, 50, 50, 50, 50, 50, 50, 50, 2, 0, 127, 191, 253, 232,
        0, 13, 2, 13, 2, 13, 1, { 48, 48, 21, 26 }, 2, 7, 0, 0, 0, 255, 1
    },
    /* 11 */ {
        (const u8 *)g_random_name_resource_keys.text_80190308, 1, 0, 0, 0,
        90, 3, 0, 66, 4, 0, 62, 2, 0, 52, 3, 0, 58, 3, 0, 50, 5, 0, 57, 3, 50,
        35, 50, 50, 50, 50, 50, 50, 50, 3, 0, 94, 157, 0, 233,
        0, 6, 2, 6, 1, 6, 1, { 46, 46, 20, 23 }, 2, 5, 0, 0, 0, 255, 1
    },
    /* 12 */ {
        (const u8 *)g_random_name_resource_keys.text_80190300, 1, 0, 1, 0,
        95, 2, 0, 70, 2, 0, 65, 2, 0, 55, 5, 0, 61, 3, 0, 52, 2, 0, 60, 2, 50,
        30, 50, 52, 52, 52, 52, 52, 52, 2, 0, 117, 191, 243, 253,
        0, 45, 1, 45, 1, 45, 2, { 35, 53, 18, 30 }, 2, 6, 0, 0, 0, 255, 1
    },
    /* 13 */ {
        (const u8 *)g_random_name_resource_keys.text_801902F8, 1, 1, 1, 0,
        85, 3, 0, 70, 3, 0, 55, 3, 0, 60, 2, 0, 63, 3, 0, 65, 3, 0, 67, 4, 50,
        48, 50, 50, 50, 50, 50, 50, 50, 3, 0, 103, 155, 0, 231,
        0, 14, 1, 14, 2, 14, 2, { 52, 38, 22, 22 }, 4, 6, 0, 0, 0, 255, 2
    },
    /* 14 */ {
        (const u8 *)g_random_name_resource_keys.text_801902E8, 1, 1, 1, 0,
        85, 4, 0, 70, 4, 0, 55, 4, 0, 60, 3, 0, 63, 3, 0, 65, 2, 0, 67, 3, 50,
        54, 51, 50, 50, 50, 50, 50, 50, 2, 0, 40, 159, 0, 221,
        0, 1, 2, 1, 1, 1, 1, { 50, 39, 24, 24 }, 4, 6, 0, 0, 0, 255, 2
    },
    /* 15 */ {
        (const u8 *)g_random_name_resource_keys.text_801902DC, 1, 1, 1, 0,
        85, 3, 0, 70, 3, 0, 55, 3, 0, 60, 3, 0, 63, 3, 0, 65, 3, 0, 67, 3, 50,
        58, 46, 60, 50, 50, 50, 55, 48, 5, 0, 74, 167, 135, 235,
        0, 5, 2, 5, 1, 51, 2, { 48, 49, 22, 26 }, 4, 6, 0, 0, 0, 255, 2
    },
    /* 16 */ {
        (const u8 *)g_random_name_resource_keys.text_801902D4, 1, 1, 1, 0,
        89, 3, 0, 74, 2, 0, 57, 2, 0, 63, 5, 0, 66, 4, 0, 68, 3, 0, 70, 3, 58,
        45, 50, 54, 54, 54, 54, 54, 54, 2, 0, 117, 207, 243, 236,
        0, 47, 1, 47, 1, 47, 2, { 36, 51, 18, 31 }, 4, 7, 0, 0, 0, 255, 1
    },
    /* 17 */ {
        (const u8 *)g_random_name_resource_keys.text_801902C8, 1, 1, 1, 0,
        85, 2, 0, 70, 2, 0, 55, 2, 0, 60, 4, 0, 63, 4, 0, 65, 2, 0, 67, 2, 50,
        35, 50, 52, 52, 52, 52, 52, 52, 2, 0, 117, 207, 243, 253,
        0, 45, 1, 45, 1, 45, 2, { 34, 47, 17, 31 }, 4, 6, 0, 0, 0, 255, 1
    },
    /* 18 */ {
        (const u8 *)g_random_name_resource_keys.text_801902C0, 1, 1, 1, 0,
        81, 3, 0, 66, 2, 0, 53, 3, 0, 57, 4, 0, 60, 4, 0, 62, 2, 0, 64, 2, 50,
        65, 53, 51, 51, 51, 51, 51, 51, 2, 0, 113, 192, 0, 260,
        0, 52, 1, 52, 1, 52, 2, { 40, 46, 20, 32 }, 4, 5, 0, 0, 0, 255, 1
    },
    /* 19 */ {
        (const u8 *)g_random_name_resource_keys.text_801902B8, 1, 0, 1, 0,
        140, 5, 0, 115, 5, 0, 101, 4, 0, 82, 3, 0, 97, 4, 0, 88, 3, 0, 87, 3, 50,
        70, 42, 50, 50, 50, 50, 50, 50, 2, 0, 15, 178, 142, 223,
        0, 4, 3, 4, 2, 45, 2, { 58, 44, 26, 27 }, 2, 6, 5, 15, 0, 255, 2
    },
    /* 20 */ {
        (const u8 *)g_random_name_resource_keys.text_801902B0, 1, 0, 1, 0,
        150, 5, 0, 125, 5, 0, 109, 5, 0, 88, 2, 0, 105, 3, 0, 96, 3, 0, 93, 3, 50,
        60, 50, 50, 50, 50, 50, 50, 50, 2, 0, 23, 180, 0, 224,
        0, 4, 3, 4, 2, 4, 2, { 60, 34, 30, 31 }, 2, 6, 5, 17, 0, 255, 2
    },
    /* 21 */ {
        (const u8 *)g_random_name_resource_keys.text_801902A0, 1, 0, 1, 0,
        140, 5, 0, 115, 6, 0, 110, 5, 0, 82, 4, 0, 97, 4, 0, 88, 3, 0, 87, 3, 50,
        30, 45, 50, 50, 50, 50, 50, 50, 2, 0, 71, 178, 272, 222,
        0, 5, 2, 5, 2, 45, 2, { 60, 41, 28, 26 }, 2, 6, 6, 15, 0, 255, 2
    },
    /* 22 */ {
        (const u8 *)g_random_name_resource_keys.text_80190290, 1, 0, 1, 0,
        139, 4, 0, 125, 4, 0, 98, 3, 0, 88, 3, 0, 116, 3, 0, 107, 4, 0, 115, 6, 50,
        55, 50, 50, 50, 50, 50, 50, 50, 2, 0, 24, 154, 0, 233,
        0, 4, 3, 4, 2, 17, 2, { 57, 38, 21, 25 }, 2, 6, 7, 17, 0, 255, 2
    },
    /* 23 */ {
        (const u8 *)g_random_name_resource_keys.text_80190284, 1, 0, 1, 0,
        160, 5, 0, 122, 4, 0, 128, 6, 0, 94, 2, 0, 112, 3, 0, 90, 2, 0, 99, 3, 50,
        50, 40, 50, 50, 50, 50, 50, 50, 2, 0, 75, 179, 143, 222,
        0, 3, 2, 3, 2, 3, 2, { 53, 36, 34, 24 }, 2, 7, 8, 19, 0, 255, 2
    },
    /* 24 */ {
        (const u8 *)g_random_name_resource_keys.text_80190274, 1, 0, 1, 0,
        140, 5, 0, 115, 5, 0, 101, 5, 0, 82, 2, 0, 88, 3, 0, 88, 3, 0, 96, 3, 50,
        42, 53, 50, 50, 50, 50, 50, 50, 4, 0, 89, 156, 0, 0,
        0, 12, 2, 12, 2, 12, 2, { 55, 31, 24, 21 }, 2, 6, 9, 15, 0, 255, 2
    },
    /* 25 */ {
        (const u8 *)g_random_name_resource_keys.text_80190268, 1, 0, 1, 0,
        140, 4, 0, 114, 3, 0, 108, 3, 0, 108, 4, 0, 104, 4, 0, 94, 3, 0, 113, 4, 50,
        50, 50, 50, 50, 50, 50, 50, 50, 2, 0, 128, 193, 253, 232,
        0, 13, 3, 13, 2, 13, 2, { 50, 50, 22, 27 }, 2, 7, 10, 17, 0, 255, 1
    },
    /* 26 */ {
        (const u8 *)g_random_name_resource_keys.text_80190258, 1, 0, 1, 0,
        130, 4, 0, 116, 3, 0, 92, 3, 0, 92, 4, 0, 98, 3, 0, 110, 5, 0, 97, 4, 50,
        35, 50, 51, 51, 51, 51, 51, 51, 3, 0, 95, 157, 0, 237,
        0, 6, 3, 6, 2, 50, 2, { 48, 48, 21, 25 }, 2, 5, 11, 15, 0, 255, 2
    },
    /* 27 */ {
        (const u8 *)g_random_name_resource_keys.text_8019024C, 1, 0, 1, 0,
        128, 3, 0, 103, 2, 0, 98, 2, 0, 121, 6, 0, 105, 4, 0, 85, 2, 0, 93, 2, 50,
        28, 50, 53, 53, 53, 53, 53, 53, 2, 0, 118, 193, 243, 253,
        0, 45, 1, 45, 2, 46, 2, { 36, 43, 19, 31 }, 2, 6, 12, 17, 0, 255, 1
    },
    /* 28 */ {
        (const u8 *)g_random_name_resource_keys.text_80190244, 1, 1, 1, 0,
        129, 4, 0, 114, 4, 0, 99, 4, 0, 93, 3, 0, 107, 3, 0, 109, 4, 0, 122, 5, 50,
        45, 50, 50, 50, 50, 50, 50, 50, 3, 0, 111, 156, 0, 235,
        0, 14, 1, 14, 2, 14, 3, { 54, 39, 23, 24 }, 4, 6, 13, 17, 0, 255, 2
    },
    /* 29 */ {
        (const u8 *)g_random_name_resource_keys.text_80190230, 1, 1, 1, 0,
        140, 5, 0, 125, 5, 0, 110, 4, 0, 104, 2, 0, 107, 3, 0, 98, 3, 0, 111, 3, 50,
        57, 55, 50, 50, 50, 50, 50, 50, 2, 0, 43, 158, 0, 235,
        0, 1, 2, 1, 2, 1, 2, { 53, 40, 25, 25 }, 4, 6, 14, 17, 0, 255, 2
    },
    /* 30 */ {
        (const u8 *)g_random_name_resource_keys.text_80190228, 1, 1, 1, 0,
        129, 4, 0, 114, 4, 0, 99, 3, 0, 104, 4, 0, 107, 4, 0, 109, 3, 0, 111, 3, 50,
        62, 40, 50, 50, 50, 50, 50, 50, 5, 0, 77, 169, 136, 222,
        0, 5, 2, 5, 2, 46, 2, { 51, 49, 23, 27 }, 4, 6, 15, 17, 0, 255, 2
    },
    /* 31 */ {
        (const u8 *)g_random_name_resource_keys.text_80190220, 1, 1, 1, 0,
        125, 3, 0, 110, 2, 0, 93, 2, 0, 123, 6, 0, 126, 4, 0, 104, 2, 0, 106, 2, 50,
        33, 50, 53, 53, 53, 53, 53, 53, 2, 0, 118, 208, 243, 253,
        0, 45, 1, 45, 2, 46, 2, { 35, 45, 18, 32 }, 4, 7, 17, 19, 0, 255, 1
    },
    /* 32 */ {
        (const u8 *)g_random_name_resource_keys.text_80190218, 1, 1, 1, 0,
        121, 4, 0, 96, 2, 0, 93, 3, 0, 107, 4, 0, 110, 5, 0, 92, 2, 0, 94, 2, 50,
        78, 53, 52, 52, 52, 52, 52, 52, 2, 0, 114, 194, 0, 260,
        0, 53, 1, 53, 1, 53, 2, { 41, 40, 22, 34 }, 4, 5, 18, 15, 0, 255, 1
    },
    /* 33 */ {
        (const u8 *)g_random_name_resource_keys.text_8019020C, 1, 1, 2, 0,
        65, 3, 0, 50, 2, 0, 45, 1, 0, 48, 4, 0, 55, 4, 0, 50, 2, 0, 52, 2, 60,
        80, 47, 50, 50, 50, 50, 50, 50, 2, 0, 133, 209, 243, 268,
        8, 45, 1, 45, 2, 46, 2, { 30, 54, 19, 27 }, 0, 0, 0, 0, 0, 255, 1
    },
    /* 34 */ {
        (const u8 *)g_random_name_resource_keys.text_80190200, 1, 0, 2, 0,
        75, 4, 0, 68, 4, 0, 52, 3, 0, 62, 3, 0, 52, 4, 0, 53, 3, 0, 54, 3, 55,
        52, 40, 50, 50, 50, 50, 50, 50, 2, 0, 2, 177, 142, 222,
        0, 4, 2, 4, 1, 4, 1, { 57, 36, 20, 26 }, 0, 0, 0, 0, 0, 255, 2
    },
    /* 35 */ {
        (const u8 *)g_random_name_resource_keys.text_80190200, 1, 1, 2, 0,
        71, 4, 0, 62, 4, 0, 50, 3, 0, 68, 3, 0, 55, 4, 0, 57, 3, 0, 52, 3, 56,
        54, 40, 50, 50, 50, 50, 50, 50, 2, 0, 2, 177, 136, 223,
        0, 4, 2, 4, 1, 4, 1, { 55, 38, 20, 27 }, 0, 0, 0, 0, 0, 255, 2
    },
    /* 36 */ {
        (const u8 *)g_random_name_resource_keys.text_801901F0, 1, 1, 1, 0,
        70, 3, 0, 55, 3, 0, 47, 3, 0, 58, 2, 0, 59, 3, 0, 53, 3, 0, 55, 4, 50,
        52, 40, 50, 52, 52, 52, 59, 45, 1, 0, 45, 168, 142, 0,
        0, 3, 2, 28, 1, 28, 2, { 54, 31, 23, 35 }, 0, 0, 0, 0, 0, 255, 2
    },
    /* 37 */ {
        (const u8 *)g_random_name_resource_keys.text_801901E8, 1, 1, 1, 0,
        134, 3, 0, 119, 3, 0, 111, 3, 0, 106, 3, 0, 123, 3, 0, 117, 3, 0, 135, 5, 50,
        54, 42, 50, 52, 52, 52, 65, 43, 1, 0, 45, 169, 142, 0,
        0, 3, 2, 28, 2, 29, 2, { 56, 35, 24, 37 }, 36, 17, 0, 0, 0, 255, 2
    },
    /* 38 */ {
        (const u8 *)g_random_name_resource_keys.text_801901E0, 1, 4, 1, 0,
        76, 2, 0, 55, 2, 0, 53, 2, 0, 22, 6, 0, 49, 4, 0, 44, 2, 0, 48, 3, 49,
        15, 59, 59, 59, 59, 59, 42, 68, 2, 0, 124, 202, 248, 271,
        8, 46, 2, 46, 2, 46, 3, { 30, 36, 30, 41 }, 0, 0, 0, 0, 0, 255, 1
    },
    /* 39 */ {
        (const u8 *)g_random_name_resource_keys.text_801901D8, 1, 0, 0, 0,
        78, 3, 0, 57, 3, 0, 48, 2, 0, 42, 2, 0, 45, 2, 0, 51, 3, 0, 45, 2, 52,
        50, 50, 50, 50, 50, 50, 50, 50, 1, 0, 49, 155, 0, 232,
        0, 9, 2, 9, 1, 9, 1, { 51, 26, 21, 21 }, 0, 0, 0, 0, 0, 255, 2
    },
    /* 40 */ {
        (const u8 *)g_random_name_resource_keys.text_801901D0, 1, 0, 1, 0,
        122, 4, 0, 101, 4, 0, 81, 3, 0, 75, 2, 0, 78, 3, 0, 95, 5, 0, 78, 3, 54,
        62, 50, 50, 50, 50, 50, 50, 50, 1, 0, 50, 156, 0, 233,
        0, 9, 2, 9, 1, 18, 2, { 53, 31, 25, 24 }, 39, 12, 0, 0, 0, 255, 2
    },
    /* 41 */ {
        (const u8 *)g_random_name_resource_keys.text_801901C8, 1, 0, 1, 0,
        118, 4, 0, 97, 4, 0, 78, 3, 0, 72, 2, 0, 75, 3, 0, 91, 4, 0, 75, 4, 53,
        39, 50, 50, 50, 50, 50, 50, 50, 1, 0, 51, 156, 0, 222,
        0, 9, 2, 9, 1, 19, 2, { 55, 30, 24, 22 }, 39, 11, 0, 0, 0, 255, 2
    },
    /* 42 */ {
        (const u8 *)g_random_name_resource_keys.text_801901BC, 1, 0, 0, 0,
        65, 5, 0, 50, 4, 0, 50, 2, 0, 50, 2, 0, 50, 2, 0, 50, 2, 0, 50, 2, 50,
        50, 50, 50, 50, 50, 50, 50, 50, 4, 0, 0, 0, 0, 0,
        0, 7, 3, 7, 2, 7, 1, { 60, 26, 29, 27 }, 0, 0, 0, 0, 0, 255, 2
    },
    /* 43 */ {
        (const u8 *)g_random_name_resource_keys.text_801901B4, 1, 0, 1, 0,
        58, 4, 0, 70, 3, 0, 65, 3, 0, 50, 4, 0, 61, 4, 0, 52, 3, 0, 60, 3, 50,
        30, 53, 50, 50, 50, 50, 44, 59, 2, 0, 0, 217, 0, 270,
        10, 22, 2, 22, 2, 22, 2, { 55, 31, 25, 24 }, 0, 0, 0, 0, 0, 255, 2
    },
    /* 44 */ {
        (const u8 *)g_random_name_resource_keys.text_801901B4, 1, 0, 1, 0,
        58, 4, 0, 70, 3, 0, 65, 3, 0, 50, 4, 0, 61, 4, 0, 52, 3, 0, 60, 3, 50,
        30, 96, 96, 96, 96, 96, 60, 96, 7, 0, 0, 217, 0, 270,
        10, 15, 1, 15, 1, 16, 1, { 0, 0, 99, 99 }, 0, 0, 0, 0, 0, 255, 2
    },
    /* 45 */ {
        (const u8 *)g_random_name_resource_keys.text_801901AC, 1, 0, 0, 0,
        70, 4, 0, 50, 3, 0, 50, 2, 0, 40, 1, 0, 46, 2, 0, 42, 2, 0, 45, 2, 50,
        20, 50, 50, 50, 50, 50, 50, 50, 6, 0, 0, 205, 0, 0,
        0, 8, 2, 8, 1, 8, 1, { 50, 26, 21, 22 }, 0, 0, 0, 0, 0, 255, 2
    },
    /* 46 */ {
        (const u8 *)g_random_name_resource_keys.text_801901AC, 1, 1, 0, 0,
        65, 3, 0, 50, 3, 0, 45, 1, 0, 45, 1, 0, 48, 2, 0, 43, 2, 0, 46, 2, 50,
        20, 50, 50, 50, 50, 50, 50, 50, 6, 0, 0, 205, 0, 0,
        0, 8, 2, 8, 1, 8, 1, { 49, 26, 20, 23 }, 0, 0, 0, 0, 0, 255, 2
    },
    /* 47 */ {
        (const u8 *)g_random_name_resource_keys.text_801901A0, 1, 4, 0, 0,
        65, 3, 0, 50, 4, 0, 40, 1, 0, 50, 1, 0, 51, 2, 0, 45, 3, 0, 45, 3, 50,
        15, 50, 50, 50, 50, 50, 50, 50, 2, 0, 49, 190, 0, 0,
        0, 9, 2, 9, 1, 9, 1, { 55, 26, 18, 37 }, 0, 0, 0, 0, 0, 255, 2
    },
    /* 48 */ {
        (const u8 *)g_random_name_resource_keys.text_80190198, 1, 4, 0, 0,
        65, 2, 0, 50, 2, 0, 40, 1, 0, 48, 4, 0, 51, 2, 0, 52, 2, 0, 55, 2, 50,
        10, 50, 50, 50, 50, 50, 50, 55, 1, 0, 0, 190, 0, 0,
        0, 54, 1, 54, 1, 54, 2, { 35, 50, 30, 22 }, 0, 0, 0, 0, 0, 255, 1
    },
    /* 49 */ {
        (const u8 *)g_random_name_resource_keys.text_80190190, 1, 1, 1, 0,
        70, 3, 0, 62, 3, 0, 52, 2, 0, 43, 2, 0, 59, 3, 0, 58, 4, 0, 62, 4, 49,
        55, 60, 50, 50, 50, 50, 50, 50, 2, 0, 104, 155, 0, 0,
        0, 25, 1, 14, 1, 14, 2, { 52, 44, 24, 31 }, 0, 0, 0, 0, 0, 255, 2
    },
    /* 50 */ {
        (const u8 *)g_random_name_resource_keys.text_80190184, 1, 0, 0, 0,
        78, 3, 0, 49, 3, 0, 55, 5, 0, 38, 1, 0, 72, 2, 0, 42, 3, 0, 66, 1, 40,
        25, 50, 50, 50, 50, 50, 50, 50, 3, 0, 0, 206, 0, 267,
        8, 26, 2, 26, 1, 27, 1, { 45, 38, 22, 24 }, 0, 0, 0, 0, 0, 255, 2
    },
    /* 51 */ {
        (const u8 *)g_random_name_resource_keys.text_8019017C, 1, 1, 0, 0,
        49, 2, 0, 38, 1, 0, 42, 2, 0, 45, 3, 0, 61, 5, 0, 37, 5, 0, 57, 4, 52,
        60, 50, 50, 50, 50, 50, 50, 50, 1, 0, 0, 216, 0, 0,
        2, 23, 1, 23, 1, 30, 2, { 27, 54, 15, 30 }, 0, 0, 0, 0, 0, 255, 1
    },
    /* 52 */ {
        (const u8 *)g_random_name_resource_keys.text_80190174, 1, 0, 0, 0,
        52, 2, 0, 42, 1, 0, 40, 2, 0, 48, 4, 0, 50, 5, 0, 39, 5, 0, 54, 5, 60,
        40, 50, 50, 50, 50, 50, 50, 50, 1, 0, 0, 0, 0, 0,
        0, 24, 1, 24, 1, 31, 2, { 29, 50, 16, 29 }, 0, 0, 0, 0, 0, 255, 1
    },
    /* 53 */ {
        (const u8 *)g_random_name_resource_keys.text_8019016C, 1, 0, 0, 0,
        72, 4, 0, 55, 4, 0, 58, 2, 0, 52, 1, 0, 48, 2, 0, 52, 3, 0, 59, 1, 46,
        50, 50, 50, 50, 50, 50, 50, 50, 2, 0, 1, 168, 0, 0,
        0, 4, 2, 4, 1, 4, 1, { 48, 24, 20, 22 }, 0, 0, 0, 0, 0, 255, 2
    },
    /* 54 */ {
        (const u8 *)g_random_name_resource_keys.text_80190164, 1, 0, 1, 0,
        78, 3, 0, 57, 3, 0, 48, 2, 0, 42, 4, 0, 45, 3, 0, 58, 3, 0, 45, 3, 52,
        60, 55, 50, 50, 50, 50, 48, 55, 3, 0, 59, 156, 0, 0,
        0, 9, 2, 9, 2, 45, 2, { 51, 46, 21, 28 }, 0, 0, 0, 0, 0, 255, 2
    },
    /* 55 */ {
        (const u8 *)g_random_name_resource_keys.text_8019015C, 2, 2, 0, 0,
        85, 6, 0, 88, 5, 0, 70, 4, 0, 45, 2, 0, 50, 3, 0, 40, 2, 0, 45, 2, 45,
        35, 50, 50, 50, 50, 50, 46, 59, 2, 0, 61, 155, 0, 0,
        0, 10, 3, 10, 2, 10, 1, { 59, 26, 25, 23 }, 0, 0, 0, 0, 0, 0, 4
    },
    /* 56 */ {
        (const u8 *)g_random_name_resource_keys.text_8019014C, 2, 2, 0, 0,
        89, 4, 0, 78, 3, 0, 72, 4, 0, 55, 1, 0, 75, 2, 0, 45, 1, 0, 58, 2, 50,
        50, 52, 50, 50, 50, 50, 50, 50, 2, 0, 0, 0, 0, 0,
        0, 8, 2, 8, 1, 8, 1, { 57, 26, 24, 24 }, 0, 0, 0, 0, 0, 255, 3
    },
    /* 57 */ {
        (const u8 *)g_random_name_resource_keys.text_80190138, 2, 2, 0, 0,
        124, 5, 0, 106, 4, 0, 107, 4, 0, 69, 2, 0, 96, 3, 0, 59, 3, 0, 79, 4, 50,
        50, 54, 50, 50, 50, 50, 50, 50, 2, 0, 0, 0, 0, 0,
        0, 8, 2, 8, 1, 32, 1, { 61, 31, 27, 26 }, 56, 8, 0, 0, 0, 1, 4
    },
    /* 58 */ {
        (const u8 *)g_random_name_resource_keys.text_8019012C, 2, 2, 0, 0,
        124, 5, 0, 106, 5, 0, 107, 4, 0, 69, 2, 0, 96, 3, 0, 59, 3, 0, 79, 3, 50,
        50, 54, 50, 50, 50, 50, 50, 50, 4, 0, 0, 0, 0, 0,
        0, 8, 2, 8, 1, 33, 1, { 62, 32, 27, 26 }, 56, 8, 0, 0, 0, 2, 4
    },
    /* 59 */ {
        (const u8 *)g_random_name_resource_keys.text_8019011C, 2, 2, 0, 0,
        124, 6, 0, 106, 4, 0, 107, 5, 0, 69, 2, 0, 96, 3, 0, 59, 2, 0, 79, 3, 50,
        50, 54, 50, 50, 50, 50, 50, 50, 2, 0, 0, 0, 0, 0,
        0, 8, 2, 8, 1, 34, 1, { 59, 31, 29, 27 }, 56, 8, 0, 0, 0, 3, 4
    },
    /* 60 */ {
        (const u8 *)g_random_name_resource_keys.text_80190110, 2, 2, 0, 0,
        124, 5, 0, 106, 4, 0, 107, 4, 0, 69, 2, 0, 96, 4, 0, 59, 2, 0, 79, 4, 50,
        50, 54, 50, 50, 50, 50, 50, 50, 6, 0, 0, 0, 0, 0,
        0, 8, 2, 8, 1, 35, 1, { 60, 32, 28, 28 }, 56, 8, 0, 0, 0, 4, 4
    },
    /* 61 */ {
        (const u8 *)g_random_name_resource_keys.text_801900FC, 2, 2, 0, 0,
        129, 5, 0, 110, 4, 0, 112, 5, 0, 71, 3, 0, 99, 3, 0, 61, 2, 0, 82, 3, 50,
        75, 55, 50, 50, 50, 50, 50, 50, 5, 0, 0, 0, 0, 0,
        0, 8, 2, 8, 1, 36, 1, { 61, 33, 28, 28 }, 56, 9, 0, 0, 0, 255, 4
    },
    /* 62 */ {
        (const u8 *)g_random_name_resource_keys.text_801900EC, 2, 2, 0, 0,
        129, 5, 0, 110, 5, 0, 112, 4, 0, 71, 3, 0, 99, 3, 0, 61, 2, 0, 82, 4, 50,
        25, 55, 50, 50, 50, 50, 50, 50, 2, 0, 0, 0, 0, 0,
        0, 8, 2, 8, 1, 37, 1, { 62, 32, 27, 27 }, 56, 9, 0, 0, 0, 255, 4
    },
    /* 63 */ {
        (const u8 *)g_random_name_resource_keys.text_801900DC, 2, 2, 0, 0,
        172, 6, 0, 146, 5, 0, 147, 5, 0, 93, 3, 0, 128, 4, 0, 91, 3, 0, 119, 4, 50,
        50, 57, 50, 50, 50, 50, 50, 50, 2, 0, 0, 0, 0, 0,
        0, 32, 2, 32, 2, 39, 2, { 62, 48, 28, 29 }, 56, 8, 57, 16, 0, 1, 4
    },
    /* 64 */ {
        (const u8 *)g_random_name_resource_keys.text_801900D0, 2, 2, 0, 0,
        172, 6, 0, 154, 5, 0, 147, 5, 0, 93, 3, 0, 128, 4, 0, 91, 3, 0, 111, 3, 50,
        50, 58, 50, 50, 50, 50, 50, 50, 4, 0, 0, 0, 0, 0,
        0, 33, 2, 33, 2, 40, 2, { 63, 49, 28, 29 }, 56, 8, 58, 16, 0, 2, 4
    },
    /* 65 */ {
        (const u8 *)g_random_name_resource_keys.text_801900C4, 2, 2, 0, 0,
        180, 7, 0, 146, 6, 0, 155, 6, 0, 93, 3, 0, 128, 4, 0, 83, 2, 0, 111, 3, 50,
        50, 60, 50, 50, 50, 50, 50, 50, 2, 0, 0, 0, 0, 0,
        0, 34, 2, 34, 2, 41, 2, { 60, 48, 30, 30 }, 56, 8, 59, 16, 0, 3, 4
    },
    /* 66 */ {
        (const u8 *)g_random_name_resource_keys.text_801900BC, 2, 2, 0, 0,
        172, 6, 0, 146, 5, 0, 147, 5, 0, 93, 3, 0, 136, 5, 0, 83, 2, 0, 119, 4, 50,
        50, 58, 50, 50, 50, 50, 50, 50, 6, 0, 0, 0, 0, 0,
        0, 35, 2, 35, 2, 42, 2, { 61, 49, 29, 31 }, 56, 8, 60, 16, 0, 4, 4
    },
    /* 67 */ {
        (const u8 *)g_random_name_resource_keys.text_801900B4, 2, 2, 0, 0,
        177, 6, 0, 150, 5, 0, 160, 6, 0, 103, 4, 0, 131, 4, 0, 85, 2, 0, 114, 3, 50,
        80, 59, 50, 50, 50, 50, 50, 50, 5, 0, 0, 0, 0, 0,
        0, 36, 2, 36, 2, 43, 2, { 62, 50, 29, 31 }, 56, 9, 61, 17, 0, 255, 4
    },
    /* 68 */ {
        (const u8 *)g_random_name_resource_keys.text_801900AC, 2, 2, 0, 0,
        177, 6, 0, 158, 5, 0, 152, 5, 0, 103, 4, 0, 131, 4, 0, 85, 2, 0, 122, 4, 50,
        20, 58, 50, 50, 50, 50, 50, 50, 2, 0, 0, 0, 0, 0,
        0, 37, 2, 37, 2, 44, 2, { 63, 49, 28, 30 }, 56, 9, 62, 17, 0, 255, 4
    },
    /* 69 */ {
        (const u8 *)g_random_name_resource_keys.text_801900A4, 2, 2, 0, 0,
        90, 3, 0, 78, 4, 0, 72, 4, 0, 54, 2, 0, 75, 2, 0, 62, 4, 0, 52, 3, 50,
        45, 50, 50, 55, 50, 50, 50, 50, 1, 0, 0, 0, 0, 0,
        0, 8, 2, 8, 2, 8, 1, { 57, 26, 24, 25 }, 0, 0, 0, 0, 0, 255, 3
    },
    /* 70 */ {
        (const u8 *)g_random_name_resource_keys.text_8019009C, 2, 2, 0, 0,
        138, 4, 0, 138, 4, 0, 132, 4, 0, 90, 2, 0, 111, 3, 0, 122, 5, 0, 100, 3, 50,
        40, 53, 50, 58, 50, 50, 50, 50, 1, 0, 0, 0, 0, 0,
        0, 8, 2, 8, 2, 33, 2, { 59, 46, 26, 26 }, 69, 13, 0, 0, 0, 255, 3
    },
    /* 71 */ {
        (const u8 *)g_random_name_resource_keys.text_80190094, 2, 2, 0, 0,
        82, 3, 0, 72, 3, 0, 65, 3, 0, 58, 2, 0, 70, 2, 0, 59, 5, 0, 45, 3, 50,
        55, 50, 55, 50, 50, 50, 50, 50, 1, 0, 0, 0, 0, 0,
        0, 7, 2, 7, 1, 18, 2, { 56, 41, 24, 24 }, 0, 0, 0, 0, 0, 255, 3
    },
    /* 72 */ {
        (const u8 *)g_random_name_resource_keys.text_80190088, 2, 2, 0, 0,
        126, 4, 0, 116, 4, 0, 109, 4, 0, 91, 3, 0, 103, 3, 0, 125, 5, 0, 89, 4, 50,
        60, 52, 58, 50, 50, 50, 50, 50, 1, 0, 0, 0, 0, 0,
        0, 7, 2, 7, 1, 20, 2, { 57, 44, 26, 25 }, 71, 12, 0, 0, 0, 255, 3
    },
    /* 73 */ {
        (const u8 *)g_random_name_resource_keys.text_8019007C, 2, 2, 0, 0,
        78, 4, 0, 62, 4, 0, 72, 4, 0, 52, 1, 0, 59, 2, 0, 57, 5, 0, 55, 5, 50,
        35, 50, 50, 50, 50, 50, 50, 50, 1, 0, 0, 0, 0, 0,
        0, 2, 2, 2, 1, 38, 2, { 57, 42, 28, 30 }, 0, 0, 0, 0, 0, 255, 4
    },
    /* 74 */ {
        (const u8 *)g_random_name_resource_keys.text_80190074, 2, 2, 0, 0,
        88, 3, 0, 70, 3, 0, 60, 3, 0, 62, 5, 0, 53, 4, 0, 55, 4, 0, 59, 4, 50,
        65, 50, 53, 53, 53, 53, 53, 53, 1, 0, 0, 0, 0, 0,
        0, 7, 2, 49, 1, 49, 2, { 52, 54, 24, 35 }, 0, 0, 0, 0, 0, 255, 3
    },
    /* 75 */ {
        (const u8 *)g_random_name_resource_keys.text_80190068, 2, 2, 0, 0,
        75, 4, 0, 82, 4, 0, 81, 4, 0, 45, 3, 0, 55, 2, 0, 45, 3, 0, 65, 2, 50,
        45, 52, 50, 55, 50, 50, 50, 50, 4, 0, 0, 0, 0, 0,
        0, 8, 3, 8, 2, 8, 1, { 60, 26, 27, 25 }, 0, 0, 0, 0, 0, 255, 4
    },
    /* 76 */ {
        (const u8 *)g_random_name_resource_keys.text_8019005C, 2, 2, 0, 0,
        130, 5, 0, 137, 5, 0, 136, 4, 0, 89, 4, 0, 88, 2, 0, 89, 3, 0, 98, 2, 50,
        30, 55, 50, 58, 50, 50, 50, 50, 4, 0, 0, 0, 0, 0,
        0, 8, 3, 8, 2, 21, 2, { 62, 46, 28, 28 }, 75, 12, 0, 0, 0, 255, 4
    },
    /* 77 */ {
        (const u8 *)g_random_name_resource_keys.text_80190054, 1, 3, 0, 0,
        65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255, 7, 0, 0, 0, 0, 0,
        2, 0, 255, 0, 255, 0, 255, { 255, 255, 255, 255 }, 0, 0, 0, 0, 0, 255, 255
    },
    /* 78 */ {
        (const u8 *)g_random_name_resource_keys.text_8019004C, 2, 2, 0, 0,
        100, 4, 0, 62, 4, 0, 79, 5, 0, 31, 2, 0, 33, 2, 0, 33, 2, 0, 40, 3, 50,
        50, 65, 48, 50, 78, 58, 50, 50, 4, 0, 0, 0, 0, 0,
        0, 11, 3, 11, 2, 11, 1, { 50, 26, 40, 42 }, 0, 0, 0, 0, 0, 255, 4
    },
    /* 79 */ {
        (const u8 *)g_random_name_resource_keys.text_80190040, 2, 2, 0, 0,
        140, 4, 0, 102, 4, 0, 127, 6, 0, 55, 2, 0, 57, 3, 0, 57, 2, 0, 72, 3, 50,
        48, 66, 42, 50, 82, 50, 48, 58, 4, 0, 0, 0, 0, 0,
        0, 11, 3, 11, 2, 11, 1, { 51, 26, 42, 44 }, 78, 9, 0, 0, 0, 255, 4
    },
    /* 80 */ {
        (const u8 *)g_random_name_resource_keys.text_80190034, 2, 2, 0, 0,
        180, 4, 0, 142, 5, 0, 183, 6, 0, 79, 2, 0, 89, 3, 0, 81, 3, 0, 104, 3, 50,
        55, 68, 75, 72, 55, 48, 60, 45, 4, 0, 0, 0, 0, 0,
        0, 11, 3, 11, 2, 11, 1, { 53, 26, 44, 47 }, 78, 9, 79, 17, 0, 255, 4
    },
    /* 81 */ {
        (const u8 *)g_random_name_resource_keys.text_80190028, 1, 0, 1, 0,
        70, 4, 0, 50, 4, 0, 50, 2, 0, 40, 3, 0, 46, 2, 0, 51, 2, 0, 45, 2, 50,
        50, 50, 52, 52, 52, 52, 52, 52, 2, 0, 1, 168, 275, 0,
        4, 4, 2, 4, 1, 45, 2, { 55, 50, 25, 24 }, 0, 0, 0, 0, 0, 255, 2
    },
    /* 82 */ {
        (const u8 *)g_random_name_resource_keys.text_8019001C, 1, 0, 2, 0,
        70, 4, 0, 50, 4, 0, 50, 2, 0, 40, 3, 0, 46, 3, 0, 51, 2, 0, 45, 3, 50,
        50, 50, 53, 53, 53, 53, 53, 53, 2, 0, 2, 169, 275, 0,
        4, 4, 2, 4, 2, 46, 2, { 58, 47, 26, 26 }, 0, 0, 0, 0, 0, 255, 2
    },
    /* 83 */ {
        (const u8 *)g_random_name_resource_keys.text_80190014, 1, 0, 2, 0,
        70, 5, 0, 50, 5, 0, 50, 3, 0, 40, 3, 0, 46, 3, 0, 51, 3, 0, 45, 4, 50,
        50, 50, 55, 55, 55, 55, 55, 55, 2, 0, 2, 178, 275, 0,
        4, 4, 3, 4, 2, 145, 2, { 60, 48, 29, 27 }, 0, 0, 0, 0, 0, 255, 2
    },
    /* 84 */ {
        (const u8 *)g_random_name_resource_keys.text_80190028, 1, 0, 1, 0,
        95, 4, 0, 70, 4, 0, 65, 3, 0, 55, 2, 0, 61, 3, 0, 52, 3, 0, 60, 2, 50,
        42, 50, 52, 52, 52, 52, 55, 48, 2, 0, 2, 177, 275, 0,
        4, 4, 2, 4, 2, 4, 2, { 55, 31, 26, 25 }, 2, 6, 0, 0, 0, 255, 2
    },
    /* 85 */ {
        (const u8 *)g_random_name_resource_keys.text_8019000C, 1, 0, 2, 0,
        140, 5, 0, 115, 5, 0, 101, 4, 0, 82, 3, 0, 97, 4, 0, 88, 3, 0, 87, 3, 50,
        42, 50, 53, 53, 53, 53, 55, 50, 2, 0, 15, 178, 275, 0,
        4, 4, 3, 4, 2, 45, 2, { 58, 44, 28, 27 }, 2, 6, 5, 15, 0, 255, 2
    },
    /* 86 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FFFC, 1, 1, 1, 0,
        85, 3, 0, 70, 3, 0, 55, 3, 0, 60, 3, 0, 63, 3, 0, 65, 3, 0, 67, 3, 50,
        48, 52, 60, 53, 53, 53, 58, 50, 5, 0, 74, 167, 135, 0,
        0, 5, 2, 5, 1, 51, 2, { 50, 50, 24, 27 }, 4, 6, 0, 0, 0, 255, 2
    },
    /* 87 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FFF0, 1, 1, 2, 0,
        129, 4, 0, 114, 4, 0, 99, 3, 0, 104, 4, 0, 107, 4, 0, 109, 3, 0, 111, 3, 50,
        48, 50, 62, 55, 55, 55, 60, 52, 5, 0, 77, 169, 136, 0,
        0, 5, 2, 5, 2, 46, 2, { 54, 52, 25, 30 }, 4, 6, 15, 17, 0, 255, 2
    },
    /* 88 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FFE8, 1, 0, 2, 0,
        70, 5, 0, 50, 5, 0, 50, 5, 0, 40, 3, 0, 46, 4, 0, 51, 3, 0, 45, 3, 54,
        50, 50, 53, 53, 53, 53, 53, 53, 2, 0, 27, 172, 276, 0,
        4, 4, 3, 4, 3, 45, 2, { 61, 48, 29, 29 }, 0, 0, 0, 0, 0, 2, 2
    },
    /* 89 */ {
        (const u8 *)g_random_name_resource_keys.text_80190014, 1, 0, 2, 0,
        70, 5, 0, 50, 5, 0, 50, 3, 0, 40, 3, 0, 46, 3, 0, 55, 3, 0, 45, 4, 50,
        58, 50, 53, 53, 53, 53, 53, 53, 2, 0, 39, 182, 276, 0,
        5, 4, 3, 4, 2, 153, 2, { 59, 48, 27, 29 }, 0, 0, 0, 0, 0, 1, 2
    },
    /* 90 */ {
        (const u8 *)g_random_name_resource_keys.text_80190274, 1, 0, 1, 0,
        145, 5, 0, 120, 5, 0, 106, 5, 0, 87, 2, 0, 93, 3, 0, 93, 3, 0, 101, 3, 48,
        42, 50, 50, 50, 50, 50, 50, 50, 4, 0, 89, 156, 0, 0,
        0, 12, 2, 12, 2, 12, 2, { 57, 33, 26, 23 }, 2, 6, 9, 15, 90, 1, 2
    },
    /* 91 */ {
        (const u8 *)g_random_name_resource_keys.text_80190218, 1, 1, 1, 0,
        126, 4, 0, 101, 2, 0, 98, 3, 0, 112, 4, 0, 115, 5, 0, 97, 2, 0, 99, 2, 55,
        78, 50, 54, 54, 54, 54, 59, 49, 2, 0, 114, 194, 0, 260,
        0, 53, 1, 53, 1, 53, 2, { 43, 44, 24, 36 }, 4, 5, 18, 15, 91, 3, 1
    },
    /* 92 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FFE0, 1, 0, 1, 0,
        128, 3, 0, 103, 2, 0, 98, 2, 0, 121, 6, 0, 105, 4, 0, 85, 2, 0, 93, 2, 51,
        31, 50, 55, 55, 55, 55, 50, 60, 2, 0, 125, 193, 243, 253,
        1, 47, 1, 45, 2, 46, 2, { 38, 45, 21, 33 }, 2, 6, 12, 17, 0, 4, 1
    },
    /* 93 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FFD4, 1, 0, 1, 0,
        60, 4, 0, 60, 3, 0, 36, 3, 0, 22, 4, 0, 42, 3, 0, 26, 5, 0, 27, 4, 47,
        52, 50, 50, 50, 50, 50, 50, 50, 2, 0, 96, 160, 0, 233,
        0, 6, 3, 6, 2, 158, 2, { 54, 42, 23, 26 }, 0, 0, 0, 0, 114, 1, 2
    },
    /* 94 */ {
        (const u8 *)g_random_name_resource_keys.text_80190200, 1, 1, 2, 0,
        71, 4, 0, 62, 4, 0, 50, 3, 0, 68, 3, 0, 55, 4, 0, 57, 3, 0, 52, 3, 56,
        54, 48, 50, 50, 50, 50, 50, 50, 2, 0, 2, 177, 136, 223,
        0, 4, 2, 4, 2, 4, 1, { 58, 38, 20, 27 }, 0, 0, 0, 0, 94, 2, 2
    },
    /* 95 */ {
        (const u8 *)g_random_name_resource_keys.text_80190354, 1, 0, 1, 0,
        70, 5, 0, 50, 5, 0, 50, 5, 0, 40, 3, 0, 46, 4, 0, 42, 4, 0, 45, 4, 46,
        19, 48, 50, 50, 50, 50, 50, 50, 2, 0, 2, 177, 0, 0,
        0, 4, 2, 4, 1, 4, 1, { 55, 31, 25, 24 }, 0, 0, 0, 0, 0, 2, 2
    },
    /* 96 */ {
        (const u8 *)g_random_name_resource_keys.text_801901BC, 1, 0, 1, 0,
        70, 5, 0, 50, 5, 0, 50, 5, 0, 40, 3, 0, 46, 4, 0, 42, 4, 0, 45, 4, 46,
        19, 50, 55, 55, 55, 55, 50, 60, 2, 0, 2, 177, 0, 0,
        15, 7, 3, 7, 2, 7, 1, { 62, 32, 33, 31 }, 0, 0, 0, 0, 0, 2, 2
    },
    /* 97 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FFC8, 1, 0, 2, 0,
        70, 5, 0, 53, 5, 0, 50, 5, 0, 41, 4, 0, 46, 4, 0, 42, 3, 0, 45, 4, 52,
        71, 50, 53, 53, 53, 53, 55, 53, 2, 0, 15, 168, 275, 0,
        4, 4, 3, 4, 2, 125, 2, { 58, 49, 28, 30 }, 0, 0, 0, 0, 0, 4, 2
    },
    /* 98 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FFBC, 1, 0, 1, 0,
        70, 4, 0, 51, 3, 0, 50, 5, 0, 49, 5, 0, 46, 4, 0, 42, 4, 0, 45, 5, 42,
        50, 52, 50, 50, 50, 50, 50, 50, 2, 0, 47, 218, 166, 0,
        0, 1, 2, 1, 2, 127, 2, { 50, 58, 26, 32 }, 0, 0, 0, 0, 0, 3, 2
    },
    /* 99 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FFB0, 1, 0, 1, 0,
        70, 5, 0, 55, 5, 0, 50, 4, 0, 42, 4, 0, 46, 5, 0, 42, 4, 0, 45, 4, 50,
        50, 58, 50, 50, 50, 50, 50, 50, 2, 0, 21, 183, 273, 0,
        0, 4, 2, 4, 2, 97, 2, { 50, 53, 32, 31 }, 0, 0, 0, 0, 0, 4, 2
    },
    /* 100 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FFA0, 1, 3, 0, 0,
        65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255, 7, 0, 0, 0, 0, 0,
        0, 0, 255, 0, 255, 0, 255, { 255, 255, 255, 255 }, 0, 0, 0, 0, 0, 255, 255
    },
    /* 101 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FF90, 1, 0, 1, 0,
        70, 5, 0, 48, 4, 0, 50, 4, 0, 46, 5, 0, 46, 5, 0, 42, 4, 0, 45, 3, 50,
        50, 55, 50, 50, 50, 50, 50, 50, 2, 0, 126, 219, 274, 269,
        0, 119, 2, 119, 2, 120, 2, { 50, 54, 28, 30 }, 0, 0, 0, 0, 0, 2, 2
    },
    /* 102 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FF80, 1, 0, 2, 0,
        70, 5, 0, 46, 5, 0, 50, 5, 0, 44, 4, 0, 46, 5, 0, 42, 4, 0, 45, 5, 50,
        50, 55, 50, 50, 50, 50, 50, 50, 2, 0, 17, 185, 277, 0,
        0, 4, 3, 4, 2, 132, 2, { 50, 52, 30, 32 }, 0, 0, 0, 0, 0, 1, 2
    },
    /* 103 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FF6C, 1, 0, 1, 0,
        70, 5, 0, 55, 4, 0, 50, 5, 0, 44, 5, 0, 46, 4, 0, 42, 4, 0, 45, 4, 50,
        50, 55, 50, 50, 50, 50, 50, 50, 2, 0, 46, 181, 0, 0,
        0, 3, 3, 3, 2, 49, 2, { 50, 52, 30, 32 }, 0, 0, 0, 0, 0, 2, 2
    },
    /* 104 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FF6C, 1, 0, 1, 0,
        70, 5, 0, 55, 4, 0, 50, 4, 0, 41, 2, 0, 46, 3, 0, 42, 3, 0, 45, 5, 50,
        50, 54, 50, 50, 50, 50, 50, 50, 2, 0, 44, 173, 0, 0,
        0, 4, 3, 4, 2, 157, 2, { 50, 51, 30, 32 }, 0, 0, 0, 0, 0, 4, 2
    },
    /* 105 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FF6C, 1, 0, 1, 0,
        70, 5, 0, 53, 4, 0, 50, 4, 0, 45, 4, 0, 46, 4, 0, 42, 3, 0, 45, 4, 50,
        50, 54, 50, 50, 50, 50, 50, 50, 2, 0, 6, 179, 0, 0,
        0, 4, 3, 4, 2, 46, 2, { 50, 51, 30, 32 }, 0, 0, 0, 0, 0, 3, 2
    },
    /* 106 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FF6C, 1, 0, 1, 0,
        70, 5, 0, 50, 4, 0, 50, 4, 0, 45, 3, 0, 46, 3, 0, 42, 3, 0, 45, 3, 50,
        50, 54, 50, 50, 50, 50, 50, 50, 2, 0, 3, 179, 0, 0,
        0, 4, 3, 4, 2, 17, 2, { 50, 44, 30, 32 }, 0, 0, 0, 0, 105, 1, 2
    },
    /* 107 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FF6C, 1, 0, 1, 0,
        70, 5, 0, 50, 4, 0, 50, 4, 0, 45, 3, 0, 46, 3, 0, 42, 3, 0, 45, 3, 50,
        50, 54, 50, 50, 50, 50, 50, 50, 2, 0, 15, 179, 0, 0,
        0, 4, 3, 4, 2, 17, 2, { 50, 44, 30, 32 }, 0, 0, 0, 0, 105, 1, 2
    },
    /* 108 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FF64, 1, 0, 2, 0,
        70, 5, 0, 52, 4, 0, 50, 3, 0, 42, 4, 0, 46, 3, 0, 42, 3, 0, 45, 3, 45,
        50, 50, 50, 50, 50, 50, 50, 50, 2, 0, 43, 159, 0, 0,
        0, 1, 2, 1, 2, 131, 2, { 50, 51, 30, 30 }, 0, 0, 0, 0, 0, 1, 2
    },
    /* 109 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FF64, 1, 0, 2, 0,
        70, 5, 0, 52, 4, 0, 50, 3, 0, 42, 4, 0, 46, 3, 0, 42, 3, 0, 45, 3, 48,
        50, 50, 50, 50, 50, 50, 50, 50, 2, 0, 44, 160, 0, 0,
        0, 1, 2, 1, 2, 46, 2, { 50, 51, 30, 30 }, 0, 0, 0, 0, 108, 2, 2
    },
    /* 110 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FF64, 1, 0, 2, 0,
        70, 5, 0, 52, 5, 0, 50, 3, 0, 42, 5, 0, 46, 4, 0, 42, 3, 0, 45, 3, 51,
        50, 50, 50, 50, 50, 50, 50, 50, 2, 0, 44, 163, 0, 0,
        0, 1, 2, 1, 2, 46, 2, { 50, 51, 30, 30 }, 0, 0, 0, 0, 108, 3, 2
    },
    /* 111 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FF50, 1, 0, 1, 0,
        70, 5, 0, 49, 5, 0, 50, 4, 0, 52, 3, 0, 46, 4, 0, 42, 3, 0, 45, 3, 48,
        68, 50, 55, 55, 55, 55, 55, 55, 2, 0, 2, 177, 142, 0,
        0, 4, 2, 4, 2, 4, 2, { 58, 41, 26, 24 }, 0, 0, 0, 0, 0, 1, 2
    },
    /* 112 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FF50, 1, 0, 1, 0,
        70, 5, 0, 49, 5, 0, 50, 4, 0, 55, 3, 0, 46, 4, 0, 42, 3, 0, 45, 4, 50,
        70, 50, 55, 55, 55, 55, 55, 55, 2, 0, 2, 177, 142, 0,
        0, 4, 2, 4, 2, 4, 2, { 59, 40, 28, 23 }, 0, 0, 0, 0, 0, 2, 2
    },
    /* 113 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FF44, 1, 0, 1, 0,
        70, 4, 0, 52, 5, 0, 50, 2, 0, 40, 2, 0, 46, 2, 0, 32, 4, 0, 45, 2, 50,
        50, 42, 50, 50, 50, 50, 50, 50, 2, 0, 35, 189, 0, 230,
        0, 4, 3, 4, 2, 4, 2, { 58, 43, 30, 31 }, 0, 0, 0, 0, 0, 3, 2
    },
    /* 114 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FFD4, 1, 0, 1, 0,
        74, 4, 0, 46, 4, 0, 50, 3, 0, 36, 3, 0, 42, 3, 0, 26, 5, 0, 41, 3, 46,
        55, 50, 50, 50, 50, 50, 50, 50, 2, 0, 95, 159, 0, 233,
        0, 6, 2, 6, 2, 158, 1, { 54, 42, 22, 24 }, 0, 0, 0, 0, 0, 255, 2
    },
    /* 115 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FF30, 1, 0, 1, 0,
        70, 4, 0, 50, 3, 0, 50, 2, 0, 49, 4, 0, 46, 4, 0, 42, 3, 0, 45, 3, 50,
        50, 40, 50, 50, 50, 50, 50, 50, 2, 0, 2, 178, 143, 229,
        0, 4, 3, 4, 2, 45, 2, { 54, 44, 20, 22 }, 0, 0, 0, 0, 0, 255, 2
    },
    /* 116 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FF28, 1, 0, 2, 0,
        70, 4, 0, 50, 3, 0, 50, 2, 0, 40, 4, 0, 46, 4, 0, 40, 3, 0, 45, 3, 50,
        42, 50, 50, 50, 50, 50, 47, 59, 2, 0, 59, 0, 0, 0,
        0, 9, 2, 9, 1, 45, 2, { 55, 50, 20, 22 }, 0, 0, 0, 0, 0, 0, 2
    },
    /* 117 */ {
        (const u8 *)g_random_name_resource_keys.text_80190328, 1, 0, 1, 0,
        100, 4, 0, 74, 3, 0, 68, 4, 0, 58, 2, 0, 64, 3, 0, 54, 2, 0, 63, 2, 50,
        50, 50, 50, 50, 50, 50, 50, 50, 2, 0, 74, 168, 144, 220,
        0, 3, 2, 3, 1, 3, 1, { 55, 34, 33, 24 }, 2, 7, 0, 0, 117, 3, 2
    },
    /* 118 */ {
        (const u8 *)g_random_name_resource_keys.text_80190338, 1, 0, 1, 0,
        95, 4, 0, 70, 4, 0, 65, 4, 0, 55, 2, 0, 61, 3, 0, 52, 3, 0, 60, 2, 48,
        40, 50, 50, 48, 51, 50, 50, 50, 2, 0, 48, 155, 0, 220,
        0, 9, 2, 9, 1, 9, 1, { 63, 29, 30, 25 }, 2, 6, 0, 0, 118, 2, 2
    },
    /* 119 */ {
        (const u8 *)g_random_name_resource_keys.text_801902C0, 1, 1, 1, 0,
        81, 3, 0, 66, 2, 0, 53, 3, 0, 57, 4, 0, 60, 4, 0, 62, 2, 0, 64, 2, 50,
        65, 50, 51, 51, 51, 51, 51, 51, 2, 0, 113, 192, 0, 260,
        0, 52, 1, 52, 1, 52, 2, { 40, 48, 20, 35 }, 4, 5, 0, 0, 119, 4, 1
    },
    /* 120 */ {
        (const u8 *)g_random_name_resource_keys.text_801902F8, 1, 1, 1, 0,
        85, 3, 0, 70, 3, 0, 55, 3, 0, 60, 2, 0, 63, 3, 0, 65, 3, 0, 67, 4, 50,
        48, 50, 50, 50, 50, 50, 50, 50, 3, 0, 103, 155, 0, 231,
        0, 14, 1, 14, 2, 14, 2, { 54, 39, 25, 28 }, 4, 6, 0, 0, 120, 1, 2
    },
    /* 121 */ {
        (const u8 *)g_random_name_resource_keys.text_801901D8, 1, 0, 1, 0,
        78, 4, 0, 57, 4, 0, 48, 3, 0, 42, 2, 0, 45, 3, 0, 51, 5, 0, 45, 3, 56,
        45, 50, 51, 50, 51, 51, 51, 51, 1, 0, 49, 155, 0, 232,
        0, 9, 2, 9, 1, 9, 1, { 53, 31, 25, 26 }, 0, 0, 0, 0, 121, 1, 2
    },
    /* 122 */ {
        (const u8 *)g_random_name_resource_keys.text_80190220, 1, 1, 1, 0,
        125, 3, 0, 110, 2, 0, 93, 2, 0, 123, 6, 0, 126, 4, 0, 104, 2, 0, 106, 2, 50,
        33, 50, 52, 52, 52, 52, 52, 52, 2, 0, 118, 208, 243, 253,
        0, 45, 1, 45, 2, 46, 2, { 35, 49, 20, 49 }, 4, 7, 17, 19, 122, 4, 1
    },
    /* 123 */ {
        (const u8 *)g_random_name_resource_keys.text_80190268, 1, 0, 1, 0,
        140, 4, 0, 114, 3, 0, 108, 3, 0, 108, 4, 0, 104, 4, 0, 94, 3, 0, 113, 4, 50,
        50, 50, 52, 52, 52, 52, 52, 52, 2, 0, 128, 193, 253, 232,
        0, 13, 3, 13, 2, 13, 2, { 55, 50, 27, 41 }, 2, 7, 10, 17, 123, 3, 1
    },
    /* 124 */ {
        (const u8 *)g_random_name_resource_keys.text_801902A0, 1, 0, 1, 0,
        140, 5, 0, 115, 6, 0, 110, 5, 0, 82, 4, 0, 97, 4, 0, 88, 3, 0, 87, 3, 50,
        30, 50, 50, 50, 50, 50, 50, 50, 2, 0, 71, 178, 272, 222,
        0, 5, 2, 5, 2, 45, 2, { 61, 41, 31, 30 }, 2, 6, 6, 15, 124, 2, 2
    },
    /* 125 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FFA0, 1, 3, 0, 0,
        65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255, 7, 0, 0, 0, 0, 0,
        0, 0, 255, 0, 255, 0, 255, { 255, 255, 255, 255 }, 0, 0, 0, 0, 0, 255, 255
    },
    /* 126 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FFA0, 1, 3, 0, 0,
        65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255, 7, 0, 0, 0, 0, 0,
        0, 0, 255, 0, 255, 0, 255, { 255, 255, 255, 255 }, 0, 0, 0, 0, 0, 255, 255
    },
    /* 127 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FFA0, 1, 3, 0, 0,
        65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255, 7, 0, 0, 0, 0, 0,
        0, 0, 255, 0, 255, 0, 255, { 255, 255, 255, 255 }, 0, 0, 0, 0, 0, 255, 255
    },
    /* 128 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FFA0, 1, 3, 0, 0,
        65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255, 7, 0, 0, 0, 0, 0,
        0, 0, 255, 0, 255, 0, 255, { 255, 255, 255, 255 }, 0, 0, 0, 0, 0, 255, 255
    },
    /* 129 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FFA0, 1, 3, 0, 0,
        65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255, 7, 0, 0, 0, 0, 0,
        0, 0, 255, 0, 255, 0, 255, { 255, 255, 255, 255 }, 0, 0, 0, 0, 0, 255, 255
    },
    /* 130 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FF20, 1, 3, 0, 0,
        65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255, 7, 0, 0, 0, 0, 0,
        0, 0, 255, 0, 255, 0, 255, { 255, 255, 255, 255 }, 0, 0, 0, 0, 0, 255, 255
    },
    /* 131 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FF14, 1, 3, 0, 0,
        65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255, 7, 0, 0, 0, 0, 0,
        0, 0, 255, 0, 255, 0, 255, { 255, 255, 255, 255 }, 0, 0, 0, 0, 0, 255, 255
    },
    /* 132 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FF00, 1, 3, 0, 0,
        65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255, 7, 0, 0, 0, 0, 0,
        0, 0, 255, 0, 255, 0, 255, { 255, 255, 255, 255 }, 0, 0, 0, 0, 0, 255, 255
    },
    /* 133 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FEEC, 1, 3, 0, 0,
        65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255, 7, 0, 0, 0, 0, 0,
        0, 0, 255, 0, 255, 0, 255, { 255, 255, 255, 255 }, 0, 0, 0, 0, 0, 255, 255
    },
    /* 134 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FED8, 1, 3, 0, 0,
        65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 0, 65535, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255, 7, 0, 0, 0, 0, 0,
        0, 0, 255, 0, 255, 0, 255, { 255, 255, 255, 255 }, 0, 0, 0, 0, 0, 255, 255
    },
    /* 135 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FED0, 1, 2, 1, 0,
        270, 6, 0, 115, 5, 0, 120, 5, 0, 82, 3, 0, 97, 4, 0, 88, 3, 0, 87, 3, 50,
        70, 62, 58, 62, 68, 62, 62, 62, 7, 0, 0, 0, 0, 0,
        0, 117, 2, 117, 2, 117, 2, { 58, 58, 38, 50 }, 0, 0, 0, 0, 0, 3, 2
    },
    /* 136 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FED0, 1, 2, 0, 0,
        240, 6, 0, 115, 5, 0, 101, 4, 0, 82, 3, 0, 97, 4, 0, 88, 3, 0, 87, 3, 50,
        70, 60, 56, 60, 66, 60, 60, 60, 7, 0, 0, 0, 0, 0,
        0, 34, 2, 34, 2, 34, 2, { 58, 32, 37, 49 }, 0, 0, 0, 0, 0, 3, 2
    },
    /* 137 */ {
        (const u8 *)g_random_name_resource_keys.text_801902F8, 1, 1, 1, 0,
        85, 3, 0, 70, 3, 0, 55, 3, 0, 60, 2, 0, 63, 3, 0, 65, 3, 0, 67, 4, 50,
        48, 50, 50, 50, 50, 50, 50, 50, 3, 0, 103, 155, 0, 231,
        0, 14, 1, 14, 2, 14, 2, { 52, 38, 22, 22 }, 4, 6, 0, 0, 13, 4, 2
    },
    /* 138 */ {
        (const u8 *)g_random_name_resource_keys.text_80190338, 1, 0, 1, 0,
        95, 4, 0, 70, 4, 0, 65, 4, 0, 55, 2, 0, 61, 3, 0, 52, 3, 0, 60, 2, 48,
        40, 53, 50, 48, 51, 50, 50, 50, 2, 0, 48, 155, 0, 220,
        0, 9, 2, 9, 1, 9, 1, { 58, 29, 28, 23 }, 2, 6, 0, 0, 6, 3, 2
    },
    /* 139 */ {
        (const u8 *)g_random_name_resource_keys.text_8019031C, 1, 0, 1, 0,
        95, 4, 0, 70, 4, 0, 65, 3, 0, 55, 2, 0, 61, 2, 0, 52, 3, 0, 60, 3, 50,
        40, 52, 50, 50, 50, 50, 50, 50, 4, 0, 88, 155, 0, 0,
        0, 12, 2, 12, 2, 12, 1, { 54, 29, 22, 20 }, 2, 6, 0, 0, 9, 2, 2
    },
    /* 140 */ {
        (const u8 *)g_random_name_resource_keys.text_801902DC, 1, 1, 1, 0,
        85, 3, 0, 70, 3, 0, 55, 3, 0, 60, 3, 0, 63, 3, 0, 65, 3, 0, 67, 3, 50,
        58, 46, 60, 50, 50, 50, 55, 48, 5, 0, 74, 167, 135, 235,
        0, 5, 2, 5, 1, 51, 2, { 48, 49, 22, 26 }, 4, 6, 0, 0, 15, 4, 2
    },
    /* 141 */ {
        (const u8 *)g_random_name_resource_keys.text_80190300, 1, 0, 1, 0,
        95, 2, 0, 70, 2, 0, 65, 2, 0, 55, 5, 0, 61, 3, 0, 52, 2, 0, 60, 2, 50,
        30, 50, 52, 52, 52, 52, 52, 52, 2, 0, 117, 191, 243, 253,
        0, 45, 1, 45, 1, 45, 2, { 35, 53, 18, 30 }, 2, 6, 0, 0, 12, 1, 1
    },
    /* 142 */ {
        (const u8 *)g_random_name_resource_keys.text_80190328, 1, 0, 1, 0,
        100, 4, 0, 74, 3, 0, 68, 4, 0, 58, 2, 0, 64, 3, 0, 54, 2, 0, 63, 2, 50,
        50, 47, 50, 50, 50, 50, 50, 50, 2, 0, 74, 168, 144, 220,
        0, 3, 2, 3, 1, 3, 1, { 50, 34, 30, 22 }, 2, 7, 0, 0, 8, 2, 2
    },
    /* 143 */ {
        (const u8 *)g_random_name_resource_keys.text_80190338, 1, 0, 1, 0,
        95, 4, 0, 70, 4, 0, 65, 4, 0, 55, 2, 0, 61, 3, 0, 52, 3, 0, 60, 2, 48,
        40, 53, 50, 48, 51, 50, 50, 50, 2, 0, 48, 155, 0, 220,
        0, 9, 2, 9, 1, 9, 1, { 58, 29, 28, 23 }, 2, 6, 0, 0, 6, 1, 2
    },
    /* 144 */ {
        (const u8 *)g_random_name_resource_keys.text_80190344, 1, 0, 1, 0,
        95, 4, 0, 70, 4, 0, 65, 3, 0, 55, 2, 0, 61, 3, 0, 52, 3, 0, 60, 2, 50,
        58, 42, 50, 50, 50, 50, 53, 46, 2, 0, 2, 177, 142, 222,
        0, 4, 2, 4, 1, 4, 1, { 55, 31, 25, 24 }, 2, 6, 0, 0, 5, 2, 2
    },
    /* 145 */ {
        (const u8 *)g_random_name_resource_keys.text_80190258, 1, 0, 1, 0,
        130, 4, 0, 116, 3, 0, 92, 3, 0, 92, 4, 0, 98, 3, 0, 110, 5, 0, 97, 4, 50,
        35, 50, 51, 51, 51, 51, 51, 51, 3, 0, 95, 157, 0, 237,
        0, 6, 3, 6, 2, 50, 2, { 48, 48, 21, 25 }, 2, 5, 11, 15, 26, 3, 2
    },
    /* 146 */ {
        (const u8 *)g_random_name_resource_keys.text_80190310, 1, 0, 1, 0,
        100, 3, 0, 74, 3, 0, 68, 3, 0, 58, 4, 0, 64, 3, 0, 54, 3, 0, 63, 4, 50,
        50, 50, 50, 50, 50, 50, 50, 50, 2, 0, 127, 191, 253, 232,
        0, 13, 2, 13, 2, 13, 1, { 48, 48, 21, 26 }, 2, 7, 0, 0, 10, 1, 1
    },
    /* 147 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FF30, 1, 0, 1, 0,
        70, 4, 0, 50, 3, 0, 50, 2, 0, 49, 4, 0, 46, 4, 0, 42, 3, 0, 45, 3, 50,
        50, 40, 50, 50, 50, 50, 50, 50, 2, 0, 2, 178, 143, 229,
        0, 4, 3, 4, 2, 45, 2, { 54, 26, 20, 22 }, 0, 0, 0, 0, 115, 2, 2
    },
    /* 148 */ {
        (const u8 *)g_random_name_resource_keys.text_8019024C, 1, 0, 1, 0,
        128, 3, 0, 103, 2, 0, 98, 2, 0, 121, 6, 0, 105, 4, 0, 85, 2, 0, 93, 2, 50,
        28, 50, 53, 53, 53, 53, 53, 53, 2, 0, 118, 193, 243, 253,
        0, 45, 1, 45, 2, 46, 2, { 36, 55, 19, 31 }, 2, 6, 12, 17, 27, 3, 1
    },
    /* 149 */ {
        (const u8 *)g_random_name_resource_keys.text_80190218, 1, 1, 1, 0,
        121, 4, 0, 96, 2, 0, 93, 3, 0, 107, 4, 0, 110, 5, 0, 92, 2, 0, 94, 2, 50,
        78, 53, 52, 52, 52, 52, 52, 52, 2, 0, 114, 194, 0, 260,
        0, 53, 1, 53, 1, 53, 2, { 41, 50, 22, 34 }, 4, 5, 18, 15, 32, 4, 1
    },
    /* 150 */ {
        (const u8 *)g_random_name_resource_keys.text_801902A0, 1, 0, 1, 0,
        140, 5, 0, 115, 6, 0, 110, 5, 0, 82, 4, 0, 97, 4, 0, 88, 3, 0, 87, 3, 50,
        30, 45, 50, 50, 50, 50, 50, 50, 2, 0, 71, 178, 272, 222,
        0, 5, 2, 5, 2, 45, 2, { 60, 41, 28, 26 }, 2, 6, 6, 15, 21, 4, 2
    },
    /* 151 */ {
        (const u8 *)g_random_name_resource_keys.text_80190230, 1, 1, 1, 0,
        140, 5, 0, 125, 5, 0, 110, 4, 0, 104, 2, 0, 107, 3, 0, 98, 3, 0, 111, 3, 50,
        57, 55, 50, 50, 50, 50, 50, 50, 2, 0, 43, 158, 0, 235,
        0, 1, 2, 1, 2, 1, 2, { 53, 40, 25, 25 }, 4, 6, 14, 17, 29, 2, 2
    },
    /* 152 */ {
        (const u8 *)g_random_name_resource_keys.text_80190220, 1, 1, 1, 0,
        125, 3, 0, 110, 2, 0, 93, 2, 0, 123, 6, 0, 126, 4, 0, 104, 2, 0, 106, 2, 50,
        33, 50, 53, 53, 53, 53, 53, 53, 2, 0, 118, 208, 243, 253,
        0, 45, 1, 45, 2, 46, 2, { 35, 57, 18, 32 }, 4, 7, 17, 19, 31, 2, 1
    },
    /* 153 */ {
        (const u8 *)g_random_name_resource_keys.text_80190164, 1, 0, 1, 0,
        78, 3, 0, 57, 3, 0, 48, 2, 0, 42, 4, 0, 45, 3, 0, 58, 3, 0, 45, 3, 52,
        60, 55, 50, 50, 50, 50, 48, 55, 3, 0, 59, 156, 0, 0,
        0, 9, 2, 9, 2, 45, 2, { 51, 26, 21, 28 }, 0, 0, 0, 0, 54, 2, 2
    },
    /* 154 */ {
        (const u8 *)g_random_name_resource_keys.text_80190290, 1, 0, 1, 0,
        139, 4, 0, 125, 4, 0, 98, 3, 0, 88, 3, 0, 116, 3, 0, 107, 4, 0, 115, 6, 50,
        55, 50, 50, 50, 50, 50, 50, 50, 2, 0, 24, 154, 0, 233,
        0, 4, 3, 4, 2, 17, 2, { 57, 38, 21, 25 }, 2, 6, 7, 17, 22, 3, 2
    },
    /* 155 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FF30, 1, 0, 1, 0,
        70, 4, 0, 50, 3, 0, 50, 2, 0, 49, 4, 0, 46, 4, 0, 42, 3, 0, 45, 3, 50,
        50, 40, 50, 50, 50, 50, 50, 50, 2, 0, 2, 178, 143, 229,
        0, 4, 3, 4, 2, 45, 2, { 54, 26, 20, 22 }, 0, 0, 0, 0, 115, 2, 2
    },
    /* 156 */ {
        (const u8 *)g_random_name_resource_keys.text_801902B0, 1, 0, 1, 0,
        150, 5, 0, 125, 5, 0, 109, 5, 0, 88, 2, 0, 105, 3, 0, 96, 3, 0, 93, 3, 50,
        60, 50, 50, 50, 50, 50, 50, 50, 2, 0, 23, 180, 0, 224,
        0, 4, 3, 4, 2, 4, 2, { 60, 34, 30, 28 }, 2, 6, 5, 17, 20, 4, 2
    },
    /* 157 */ {
        (const u8 *)g_random_name_resource_keys.text_80190190, 1, 1, 1, 0,
        70, 3, 0, 62, 3, 0, 52, 2, 0, 43, 2, 0, 59, 3, 0, 58, 4, 0, 62, 4, 49,
        55, 60, 50, 50, 50, 50, 50, 50, 2, 0, 104, 155, 0, 0,
        0, 25, 1, 14, 1, 14, 2, { 52, 44, 24, 31 }, 0, 0, 0, 0, 49, 3, 2
    },
    /* 158 */ {
        (const u8 *)g_random_name_resource_keys.text_801901E0, 1, 4, 1, 0,
        76, 2, 0, 55, 2, 0, 53, 2, 0, 22, 6, 0, 49, 4, 0, 44, 2, 0, 48, 3, 49,
        15, 59, 59, 59, 59, 59, 42, 68, 2, 0, 124, 202, 248, 271,
        0, 46, 2, 46, 2, 46, 3, { 30, 56, 30, 41 }, 0, 0, 0, 0, 38, 2, 1
    },
    /* 159 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FF28, 1, 0, 1, 0,
        70, 4, 0, 50, 3, 0, 50, 2, 0, 40, 4, 0, 46, 4, 0, 40, 3, 0, 45, 3, 50,
        42, 50, 50, 50, 50, 50, 47, 59, 2, 0, 59, 0, 0, 0,
        0, 9, 2, 9, 1, 45, 2, { 55, 26, 20, 22 }, 0, 0, 0, 0, 116, 1, 2
    },
    /* 160 */ {
        (const u8 *)g_random_name_resource_keys.text_801902B8, 1, 0, 1, 0,
        140, 5, 0, 115, 5, 0, 101, 4, 0, 82, 3, 0, 97, 4, 0, 88, 3, 0, 87, 3, 50,
        70, 42, 50, 50, 50, 50, 50, 50, 2, 0, 15, 178, 142, 223,
        0, 4, 3, 4, 2, 45, 2, { 58, 44, 26, 27 }, 2, 6, 5, 15, 19, 1, 2
    },
    /* 161 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FED0, 1, 2, 0, 0,
        240, 6, 0, 115, 5, 0, 101, 4, 0, 82, 3, 0, 97, 4, 0, 88, 3, 0, 87, 3, 50,
        70, 60, 56, 60, 66, 60, 60, 60, 7, 0, 0, 0, 0, 0,
        0, 37, 2, 37, 2, 37, 2, { 58, 32, 35, 51 }, 0, 0, 0, 0, 0, 3, 2
    },
    /* 162 */ {
        (const u8 *)g_random_name_resource_keys.text_801902B8, 1, 0, 1, 0,
        140, 5, 0, 115, 5, 0, 101, 4, 0, 82, 3, 0, 97, 4, 0, 88, 3, 0, 87, 3, 50,
        70, 42, 50, 50, 50, 50, 50, 50, 2, 0, 15, 178, 142, 223,
        0, 4, 3, 4, 2, 45, 2, { 58, 44, 26, 27 }, 2, 6, 5, 15, 19, 4, 2
    },
    /* 163 */ {
        (const u8 *)g_random_name_resource_keys.text_801902D4, 1, 1, 2, 0,
        89, 3, 0, 74, 2, 0, 57, 2, 0, 63, 5, 0, 66, 4, 0, 68, 3, 0, 70, 3, 62,
        45, 50, 50, 50, 50, 50, 50, 50, 2, 0, 117, 207, 243, 236,
        0, 47, 1, 47, 1, 47, 2, { 36, 56, 20, 33 }, 4, 7, 0, 0, 0, 2, 1
    },
    /* 164 */ {
        (const u8 *)g_random_name_resource_keys.text_8018FEBC, 2, 2, 1, 0,
        177, 6, 0, 150, 5, 0, 160, 6, 0, 103, 4, 0, 131, 4, 0, 85, 2, 0, 114, 3, 50,
        80, 59, 50, 50, 50, 50, 60, 50, 5, 0, 0, 0, 0, 0,
        1, 8, 1, 36, 1, 138, 1, { 62, 50, 29, 31 }, 56, 9, 61, 17, 0, 0, 4
    },
};

/* Attack records start four bytes before the battle action view. */
AttackRecord g_attack_table[] = {
    { (char *)g_random_name_resource_keys.text_80190378, 255, 255, { 255, 255, 255, 255, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_801876FC, 0, 15, { 1, 1, 1, 1, 12, 9, 255, 10, 0, 0 } },
    { (char *)s_text_80187704, 0, 15, { 1, 1, 1, 1, 12, 9, 255, 10, 0, 0 } },
    { (char *)s_text_8018770C, 0, 15, { 1, 1, 1, 1, 12, 9, 255, 10, 0, 0 } },
    { (char *)s_text_80187714, 0, 15, { 1, 1, 1, 1, 12, 9, 255, 10, 0, 0 } },
    { (char *)s_text_8018771C, 0, 15, { 1, 1, 1, 1, 12, 9, 255, 10, 0, 0 } },
    { (char *)s_text_80187724, 0, 15, { 1, 1, 1, 1, 12, 9, 255, 10, 0, 0 } },
    { (char *)s_text_8018772C, 0, 15, { 1, 1, 1, 1, 12, 9, 255, 10, 0, 0 } },
    { (char *)s_text_80187734, 0, 15, { 1, 1, 1, 1, 12, 9, 255, 10, 0, 0 } },
    { (char *)s_text_8018773C, 0, 15, { 1, 1, 1, 1, 12, 9, 255, 10, 0, 0 } },
    { (char *)s_text_80187744, 0, 15, { 1, 1, 1, 1, 12, 9, 255, 10, 0, 0 } },
    { (char *)s_text_8018774C, 0, 15, { 1, 1, 1, 1, 12, 9, 255, 10, 0, 0 } },
    { (char *)s_text_80187754, 0, 15, { 1, 1, 1, 1, 12, 9, 255, 10, 0, 0 } },
    { (char *)s_text_8018775C, 0, 15, { 1, 1, 1, 1, 12, 9, 255, 10, 0, 0 } },
    { (char *)s_text_8018776C, 1, 15, { 1, 1, 1, 1, 12, 9, 255, 10, 0, 0 } },
    { (char *)s_text_80187774, 0, 0, { 0, 0, 0, 0, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187780, 0, 0, { 0, 0, 0, 0, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_8018778C, 4, 0, { 1, 1, 1, 1, 11, 1, 5, 2, 0, 0 } },
    { (char *)s_text_80187798, 4, 1, { 1, 1, 1, 1, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_801877A4, 4, 1, { 1, 1, 1, 1, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_801877B8, 4, 1, { 2, 1, 10, 1, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_801877C4, 4, 6, { 3, 1, 1, 1, 8, 4, 255, 4, 0, 0 } },
    { (char *)s_text_801877D0, 4, 6, { 1, 1, 1, 1, 11, 2, 6, 5, 0, 0 } },
    { (char *)s_text_801877DC, 4, 0, { 9, 2, 3, 2, 8, 5, 255, 2, 0, 0 } },
    { (char *)s_text_801877DC, 4, 0, { 10, 1, 3, 1, 8, 6, 255, 5, 0, 0 } },
    { (char *)s_text_801877EC, 4, 0, { 4, 3, 0, 3, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187800, 4, 0, { 1, 1, 4, 1, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187810, 4, 0, { 5, 1, 4, 1, 11, 1, 9, 2, 0, 0 } },
    { (char *)s_text_80187824, 4, 5, { 1, 1, 1, 1, 8, 7, 255, 6, 0, 0 } },
    { (char *)s_text_8018782C, 4, 5, { 2, 1, 1, 1, 8, 7, 255, 6, 0, 0 } },
    { (char *)s_text_80187834, 4, 5, { 1, 1, 1, 1, 8, 7, 255, 6, 0, 0 } },
    { (char *)s_text_80187844, 4, 6, { 1, 1, 1, 1, 8, 4, 255, 4, 0, 0 } },
    { (char *)s_text_8018784C, 5, 1, { 3, 1, 1, 1, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187860, 5, 2, { 3, 1, 1, 1, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_8018786C, 5, 3, { 3, 1, 1, 1, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187878, 5, 4, { 3, 1, 1, 1, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187888, 5, 5, { 3, 1, 1, 1, 8, 7, 255, 6, 0, 0 } },
    { (char *)s_text_80187898, 5, 6, { 3, 1, 1, 1, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_801878A8, 5, 0, { 3, 1, 1, 1, 8, 3, 255, 4, 0, 0 } },
    { (char *)s_text_801878B0, 5, 1, { 6, 1, 1, 1, 8, 8, 255, 4, 0, 0 } },
    { (char *)s_text_801878C0, 5, 2, { 6, 1, 1, 1, 8, 6, 255, 4, 0, 0 } },
    { (char *)s_text_801878D0, 5, 3, { 6, 1, 1, 1, 8, 6, 255, 5, 0, 0 } },
    { (char *)s_text_801878DC, 5, 4, { 6, 1, 1, 1, 8, 4, 255, 4, 0, 0 } },
    { (char *)s_text_801878F0, 5, 5, { 6, 1, 1, 1, 8, 7, 255, 6, 0, 0 } },
    { (char *)s_text_801878FC, 5, 6, { 6, 1, 1, 1, 8, 4, 255, 4, 0, 0 } },
    { (char *)g_random_name_resource_keys.text_8018FEB8, 3, 8, { 0, 0, 0, 0, 255, 255, 255, 255, 0, 0 } },
    { (char *)g_random_name_resource_keys.text_8018FEB8, 3, 8, { 0, 0, 0, 0, 255, 255, 255, 255, 0, 0 } },
    { (char *)g_random_name_resource_keys.text_8018FEB8, 3, 8, { 0, 0, 0, 0, 255, 255, 255, 255, 0, 0 } },
    { (char *)g_random_name_resource_keys.text_8018FEB8, 3, 8, { 0, 0, 0, 0, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187908, 3, 8, { 0, 1, 0, 0, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187914, 3, 8, { 0, 1, 0, 0, 255, 255, 255, 255, 0, 0 } },
    { (char *)g_random_name_resource_keys.text_8018FEB8, 3, 1, { 0, 0, 0, 0, 255, 255, 255, 255, 0, 0 } },
    { (char *)g_random_name_resource_keys.text_8018FEB8, 3, 5, { 0, 0, 0, 0, 255, 255, 255, 255, 0, 0 } },
    { (char *)g_random_name_resource_keys.text_8018FEB8, 3, 5, { 0, 0, 0, 0, 255, 255, 255, 255, 0, 0 } },
    { (char *)g_random_name_resource_keys.text_8018FEB8, 3, 6, { 0, 0, 0, 0, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187920, 3, 1, { 1, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187920, 3, 1, { 3, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_8018792C, 3, 1, { 3, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_8018792C, 3, 1, { 6, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_8018793C, 3, 1, { 1, 8, 0, 8, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187948, 3, 1, { 5, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187948, 3, 1, { 5, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187948, 3, 1, { 5, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187954, 3, 2, { 1, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187954, 3, 2, { 3, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187960, 3, 2, { 3, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187960, 3, 2, { 6, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_8018796C, 3, 2, { 1, 8, 0, 8, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187980, 3, 2, { 5, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187980, 3, 2, { 5, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187980, 3, 2, { 5, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_8018798C, 3, 3, { 1, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_8018798C, 3, 3, { 3, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187998, 3, 3, { 3, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187998, 3, 3, { 6, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_801879A4, 3, 3, { 1, 10, 0, 8, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_801879B4, 3, 3, { 5, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_801879B4, 3, 3, { 5, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_801879B4, 3, 3, { 5, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_801879BC, 3, 4, { 1, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_801879BC, 3, 4, { 3, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_801879C8, 3, 4, { 3, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_801879C8, 3, 4, { 6, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_801879D4, 3, 4, { 1, 4, 0, 8, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_801879E4, 3, 4, { 5, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_801879E4, 3, 4, { 5, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_801879E4, 3, 4, { 5, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_801879EC, 3, 5, { 1, 2, 0, 9, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_801879EC, 3, 5, { 3, 2, 0, 9, 8, 11, 255, 5, 0, 0 } },
    { (char *)s_text_801879F4, 3, 5, { 3, 2, 0, 9, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_801879F4, 3, 5, { 3, 2, 0, 9, 8, 11, 255, 5, 0, 0 } },
    { (char *)s_text_80187A04, 3, 6, { 1, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187A04, 3, 6, { 3, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187A14, 3, 6, { 3, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187A14, 3, 6, { 6, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187A20, 3, 6, { 1, 4, 0, 8, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187A2C, 3, 6, { 5, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187A2C, 3, 6, { 5, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187A2C, 3, 6, { 5, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187A38, 3, 7, { 2, 1, 2, 1, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187A40, 3, 7, { 2, 1, 2, 1, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187A50, 3, 7, { 2, 1, 2, 1, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187A60, 3, 7, { 2, 1, 2, 1, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187A6C, 3, 9, { 1, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187A6C, 3, 9, { 3, 1, 1, 7, 8, 4, 255, 11, 0, 0 } },
    { (char *)s_text_80187A78, 3, 9, { 3, 1, 1, 7, 8, 4, 255, 4, 0, 0 } },
    { (char *)s_text_80187A78, 3, 9, { 6, 1, 1, 7, 8, 4, 255, 4, 0, 0 } },
    { (char *)s_text_80187A84, 3, 9, { 1, 4, 0, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187A84, 3, 9, { 3, 4, 0, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187A84, 3, 9, { 6, 4, 0, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187A90, 3, 10, { 1, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187A90, 3, 10, { 3, 1, 1, 7, 8, 8, 255, 11, 0, 0 } },
    { (char *)s_text_80187A9C, 3, 10, { 3, 1, 1, 7, 8, 8, 255, 4, 0, 0 } },
    { (char *)s_text_80187A9C, 3, 10, { 6, 1, 1, 7, 8, 8, 255, 4, 0, 0 } },
    { (char *)s_text_80187AAC, 3, 10, { 1, 8, 0, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187AAC, 3, 10, { 3, 8, 0, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187AAC, 3, 10, { 6, 8, 0, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187AB8, 3, 11, { 1, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187AB8, 3, 11, { 3, 1, 1, 7, 8, 8, 255, 11, 0, 0 } },
    { (char *)s_text_80187AC4, 3, 11, { 3, 1, 1, 7, 8, 8, 255, 4, 0, 0 } },
    { (char *)s_text_80187AC4, 3, 11, { 6, 1, 1, 7, 8, 8, 255, 4, 0, 0 } },
    { (char *)s_text_80187AD0, 3, 11, { 1, 8, 0, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187AD0, 3, 11, { 3, 8, 0, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187AD0, 3, 11, { 6, 8, 0, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187AE0, 3, 12, { 1, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187AE0, 3, 12, { 3, 1, 1, 7, 8, 10, 255, 11, 0, 0 } },
    { (char *)s_text_80187AF0, 3, 12, { 3, 1, 1, 7, 8, 10, 255, 4, 0, 0 } },
    { (char *)s_text_80187AF0, 3, 12, { 6, 1, 1, 7, 8, 10, 255, 4, 0, 0 } },
    { (char *)s_text_80187AFC, 3, 12, { 1, 10, 0, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187AFC, 3, 12, { 3, 10, 0, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187AFC, 3, 12, { 6, 10, 0, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187B08, 3, 13, { 1, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187B08, 3, 13, { 3, 1, 1, 7, 8, 4, 255, 11, 0, 0 } },
    { (char *)s_text_80187B10, 3, 13, { 3, 1, 1, 7, 8, 4, 255, 4, 0, 0 } },
    { (char *)s_text_80187B10, 3, 13, { 6, 1, 1, 7, 8, 4, 255, 4, 0, 0 } },
    { (char *)s_text_80187B18, 3, 13, { 1, 4, 0, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187B18, 3, 13, { 3, 4, 0, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187B18, 3, 13, { 6, 4, 0, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187B28, 3, 14, { 1, 1, 1, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187B28, 3, 14, { 3, 1, 1, 7, 8, 6, 255, 11, 0, 0 } },
    { (char *)s_text_80187B34, 3, 14, { 3, 1, 1, 7, 8, 6, 255, 4, 0, 0 } },
    { (char *)s_text_80187B34, 3, 14, { 6, 1, 1, 7, 8, 6, 255, 4, 0, 0 } },
    { (char *)s_text_80187B40, 3, 14, { 1, 10, 0, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187B40, 3, 14, { 3, 10, 0, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187B40, 3, 14, { 6, 10, 0, 7, 255, 255, 255, 255, 0, 0 } },
    { (char *)g_random_name_resource_keys.text_8018FEB8, 4, 8, { 0, 0, 0, 0, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187B48, 4, 0, { 1, 1, 1, 1, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187B54, 4, 1, { 1, 1, 1, 1, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187B60, 4, 2, { 1, 1, 1, 1, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187B6C, 4, 3, { 1, 1, 1, 1, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187B78, 4, 4, { 1, 1, 1, 1, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187B84, 4, 5, { 1, 1, 1, 1, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187B90, 4, 6, { 1, 1, 1, 1, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187B9C, 4, 0, { 1, 1, 1, 1, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187BA8, 3, 5, { 5, 1, 1, 7, 8, 7, 255, 6, 0, 0 } },
    { (char *)s_text_80187BA8, 3, 5, { 5, 1, 1, 7, 8, 7, 255, 6, 0, 0 } },
    { (char *)s_text_80187BA8, 3, 5, { 5, 1, 1, 7, 8, 7, 255, 6, 0, 0 } },
    { (char *)s_text_80187BB8, 0, 0, { 1, 1, 7, 1, 255, 255, 255, 255, 0, 0 } },
    { (char *)s_text_80187BC8, 0, 0, { 1, 1, 7, 1, 255, 255, 255, 255, 0, 0 } },
};
