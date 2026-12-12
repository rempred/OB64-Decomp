#include "game/army_org.h"
#include "game/army_org_selection_list.h"
#include "game/army_records.h"
#include "game/character_record.h"

enum {
    LEGION_SLOTS_OFFSET = ARMY_ORG_OFFSETOF(ArmyOrgLegion, squads),
    WORKSPACE_LEGIONS_OFFSET = ARMY_ORG_OFFSETOF(ArmyOrgWorkspace, legions),
    SQUAD_SLOTS_OFFSET = ARMY_ORG_OFFSETOF(ArmyOrgSquad, members),
    WORKSPACE_SQUADS_OFFSET = ARMY_ORG_OFFSETOF(ArmyOrgWorkspace, squads)
};

/* The menu reads the stored slot byte before testing its slot limit. */
typedef struct {
    u8 prefix[LEGION_SLOTS_OFFSET];
    u8 slots[sizeof(ArmyOrgLegion) - LEGION_SLOTS_OFFSET];
} ArmyOrgLegionSlotView;

typedef struct {
    u8 prefix[WORKSPACE_LEGIONS_OFFSET];
    ArmyOrgLegionSlotView records[sizeof(((ArmyOrgWorkspace *)0)->legions) / sizeof(ArmyOrgLegion)];
} ArmyOrgLegionWorkspaceView;

typedef struct {
    u8 prefix[SQUAD_SLOTS_OFFSET];
    u8 slots[sizeof(ArmyOrgSquad) - SQUAD_SLOTS_OFFSET];
} ArmyOrgSquadSlotView;

typedef struct {
    u8 prefix[WORKSPACE_SQUADS_OFFSET];
    ArmyOrgSquadSlotView records[sizeof(((ArmyOrgWorkspace *)0)->squads) / sizeof(ArmyOrgSquad)];
} ArmyOrgSquadWorkspaceView;

typedef struct ListMenu {
    u16 page;
    u16 unk02;
    u16 h4;
    u16 cur;
    u16 unk08;
    u16 hA;
    u16 unk0C;
    u16 top;
    u8 unk10[9];
    u8 mode;
} ListMenu;

extern CharacterRecord56 D_80193BC0_copy[];
extern u8 g_character_roster_order[];
extern u8 D_80193BD1[][0x38];

void bzero(void *memory, s32 bytes);

#define SELECTION (((ArmyOrgListWorkspace *)g_army_org_workspace)->selection)
#define ACTIVE_PAGE (*(u16 *)(g_army_org_workspace + 0x182))
#define SQUAD(index) (ARMY_ORG_WORKSPACE->squads[(u8)(index)])
#define LEGION_SLOT(cursor, slot) (((ArmyOrgLegionWorkspaceView *)g_army_org_workspace)->records[SELECTION.legion_indices[(cursor)]].slots[(slot)])
#define MEMBER_SLOT(squad, slot) (((ArmyOrgSquadWorkspaceView *)g_army_org_workspace)->records[(u8)(squad)].slots[(slot)])

