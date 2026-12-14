/*
 * Item use rules and equipment bonuses for army organization, battle and level gains.
 *
 * ItemRecord rows at D_8018E6CC span 0x0C bytes. EquipmentRecord rows at
 * g_equipment_table span 0x20. These queries use the low 16 bits of each ID as
 * a row index without checking the table length. The two kinds of ID address separate
 * tables.
 *
 * To change item targeting, see item_get_target_mode at item offset +0x08 and the use bit
 * at +0x09. For equipment ID 132, tune the divisor 20 in all six stat getters. For level
 * gains edit the packed pairs at +0x18 and +0x19. equipment_get_hp_growth_bonus affects
 * both max HP and strength. Edit has_weapon_type for weapon categories and
 * equipment_find_spellbook for category 23.
 */

#include "game/character_record.h"
#include "game/equipment_data.h"
#include "game/resident_names.h"

extern const ItemRecord D_8018E6CC[];

/* g_player_character_records[1].record.strength */
u16 D_80193C14;
/* g_player_character_records[1].record.vitality */
u16 D_80193C16;
/* g_player_character_records[1].record.intelligence */
u16 D_80193C18;
/* g_player_character_records[1].record.mentality */
u16 D_80193C1A;
/* g_player_character_records[1].record.agility */
u16 D_80193C1C;
/* g_player_character_records[1].record.dexterity */
u16 D_80193C1E;

/* === Item menu and targeting rules === */

/* Return the name pointer at the start of the item row for item_id. */
s8 *item_get_name(s32 item_id)
{
    return D_8018E6CC[(u16)item_id].name;
}

/*
 * Return the category byte at +0x04. Inventory filter 6 excludes categories 3 and 4, while
 * higher item filters select just those two.
 */
unsigned char item_get_category(int item_id)
{
    return D_8018E6CC[(u16)item_id].field_04[0];
}

/*
 * Return the exclusion byte at +0x05. The squad pack list requires zero here plus a
 * nonzero ID and stock count.
 */
unsigned char item_get_squad_pack_exclusion(int item_id)
{
    return D_8018E6CC[(u16)item_id].field_04[1];
}

/*
 * Return the target mode at +0x08. The army menu handles 1 as a single target and takes
 * its group path otherwise.
 */
unsigned char item_get_target_mode(int item_id)
{
    /* The scenario preview tests bit 0, but group application tests equality with 2. */
    return D_8018E6CC[(u16)item_id].field_08[0];
}

/*
 * Return all use flags at +0x09. The army menu requires bit 0x01 and checks for free stock
 * separately.
 */
unsigned char item_get_use_flags(int item_id)
{
    return D_8018E6CC[(u16)item_id].field_08[1];
}

/* === Equipment properties and effect masks === */

/* Return the complete inflict mask at +0x1B before any target protection checks. */
int equipment_get_inflict_flags(int equipment_id)
{
    return g_equipment_table[(u16)equipment_id].inflict;
}

/* Return the protection mask at +0x1C, which battle code combines across gear. */
unsigned char equipment_get_protect_flags(int equipment_id)
{
    return g_equipment_table[(u16)equipment_id].protect;
}

/* Return the name pointer at the start of the equipment row for equipment_id. */
s8 *equipment_get_name(s32 equipment_id)
{
    return g_equipment_table[(u16)equipment_id].name;
}

/* Return the category at +0x04 for matching equipment overrides and weapons. */
u8 equipment_get_category(s32 equipment_id)
{
    return g_equipment_table[(u16)equipment_id].category;
}

/* Return the equipment element at +0x05, resolving 0x10 through player row 1. */
s32 equipment_get_element(s32 equipment_id)
{
    u8 element;

    element = g_equipment_table[(u16)equipment_id].element;
    if (element == 0x10) {
        /* Player record 1 supplies this byte regardless of who holds the item. */
        element = g_player_character_records[1].record.element;
    }
    return element;
}

/*
 * Return the rank at +0x06. Deleting a player removes a copy of each rank zero class
 * default from total stock.
 */
unsigned char equipment_get_rank(int equipment_id)
{
    return g_equipment_table[(u16)equipment_id].rank;
}

/* Return the unsigned price halfword at +0x08 before any quantity calculation. */
u16 equipment_get_price(s32 equipment_id)
{
    return g_equipment_table[(u16)equipment_id].price;
}

/* === Signed stat bonuses === */

/* Return the signed luck byte at +0x10. Equipment 132 uses this field too. */
s8 equipment_get_luck_bonus(s32 equipment_id)
{
    return g_equipment_table[(u16)equipment_id].luck;
}

/* Return signed strength from +0x0A, or player row 1 strength / 20 for ID 132. */
s8 equipment_get_strength_bonus(u16 equipment_id)
{
    u8 bonus;

    /*
     * For ID 132 (0x84), divide the unsigned stat first. A stat of 999 gives 49. Each of
     * the six getters narrows the result to a byte and returns it as s8.
     */
    if (equipment_id == 132) {
        bonus = D_80193C14 / 20;
    } else {
        bonus = g_equipment_table[equipment_id].strength;
    }
    /* The same signed return applies to stored bytes, so 0xFF contributes -1. */
    return bonus;
}

/* Return signed vitality from +0x0E, or player row 1 vitality / 20 for ID 132. */
s8 equipment_get_vitality_bonus(u16 equipment_id)
{
    u8 bonus;

    if (equipment_id == 132) {
        bonus = D_80193C16 / 20;
    } else {
        bonus = g_equipment_table[equipment_id].vitality;
    }
    return bonus;
}

/* Return signed intelligence from +0x0B, or row 1 intelligence / 20 for ID 132. */
s8 equipment_get_intelligence_bonus(u16 equipment_id)
{
    u8 bonus;

    if (equipment_id == 132) {
        bonus = D_80193C18 / 20;
    } else {
        bonus = g_equipment_table[equipment_id].intelligence;
    }
    return bonus;
}

/* Return signed mentality from +0x0F, or row 1 mentality / 20 for ID 132. */
s8 equipment_get_mentality_bonus(u16 equipment_id)
{
    u8 bonus;

    if (equipment_id == 132) {
        bonus = D_80193C1A / 20;
    } else {
        bonus = g_equipment_table[equipment_id].mentality;
    }
    return bonus;
}

/* Return signed agility from +0x0C, or player row 1 agility / 20 for ID 132. */
s8 equipment_get_agility_bonus(u16 equipment_id)
{
    u8 bonus;

    if (equipment_id == 132) {
        bonus = D_80193C1C / 20;
    } else {
        bonus = g_equipment_table[equipment_id].agility;
    }
    return bonus;
}

/* Return signed dexterity from +0x0D, or row 1 dexterity / 20 for ID 132. */
s8 equipment_get_dexterity_bonus(u16 equipment_id)
{
    u8 bonus;

    if (equipment_id == 132) {
        bonus = D_80193C1E / 20;
    } else {
        bonus = g_equipment_table[equipment_id].dexterity;
    }
    return bonus;
}

/* === Signed resistance bonuses === */

/*
 * Return physical resistance at +0x11 for element 0. These seven signed adjustments can
 * reduce the corresponding class resistance.
 */
s8 equipment_get_physical_resistance_bonus(s32 equipment_id)
{
    return g_equipment_table[(u16)equipment_id].physical_resist;
}

/* Return the signed air adjustment at +0x12 for elements 1, 9 and 13. */
s8 equipment_get_air_resistance_bonus(s32 equipment_id)
{
    return g_equipment_table[(u16)equipment_id].air_resist;
}

/* Return the signed fire adjustment at +0x13 for elements 2, 10 and 14. */
s8 equipment_get_fire_resistance_bonus(s32 equipment_id)
{
    return g_equipment_table[(u16)equipment_id].fire_resist;
}

/* Return the signed earth adjustment at +0x14 for elements 3 and 11. */
s8 equipment_get_earth_resistance_bonus(s32 equipment_id)
{
    return g_equipment_table[(u16)equipment_id].earth_resist;
}

/* Return the signed water adjustment at +0x15 for elements 4 and 12. */
s8 equipment_get_water_resistance_bonus(s32 equipment_id)
{
    return g_equipment_table[(u16)equipment_id].water_resist;
}

/* Return the signed virtue adjustment at +0x16 for element 5. */
s8 equipment_get_virtue_resistance_bonus(s32 equipment_id)
{
    return g_equipment_table[(u16)equipment_id].virtue_resist;
}

/* Return the signed bane adjustment at +0x17 for element 6. */
s8 equipment_get_bane_resistance_bonus(s32 equipment_id)
{
    return g_equipment_table[(u16)equipment_id].bane_resist;
}

/* === Packed growth bonuses === */

/*
 * Return bits 7 and 6 of +0x18 as a gain of 0 to 3. character_apply_level_up adds this
 * value once to max HP and once to strength per effective slot.
 */
u32 equipment_get_hp_growth_bonus(s32 equipment_id)
{
    /* For example, 0xB4 yields 2 for both stats, 1 for intelligence and 0 for agility. */
    return g_equipment_table[(u16)equipment_id].growth[0] >> 6;
}

/*
 * Return bits 5 and 4 of +0x18 as 0 to 3. Their stat is unresolved. The level routine
 * skips this pair.
 */
int func_00045800(int equipment_id)
{
    return (g_equipment_table[(u16)equipment_id].growth[0] >> 4) & 3;
}

/* Return intelligence growth from mask 0x0C at +0x18, scaled to 0 through 3. */
s32 equipment_get_intelligence_growth_bonus(s32 equipment_id)
{
    return (g_equipment_table[(u16)equipment_id].growth[0] >> 2) & 3;
}

/* Return agility growth from the low two bits of +0x18. */
s32 equipment_get_agility_growth_bonus(s32 equipment_id)
{
    return g_equipment_table[(u16)equipment_id].growth[0] & 3;
}

/* Return dexterity growth from the high two bits of +0x19. */
u32 equipment_get_dexterity_growth_bonus(s32 equipment_id)
{
    return g_equipment_table[(u16)equipment_id].growth[1] >> 6;
}

/* Return vitality growth from mask 0x30 at +0x19, scaled to 0 through 3. */
s32 equipment_get_vitality_growth_bonus(s32 equipment_id)
{
    return (g_equipment_table[(u16)equipment_id].growth[1] >> 4) & 3;
}

/* Return mentality growth from mask 0x0C at +0x19, scaled to 0 through 3. */
s32 equipment_get_mentality_growth_bonus(s32 equipment_id)
{
    return (g_equipment_table[(u16)equipment_id].growth[1] >> 2) & 3;
}

/*
 * Return luck growth from the low two bits of +0x19. Four slots can add up to 12 before
 * the level routine caps luck at 100.
 */
s32 equipment_get_luck_growth_bonus(s32 equipment_id)
{
    return g_equipment_table[(u16)equipment_id].growth[1] & 3;
}

/* === Class change purchases and equipment searches === */

/*
 * Return 1 if flag 0x80 at +0x1A is set, else 0. When a required default has a stock row
 * but no free copy, this bit blocks buying it during a class change.
 */
unsigned int equipment_get_class_change_purchase_block_flag(int equipment_id)
{
    return g_equipment_table[(u16)equipment_id].flags >> 7;
}

/*
 * Test the category of the supplied ID. Return 1 for categories 1 through 13 or 24 and 0
 * otherwise.
 */
static inline int has_weapon_type(int equipment_id)
{
    int type = g_equipment_table[(u16)equipment_id].category;

    /* Separate returns retain KMC's branch chain; a combined boolean is shorter. */
    /* The category starts as a u8, so excluding zero makes type < 14 select 1 to 13. */
    if (type != 0) {
        if (type < 14) {
            return 1;
        }
        if (type == 24) {
            return 1;
        }
    }
    return 0;
}

