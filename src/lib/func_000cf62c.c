#include "game/army_org.h"
#include "game/boot_euler_matrix.h"
#include "game/character_record.h"
#include "game/combat_draw.h"

u8 class_get_unit_size(int primary_class_id, int secondary_class_id);
extern int __builtin_abs(int);

#define RADIAL_VERTICES (*(CombatDrawVertex **)(g_army_org_workspace + 0x1ED0))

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
    u8 *preview, *menu, *active_menu;
    float center_y = 69.0f;
    float outer_radius = 24.0f;
    float preview_radius = 24.5f;
    float center_x = 100.0f;

    menu = g_army_org_workspace;
    changes = 0;
    axis = 0;
    selected = class_index & 0xFF;
    can_preview = selected < 81;
    missing = 255;
    vertex_offset = 0;
    preview = *(u8 **)(menu + 0x80) + selected * 8;
    character = &g_player_character_records[menu[0x18B]].record;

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

        g_army_org_workspace[0x7D] = 0;
        g_army_org_workspace[0x7E] = 100;
        active_menu = g_army_org_workspace;
        if (*(u16 *)(active_menu + 0x5E8) < 81) {
            lower = preview[6];
            if (lower != missing) {
                active_menu[0x7D] = lower;
                if (character->alignment < preview[6]) {
                    changes |= 0x40;
                }
            }
            upper = preview[7];
            if (upper != missing) {
                g_army_org_workspace[0x7E] = upper;
                if (character->alignment > preview[7]) {
                    changes |= 0x40;
                }
            }
        }
        axis++;
        g_army_org_workspace[0x7C] = changes;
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

