#include "game/army_org_class_panel_draw.h"
#include "game/army_org_formation_rows.h"
#include "game/character_equipment_preview.h"
#include "game/equipment_data.h"

extern u8 D_060000A0[];
extern u8 D_060000C0[];

u8 attack_resolve_effective_category(u8 *attack, s32 primary, s32 secondary, s32 id,
                                     u8 element, u16 first, u16 second, u16 third, u16 fourth);
u16 func_000bdb74(u8 table, u8 member, u8 row);
u16 func_000bddcc(u8 table, u8 member, u8 row);
u16 func_000be024(u8 table, u8 member, u8 row);
s32 func_000ba8a8(s32 member);
void func_0008a3e0(s32 x, s32 y, u8 *modes, s32 alpha);
void func_00088dd8(s32 x, s32 y, s32 count);
void func_000881dc(s32 difference);

typedef struct {
    u8 attack[8];
    u8 category[8];
    char *name[4];
    char *preview_name[4];
    u8 preview_attack[8];
    u16 equipment[4];
    s32 power[4];
    s32 preview_power[4];
} AttackPanel;

static inline void resolve_attack(u8 *attack, u8 primary, u8 secondary, u8 id, u8 element, u16 *equipment)
{
    attack_resolve_effective_category(attack, primary, secondary, id, element,
                                      equipment[0], equipment[1], equipment[2], equipment[3]);
}

static inline void draw_attack_icon(s32 x, s32 y, u8 category)
{
    if (category == 3) {
        func_00087200(x, y, 17);
    } else {
        func_00087200(x, y, 16);
    }
}

static inline s32 row_y(s32 base_y, s32 offset)
{
    return base_y + offset;
}

