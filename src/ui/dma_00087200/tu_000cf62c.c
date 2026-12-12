#include "game/army_org.h"
#include "game/boot_euler_matrix.h"
#include "game/character_equipment.h"
#include "game/character_record.h"
#include "game/combat_draw.h"

typedef struct ClassChangeMenu {
    u8 reserved_000[0x7C];
    u8 changes;
    u8 lower;
    u8 upper;
    u8 reserved_07F;
    u8 *previews;
    u8 reserved_084[0x18B - 0x84];
    u8 member;
    u8 reserved_18C[0x5E8 - 0x18C];
    s16 selected_class;
    s16 list_cursor;
    u8 current_class;
    u8 reserved_5ED[0x60C - 0x5ED];
    s8 can_accept;
    u8 reserved_60D[0x1BF6 - 0x60D];
    s16 field_1BF6;
    u8 reserved_1BF8[2];
    s16 field_1BFA;
    u16 class_count;
    u16 equipment_slots[4];
    u8 reserved_1C06[0x1C0E - 0x1C06];
    u16 class_list[1];
} ClassChangeMenu;

u8 class_get_unit_size(int primary_class_id, int secondary_class_id);
extern int __builtin_abs(int);
s32 func_000bbd50(s32);
void army_org_build_class_change_list(void);
void army_org_count_class_change_availability(void);
void func_000c6e38(u16);

#define RADIAL_VERTICES (*(CombatDrawVertex **)(g_army_org_workspace + 0x1ED0))
#define CLASS_CHANGE_MENU ((ClassChangeMenu *)g_army_org_workspace)

static inline s32 radial_clamp(s32 raw, s32 low, s32 high)
{
    s32 value = raw - low;
    s32 range = high - low;

    if (value < 0) {
        value = 0;
    } else if (value > range) {
        value = range;
    }
    return value;
}

static inline s32 higher_stat(s32 value, s32 base)
{
    return value < base ? base : value;
}

static inline void plot_corner(s32 offset, s32 corner, CombatDrawVertex *vertices,
                               float angle, float radius, float center_y, float center_x)
{
    vertices[corner].x = (s16)(s32)(center_x - func_00020bf0(angle) * radius);
    vertices = (CombatDrawVertex *)(offset + (u32)RADIAL_VERTICES);
    vertices[corner].y = (s16)(s32)(sinf(angle) * radius + center_y);
}

#define PLOT_STAT(index, field)                                                        \
    case index: {                                                                      \
        u8 proposed;                                                                   \
        s32 available;                                                                 \
        base_value = radial_clamp(character->field, minimum, maximum);                 \
        base_radius = (float)base_value / range * outer_radius;                        \
        proposed = preview[index];                                                     \
        available = proposed != 255;                                                   \
        available &= can_preview;                                                      \
        if (available) {                                                               \
            preview_value = radial_clamp(proposed, minimum, maximum);                  \
        } else {                                                                       \
            preview_value = base_value;                                                \
        }                                                                              \
        preview_value = higher_stat(preview_value, base_value);                        \
        if (base_value < preview_value && __builtin_abs(preview_value - base_value) < 16) { \
            preview_value = radial_clamp(preview_value + 16, minimum, maximum);        \
        }                                                                              \
        scaled_radius = (float)preview_value / range * preview_radius;                 \
        if (can_preview && preview[index] != missing && character->field < preview[index]) { \
            changes |= 1 << (index);                                                   \
        }                                                                              \
        break;                                                                         \
    }

