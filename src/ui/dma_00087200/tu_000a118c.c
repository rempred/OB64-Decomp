#include "game/army_org_draw_calls.h"
#include "game/army_org.h"
#include "game/combat_draw_commands.h"
#include "game/army_org_class_panel_draw.h"
#include "game/army_org_formation_rows.h"
#include "game/character_record.h"
#include "game/class_field_lookups.h"
#include "game/equipment_data.h"
#include "game/scenario_panel_rect.h"
#include "common/types.h"
#include "game/ovl01_sprite.h"
#include "game/army_org_panel_draw.h"

/* Use CharacterRecord56 for the player table and the scenario view for the soldier pool. */
#define g_player_character_records scenario_player_records_view
#include "game/scenario_item_views.h"
#undef g_player_character_records

typedef struct {
    u8 pad0[4];
    u8 *img;
    u8 *pal;
} Res87;

typedef struct {
    u8 pad0[0xC];
    s32 x;
    s32 y;
    s32 w;
    s32 h;
    u8 pad1C[0xE0 - 0x1C];
    s16 alpha[1];
} WinG87;

typedef struct {
    u8 pad0[0x18E];
    u16 row18E;
    u8 pad190[0x198 - 0x190];
    u16 col198;
} Main87;

typedef struct {
    u8 pad_0000[0x4];
    u8 *image;
    u8 *palette;
    u8 pad_000C[0x12C - 0xC];
    u16 anim_frame;
    u8 pad_012E[0x1E0C - 0x12E];
    struct {
        u16 flag;
        u16 unk2;
        u16 unk4;
    } marker_slots[3];
    u8 pad_1E1E[2];
    u16 marker_slot;
    u8 marker_active;
    u8 pad_1E23[0x24EC - 0x1E23];
    u16 portrait_slot;
    u8 pad_24EE[2];
    SpriteTable *portraits[4];
} DetailWorkspace;

typedef struct {
    u8 pad_0000[0x4];
    u8 *image;
    u8 *palette;
    u8 pad_000C[0x68 - 0xC];
    void *face_images[2];
    void *face_palettes[2];
    u8 pad_0078[0x18A - 0x78];
    s16 selected_member;
    u8 pad_018C[0x1A6 - 0x18C];
    u16 alt_member;
    u8 pad_01A8[0x24EC - 0x1A8];
    u16 portrait_slot;
    u8 pad_24EE[2];
    SpriteTable *portraits[4];
} EquipDetailWorkspace;

extern u8 D_80193BC0_copy[];
extern u8 D_801EF890[];
extern u8 D_801EEEEC[];
extern u8 D_801EE868[];
extern void *const D_801EE4EC[];
extern u16 g_player_soldier_hp_table[];
extern u8 D_801EEEF8[];
extern u8 D_801EEF0C[];
extern u8 D_80190F80[];
extern u8 D_80190F81;
extern u16 D_801EE388[];
extern u8 D_801EE370[];
extern void *D_801EE4E8;
extern s8 D_801EE4F0[][2];
extern s32 D_801EEF50[];
extern u8 D_06005A70[];

void D_80179034(void *, int, int);
u16 func_000bd0d8(u16 m);
void func_0008d66c(u8 k, s32 x, s32 y);
void func_0008d8ec(s32 x, s32 y, u16 k, s32 sel);
u8 func_000c1578(u16 squad, u16 slot);
void func_00089f34(s32 x, s32 y, u8 mode, s32 alpha);
u8 attack_resolve_effective_category(u8 *, s32, s32, s32, u8, u16, u16, u16, u16);
void func_0008d454(s32 x, s32 y, u8 alignment);
u8 class_get_item_capacity(int primary_class_id, int secondary_class_id);
u16 func_000b86f8(u8 member);
s32 func_000ba8a8(s32 member);
void func_00088dd8(s32 x, s32 y, s32 count);
u8 class_get_leadership(int primary_class_id, int secondary_class_id);
void func_000893d0(s32 x, s32 y, s32 member, s32 alpha);
void func_00089544(s32 x, s32 y, s32 character, s32 alpha);
void func_0008c930(s32 x, s32 y, s32 member, s32 alpha);
void func_0008e728(s32 x, s32 y, u8 table_mode, s32 character_index);
void func_000a0560(s32 a, s32 b, u8 c);

