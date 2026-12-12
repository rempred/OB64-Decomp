#include "game/army_org.h"
#include "game/character_record.h"
#include "game/scenario_item_effect.h"

extern CharacterRecord56 D_80193BC0_copy[];
extern u16 g_player_soldier_hp_table[];
extern u8 D_80191010[];

unsigned char D_8016DEC4(int, int);
s32 func_000bba9c(void *entry);
u8 class_get_leadership(s32 primary_class, s32 secondary_class);
u8 func_000bea90(u8 squad);
s32 event_flag_test(s16 flag);

u16 func_000c3f50(u16 squad_index)
{
    s32 slot;
    s32 count;
    ArmyOrgSquad *squad = &ARMY_ORG_WORKSPACE->squads[squad_index];
    for (slot = 0, count = 0; slot < ARMY_ORG_SQUAD_FORMATION_SLOTS; slot++) {
        u8 member = squad->members[slot];
        if (member != ARMY_ORG_EMPTY_SLOT) {
            CharacterRecord *character = &D_80193BC0_copy[member].record;
            u8 *flags = &ARMY_ORG_WORKSPACE->members[member].flags;
            u8 primary_class = character->primary_class_id;
            u8 secondary_class = character->secondary_class_id;
            if (member >= PLAYER_CHARACTER_TABLE_COUNT || D_8016DEC4(primary_class, secondary_class) == 0) {
                *flags |= 0x80;
            } else {
                count++;
                *flags &= 0x7F;
            }
        }
    }
    return count;
}

u16 func_000c4058(void)
{
    s32 index;
    u16 count;

    for (index = 0, count = 0; index < ARMY_ORG_PLAYER_SQUAD_LIMIT; index++) {
        ArmyOrgSquad *squad = &ARMY_ORG_WORKSPACE->squads[index];
        u8 leader_slot = squad->leader;

        if (leader_slot != ARMY_ORG_EMPTY_SLOT) {
            u8 member = squad->members[leader_slot];
            if (squad->flags & ARMY_ORG_FLAG_LOCKED) {
                squad->flags |= 0x80;
            } else {
                if (class_get_leadership(g_player_character_records[member].record.primary_class_id,
                                         g_player_character_records[member].record.secondary_class_id) != 2) {
                    squad->flags |= 0x80;
                } else if (!(u8)func_000bba9c(&g_player_character_records[member].record)) {
                    squad->flags |= 0x80;
                } else {
                    count++;
                }
            }
        }
    }
    return count;
}

u16 func_000c415c(void)
{
    s32 index;
    s32 count;

    for (index = 0, count = 0; index < ARMY_ORG_PLAYER_SQUAD_LIMIT; index++) {
        ArmyOrgSquad *squad = &ARMY_ORG_WORKSPACE->squads[index];
        if (func_000bea90(index)) {
            squad->flags |= 0x80;
        } else if (squad->leader != ARMY_ORG_EMPTY_SLOT) {
            if (squad->flags & ARMY_ORG_FLAG_LOCKED) {
                squad->flags |= 0x80;
            } else if (!(squad->flags & 2)) {
                CharacterRecord *leader = &g_player_character_records[squad->members[squad->leader]].record;
                if (!(u8)func_000bba9c(leader)) {
                    squad->flags |= 0x80;
                } else {
                    count++;
                }
            }
        }
    }
    return count;
}

u16 func_000c4250(void)
{
    s32 member;
    u16 count;
    for (member = 0, count = 0; member < PLAYER_CHARACTER_TABLE_COUNT; member++) {
        CharacterRecord *character = &D_80193BC0_copy[member].record;
        u8 primary_class = character->primary_class_id;
        u8 secondary_class = character->secondary_class_id;
        u8 *flags = &ARMY_ORG_WORKSPACE->members[member].flags;
        if (member == 0) {
            *flags |= 0x80;
        } else {
            if (secondary_class == 0 || (*flags & 0xA)) {
                continue;
            }
            if (D_8016DEC4(primary_class, secondary_class) == 0) {
                *flags |= 0x80;
            } else {
                count++;
                *flags &= 0x7F;
            }
        }
    }
    return count;
}

