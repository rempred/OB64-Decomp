#include "game/army_org.h"
#include "game/army_org_legion_projection.h"
#include "game/army_org_list_cursor.h"
#include "game/army_org_selection_list.h"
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

typedef struct {
    u8 reserved_00[0x9A];
    u8 field_9A;
    u8 reserved_9B[0xA2 - 0x9B];
    u8 field_A2;
    u8 reserved_A3[0x182 - 0xA3];
    u16 mode;
    u8 reserved_184[0x19C - 0x184];
    u16 previous_slot;
    u8 reserved_19E[0x5F8 - 0x19E];
    float x, y;
    u8 reserved_600[0x10B8 - 0x600];
    u8 marker, field_10B9;
    u8 reserved_10BA[0x10C6 - 0x10BA];
    u16 field_10C6;
    u8 reserved_10C8[0x1BD4 - 0x10C8];
    s32 menu_id;
} SquadMenu;

#define MENU ((SquadMenu *)g_army_org_workspace)
#define LIST(base) ((ArmyOrgSelection *)(base))
#define SELECTION LIST(g_army_org_workspace)
#define ACTIVE_SLOT SELECTION->formation_slot
#define ACTIVE_SQUAD SELECTION->squad
#define SELECTED_MEMBER SELECTION->member
#define MODE MENU->mode
#define MENU_ID MENU->menu_id

