#include "game/army_org_class_panel_draw.h"
#include "game/army_org_formation_rows.h"
#include "game/character_record.h"
#include "game/class_field_lookups.h"
#include "game/equipment_data.h"
#include "game/scenario_panel_rect.h"

extern u8 D_801EF890[], D_801EEEEC[], D_801EEEF8[], D_801EEF0C[], D_801EE868[];
extern void *D_801EE4EC[];
extern u16 g_player_soldier_hp_table[], D_80190F82;

u8 func_000c1578(u16 squad, u16 slot);
void func_00089f34(s32 x, s32 y, u8 mode, s32 alpha);
u8 attack_resolve_effective_category(u8 *, s32, s32, s32, u8, u16, u16, u16, u16);
void func_0008d454(s32 x, s32 y, u8 alignment);
u8 class_get_item_capacity(s32 primary, s32 secondary);
u16 func_000b86f8(u8 member);
s32 func_000ba8a8(s32 member);
void func_00088dd8(s32 x, s32 y, s32 count);

static inline s16 panel_alpha(ArmyOrgWindow *window, u8 layer)
{
    return *(s16 *)((u8 *)window + 0xE0 + layer * 2);
}

#define PANEL_HALF(state, offset) (*(u16 *)((state) + (offset)))

static inline ArmyOrgRowAttackSelector row_selector(const ArmyOrgRowAttackSelector *rows, s32 row)
{
    return rows[row];
}

static inline void draw_alignment_mark(s32 x, s32 y, u8 alignment)
{
    u16 band = alignment / (100.0f / 7.0f);
    s32 icon;

    if (band > 6) {
        band = 6;
    }
    switch (band) {
        case 0:
        case 1:
            icon = 10;
            break;
        case 5:
        case 6:
            icon = 12;
            break;
        default:
            icon = 11;
            break;
    }
    func_00087200(x + (~(band * 2 - 12) + 1), y + 8, icon);
}

static inline void draw_hp(s32 x, s32 y, u16 hp, u16 maximum)
{
    func_00087200(x, y, 2);
    func_000885a8(x + 20, y, hp, -3);
    func_00087200(x + 42, y, 7);
    func_000885a8(x + 50, y, maximum, -3);
}

static inline void draw_member_footer(s32 x, s32 y)
{
    CombatDrawCommand *cmd = g_display_list_cursor;
    ArmyOrgPanelAssets *assets = ARMY_ORG_PANEL_ASSETS;

    cmd[0].first = 0xE7000000;
    cmd[0].second = 0;
    g_display_list_cursor = cmd + 1;
    cmd[1].first = 0xD7000002;
    cmd[1].second = 0x80008000;
    g_display_list_cursor = cmd + 2;
    func_00087b30(assets->palette + 0x2E0, assets->image + 0x27A8, 16, 8, 2);
    func_00087200(x, y, 0x4D);
}

static inline void draw_element(s32 x, s32 y, s32 element)
{
    CombatDrawCommand *cmd = g_display_list_cursor;
    ArmyOrgPanelAssets *assets = ARMY_ORG_PANEL_ASSETS;
    cmd->first = 0xDE000000;
    cmd->second = (u32)D_801EE868;
    g_display_list_cursor = cmd + 1;
    func_00087b30(assets->palette + ((element << 5) + 0x1E0),
                  assets->image + ((element << 7) + 0x1868), 16, 80, 2);
    func_00087200(x, y, 0x54);
}