u16 func_000c4324(void)
{
    s32 index;
    s32 count;
    for (index = 0, count = 0; index < ARMY_ORG_PLAYER_SQUAD_LIMIT; index++) {
        ArmyOrgSquad *squad = &ARMY_ORG_WORKSPACE->squads[index];
        if (squad->leader != ARMY_ORG_EMPTY_SLOT) {
            if (squad->flags & ARMY_ORG_FLAG_LOCKED) {
                squad->flags |= 0x80;
            } else {
                count++;
            }
        }
    }
    return count;
}

u16 func_000c4380(void)
{
    s32 index;
    s32 count;
    for (index = 0, count = 0; index < 6; index++) {
        ArmyOrgLegion *legion = &ARMY_ORG_WORKSPACE->legions[index];
        if (legion->count != 0) {
            if (legion->flags & 0x10) {
                legion->flags |= 0x80;
            } else {
                count++;
            }
        }
    }
    return count;
}

static inline void set_member_flags(u8 squad, u8 flags)
{
    s32 slot;
    for (slot = 0; slot < ARMY_ORG_SQUAD_FORMATION_SLOTS; slot++) {
        u8 member = ARMY_ORG_WORKSPACE->squads[squad].members[slot];
        if ((member != 0) & (member != ARMY_ORG_EMPTY_SLOT)) {
            s32 offset = member * (s32)sizeof(ArmyOrgMember) + (s32)ARMY_ORG_OFFSETOF(ArmyOrgWorkspace, members);
            *(g_army_org_workspace + offset) |= flags;
        }
    }
}

void func_000c43d8(u8 squad)
{
    set_member_flags(squad, 0x20);
}

void func_000c444c(u8 squad)
{
    set_member_flags(squad, ARMY_ORG_FLAG_ASSIGNED);
    if (ARMY_ORG_WORKSPACE->squads[squad].legion != ARMY_ORG_EMPTY_SLOT) {
        set_member_flags(squad, 0x20);
    }
}

u16 func_000c454c(void)
{
    s32 member;
    s32 restricted_class;
    s32 member_offset;
    u16 count;
    u32 record_address;

    member = 0;
    count = 0;
    restricted_class = 0x54;
    member_offset = ARMY_ORG_OFFSETOF(ArmyOrgWorkspace, members);
    record_address = (u32)g_player_character_records;
    for (; member < ARMY_ORG_MEMBER_INIT_COUNT;
         member_offset += sizeof(ArmyOrgMember), member++, record_address += sizeof(CharacterRecord56)) {
        u8 *flags = g_army_org_workspace + member_offset;
        s32 class_id = ((CharacterRecord56 *)record_address)->record.secondary_class_id;

        if ((member == 0) | (member >= PLAYER_CHARACTER_TABLE_COUNT)) {
            *flags |= 0x80;
        } else if ((u32)(class_id - 0x51) < 3) {
            *flags |= 0x80;
        } else if (class_id == restricted_class && !event_flag_test(1)) {
            *flags |= 0x80;
        } else if (class_id) {
            if (*flags & (ARMY_ORG_FLAG_LOCKED | ARMY_ORG_FLAG_SOLDIER)) {
                *flags |= 0x80;
            } else {
                *flags &= 0x7F;
                count++;
            }
        }
    }
    return count;
}