void func_000cf62c(s32 class_index)
{
    struct {
        s32 base[6];
        s32 preview[6];
    } stats;
    float angle, base_angle, range, degrees, scaled_radius, base_radius;
    s32 can_preview, missing;
    s32 preview_value, base_value, vertex_offset, maximum, minimum;
    s8 changes;
    u32 selected, axis;
    u8 lower;
    s32 upper;
    CharacterRecord *character;
    u8 *preview;
    ClassChangeMenu *menu, *active_menu;
    float center_y = 69.0f;
    float outer_radius = 24.0f;
    float preview_radius = 24.5f;
    float center_x = 100.0f;

    menu = CLASS_CHANGE_MENU;
    changes = 0;
    axis = 0;
    selected = class_index & 0xFF;
    can_preview = selected < 81;
    missing = 255;
    vertex_offset = 0;
    preview = menu->previews + selected * 8;
    character = &g_player_character_records[menu->member].record;

    do {
        degrees = (float)(s32)axis * 60.0f + 90.0f;
        base_angle = (float)((double)(degrees / 180.0f) * 3.141592);
        plot_corner(vertex_offset, 1, (CombatDrawVertex *)(vertex_offset + (u32)RADIAL_VERTICES),
                    base_angle, outer_radius, center_y, center_x);

        if (class_get_unit_size(character->primary_class_id, character->secondary_class_id) == 2) {
            minimum = 0;
            maximum = 135;
        } else {
            minimum = 0;
            maximum = 185;
        }
        scaled_radius = outer_radius;
        base_radius = scaled_radius;
        preview_value = 100;
        range = (float)(maximum - minimum);
        base_value = 100;
        switch (axis) {
        PLOT_STAT(0, strength)
        PLOT_STAT(1, vitality)
        PLOT_STAT(2, intelligence)
        PLOT_STAT(3, mentality)
        PLOT_STAT(4, agility)
        PLOT_STAT(5, dexterity)
        }
        stats.base[axis] = base_value;
        stats.preview[axis] = preview_value;
        angle = (float)((double)(degrees / 180.0f) * 3.141592);
        plot_corner(vertex_offset, 8, (CombatDrawVertex *)(vertex_offset + (u32)RADIAL_VERTICES),
                    angle, base_radius, center_y, center_x);
        plot_corner(vertex_offset, 15, (CombatDrawVertex *)(vertex_offset + (u32)RADIAL_VERTICES),
                    angle, scaled_radius, center_y, center_x);

        CLASS_CHANGE_MENU->lower = 0;
        CLASS_CHANGE_MENU->upper = 100;
        active_menu = CLASS_CHANGE_MENU;
        if ((u16)active_menu->selected_class < 81) {
            lower = preview[6];
            if (lower != missing) {
                active_menu->lower = lower;
                if (character->alignment < preview[6]) {
                    changes |= 0x40;
                }
            }
            upper = preview[7];
            if (upper != missing) {
                CLASS_CHANGE_MENU->upper = upper;
                if (character->alignment > preview[7]) {
                    changes |= 0x40;
                }
            }
        }
        axis++;
        CLASS_CHANGE_MENU->changes = changes;
        vertex_offset += sizeof(CombatDrawVertex);
    } while ((s32)axis < 6);

    for (axis = 0; (s32)axis < 6; axis++) {
        if (stats.base[axis] == stats.preview[axis]) {
            s32 next = ((s32)axis + 1) % 6;
            s32 prev = axis ? ((s32)axis - 1) % 6 : 5;

            if (stats.base[next] == stats.preview[next] && stats.base[prev] == stats.preview[prev]) {
                RADIAL_VERTICES[axis + 15].x = 100;
                RADIAL_VERTICES[axis + 15].y = 69;
            }
        }
    }
}

/*
 * Rebuild class-change screen state for the current actor.
 * An invalid member index resets the result list, equipment preview slots, and UI state.
 * Otherwise, resolve the active class, rebuild class lists, locate the selected entry,
 * populate the four equipment slots, and update acceptance state.
 */
void func_000d0150(u8 keep_previous) {
    u8 member;
    u8 primary_class;
    u8 fallback_class;
    u8 mapped_class;
    u8 prev_class;
    u8 selected_class;
    s32 i;
    s32 status;

    member = CLASS_CHANGE_MENU->member;
    if ((member == 0) | (member >= PLAYER_CHARACTER_TABLE_COUNT)) {
        ClassChangeMenu *menu = CLASS_CHANGE_MENU;
        menu->current_class = 0;
        menu->selected_class = 0;
        CLASS_CHANGE_MENU->list_cursor = 0;
        CLASS_CHANGE_MENU->class_list[0] = 0;
        CLASS_CHANGE_MENU->class_count = 1;
        for (i = 3; i >= 0; i--) {
            CLASS_CHANGE_MENU->equipment_slots[i] = 0;
        }
        CLASS_CHANGE_MENU->can_accept = 0;
        CLASS_CHANGE_MENU->field_1BFA = 0;
        CLASS_CHANGE_MENU->field_1BF6 = 0;
        return;
    }

    prev_class = 0;
    if (keep_previous) {
        prev_class = (u8)CLASS_CHANGE_MENU->selected_class;
    }

    primary_class = g_player_character_records[member].record.primary_class_id;
    mapped_class = *(u8 *)(primary_class + 0x801EF3B8);
    fallback_class = g_player_character_records[member].record.secondary_class_id;

    if (mapped_class == 0) {
        selected_class = fallback_class;
    } else if (*(u8 *)(primary_class * 0x48 + 0x80187C59) == fallback_class) {
        selected_class = mapped_class;
    } else {
        selected_class = fallback_class;
    }

    {
        ClassChangeMenu *menu = CLASS_CHANGE_MENU;
        menu->current_class = selected_class;
        menu->selected_class = selected_class;
    }

    if (keep_previous) {
        selected_class = prev_class;
    }

    func_000cf62c(selected_class);
    func_000c6e38(member);
    army_org_build_class_change_list();
    army_org_count_class_change_availability();

    CLASS_CHANGE_MENU->list_cursor = 0;
    for (i = 0; i < CLASS_CHANGE_MENU->class_count; i++) {
        if (selected_class == (CLASS_CHANGE_MENU->class_list[i] & 0x7F)) {
            CLASS_CHANGE_MENU->list_cursor = i;
            break;
        }
    }

    for (i = 0; i < 4; i++) {
        u16 equip = army_org_get_character_equipment(0, member, (u8)(i + 1));
        /* KMC adds the slot stride before the field displacement. */
        u8 *workspace = g_army_org_workspace;
        s32 offset = i * sizeof(u16);
        *(u16 *)(workspace + offset + ARMY_ORG_OFFSETOF(ClassChangeMenu, equipment_slots)) = equip;
    }

    status = func_000bbd50((u8)CLASS_CHANGE_MENU->selected_class);
    CLASS_CHANGE_MENU->can_accept = (((u32)((status - 1) & 0xFFFF) < 2U) | ((status & 0xFFFF) == 5));
    CLASS_CHANGE_MENU->selected_class = selected_class;
}