void func_000a118c(s32 unused, s32 window_address, u8 k)
{

    s16 alpha = ((WinG87 *)window_address)->alpha[k];
    s32 x;
    s32 y;
    s32 sq;
    if (alpha == 0) {
        return;
    }
    x = ((WinG87 *)window_address)->x;
    y = ((WinG87 *)window_address)->y;
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xFA000000); _g->second = (alpha | 0xFFFFFF00); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE3000C00); _g->second = (0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE3001201); _g->second = (0); };
    if (alpha == 0xFF) {
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE200001C); _g->second = (0xF0A7008); };
    } else {
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE200001C); _g->second = (0x504240); };
    }
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xFC119623); _g->second = (0xFF2FFFFF); };
    {
        ArmyOrgWorkspace *r = (ArmyOrgWorkspace *)(g_army_org_workspace + ((Main87 *)g_army_org_workspace)->row18E * (s32)sizeof(ArmyOrgLegion));
        sq = r->legions[0].squads[((Main87 *)g_army_org_workspace)->col198];
    }
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xDE000000); _g->second = ((u32)D_060047A0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xFD500000); _g->second = ((u32)(((Res87 *)g_army_org_workspace)->img + 0x948)); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xF5500000); _g->second = (0x7000000); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE6000000); _g->second = (0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xF3000000); _g->second = (0x73FF200); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xF5400800); _g->second = (0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xF2000000); _g->second = (0xFC0FC); };
    if (sq == 0xFF) {
        func_0008acf0(x, y + 4, ((WinG87 *)window_address)->alpha[k], 0);
        func_0008d8ec(x + 0x6E, y + 4, ARMY_ORG_WORKSPACE->legions[((Main87 *)g_army_org_workspace)->row18E].field_07, ((Main87 *)g_army_org_workspace)->col198);
        return;
    }
    func_00087200((x + 4), y + 4, 4);
    func_00087200((x + 0x17), y + 4, 0);
    func_000885a8(x + 0x2C, y + 4, ARMY_ORG_WORKSPACE->squads[sq].number, 2);
    func_0008d66c(ARMY_ORG_WORKSPACE->legions[((Main87 *)g_army_org_workspace)->row18E].field_0A, x + 0x5C, y + 0x20);
    if (ARMY_ORG_WORKSPACE->squads[sq].legion != 0xFF) {
        u16 r = func_000bd0d8(sq);
        func_0008d8ec(x + 0x6E, y + 4, ARMY_ORG_WORKSPACE->legions[ARMY_ORG_WORKSPACE->squads[sq].legion].field_07, r);
    }
    D_80179034((signed char *)&D_80193BC0_copy[ARMY_ORG_WORKSPACE->squads[sq].members[ARMY_ORG_WORKSPACE->squads[sq].leader] * 56], x + 4, y + 0xC);
}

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

#define RESOLVE_MEMBER_CLASS(member_id, out_char, out_primary, out_secondary) \
    if ((member_id) >= PLAYER_CHARACTER_TABLE_COUNT) { \
        (out_char) = &g_player_character_records[0].record; \
        (out_secondary) = 1; \
        (out_primary) = 1; \
    } else { \
        (out_char) = &g_player_character_records[(member_id)].record; \
        (out_primary) = (out_char)->primary_class_id; \
        (out_secondary) = (out_char)->secondary_class_id; \
    }