/* Update target availability for the requested Army consumable. */
u16 func_000c4650(u16 item_id)
{
    u16 available = 0;
    s32 index;
    u8 capped;
    if (item_get_target_mode(item_id) == 1) {
        for (index = 0; index < ARMY_ORG_MEMBER_INIT_COUNT; index++) {
            CharacterRecord *character = &g_player_character_records[index].record;
            u8 *flags = &ARMY_ORG_WORKSPACE->members[index].flags;
            switch (item_id) {
            case 1:
            case 2:
                if (index == 0 || (*flags & ARMY_ORG_FLAG_LOCKED)) {
                    goto disabled;
                }
                if (index >= PLAYER_CHARACTER_TABLE_COUNT) {
                    u16 hp = g_player_soldier_hp_table[index];
                    u16 maximum = g_player_soldier_hp_table[99];
                    u16 third;
                    if (hp == maximum) *flags |= 0x80;
                    else {
                        third = maximum / 3U;
                        if (hp == third || hp == third * 2) *flags |= 0x80;
                        else if (hp != 0) {
                            *flags &= 0x7F;
                            available++;
                        }
                    }
                } else if (character->secondary_class_id != 0) {
                    if (character->hp == 0 || character->hp == character->max_hp) {
                        *flags |= 0x80;
                    } else {
                        *flags &= 0x7F;
                        available++;
                    }
                }
                continue;
            case 6:
                if (index == 0 || (*flags & ARMY_ORG_FLAG_LOCKED)) {
                    goto disabled;
                }
                if (index >= PLAYER_CHARACTER_TABLE_COUNT) {
                    if (g_player_soldier_hp_table[index] == 0 || !(D_80191010[index] & 4)) {
                        goto disabled;
                    }
                    *flags &= 0x7F;
                    available++;
                } else if (character->secondary_class_id != 0) {
                    if (character->hp == 0 || !(character->status_flags & CHARACTER_STATUS_PETRIFIED)) {
                        goto disabled;
                    }
                    *flags &= 0x7F;
                    available++;
                }
                continue;
            case 7:
                if (index == 0 || (*flags & ARMY_ORG_FLAG_LOCKED) || index >= PLAYER_CHARACTER_TABLE_COUNT) {
                    goto disabled;
                }
                if (character->secondary_class_id != 0) {
                    if (character->hp != 0) {
                        *flags |= 0x80;
                    } else {
                        *flags &= 0x7F;
                        available++;
                    }
                }
                continue;
            default:
                if (index == 0 || (*flags & ARMY_ORG_FLAG_LOCKED) || index >= PLAYER_CHARACTER_TABLE_COUNT) {
                    goto disabled;
                }
                if (character->secondary_class_id == 0) continue;
                break;
            }
            /* Separate cap checks preserve the branch delay slot after the class test. */
            capped = 0;
            switch (item_id) {
            case 9:
                if (character->level >= 99) capped++;
                if (capped) {
                    goto disabled;
                }
                break;
            case 10:
                if (character->max_hp >= 999) capped++;
                if (capped) {
                    goto disabled;
                }
                break;
            case 11:
                if (character->strength >= 999) capped++;
                if (capped) {
                    goto disabled;
                }
                break;
            case 12:
                if (character->vitality >= 999) capped++;
                if (capped) {
                    goto disabled;
                }
                break;
            case 13:
                if (character->intelligence >= 999) capped++;
                if (capped) {
                    goto disabled;
                }
                break;
            case 14:
                if (character->mentality >= 999) capped++;
                if (capped) {
                    goto disabled;
                }
                break;
            case 15:
                if (character->agility >= 999) capped++;
                if (capped) {
                    goto disabled;
                }
                break;
            case 16:
                if (character->dexterity >= 999) capped++;
                if (capped) {
                    goto disabled;
                }
                break;
            case 17:
                if (character->alignment >= 100) capped++;
                if (capped) {
                    goto disabled;
                }
                break;
            case 18:
                if (character->alignment == 0) capped++;
                /* Fall through to the shared final cap check. */
            default:
                if (capped) {
                    goto disabled;
                }
                break;
            }
            *flags &= 0x7F;
            available++;
            continue;
disabled:
            *flags |= 0x80;
        }
    } else {
        for (index = 0; index < ARMY_ORG_PLAYER_SQUAD_LIMIT; index++) {
            ArmyOrgSquad *squad = &ARMY_ORG_WORKSPACE->squads[index];
            if (squad->leader != ARMY_ORG_EMPTY_SLOT) {
                if (squad->flags & ARMY_ORG_FLAG_LOCKED) squad->flags |= 0x80;
                else squad->flags &= 0x7F;
            }
        }
    }
    return available;
}