/* Return whether the equipment ID has a weapon category, without testing stock. */
int equipment_is_weapon(int equipment_id)
{
    return has_weapon_type(equipment_id);
}

/*
 * Search item0 through item3 in order. Return the first weapon ID as a halfword or zero on
 * a miss. Both search functions inspect row zero for a zero slot.
 */
int equipment_find_weapon(int item0, int item1, int item2, int item3)
{
    if (has_weapon_type(item0)) {
        return item0 & 0xFFFF;
    }
    if (has_weapon_type(item1)) {
        return item1 & 0xFFFF;
    }
    if (has_weapon_type(item2)) {
        return item2 & 0xFFFF;
    }
    if (has_weapon_type(item3)) {
        return item3 & 0xFFFF;
    }
    return 0;
}

/* Return the first category 23 equipment ID in slot order, or zero if none matches. */
int equipment_find_spellbook(unsigned short item0, unsigned short item1,
                  unsigned short item2, unsigned short item3)
{
    if (g_equipment_table[item0].category == 23) {
        return item0;
    }

    if (g_equipment_table[item1].category == 23) {
        return item1;
    }

    if (g_equipment_table[item2].category == 23) {
        return item2;
    }

    return g_equipment_table[item3].category == 23 ? item3 : 0;
}

/* Equipment names in table order. */
static const char s_text_8018B4B0[12] = "Short Sword";
static const char s_text_8018B4BC[12] = "Baldr Sword";
static const char s_text_8018B4C8[12] = "Falchion";
static const char s_text_8018B4D4[12] = "Flamberge";
static const char s_text_8018B4E0[8] = "Fafnir";
static const char s_text_8018B4E8[12] = "Sum Mannus";
static const char s_text_8018B4F4[8] = "Notos";
static const char s_text_8018B4FC[24] = "\016Sword of\020cFiredrake\017";
static const char s_text_8018B514[12] = "Laevateinn";
static const char s_text_8018B520[12] = "Glamdring";
static const char s_text_8018B52C[12] = "Stone Sword";
static const char s_text_8018B538[20] = "\016Adamant\020cKatana\017";
static const char s_text_8018B54C[12] = "Ice Blade";
static const char s_text_8018B558[20] = "\016Nephrite\020cSword\017";
static const char s_text_8018B56C[16] = "Blessed Sword";
static const char s_text_8018B57C[12] = "Penitence";
static const char s_text_8018B588[8] = "Oracion";
static const char s_text_8018B590[12] = "Evil Blade";
static const char s_text_8018B59C[12] = "Dainslaif";
static const char s_text_8018B5A8[20] = "\016Noish's\020cPromise\017";
static const char s_text_8018B5BC[12] = "Knoevlfer";
static const char s_text_8018B5C8[20] = "\016Bastard\020cSword\017";
static const char s_text_8018B5DC[20] = "\016Sword of\020cTiamat\017";
static const char s_text_8018B5F0[12] = "Claymore";
static const char s_text_8018B5FC[8] = "Balmung";
static const char s_text_8018B604[24] = "\016Glaive of\020cChampion\017";
static const char s_text_8018B61C[8] = "Sigmund";
static const char s_text_8018B624[12] = "Matsukaze";
static const char s_text_8018B630[12] = "Iscandelvey";
static const char s_text_8018B63C[12] = "Kagari-bi";
static const char s_text_8018B648[8] = "Gram";
static const char s_text_8018B650[12] = "Yomogi-u";
static const char s_text_8018B65C[20] = "\016Malachite\020cSword\017";
static const char s_text_8018B670[8] = "Yu-giri";
static const char s_text_8018B678[12] = "Chaladholg";
static const char s_text_8018B684[12] = "Kusanagi";
static const char s_text_8018B690[12] = "Durandel";
static const char s_text_8018B69C[12] = "Ogre Blade";
static const char s_text_8018B6A8[12] = "Sonic Blade";
static const char s_text_8018B6B4[8] = "Rapier";
static const char s_text_8018B6BC[12] = "Main Gauche";
static const char s_text_8018B6C8[24] = "\016Sword of\020cDragon Gem\017";
static const char s_text_8018B6E0[8] = "Estoc";
static const char s_text_8018B6E8[16] = "Peridot Sword";
static const char s_text_8018B6F8[20] = "\016Needle of\020cLight\017";
static const char s_text_8018B70C[12] = "Anbicion";
static const char s_text_8018B718[12] = "Clau Solace";
static const char s_text_8018B724[12] = "Francisca";
static const char s_text_8018B730[12] = "Halt Hammer";
static const char s_text_8018B73C[12] = "Baldr Club";
static const char s_text_8018B748[12] = "Baldr Axe";
static const char s_text_8018B754[8] = "Euros";
static const char s_text_8018B75C[12] = "Gramlock";
static const char s_text_8018B768[12] = "Flame Flail";
static const char s_text_8018B774[12] = "Axe of Wyrm";
static const char s_text_8018B780[12] = "Aqua Hammer";
static const char s_text_8018B78C[12] = "Frozen Axe";
static const char s_text_8018B798[20] = "\016Celestial\020cHammer\017";
static const char s_text_8018B7AC[12] = "Evil Axe";
static const char s_text_8018B7B8[20] = "\016Bloody\020cCleaver\017";
static const char s_text_8018B7CC[12] = "Warhammer";
static const char s_text_8018B7D8[12] = "Paua Hammer";
static const char s_text_8018B7E4[12] = "Heavy Axe";
static const char s_text_8018B7F0[12] = "Mjollnir";
static const char s_text_8018B7FC[8] = "Boreas";
static const char s_text_8018B804[8] = "Prox";
static const char s_text_8018B80C[12] = "Sanscion";
static const char s_text_8018B818[12] = "Yggdrasil";
static const char s_text_8018B824[12] = "Urdarbrunn";
static const char s_text_8018B830[12] = "Rune Axe";
static const char s_text_8018B83C[20] = "\016Satan's\020cBullova\017";
static const char s_text_8018B850[20] = "\016Dagda's\020cHammer\017";
static const char s_text_8018B864[12] = "Short Spear";
static const char s_text_8018B870[8] = "Spear";
static const char s_text_8018B878[12] = "Baldr Spear";
static const char s_text_8018B884[16] = "Culnrikolnne";
static const char s_text_8018B894[20] = "\016Thunder\020cSpear\017";
static const char s_text_8018B8A8[12] = "Zephyros";
static const char s_text_8018B8B4[12] = "Volcaetus";
static const char s_text_8018B8C0[8] = "Ignis";
static const char s_text_8018B8C8[16] = "Earth Javelin";
static const char s_text_8018B8D8[16] = "Osric's Spear";
static const char s_text_8018B8E8[12] = "Bentisca";
static const char s_text_8018B8F4[12] = "Holy Lance";
static const char s_text_8018B900[24] = "\016Lance of\020cLonginus\017";
static const char s_text_8018B918[12] = "Evil Spear";
static const char s_text_8018B924[8] = "Brionac";
static const char s_text_8018B92C[16] = "Leather Whip";
static const char s_text_8018B93C[16] = "Rupture Rose";
static const char s_text_8018B94C[20] = "\016Whip of\020cExorcism\017";
static const char s_text_8018B960[20] = "\016Scourge of\020cThor\017";
static const char s_text_8018B974[12] = "Holy Comet";
static const char s_text_8018B980[12] = "Blood Whip";
static const char s_text_8018B98C[12] = "Iron Claw";
static const char s_text_8018B998[12] = "Baldr Claw";
static const char s_text_8018B9A4[8] = "Touelno";
static const char s_text_8018B9AC[8] = "Lfal";
static const char s_text_8018B9B4[8] = "Berserk";
static const char s_text_8018B9BC[12] = "Cyanic Claw";
static const char s_text_8018B9C8[8] = "Vajra";
static const char s_text_8018B9D0[12] = "Black Cat";
static const char s_text_8018B9DC[12] = "Short Bow";
static const char s_text_8018B9E8[12] = "Great Bow";
static const char s_text_8018B9F4[12] = "Baldr Bow";
static const char s_text_8018BA00[16] = "Composite Bow";
static const char s_text_8018BA10[24] = "\016Bow of\020cThunderbolt\017";
static const char s_text_8018BA28[20] = "\016Conflagrant\020cBow\017";
static const char s_text_8018BA3C[20] = "\016Bow of\020cSandstorm\017";
static const char s_text_8018BA50[16] = "Bow of Tundra";
static const char s_text_8018BA60[12] = "Crescente";
static const char s_text_8018BA6C[8] = "Ytival";
static const char s_text_8018BA74[16] = "Ji'ylga's Bow";
static const char s_text_8018BA84[12] = "Light Mace";
static const char s_text_8018BA90[12] = "Baldr Mace";
static const char s_text_8018BA9C[16] = "Celestial Mace";
static const char s_text_8018BAAC[12] = "Gambantein";
static const char s_text_8018BAB8[16] = "Scipplay Staff";
static const char s_text_8018BAC8[12] = "Arc Wand";
static const char s_text_8018BAD4[12] = "Hraesvelg";
static const char s_text_8018BAE0[8] = "Totila";
static const char s_text_8018BAE8[12] = "Jormungand";
static const char s_text_8018BAF4[12] = "Phorusgir";
static const char s_text_8018BB00[12] = "Airgetlam";
static const char s_text_8018BB0C[12] = "Kerykeion";
static const char s_text_8018BB18[8] = "Hemlock";
static const char s_text_8018BB20[8] = "Scepter";
static const char s_text_8018BB28[12] = "Marionette";
static const char s_text_8018BB34[8] = "Fool";
static const char s_text_8018BB3C[16] = "Heaven's Doll";
static const char s_text_8018BB4C[12] = "Lia Fail";
static const char s_text_8018BB58[16] = "Doll of Curse";
static const char s_text_8018BB68[16] = "Gallant Doll";
static const char s_text_8018BB78[12] = "Battle Fan";
static const char s_text_8018BB84[8] = "Caldia";
static const char s_text_8018BB8C[16] = "Round Shield";
static const char s_text_8018BB9C[8] = "Buckler";
static const char s_text_8018BBA4[20] = "\016Electric\020cShield\017";
static const char s_text_8018BBB8[16] = "Flame Shield";
static const char s_text_8018BBC8[16] = "Terra Shield";
static const char s_text_8018BBD8[12] = "Ice Shield";
static const char s_text_8018BBE4[12] = "Starry Sky";
static const char s_text_8018BBF0[12] = "Kite Shield";
static const char s_text_8018BBFC[16] = "Tower Shield";
static const char s_text_8018BC0C[16] = "Large Shield";
static const char s_text_8018BC1C[16] = "Baldr Shield";
static const char s_text_8018BC2C[16] = "Dragon Shield";
static const char s_text_8018BC3C[16] = "Shield of Nue";
static const char s_text_8018BC4C[24] = "\016Shield of\020cInferno\017";
static const char s_text_8018BC64[16] = "Crystal Guard";
static const char s_text_8018BC74[16] = "Saint's Shield";
static const char s_text_8018BC84[12] = "Ogre Shield";
static const char s_text_8018BC90[20] = "\016Hallowed\020cShield\017";
static const char s_text_8018BCA4[12] = "Half Armor";
static const char s_text_8018BCB0[12] = "Cloth Armor";
static const char s_text_8018BCBC[20] = "\016Leather\020cArmor\017";
static const char s_text_8018BCD0[16] = "Hard Leather";
static const char s_text_8018BCE0[16] = "Ninja's Garb";
static const char s_text_8018BCF0[12] = "Scale Armor";
static const char s_text_8018BCFC[12] = "Chain Mail";
static const char s_text_8018BD08[16] = "Thunder Chain";
static const char s_text_8018BD18[16] = "Flame Leather";
static const char s_text_8018BD28[12] = "Terra Armor";
static const char s_text_8018BD34[12] = "Ice Chain";
static const char s_text_8018BD40[16] = "Saint's Garb";
static const char s_text_8018BD50[16] = "Idaten's Mail";
static const char s_text_8018BD60[20] = "\016Breast\020cLeather\017";
static const char s_text_8018BD74[12] = "Breastplate";
static const char s_text_8018BD80[12] = "Plate Mail";
static const char s_text_8018BD8C[12] = "Baldr Mail";
static const char s_text_8018BD98[16] = "Titania Mail";
static const char s_text_8018BDA8[16] = "Peregrine Mail";
static const char s_text_8018BDB8[16] = "Phoenix Mail";
static const char s_text_8018BDC8[16] = "Nathalork Mail";
static const char s_text_8018BDD8[12] = "Hwail Mail";
static const char s_text_8018BDE4[16] = "Angelic Armor";
static const char s_text_8018BDF4[24] = "\016Bloodstained\020cArmor\017";
static const char s_text_8018BE0C[12] = "Plate Armor";
static const char s_text_8018BE18[12] = "Baldr Armor";
static const char s_text_8018BE24[12] = "Heavy Armor";
static const char s_text_8018BE30[16] = "Dragon Armor";
static const char s_text_8018BE40[12] = "Wind Armor";
static const char s_text_8018BE4C[12] = "Breidablick";
static const char s_text_8018BE58[12] = "Rune Plate";
static const char s_text_8018BE64[12] = "Ogre Armor";
static const char s_text_8018BE70[20] = "\016Armor of\020cDeath\017";
static const char s_text_8018BE84[20] = "\016Southern\020cCross\017";
static const char s_text_8018BE98[12] = "Jeulnelune";
static const char s_text_8018BEA4[20] = "\016Diadora's\020cSong\017";
static const char s_text_8018BEB8[12] = "Elem Plate";
static const char s_text_8018BEC4[12] = "Torn Cloth";
static const char s_text_8018BED0[8] = "Robe";
static const char s_text_8018BED8[24] = "\016Cleric's\020cVestment\017";
static const char s_text_8018BEF0[20] = "\016Magician's\020cRobe\017";
static const char s_text_8018BF04[20] = "\016Robe of\020cthe Wise\017";
static const char s_text_8018BF18[20] = "\016Vestment of\020cWind\017";
static const char s_text_8018BF2C[24] = "\016Vestment of\020cFlame\017";
static const char s_text_8018BF44[16] = "Phoenix Robe";
static const char s_text_8018BF54[24] = "\016Vestment of\020cEarth\017";
static const char s_text_8018BF6C[24] = "\016Vestment of\020cWater\017";
static const char s_text_8018BF84[16] = "Cloak of Oath";
static const char s_text_8018BF94[16] = "Purified Robe";
static const char s_text_8018BFA4[24] = "\016Bloodstained\020cRobe\017";
static const char s_text_8018BFBC[16] = "Robe of Abyss";
static const char s_text_8018BFCC[16] = "Robe of Devus";
static const char s_text_8018BFDC[16] = "Old Clothing";
static const char s_text_8018BFEC[16] = "Plain Clothing";
static const char s_text_8018BFFC[16] = "Witch's Dress";
static const char s_text_8018C00C[12] = "Fur Coat";
static const char s_text_8018C018[20] = "\016Pure-White\020cDress\017";
static const char s_text_8018C02C[16] = "Feather Suit";
static const char s_text_8018C03C[12] = "Heat-Tex";
static const char s_text_8018C048[16] = "Forest Tunic";
static const char s_text_8018C058[12] = "Misty Coat";
static const char s_text_8018C064[12] = "Stardust";
static const char s_text_8018C070[12] = "Spell Robe";
static const char s_text_8018C07C[16] = "Tiny Clothing";
static const char s_text_8018C08C[20] = "\016Count's\020cGarment\017";
static const char s_text_8018C0A0[16] = "Quilted Cloth";
static const char s_text_8018C0B0[12] = "Royal Garb";
static const char s_text_8018C0BC[12] = "Iron Helm";
static const char s_text_8018C0C8[12] = "Bone Helm";
static const char s_text_8018C0D4[8] = "Armet";
static const char s_text_8018C0DC[12] = "Baldr Helm";
static const char s_text_8018C0E8[12] = "Dragon Helm";
static const char s_text_8018C0F4[24] = "\016Helm of\020cThunderclap\017";
static const char s_text_8018C10C[12] = "Freude Helm";
static const char s_text_8018C118[12] = "Ogre Helm";
static const char s_text_8018C124[24] = "\016Helm of the\020cFearless\017";
static const char s_text_8018C13C[12] = "Cross Helm";
static const char s_text_8018C148[12] = "Jelton Helm";
static const char s_text_8018C154[12] = "Leather Hat";
static const char s_text_8018C160[12] = "Bandanna";
static const char s_text_8018C16C[12] = "Hachigane";
static const char s_text_8018C178[12] = "Jin-gasa";
static const char s_text_8018C184[20] = "\016Plumed\020cHeadband\017";
static const char s_text_8018C198[12] = "Pointy Hat";
static const char s_text_8018C1A4[12] = "Hannya Mask";
static const char s_text_8018C1B0[16] = "Burning Band";
static const char s_text_8018C1C0[16] = "Ice Bandanna";
static const char s_text_8018C1D0[16] = "Celestial Veil";
static const char s_text_8018C1E0[12] = "Red Branch";
static const char s_text_8018C1EC[12] = "Decoy Cap";
static const char s_text_8018C1F8[12] = "Spellbook";
static const char s_text_8018C204[16] = "Book of Wind";
static const char s_text_8018C214[16] = "Book of Flame";
static const char s_text_8018C224[16] = "Book of Earth";
static const char s_text_8018C234[16] = "Book of Water";
static const char s_text_8018C244[16] = "Book of Bane";
static const char s_text_8018C254[8] = "Tempest";
static const char s_text_8018C25C[16] = "Annihilation";
static const char s_text_8018C26C[16] = "Meteor Strike";
static const char s_text_8018C27C[12] = "White Mute";
static const char s_text_8018C288[8] = "Amulet";
static const char s_text_8018C290[24] = "\016Ring of\020cEloquence\017";
static const char s_text_8018C2A8[12] = "Firecrest";
static const char s_text_8018C2B4[20] = "\016Bell of\020cThunder\017";
static const char s_text_8018C2C8[24] = "\016Fang of\020cFiredrake\017";
static const char s_text_8018C2E0[12] = "Naga Ring";
static const char s_text_8018C2EC[12] = "Snow Orb";
static const char s_text_8018C2F8[8] = "Rosary";
static const char s_text_8018C300[16] = "Elder's Sign";
static const char s_text_8018C310[24] = "\016Feather of\020cArchangel\017";
static const char s_text_8018C328[20] = "\016Ring of\020cBranding\017";
static const char s_text_8018C33C[20] = "\016Angel's\020cBrooch\017";
static const char s_text_8018C350[12] = "Rai's Tear";
static const char s_text_8018C35C[12] = "Runic Cape";
static const char s_text_8018C368[16] = "Glass Pumpkin";
static const char s_text_8018C378[12] = "Dream Tiara";
static const char s_text_8018C384[12] = "Royal Crown";
static const char s_text_8018C390[16] = "Bloody Emblem";
static const char s_text_8018C3A0[20] = "\016Ring of the\020cDead\017";
static const char s_text_8018C3B4[16] = "Valiant Mantle";
static const char s_text_8018C3C4[20] = "\016Fur-lined\020cMantle\017";
static const char s_text_8018C3D8[20] = "\016Majestic\020cMantle\017";
static const char s_text_8018C3EC[12] = "Blue Sash";
static const char s_text_8018C3F8[8] = "Tunic";
static const char s_text_8018C400[12] = "Guard Tunic";