static inline void restore_selection(s32 list_index, u16 page)
{
    ArmyOrgSelectionCursor *list = &SELECTION.lists[list_index];
    u8 restored = 0;
    s32 active = 0;
    s32 changed = list->page != page;
    u16 formation_slot, legion_slot;
    u8 squad;

    if ((*(u32 *)(void *)list & 0xFFFF0002u) == 0x20002 ||
        (*(u32 *)(void *)list & 0xFFFF0004u) == 0x30004 ||
        (*(u32 *)(void *)list & 0xFFFF0008u) == 0x40008) {
        active = 1;
    }

    switch (page) {
    case 2:
        if (!changed) goto member_page;
        if (!active) goto member_page;
        if (list->mode != 1) goto member_page;
        changed = 0;
        switch (list->page) {
        case 4:
            legion_slot = SELECTION.legion_slot;
            squad = LEGION_SLOT(list->cursor, legion_slot);
            if (squad != ARMY_ORG_EMPTY_SLOT) {
                if (legion_slot < 6) goto squad_selected;
            }
            SELECTION.legion_slot = 0;
            squad = LEGION_SLOT(list->cursor, 0);
            SELECTION.formation_slot = SQUAD(squad).leader;
        squad_selected:
            formation_slot = SELECTION.formation_slot;
            if (MEMBER_SLOT(squad, formation_slot) != ARMY_ORG_EMPTY_SLOT) {
                if (formation_slot < 9) goto member_selected;
            }
            SELECTION.formation_slot = SQUAD(squad).leader;
        member_selected:
            SELECTION.member = MEMBER_SLOT(squad, SELECTION.formation_slot);
            restored++;
            break;
        case 3:
            squad = SELECTION.squad_indices[list->cursor];
            formation_slot = SELECTION.formation_slot;
            if (MEMBER_SLOT(squad, formation_slot) != ARMY_ORG_EMPTY_SLOT) {
                if (formation_slot < 9) goto keep_member;
            }
            formation_slot = SQUAD(squad).leader;
            SELECTION.formation_slot = formation_slot;
            SELECTION.member = MEMBER_SLOT(squad, formation_slot);
        keep_member:
            restored++;
            break;
        }
    member_page:
        if (!restored) {
            if (changed) {
                list->member_cursor = 0;
                list->field_0E = 0;
                list->cursor = 0;
            }
            if (ARMY_ORG_WORKSPACE->free_members < list->cursor) {
                list->cursor = ARMY_ORG_WORKSPACE->free_members;
            }
            list->page = list->field_04 = 2;
            SELECTION.member = SELECTION.member_indices[list->cursor];
        }
        break;
    case 3:
        if (ARMY_ORG_WORKSPACE->independent_squads != 0) {
            if (!changed) goto squad_page;
            if (!active) goto squad_page;
            if (list->mode != 2) goto squad_page;
            changed = 0;
            if (list->page == 4) {
                legion_slot = SELECTION.legion_slot;
                if (LEGION_SLOT(list->cursor, legion_slot) != ARMY_ORG_EMPTY_SLOT) {
                    if (legion_slot < 6) goto keep_squad;
                }
                SELECTION.legion_slot = 0;
                squad = LEGION_SLOT(list->cursor, 0);
                SELECTION.formation_slot = SQUAD(squad).leader;
            keep_squad:
                restored++;
            }
        squad_page:
            if (!restored) {
                if (changed) {
                    list->squad_cursor = 0;
                    list->field_0E = 0;
                    list->cursor = 0;
                    ACTIVE_PAGE = 3;
                }
                list->page = list->field_04 = 3;
                SELECTION.squad = SELECTION.squad_indices[list->cursor];
            }
        } else {
            if (list->page == 2) {
                list->legion_cursor = 0;
                list->field_0E = 0;
                list->cursor = 0;
            }
            ACTIVE_PAGE = 4;
            SELECTION.legion_slot = 0;
            list->page = list->field_04 = 4;
            SELECTION.squad = LEGION_SLOT(list->cursor, SELECTION.legion_slot);
        }
        break;
    case 4:
        if (changed) {
            list->legion_cursor = 0;
            list->field_0E = 0;
            list->cursor = 0;
            ACTIVE_PAGE = 4;
        }
        list->page = list->field_04 = 4;
        SELECTION.legion = SELECTION.legion_indices[list->cursor];
        break;
    }
    if (list_index == 0) {
        ACTIVE_PAGE = list->page;
    }
    list->previous_cursor = list->cursor;
    list->previous_page = list->page;
    g_army_org_workspace[0x60A] = 1;
}

void func_000BA2C0(s32 list_index, s32 selection)
{
    restore_selection(list_index, (u16)selection);
}

void func_000ba790(ListMenu *m) {
    if (m->page == 0) {
        m->page = 2;
    }
    if (m->page == 4) {
        s32 n = ARMY_ORG_WORKSPACE->legion_count;
        if (n == 0) {
            m->page = 3;
            m->cur = 0;
            m->top = 0;
        } else if (m->cur >= n) {
            m->cur = n - 1;
        }
    }
    if (m->page == 3) {
        ArmyOrgWorkspace *b = ARMY_ORG_WORKSPACE;
        s32 n = b->independent_squads;
        if (n == 0) {
            if (m->mode == 2 && b->legion_count != 0) {
                m->page = 4;
                m->cur = 0;
                m->top = 0;
                SELECTION.legion_slot = 0;
            } else {
                m->page = 2;
                m->cur = 0;
                m->top = 0;
            }
        } else if (m->cur >= n) {
            m->cur = n - 1;
        }
    }
    if (m->page == 2) {
        ArmyOrgWorkspace *b = ARMY_ORG_WORKSPACE;
        if (m->cur > b->free_members) {
            m->cur = b->free_members;
        }
    }
    m->hA = m->h4 = ACTIVE_PAGE = m->page;
}

