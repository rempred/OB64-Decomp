#include "game/army_org.h"
#include "game/army_org_legion_projection.h"
#include "game/army_org_list_cursor.h"
#include "game/character_record.h"

extern u8 D_80190F81;
extern s16 D_801EF7C0[][2];

u8 func_000c1578(u16 squad, u16 slot);
u8 army_org_validate_member_move(void);
u8 class_get_unit_size(int primary, int secondary);
u8 class_get_leadership(int primary, int secondary);
u8 func_000c23dc(u8 member);
u8 func_000c248c(u8 member);
u8 func_000c2650(u8 member);
u8 func_000bf728(u8 squad, u8 member, u8 slot);
s32 func_000bea34(u8 member);
s32 func_000bba9c(void *record);
u8 func_000bbb9c(u8 legion);
s32 army_org_find_squad_legion(s32 squad);
s32 func_000b246c(void);
void func_000b4650(s32 x, s32 y, s32 enabled);
void func_000b362c(float *x, float *y, s32 index);

#define H(base, off) (*(u16 *)((base) + (off)))
#define SH(base, off) (*(s16 *)((base) + (off)))
#define WORK g_army_org_workspace
#define MODE H(WORK, 0x182)
#define ACTIVE_SLOT H(WORK, 0x19A)
#define SELECTED_MEMBER H(WORK, 0x18A)
#define ACTIVE_SQUAD H(WORK, 0x18C)
#define MENU_ID (*(s32 *)(WORK + 0x1BD4))

s32 func_000c7d00(void) {
    u8 *s = g_army_org_workspace;
    if (s[0x9A] == 0) {
        if (func_000c1578((*(u16 *)((u8 *)(s) + (0x18C))), (*(u16 *)((u8 *)(s) + (0x19A)))) == 0xFF) {
            return 1;
        }
    }
    if (g_army_org_workspace[0x9A] != 1) {
        return 0;
    }
    return army_org_validate_member_move() != 0;
}

static inline s32 last_soldier(void)
{
    s32 soldiers = func_000bbb9c((u8)army_org_find_squad_legion((u8)ACTIVE_SQUAD));
    s32 remaining = soldiers - 1;
    return remaining == army_org_count_squad_soldier_slots(ACTIVE_SQUAD);
}