static inline void attack_palette(u32 palette)
{
    COMBAT_DRAW_PAIR(0xFD100000, palette);
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

void func_00089544(s32 x, s32 y, s32 character, s32 alpha)
{
    AttackPanel panel;
    u8 attack;
    u8 preview;
    CharacterRecord *record;
    u32 ch = (u8)character;
    s32 member;
    u8 primary;
    u8 secondary;
    u8 element;
    u8 slot;
    u8 unequip;
    s32 bonus;
    s32 i;
    s32 row;
    u8 *state;

    member = (ch == 255 || ch < 100) ? ch : 0;
    bonus = 0;
    slot = 0;
    unequip = 0;
    if (member == 255) {
        return;
    }

    record = &g_player_character_records[member].record;
    primary = record->primary_class_id;
    secondary = record->secondary_class_id;
    element = record->element;
    state = g_army_org_workspace;
    if (*(u16 *)(state + PREVIEW_FLAGS_OFFSET) & 0x10) {
        slot = *(u16 *)(state + PREVIEW_EQUIPMENT_SLOT_OFFSET);
    }
    if (*(u16 *)(state + PREVIEW_FLAGS_OFFSET) & 0x40) {
        unequip = 1;
    }
    if (*(u8 *)((u32)state + (ch << 1) + 0x1872) & 8) {
        u8 squad_index = (u8)func_000ba8a8(ch);
        if (squad_index != 255) {
            u8 *ws = g_army_org_workspace;
            u8 *squad_base = ws + squad_index * 0x36;
            u8 leader = *(squad_base + squad_base[0x117F] + 0x1180);
            CharacterRecord *other = &g_player_character_records[leader].record;
            if (other->secondary_class_id == 0x21) {
                if (leader != member && other->hp && !(other->status_flags & CHARACTER_STATUS_PETRIFIED)) {
                    bonus = 1;
                }
            }
        }
    }

    for (row = 0; row < 3; row++) {
        ArmyOrgRowAttackSelector *row_attacks = (ArmyOrgRowAttackSelector *)data_000dbdd8.attack_for_row;

        panel.equipment[0] = record->equipment_slot_0;
        panel.equipment[1] = record->equipment_slot_1;
        panel.equipment[2] = record->equipment_slot_2;
        panel.equipment[3] = record->equipment_slot_3;
        panel.attack[row] = row_attacks[row](primary, secondary);
        attack = panel.attack[row];
        resolve_attack(&attack, primary, secondary, panel.attack[row], element, panel.equipment);
        panel.category[row] = attack_get_category(attack);
        panel.name[row] = attack_get_name(attack);
        if ((u32)(g_attack_table[attack].field_06[1] - 1) < 2) {
            switch (panel.category[row]) {
            case 3:
                panel.power[row] = func_000be024(0, member, row);
                break;
            case 4:
            case 5:
                panel.power[row] = func_000bdb74(0, member, row);
                break;
            default:
                panel.power[row] = func_000bddcc(0, member, row);
                break;
            }
        } else {
            panel.power[row] = 0;
        }
        panel.preview_power[row] = panel.power[row];
        panel.preview_attack[row] = panel.attack[row];
        panel.preview_name[row] = panel.name[row];
        if ((u8)(slot | unequip) != 0) {
            if (slot != 0) {
                u8 *menu = g_army_org_workspace;
                u16 index = ((u16 *)(menu + PREVIEW_INVENTORY_INDICES_OFFSET))[*(s16 *)(menu + PREVIEW_SELECTION_INDEX_OFFSET)];
                u16 item = g_equipment_inventory[index].equipment_id;
                u16 equipped = g_army_org_default_equipment_getters[slot - 1](primary, secondary);
                if (equipped != item) {
                    panel.equipment[slot - 1] = item;
                    *(u16 *)(g_army_org_workspace + PREVIEW_FLAGS_OFFSET) |= PREVIEW_FLAG_INVENTORY;
                } else if ((u16)g_army_org_default_equipment_getters[slot - 1](primary, secondary) == equipped) {
                    panel.equipment[slot - 1] = 0;
                    *(u16 *)(g_army_org_workspace + PREVIEW_FLAGS_OFFSET) |= PREVIEW_FLAG_INVENTORY;
                }
            } else if (unequip != 0) {
                panel.equipment[3] = 0;
                panel.equipment[2] = 0;
                panel.equipment[1] = 0;
                panel.equipment[0] = 0;
                *(u16 *)(g_army_org_workspace + PREVIEW_FLAGS_OFFSET) |= PREVIEW_FLAG_CLASS_EQUIPMENT;
            }
            panel.preview_attack[row] = row_attacks[row](primary, secondary);
            preview = panel.preview_attack[row];
            resolve_attack(&preview, primary, secondary, panel.preview_attack[row], element, panel.equipment);
            panel.category[row] = attack_get_category(preview);
            panel.preview_name[row] = attack_get_name(preview);
            if ((u32)(g_attack_table[preview].field_06[1] - 1) < 2) {
                switch (panel.category[row]) {
                case 3:
                    panel.preview_power[row] = func_000be024(0, member, row);
                    break;
                case 4:
                case 5:
                    panel.preview_power[row] = func_000bdb74(0, member, row);
                    break;
                default:
                    panel.preview_power[row] = func_000bddcc(0, member, row);
                    break;
                }
            } else {
                panel.preview_power[row] = 0;
            }
            *(u16 *)(g_army_org_workspace + PREVIEW_FLAGS_OFFSET) &= ~(PREVIEW_FLAG_CLASS_EQUIPMENT | PREVIEW_FLAG_INVENTORY);
        }
    }

    func_0008a3e0(x + 74, y - 3, panel.category, alpha);
    func_00087b30(ARMY_ORG_PANEL_ASSETS->palette + 0x380, ARMY_ORG_PANEL_ASSETS->image + 0x2E48, 32, 48, 2);
    draw_attack_icon(x + 162, y - 4, panel.category[0]);
    draw_attack_icon(x + 162, y + 12, panel.category[1]);
    draw_attack_icon(x + 162, y + 28, panel.category[2]);
    load_panel_numbers();
    for (i = 0; i < 3; i++) {
        attack_palette((u32)D_060000C0);
        func_00088dd8(x + 182, row_y(y, i * 16 + 3), (u8)class_get_row_attack_count(primary, secondary, (u8)i) + bonus);
        if (panel.power[i] != panel.preview_power[i]) {
            func_000881dc(panel.preview_power[i] - panel.power[i]);
            panel.power[i] = panel.preview_power[i];
        }
        func_000885a8(x + 161, row_y(y, i * 16 + 5), panel.power[i] > 999 ? 999 : panel.power[i], -3);
    }
    COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
    func_00087b30(ARMY_ORG_PANEL_ASSETS->palette + 0x340, ARMY_ORG_PANEL_ASSETS->image + 0x2B28, 32, 50, 2);
    func_00087200(x + 52, y - 5, 15);
    for (i = 0; i < 3; i++) {
        char *label;

        if (panel.name[i] != panel.preview_name[i]) {
            panel.name[i] = panel.preview_name[i];
            func_00050604();
            attack_palette((u32)D_060000A0);
        } else {
            func_00050614();
        }
        label = panel.name[i];
        func_0004ef34(label, x + 74, row_y(y, i * 16 - 2));
        func_00050614();
    }
}