s32 func_000ba8a8(s32 member)
{
    s32 outer_index;
    ArmyOrgSquad *entry;
    s32 result;
    s32 offset;
    s32 inner_index;
    s32 sentinel;
    u8 *base;

    outer_index = 0;
    base = *(u8 **)0x80196AF8;
    sentinel = ARMY_ORG_EMPTY_SLOT;
    member &= 0xFF;
    offset = ARMY_ORG_OFFSETOF(ArmyOrgWorkspace, squads);
    do {
        entry = (ArmyOrgSquad *)(base + offset);
        if (entry->leader != sentinel) {
            inner_index = 0;
            result = outer_index & ARMY_ORG_EMPTY_SLOT;
            do {
                if (entry->members[inner_index] == member) {
                    return result;
                }
                inner_index++;
            } while (inner_index < ARMY_ORG_SQUAD_FORMATION_SLOTS);
        }
        outer_index++;
        offset += sizeof(ArmyOrgSquad);
    } while (outer_index < ARMY_ORG_PLAYER_SQUAD_LIMIT);
    return ARMY_ORG_EMPTY_SLOT;
}

s32 army_org_find_squad_legion(s32 squad)
{
    s32 outer_index;
    ArmyOrgLegion *entry;
    s32 result;
    s32 offset;
    s32 inner_index;
    u8 *base;

    outer_index = 0;
    base = *(u8 **)0x80196AF8;
    squad &= 0xFF;
    offset = ARMY_ORG_OFFSETOF(ArmyOrgWorkspace, legions);
    do {
        entry = (ArmyOrgLegion *)(base + offset);
        if (entry->count != 0) {
            inner_index = 0;
            result = outer_index & ARMY_ORG_EMPTY_SLOT;
            do {
                if (entry->squads[inner_index] == squad) {
                    return result;
                }
                inner_index++;
            } while (inner_index < ARMY_ORG_LEGION_SQUAD_SLOTS);
        }
        outer_index++;
        offset += sizeof(ArmyOrgLegion);
    } while (outer_index < ARMY_ORG_ACTIVE_LEGION_LIMIT);
    return ARMY_ORG_EMPTY_SLOT;
}

void func_000ba984(u8 k) {
    s32 i;
    u8 r;
    switch (k) {
        case 0:
            for (i = 1, r = 1; i < ARMY_ORG_WORKSPACE->member_count; i++, r++) {
                D_80193BC0_copy[(g_army_org_workspace + i)[0x1A2E]].field_34 = r;
            }
            break;
        case 1:
            for (i = 0, r = 1; i < ARMY_ORG_WORKSPACE->squad_count; i++, r++) {
                ARMY_ORG_WORKSPACE->squads[(g_army_org_workspace + i)[0x1A92]].number = r;
            }
            break;
        case 2:
            for (i = 0, r = 1; i < ARMY_ORG_WORKSPACE->legion_count; i++, r++) {
                ARMY_ORG_WORKSPACE->legions[(g_army_org_workspace + i)[0x1AB0]].number = r;
            }
            break;
    }
}

u16 func_000baad4(void) {
    s32 n;
    s32 i;
    g_army_org_workspace[0x1A2E] = 0;
    n = 1;
    for (i = 1; i < ARMY_ORG_WORKSPACE->member_count; i++) {
        s32 id = g_character_roster_order[i];
        u8 *b;
        ArmyOrgWorkspace *g;
        if (id == 0 || D_80193BD1[id][0] == 0) {
            continue;
        }
        b = g_army_org_workspace;
        g = (ArmyOrgWorkspace *)(b + id * sizeof(ArmyOrgMember));
        if (!(g->members[0].flags & 8)) {
            (b + n)[0x1A2E] = id;
            n++;
        }
    }
    return n;
}