static u8 func_000c7d6c(u8 squad)
{
    u8 *menu = WORK;
    s32 unavailable = 0;
    ArmyOrgWorkspace *rows = (ArmyOrgWorkspace *)(menu + squad * sizeof(ArmyOrgSquad));
    u8 leader = rows->squads[0].members[rows->squads[0].leader];
    u8 member = rows->squads[0].members[H(menu, 0x19A)];
    u8 previous = rows->squads[0].members[H(menu, 0x19C)];
    u16 mode = H(menu, 0x182);
    CharacterRecord *record;
    u8 primary, secondary, size, previous_size, total;
    s16 selected;

    if (mode == 1 || mode == 2) {
        previous_size = 0;
        if (menu[0x9A] == 1) {
            record = &g_player_character_records[0].record;
            if (member < PLAYER_CHARACTER_TABLE_COUNT) {
                record = &g_player_character_records[member].record;
            }
            previous_size = class_get_unit_size(record->primary_class_id, record->secondary_class_id);
        }
        selected = SH(WORK, 0x18A);
        record = &g_player_character_records[0].record;
        if (selected < PLAYER_CHARACTER_TABLE_COUNT) {
            record = &g_player_character_records[selected].record;
        }
        primary = record->primary_class_id;
        secondary = record->secondary_class_id;
        size = class_get_unit_size(primary, secondary);
        mode = MODE;
        if (mode == 1 && ((WORK[0x9A] == 0) & (member == ARMY_ORG_EMPTY_SLOT))) {
            unavailable++;
            goto done;
        }
        if (SH(WORK, 0x18A) == 0 && !D_80190F81 && MODE == 2) {
            unavailable++;
            goto done;
        }
        if (size == 2 && func_000c23dc((u8)SELECTED_MEMBER)) {
            unavailable++;
            goto done;
        }
        if (func_000c2650((u8)SELECTED_MEMBER)) {
            unavailable++;
            goto done;
        }
        if (member != ARMY_ORG_EMPTY_SLOT && MODE == 1 && ((WORK[0x9A] == 1) & (previous_size == 2)) && func_000c248c(previous)) {
            unavailable++;
            goto done;
        }
        if (MODE == 2 && func_000bf728(squad, (u8)SELECTED_MEMBER, (u8)ACTIVE_SLOT)) {
            unavailable++;
            goto done;
        }
        if (MODE == 2 && H(WORK, 0x10C6) == 1 && WORK[0x10B9] == 5 && !class_get_leadership(primary, secondary)) {
            unavailable++;
            goto done;
        }
        if (member != ARMY_ORG_EMPTY_SLOT && MODE == 2 && (u8)func_000bea34(member)) {
            unavailable++;
            goto done;
        }
        if (member != ARMY_ORG_EMPTY_SLOT && MODE == 2 && ARMY_ORG_WORKSPACE->squads[squad].leader == ACTIVE_SLOT && !class_get_leadership(primary, secondary)) {
            unavailable++;
            goto done;
        }
        if (member < 100 && MODE == 2 && ARMY_ORG_WORKSPACE->squads[ACTIVE_SQUAD].leader == ACTIVE_SLOT && !(u8)func_000bba9c(record)) {
            unavailable++;
            goto done;
        }
        if (MENU_ID == 9 && MODE == 2 && (u8)army_org_is_legion_commander_squad((u8)ACTIVE_SQUAD)
                && ACTIVE_SLOT == ARMY_ORG_WORKSPACE->squads[squad].leader && class_get_leadership(primary, secondary) != 2) {
            unavailable++;
            goto done;
        }
        if (MENU_ID == 9 && MODE == 2 && ((member != ARMY_ORG_EMPTY_SLOT) & (member >= 100))
                && (u8)army_org_is_legion_commander_squad((u8)ACTIVE_SQUAD) && last_soldier()) {
            unavailable++;
            goto done;
        }
        mode = MODE;
        if (mode != 1) {
            total = army_org_get_squad_slot_cost(ACTIVE_SQUAD);
            total += size == 2 ? 2 : 1;
            if (member != ARMY_ORG_EMPTY_SLOT || MODE == 1) {
                total -= class_get_unit_size(g_player_character_records[member].record.primary_class_id, g_player_character_records[member].record.secondary_class_id) == 2 ? 2 : 1;
            }
            unavailable += total >= 6;
        }
    } else if (mode == 6) {
        if ((u8)func_000bea34(leader) || member == ARMY_ORG_EMPTY_SLOT || (ARMY_ORG_WORKSPACE->members[member].flags & 0x80)) {
            unavailable = 1;
        }
    } else if (mode == 0) {
        u8 member_class = g_player_character_records[member].record.secondary_class_id;
        if (MENU_ID == 9) {
            if (member >= 100) {
                if ((u8)army_org_is_legion_commander_squad((u8)H(menu, 0x18C)) && last_soldier()) {
                    unavailable = 1;
                    goto done;
                }
            }
        }
        if (member == ARMY_ORG_EMPTY_SLOT || (ARMY_ORG_WORKSPACE->members[member].flags & 0x10)
                || (ARMY_ORG_WORKSPACE->members[member].flags & 0x82) == 0x80 || (u32)(member_class - 0x51) < 3) {
            unavailable++;
        }
    }
done:
    return unavailable;
}

void func_000c8438(u8 l) {
    g_army_org_workspace[0xA2] = 0;
    if (l >= 0x80) {
        g_army_org_workspace[0x10B8] = 1;
    } else {
        g_army_org_workspace[0x10B8] = func_000c7d6c(l) != 0;
    }
}