void func_000a1554(s32 unused, s32 window_address, u8 layer)
{
    ArmyOrgWindow *window = (ArmyOrgWindow *)window_address;
    s32 x, y;
    s32 member;
    s32 primary, secondary;
    CharacterRecord *character;
    s32 slot, row;
    void *attack_name = D_801EF890;
    s32 extra = 0;
    u8 *state;
    s32 alpha = *(s16 *)((u8 *)window + 0xE0 + layer * 2);

    if (!alpha) {
        return;
    }
    x = window->current[0];
    y = window->current[1];
    {
        CombatDrawCommand *combine;
        s32 mode;

        COMBAT_DRAW_PAIR(0xFA000000, 0xFFFFFF00 | alpha);
        COMBAT_DRAW_PAIR(0xE3000C00, 0);
        COMBAT_DRAW_PAIR(0xE3001201, 0);
        if (alpha == 255) {
            COMBAT_DRAW_PAIR(0xE200001C, 0x0F0A7008);
        } else {
            COMBAT_DRAW_PAIR(0xE200001C, 0x00504240);
        }
        combine = g_display_list_cursor;
        combine->first = 0xFC119623;
        combine->second = 0xFF2FFFFF;
        state = g_army_org_workspace;
        slot = *(u16 *)(state + 0x19A);
        mode = *(u16 *)(state + 0x182);
        g_display_list_cursor = combine + 1;
        if (mode == 1) {
            if (!state[0x9A]) {
                member = func_000c1578(*(u16 *)(state + 0x18C), slot);
            } else {
                member = *(s16 *)(state + 0x18A);
                slot = *(u16 *)(state + 0x19C);
            }
            RESOLVE_MEMBER_CLASS(member, character, primary, secondary);
        } else if (!*(u16 *)(state + 0x134) || (*(u16 *)(state + 0xA4) & 0x200)) {
            u16 squad = *(u16 *)(state + 0x18C);
            if (squad >= 128) {
                member = ARMY_ORG_EMPTY_SLOT;
            } else {
                member = ((ArmyOrgWorkspace *)state)->squads[squad].members[slot];
            }
            RESOLVE_MEMBER_CLASS(member, character, primary, secondary);
        } else {
            member = *(s16 *)(state + 0x18A);
            RESOLVE_MEMBER_CLASS(member, character, primary, secondary);
        }
    }
    row = 2 - (slot / 3);
    if (member == ARMY_ORG_EMPTY_SLOT) {
        if (*(u16 *)(g_army_org_workspace + 0x134) || !(*(u16 *)(g_army_org_workspace + 0xA4) & 0x200)) {
            func_0008acf0(x, y + 4, *(s16 *)((u8 *)window + 0xE0 + layer * 2), 0);
        }
        return;
    }
    if (member == 0) {
        load_panel_numbers();
        func_0004ef34(D_801EE4EC[0], x + 16, y + 14);
        return;
    }
    if (member >= PLAYER_CHARACTER_TABLE_COUNT) {
        func_0004ef34(D_801EEEEC, x + 40, y + 12);
    } else {
        func_0004ef34(character, x + 40, y + 12);
    }
    if (slot < 9) {
        u8 attack;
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
        func_00089f34(x + 24, y + 29, category, *(s16 *)((u8 *)window + 0xE0 + layer * 2));
        army_org_panel_set_alpha(*(s16 *)((u8 *)window + 0xE0 + layer * 2));
    }
    if (member < PLAYER_CHARACTER_TABLE_COUNT) {
        func_0008d454(x + 20, y + 14, character->alignment);
    }
    load_panel_numbers();
    if (member < PLAYER_CHARACTER_TABLE_COUNT) {
        func_00087200(x + 4, y + 4, 1);
        draw_hp(x + 56, y + 4, character->hp, character->max_hp);
        draw_alignment_mark(x + 20, y + 14, character->alignment);
        func_000885a8(x + 19, y + 4, character->level, 0);
        func_000885a8(x + 46, y + 4, class_get_item_capacity(primary, secondary), 1);
    } else {
        draw_hp(x + 56, y + 4, g_player_soldier_hp_table[member], D_80190F82.pool.maximum);
        func_000885a8(x + 46, y + 4, 1, 1);
        func_000885a8(x + 8, y + 4, func_000b86f8((u8)member), 1);
        func_00087200(x + 16, y + 4, 7);
        func_000885a8(x + 24, y + 4, 3, 1);
    }
    if (slot < 9) {
        if (member != ARMY_ORG_EMPTY_SLOT && (ARMY_ORG_WORKSPACE->members[member].flags & ARMY_ORG_FLAG_ASSIGNED)) {
            s32 squad_index = (u8)func_000ba8a8((u8)member);
            if (squad_index != ARMY_ORG_EMPTY_SLOT) {
                u8 *squad_base = g_army_org_workspace;
                ArmyOrgWorkspace *squad_view = (ArmyOrgWorkspace *)(squad_base + squad_index * (s32)sizeof(ArmyOrgSquad));
                u8 leader = squad_view->squads[0].members[squad_view->squads[0].leader];
                CharacterRecord *record = &g_player_character_records[leader].record;
                if (record->secondary_class_id == 0x21 && leader != member && record->hp &&
                    !(record->status_flags & CHARACTER_STATUS_PETRIFIED)) {
                    extra = 1;
                }
            }
        }
        func_00088dd8(x + 112, y + 34, (u8)class_get_row_attack_count(primary, secondary, (u8)row) + extra);
    }
    draw_element(x + 4, y + 12, character->element);
    draw_member_footer(x + 36, y + 3);
    if (slot < 9) {
        func_0004ef34(attack_name, x + 24, y + 30);
    }
}