/* Equipment ID, name and stats use the 0x20-byte EquipmentRecord layout. */
const EquipmentRecord g_equipment_table[] = {
    /* 0 */ { (s8 *)g_random_name_resource_keys.text_8019037C, 255, 255, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 1 */ { (s8 *)s_text_8018B4B0, 1, 0, 1, 0, 20, 3, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 2 */ { (s8 *)s_text_8018B4BC, 1, 0, 2, 0, 150, 5, 3, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 3 */ { (s8 *)s_text_8018B4C8, 1, 0, 3, 0, 400, 8, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 4 */ { (s8 *)s_text_8018B4D4, 1, 0, 9, 0, 1400, 18, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 5 */ { (s8 *)s_text_8018B4E0, 1, 0, 10, 0, 1850, 22, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 1, 0, { 0, 0, 0 } },
    /* 6 */ { (s8 *)s_text_8018B4E8, 1, 1, 5, 0, 500, 11, 0, 0, 0, 0, 0,
        0, 0, -1, 0, 4, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 7 */ { (s8 *)s_text_8018B4F4, 1, 1, 9, 0, 1750, 19, 0, 5, 0, 0, 0,
        0, 0, -2, 0, 7, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 8 */ { (s8 *)s_text_8018B4FC, 1, 2, 5, 0, 300, 8, 0, 0, 0, 0, 0,
        0, 0, 0, -1, 0, 4, 0, 0, { 0, 0 }, 0, 1, 0, { 0, 0, 0 } },
    /* 9 */ { (s8 *)s_text_8018B514, 1, 2, 9, 0, 1600, 18, 0, 0, 0, 0, 0,
        0, 0, 0, -3, 0, 8, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 10 */ { (s8 *)s_text_8018B520, 1, 2, 3, 0, 400, 9, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 3, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 11 */ { (s8 *)s_text_8018B52C, 1, 3, 4, 0, 200, 7, 0, 0, 0, 5, 0,
        0, 0, 4, 0, -1, 0, 0, 0, { 0, 16 }, 0, 0, 0, { 0, 0, 0 } },
    /* 12 */ { (s8 *)s_text_8018B538, 1, 3, 8, 0, 1500, 16, 0, 0, 0, 0, 0,
        0, 0, 8, 0, -3, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 13 */ { (s8 *)s_text_8018B54C, 1, 4, 6, 0, 600, 13, 0, 0, 0, 0, 0,
        0, 0, 0, 4, 0, -1, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 14 */ { (s8 *)s_text_8018B558, 1, 4, 8, 0, 1600, 18, 0, 0, 0, 0, 0,
        0, 0, 0, 8, 0, -3, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 15 */ { (s8 *)s_text_8018B56C, 1, 5, 4, 0, 400, 9, 3, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 3, { 0, 0 }, 0, 16, 0, { 0, 0, 0 } },
    /* 16 */ { (s8 *)s_text_8018B57C, 1, 5, 8, 0, 1500, 18, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, -1, 4, { 0, 0 }, 0, 16, 0, { 0, 0, 0 } },
    /* 17 */ { (s8 *)s_text_8018B588, 1, 5, 10, 0, 2100, 21, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, -3, 8, { 0, 4 }, 0, 16, 0, { 0, 0, 0 } },
    /* 18 */ { (s8 *)s_text_8018B590, 1, 6, 8, 0, 1500, 17, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 8, -3, { 0, 0 }, 0, 2, 0, { 0, 0, 0 } },
    /* 19 */ { (s8 *)s_text_8018B59C, 1, 6, 6, 0, 850, 14, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 4, -1, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 20 */ { (s8 *)s_text_8018B5A8, 1, 0, 11, 0, 3500, 15, 0, 0, 0, 0, 11,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 21 */ { (s8 *)s_text_8018B5BC, 1, 0, 0, 0, 600, 12, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 22 */ { (s8 *)s_text_8018B5C8, 2, 0, 1, 0, 180, 6, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 23 */ { (s8 *)s_text_8018B5DC, 2, 0, 2, 0, 1200, 15, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 128, 1, 0, { 0, 0, 0 } },
    /* 24 */ { (s8 *)s_text_8018B5F0, 2, 0, 2, 0, 360, 9, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 25 */ { (s8 *)s_text_8018B5FC, 2, 0, 9, 0, 1750, 19, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 1, 0, { 0, 0, 0 } },
    /* 26 */ { (s8 *)s_text_8018B604, 2, 0, 3, 0, 500, 11, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 27 */ { (s8 *)s_text_8018B61C, 2, 1, 7, 0, 650, 14, 0, 0, 0, 0, 0,
        0, 0, -3, 0, 8, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 28 */ { (s8 *)s_text_8018B624, 2, 1, 4, 0, 650, 12, 0, 0, 4, 0, 0,
        0, 0, -1, 0, 4, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 29 */ { (s8 *)s_text_8018B630, 2, 2, 8, 0, 1250, 16, 0, 0, 0, 0, 0,
        0, 0, 0, -3, 0, 8, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 30 */ { (s8 *)s_text_8018B63C, 2, 2, 5, 0, 750, 13, 0, 0, 4, 0, 0,
        0, 0, 0, -1, 0, 4, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 31 */ { (s8 *)s_text_8018B648, 2, 3, 6, 0, 750, 13, 0, 0, 0, 0, 0,
        0, 0, 8, 0, -3, 0, 0, 0, { 0, 0 }, 0, 1, 0, { 0, 0, 0 } },
    /* 32 */ { (s8 *)s_text_8018B650, 2, 3, 2, 0, 300, 7, 0, 0, 3, 0, 0,
        0, 0, 4, 0, -1, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 33 */ { (s8 *)s_text_8018B65C, 2, 4, 4, 0, 650, 12, 0, 0, 0, 0, 0,
        0, 0, 0, 4, 0, -1, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 34 */ { (s8 *)s_text_8018B670, 2, 4, 8, 0, 1500, 17, 0, 0, 5, 0, 0,
        0, 0, 0, 8, 0, -3, 0, 0, { 0, 64 }, 0, 0, 0, { 0, 0, 0 } },
    /* 35 */ { (s8 *)s_text_8018B678, 2, 5, 10, 0, 2100, 22, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, -4, 10, { 0, 0 }, 0, 16, 0, { 0, 0, 0 } },
    /* 36 */ { (s8 *)s_text_8018B684, 2, 5, 3, 0, 550, 11, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 2, { 0, 0 }, 0, 16, 0, { 0, 0, 0 } },
    /* 37 */ { (s8 *)s_text_8018B690, 2, 6, 6, 0, 700, 14, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 8, -3, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 38 */ { (s8 *)s_text_8018B69C, 2, 6, 11, 0, 2550, 25, 252, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 15, -10, { 16, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 39 */ { (s8 *)s_text_8018B6A8, 2, 0, 0, 0, 1000, 15, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 40 */ { (s8 *)s_text_8018B6B4, 3, 0, 1, 0, 30, 4, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 41 */ { (s8 *)s_text_8018B6BC, 3, 0, 3, 0, 400, 8, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 42 */ { (s8 *)s_text_8018B6C8, 3, 0, 4, 0, 600, 13, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 43 */ { (s8 *)s_text_8018B6E0, 3, 0, 2, 0, 250, 6, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 44 */ { (s8 *)s_text_8018B6E8, 3, 4, 2, 0, 350, 7, 0, 0, 0, 0, 0,
        0, 0, 0, 4, 0, -1, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 45 */ { (s8 *)s_text_8018B6F8, 3, 5, 2, 0, 350, 7, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 3, { 0, 0 }, 0, 16, 0, { 0, 0, 0 } },
    /* 46 */ { (s8 *)s_text_8018B70C, 3, 5, 5, 0, 1600, 17, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, -3, 8, { 1, 0 }, 0, 16, 0, { 0, 0, 0 } },
    /* 47 */ { (s8 *)s_text_8018B718, 3, 5, 0, 0, 500, 6, 0, 0, 0, 0, 2,
        0, 0, 0, 0, 0, 0, -2, 7, { 0, 0 }, 128, 16, 0, { 0, 0, 0 } },
    /* 48 */ { (s8 *)s_text_8018B724, 4, 0, 1, 0, 130, 5, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 49 */ { (s8 *)s_text_8018B730, 4, 0, 1, 0, 110, 4, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 50 */ { (s8 *)s_text_8018B73C, 4, 0, 2, 0, 220, 6, 3, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 51 */ { (s8 *)s_text_8018B748, 4, 0, 2, 0, 300, 7, 3, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 52 */ { (s8 *)s_text_8018B754, 4, 1, 4, 0, 1050, 16, 0, 5, 0, 0, 0,
        0, 0, -1, 0, 6, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 53 */ { (s8 *)s_text_8018B75C, 4, 2, 6, 0, 2250, 23, 0, 0, 0, 0, 0,
        0, 0, 0, -5, 0, 15, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 54 */ { (s8 *)s_text_8018B768, 4, 2, 3, 0, 490, 10, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 3, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 55 */ { (s8 *)s_text_8018B774, 4, 3, 5, 0, 1550, 18, 0, 0, 0, 0, 0,
        0, 0, 0, 0, -3, 0, 0, 0, { 0, 0 }, 0, 1, 0, { 0, 0, 0 } },
    /* 56 */ { (s8 *)s_text_8018B780, 4, 4, 4, 0, 900, 15, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, -3, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 57 */ { (s8 *)s_text_8018B78C, 4, 4, 3, 0, 500, 11, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, -1, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 58 */ { (s8 *)s_text_8018B798, 4, 5, 5, 0, 1800, 19, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, -3, 0, { 0, 0 }, 0, 16, 0, { 0, 0, 0 } },
    /* 59 */ { (s8 *)s_text_8018B7AC, 4, 6, 3, 0, 410, 8, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 3, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 60 */ { (s8 *)s_text_8018B7B8, 4, 6, 6, 0, 2200, 21, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 10, -4, { 64, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 61 */ { (s8 *)s_text_8018B7CC, 5, 0, 1, 0, 210, 7, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 62 */ { (s8 *)s_text_8018B7D8, 5, 0, 6, 0, 600, 13, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 63 */ { (s8 *)s_text_8018B7E4, 5, 0, 9, 0, 2350, 23, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 16, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 64 */ { (s8 *)s_text_8018B7F0, 5, 1, 4, 0, 420, 10, 0, 0, 0, 0, 0,
        0, 0, -1, 0, 4, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 65 */ { (s8 *)s_text_8018B7FC, 5, 1, 7, 0, 1500, 17, 0, 5, 0, 0, 0,
        0, 0, -3, 0, 8, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 66 */ { (s8 *)s_text_8018B804, 5, 2, 3, 0, 450, 9, 0, 0, 0, 0, 0,
        0, 0, 0, -1, 0, 4, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 67 */ { (s8 *)s_text_8018B80C, 5, 3, 5, 0, 550, 11, 0, 0, 0, 0, 0,
        0, 0, 4, 0, -1, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 68 */ { (s8 *)s_text_8018B818, 5, 3, 7, 0, 1700, 18, 0, 0, 0, 0, 0,
        0, 0, 10, 0, -4, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 69 */ { (s8 *)s_text_8018B824, 5, 4, 5, 0, 450, 9, 0, 0, 0, 0, 0,
        0, 0, 0, 3, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 70 */ { (s8 *)s_text_8018B830, 5, 5, 8, 0, 2000, 21, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, -4, 10, { 0, 0 }, 0, 16, 0, { 0, 0, 0 } },
    /* 71 */ { (s8 *)s_text_8018B83C, 5, 6, 2, 0, 360, 8, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 3, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 72 */ { (s8 *)s_text_8018B850, 5, 6, 10, 0, 2500, 26, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 15, -5, { 0, 0 }, 0, 4, 0, { 0, 0, 0 } },
    /* 73 */ { (s8 *)s_text_8018B864, 7, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 74 */ { (s8 *)s_text_8018B870, 7, 0, 1, 0, 150, 5, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 75 */ { (s8 *)s_text_8018B878, 7, 0, 2, 0, 230, 7, 3, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 76 */ { (s8 *)s_text_8018B884, 7, 0, 6, 0, 750, 15, 2, 0, 0, 0, 0,
        1, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 77 */ { (s8 *)s_text_8018B894, 7, 1, 2, 0, 320, 7, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 3, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 78 */ { (s8 *)s_text_8018B8A8, 7, 1, 5, 0, 750, 12, 0, 5, 0, 0, 0,
        0, 0, 0, 0, 6, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 79 */ { (s8 *)s_text_8018B8B4, 7, 2, 3, 0, 460, 9, 0, 0, 0, 0, 0,
        0, 0, 0, -1, 0, 4, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 80 */ { (s8 *)s_text_8018B8C0, 7, 2, 9, 0, 2000, 21, 0, 0, 0, 0, 0,
        0, 0, 0, -3, 0, 8, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 81 */ { (s8 *)s_text_8018B8C8, 7, 3, 4, 0, 550, 12, 0, 0, 0, 0, 0,
        0, 0, 8, 0, -3, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 82 */ { (s8 *)s_text_8018B8D8, 7, 4, 2, 0, 410, 8, 0, 0, 0, 0, 0,
        0, 0, 0, 4, 0, -1, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 83 */ { (s8 *)s_text_8018B8E8, 7, 4, 5, 0, 650, 14, 0, 0, 0, 0, 0,
        0, 0, 0, 8, 0, -3, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 84 */ { (s8 *)s_text_8018B8F4, 7, 5, 8, 0, 1600, 18, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, -3, 8, { 0, 0 }, 0, 16, 0, { 0, 0, 0 } },
    /* 85 */ { (s8 *)s_text_8018B900, 7, 5, 6, 0, 1300, 16, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, -1, 4, { 0, 0 }, 0, 16, 0, { 0, 0, 0 } },
    /* 86 */ { (s8 *)s_text_8018B918, 7, 6, 7, 0, 1500, 17, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 6, -2, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 87 */ { (s8 *)s_text_8018B924, 7, 6, 10, 0, 2300, 24, 6, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 10, -4, { 64, 0 }, 0, 2, 0, { 0, 0, 0 } },
    /* 88 */ { (s8 *)s_text_8018B92C, 8, 0, 1, 0, 60, 4, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 89 */ { (s8 *)s_text_8018B93C, 8, 0, 2, 0, 120, 5, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 90 */ { (s8 *)s_text_8018B94C, 8, 0, 3, 0, 210, 7, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 91 */ { (s8 *)s_text_8018B960, 8, 1, 6, 0, 380, 9, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 3, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 92 */ { (s8 *)s_text_8018B974, 8, 5, 4, 0, 410, 11, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, -1, 4, { 0, 0 }, 0, 16, 0, { 0, 0, 0 } },
    /* 93 */ { (s8 *)s_text_8018B980, 8, 6, 5, 0, 800, 13, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 4, -1, { 1, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 94 */ { (s8 *)s_text_8018B98C, 9, 0, 1, 0, 170, 5, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 95 */ { (s8 *)s_text_8018B998, 9, 0, 2, 0, 280, 7, 3, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 96 */ { (s8 *)s_text_8018B9A4, 9, 1, 4, 0, 550, 12, 0, 0, 0, 0, 0,
        0, 0, -1, 0, 4, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 97 */ { (s8 *)s_text_8018B9AC, 9, 2, 5, 0, 700, 14, 0, 0, 0, 0, 0,
        0, 0, 0, -1, 0, 4, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 98 */ { (s8 *)s_text_8018B9B4, 9, 3, 4, 0, 600, 13, 0, 0, 0, 0, 0,
        0, 0, 4, 0, -1, 0, 0, 0, { 0, 16 }, 0, 0, 0, { 0, 0, 0 } },
    /* 99 */ { (s8 *)s_text_8018B9BC, 9, 4, 2, 0, 320, 8, 0, 0, 0, 0, 0,
        0, 0, 0, 4, 0, -1, 0, 0, { 0, 0 }, 0, 1, 0, { 0, 0, 0 } },
    /* 100 */ { (s8 *)s_text_8018B9C8, 9, 5, 6, 0, 1550, 17, 5, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, -1, 4, { 0, 0 }, 0, 16, 0, { 0, 0, 0 } },
    /* 101 */ { (s8 *)s_text_8018B9D0, 9, 6, 3, 0, 500, 11, 0, 0, 0, 0, 0,
        -2, 0, 0, 0, 0, 0, 4, -1, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 102 */ { (s8 *)s_text_8018B9DC, 10, 0, 1, 0, 30, 3, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 103 */ { (s8 *)s_text_8018B9E8, 10, 0, 2, 0, 90, 4, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 104 */ { (s8 *)s_text_8018B9F4, 10, 0, 3, 0, 160, 6, 3, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 105 */ { (s8 *)s_text_8018BA00, 10, 0, 6, 0, 550, 10, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 106 */ { (s8 *)s_text_8018BA10, 10, 1, 5, 0, 490, 9, 0, 0, 0, 0, 0,
        0, 0, -3, 0, 8, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 107 */ { (s8 *)s_text_8018BA28, 10, 2, 7, 0, 620, 12, 0, 0, 0, 0, 0,
        0, 0, 0, -3, 0, 8, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 108 */ { (s8 *)s_text_8018BA3C, 10, 3, 4, 0, 420, 8, 0, 0, 0, 0, 0,
        0, 0, 8, 0, -3, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 109 */ { (s8 *)s_text_8018BA50, 10, 4, 8, 0, 700, 14, 0, 0, 0, 0, 0,
        0, 0, 0, 8, 0, -3, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 110 */ { (s8 *)s_text_8018BA60, 10, 5, 9, 0, 850, 15, 0, 0, 4, 0, 0,
        0, 0, 0, 0, 0, 0, -3, 8, { 0, 64 }, 0, 16, 0, { 0, 0, 0 } },
    /* 111 */ { (s8 *)s_text_8018BA6C, 10, 5, 3, 0, 270, 7, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, -4, 10, { 0, 0 }, 0, 16, 0, { 0, 0, 0 } },
    /* 112 */ { (s8 *)s_text_8018BA74, 10, 6, 10, 0, 1150, 16, 254, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 10, -4, { 0, 0 }, 0, 8, 0, { 0, 0, 0 } },
    /* 113 */ { (s8 *)s_text_8018BA84, 11, 0, 1, 0, 30, 2, 3, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 114 */ { (s8 *)s_text_8018BA90, 11, 0, 2, 0, 180, 3, 5, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 115 */ { (s8 *)s_text_8018BA9C, 11, 5, 2, 0, 600, 4, 9, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, -1, 4, { 0, 0 }, 0, 16, 0, { 0, 0, 0 } },
    /* 116 */ { (s8 *)s_text_8018BAAC, 11, 5, 3, 0, 1550, 3, 13, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, -3, 8, { 4, 0 }, 0, 16, 0, { 0, 0, 0 } },
    /* 117 */ { (s8 *)s_text_8018BAB8, 12, 0, 1, 0, 20, 1, 3, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 118 */ { (s8 *)s_text_8018BAC8, 12, 0, 2, 0, 150, 3, 5, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 119 */ { (s8 *)s_text_8018BAD4, 12, 1, 3, 0, 340, 4, 7, 0, 0, 0, 0,
        0, 0, -3, 0, 8, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 120 */ { (s8 *)s_text_8018BAE0, 12, 2, 4, 0, 420, 6, 8, 0, 0, 0, 0,
        0, 0, 0, -3, 0, 8, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 121 */ { (s8 *)s_text_8018BAE8, 12, 3, 7, 0, 2100, 4, 15, 0, 0, 0, 0,
        0, 0, 8, 0, -3, 0, 0, 0, { 0, 4 }, 0, 0, 0, { 0, 0, 0 } },
    /* 122 */ { (s8 *)s_text_8018BAF4, 12, 4, 5, 0, 750, 4, 10, 0, 0, 0, 0,
        0, 0, 0, 8, 0, -3, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 123 */ { (s8 *)s_text_8018BB00, 12, 5, 6, 0, 1400, 5, 12, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, -3, 8, { 4, 0 }, 0, 16, 0, { 0, 0, 0 } },
    /* 124 */ { (s8 *)s_text_8018BB0C, 12, 6, 3, 0, 330, 4, 7, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 8, -3, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 125 */ { (s8 *)s_text_8018BB18, 12, 3, 0, 0, 800, 3, 11, 0, 0, 0, 1,
        0, 0, 6, 0, -2, 0, 0, 0, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 126 */ { (s8 *)s_text_8018BB20, 12, 0, 0, 0, 550, 1, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 127 */ { (s8 *)s_text_8018BB28, 13, 0, 1, 0, 120, 5, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 128 */ { (s8 *)s_text_8018BB34, 13, 0, 2, 0, 320, 7, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 129 */ { (s8 *)s_text_8018BB3C, 13, 5, 3, 0, 430, 9, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, -3, 8, { 0, 0 }, 0, 16, 0, { 0, 0, 0 } },
    /* 130 */ { (s8 *)s_text_8018BB4C, 13, 5, 5, 0, 900, 13, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, -4, 10, { 0, 0 }, 0, 16, 0, { 0, 0, 0 } },
    /* 131 */ { (s8 *)s_text_8018BB58, 13, 6, 4, 0, 600, 10, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 8, -3, { 0, 0 }, 0, 4, 0, { 0, 0, 0 } },
    /* 132 */ { (s8 *)s_text_8018BB68, 13, 16, 6, 0, 20, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 133 */ { (s8 *)s_text_8018BB78, 24, 0, 1, 0, 750, 4, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 134 */ { (s8 *)s_text_8018BB84, 24, 5, 2, 0, 1250, 7, 0, 5, 0, 0, 0,
        4, 0, 0, 0, 0, 0, -1, 4, { 0, 0 }, 128, 16, 0, { 0, 0, 0 } },
    /* 135 */ { (s8 *)s_text_8018BB8C, 14, 0, 1, 0, 20, 0, 0, 0, 0, 0, 0,
        0, 2, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 136 */ { (s8 *)s_text_8018BB9C, 14, 0, 2, 0, 40, 0, 0, 0, 0, 0, 0,
        0, 5, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 137 */ { (s8 *)s_text_8018BBA4, 14, 1, 3, 0, 150, 0, 0, 0, 0, 0, 0,
        0, 8, -3, 0, 8, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 138 */ { (s8 *)s_text_8018BBB8, 14, 2, 3, 0, 150, 0, 0, 0, 0, 0, 0,
        0, 8, 0, -3, 0, 8, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 139 */ { (s8 *)s_text_8018BBC8, 14, 3, 3, 0, 150, 0, 0, 0, 0, 0, 0,
        0, 8, 8, 0, -3, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 140 */ { (s8 *)s_text_8018BBD8, 14, 4, 3, 0, 150, 0, 0, 0, 0, 0, 0,
        0, 8, 0, 8, 0, -3, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 141 */ { (s8 *)s_text_8018BBE4, 14, 5, 4, 0, 1900, 0, 0, 0, 0, 0, 0,
        0, 12, 0, 0, 0, 0, -12, 50, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 142 */ { (s8 *)s_text_8018BBF0, 15, 0, 1, 0, 70, 0, 0, 0, 0, 0, 0,
        0, 8, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 143 */ { (s8 *)s_text_8018BBFC, 15, 0, 3, 0, 350, 0, 0, 0, 0, 0, 0,
        0, 16, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 144 */ { (s8 *)s_text_8018BC0C, 15, 0, 2, 0, 180, 0, 0, 0, 0, 0, 0,
        0, 10, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 145 */ { (s8 *)s_text_8018BC1C, 15, 0, 4, 0, 250, 0, 3, 0, 0, 0, 0,
        0, 12, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 146 */ { (s8 *)s_text_8018BC2C, 15, 0, 7, 0, 260, 0, 0, 0, 0, 0, 0,
        0, 10, 0, 4, 0, 0, 0, 0, { 0, 0 }, 0, 0, 1, { 0, 0, 0 } },
    /* 147 */ { (s8 *)s_text_8018BC3C, 15, 1, 5, 0, 500, 0, 0, 0, 0, 0, 0,
        0, 12, -3, 0, 8, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 148 */ { (s8 *)s_text_8018BC4C, 15, 2, 6, 0, 500, 0, 0, 0, 0, 0, 0,
        0, 12, 2, -3, 0, 7, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 149 */ { (s8 *)s_text_8018BC64, 15, 4, 8, 0, 500, 0, 0, 0, 0, 0, 0,
        0, 12, 0, 8, 0, -3, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 150 */ { (s8 *)s_text_8018BC74, 15, 5, 9, 0, 1750, 0, 0, 0, 0, 0, 4,
        0, 15, 0, 0, 0, 0, -5, 15, { 0, 4 }, 0, 0, 4, { 0, 0, 0 } },
    /* 151 */ { (s8 *)s_text_8018BC84, 15, 6, 10, 0, 2100, 10, 251, 0, 0, 0, 0,
        0, 20, 0, 0, 0, 0, 10, -5, { 16, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 152 */ { (s8 *)s_text_8018BC90, 15, 3, 5, 0, 2250, 0, 0, 0, 0, 0, 0,
        0, 6, 2, 0, 0, 0, 0, 0, { 0, 0 }, 128, 0, 46, { 0, 0, 0 } },
    /* 153 */ { (s8 *)s_text_8018BCA4, 16, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 1, 0, 0, 0, 0, 0, 0, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 154 */ { (s8 *)s_text_8018BCB0, 16, 0, 2, 0, 20, 0, 0, 0, 2, 0, 2,
        0, 1, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 155 */ { (s8 *)s_text_8018BCBC, 16, 0, 2, 0, 60, 0, 0, 0, 0, 0, 0,
        0, 3, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 156 */ { (s8 *)s_text_8018BCD0, 16, 0, 3, 0, 150, 0, 0, 0, 0, 0, 0,
        0, 6, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 157 */ { (s8 *)s_text_8018BCE0, 16, 0, 2, 0, 50, 0, 0, 2, 0, 0, 0,
        0, 3, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 158 */ { (s8 *)s_text_8018BCF0, 16, 0, 3, 0, 200, 0, 0, 0, 0, 0, 0,
        0, 7, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 159 */ { (s8 *)s_text_8018BCFC, 16, 0, 2, 0, 120, 0, 0, 0, 0, 0, 0,
        0, 5, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 160 */ { (s8 *)s_text_8018BD08, 16, 1, 4, 0, 350, 0, 0, 0, 0, 0, 0,
        0, 8, -2, 0, 5, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 161 */ { (s8 *)s_text_8018BD18, 16, 2, 4, 0, 250, 0, 0, 0, 0, 0, 0,
        0, 8, 0, -3, 0, 8, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 162 */ { (s8 *)s_text_8018BD28, 16, 3, 4, 0, 250, 0, 0, 0, 0, 0, 0,
        0, 9, 8, 0, -3, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 163 */ { (s8 *)s_text_8018BD34, 16, 4, 4, 0, 350, 0, 0, 0, 0, 0, 0,
        0, 8, 0, 5, 0, -2, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 164 */ { (s8 *)s_text_8018BD40, 16, 5, 5, 0, 750, 0, 0, 0, 0, 0, 4,
        0, 12, 0, 0, 0, 0, -5, 10, { 64, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 165 */ { (s8 *)s_text_8018BD50, 16, 1, 6, 0, 1500, 0, 0, 13, 0, 0, 0,
        0, 11, -3, 0, 7, 0, 0, 0, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 166 */ { (s8 *)s_text_8018BD60, 16, 0, 0, 0, 150, 0, 0, 0, 0, 0, 0,
        0, 3, 0, 0, 0, 0, 0, 0, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 167 */ { (s8 *)s_text_8018BD74, 17, 0, 1, 0, 180, 0, 0, 0, 0, 0, 0,
        0, 8, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 168 */ { (s8 *)s_text_8018BD80, 17, 0, 2, 0, 210, 0, 0, 0, 0, 0, 0,
        0, 9, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 169 */ { (s8 *)s_text_8018BD8C, 17, 0, 3, 0, 250, 0, 3, 0, 0, 0, 0,
        0, 11, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 170 */ { (s8 *)s_text_8018BD98, 17, 0, 5, 0, 750, 0, 0, 4, 0, 0, 0,
        0, 13, 0, 0, 0, 0, 0, 0, { 0, 16 }, 0, 0, 0, { 0, 0, 0 } },
    /* 171 */ { (s8 *)s_text_8018BDA8, 17, 1, 4, 0, 900, 0, 0, 0, 0, 0, 0,
        0, 15, -4, 0, 10, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 172 */ { (s8 *)s_text_8018BDB8, 17, 2, 4, 0, 900, 0, 0, 0, 0, 0, 0,
        0, 15, 0, -4, 0, 10, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 173 */ { (s8 *)s_text_8018BDC8, 17, 3, 4, 0, 900, 0, 0, 0, 0, 0, 0,
        0, 15, 10, 0, -4, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 174 */ { (s8 *)s_text_8018BDD8, 17, 4, 4, 0, 900, 0, 0, 0, 0, 0, 0,
        0, 15, 0, 10, 0, -4, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 175 */ { (s8 *)s_text_8018BDE4, 17, 5, 6, 0, 1500, 0, 0, 0, 0, 0, 6,
        0, 18, 0, 0, 0, 0, -5, 12, { 0, 4 }, 0, 0, 0, { 0, 0, 0 } },
    /* 176 */ { (s8 *)s_text_8018BDF4, 17, 6, 5, 0, 1500, 0, 0, 0, 0, 0, 0,
        0, 17, 0, 0, 0, 0, 15, -5, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 177 */ { (s8 *)s_text_8018BE0C, 18, 0, 1, 0, 230, 0, 0, 0, 0, 0, 0,
        0, 11, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 178 */ { (s8 *)s_text_8018BE18, 18, 0, 2, 0, 420, 0, 3, 0, 0, 0, 0,
        0, 13, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 179 */ { (s8 *)s_text_8018BE24, 18, 0, 2, 0, 650, 0, 0, 0, 0, 0, 0,
        0, 15, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 180 */ { (s8 *)s_text_8018BE30, 18, 0, 3, 0, 800, 0, 0, 0, 0, 0, 0,
        0, 13, 0, 4, 0, 0, 0, 0, { 0, 0 }, 128, 0, 1, { 0, 0, 0 } },
    /* 181 */ { (s8 *)s_text_8018BE40, 18, 1, 3, 0, 1500, 0, 0, 0, 0, 0, 0,
        0, 17, -3, 0, 8, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 182 */ { (s8 *)s_text_8018BE4C, 18, 4, 3, 0, 1500, 0, 0, 0, 0, 0, 0,
        0, 17, 0, 8, 0, -3, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 183 */ { (s8 *)s_text_8018BE58, 18, 5, 4, 0, 1500, 0, 3, 0, 0, 0, 0,
        0, 18, 0, 0, 0, 0, -4, 10, { 0, 16 }, 0, 0, 0, { 0, 0, 0 } },
    /* 184 */ { (s8 *)s_text_8018BE64, 18, 6, 5, 0, 2250, 10, 251, 0, 0, 0, 0,
        0, 25, 0, 0, 0, 0, 8, -4, { 16, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 185 */ { (s8 *)s_text_8018BE70, 18, 6, 4, 0, 1900, 0, 0, 0, 0, 0, 0,
        0, 21, 0, 0, 0, 0, 15, -5, { 0, 64 }, 0, 0, 0, { 0, 0, 0 } },
    /* 186 */ { (s8 *)s_text_8018BE84, 18, 5, 5, 0, 2500, 0, 0, 0, 0, 0, 0,
        0, 20, 0, 0, 0, 0, -1, 3, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 187 */ { (s8 *)s_text_8018BE98, 18, 1, 4, 0, 1800, 0, 0, 0, 5, 0, 0,
        0, 18, -4, 0, 10, 0, 0, 0, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 188 */ { (s8 *)s_text_8018BEA4, 18, 0, 6, 0, 3200, 0, 0, 0, 0, 0, 0,
        0, 26, 0, 0, 0, 0, 0, 0, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 189 */ { (s8 *)s_text_8018BEB8, 18, 5, 0, 0, 2550, 10, 0, 0, 0, 0, 0,
        0, 23, 0, 0, 0, 0, -4, 10, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 190 */ { (s8 *)s_text_8018BEC4, 19, 0, 1, 0, 10, 0, 0, 0, 0, 0, 0,
        0, 1, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 191 */ { (s8 *)s_text_8018BED0, 19, 0, 2, 0, 30, 0, 0, 0, 0, 0, 0,
        0, 2, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 192 */ { (s8 *)s_text_8018BED8, 19, 0, 2, 0, 50, 0, 0, 0, 0, 0, 0,
        0, 2, 0, 0, 0, 0, -1, 5, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 193 */ { (s8 *)s_text_8018BEF0, 19, 0, 3, 0, 120, 0, 5, 0, 0, 0, 0,
        0, 3, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 194 */ { (s8 *)s_text_8018BF04, 19, 0, 3, 0, 300, 0, 8, 0, 0, 0, 0,
        0, 5, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 195 */ { (s8 *)s_text_8018BF18, 19, 1, 4, 0, 400, 0, 5, 0, 0, 0, 0,
        0, 4, -4, 0, 10, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 196 */ { (s8 *)s_text_8018BF2C, 19, 2, 4, 0, 400, 0, 5, 0, 0, 0, 0,
        0, 4, 0, -4, 0, 10, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 197 */ { (s8 *)s_text_8018BF44, 19, 2, 5, 0, 750, 0, 7, 0, 0, 0, 0,
        0, 5, 0, -5, 0, 15, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 198 */ { (s8 *)s_text_8018BF54, 19, 3, 4, 0, 400, 0, 5, 0, 0, 0, 0,
        0, 4, 10, 0, -4, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 199 */ { (s8 *)s_text_8018BF6C, 19, 4, 4, 0, 400, 0, 5, 0, 0, 0, 0,
        0, 4, 0, 10, 0, -4, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 200 */ { (s8 *)s_text_8018BF84, 19, 5, 4, 0, 750, 0, 7, 0, 0, 0, 5,
        0, 5, 0, 0, 0, 0, -4, 10, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 201 */ { (s8 *)s_text_8018BF94, 19, 5, 4, 0, 1000, 0, 10, 0, 0, 0, 0,
        0, 6, 0, 0, 0, 0, -5, 15, { 4, 0 }, 0, 0, 2, { 0, 0, 0 } },
    /* 202 */ { (s8 *)s_text_8018BFA4, 19, 6, 4, 0, 1000, 0, 10, 0, 0, 0, 5,
        0, 6, 0, 0, 0, 0, 15, -5, { 4, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 203 */ { (s8 *)s_text_8018BFBC, 19, 6, 5, 0, 1750, 0, 8, 0, 0, 0, 2,
        0, 5, 0, 0, 0, 0, 50, -17, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 204 */ { (s8 *)s_text_8018BFCC, 19, 6, 5, 0, 10, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 205 */ { (s8 *)s_text_8018BFDC, 20, 0, 1, 0, 10, 0, 0, 0, 0, 0, 0,
        0, 1, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 206 */ { (s8 *)s_text_8018BFEC, 20, 0, 2, 0, 30, 0, 0, 0, 0, 0, 0,
        0, 2, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 207 */ { (s8 *)s_text_8018BFFC, 20, 0, 3, 0, 80, 0, 3, 0, 0, 0, 0,
        0, 2, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 208 */ { (s8 *)s_text_8018C00C, 20, 0, 3, 0, 250, 0, 5, 0, 0, 0, 0,
        0, 4, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 209 */ { (s8 *)s_text_8018C018, 20, 0, 3, 0, 2500, 0, 5, 0, 0, 0, 0,
        0, 3, 0, 0, 0, 0, 2, 5, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 210 */ { (s8 *)s_text_8018C02C, 20, 1, 4, 0, 400, 0, 7, 0, 0, 0, 0,
        0, 5, -2, 0, 6, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 211 */ { (s8 *)s_text_8018C03C, 20, 2, 4, 0, 400, 0, 7, 0, 0, 0, 0,
        0, 5, 0, -2, 0, 6, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 212 */ { (s8 *)s_text_8018C048, 20, 3, 4, 0, 400, 0, 7, 0, 0, 0, 0,
        0, 5, 6, 0, -2, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 213 */ { (s8 *)s_text_8018C058, 20, 4, 4, 0, 400, 0, 7, 0, 0, 0, 0,
        0, 5, 0, 6, 0, -2, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 214 */ { (s8 *)s_text_8018C064, 20, 5, 4, 0, 1750, 0, 8, 0, 0, 0, 0,
        0, 7, 0, 0, 0, 0, -3, 8, { 1, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 215 */ { (s8 *)s_text_8018C070, 20, 6, 4, 0, 1500, 251, 15, 0, 0, 0, 0,
        -2, 8, 0, 0, 0, 0, 8, -3, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 216 */ { (s8 *)s_text_8018C07C, 20, 0, 0, 0, 10, 0, 0, 0, 0, 0, 0,
        0, 2, 0, 0, 0, 0, 0, 0, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 217 */ { (s8 *)s_text_8018C08C, 20, 0, 0, 0, 200, 0, 0, 0, 0, 0, 0,
        0, 3, 0, 0, 0, 0, 0, 0, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 218 */ { (s8 *)s_text_8018C0A0, 20, 0, 0, 0, 150, 0, 0, 0, 0, 0, 0,
        0, 3, 0, 0, 0, 0, 0, 0, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 219 */ { (s8 *)s_text_8018C0B0, 20, 0, 0, 0, 500, 0, 0, 0, 0, 0, 0,
        0, 4, 0, 0, 0, 0, 0, 0, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 220 */ { (s8 *)s_text_8018C0BC, 21, 0, 1, 0, 30, 0, 0, 0, 0, 0, 0,
        0, 2, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 221 */ { (s8 *)s_text_8018C0C8, 21, 0, 1, 0, 50, 0, 0, 0, 0, 0, 0,
        0, 2, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 222 */ { (s8 *)s_text_8018C0D4, 21, 0, 2, 0, 120, 0, 0, 0, 0, 0, 0,
        0, 4, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 223 */ { (s8 *)s_text_8018C0DC, 21, 0, 2, 0, 170, 0, 1, 0, 0, 0, 0,
        0, 5, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 224 */ { (s8 *)s_text_8018C0E8, 21, 0, 2, 0, 260, 0, 0, 0, 0, 0, 0,
        0, 4, 0, 4, 0, 0, 0, 0, { 0, 0 }, 0, 0, 1, { 0, 0, 0 } },
    /* 225 */ { (s8 *)s_text_8018C0F4, 21, 1, 3, 0, 410, 0, 0, 0, 0, 0, 0,
        0, 6, -2, 0, 8, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 226 */ { (s8 *)s_text_8018C10C, 21, 5, 3, 0, 700, 0, 0, 0, 0, 0, 2,
        0, 7, 0, 0, 0, 0, -4, 10, { 0, 4 }, 0, 0, 2, { 0, 0, 0 } },
    /* 227 */ { (s8 *)s_text_8018C118, 21, 6, 4, 0, 1200, 5, 251, 0, 0, 0, 0,
        -2, 8, 0, 0, 0, 0, 10, -5, { 16, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 228 */ { (s8 *)s_text_8018C124, 21, 6, 5, 0, 1550, 20, 0, 241, 5, 0, 0,
        0, 6, 0, 0, 0, 0, 3, -1, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 229 */ { (s8 *)s_text_8018C13C, 21, 0, 0, 0, 150, 0, 0, 0, 0, 0, 0,
        0, 4, 0, 0, 0, 0, 0, 2, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 230 */ { (s8 *)s_text_8018C148, 21, 5, 0, 0, 2550, 0, 0, 0, 0, 0, 0,
        0, 8, 0, 0, 0, 0, -2, 8, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 231 */ { (s8 *)s_text_8018C154, 22, 0, 1, 0, 40, 0, 0, 0, 0, 0, 0,
        0, 2, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 232 */ { (s8 *)s_text_8018C160, 22, 0, 1, 0, 20, 0, 0, 0, 0, 0, 2,
        0, 1, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 233 */ { (s8 *)s_text_8018C16C, 22, 0, 1, 0, 40, 0, 0, 0, 0, 0, 0,
        0, 2, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 234 */ { (s8 *)s_text_8018C178, 22, 0, 1, 0, 50, 0, 0, 0, 1, 0, 0,
        0, 2, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 235 */ { (s8 *)s_text_8018C184, 22, 0, 1, 0, 60, 0, 0, 0, 0, 0, 0,
        2, 1, 0, 0, 0, 0, -1, 3, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 236 */ { (s8 *)s_text_8018C198, 22, 0, 1, 0, 100, 0, 4, 0, 0, 0, 0,
        0, 2, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 237 */ { (s8 *)s_text_8018C1A4, 22, 0, 2, 0, 180, 0, 0, 2, 0, 0, 2,
        0, 3, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 238 */ { (s8 *)s_text_8018C1B0, 22, 2, 2, 0, 250, 0, 0, 0, 0, 0, 0,
        0, 3, 0, -2, 0, 5, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 239 */ { (s8 *)s_text_8018C1C0, 22, 4, 2, 0, 250, 0, 0, 0, 0, 0, 0,
        0, 3, 0, 5, 0, -2, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 240 */ { (s8 *)s_text_8018C1D0, 22, 5, 2, 0, 550, 0, 4, 0, 0, 0, 0,
        0, 4, 0, 0, 0, 0, -4, 8, { 64, 0 }, 0, 0, 8, { 0, 0, 0 } },
    /* 241 */ { (s8 *)s_text_8018C1E0, 22, 1, 3, 0, 950, 0, 0, 0, 10, 0, 0,
        2, 5, -1, 0, 4, 0, 0, 0, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 242 */ { (s8 *)s_text_8018C1EC, 22, 0, 3, 0, 300, 0, 0, 0, 0, 0, 0,
        0, 1, 0, 0, 0, 0, 0, 0, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 243 */ { (s8 *)s_text_8018C1F8, 23, 8, 1, 0, 100, 0, 1, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 244 */ { (s8 *)s_text_8018C204, 23, 1, 2, 0, 200, 0, 4, 0, 0, 0, 0,
        0, 0, -1, 0, 4, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 245 */ { (s8 *)s_text_8018C214, 23, 2, 2, 0, 200, 0, 4, 0, 0, 0, 0,
        0, 0, 0, -1, 0, 4, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 246 */ { (s8 *)s_text_8018C224, 23, 3, 2, 0, 200, 0, 4, 0, 0, 0, 0,
        0, 0, 4, 0, -1, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 247 */ { (s8 *)s_text_8018C234, 23, 4, 2, 0, 200, 0, 4, 0, 0, 0, 0,
        0, 0, 0, 4, 0, -1, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 248 */ { (s8 *)s_text_8018C244, 23, 6, 2, 0, 300, 0, 5, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 4, -1, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 249 */ { (s8 *)s_text_8018C254, 23, 7, 3, 0, 50000, 254, 10, 0, 0, 0, 0,
        0, 0, -5, 0, 10, 0, 0, 0, { 4, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 250 */ { (s8 *)s_text_8018C25C, 23, 7, 3, 0, 50000, 254, 10, 0, 0, 0, 0,
        0, 0, 0, -5, 0, 10, 0, 0, { 4, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 251 */ { (s8 *)s_text_8018C26C, 23, 7, 3, 0, 50000, 254, 10, 0, 0, 0, 0,
        0, 0, 10, 0, -5, 0, 0, 0, { 4, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 252 */ { (s8 *)s_text_8018C27C, 23, 7, 3, 0, 50000, 254, 10, 0, 0, 0, 0,
        0, 0, 0, 10, 0, -5, 0, 0, { 4, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 253 */ { (s8 *)s_text_8018C288, 25, 0, 1, 0, 40, 0, 4, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 254 */ { (s8 *)s_text_8018C290, 25, 0, 2, 0, 250, 246, 10, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 255 */ { (s8 *)s_text_8018C2A8, 25, 0, 3, 0, 2550, 0, 0, 0, 0, 0, 0,
        5, 20, 20, 20, 20, 20, 20, 20, { 85, 84 }, 0, 0, 0, { 0, 0, 0 } },
    /* 256 */ { (s8 *)s_text_8018C2B4, 25, 1, 2, 0, 250, 0, 3, 0, 0, 0, 0,
        0, 0, -3, 0, 8, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 257 */ { (s8 *)s_text_8018C2C8, 25, 2, 2, 0, 250, 3, 0, 0, 0, 0, 0,
        0, 0, 0, -3, 0, 8, 0, 0, { 0, 0 }, 0, 0, 1, { 0, 0, 0 } },
    /* 258 */ { (s8 *)s_text_8018C2E0, 25, 3, 2, 0, 250, 5, 0, 0, 0, 0, 0,
        0, 0, 8, 0, -3, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 259 */ { (s8 *)s_text_8018C2EC, 25, 4, 2, 0, 250, 0, 5, 0, 0, 0, 0,
        0, 0, 0, 8, 0, -3, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 260 */ { (s8 *)s_text_8018C2F8, 25, 5, 1, 0, 50, 0, 3, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 2, { 0, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 261 */ { (s8 *)s_text_8018C300, 25, 5, 2, 0, 600, 0, 6, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, -4, 10, { 0, 0 }, 0, 0, 4, { 0, 0, 0 } },
    /* 262 */ { (s8 *)s_text_8018C310, 25, 5, 3, 0, 1600, 0, 12, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, -5, 15, { 1, 0 }, 0, 0, 0, { 0, 0, 0 } },
    /* 263 */ { (s8 *)s_text_8018C328, 25, 6, 2, 0, 1350, 250, 13, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 8, -6, { 0, 64 }, 0, 0, 0, { 0, 0, 0 } },
    /* 264 */ { (s8 *)s_text_8018C33C, 25, 5, 2, 0, 2700, 0, 0, 0, 0, 0, 0,
        0, 1, 0, 0, 0, 0, 0, 2, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 265 */ { (s8 *)s_text_8018C350, 25, 0, 2, 0, 3300, 0, 0, 0, 0, 0, 0,
        0, 2, 0, 0, 0, 0, 0, 0, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 266 */ { (s8 *)s_text_8018C35C, 25, 0, 3, 0, 550, 0, 0, 0, 0, 0, 0,
        0, 3, 5, 5, 5, 5, 0, 0, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 267 */ { (s8 *)s_text_8018C368, 25, 0, 0, 0, 170, 0, 0, 0, 0, 0, 0,
        5, 0, 0, 0, 0, 0, 1, 0, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 268 */ { (s8 *)s_text_8018C378, 25, 5, 0, 0, 1500, 0, 4, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 8, -3, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 269 */ { (s8 *)s_text_8018C384, 25, 0, 0, 0, 300, 0, 0, 0, 0, 0, 0,
        0, 1, 0, 0, 0, 0, 0, 0, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 270 */ { (s8 *)s_text_8018C390, 25, 6, 0, 0, 1300, 0, 4, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, -3, 8, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 271 */ { (s8 *)s_text_8018C3A0, 25, 6, 0, 0, 2100, 0, 6, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, -4, 10, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 272 */ { (s8 *)s_text_8018C3B4, 25, 0, 3, 0, 40, 0, 0, 0, 0, 0, 0,
        0, 3, 0, 0, 0, 0, 0, 0, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 273 */ { (s8 *)s_text_8018C3C4, 25, 0, 0, 0, 120, 0, 0, 0, 0, 0, 0,
        0, 1, 0, 0, 0, 0, 0, 0, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 274 */ { (s8 *)s_text_8018C3D8, 25, 0, 0, 0, 400, 0, 0, 0, 0, 0, 0,
        0, 2, 0, 0, 0, 0, 0, 0, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 275 */ { (s8 *)s_text_8018C3EC, 25, 0, 0, 0, 30, 0, 0, 0, 0, 0, 1,
        0, 1, 0, 0, 0, 0, 0, 0, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 276 */ { (s8 *)s_text_8018C3F8, 25, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0,
        0, 3, 0, 0, 0, 0, 0, 0, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
    /* 277 */ { (s8 *)s_text_8018C400, 25, 0, 0, 0, 80, 0, 0, 0, 0, 0, 0,
        0, 4, 0, 0, 0, 0, 0, 0, { 0, 0 }, 128, 0, 0, { 0, 0, 0 } },
};

const ItemRecord D_8018E6CC[] = {
    { (s8 *)g_random_name_resource_keys.text_801906BC, { 255, 255 }, 0, { 0, 0, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_801906B0, { 0, 0 }, 10, { 1, 7, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_801906A4, { 0, 0 }, 50, { 1, 7, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_80190698, { 0, 0 }, 120, { 2, 7, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_8019068C, { 0, 0 }, 80, { 2, 7, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_80190680, { 0, 0 }, 200, { 2, 7, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_80190670, { 0, 0 }, 500, { 1, 7, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_80190654, { 0, 0 }, 1500, { 1, 7, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_80190648, { 2, 0 }, 150, { 2, 4, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_80190630, { 1, 0 }, 2550, { 1, 7, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_80190624, { 1, 0 }, 2550, { 1, 7, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_80190614, { 1, 0 }, 2550, { 1, 7, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_801905FC, { 1, 0 }, 2550, { 1, 7, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_801905E4, { 1, 0 }, 2550, { 1, 7, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_801905D4, { 1, 0 }, 2550, { 1, 7, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_801905BC, { 1, 0 }, 2550, { 1, 7, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_801905A4, { 1, 0 }, 2550, { 1, 7, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_8019058C, { 1, 0 }, 2550, { 1, 7, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_8019057C, { 1, 0 }, 2550, { 1, 7, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_80190564, { 1, 0 }, 2550, { 1, 7, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_80190554, { 1, 0 }, 2550, { 2, 7, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_80190540, { 2, 1 }, 300, { 0, 2, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_80190534, { 2, 1 }, 600, { 0, 2, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_80190520, { 2, 1 }, 2000, { 3, 2, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_80190510, { 3, 0 }, 10, { 0, 0, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_80190500, { 3, 0 }, 10, { 0, 0, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_801904EC, { 3, 0 }, 10, { 0, 0, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_801904D8, { 3, 0 }, 10, { 0, 0, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_801904C0, { 3, 0 }, 10, { 0, 0, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_801904A8, { 3, 0 }, 10, { 0, 0, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_80190490, { 3, 0 }, 10, { 0, 0, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_80190484, { 3, 0 }, 10, { 0, 0, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_8019046C, { 4, 1 }, 10, { 0, 0, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_80190460, { 4, 1 }, 450, { 0, 0, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_80190450, { 4, 1 }, 2000, { 0, 0, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_8019043C, { 4, 1 }, 640, { 0, 0, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_80190428, { 4, 1 }, 10, { 0, 0, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_80190410, { 4, 1 }, 10, { 0, 0, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_801903F8, { 4, 1 }, 10, { 0, 0, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_801903E4, { 4, 1 }, 10, { 0, 0, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_801903D0, { 4, 1 }, 10, { 0, 0, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_801903BC, { 4, 1 }, 10, { 0, 0, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_801903A8, { 4, 1 }, 10, { 0, 0, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_80190394, { 4, 1 }, 10, { 0, 0, 0, 0 } },
    { (s8 *)g_random_name_resource_keys.text_80190380, { 4, 1 }, 10, { 0, 0, 0, 0 } },
};
static const u32 s_padding_8018E8E8[2] = { 0 };

/* Fixed character names. The class-indexed view starts 81 pointers early. */
static const char s_text_8018E8F0[8] = "Magnus";
static const char s_text_8018E8F8[4] = "Dio";
static const char s_text_8018E8FC[8] = "Leia";
static const char s_text_8018E904[8] = "Destin";
static const char s_text_8018E90C[12] = "Debonair";
static const char s_text_8018E918[8] = "Gilbert";
static const char s_text_8018E920[8] = "Aisha";
static const char s_text_8018E928[8] = "Saradin";
static const char s_text_8018E930[4] = "Vad";
static const char s_text_8018E934[8] = "Europea";
static const char s_text_8018E93C[8] = "Biske";
static const char s_text_8018E944[12] = "Ankiseth";
static const char s_text_8018E950[8] = "Yumil";
static const char s_text_8018E958[8] = "Amrius";
static const char s_text_8018E960[8] = "Procus";
static const char s_text_8018E968[8] = "Richard";
static const char s_text_8018E970[8] = "Baldwin";
static const char s_text_8018E978[8] = "Thamuz";
static const char s_text_8018E980[8] = "Pruflas";
static const char s_text_8018E988[12] = "Amazeroth";
static const char s_text_8018E994[8] = "Vapula";
static const char s_text_8018E99C[12] = "Godeslas";
static const char s_text_8018E9A8[8] = "Kerikov";
static const char s_text_8018E9B0[8] = "Silvis";
static const char s_text_8018E9B8[8] = "Xevec";
static const char s_text_8018E9C0[8] = "Rhade";
static const char s_text_8018E9C8[20] = "Knight of Danika";
static const char s_text_8018E9DC[8] = "Troi";
static const char s_text_8018E9E4[8] = "Asnabel";
static const char s_text_8018E9EC[8] = "Katreda";
static const char s_text_8018E9F4[8] = "Liedel";
static const char s_text_8018E9FC[8] = "Sheen";
static const char s_text_8018EA04[8] = "Meredia";
static const char s_text_8018EA0C[8] = "Paul";
static const char s_text_8018EA14[8] = "Carth";
static const char s_text_8018EA1C[8] = "Hugo";
static const char s_text_8018EA24[12] = "Frederick";
static const char s_text_8018EA30[8] = "Odiron";
static const char s_text_8018EA38[8] = "Mari";
static const char s_text_8018EA40[8] = "Zeda";
static const char s_text_8018EA48[8] = "Danika";
static const char s_text_8018EA50[8] = "Lurud";
static const char s_text_8018EA58[8] = "Stabilo";
static const char s_text_8018EA60[4] = "Qad";
static const char s_text_8018EA64[12] = "Efeminette";
static const char s_text_8018EA70[8] = "Zhontac";
static const char s_text_8018EA78[8] = "Valna";
static const char s_text_8018EA80[8] = "Makisi";
static const char s_text_8018EA88[8] = "Ariosh";
static const char s_text_8018EA90[8] = "Nagate";
static const char s_text_8018EA98[8] = "Tuzt";
static const char s_text_8018EAA0[8] = "Robert";
static const char s_text_8018EAA8[8] = "Giolse";
static const char s_text_8018EAB0[8] = "Ujeanne";
static const char s_text_8018EAB8[8] = "Jeal";
static const char s_text_8018EAC0[12] = "Fourierre";
static const char s_text_8018EACC[8] = "Eudika";
static const char s_text_8018EAD4[12] = "Dekarabia";
static const char s_text_8018EAE0[8] = "Kageiye";
static const char s_text_8018EAE8[8] = "Rugale";
static const char s_text_8018EAF0[12] = "Diomedes";
static const char s_text_8018EAFC[12] = "Mylmurre";
static const char s_text_8018EB08[12] = "Reucharle";
static const char s_text_8018EB14[8] = "Frohm";
static const char s_text_8018EB1C[8] = "Vesalus";
static const char s_text_8018EB24[12] = "Ruolanair";
static const char s_text_8018EB30[8] = "Deneb";
static const char s_text_8018EB38[12] = "Grozz Nuy";

static const u8 *const s_unique_names[] = {
    (const u8 *)s_text_8018E8F0, (const u8 *)s_text_8018E8F0,
    (const u8 *)s_text_8018E8F0, (const u8 *)s_text_8018E8F8,
    (const u8 *)s_text_8018E8F8, (const u8 *)s_text_8018E8FC,
    (const u8 *)s_text_8018E8FC, (const u8 *)s_text_8018E904,
    (const u8 *)s_text_8018E90C, (const u8 *)s_text_8018E918,
    (const u8 *)s_text_8018E920, (const u8 *)s_text_8018E928,
    (const u8 *)s_text_8018E930, (const u8 *)s_text_8018E934,
    (const u8 *)s_text_8018E93C, (const u8 *)s_text_8018E93C,
    (const u8 *)s_text_8018E944, (const u8 *)s_text_8018E950,
    (const u8 *)s_text_8018E958, (const u8 *)s_text_8018E958,
    (const u8 *)s_text_8018E960, (const u8 *)s_text_8018E968,
    (const u8 *)s_text_8018E970, (const u8 *)s_text_8018E978,
    (const u8 *)s_text_8018E980, (const u8 *)s_text_8018E988,
    (const u8 *)s_text_8018E994, (const u8 *)s_text_8018E99C,
    (const u8 *)s_text_8018E9A8, (const u8 *)s_text_8018E9B0,
    (const u8 *)s_text_8018E9B8, (const u8 *)s_text_8018E9C0,
    (const u8 *)s_text_8018E9C8, (const u8 *)g_random_name_resource_keys.text_801906C4,
    (const u8 *)g_random_name_resource_keys.text_801906C4, (const u8 *)g_random_name_resource_keys.text_801906C4,
    (const u8 *)s_text_8018E9DC, (const u8 *)s_text_8018E9E4,
    (const u8 *)s_text_8018E9EC, (const u8 *)s_text_8018E9F4,
    (const u8 *)s_text_8018E9FC, (const u8 *)s_text_8018EA04,
    (const u8 *)s_text_8018EA0C, (const u8 *)s_text_8018EA14,
    (const u8 *)s_text_8018EA1C, (const u8 *)s_text_8018EA24,
    (const u8 *)s_text_8018EA30, (const u8 *)s_text_8018EA38,
    (const u8 *)s_text_8018EA40, (const u8 *)g_random_name_resource_keys.text_801906C4,
    (const u8 *)g_random_name_resource_keys.text_801906C4, (const u8 *)g_random_name_resource_keys.text_801906C4,
    (const u8 *)g_random_name_resource_keys.text_801906C4, (const u8 *)s_text_8018EA48,
    (const u8 *)s_text_8018EA48, (const u8 *)s_text_8018EA48,
    (const u8 *)s_text_8018EA50, (const u8 *)s_text_8018EA58,
    (const u8 *)s_text_8018EA60, (const u8 *)s_text_8018EA64,
    (const u8 *)s_text_8018EA70, (const u8 *)s_text_8018EA78,
    (const u8 *)s_text_8018EA80, (const u8 *)s_text_8018EA88,
    (const u8 *)s_text_8018EA90, (const u8 *)s_text_8018EA98,
    (const u8 *)s_text_8018EAA0, (const u8 *)s_text_8018EAA8,
    (const u8 *)s_text_8018EAB0, (const u8 *)s_text_8018EAB8,
    (const u8 *)s_text_8018EAC0, (const u8 *)s_text_8018EACC,
    (const u8 *)s_text_8018EAD4, (const u8 *)s_text_8018EAE0,
    (const u8 *)s_text_8018EAE8, (const u8 *)s_text_8018EAF0,
    (const u8 *)s_text_8018EAFC, (const u8 *)s_text_8018EB08,
    (const u8 *)s_text_8018EB14, (const u8 *)s_text_8018EB1C,
    (const u8 *)s_text_8018EA48, (const u8 *)s_text_8018EB24,
    (const u8 *)s_text_8018EB30, (const u8 *)s_text_8018EB38,
    (const u8 *)g_random_name_resource_keys.text_801906C4, (const u8 *)g_random_name_resource_keys.text_801906C4,
    (const u8 *)g_random_name_resource_keys.text_801906C4, (const u8 *)g_random_name_resource_keys.text_801906C4,
    (const u8 *)g_random_name_resource_keys.text_801906C4, (const u8 *)g_random_name_resource_keys.text_801906C4,
    (const u8 *)g_random_name_resource_keys.text_801906C4, (const u8 *)g_random_name_resource_keys.text_801906C4,
    (const u8 *)g_random_name_resource_keys.text_801906C4, (const u8 *)g_random_name_resource_keys.text_801906C4,
    (const u8 *)g_random_name_resource_keys.text_801906C4, (const u8 *)g_random_name_resource_keys.text_801906C4,
    (const u8 *)g_random_name_resource_keys.text_801906C4, (const u8 *)g_random_name_resource_keys.text_801906C4,
    (const u8 *)g_random_name_resource_keys.text_801906C4, (const u8 *)g_random_name_resource_keys.text_801906C4,
    (const u8 *)g_random_name_resource_keys.text_801906C4, (const u8 *)g_random_name_resource_keys.text_801906C4,
    (const u8 *)s_text_8018EA30,
};
