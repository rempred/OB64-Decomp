#include "game/army_org.h"
#include "game/army_org_selection_list.h"

typedef struct {
    u8 reserved[0x182];
    u16 mode, cursor;
    u8 reserved186[0x1A4 - 0x186];
    u16 source_member;
} MenuFields;

#define LIST_WORKSPACE ((ArmyOrgListWorkspace *)g_army_org_workspace)

extern u8 D_801939D4;
extern u8 D_801939D5;
extern u8 D_801939D6;

static inline s32 member_position(u8 key)
{
    s32 scan;
    for (scan = 0; scan < ARMY_ORG_WORKSPACE->member_count; scan++) {
        if (LIST_WORKSPACE->selection.member_indices[scan] == key)
            return scan;
    }
    return ARMY_ORG_EMPTY_SLOT;
}

static inline s32 squad_position(ArmyOrgListWorkspace *workspace, u16 key, s32 limit)
{
    const ArmyOrgSelection *list;
    s32 scan = 0;
    if (scan < limit) {
        list = &workspace->selection;
        do {
            if (list->squad_indices[scan] == (u8)key)
                return scan;
        } while (++scan < limit);
    }
    return ARMY_ORG_EMPTY_SLOT;
}

static inline s32 legion_position(const ArmyOrgSelection *list, u8 key)
{
    s32 scan;
    for (scan = 0; scan < (s32)sizeof(list->legion_indices); scan++) {
        if (list->legion_indices[scan] == key)
            return scan;
    }
    return ARMY_ORG_EMPTY_SLOT;
}

static inline void store_cursor(ArmyOrgListWorkspace *workspace, u8 selected)
{
    workspace->selection.lists[0].cursor = selected;
    ((MenuFields *)workspace)->cursor = selected;
}

void func_000c132c(void)
{
    s32 index;
    u8 selected;
    u8 legion;
    u16 squad;
    u8 member;
    ArmyOrgListWorkspace *workspace = LIST_WORKSPACE;
    u8 *flags;
    s32 squad_count;
    u16 squad_number;
    u16 legion_number;
    u32 member_number = D_801939D4;

    member = member_number;
    ((MenuFields *)workspace)->source_member = member_number;
    workspace->selection.member = member_number;
    flags = &workspace->army.members[member].flags;
    if (!(*flags & ARMY_ORG_FLAG_ASSIGNED)) {
        selected = member_position(member);
        store_cursor(LIST_WORKSPACE, selected);
        return;
    }

    squad_number = D_801939D5;
    workspace->selection.squad = squad_number;
    squad = squad_number;
    if (!(*flags & 0x20)) {
        ((MenuFields *)workspace)->mode = 3;
        squad_count = workspace->army.squad_count;
        workspace->selection.lists[0].page = 3;
        workspace->selection.lists[0].field_04 = 3;
        selected = squad_position(workspace, squad_number, squad_count);
        store_cursor(LIST_WORKSPACE, selected);
        workspace = LIST_WORKSPACE;
        for (index = 0; index < ARMY_ORG_SQUAD_FORMATION_SLOTS; index++) {
            if (workspace->army.squads[(u8)squad].members[index] == member) {
                workspace->selection.formation_slot = index;
                break;
            }
        }
        return;
    }

    legion_number = D_801939D6;
    ((MenuFields *)workspace)->mode = 4;
    workspace->selection.lists[0].page = 4;
    workspace->selection.lists[0].field_04 = 4;
    legion = legion_number;
    workspace->selection.legion = legion_number;

    selected = legion_position(&workspace->selection, legion_number);
    store_cursor(LIST_WORKSPACE, selected);
    {
        ArmyOrgListWorkspace *list_workspace = LIST_WORKSPACE;

        for (index = 0; index < ARMY_ORG_LEGION_SQUAD_SLOTS; index++) {
            if (list_workspace->army.legions[legion].squads[index] == (u8)squad) {
                list_workspace->selection.legion_slot = index;
                break;
            }
        }
    }
    {
        s32 member_key;
        index = 0;
        member_key = member;
        workspace = LIST_WORKSPACE;
        for (; index < ARMY_ORG_SQUAD_FORMATION_SLOTS; index++) {
            if (workspace->army.squads[(u8)squad].members[index] == member_key) {
                workspace->selection.formation_slot = index;
                break;
            }
        }
    }
}

u8 func_000c1578(u16 squad, u16 slot)
{
    if (squad < 0x80) {
        if (slot < ARMY_ORG_SQUAD_FORMATION_SLOTS) {
            return ARMY_ORG_WORKSPACE->squads[squad].members[slot];
        } else {
            u16 selected = LIST_WORKSPACE->selection.formation_slot;
            if (selected < 13) {
                return (g_army_org_workspace + selected)[0x1A21];
            }
        }
    }
    return ARMY_ORG_EMPTY_SLOT;
}