static inline s16 panel_alpha(ArmyOrgWindow *window, u8 layer)
{
    return *(s16 *)((u8 *)window + 0xE0 + layer * 2);
}

#define PANEL_HALF(state, offset) (*(u16 *)((state) + (offset)))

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
        draw_hp(x + 56, y + 4, g_player_soldier_hp_table[member], D_80190F82.pool.maximum);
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

#define DETAIL_WS ((DetailWorkspace *)g_army_org_workspace)

static inline void draw_detail_alignment_mark(s32 x, s32 y, u8 alignment)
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
    {
        s32 dx = band * 2 - 12;
        func_00087200(x - dx, y + 8, icon);
    }
}

static inline void draw_leadership_icon(s32 x, s32 y, s32 primary, s32 secondary)
{
    s32 badge = class_get_leadership(primary, secondary);

    if (badge) {
        ArmyOrgPanelAssets *assets;
        u8 *palette;

        COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
        assets = ARMY_ORG_PANEL_ASSETS;
        palette = assets->palette + 0x40;
        if (badge == 2) {
            palette = assets->palette + 0x60;
        }
        func_00087b30(palette, assets->image + ((badge << 7) + 0x450), 16, 16, 2);
        func_00087200(x, y, 13);
    }
}

static inline void draw_member_icon(s32 x, s32 y)
{
    ArmyOrgPanelAssets *assets;

    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_801EE868);
    assets = ARMY_ORG_PANEL_ASSETS;
    func_00087b30(assets->palette + 0x3C0, assets->image + 0x3248, 32, 40, 2);
    func_00087200(x, y, 0x12);
}

static inline void draw_empty_detail(s32 x, s32 y, ArmyOrgWindow *window, u8 layer)
{
    s32 top = y + 4;

    func_0008acf0(x + 104, y + 33, *(s16 *)((u8 *)window + layer * 2 + 0xE0), 0);
    draw_element(x + 14, y + 18, 0);
    draw_member_icon(x + 238, y + 22);
    load_panel_numbers();
    func_00087200(x + 2, top, 0);
    func_00087200(x + 88, top, 1);
    func_00087200(x + 124, top, 3);
    func_00087200(x + 198, top, 2);
    func_00087200(x + 240, top, 7);
    draw_member_footer(x + 168, y + 3);
    func_0008c930(x + 2, y + 66, ARMY_ORG_EMPTY_SLOT, *(s16 *)((u8 *)window + layer * 2 + 0xE0));
}

static inline void draw_detail_marker(s32 x, s32 y, u8 *window_bytes, u8 layer)
{
    DetailWorkspace *ws = DETAIL_WS;

    if ((ws->marker_slot != 0) && (*(s16 *)((u8 *)(((u8)layer) * 2 + window_bytes) + 0xE0) == 0xFF)) {
        s32 anim_shift;
        s32 marker_x;
        s32 marker_y;

        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xED000000, 0x4FC3BC);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        if (ws->marker_slots[ws->marker_slot - 1].flag != 0) {
            anim_shift = D_801EE370[(u16)(ws->anim_frame % 9)];
            COMBAT_DRAW_PAIR(0xDE000000, (u32)D_060059E8);
        } else {
            s32 shift = D_801EE370[(u16)(ws->anim_frame % 9)];
            COMBAT_DRAW_PAIR(0xDE000000, (u32)D_06005A70);
            anim_shift = -shift;
        }
        if (DETAIL_WS->marker_active != 0) {
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            COMBAT_DRAW_PAIR(0xFA000000, (u32)-0x5A);
            COMBAT_DRAW_PAIR(0xE200001C, 0x504240);
        }
        {
            DetailWorkspace *cur = DETAIL_WS;
            s32 base_x = x + anim_shift;
            s32 dx = ((cur->marker_slot & 1) * 0x28) - 0x94;
            s32 dy = ((u16)(cur->marker_slot / 3) * 0x1C) + 0x48;

            marker_x = base_x - dx;
            marker_y = y + dy;
        }
        func_00087200(marker_x, marker_y, 0x46);
        {
            DetailWorkspace *post_ws = DETAIL_WS;
            if (post_ws->marker_active != 0) {
                s32 offset_idx;
                s32 icon_dx;
                s32 icon_dy;

                COMBAT_DRAW_PAIR(0xE7000000, 0);
                COMBAT_DRAW_PAIR(0xFA000000, (u8)((ArmyOrgWindow *)(((u8)layer) * 2 + window_bytes))->alpha | 0xFFFFFF00u);
                COMBAT_DRAW_PAIR(0xE200001C, 0x504240);
                offset_idx = (post_ws->marker_slot - 1) * 2;
                icon_dx = D_801EEF50[offset_idx];
                icon_dy = D_801EEF50[offset_idx + 1];
                func_00087b30(post_ws->palette + D_801EE388[0], post_ws->image + 0x8F0, 16, 16, 2);
                func_00087200(marker_x + icon_dx, marker_y + icon_dy, 0x3F);
            }
        }
    }
}

