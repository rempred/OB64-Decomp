#include "game/army_org_selection_list.h"

/* The menu reads the stored slot byte before testing its slot limit. */
typedef struct {
    u8 prefix[ARMY_ORG_OFFSETOF(ArmyOrgLegion, squads)];
    u8 slots[sizeof(ArmyOrgLegion) - ARMY_ORG_OFFSETOF(ArmyOrgLegion, squads)];
} ArmyOrgLegionSlotView;

typedef struct {
    u8 prefix[ARMY_ORG_OFFSETOF(ArmyOrgWorkspace, legions)];
    ArmyOrgLegionSlotView records[sizeof(((ArmyOrgWorkspace *)0)->legions) / sizeof(ArmyOrgLegion)];
} ArmyOrgLegionWorkspaceView;

typedef struct {
    u8 prefix[ARMY_ORG_OFFSETOF(ArmyOrgSquad, members)];
    u8 slots[sizeof(ArmyOrgSquad) - ARMY_ORG_OFFSETOF(ArmyOrgSquad, members)];
} ArmyOrgSquadSlotView;

typedef struct {
    u8 prefix[ARMY_ORG_OFFSETOF(ArmyOrgWorkspace, squads)];
    ArmyOrgSquadSlotView records[sizeof(((ArmyOrgWorkspace *)0)->squads) / sizeof(ArmyOrgSquad)];
} ArmyOrgSquadWorkspaceView;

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
