#ifndef OB64_GAME_RESIDENT_NAMES_H
#define OB64_GAME_RESIDENT_NAMES_H

#include "common/types.h"

typedef struct { u32 key[3]; } NameResourceKeys;

/* The retained tail following the inventory switch starts with the three
 * resource keys. Each text field includes its terminator and word padding. */
typedef struct ResidentNames {
    NameResourceKeys resources;
    char text_8018FEB8[4];
    char text_8018FEBC[20]; /* Death Bahamut */
    char text_8018FED0[8]; /* Danika */
    char text_8018FED8[20]; /* Danika(normal) */
    char text_8018FEEC[20]; /* Commoner(female) */
    char text_8018FF00[20]; /* Commoner(male) */
    char text_8018FF14[12]; /* Elderly Man */
    char text_8018FF20[8]; /* Barkeep */
    char text_8018FF28[8]; /* Daemon */
    char text_8018FF30[20]; /* Knight Templar */
    char text_8018FF44[12]; /* Gatekeeper */
    char text_8018FF50[20]; /* Superior Knight */
    char text_8018FF64[8]; /* Vanity */
    char text_8018FF6C[20]; /* Temple Command */
    char text_8018FF80[16]; /* Death Templar */
    char text_8018FF90[16]; /* Flail Monarch */
    char text_8018FFA0[16]; /* Special Class */
    char text_8018FFB0[12]; /* Dark Prince */
    char text_8018FFBC[12]; /* Overlord */
    char text_8018FFC8[12]; /* Solidblade */
    char text_8018FFD4[12]; /* Grappler */
    char text_8018FFE0[8]; /* Warlock */
    char text_8018FFE8[8]; /* Lord */
    char text_8018FFF0[12]; /* Rune Knight */
    char text_8018FFFC[16]; /* Blaze Knight */
    char text_8019000C[8]; /* Warrior */
    char text_80190014[8]; /* General */
    char text_8019001C[12]; /* Vanguard */
    char text_80190028[12]; /* Gladiator */
    char text_80190034[12]; /* Baldr Golem */
    char text_80190040[12]; /* Stone Golem */
    char text_8019004C[8]; /* Golem */
    char text_80190054[8]; /* Giant */
    char text_8019005C[12]; /* Cerberus */
    char text_80190068[12]; /* Hellhound */
    char text_80190074[8]; /* Sphinx */
    char text_8019007C[12]; /* Cockatrice */
    char text_80190088[12]; /* Opinincus */
    char text_80190094[8]; /* Griffin */
    char text_8019009C[8]; /* Wyvern */
    char text_801900A4[8]; /* Wyrm */
    char text_801900AC[8]; /* Tiamat */
    char text_801900B4[8]; /* Bahamut */
    char text_801900BC[8]; /* Hydra */
    char text_801900C4[12]; /* Ahzi Dahaka */
    char text_801900D0[12]; /* Flarebrass */
    char text_801900DC[16]; /* Quetzalcoatl */
    char text_801900EC[16]; /* Black Dragon */
    char text_801900FC[20]; /* Platinum Dragon */
    char text_80190110[12]; /* Blue Dragon */
    char text_8019011C[16]; /* Earth Dragon */
    char text_8019012C[12]; /* Red Dragon */
    char text_80190138[20]; /* Thunder Dragon */
    char text_8019014C[16]; /* Young Dragon */
    char text_8019015C[8]; /* Ogre */
    char text_80190164[8]; /* Saturos */
    char text_8019016C[8]; /* Goblin */
    char text_80190174[8]; /* Gremlin */
    char text_8019017C[8]; /* Faerie */
    char text_80190184[12]; /* Pumpkinhead */
    char text_80190190[8]; /* Gorgon */
    char text_80190198[8]; /* Ghost */
    char text_801901A0[12]; /* Skeleton */
    char text_801901AC[8]; /* Zombie */
    char text_801901B4[8]; /* Vampire */
    char text_801901BC[12]; /* Werewolf */
    char text_801901C8[8]; /* Raven */
    char text_801901D0[8]; /* Vultan */
    char text_801901D8[8]; /* Hawkman */
    char text_801901E0[8]; /* Lich */
    char text_801901E8[8]; /* Seraph */
    char text_801901F0[16]; /* Angel Knight */
    char text_80190200[12]; /* Centurion */
    char text_8019020C[12]; /* Princess */
    char text_80190218[8]; /* Priest */
    char text_80190220[8]; /* Siren */
    char text_80190228[8]; /* Freya */
    char text_80190230[20]; /* Dragon Master */
    char text_80190244[8]; /* Diana */
    char text_8019024C[12]; /* Archmage */
    char text_80190258[16]; /* Ninja Master */
    char text_80190268[12]; /* Enchanter */
    char text_80190274[16]; /* Beast Master */
    char text_80190284[12]; /* Cataphract */
    char text_80190290[16]; /* Sword Master */
    char text_801902A0[16]; /* Black Knight */
    char text_801902B0[8]; /* Dragoon */
    char text_801902B8[8]; /* Paladin */
    char text_801902C0[8]; /* Cleric */
    char text_801902C8[12]; /* Sorceress */
    char text_801902D4[8]; /* Witch */
    char text_801902DC[12]; /* Valkyrie */
    char text_801902E8[16]; /* Dragon Tamer */
    char text_801902F8[8]; /* Archer */
    char text_80190300[8]; /* Wizard */
    char text_80190308[8]; /* Ninja */
    char text_80190310[12]; /* Doll Master */
    char text_8019031C[12]; /* Beast Tamer */
    char text_80190328[8]; /* Phalanx */
    char text_80190330[8]; /* Fencer */
    char text_80190338[12]; /* Berserker */
    char text_80190344[8]; /* Knight */
    char text_8019034C[8]; /* Amazon */
    char text_80190354[12]; /* Lycanthrope */
    char text_80190360[8]; /* Fighter */
    char text_80190368[8]; /* Soldier */
    char text_80190370[8]; /* None */
    char text_80190378[4];
    char text_8019037C[4];
    char text_80190380[20]; /* Pedra of Bane */
    char text_80190394[20]; /* Pedra of Virtue */
    char text_801903A8[20]; /* Pedra of Water */
    char text_801903BC[20]; /* Pedra of Earth */
    char text_801903D0[20]; /* Pedra of Flame */
    char text_801903E4[20]; /* Pedra of Wind */
    char text_801903F8[24]; /* Letter from Gelda */
    char text_80190410[24]; /* Package for Gelda */
    char text_80190428[20]; /* Dark Invitation */
    char text_8019043C[20]; /* Dragon's Scale */
    char text_80190450[16]; /* Bolt of Silk */
    char text_80190460[12]; /* Condrite */
    char text_8019046C[24]; /* Letter from Father */
    char text_80190484[12]; /* Charge Horn */
    char text_80190490[24]; /* Mastaba's Barrier */
    char text_801904A8[24]; /* Manual of Warfare */
    char text_801904C0[24]; /* Figurine of Sleipnir */
    char text_801904D8[20]; /* Censer of Repose */
    char text_801904EC[20]; /* Marching Baton */
    char text_80190500[16]; /* Ansate Cross */
    char text_80190510[16]; /* Medal of Vigor */
    char text_80190520[20]; /* Love and Peace */
    char text_80190534[12]; /* Dowsing Rod */
    char text_80190540[20]; /* Silver Hourglass */
    char text_80190554[16]; /* Flag of Unity */
    char text_80190564[24]; /* Goblet of Destiny */
    char text_8019057C[16]; /* Urn of Chaos */
    char text_8019058C[24]; /* Scroll of Discipline */
    char text_801905A4[24]; /* Crystal of Precision */
    char text_801905BC[24]; /* Stone of Quickness */
    char text_801905D4[16]; /* Mirror of Soul */
    char text_801905E4[24]; /* Crown of Intellect */
    char text_801905FC[24]; /* Bracer of Protection */
    char text_80190614[16]; /* Sword Emblem */
    char text_80190624[12]; /* Cup of Life */
    char text_80190630[24]; /* Champion Statuette */
    char text_80190648[12]; /* Quit Gate */
    char text_80190654[28]; /* Altar of Resurrection */
    char text_80190670[16]; /* Revive Stone */
    char text_80190680[12]; /* Angel Fruit */
    char text_8019068C[12]; /* Power Fruit */
    char text_80190698[12]; /* Heal Pack */
    char text_801906A4[12]; /* Heal Seed */
    char text_801906B0[12]; /* Heal Leaf */
    char text_801906BC[8]; /* None */
    char text_801906C4[4];
} ResidentNames;

typedef char ResidentNames_size[(sizeof(ResidentNames) == 0x81C) ? 1 : -1];
extern const ResidentNames g_random_name_resource_keys;

#endif