void func_000a2df4(s32 unused, s32 window_address, u8 layer)
{
    u8 *window_bytes = (u8 *)window_address;
    s32 portrait_ox;
    s32 primary;
    s32 character_member;
    s32 alpha;
    s32 member;
    s32 x;
    s32 y;
    s32 secondary;
    CharacterRecord56 *character;
    ArmyOrgWindow *window = (ArmyOrgWindow *)window_bytes;

    alpha = ((s16 *)((u8 *)window + 0xE0))[layer];
    x = window->current[0];
    y = window->current[1];
    if (alpha != 0) {
        {
            CombatDrawCommand *combine;

            COMBAT_DRAW_PAIR(0xFA000000, 0xFFFFFF00 | alpha);
            COMBAT_DRAW_PAIR(0xE3000C00, 0);
            COMBAT_DRAW_PAIR(0xE3001201, 0);
            if (alpha == 255) {
                COMBAT_DRAW_PAIR(0xE200001C, 0x0F0A7008);
            } else {
                COMBAT_DRAW_PAIR(0xE200001C, 0x00504240);
            }
            combine = g_display_list_cursor;
            combine->first = 0xFC119623;
            combine->second = 0xFF2FFFFF;
            member = *(s16 *)(g_army_org_workspace + 0x18A);
            g_display_list_cursor = combine + 1;
        }
        if (member >= PLAYER_CHARACTER_TABLE_COUNT) {
            character = g_player_character_records;
            secondary = 1;
            primary = 1;
        } else {
            character = &g_player_character_records[member];
            primary = character->record.primary_class_id;
            secondary = character->record.secondary_class_id;
        }
        if (member == ARMY_ORG_EMPTY_SLOT) {
            draw_empty_detail(x, y, (ArmyOrgWindow *)window_bytes, layer);
            return;
        }
        character_member = member < PLAYER_CHARACTER_TABLE_COUNT ? member : 0;
        if (character_member) {
            func_0008d454(x + 32, y + 18, character->record.alignment);
            draw_leadership_icon(x + 2, y + 17, primary, secondary);
        }
        draw_element(x + 14, y + 18, character->record.element);
        if (character_member) {
            func_0004ef34(character, x + 4, y + 36);
        } else {
            func_0004ef34(D_801EE4E8, x + 4, y + 36);
        }
        {
            void *cls_name = (void *)class_get_name(primary, secondary);
            func_0004ef34(cls_name, x + 4, y + 52);
        }
        draw_member_icon(x + 238, y + 22);
        load_panel_numbers();
        if (member == 0) {
            s32 top = y + 4;
            func_000885a8(x + 8, top, (s32)D_80190F81, 3);
            func_00087200(x + 0x20, top, 7);
            func_000885a8(x + 0x2A, top, (s32)*D_80190F80, 3);
        }
        if (character_member) {
            s32 top;
            draw_detail_alignment_mark(x + 32, y + 18, character->record.alignment);
            top = y + 4;
            func_00087200(x + 2, top, 0);
            func_00087200(x + 88, top, 1);
            func_00087200(x + 124, top, 3);
            draw_hp(x + 198, top, character->record.hp, character->record.max_hp);
            func_000885a8(x + 19, top, character->field_34, 2);
            func_000885a8(x + 103, top, character->record.level, 0);
            func_000885a8(x + 143, top, character->experience, 0);
            func_000885a8(x + 178, top, class_get_item_capacity(primary, secondary), 1);
        } else {
            s32 top = y + 4;
            func_000885a8(x + 178, top, 1, 1);
            if (member >= PLAYER_CHARACTER_TABLE_COUNT) {
                func_000885a8(x + 8, top, func_000b86f8((u8)member), 1);
                func_00087200(x + 19, top, 7);
                func_000885a8(x + 31, top, 3, 1);
                draw_hp(x + 198, top, g_player_soldier_hp_table[member], D_80190F82.pool.maximum);
            }
        }
        func_000885a8(x + 0xB2, y + 4, class_get_item_capacity(primary, secondary) & 0xFF, 1);
        {
            u8 *window_layer = (u8 *)(((u8)layer) * 2 + (u32)window_bytes);
            func_000893d0(x + 0xFA, y + 0x1E, character_member, *(s16 *)(window_layer + 0xE0));
            draw_member_footer(x + 168, y + 3);
            func_00089544(x + 0x2A, y + 0x14, member, *(s16 *)(window_layer + 0xE0));
            if (secondary >= 0) {
                DetailWorkspace *ws;

                func_0008c930(x + 2, y + 0x42, character_member, *(s16 *)(window_layer + 0xE0));
                ws = DETAIL_WS;
                if (ws->portraits[ws->portrait_slot] != 0) {
                    s32 clip_y = *(s32 *)(window_bytes + 0x10) + 0x71;
                    s32 max_y = *(s32 *)(window_bytes + 0x18);
                    s32 scissor_bottom;
                    s32 portrait_oy;

                    if (clip_y <= (max_y - 5)) {
                        scissor_bottom = clip_y;
                    } else {
                        scissor_bottom = max_y - 1;
                    }
                    portrait_oy = D_801EE4F0[secondary - 1][1];
                    portrait_ox = D_801EE4F0[secondary - 1][0];
                    if (((secondary == 0x30) | (secondary == 0x33)) || secondary == 0x34) {
                        if (g_player_character_records[member].record.status_flags & CHARACTER_STATUS_PETRIFIED) {
                            if (secondary == 0x30) {
                                portrait_oy -= 0xE;
                            } else {
                                portrait_oy -= 9;
                            }
                        }
                    }
                    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_801EE868);
                    COMBAT_DRAW_PAIR(0xE3001201, 0x2000);
                    func_00087b30(DETAIL_WS->palette + 0x20, DETAIL_WS->image + 0x80, 48, 48, 2);
                    func_00087200(x + 0x70, y + 0x44, 0x1D);
                    COMBAT_DRAW_PAIR(0xE7000000, 0);
                    COMBAT_DRAW_PAIR(0xE3001001, 0);
                    COMBAT_DRAW_PAIR(0xE200001C, 0x005041C8);
                    COMBAT_DRAW_PAIR(0xE3001201, 0x2000);
                    COMBAT_DRAW_PAIR(0xE7000000, 0);
                    {
                        CombatDrawCommand *scissor = g_display_list_cursor++;
                        s32 left = x + 0x71;
                        s32 top;
                        s32 right;
                        s32 w0_base;
                        s32 w0;
                        s32 w1_hi;

                        if (left >= 0) {
                            w0_base = (((s32)((float)left * 4.0f) & 0xFFF) << 12) | 0xED000000;
                        } else {
                            w0_base = 0xED000000;
                        }
                        top = *(s32 *)(window_bytes + 0x10) + 0x45;
                        w0 = w0_base;
                        if (top >= 0) {
                            w0 |= (s32)((float)top * 4.0f) & 0xFFF;
                        }
                        right = x + 0x9F;
                        scissor->first = w0;
                        if (right != 0x140) {
                            w1_hi = ((s32)((float)right * 4.0f) & 0xFFF) << 12;
                        } else {
                            w1_hi = 0x4FC000;
                        }
                        scissor->second = w1_hi | (scissor_bottom == 0xF0 ? 0x3BC : ((s32)((float)scissor_bottom * 4.0f) & 0xFFF));
                    }
                    {
                        CombatDrawCommand *cmd = g_display_list_cursor;
                        DetailWorkspace *cur = DETAIL_WS;
                        s32 ox;
                        s32 oy;

                        cmd->first = 0xE7000000;
                        cmd->second = 0;
                        g_display_list_cursor = cmd + 1;
                        ox = portrait_ox + 0x88;
                        oy = portrait_oy + 0x70;
                        func_00070988(cur->portraits[cur->portrait_slot], x + ox, y + oy);
                    }
                    COMBAT_DRAW_PAIR(0xE200001C, 0x0F0A7008);
                    COMBAT_DRAW_PAIR(0xE7000000, 0);
                }
            }
        }
        draw_detail_marker(x, y, window_bytes, layer);
    }
}

