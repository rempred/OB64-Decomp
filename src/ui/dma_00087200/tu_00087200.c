#include "common/types.h"
#include "game/army_org.h"
#include "game/army_org_class_panel_draw.h"
#include "game/army_org_draw_calls.h"
#include "game/army_org_formation_rows.h"
#include "game/army_org_highlight_strip.h"
#include "game/army_org_icon_texture.h"
#include "game/character_equipment_preview.h"
#include "game/combat_draw_commands.h"
#include "game/equipment_data.h"
#include "game/scenario_panel_rect.h"

typedef struct { s32 cms, cmt, mask_s, mask_t; } TileMode;

typedef struct {
    u32 c[4][4];
} Pal87;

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

extern TileMode D_801EECD8[];
extern Pal87 D_801EF8A8;
extern u8 D_060000C0[];
extern u8 D_06000100[];
extern u8 D_06000120[];
extern u8 D_060000A0[];

extern int __builtin_abs(int number);
u16 func_000be27c(u8, u8);
u16 func_000be494(u8, u8);
u8 attack_resolve_effective_category(u8 *attack, s32 primary, s32 secondary, s32 id,
                                     u8 element, u16 first, u16 second, u16 third, u16 fourth);
u16 func_000bdb74(u8 table, u8 member, u8 row);
u16 func_000bddcc(u8 table, u8 member, u8 row);
u16 func_000be024(u8 table, u8 member, u8 row);
s32 func_000ba8a8(s32 member);

static void func_0008a3e0(s32 x, s32 y, u8 *modes, s32 alpha);

void func_00087200(s32 x, s32 y, s32 index)
{
    Icon151 *icon = &D_801EE888[(u16)index];
    PANEL_RECT(x, y, x + icon->w, y + icon->h, icon->s, icon->t);
}

void func_000873a0(s32 x, s32 y, s32 right, s32 index) {
    Icon151 *icon = &D_801EE888[(u16)index];
    PANEL_RECT(x, y, right, y + icon->h, icon->s, icon->t);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

void func_0008754c(s32 x, s32 y, s32 right, s32 index) {
    Icon151 *icon = &D_801EE888[(u16)index];
    PANEL_RECT(x, y, right, y + icon->h, icon->s, icon->t);
}

#define STRIP_STEP(left, right) (0x400 / (((right) - (left)) / 16))
#define DRAW_STRIP(left, top, right, bottom, row) { \
    COMBAT_DRAW_PAIR(0xE7000000, 0); \
    COMBAT_DRAW_PAIR(0xE4000000 | COMBAT_DRAW_FIELD(PANEL_POSITIVE(PANEL_QUARTER(right)), 12, 12) | \
                     COMBAT_DRAW_FIELD(PANEL_POSITIVE(PANEL_QUARTER(bottom)), 0, 12), \
                     COMBAT_DRAW_FIELD(PANEL_POSITIVE(PANEL_QUARTER(left)), 12, 12) | \
                     COMBAT_DRAW_FIELD(PANEL_POSITIVE(PANEL_QUARTER(top)), 0, 12)); \
    COMBAT_DRAW_PAIR(0xE1000000, \
        COMBAT_DRAW_FIELD(-PANEL_CLIP(left, PANEL_QUARTER(left), STRIP_STEP(left, right)), 16, 16) | \
        COMBAT_DRAW_FIELD(((row) << 5) - PANEL_CLIP(top, (top) << 2, 0x400), 0, 16)); \
    COMBAT_DRAW_PAIR(0xF1000000, COMBAT_DRAW_FIELD(STRIP_STEP(left, right), 16, 16) | 0x400); \
    COMBAT_DRAW_PAIR(0xE7000000, 0); \
}

void func_000876e4(s32 x0, s32 y0, s32 x1, s32 y1) {
    DRAW_STRIP(x0, y0, x1, y1, 0);
}

void func_00087908(s32 x0, s32 y0, s32 x1, s32 y1) {
    DRAW_STRIP(x0, y0, x1, y1, 1);
}

#define FIELD COMBAT_DRAW_FIELD

#define FLAGS(tile, mode) (FIELD(tile, 24, 3) | FIELD((mode)->cmt, 18, 2) | \
                           FIELD((mode)->mask_t, 14, 4) | FIELD((mode)->cms, 8, 2) | \
                           FIELD((mode)->mask_s, 4, 4))
