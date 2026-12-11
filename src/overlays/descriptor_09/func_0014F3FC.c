#include "game/combat_draw_commands.h"
#include "game/cutscene_panels.h"
#include "game/ovl09_draw.h"
#include "game/map_unit.h"
#include "game/army_records.h"
#include "game/scenario_loader_draw.h"
#include "game/icon_coordinate.h"
#include "game/unit_record_lookup.h"

#define RECT_COORD(coordinate)                                                                               \
    (((u32)(coordinate) << 2) & ((u32)((s32) ~(s16)((u32)(coordinate) << 2) >> 31)) & 0xFFC)
#define FIELD(base, type, offset) (*(type)((u8 *)(base) + (offset)))

static inline s32 panel_coord(s32 base, s32 offset) {
    return base + offset;
}

extern u8 D_80193BC0[];
extern u8 D_801971F2[];
extern u8 D_801EC740[];
extern u8 D_801EC760[];
extern u8 D_8020EA80[];
extern u8 D_8020EC88[];
extern u8 D_8020F4F8[];
extern u8 D_80213648[];
extern s32 D_80214E90;

u32 func_0014F300(s32 source_word);
void func_00151C30(u16 squad_index, s32 item_count, s32 x, s32 y);
void *D_8016B070(u8 strategy);