#define EQUIP_WS ((EquipDetailWorkspace *)g_army_org_workspace)

void func_000a3f2c(s32 unused, s32 window_address, u8 page)
{
    s32 initial_alpha;
    s32 left;
    s32 top;
    s32 member;
    s32 panel_index;
    CharacterRecord56 *character;
    s32 class_id;

    initial_alpha = ((s16 *)(((u8 *)window_address) + 0xE0))[page];
    if (initial_alpha != 0) {
        army_org_panel_set_alpha(initial_alpha);
        left = ((s32 *)((u8 *)window_address))[3];
        top = ((s32 *)((u8 *)window_address))[4] + 2;
        if (((u16 *)((u8 *)window_address))[119] & 1) {
            EquipDetailWorkspace *ws = EQUIP_WS;
            member = ws->alt_member;
            panel_index = ws->portrait_slot == 0;
        } else {
            EquipDetailWorkspace *ws = EQUIP_WS;
            panel_index = ws->portrait_slot;
            member = ws->selected_member;
        }
        if ((member != 0) & (member < PLAYER_CHARACTER_TABLE_COUNT)) {
            character = &g_player_character_records[member];
            class_id = character->record.secondary_class_id;
        } else {
            character = g_player_character_records;
            class_id = 1;
        }
        {
            CombatDrawCommand *cmd = g_display_list_cursor;
            EquipDetailWorkspace *ws = EQUIP_WS;
            cmd->first = 0xDE000000;
            cmd->second = (u32)D_801EE868;
            g_display_list_cursor = cmd + 1;
            func_00087b30(ws->palette + 0x3C0, ws->image + 0x3248, 32, 40, 2);
            func_00087200(left + 0xEE, top + 0x26, 0x12);
        }
        load_panel_numbers();
        if (member < ARMY_ORG_EMPTY_SLOT) {
            /* Keep this draw in its own scope for KMC's window and portrait register allocation. */
            do {
                func_000893d0(left + 0xFA, top + 0x2C, member, ((s16 *)(((u8 *)window_address) + 0xE0))[page]);
            } while (0);
        }
        func_0008e728(left + 0x30, top + 0x22, 0, member & 0xFF);
        func_00089544(left + 0x2A, top + 0x24, member, ((s16 *)(((u8 *)window_address) + 0xE0))[page]);
        army_org_panel_set_alpha(((s16 *)(((u8 *)window_address) + 0xE0))[(s8)page & 0xFF]);
        if ((member == ARMY_ORG_EMPTY_SLOT) | (member < PLAYER_CHARACTER_TABLE_COUNT)) {
            func_0008c930(left + 2, top + 0x4E, member, ((s16 *)(((u8 *)window_address) + 0xE0))[page]);
        } else {
            func_0008c930(left + 2, top + 0x4E, 0, ((s16 *)(((u8 *)window_address) + 0xE0))[page]);
        }
        if (member != ARMY_ORG_EMPTY_SLOT) {
            if (class_id != 0) {
                EquipDetailWorkspace *ws = EQUIP_WS;
                if (ws->face_images[panel_index] != 0) {
                    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_801EE868);
                    func_00087dec(ws->face_palettes[panel_index], ws->face_images[panel_index], 40, 48);
                    func_00087200(left + 4, top + 0x20, 0x1C);
                    if ((member < PLAYER_CHARACTER_TABLE_COUNT && character->record.hp == 0) ||
                        (member >= PLAYER_CHARACTER_TABLE_COUNT && g_player_soldier_hp_table[member] == 0)) {
                        s32 rect_alpha;
                        COMBAT_DRAW_PAIR(0xFCFFFFFF, 0xFFFDF6FB);
                        COMBAT_DRAW_PAIR(0xE200001C, 0x005041C8);
                        COMBAT_DRAW_PAIR(0xFA000000, 0x80);
                        COMBAT_DRAW_PAIR(0xE7000000, 0);
                        {
                            u32 lower_right_x = (((left + 0x2C) * 4) & 0xFFF) << 12;
                            u32 lower_right_y = (((top + 0x50) * 4) & 0xFFF) | 0xE4000000u;
                            COMBAT_DRAW_PAIR(
                                lower_right_x | lower_right_y,
                                ((((left + 4) * 4) & 0xFFF) << 12) | (((top + 0x20) * 4) & 0xFFF));
                        }
                        COMBAT_DRAW_PAIR(0xE1000000, 0);
                        COMBAT_DRAW_PAIR(0xF1000000, 0);
                        COMBAT_DRAW_PAIR(0xE7000000, 0);
                        rect_alpha = ((s16 *)(((u8 *)window_address) + 0xE0))[page];
                        army_org_panel_set_alpha(rect_alpha);
                    }
                    func_0008db5c(left + 4, top + 0x20, left + 0x2C, top + 0x50);
                }
                if (EQUIP_WS->portraits[panel_index] != 0) {
                    s32 portrait_oy = D_801EE4F0[class_id - 1][1];
                    s32 portrait_ox = D_801EE4F0[class_id - 1][0];
                    s32 clip_bottom;

                    if (((class_id == 0x30) | (class_id == 0x33)) || class_id == 0x34) {
                        if (g_player_character_records[member].record.status_flags & CHARACTER_STATUS_PETRIFIED) {
                            if (class_id == 0x30) {
                                portrait_oy -= 0xE;
                            } else {
                                portrait_oy -= 9;
                            }
                        }
                    }
                    {
                        s32 clip_y = ((s32 *)((u8 *)window_address))[4] + 0x81;
                        s32 max_y = ((s32 *)((u8 *)window_address))[6];
                        if (clip_y <= (max_y - 5)) {
                            clip_bottom = clip_y;
                        } else {
                            clip_bottom = max_y - 1;
                        }
                    }
                    {
                        CombatDrawCommand *cmd = g_display_list_cursor;
                        EquipDetailWorkspace *cur = EQUIP_WS;
                        cmd->first = 0xDE000000;
                        cmd->second = (u32)D_801EE868;
                        g_display_list_cursor = cmd + 1;
                        func_00087b30(cur->palette + 0x20, cur->image + 0x80, 48, 46, 2);
                        func_00087200(left + 0x70, top + 0x52, 0x1D);
                    }
                    COMBAT_DRAW_PAIR(0xE7000000, 0);
                    COMBAT_DRAW_PAIR(0xE3001001, 0);
                    COMBAT_DRAW_PAIR(0xE200001C, 0x005041C8);
                    COMBAT_DRAW_PAIR(0xE3001201, 0x2000);
                    COMBAT_DRAW_PAIR(0xE7000000, 0);
                    {
                        CombatDrawCommand *scissor = g_display_list_cursor++;
                        s32 clip_left = left + 0x71;
                        s32 clip_top;
                        s32 clip_right;
                        s32 w0_base;
                        s32 w0;
                        s32 w1_hi;

                        if (clip_left >= 0) {
                            w0_base = (((s32)((float)clip_left * 4.0f) & 0xFFF) << 12) | 0xED000000;
                        } else {
                            w0_base = 0xED000000;
                        }
                        clip_top = ((s32 *)((u8 *)window_address))[4] + 0x55;
                        w0 = w0_base;
                        if (clip_top >= 0) {
                            w0 |= (s32)((float)clip_top * 4.0f) & 0xFFF;
                        }
                        clip_right = left + 0x9F;
                        scissor->first = w0;
                        if (clip_right != 0x140) {
                            w1_hi = ((s32)((float)clip_right * 4.0f) & 0xFFF) << 12;
                        } else {
                            w1_hi = 0x4FC000;
                        }
                        scissor->second = w1_hi | (clip_bottom == 0xF0 ? 0x3BC : ((s32)((float)clip_bottom * 4.0f) & 0xFFF));
                    }
                    {
                        CombatDrawCommand *cmd = g_display_list_cursor;
                        EquipDetailWorkspace *cur = EQUIP_WS;
                        s32 ox = portrait_ox + 0x88;
                        s32 oy = portrait_oy + 0x7C;
                        cmd->first = 0xE7000000;
                        cmd->second = 0;
                        g_display_list_cursor = cmd + 1;
                        func_00070988(cur->portraits[panel_index], left + ox, top + oy);
                    }
                    COMBAT_DRAW_PAIR(0xE200001C, 0x0F0A7008);
                    COMBAT_DRAW_PAIR(0xE7000000, 0);
                }
            }
        }
    }
}

void func_000a49b0(s32 a, s32 b, u8 c) {
    func_000a0560(a, b, c);
    func_000a3f2c(a, b, c);
}