#define MAX_ONE(v) ((v) < 1 ? 1 : (v))
#define LOAD_COUNT(w, h) ((((w) * (h) + 3) >> 2) - 1)
#define DXT(w) ((2048 + MAX_ONE((w) / 16) - 1) / MAX_ONE((w) / 16))

void func_00087b30(void *palette, void *image, u16 width, u16 height, u16 index)
{
    TileMode *mode = &D_801EECD8[index];
    COMBAT_DRAW_PAIR(0xFD100000, (u32)palette);
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFD500000, (u32)image);
    COMBAT_DRAW_PAIR(0xF5500000, FLAGS(7, mode));
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x07000000 |
        FIELD(LOAD_COUNT(width, height) < 2047 ? LOAD_COUNT(width, height) : 2047, 12, 12) |
        FIELD(DXT(width), 0, 12));
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5400000 | FIELD(((width >> 1) + 7) >> 3, 9, 9), FLAGS(0, mode));
    COMBAT_DRAW_PAIR(0xF2000000, FIELD((width - 1) * 4, 12, 12) | FIELD((height - 1) * 4, 0, 12));
}

#define LOAD_COUNT_8(w, h) ((((w) * (h) + 1) >> 1) - 1)
#define DXT_8(w) ((2048 + MAX_ONE((w) / 8) - 1) / MAX_ONE((w) / 8))

void func_00087dec(void *palette, void *image, u16 width, u16 height) {
    COMBAT_DRAW_PAIR(0xFD100000, (u32)palette);
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x073FC000);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFD500000, (u32)image);
    COMBAT_DRAW_PAIR(0xF5500000, 0x07080200);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x07000000 |
        FIELD(LOAD_COUNT_8(width, height) < 2047 ? LOAD_COUNT_8(width, height) : 2047, 12, 12) |
        FIELD(DXT_8(width), 0, 12));
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5480000 | FIELD((width + 7) >> 3, 9, 9), 0x00080200);
    COMBAT_DRAW_PAIR(0xF2000000, FIELD((width - 1) * 4, 12, 12) | FIELD((height - 1) * 4, 0, 12));
}

void func_00088024(u8 index) {
    Pal87 colors = D_801EF8A8;
    if (index < 3) {
        CombatDrawCommand *command = g_display_list_cursor++;
        u8 intensity;
        command->first = 0xFA000000;
        intensity = g_army_org_workspace[index * 32 + 0x147];
        command->second = (intensity << 24) | (intensity << 16) | (intensity << 8) | 0xFF;
    } else if (g_army_org_workspace[0x5E6] != 0) {
        CombatDrawCommand *command = g_display_list_cursor++;
        u8 intensity;
        command->first = 0xFA000000;
        intensity = g_army_org_workspace[0x5E6];
        command->second = (intensity << 24) | (intensity << 16) | (intensity << 8) | 0xFF;
    } else {
        CombatDrawCommand *command = g_display_list_cursor++;
        command->first = 0xFA000000;
        command->second = ((u8)colors.c[index - 3][0] << 24) | ((u8)colors.c[index - 3][1] << 16) | ((u8)colors.c[index - 3][2] << 8) | (u8)colors.c[index - 3][3];
    }
}

s32 func_00088160(u8 *window_data, s32 index) {
    ArmyOrgWindow *window = (ArmyOrgWindow *)window_data;
    s32 *values = window->data;
    return (values + 0x500 / sizeof(*values))[index];
}