void func_0014F3FC(Panel *panel, s32 panel_slot) {
    u8 formation_slots[5];
    u8 *panel_bytes;
    s32 group_index;
    s32 slot_count;
    MapUnit *unit_record;

    s32 banner_right_x_shifted;
    s32 banner_left_x_shifted;
    s32 group_offset;
    s32 banner_mid_y_fixed;
    s32 banner_left_x;
    s32 left_icon_x;
    s32 stats_group_offset;
    s32 banner_top_y;
    s32 top_label_y;
    s32 legion_index;
    s32 panel_x;
    s32 panel_y;
    s32 selected_group;
    s32 unit_flags;
    s32 member_offset;
    s32 formation_slot_index;
    u32 formation_word;
    u32 status_value;
    u8 *member_cursor;
    u8 *slot_cursor;
    u8 member_fatigue;
    u8 max_fatigue;
    s32 most_fatigued_member;
    void *members_end;
    s16 *fade_base;
    u32 fade_byte_offset = (u32)panel_slot * sizeof(s16);

    panel_bytes = (u8 *)panel;
    fade_base = (s16 *)(fade_byte_offset + (u32)panel);
    if (fade_base[12] != 0) {
        selected_group = D_80214E90;
        group_index = selected_group;
        panel_x = FIELD(panel_bytes, s32 *, 0x2C);
        panel_y = FIELD(panel_bytes, s32 *, 0x30);
        formation_word = func_0014F300((s32)((u8)group_index));
        unit_record = *(MapUnit **)((u32)g_map_unit_ptrs + (u32)selected_group * 4);
        {
            CombatDrawCommand *sync = g_display_list_cursor;
            s32 fade_value;

            sync->first = 0xE7000000;
            sync->second = 0;
            fade_value = fade_base[12];
            g_display_list_cursor = sync + 1;
            slot_count = formation_word & 0xFFFF;
            func_000523b4(fade_value);
        }
        group_offset = selected_group * 0x19;
        func_0004ef34(D_8016B070(FIELD((group_offset + 0x80190000), u8 *, 0x7207)), panel_x + 0x62,
                      panel_y + 2);
        func_0004ef34((FIELD((group_offset + 0x80190000), u8 *, 0x71F2) * 0x38) + D_80193BC0, panel_x + 0x2A,
                      panel_y + 0x12);
        unit_flags = unit_record->flags;
        if (((unit_flags & 0x2000) || ((unit_flags & 2) && (unit_record->field_20 != 0) &&
                                       (unit_record->bytes_90[1] != 0))) &&
            (FIELD(panel_bytes, u16 *, 0x28) != 2)) {
            func_001524F4(0, 0, 0x140, 0xF0);
            D_8018F480 = 0;
            COMBAT_DRAW_PAIR(0xE200001C, 0x00504240);
            COMBAT_DRAW_PAIR(0xE3001001, 0x00008000);
            COMBAT_DRAW_PAIR(0xFD100000, (u32)D_8020EA80);
            COMBAT_DRAW_PAIR(0xE8000000, 0);
            COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
            COMBAT_DRAW_PAIR(0xE6000000, 0);
            COMBAT_DRAW_PAIR(0xF0000000, 0x073FC000);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            COMBAT_DRAW_PAIR(0xFD500000, (u32)D_8020EC88);
            COMBAT_DRAW_PAIR(0xF5500000, 0x07080270);
            COMBAT_DRAW_PAIR(0xE6000000, 0);
            COMBAT_DRAW_PAIR(0xF3000000, 0x072070CD);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            COMBAT_DRAW_PAIR(0xF5481400, 0x00080270);
            COMBAT_DRAW_PAIR(0xF2000000, 0x0013C030);
            COMBAT_DRAW_PAIR(0xD7000002, 0x80008000);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            {
                u32 lower_right_y;
                banner_right_x_shifted = (((panel_x + 0x115) * 4) & 0xFFF) << 0xC;
                banner_mid_y_fixed = ((panel_y - 0x11) * 4) & 0xFFF;
                lower_right_y = (u32)banner_mid_y_fixed | 0xE4000000u;
                banner_left_x = panel_x + 0xC5;
                banner_top_y = panel_y - 0x1E;
                banner_left_x_shifted = ((banner_left_x * 4) & 0xFFF) << 0xC;
                COMBAT_DRAW_PAIR((u32)banner_right_x_shifted | lower_right_y,
                                 (u32)(banner_left_x_shifted | ((banner_top_y * 4) & 0xFFF)));
            }
            COMBAT_DRAW_PAIR(0xE1000000, 0);
            COMBAT_DRAW_PAIR(0xF1000000, 0x04000400);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            COMBAT_DRAW_PAIR(0xFD500000, (u32)(D_8020EC88 + 0x410));
            COMBAT_DRAW_PAIR(0xF5500000, 0x07080270);
            COMBAT_DRAW_PAIR(0xE6000000, 0);
            COMBAT_DRAW_PAIR(0xF3000000, 0x0722F0CD);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            COMBAT_DRAW_PAIR(0xF5481400, 0x00080270);
            COMBAT_DRAW_PAIR(0xF2000000, 0x0013C034);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            {
                u32 lower_right_y = (u32)(((panel_y - 3) * 4) & 0xFFF) | 0xE4000000u;
                COMBAT_DRAW_PAIR((u32)banner_right_x_shifted | lower_right_y,
                                 (u32)(banner_left_x_shifted | banner_mid_y_fixed));
            }
            COMBAT_DRAW_PAIR(0xE1000000, 0);
            COMBAT_DRAW_PAIR(0xF1000000, 0x04000400);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            COMBAT_DRAW_PAIR(0xE7000000, 0);

            if (unit_record->flags & 0x2000) {
                status_value = (unit_record->bytes_90[2] != 1) ? 3 : 1;
            } else {
                status_value = (unit_record->bytes_90[1] != 1) ? 2 : 0;
            }

            COMBAT_DRAW_PAIR(0xFD500000, (u32)D_8020F4F8);
            COMBAT_DRAW_PAIR(0xF5500000, 0x07080270);
            COMBAT_DRAW_PAIR(0xE6000000, 0);
            COMBAT_DRAW_PAIR(0xF3000000, 0x0727F0CD);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            COMBAT_DRAW_PAIR(0xF5481400, 0x00080270);
            COMBAT_DRAW_PAIR(0xF2000000, 0x0013C03C);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            {
                u32 lower_right_x = (u32)((((banner_left_x + 0x15) * 4) & 0xFFF) << 0xC);
                u32 lower_right_y = (u32)(((banner_top_y + 0x15) * 4) & 0xFFF) | 0xE4000000u;
                COMBAT_DRAW_PAIR(
                    lower_right_x | lower_right_y,
                    (u32)(((((banner_left_x + 5) * 4) & 0xFFF) << 0xC) | (((banner_top_y + 5) * 4) & 0xFFF)));
            }
            COMBAT_DRAW_PAIR(0xE1000000, (u32)(status_value << 0x19));
            COMBAT_DRAW_PAIR(0xF1000000, 0x04000400);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            if (status_value & 1) {
                COMBAT_DRAW_PAIR(0xFD500000, (u32)(D_8020F4F8 + 0x910));
                COMBAT_DRAW_PAIR(0xF5500000, 0x07080270);
                COMBAT_DRAW_PAIR(0xE6000000, 0);
                COMBAT_DRAW_PAIR(0xF3000000, 0x072070CD);
                COMBAT_DRAW_PAIR(0xE7000000, 0);
                COMBAT_DRAW_PAIR(0xF5481400, 0x00080270);
                COMBAT_DRAW_PAIR(0xF2000000, 0x0013C030);
                COMBAT_DRAW_PAIR(0xE7000000, 0);
                {
                    u32 lower_right_x = (u32)((((banner_left_x + 0x3F) * 4) & 0xFFF) << 0xC);
                    u32 lower_right_y = (u32)(((banner_top_y + 0x14) * 4) & 0xFFF) | 0xE4000000u;
                    COMBAT_DRAW_PAIR(
                        lower_right_x | lower_right_y,
                        (u32)(((((banner_left_x + 0x1E) * 4) & 0xFFF) << 0xC) | (((banner_top_y + 7) * 4) & 0xFFF)));
                }
                COMBAT_DRAW_PAIR(0xE1000000, (u32)((status_value >> 1) * 0x05000000));
                COMBAT_DRAW_PAIR(0xF1000000, 0x04000400);
                COMBAT_DRAW_PAIR(0xE7000000, 0);
                COMBAT_DRAW_PAIR(0xE7000000, 0);
            } else {
                COMBAT_DRAW_PAIR(0xFD500000, (u32)(D_8020F4F8 + 0x500));
                COMBAT_DRAW_PAIR(0xF5500000, 0x07080270);
                COMBAT_DRAW_PAIR(0xE6000000, 0);
                COMBAT_DRAW_PAIR(0xF3000000, 0x072070CD);
                COMBAT_DRAW_PAIR(0xE7000000, 0);
                COMBAT_DRAW_PAIR(0xF5481400, 0x00080270);
                COMBAT_DRAW_PAIR(0xF2000000, 0x0013C030);
                COMBAT_DRAW_PAIR(0xE7000000, 0);
                {
                    u32 lower_right_x = (u32)((((banner_left_x + 0x3F) * 4) & 0xFFF) << 0xC);
                    u32 lower_right_y = (u32)(((banner_top_y + 0x14) * 4) & 0xFFF) | 0xE4000000u;
                    COMBAT_DRAW_PAIR(
                        lower_right_x | lower_right_y,
                        (u32)(((((banner_left_x + 0x1E) * 4) & 0xFFF) << 0xC) | (((banner_top_y + 7) * 4) & 0xFFF)));
                }
                COMBAT_DRAW_PAIR(0xE1000000, (u32)((status_value >> 1) * 0x05000000));
                COMBAT_DRAW_PAIR(0xF1000000, 0x04000400);
                COMBAT_DRAW_PAIR(0xE7000000, 0);
                COMBAT_DRAW_PAIR(0xE7000000, 0);
            }

            func_001524F4(FIELD(panel_bytes, s32 *, 0x7C), FIELD(panel_bytes, s32 *, 0x80) - 0xC,
                          FIELD(panel_bytes, s32 *, 0x84), FIELD(panel_bytes, s32 *, 0x88));
        }
        left_icon_x = panel_x + 4;
        func_0015394C();
        top_label_y = panel_y + 4;
        func_00151F40(left_icon_x, top_label_y, 4);
        func_00151F40(panel_x + 0x17, top_label_y, 0);
        func_00151F40(left_icon_x, panel_y + 0x16, 5);
        stats_group_offset = group_index * 0x19;
        status_value = FIELD((stats_group_offset + 0x80190000), u8 *, 0x71F0);
        func_00151318(panel_x + 0x28, top_label_y, (s32)status_value, 2);
        func_001518FC((FIELD((stats_group_offset + 0x80190000), u8 *, 0x7208) - 1) & 0xFF, panel_x + 0xEF,
                      panel_y + 0x14);
        func_00151BA8(panel_x + 0x52, panel_y + 2);
        func_00151C30(((u16)group_index), slot_count, panel_x + 0xA4, panel_y + 1);
        most_fatigued_member = 0xFF;
        max_fatigue = 0;
        member_cursor = stats_group_offset + D_801971F2;
        members_end = member_cursor + 5;
        do {
            s32 member_id = *member_cursor;
            if (((member_id == 0) | ((u32)member_id >= 0x64U)) == 0) {
                member_offset = member_id * 0x38;
                if (FIELD((member_offset + 0x80190000), u16 *, 0x3BD8) != 0) {
                    if (!(FIELD((member_offset + 0x80190000), u8 *, 0x3BF3) & 4)) {
                        member_fatigue = FIELD((member_offset + 0x80190000), u8 *, 0x3BF2);
                        if (max_fatigue < member_fatigue) {
                            max_fatigue = member_fatigue;
                            most_fatigued_member = member_id;
                        }
                    }
                }
            }
            member_cursor++;
        } while ((s32)member_cursor < (s32)members_end);
        {
            s16 split_wrapped_left_x;
            s16 fatigue_wrapped_left_x;
            s32 fatigue_texture_t;
            s32 split_texture_t;
            s32 fatigue_unfilled;
            s32 split_x_offset;
            s32 fatigue_x_offset;
            s32 fatigue_origin_s_word;
            s32 split_origin_s_word;
            s32 fatigue_texture_row;
            CombatDrawCommand *fatigue_origin;
            CombatDrawCommand *fatigue_split_origin;
            CombatDrawCommand *fatigue_setup;
            CombatDrawCommand *fatigue_sync;
            fatigue_setup = g_display_list_cursor;
            g_display_list_cursor = fatigue_setup + 1;
            fatigue_setup[0].first = 0xE7000000;
            fatigue_setup[0].second = 0;
            g_display_list_cursor = fatigue_setup + 2;
            fatigue_setup[1].first = 0xE3001001;
            fatigue_setup[1].second = 0x8000;
            g_display_list_cursor = fatigue_setup + 3;
            fatigue_setup[2].first = 0xFD100000;
            fatigue_setup[2].second = (u32)D_801EC740;
            g_display_list_cursor = fatigue_setup + 4;
            fatigue_setup[3].first = 0xE8000000;
            fatigue_setup[3].second = 0;
            g_display_list_cursor = fatigue_setup + 5;
            fatigue_setup[4].first = 0xF5000100;
            fatigue_setup[4].second = 0x07000000;
            g_display_list_cursor = fatigue_setup + 6;
            fatigue_setup[5].first = 0xE6000000;
            fatigue_setup[5].second = 0;
            g_display_list_cursor = fatigue_setup + 7;
            fatigue_setup[6].first = 0xF0000000;
            fatigue_setup[6].second = 0x0703C000;
            g_display_list_cursor = fatigue_setup + 8;
            fatigue_setup[7].first = 0xE7000000;
            fatigue_setup[7].second = 0;
            g_display_list_cursor = fatigue_setup + 9;
            fatigue_setup[8].first = 0xFD500000;
            fatigue_setup[8].second = (u32)D_801EC760;
            g_display_list_cursor = fatigue_setup + 10;
            fatigue_setup[9].first = 0xF5500000;
            fatigue_setup[9].second = 0x07018060;
            g_display_list_cursor = fatigue_setup + 11;
            fatigue_setup[10].first = 0xE6000000;
            fatigue_setup[10].second = 0;
            g_display_list_cursor = fatigue_setup + 12;
            fatigue_setup[11].first = 0xF3000000;
            fatigue_setup[11].second = 0x071FF200;
            g_display_list_cursor = fatigue_setup + 13;
            fatigue_setup[12].first = 0xE7000000;
            fatigue_setup[12].second = 0;
            g_display_list_cursor = fatigue_setup + 14;
            fatigue_setup[13].first = 0xF5480800;
            fatigue_setup[13].second = 0x18060;
            g_display_list_cursor = fatigue_setup + 15;
            fatigue_setup[14].first = 0xF2000000;
            fatigue_setup[14].second = 0x7C07C;
            if (most_fatigued_member < 100) {
                s32 selected_fatigue = D_80193BC0[most_fatigued_member * 56 + 0x32];

                fatigue_texture_row = 0;
                if ((float)selected_fatigue / 100.0f >= 0.7f) {
                    fatigue_texture_row = 0x10;
                }
                {
                    CombatDrawCommand *sync;
                    CombatDrawCommand *rectangle;
                    s32 top_x;
                    s32 right_x;
                    s32 bottom_y;
                    u32 lower_right_x;
                    u32 lower_right_y;
                    u32 upper_left_x;
                    u32 upper_left;

                    fatigue_unfilled = (selected_fatigue * 16) / 100;
                    fatigue_unfilled = 16 - fatigue_unfilled;
                    sync = g_display_list_cursor++;
                    sync->first = 0xE7000000;
                    sync->second = 0;

                    rectangle = g_display_list_cursor++;
                    right_x = panel_x + 0x97;
                    lower_right_x = RECT_COORD(right_x) << 12;
                    bottom_y = panel_y + 0x21;
                    lower_right_y = RECT_COORD(bottom_y) | 0xE4000000u;
                    rectangle->first = lower_right_x | lower_right_y;

                    top_x = panel_x + 0x87;
                    fatigue_wrapped_left_x = (s16)((u32)top_x << 2);
                    upper_left_x = RECT_COORD(top_x) << 12;
                    upper_left = upper_left_x | RECT_COORD(panel_y + 17);
                    rectangle->second = upper_left;
                    fatigue_origin = g_display_list_cursor++;
                    fatigue_origin->first = 0xE1000000u;
                }
                fatigue_texture_t = fatigue_texture_row << 5;
                if (fatigue_wrapped_left_x < 0) {
                    fatigue_x_offset = fatigue_wrapped_left_x * 8;
                    fatigue_origin_s_word = (u32)(0 - (fatigue_x_offset & (0 - (fatigue_x_offset < 1))))
                                            << 16;
                } else {
                    fatigue_origin_s_word = 0;
                }
                {
                    s32 texture_y = panel_y + 17;
                    u32 *origin_word = &fatigue_origin->second;

                    if ((s32)((u32)texture_y << 2) < 0) {
                        s32 offset = (s32)((u32)texture_y << 18) >> 13;
                        u16 clipped_t;
                        s32 nonpositive = offset < 1;

                        nonpositive = -nonpositive;
                        offset &= nonpositive;
                        clipped_t = fatigue_texture_t - offset;
                        *origin_word = fatigue_origin_s_word | clipped_t;
                    } else {
                        *origin_word = fatigue_origin_s_word | fatigue_texture_t;
                    }
                }
                {
                    CombatDrawCommand *step;
                    CombatDrawCommand *first_sync;
                    CombatDrawCommand *second_sync;
                    CombatDrawCommand *rectangle;
                    s32 top_x;
                    s32 right_x;
                    s32 bottom_y;
                    s32 top_y;
                    s32 top_y_delta;
                    u32 lower_right_x;
                    u32 lower_right_y;
                    u32 upper_left_x;
                    u32 upper_left;

                    step = g_display_list_cursor++;
                    step->first = 0xF1000000;
                    step->second = 0x04000400;
                    first_sync = g_display_list_cursor++;
                    first_sync->first = 0xE7000000;
                    first_sync->second = 0;
                    second_sync = g_display_list_cursor++;
                    second_sync->first = 0xE7000000;
                    second_sync->second = 0;

                    rectangle = g_display_list_cursor++;
                    right_x = panel_x + 0x97;
                    lower_right_x = RECT_COORD(right_x) << 12;
                    bottom_y = panel_y + 0x21;
                    lower_right_y = RECT_COORD(bottom_y) | 0xE4000000u;
                    rectangle->first = lower_right_x | lower_right_y;

                    top_x = panel_x + 0x87;
                    split_wrapped_left_x = (s16)((u32)top_x << 2);
                    upper_left_x = RECT_COORD(top_x) << 12;
                    top_y_delta = fatigue_unfilled + 17;
                    top_y = panel_y;
                    top_y += top_y_delta;
                    upper_left = upper_left_x | RECT_COORD(top_y);
                    rectangle->second = upper_left;
                    fatigue_split_origin = g_display_list_cursor++;
                    fatigue_split_origin->first = 0xE1000000u;
                }
                split_texture_t = (fatigue_unfilled + fatigue_texture_row) << 5;
                if (split_wrapped_left_x < 0) {
                    split_x_offset = split_wrapped_left_x * 8;
                    split_origin_s_word = (u32)(0x200 - (split_x_offset & (0 - (split_x_offset < 1)))) << 16;
                } else {
                    split_origin_s_word = 0x02000000;
                }
                {
                    s32 texture_y;
                    s32 texture_y_delta;
                    u32 *origin_word = &fatigue_split_origin->second;

                    texture_y_delta = fatigue_unfilled + 17;
                    texture_y = panel_y;
                    texture_y += texture_y_delta;

                    if ((s32)((u32)texture_y << 2) < 0) {
                        s32 offset = (s32)((u32)texture_y << 18) >> 13;
                        u16 clipped_t;
                        s32 nonpositive = offset < 1;

                        nonpositive = -nonpositive;
                        offset &= nonpositive;
                        clipped_t = split_texture_t - offset;
                        *origin_word = split_origin_s_word | clipped_t;
                    } else {
                        *origin_word = split_origin_s_word | (u16)split_texture_t;
                    }
                }
                fatigue_sync = g_display_list_cursor;
                g_display_list_cursor = fatigue_sync + 1;
                fatigue_sync[0].first = 0xF1000000;
                g_display_list_cursor = fatigue_sync + 2;
                fatigue_sync[0].second = 0x04000400;
                fatigue_sync[1].first = 0xE7000000;
                fatigue_sync[1].second = 0;
            } else {
                func_00151F40(panel_x + 0x87, panel_y + 17, 0x52);
            }
        }
        {
            CombatDrawCommand *sync = g_display_list_cursor;
            sync->first = 0xE7000000;
            sync->second = 0;
            g_display_list_cursor = sync + 1;
        }
        if (unit_record->flags & 0x40) {
            legion_index = func_0012E968(unit_record);
            COMBAT_DRAW_PAIR(0xDE000000, (u32)D_80213648);
            func_001520E0(D_801F36C0 + 0x360,
                          D_801F0B90 + ((g_legion_records[(u8)legion_index].formation << 7) + 0x11C8), 0x10U,
                          0x10U, 2U);
            func_00151F40(panel_x + 0x3C, panel_y + 1, 0x21);
            func_001520E0(D_801F36C0 + 0x1A0, D_801F0B90 + 0x1648, 0x10U, 4U, 2U);
            func_0012AE10(formation_slots, (u8 *)&g_legion_records[(u8)legion_index],
                          g_legion_records[(u8)legion_index].formation);
            formation_slot_index = 0;
            slot_cursor = formation_slots;
        find_slot:
            if (*slot_cursor != group_index) {
                formation_slot_index += 1;
                slot_cursor += 1;
                if (formation_slot_index < 5) {
                    goto find_slot;
                }
            }
            {
                s32 packed = D_80210217[g_legion_records[(u8)legion_index].formation][formation_slot_index];
                func_00151F40(panel_coord(panel_x, (packed >> 4) * 3 + 0x3C),
                              panel_coord(panel_y, (packed & 0xF) + 1), 0x36);
            }
        }
    }
}