void func_000c8490(void) {
    u8 *s = g_army_org_workspace;
    u8 r;
    if (s[0x9A] == 0 && func_000c1578((*(u16 *)((u8 *)(s) + (0x18C))), (*(u16 *)((u8 *)(s) + (0x19A)))) == 0xFF) {
        r = 1;
    } else if (g_army_org_workspace[0x9A] != 1) {
        r = 0;
    } else {
        r = army_org_validate_member_move() != 0;
    }
    g_army_org_workspace[0x10B8] = r;
}

void func_000c850c(s32 squad)
{
    u16 previous = ACTIVE_SLOT;
    s32 direction = func_000b246c();
    s32 x, y;
    u16 slot;

    if (direction >= 0) {
        switch (direction) {
        case 0:
            if (ACTIVE_SLOT >= 9) {
                squad = ACTIVE_SQUAD = ACTIVE_SLOT < 11 ? 30 : 31;
                ACTIVE_SLOT = (ACTIVE_SLOT & 1) ? 8 : 6;
            } else if (ACTIVE_SLOT >= 3) {
                ACTIVE_SLOT -= 3;
            }
            break;
        case 1:
            if (ACTIVE_SLOT < 6) {
                ACTIVE_SLOT += 3;
            } else if (ACTIVE_SLOT < 9) {
                if (squad == 30) {
                    s32 next = 10;
                    if (ACTIVE_SLOT >= 7) {
                        next = 9;
                    }
                    ACTIVE_SLOT = next;
                } else {
                    s32 next = 12;
                    if (ACTIVE_SLOT >= 7) {
                        next = 11;
                    }
                    ACTIVE_SLOT = next;
                }
            }
            break;
        case 2:
            if (ACTIVE_SLOT >= 9) {
                if (ACTIVE_SLOT >= 10) {
                    ACTIVE_SLOT--;
                }
            } else if ((u16)(ACTIVE_SLOT % 3) != direction) {
                ACTIVE_SLOT++;
            } else if (squad == 31) {
                ACTIVE_SLOT -= 2;
                ACTIVE_SQUAD = squad = 30;
            }
            break;
        case 3:
            if (ACTIVE_SLOT >= 9) {
                if (ACTIVE_SLOT < 12) {
                    ACTIVE_SLOT++;
                }
            } else if ((u16)(ACTIVE_SLOT % 3) != 0) {
                ACTIVE_SLOT--;
            } else if (squad == 30) {
                ACTIVE_SLOT += 2;
                ACTIVE_SQUAD = squad = 31;
            }
            break;
        }
        if (ACTIVE_SLOT != previous) {
            army_org_play_sound_effect(2);
        }
    }

    slot = ACTIVE_SLOT;
    if (slot < 9) {
        s16 *offset = D_801EF7C0[slot];
        if (squad == 30) {
            x = offset[0] + 116;
            y = offset[1] + 92;
        } else {
            x = offset[0] + 188;
            y = offset[1] + 72;
        }
    } else {
        x = 116 + (slot - 9) * 36;
        y = 167 - (slot - 9) * 10;
    }
    {
        u8 allowed;
        if (g_army_org_workspace[0x9A] == 0 && func_000c1578(ACTIVE_SQUAD, ACTIVE_SLOT) == ARMY_ORG_EMPTY_SLOT) {
            allowed = 1;
        } else if (g_army_org_workspace[0x9A] != 1) {
            allowed = 0;
        } else {
            allowed = army_org_validate_member_move() != 0;
        }
        g_army_org_workspace[0x10B8] = allowed;
    }
    func_000b4650(x, y, 1);
}