void func_000a21dc(s32 unused, s32 window_address, u8 layer)
{
    ArmyOrgWindow *window = (ArmyOrgWindow *)window_address;
    u8 alpha_layer = layer;
    s32 x, y;
    s32 member;
    s32 primary, secondary;
    CharacterRecord *character;
    s32 slot, row;
    void *attack_name = D_801EF890;
    s32 extra = 0;
    u8 attack;
    u8 *state;
    u8 *selection;
    s32 alpha = panel_alpha(window, alpha_layer);

    if (!alpha)
        return;
    x = window->current[0];
    y = window->current[1];
    army_org_panel_set_alpha(alpha);
    state = g_army_org_workspace;
    if (!state[0x9A])
        return;
    member = func_000c1578(PANEL_HALF(state, 0x18C), PANEL_HALF(state, 0x19A));
    selection = g_army_org_workspace;
    slot = PANEL_HALF(selection, 0x19A);
    if (selection[0x9A] == 1 && ((PANEL_HALF(selection, 0x182) == 1) & (member == ARMY_ORG_EMPTY_SLOT))) {
        func_0008acf0(x, y + 4, panel_alpha(window, alpha_layer), 0);
        return;
    }
    selection = g_army_org_workspace;
    if (!PANEL_HALF(selection, 0x134) || (PANEL_HALF(selection, 0xA4) & 0x200)) {
        u16 squad = PANEL_HALF(selection, 0x18C);
        if (squad >= 128)
            member = ARMY_ORG_EMPTY_SLOT;
        else
            member = ((ArmyOrgWorkspace *)selection)->squads[squad].members[PANEL_HALF(selection, 0x19A)];
        if (member != ARMY_ORG_EMPTY_SLOT) {
            if (PANEL_HALF(g_army_org_workspace, 0x19A) ==
                 ARMY_ORG_WORKSPACE->squads[PANEL_HALF(g_army_org_workspace, 0x18C)].leader) {
                func_0004ef34(D_801EEEF8, x + 4, y + 8);
                func_0004ef34(D_801EEF0C, x + 21, y + 28);
            } else if (member < PLAYER_CHARACTER_TABLE_COUNT) {
                func_0004ef34(D_801EEEF8, x + 4, y + 16);
            } else {
                func_0004ef34(D_801EE4EC[0], x + 10, y + 16);
            }
        } else {
            func_0004ef34(D_801EEEF8, x + 4, y + 16);
        }
        return;
    }
    row = 2 - (u16)(PANEL_HALF(selection, 0x19A) / 3);
    if (member >= PLAYER_CHARACTER_TABLE_COUNT) {
        character = &g_player_character_records[0].record;
        secondary = 1;
        primary = 1;
    } else {
        character = &g_player_character_records[member].record;
        primary = character->primary_class_id;
        secondary = character->secondary_class_id;
    }
    if (member == ARMY_ORG_EMPTY_SLOT) {
        func_0008acf0(x, y + 4, panel_alpha(window, alpha_layer), 0);
        return;
    }
    if (slot < ARMY_ORG_SQUAD_FORMATION_SLOTS) {
        s32 attack_primary, attack_secondary, category;
        ArmyOrgRowAttackSelector selector;
        COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
        func_00087b30(ARMY_ORG_PANEL_ASSETS->palette + 0x340, ARMY_ORG_PANEL_ASSETS->image + 0x2B28, 32, 50, 2);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        {
            CombatDrawCommand *rectangle = g_display_list_cursor++;
            rectangle->first = 0xE4000000 | COMBAT_DRAW_FIELD(PANEL_POSITIVE(PANEL_QUARTER(x + 25)), 12, 12) |
                              COMBAT_DRAW_FIELD(PANEL_POSITIVE(PANEL_QUARTER(y + 45)), 0, 12);
            rectangle->second = COMBAT_DRAW_FIELD(PANEL_POSITIVE(PANEL_QUARTER(x + 2)), 12, 12) |
                                COMBAT_DRAW_FIELD(PANEL_POSITIVE(PANEL_QUARTER(y + 30)), 0, 12);
            COMBAT_DRAW_PAIR(0xE1000000,
                COMBAT_DRAW_FIELD(-PANEL_CLIP(x + 2, PANEL_QUARTER(x + 2), 1024), 16, 16) |
                COMBAT_DRAW_FIELD((row * 17 << 5) - PANEL_CLIP(y + 30, (y + 30) << 2, 1024), 0, 16));
        }
        {
            CombatDrawCommand *tail = g_display_list_cursor;

            attack_primary = (u8)primary;
            tail[0].first = 0xF1000000;
            tail[0].second = 0x04000400;
            tail[1].first = 0xE7000000;
            g_display_list_cursor = tail + 1;
            attack_secondary = (u8)secondary;
            tail[1].second = 0;
            selector = row_selector(data_000dbdd8.attack_for_row, row);
            g_display_list_cursor = tail + 2;
        }
        attack = selector(attack_primary, attack_secondary);
        attack_resolve_effective_category(&attack, attack_primary, attack_secondary, attack, character->element,
                    character->equipment_slot_0, character->equipment_slot_1, character->equipment_slot_2, character->equipment_slot_3);
        category = attack_get_category(attack);
        attack_name = attack_get_name(attack);
        func_00089f34(x + 24, y + 29, category, panel_alpha(window, alpha_layer));
        army_org_panel_set_alpha(panel_alpha(window, alpha_layer));
    }
    if (member < PLAYER_CHARACTER_TABLE_COUNT)
        func_0008d454(x + 20, y + 12, character->alignment);
    load_panel_numbers();
    if (member < PLAYER_CHARACTER_TABLE_COUNT) {
        draw_hp(x + 56, y + 4, character->hp, character->max_hp);
        draw_alignment_mark(x + 20, y + 12, character->alignment);
        func_00087200(x + 4, y + 4, 1);
        func_000885a8(x + 46, y + 4, class_get_item_capacity(primary, secondary), 1);
        func_000885a8(x + 19, y + 4, character->level, 0);
    } else {
        func_000885a8(x + 46, y + 4, 1, 1);
        draw_hp(x + 56, y + 4, g_player_soldier_hp_table[member], D_80190F82);
        func_000885a8(x + 8, y + 4, func_000b86f8((u8)member), 1);
        func_00087200(x + 16, y + 4, 7);
        func_000885a8(x + 24, y + 4, 3, 1);
    }
    if (slot < ARMY_ORG_SQUAD_FORMATION_SLOTS) {
        if (member != ARMY_ORG_EMPTY_SLOT && (ARMY_ORG_WORKSPACE->members[member].flags & ARMY_ORG_FLAG_ASSIGNED)) {
            s32 squad_index = (u8)func_000ba8a8(member);
            if (squad_index != ARMY_ORG_EMPTY_SLOT) {
                u8 *squad_base = g_army_org_workspace;
                ArmyOrgWorkspace *squad_view = (ArmyOrgWorkspace *)(squad_base + squad_index * sizeof(ArmyOrgSquad));
                u8 leader = squad_view->squads[0].members[squad_view->squads[0].leader];
                CharacterRecord *record = &g_player_character_records[leader].record;
                if (record->secondary_class_id == 0x21 && leader != member && record->hp &&
                    !(record->status_flags & CHARACTER_STATUS_PETRIFIED))
                    extra = 1;
            }
        }
    }
    if (slot < ARMY_ORG_SQUAD_FORMATION_SLOTS)
        func_00088dd8(x + 112, y + 34, (u8)class_get_row_attack_count(primary, secondary, (u8)row) + extra);
    draw_element(x + 4, y + 12, character->element);
    draw_member_footer(x + 36, y + 3);
    if (slot < ARMY_ORG_SQUAD_FORMATION_SLOTS)
        func_0004ef34(attack_name, x + 24, y + 30);
    if (member >= PLAYER_CHARACTER_TABLE_COUNT) {
        func_0004ef34(D_801EEEEC, x + 40, y + 12);
    } else {
        func_0004ef34(character->name, x + 40, y + 12);
    }
}
