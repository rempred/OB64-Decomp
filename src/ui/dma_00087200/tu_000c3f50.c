#include "game/army_org.h"
#include "game/character_record.h"

/* Keep the scenario views on their address aliases while using the shared army records. */
#define g_player_character_records D_80193BC0
#include "game/scenario_item_views.h"
#undef g_player_character_records

extern CharacterRecord56 D_80193BC0_copy[];
extern u16 g_player_soldier_hp_table[];
extern u8 D_80191010[];

unsigned char D_8016DEC4(int, int);
s32 func_000bba9c(void *entry);
u8 class_get_leadership(s32 primary_class, s32 secondary_class);
u8 func_000bea90(u8 squad);
s32 event_flag_test(s16 flag);
u8 func_00045440(s32 item_id);

u16 func_000c3f50(u16 k) {
    s32 i;
    s32 n;
    ArmyOrgSquad *g = &ARMY_ORG_WORKSPACE->squads[k];
    for (i = 0, n = 0; i < 9; i++) {
        u8 m = g->members[i];
        if (m != 0xFF) {
            CharacterRecord *c = &D_80193BC0_copy[m].record;
            u8 *f = &ARMY_ORG_WORKSPACE->members[m].flags;
            u8 cls = c->primary_class_id;
            u8 base = c->secondary_class_id;
            if (m >= 100 || D_8016DEC4(cls, base) == 0) {
                *f |= 0x80;
            } else {
                n++;
                *f &= 0x7F;
            }
        }
    }
    return n;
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

                if (class_get_leadership(g_player_character_records[member].record.primary_class_id, g_player_character_records[member].record.secondary_class_id) != 2) {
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

u16 func_000c4250(void) {
    s32 i;
    u16 n;
    for (i = 0, n = 0; i < 100; i++) {
        CharacterRecord *c = &D_80193BC0_copy[i].record;
        u8 cls = c->primary_class_id;
        u8 base = c->secondary_class_id;
        u8 *f = &ARMY_ORG_WORKSPACE->members[i].flags;
        if (i == 0) {
            *f |= 0x80;
        } else {
            if (base == 0 || (*f & 0xA)) {
                continue;
            }
            if (D_8016DEC4(cls, base) == 0) {
                *f |= 0x80;
            } else {
                n++;
                *f &= 0x7F;
            }
        }
    }
    return n;
}

u16 func_000c4324(void) {
    s32 i;
    s32 n;
    for (i = 0, n = 0; i < 0x1E; i++) {
        ArmyOrgSquad *g = &ARMY_ORG_WORKSPACE->squads[i];
        if (g->leader != 0xFF) {
            if (g->flags & 0x10) {
                g->flags |= 0x80;
            } else {
                n++;
            }
        }
    }
    return n;
}

u16 func_000c4380(void) {
    s32 i;
    s32 n;
    for (i = 0, n = 0; i < 6; i++) {
        ArmyOrgLegion *g = &ARMY_ORG_WORKSPACE->legions[i];
        if (g->count != 0) {
            if (g->flags & 0x10) {
                g->flags |= 0x80;
            } else {
                n++;
            }
        }
    }
    return n;
}

void func_000c43d8(u8 l) {
    s32 i = 0;
    s32 o = l * (s32)sizeof(ArmyOrgSquad);
    for (; i < 9; i++) {
        u8 *b = g_army_org_workspace;
        u8 m = ((ArmyOrgWorkspace *)(b + o + i))->squads[0].members[0];
        if ((m != 0) & (m != 0xFF)) {
            s32 o2 = m * (s32)sizeof(ArmyOrgMember) + (s32)ARMY_ORG_OFFSETOF(ArmyOrgWorkspace, members);
            (b + o2)[0] |= 0x20;
        }
    }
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
        s32 class_id = *(u8 *)(record_address + ARMY_ORG_OFFSETOF(CharacterRecord, secondary_class_id));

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
    if (func_00045440(item_id) == 1) {
        for (index = 0; index < 220; index++) {
            CharacterRecord *character = &g_player_character_records[index].record;
            u8 *flags = &ARMY_ORG_WORKSPACE->members[index].flags;
            switch (item_id) {
            case 1:
            case 2:
                if (index == 0 || (*flags & 0x10)) goto disabled;
                if (index >= 100) {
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
                    if (character->hp == 0 || character->hp == character->max_hp) *flags |= 0x80;
                    else { *flags &= 0x7F; available++; }
                }
                continue;
            case 6:
                if (index == 0 || (*flags & 0x10)) goto disabled;
                if (index >= 100) {
                    if (g_player_soldier_hp_table[index] == 0 || !(D_80191010[index] & 4)) goto disabled;
                    *flags &= 0x7F;
                    available++;
                } else if (character->secondary_class_id != 0) {
                    if (character->hp == 0 || !(character->status_flags & 4)) goto disabled;
                    *flags &= 0x7F;
                    available++;
                }
                continue;
            case 7:
                if (index == 0 || (*flags & 0x10) || index >= 100) goto disabled;
                if (character->secondary_class_id != 0) {
                    if (character->hp != 0) *flags |= 0x80;
                    else { *flags &= 0x7F; available++; }
                }
                continue;
            default:
                if (index == 0 || (*flags & 0x10) || index >= 100) goto disabled;
                if (character->secondary_class_id == 0) continue;
                break;
            }
            /* Keep the per-case cap exits and the last/default merge distinct.
             * KMC otherwise fills the class guard from the range check, changing
             * the retail branch-likely delay slot. */
            capped = 0;
            switch (item_id) {
            case 9:
                if (character->level >= 99) capped++;
                if (capped) goto disabled;
                goto enabled;
            case 10:
                if (character->max_hp >= 999) capped++;
                if (capped) goto disabled;
                goto enabled;
            case 11:
                if (character->strength >= 999) capped++;
                if (capped) goto disabled;
                goto enabled;
            case 12:
                if (character->vitality >= 999) capped++;
                if (capped) goto disabled;
                goto enabled;
            case 13:
                if (character->intelligence >= 999) capped++;
                if (capped) goto disabled;
                goto enabled;
            case 14:
                if (character->mentality >= 999) capped++;
                if (capped) goto disabled;
                goto enabled;
            case 15:
                if (character->agility >= 999) capped++;
                if (capped) goto disabled;
                goto enabled;
            case 16:
                if (character->dexterity >= 999) capped++;
                if (capped) goto disabled;
                goto enabled;
            case 17:
                if (character->alignment >= 100) capped++;
                if (capped) goto disabled;
                goto enabled;
            case 18:
                if (character->alignment == 0) capped++;
                break;
            }
            if (capped) goto disabled;
enabled:
            *flags &= 0x7F;
            available++;

            continue;
disabled:
            *flags |= 0x80;
        }
    } else {
        for (index = 0; index < 30; index++) {
            ArmyOrgSquad *squad = &ARMY_ORG_WORKSPACE->squads[index];
            if (squad->leader != 0xFF) {
                if (squad->flags & 0x10) squad->flags |= 0x80;
                else squad->flags &= 0x7F;
            }
        }
    }
    return available;
}