void func_000c8858(u16 squad) {
    u8 l = (u8)squad;
    u8 *s = g_army_org_workspace;
    if (s[0x9A] == 1) {
        s[0xA2] = 0;
        if (l >= 0x80) {
            g_army_org_workspace[0x10B8] = 1;
        } else {
            g_army_org_workspace[0x10B8] = func_000c7d6c(l) != 0;
        }
    } else if ((*(s32 *)((u8 *)(s) + (0x1BD4))) == 11 || ((*(s32 *)((u8 *)(s) + (0x1BD4))) == 9 && (*(u16 *)((u8 *)(s) + (0x182))) == 1)) {
        s[0xA2] = 0;
        if (l >= 0x80) {
            g_army_org_workspace[0x10B8] = 1;
        } else {
            g_army_org_workspace[0x10B8] = func_000c7d6c(l) != 0;
        }
    } else {
        g_army_org_workspace[0x10B8] = 0;
    }
}

static inline void update_squad_marker(u8 squad)
{
    g_army_org_workspace[0xA2] = 0;
    if (squad >= 0x80) {
        g_army_org_workspace[0x10B8] = 1;
    } else {
        g_army_org_workspace[0x10B8] = func_000c7d6c(squad) != 0;
    }
}

static void func_000c890c(s32 squad)
{
    float anchor_x, anchor_y;
    s32 x, y;
    s16 *offset = D_801EF7C0[*(u16 *)(g_army_org_workspace + 0x19A)];

    if (squad == 30) {
        x = offset[0] + 84;
        y = offset[1] + 68;
    } else {
        if (*(u16 *)(g_army_org_workspace + 0x134) == 3) {
            func_000b362c(&anchor_x, &anchor_y, *(u16 *)(g_army_org_workspace + 0x13A));
        } else {
            func_000b3830(&anchor_x, &anchor_y, *(u16 *)(g_army_org_workspace + 0x13A),
                         *(u16 *)(g_army_org_workspace + 0x198));
        }
        x = *(float *)(g_army_org_workspace + 0x5F8) + 160.0f - anchor_x - 24.0f + offset[0];
        y = *(float *)(g_army_org_workspace + 0x5FC) + 120.0f - anchor_y - 40.0f - 20.0f + offset[1];
    }
    if (g_army_org_workspace[0x9A] == 1) {
        update_squad_marker((u8)squad);
    } else if (*(s32 *)(g_army_org_workspace + 0x1BD4) == 11
            || (*(s32 *)(g_army_org_workspace + 0x1BD4) == 9 && *(u16 *)(g_army_org_workspace + 0x182) == 1)) {
        update_squad_marker((u8)squad);
    } else {
        g_army_org_workspace[0x10B8] = 0;
    }
    /* KMC barrier: keeps the screen coordinates in the retail saved registers. */
    do {
        func_000b4650(x, y, 1);
    } while (0);
}

void func_000c8afc(s32 selection) {
    u16 old = (*(u16 *)((u8 *)(g_army_org_workspace) + (0x19A)));
    s32 d = func_000b246c();
    if (d >= 0) {
        switch (d) {
            case 0:
                if ((*(u16 *)((u8 *)(g_army_org_workspace) + (0x19A))) >= 3) {
                    (*(u16 *)((u8 *)(g_army_org_workspace) + (0x19A))) -= 3;
                }
                break;
            case 1:
                if ((*(u16 *)((u8 *)(g_army_org_workspace) + (0x19A))) < 6) {
                    (*(u16 *)((u8 *)(g_army_org_workspace) + (0x19A))) += 3;
                }
                break;
            case 2:
                if ((u16)((*(u16 *)((u8 *)(g_army_org_workspace) + (0x19A))) % 3) != d) {
                    (*(u16 *)((u8 *)(g_army_org_workspace) + (0x19A)))++;
                }
                break;
            case 3:
                if ((u16)((*(u16 *)((u8 *)(g_army_org_workspace) + (0x19A))) % 3) != 0) {
                    (*(u16 *)((u8 *)(g_army_org_workspace) + (0x19A)))--;
                }
                break;
        }
        if (old != (*(u16 *)((u8 *)(g_army_org_workspace) + (0x19A)))) {
            army_org_play_sound_effect(2);
        }
    }
    func_000c890c(selection);
}