s32 func_000c7d00(void) {
    SquadMenu *menu = MENU;
    if (menu->field_9A == 0 && func_000c1578(LIST(menu)->squad, LIST(menu)->formation_slot) == ARMY_ORG_EMPTY_SLOT) {
        return 1;
    }
    if (MENU->field_9A != 1) {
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
    SquadMenu *menu = MENU;
    s32 unavailable = 0;
    ArmyOrgWorkspace *rows = (ArmyOrgWorkspace *)((u8 *)menu + squad * sizeof(ArmyOrgSquad));
    u8 leader = rows->squads[0].members[rows->squads[0].leader];
    u8 member = rows->squads[0].members[LIST(menu)->formation_slot];
    u8 previous = rows->squads[0].members[menu->previous_slot];
    u16 mode = menu->mode;
    CharacterRecord *record;
    u8 primary, secondary, size, previous_size, total;
    s16 selected;

    if (mode == 1 || mode == 2) {
        previous_size = 0;
        if (menu->field_9A == 1) {
            record = &g_player_character_records[0].record;
            if (member < PLAYER_CHARACTER_TABLE_COUNT) {
                record = &g_player_character_records[member].record;
            }
            previous_size = class_get_unit_size(record->primary_class_id, record->secondary_class_id);
        }
        selected = (s16)SELECTED_MEMBER;
        record = &g_player_character_records[0].record;
        if (selected < PLAYER_CHARACTER_TABLE_COUNT) {
            record = &g_player_character_records[selected].record;
        }
        primary = record->primary_class_id;
        secondary = record->secondary_class_id;
        size = class_get_unit_size(primary, secondary);
        mode = MODE;
        if (mode == 1 && ((MENU->field_9A == 0) & (member == ARMY_ORG_EMPTY_SLOT))) {
            return ++unavailable;
        }
        if ((s16)SELECTED_MEMBER == 0 && !D_80190F81 && MODE == 2) {
            return ++unavailable;
        }
        if (size == 2 && func_000c23dc((u8)SELECTED_MEMBER)) {
            return ++unavailable;
        }
        if (func_000c2650((u8)SELECTED_MEMBER)) {
            return ++unavailable;
        }
        if (member != ARMY_ORG_EMPTY_SLOT && MODE == 1 && ((MENU->field_9A == 1) & (previous_size == 2)) && func_000c248c(previous)) {
            return ++unavailable;
        }
        if (MODE == 2 && func_000bf728(squad, (u8)SELECTED_MEMBER, (u8)ACTIVE_SLOT)) {
            return ++unavailable;
        }
        if (MODE == 2 && MENU->field_10C6 == 1 && MENU->field_10B9 == 5 && !class_get_leadership(primary, secondary)) {
            return ++unavailable;
        }
        if (member != ARMY_ORG_EMPTY_SLOT && MODE == 2 && (u8)func_000bea34(member)) {
            return ++unavailable;
        }
        if (member != ARMY_ORG_EMPTY_SLOT && MODE == 2
                && ARMY_ORG_WORKSPACE->squads[squad].leader == ACTIVE_SLOT && !class_get_leadership(primary, secondary)) {
            return ++unavailable;
        }
        if (member < ARMY_ORG_SOLDIER_MEMBER_START && MODE == 2
                && ARMY_ORG_WORKSPACE->squads[ACTIVE_SQUAD].leader == ACTIVE_SLOT && !(u8)func_000bba9c(record)) {
            return ++unavailable;
        }
        if (MENU_ID == 9 && MODE == 2 && (u8)army_org_is_legion_commander_squad((u8)ACTIVE_SQUAD)
                && ACTIVE_SLOT == ARMY_ORG_WORKSPACE->squads[squad].leader && class_get_leadership(primary, secondary) != 2) {
            return ++unavailable;
        }
        if (MENU_ID == 9 && MODE == 2 && ((member != ARMY_ORG_EMPTY_SLOT) & (member >= ARMY_ORG_SOLDIER_MEMBER_START))
                && (u8)army_org_is_legion_commander_squad((u8)ACTIVE_SQUAD) && last_soldier()) {
            return ++unavailable;
        }
        mode = MODE;
        if (mode != 1) {
            total = army_org_get_squad_slot_cost(ACTIVE_SQUAD);
            total += size == 2 ? 2 : 1;
            if (member != ARMY_ORG_EMPTY_SLOT || MODE == 1) {
                total -= class_get_unit_size(g_player_character_records[member].record.primary_class_id,
                                             g_player_character_records[member].record.secondary_class_id) == 2 ? 2 : 1;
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
            if (member >= ARMY_ORG_SOLDIER_MEMBER_START) {
                if ((u8)army_org_is_legion_commander_squad((u8)LIST(menu)->squad) && last_soldier()) {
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

static inline void update_squad_marker(u8 squad)
{
    MENU->field_A2 = 0;
    if (squad >= 0x80) {
        MENU->marker = 1;
    } else {
        MENU->marker = func_000c7d6c(squad) != 0;
    }
}

void func_000c8438(u8 squad)
{
    update_squad_marker(squad);
}

void func_000c8490(void) {
    SquadMenu *menu = MENU;
    u8 marker;
    if (menu->field_9A == 0 && func_000c1578(LIST(menu)->squad, LIST(menu)->formation_slot) == ARMY_ORG_EMPTY_SLOT) {
        marker = 1;
    } else if (MENU->field_9A != 1) {
        marker = 0;
    } else {
        marker = army_org_validate_member_move() != 0;
    }
    MENU->marker = marker;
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
        if (MENU->field_9A == 0 && func_000c1578(ACTIVE_SQUAD, ACTIVE_SLOT) == ARMY_ORG_EMPTY_SLOT) {
            allowed = 1;
        } else if (MENU->field_9A != 1) {
            allowed = 0;
        } else {
            allowed = army_org_validate_member_move() != 0;
        }
        MENU->marker = allowed;
    }
    func_000b4650(x, y, 1);
}

void func_000c8858(u16 squad) {
    u8 squad_index = (u8)squad;
    SquadMenu *menu = MENU;
    if (menu->field_9A == 1) {
        update_squad_marker(squad_index);
    } else if (menu->menu_id == 11 || (menu->menu_id == 9 && menu->mode == 1)) {
        update_squad_marker(squad_index);
    } else {
        MENU->marker = 0;
    }
}

static void func_000c890c(s32 squad)
{
    float anchor_x, anchor_y;
    s32 x, y;
    s16 *offset = D_801EF7C0[ACTIVE_SLOT];

    if (squad == 30) {
        x = offset[0] + 84;
        y = offset[1] + 68;
    } else {
        if (SELECTION->lists[0].page == 3) {
            func_000b362c(&anchor_x, &anchor_y, SELECTION->lists[0].cursor);
        } else {
            func_000b3830(&anchor_x, &anchor_y, SELECTION->lists[0].cursor,
                         SELECTION->legion_slot);
        }
        x = MENU->x + 160.0f - anchor_x - 24.0f + offset[0];
        y = MENU->y + 120.0f - anchor_y - 40.0f - 20.0f + offset[1];
    }
    if (MENU->field_9A == 1) {
        update_squad_marker((u8)squad);
    } else if (MENU_ID == 11
            || (MENU_ID == 9 && MODE == 1)) {
        update_squad_marker((u8)squad);
    } else {
        MENU->marker = 0;
    }
    /* KMC keeps the screen coordinates in saved registers across this block. */
    do {
        func_000b4650(x, y, 1);
    } while (0);
}

void func_000c8afc(s32 selection) {
    u16 previous = ACTIVE_SLOT;
    s32 direction = func_000b246c();
    if (direction >= 0) {
        switch (direction) {
            case 0:
                if (ACTIVE_SLOT >= 3) {
                    ACTIVE_SLOT -= 3;
                }
                break;
            case 1:
                if (ACTIVE_SLOT < 6) {
                    ACTIVE_SLOT += 3;
                }
                break;
            case 2:
                if ((u16)(ACTIVE_SLOT % 3) != direction) {
                    ACTIVE_SLOT++;
                }
                break;
            case 3:
                if ((u16)(ACTIVE_SLOT % 3) != 0) {
                    ACTIVE_SLOT--;
                }
                break;
        }
        if (previous != ACTIVE_SLOT) {
            army_org_play_sound_effect(2);
        }
    }
    func_000c890c(selection);
}