void func_00088174(void) {
    CombatDrawCommand *command = g_display_list_cursor;
    ArmyOrgPanelAssets *assets = ARMY_ORG_PANEL_ASSETS;
    u8 *palette, *image;

    command->first = 0xE3001001;
    command->second = 0x8000;
    palette = assets->palette + 0x340;
    image = assets->image + 0x2B28;
    g_display_list_cursor = command + 1;
    func_00087b30(palette, image, 32, 50, 2);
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

void func_000881dc(s32 difference) {
    if (difference > 0) {
        attack_palette((u32)D_06000100);
    } else if (difference < 0) {
        attack_palette((u32)D_06000120);
    } else {
        attack_palette((u32)D_060000C0);
    }
}

#define COORD(v) ((short)((v) * 4))
#define CLAMPED(v) (COORD(v) > 0 ? COORD(v) : 0)
#define CLAMPED_CORNER(x, y) (COMBAT_DRAW_FIELD(CLAMPED(x), 12, 12) | COMBAT_DRAW_FIELD(CLAMPED(y), 0, 12))
#define MIN_ZERO(v) ((v) < 0 ? (v) : 0)
#define CLIP_OFFSET(v) MIN_ZERO(((int)COORD(v) * 1024) >> 7)

void func_00088304(int left, int y, int number, int digits)
{
    int suppress = 0;
    int magnitude;
    int index, digit, x;
    magnitude = __builtin_abs(number);
    if (digits == 0) {
        if (magnitude < 10) digits = 1;
        else if (magnitude < 100) digits = 2;
        else digits = 3;
    } else if (digits < 0) {
        digits = -digits;
        suppress = 1;
    }
    number = magnitude;
    x = left + (digits - 1) * 7;
    for (index = 0; index < digits; number /= 10, x -= 7, index++) {
        digit = number % 10;
        if (suppress && number == 0 && index != 0) {
            continue;
        }
        {
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            COMBAT_DRAW_PAIR((0xE4000000 | COMBAT_DRAW_FIELD(CLAMPED(x + 7), 12, 12)) | COMBAT_DRAW_FIELD(CLAMPED(y + 9), 0, 12), CLAMPED_CORNER(x, y));
            COMBAT_DRAW_PAIR(0xE1000000,
                COMBAT_DRAW_FIELD((digit * 224) -
                    (COORD(x) < 0 ? CLIP_OFFSET(x) : 0), 16, 16) |
                COMBAT_DRAW_FIELD(0 -
                    (y * 4 < 0 ? CLIP_OFFSET(y) : 0), 0, 16));
            COMBAT_DRAW_PAIR(0xF1000000, 0x04000400);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
        }
    }
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

static inline void draw_signed_digit(s32 x, s32 y, s32 number, s32 column, s32 suppress)
{
    s32 digit = number % 10;
    if (((suppress != 0) & (number == 0)) && column != 0) {
        return;
    }
    PANEL_RECT(x, y, x + 6, y + 7, digit * 6, 0);
}

void func_000885a8(s32 left, s32 y, s32 value, s32 digits)
{
    s32 suppress = 0;
    s32 magnitude = __builtin_abs(value);
    s32 number, x, column;

    if (digits == 0) {
        if (magnitude < 10) digits = 1;
        else if (magnitude < 100) digits = 2;
        else digits = 3;
    } else if (digits < 0) {
        digits = -digits;
        suppress = 1;
    }
    number = magnitude;
    x = left + (digits - 1) * 7;
    for (column = 0; column < digits; column++) {
        draw_signed_digit(x, y, number, column, suppress);
        number /= 10;
        x -= 7;
        if ((number == 0) && (value < 0) && suppress) {
            PANEL_RECT(x, y, x + 6, y + 7, 0, 8);
            break;
        }
    }
    if ((value < 0) & (suppress == 0)) {
        PANEL_RECT(x, y, x + 6, y + 7, 0, 8);
    }
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

void func_00088b10(int left, int y, int number, int digits)
{
    int suppress = 0;
    int magnitude;
    int index, digit, column, x;
    magnitude = __builtin_abs(number);
    if (digits == 0) {
        if (magnitude < 10) digits = 1;
        else if (magnitude < 100) digits = 2;
        else digits = 3;
    } else if (digits < 0) {
        digits = -digits;
        suppress = 1;
    }
    number = magnitude;
    x = left + (digits - 1) * 7;
    for (index = 0; index < digits; number /= 10, x -= 7, index++) {
        digit = number % 10;
        column = digit;
        if (digit != 0) --column;
        if (suppress && number == 0 && index != 0) {
            continue;
        }
        {
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            COMBAT_DRAW_PAIR((0xE4000000 | COMBAT_DRAW_FIELD(CLAMPED(x + 7), 12, 12)) | COMBAT_DRAW_FIELD(CLAMPED(y + 9), 0, 12), CLAMPED_CORNER(x, y));
            COMBAT_DRAW_PAIR(0xE1000000,
                COMBAT_DRAW_FIELD((column * 224) -
                    (COORD(x) < 0 ? CLIP_OFFSET(x) : 0), 16, 16) |
                COMBAT_DRAW_FIELD((digit ? 0x200 : 0x340) -
                    (y * 4 < 0 ? CLIP_OFFSET(y) : 0), 0, 16));
            COMBAT_DRAW_PAIR(0xF1000000, 0x04000400);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
        }
    }
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

void func_00088dd8(s32 x, s32 y, s32 value) {
    s32 column = value % 9;
    s32 nonzero = column != 0;
    column -= nonzero;
    func_00087200(x, y + 3, 0x4C);
    PANEL_RECT(x + 6, y, x + 12, y + 9, column * 7, value == 0 ? 26 : 16);
}

#define CORNER(x, y) (COMBAT_DRAW_FIELD((x) * 4, 12, 12) | COMBAT_DRAW_FIELD((y) * 4, 0, 12))

void func_00088fe0(s32 left, s32 top, s32 right, s32 bottom, s32 alpha)
{
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFCFFFFFF, 0xFFFDF6FB);
    COMBAT_DRAW_PAIR(0xE200001C, 0x005041C8);
    COMBAT_DRAW_PAIR(0xFA000000, 0x1236FF90);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR((0xE4000000 | COMBAT_DRAW_FIELD(right * 4, 12, 12)) | COMBAT_DRAW_FIELD(bottom * 4, 0, 12), CORNER(left, top));
    COMBAT_DRAW_PAIR(0xE1000000, 0);
    COMBAT_DRAW_PAIR(0xF1000000, 0);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    army_org_panel_set_alpha(alpha);
}

void func_000891d8(s32 left, s32 top, s32 right, s32 bottom, s32 alpha)
{
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFCFFFFFF, 0xFFFDF6FB);
    COMBAT_DRAW_PAIR(0xE200001C, 0x005041C8);
    COMBAT_DRAW_PAIR(0xFA000000, 0xFF361290);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR((0xE4000000 | COMBAT_DRAW_FIELD(right * 4, 12, 12)) | COMBAT_DRAW_FIELD(bottom * 4, 0, 12), CORNER(left, top));
    COMBAT_DRAW_PAIR(0xE1000000, 0);
    COMBAT_DRAW_PAIR(0xF1000000, 0);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    army_org_panel_set_alpha(alpha);
}

typedef struct {
    u8 reserved_000[PREVIEW_FLAGS_OFFSET];
    u16 flags;
    u8 reserved_0A6[PREVIEW_SELECTION_INDEX_OFFSET - 0xA6];
    s16 selection;
    u8 reserved_1BDC[PREVIEW_INVENTORY_INDICES_OFFSET - 0x1BDC];
    u16 inventory_indices[(PREVIEW_EQUIPMENT_SLOT_OFFSET - PREVIEW_INVENTORY_INDICES_OFFSET) / 2];
    u16 equipment_slot;
} EquipmentPreview;

#define PREVIEW ((EquipmentPreview *)g_army_org_workspace)

void func_000893d0(s32 x, s32 y, s32 item, s32 alpha) {
    s32 values[4];
    values[0] = values[1] = func_000be27c(0, item);
    values[2] = values[3] = func_000be494(0, item);
    if (PREVIEW->flags & 0x10) {
        PREVIEW->flags |= PREVIEW_FLAG_INVENTORY;
        values[1] = func_000be27c(0, item);
        values[3] = func_000be494(0, item);
        PREVIEW->flags &= ~PREVIEW_FLAG_INVENTORY;
    } else if (PREVIEW->flags & 0x40) {
        PREVIEW->flags |= PREVIEW_FLAG_CLASS_EQUIPMENT;
        values[1] = func_000be27c(0, item);
        values[3] = func_000be494(0, item);
        PREVIEW->flags &= ~PREVIEW_FLAG_CLASS_EQUIPMENT;
    }
    func_000881dc(values[1] - values[0]);
    func_000885a8(x, y, (values[1] >= 1000) ? 999 : values[1], -3);
    func_000881dc(values[3] - values[2]);
    func_000885a8(x, y + 0x15, (values[3] >= 1000) ? 999 : values[3], -3);
}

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
    if (((EquipmentPreview *)state)->flags & 0x10) {
        slot = ((EquipmentPreview *)state)->equipment_slot;
    }
    if (((EquipmentPreview *)state)->flags & 0x40) {
        unequip = 1;
    }
    if (((ArmyOrgWorkspace *)state)->members[ch].flags & 8) {
        u8 squad_index = (u8)func_000ba8a8(ch);
        if (squad_index != 255) {
            u8 *workspace = g_army_org_workspace;
            u8 *base = workspace + squad_index * sizeof(ArmyOrgSquad);
            u8 leader = *(base + base[ARMY_ORG_OFFSETOF(ArmyOrgWorkspace, squads[0].leader)] +
                          ARMY_ORG_OFFSETOF(ArmyOrgWorkspace, squads[0].members));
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
                EquipmentPreview *menu = PREVIEW;
                u16 index = menu->inventory_indices[menu->selection];
                u16 item = g_equipment_inventory[index].equipment_id;
                u16 equipped = g_army_org_default_equipment_getters[slot - 1](primary, secondary);
                if (equipped != item) {
                    panel.equipment[slot - 1] = item;
                    PREVIEW->flags |= PREVIEW_FLAG_INVENTORY;
                } else if ((u16)g_army_org_default_equipment_getters[slot - 1](primary, secondary) == equipped) {
                    panel.equipment[slot - 1] = 0;
                    PREVIEW->flags |= PREVIEW_FLAG_INVENTORY;
                }
            } else if (unequip != 0) {
                panel.equipment[3] = 0;
                panel.equipment[2] = 0;
                panel.equipment[1] = 0;
                panel.equipment[0] = 0;
                PREVIEW->flags |= PREVIEW_FLAG_CLASS_EQUIPMENT;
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
            PREVIEW->flags &= ~(PREVIEW_FLAG_CLASS_EQUIPMENT | PREVIEW_FLAG_INVENTORY);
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

void func_00089f34(s32 x, s32 y, u8 mode, s32 alpha)
{
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFA000000, alpha <= 128 ? alpha | 0xFFFFFF00 : 0xFFFFFF80);
    COMBAT_DRAW_PAIR(0xE200001C, 0x00504240);
    COMBAT_DRAW_PAIR(0xFC119623, 0xFF2FFFFF);
    COMBAT_DRAW_PAIR(0xFD500000, (u32)ARMY_ORG_PANEL_ASSETS->image + 0x5B48);
    COMBAT_DRAW_PAIR(0xF5500000, 0x07000240);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x0703F800);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5400200, 0x00000240);
    COMBAT_DRAW_PAIR(0xF2000000, 0x0003C03C);
    ARMY_ORG_DRAW_HIGHLIGHT_STRIP(x, y + 2, x + 102, y + 15, mode);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    army_org_panel_set_alpha(alpha);
    COMBAT_DRAW_PAIR(0xE200001C, 0x0F0A7008);
}

static void func_0008a3e0(s32 x, s32 y, u8 *modes, s32 alpha)
{
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFA000000, alpha <= 128 ? alpha | 0xFFFFFF00 : 0xFFFFFF80);
    COMBAT_DRAW_PAIR(0xE200001C, 0x00504240);
    COMBAT_DRAW_PAIR(0xFC119623, 0xFF2FFFFF);
    COMBAT_DRAW_PAIR(0xFD500000, (u32)ARMY_ORG_PANEL_ASSETS->image + 0x5B48);
    COMBAT_DRAW_PAIR(0xF5500000, 0x07000240);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x0703F800);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5400200, 0x00000240);
    COMBAT_DRAW_PAIR(0xF2000000, 0x0003C03C);
    ARMY_ORG_DRAW_HIGHLIGHT_STRIP(x, y + 2, x + 120, y + 15, modes[0]);
    ARMY_ORG_DRAW_HIGHLIGHT_STRIP(x, y + 18, x + 120, y + 30, modes[1]);
    ARMY_ORG_DRAW_HIGHLIGHT_STRIP(x, y + 34, x + 120, y + 46, modes[2]);
    army_org_panel_set_alpha(alpha);
    COMBAT_DRAW_PAIR(0xE200001C, 0x0F0A7008);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}