u16 func_000bab6c(void) {
    s32 n;
    s32 i;
    g_army_org_workspace[0x1A2E] = 0;
    n = 1;
    for (i = 1; i < ARMY_ORG_WORKSPACE->member_count; i++) {
        s32 id = g_character_roster_order[i];
        if (id != 0 && D_80193BD1[id][0] != 0) {
            (g_army_org_workspace + n)[0x1A2E] = id;
            n++;
        }
    }
    return n;
}

u8 func_000babf0(u8 id) {
    s32 i;
    for (i = 0; i < ARMY_ORG_WORKSPACE->member_count; i++) {
        if (g_character_roster_order[i] == id) {
            return i;
        }
    }
    return 0xFF;
}

u8 func_000bac44(u8 id) {
    s32 i;
    for (i = 0; i < ARMY_ORG_WORKSPACE->squad_count; i++) {
        if (g_army_squad_order[i] == id) {
            return i;
        }
    }
    return 0xFF;
}

u8 func_000bac98(u8 id) {
    s32 i;
    for (i = 0; i < ARMY_ORG_WORKSPACE->legion_count; i++) {
        if (g_army_legion_order[i] == id) {
            return i;
        }
    }
    return 0xFF;
}

u16 func_000bacec(void) {
    s32 n = 0;
    s32 i;
    for (i = 0; i < 0x1E; i++) {
        s32 l = g_army_squad_order[i];
        u8 *b;
        ArmyOrgWorkspace *g;
        if (l == 0xFF) {
            continue;
        }
        b = g_army_org_workspace;
        g = (ArmyOrgWorkspace *)(b + l * sizeof(ArmyOrgSquad));
        if (g->squads[0].leader != 0xFF && !(g->squads[0].flags & 8)) {
            (b + n)[0x1A92] = l;
            n++;
        }
    }
    return n;
}

u16 func_000bad68(void) {
    s32 n = 0;
    s32 i;
    for (i = 0; i < 0x1E; i++) {
        s32 l = g_army_squad_order[i];
        u8 *b;
        ArmyOrgWorkspace *g;
        if (l == 0xFF) {
            continue;
        }
        b = g_army_org_workspace;
        g = (ArmyOrgWorkspace *)(b + l * sizeof(ArmyOrgSquad));
        if (g->squads[0].leader != 0xFF) {
            (b + n)[0x1A92] = l;
            n++;
        }
    }
    return n;
}

void func_000badd4(void) {
    s32 n = 0;
    s32 i;
    for (i = 0; i < 6; i++) {
        s32 sq = g_army_legion_order[i];
        u8 *b;
        ArmyOrgWorkspace *g;
        if (sq == 0xFF) {
            continue;
        }
        b = g_army_org_workspace;
        g = (ArmyOrgWorkspace *)(b + sq * sizeof(ArmyOrgLegion));
        if (g->legions[0].count != 0) {
            (b + n)[0x1AB0] = sq;
            n++;
        }
    }
}

void func_000bae38(void) {
    u8 seen[100];
    s32 i;
    s32 n;
    bzero(seen, 100);
    n = 1;
    for (i = 1; i < 100; i++) {
        s32 c = g_character_roster_order[i];
        if ((c == 0) & (i != 0)) {
            continue;
        }
        if (c != 0xFF) {
            if (D_80193BD1[c][0] >= 2) {
                if (++seen[c] == 1) {
                    g_character_roster_order[n] = c;
                    n++;
                }
                continue;
            }
        }
        g_character_roster_order[n] = 0xFF;
    }
    {
        u8 *s = seen;
        for (i = 0; i < 100; i++) {
            if (D_80193BD1[i][0] != 0 && *s == 0) {
                g_character_roster_order[n] = i;
                n++;
                (*s)++;
            }
            s++;
        }
    }
    for (n = 1, i = 1; i < 100; i++) {
        u8 c = g_character_roster_order[i];
        if (c != 0) {
            g_character_roster_order[n] = c;
            n++;
        }
    }
    if (n < 100) {
        g_character_roster_order[n] = 0xFF;
    }
}
