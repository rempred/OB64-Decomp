#include "game/battle_clash.h"
#include "game/battle_scene_steps.h"
#include "common/bcopy.h"
#include "game/cutscene_panels.h"
#include "game/indexed_record_lookup.h"

typedef float f32;
typedef double f64;

s32 event_flag_test(s16);
void func_00054e24(s32, u16, s16, s16, s16, s16, s16, s16, s16, s16);
extern Panel *func_00055114(s32, u16, s32, s32, s16, s16, s16, s16, s16, s16, s16, s16);
struct Opt1F;
struct Opt1F *func_001F21A4(s32 i);
void func_00208DC8(void *channel, s32 request);
void func_0020BD5C(s32 selector);
s32 func_0020BF6C(void);
void func_002159D0(void);
void battle_roster_write_back_members(void);
void func_801EFAAC(void);
void *func_80070F30(u32);
void *func_800712C4(void *);
int func_000238B0(char *buffer, const char *format, ...);
extern unsigned char *func_0002C950(unsigned char *destination, const unsigned char *source);

extern const f64 D_801E66A8;
extern const f64 D_801E66B0;
extern const f64 D_801E66B8;
extern u16 D_800E8100;
extern u16 D_800E8700;
extern u8 D_800E9C12;
extern u8 D_800EB1F0[];
extern u8 D_801936E0;
extern u8 *g_battle_scene_context;
extern u8 *g_battle_command_stream;
extern s32 D_801CE8C4;
extern u8 D_801CE902[];
extern s16 D_801CE904[];
extern u8 D_80197207[];
extern const char D_801E6694[];

void func_00215CF0(void)
{
    u8 msg_buf[0x100];
    s32 sfx_request;
    s32 panel_slot;
    s32 menu_x_offset;
    s32 squad_record_offset;
    s32 alloc_size;
    s32 dialog_id;
    s32 box_left;
    s32 box_top;
    s32 menu_top;
    s32 item_slot;
    s32 cursor_slot;
    s32 table_offset;
    s8 selected_row;
    u16 buttons_pressed;
    u16 buttons_repeat;
    u16 item_buttons;
    u16 dpad_repeat;
    u32 panel_selection;
    u32 confirm_selection;
    u8 menu_choice;
    u8 saved_stream_byte_a;
    u8 saved_stream_byte_b;
    u8 next_cursor;
    u8 next_depth;
    u8 cur_cursor;
    s32 menu_state;
    u8 help_cursor;
    u8 menu_mode;
    u8 next_state_val;
    void *state_slot;
    void *scene_ctx_copy;
    void *scene_ctx_item;
    void *scene_ctx_s2;
    void *scene_ctx;
    void *snapshot_retreat;
    Panel *item_panel;
    void *snapshot_resume;
    void *scene_ctx_tactic;
    void *scene_ctx_alt;
    void *scene_ctx_s4;
    Panel *tactic_panel;
    void *scene_ctx_use;
    PanelContent *panel_content;
    void *scene_ctx_reset;
    void *scene_ctx_persuade;
    void *scene_ctx_flee;
    void *scene_ctx_cost;
    void *scene_ctx_equip;
    void *scene_ctx_clear;
    void *scene_ctx_cancel;
    void *state_slot_s2;
    void *scene_ctx_s11;
    void *scene_ctx_pop4;
    void *scene_ctx_pop5;
    void *scene_ctx_pop6;
    void *sfx_channel;
    void *push_ctx;

    scene_ctx = g_battle_scene_context;
    state_slot = scene_ctx + (*(u8 *)((s8 *)(scene_ctx) + (0x6072)));
    menu_state = (*(u8 *)((s8 *)(state_slot) + (0x606E)));
    if (menu_state >= 2U) {
        goto state_2;
    }
    if (menu_state != 0) {
        goto block_10;
    }
    if ((D_800E8100 & 0x8010) && (g_battle_side0_source.squad_index < 0x1EU)) {
        (*(u8 *)((s8 *)(state_slot) + (0x606E))) = 1U;
        (*(u8 *)((s8 *)(g_battle_scene_context) + (0x608B))) = 0U;
        goto block_10;
    }
    if (!(D_800E8100 & 0x2020)) {
        D_801CE8C4 = 1;
        return;
    }
    scene_ctx_alt = g_battle_scene_context;
    (*(s8 *)((s8 *)((scene_ctx_alt + (*(u8 *)((s8 *)(scene_ctx_alt) + (0x6072))))) + (0x606E))) = 1;
    (*(u8 *)((s8 *)(g_battle_scene_context) + (0x608B))) = 1U;
block_10:
    func_002159D0();
    return;
state_2:
    if (menu_state != 2) {
        goto state_3;
    }
    if (D_801CE8C4 == 0) {
        func_0021AE6C(1.0f, 0);
        (*(s8 *)((s8 *)(g_battle_scene_context) + (0x608C))) = 0;
        scene_ctx_s2 = g_battle_scene_context;
        menu_mode = (*(u8 *)((s8 *)(scene_ctx_s2) + (0x608B)));
        if (menu_mode == 0) {
            state_slot_s2 = scene_ctx_s2 + (*(u8 *)((s8 *)(scene_ctx_s2) + (0x6072)));
            (*(u8 *)((s8 *)(state_slot_s2) + (0x606E))) = (u8)((*(u8 *)((s8 *)(state_slot_s2) + (0x606E))) + 1);
        } else if (menu_mode == 1) {
            (*(s8 *)((s8 *)((scene_ctx_s2 + (*(u8 *)((s8 *)(scene_ctx_s2) + (0x6072))))) + (0x606E))) = 0xB;
            func_00055114(0x20003, 0xA, D_800E9C12 == 0, -2, 0x78, 0x75, 0xC8, 0x87, 0x50, 0x6B, 0xF0, 0x91);
        }
        goto block_123;
    }
    return;
state_3:
    if (menu_state != 3) {
        goto state_4;
    }
    buttons_pressed = D_800E8100;
    if (buttons_pressed & 0x4000) {
        (*(u8 *)((s8 *)(state_slot) + (0x606E))) = 0U;
        (*(u8 *)((s8 *)(g_battle_scene_context) + (0x6072))) = 0U;
        D_801CE8C4 = 1;
        func_00208DC8(D_800EB1F0, 1);
        alloc_size = 0x6094;
        goto block_122;
    }
    buttons_repeat = D_800E8700;
    if (buttons_repeat & 0x200) {
        next_cursor = (*(u8 *)((s8 *)(scene_ctx) + (0x6073)));
        if (next_cursor == 0) {
            next_cursor = 2;
        } else {
            next_cursor -= 1;
        }
        goto block_25;
    }
    if (buttons_repeat & 0x100) {
        cur_cursor = (*(u8 *)((s8 *)(scene_ctx) + (0x6073)));
        if (cur_cursor < 2U) {
            next_cursor = cur_cursor + 1;
block_25:
            (*(u8 *)((s8 *)(scene_ctx) + (0x6073))) = next_cursor;
        } else {
            (*(u8 *)((s8 *)(scene_ctx) + (0x6073))) = 0U;
        }
        func_00208DC8(D_800EB1F0, 2);
        return;
    }
    if (!(buttons_pressed & 0x8000)) {
        goto block_54;
    }
    {
        menu_choice = (*(u8 *)((s8 *)(scene_ctx) + (0x6073)));
        if (menu_choice == 0) {
            if (func_0020BF6C() != 0) {
                (*(s8 *)((s8 *)(g_battle_scene_context) + (0x606E))) = 0;
                (*(u8 *)((s8 *)(g_battle_scene_context) + (0x6072))) = 0U;
                func_00208DC8(D_800EB1F0, 0);
                scene_ctx_persuade = g_battle_scene_context;
                (*(u32 *)((s8 *)(scene_ctx_persuade) + (0x1B0)))--;
                if ((f64)(*(f32 *)((s8 *)(scene_ctx_persuade) + (0x1AC))) == D_801E66A8) {
                    (*(f32 *)((s8 *)(scene_ctx_persuade) + (0x1AC))) = 0.0f;
                }
                func_0020BD5C(6);
                return;
            }
            if ((*(u32 *)((s8 *)(g_battle_scene_context) + (0x1B0))) != 0) {
                if (func_00055234(0xA) == 0) {
                    scene_ctx_tactic = g_battle_scene_context;
                    menu_x_offset = (*(u8 *)((s8 *)(scene_ctx_tactic) + (0x6073))) * 0x12;
                    menu_top = 0x6D;
                    func_00055114(0x20000, 0xA, (*(s8 *)((s8 *)(scene_ctx_tactic) + (0x1C3))), -2, menu_x_offset + 0x85, menu_top, menu_x_offset + 0x97, 0x83, 0x72, 0x55, 0xCE, 0x9B);
                    push_ctx = g_battle_scene_context;
                    next_state_val = (*(u8 *)((s8 *)(push_ctx) + (0x6072)));
                    sfx_channel = D_800EB1F0;
                    sfx_request = 0;
                    next_state_val += 1;
                    (*(u8 *)((s8 *)(push_ctx) + (0x6072))) = next_state_val;
                    push_ctx += next_state_val & 0xFF;
                    next_state_val = 4;
                    goto block_95;
                }
            } else {
                goto block_48;
            }
        } else if (menu_choice == 1) {
            if ((u32)(*(u32 *)((s8 *)(scene_ctx) + (0x1B0))) >= 2U) {
                if (D_801936E0 != 0) {
                    if (func_00055234(0x10B) == 0) {
                        dialog_id = 0x31033;
                        panel_slot = 0xB;
                        box_top = 0x6D;
                        box_left = ((*(u8 *)((s8 *)(g_battle_scene_context) + (0x6073))) * 0x12) + 0x85;
                        func_00054e24(dialog_id, panel_slot, box_left, box_top, box_left + 0x12, 0x83, 0x1E, 0x1E, 0x122, 0x46);
                        goto block_after_93;
                    }
                } else {
                    (*(s8 *)((s8 *)(g_battle_scene_context) + (0x606E))) = 0;
                    (*(u8 *)((s8 *)(g_battle_scene_context) + (0x6072))) = 0U;
                    func_00208DC8(D_800EB1F0, 0);
                    scene_ctx_flee = g_battle_scene_context;
                    (*(u32 *)((s8 *)(scene_ctx_flee) + (0x1B0))) -= 2;
                    if ((f64)(*(f32 *)((s8 *)(scene_ctx_flee) + (0x1AC))) == D_801E66B0) {
                        (*(f32 *)((s8 *)(scene_ctx_flee) + (0x1AC))) = 0.0f;
                    }
                    (*(s8 *)((s8 *)(g_battle_scene_context) + (0x6087))) = 1;
                    D_801CE8C4 = (s32)menu_choice;
                    snapshot_retreat = func_80070F30(0x6094);
                    /* KMC workaround: this word-array clear and direct owner
                     * argument restore retail instruction order at this site.
                     * The allocator still precedes the owner read.
                     */
                    ((s32 *)g_battle_command_stream)[0x205] = 0;
                    func_00023460(g_battle_scene_context, snapshot_retreat, 0x6094);
                    saved_stream_byte_a = (*(u8 *)((s8 *)(g_battle_command_stream) + (0x82E)));
                    func_801EFAAC();
                    (*(u8 *)((s8 *)(g_battle_command_stream) + (0x82E))) = saved_stream_byte_a;
                    func_00023460(snapshot_retreat + 0x1C4, g_battle_scene_context + 0x1C4, 0x1360);
                    func_00023460(snapshot_retreat + 0x1524, g_battle_scene_context + 0x1524, 0x3C00);
                    func_00023460(snapshot_retreat + 0x5124, g_battle_scene_context + 0x5124, 0x19C);
                    func_00023460(snapshot_retreat + 0x52C0, g_battle_scene_context + 0x52C0, 0x400);
                    (*(s32 *)((s8 *)(g_battle_scene_context) + (0x56C0))) = (s32)(*(s32 *)((s8 *)(snapshot_retreat) + (0x56C0)));
                    func_800712C4(snapshot_retreat);
                    battle_roster_write_back_members();
                    func_0020BD5C(1);
                    return;
                }
            } else {
                goto block_48;
            }
        } else {
            item_slot = 0;
            if ((u32)(*(u32 *)((s8 *)(scene_ctx) + (0x1B0))) >= 3U) {
                goto block_50;
            }
block_48:
            func_00208DC8(D_800EB1F0, 7);
            return;
block_49:
            (*(s8 *)((s8 *)(g_battle_scene_context) + (0x57DC))) = item_slot;
            goto block_53;
block_50:
            table_offset = 0;
            (*(s8 *)((s8 *)(g_battle_scene_context) + (0x57DC))) = 0;
loop_51:
            if (event_flag_test(*(s16 *)((u8 *)D_801CE904 + table_offset)) != 0) {
                goto block_49;
            }
            item_slot += 1;
            table_offset += 6;
            if (item_slot < 6) {
                goto loop_51;
            }
block_53:
            scene_ctx_item = g_battle_scene_context;
            (*(s32 *)((s8 *)(scene_ctx_item) + (0x57D8))) = 0xFF;
            next_depth = (*(u8 *)((s8 *)(scene_ctx_item) + (0x6072))) + 1;
            (*(u8 *)((s8 *)(scene_ctx_item) + (0x6072))) = next_depth;
            scene_ctx_item += next_depth & 0xFF;
            (*(s8 *)((s8 *)(scene_ctx_item) + (0x606E))) = 7;
            func_00208DC8(D_800EB1F0, 0);
            return;
        }
    }
    return;
block_54:
    if (!(buttons_pressed & 0x1000)) {
        return;
    }
    if (func_00055234(0x10B) != 0) {
        return;
    }
    menu_top = 0x6D;
    help_cursor = (*(u8 *)((s8 *)(g_battle_scene_context) + (0x6073)));
    box_left = (help_cursor * 0x12) + 0x85;
    if (help_cursor != 0) {
        goto block_58;
    }
    if (func_0020BF6C() != 0) {
        goto block_59;
    }
block_58:
    dialog_id = ((*(u8 *)((s8 *)(g_battle_scene_context) + (0x6073))) + 0x32) | 0x31000;
    goto block_60;
block_59:
    dialog_id = 0x31035;
block_60:
    panel_slot = 0xB;
    func_00054e24(dialog_id, panel_slot, box_left, menu_top, box_left + 0x12, menu_top + 0x16, 0x1E, 0x1E, 0x122, 0x46);
    goto block_after_93;
    return;
state_4:
    if (menu_state != 4) {
        goto state_5;
    }
    panel_selection = D_8018FDC0->fieldD4;
    if (panel_selection == -2U) {
        (*(u8 *)((s8 *)(state_slot) + (0x606E))) = 6U;
        return;
    }
    if (panel_selection < 4U) {
        (*(u32 *)((s8 *)(scene_ctx) + (0x1C0))) = panel_selection;
        squad_record_offset = g_battle_side0_source.squad_index * 0x19;
        if (D_80197207[squad_record_offset] != panel_selection) {
            D_80197207[squad_record_offset] = (s8)panel_selection;
            scene_ctx_cost = g_battle_scene_context;
            (*(u32 *)((s8 *)(scene_ctx_cost) + (0x1B0)))--;
            if ((f64)(*(f32 *)((s8 *)(scene_ctx_cost) + (0x1AC))) == D_801E66B8) {
                (*(f32 *)((s8 *)(scene_ctx_cost) + (0x1AC))) = 0.0f;
            }
        }
        scene_ctx_s4 = g_battle_scene_context;
        (*(s8 *)((s8 *)((scene_ctx_s4 + (*(u8 *)((s8 *)(scene_ctx_s4) + (0x6072))))) + (0x606E))) = 0xA;
        return;
    }
    if ((D_800E8100 & 0x1000) && (func_00055234(0x10C) == 0)) {
        tactic_panel = func_00055234(0x100A);
        if (tactic_panel != 0) {
            panel_slot = 0xC;
            selected_row = (s8)tactic_panel->field22;
            box_left = 0x78;
            dialog_id = (selected_row + 0xF) | 0x32000;
            box_top = (selected_row * 0x14) + 0x5F;
            func_00054e24(dialog_id, panel_slot, box_left, box_top, 0xC8, box_top, 0x1E, 0x1E, 0x122, 0x46);
            goto block_after_93;
        }
        scene_ctx_pop4 = g_battle_scene_context;
        (*(s8 *)((s8 *)(scene_ctx_pop4) + (0x6072))) = (*(u8 *)((s8 *)(scene_ctx_pop4) + (0x6072))) - 1;
        return;
    }
    return;
state_5:
    if (menu_state != 5) {
        goto state_6;
    }
    if (func_00055234(0x10C) != 0) {
        return;
    }
    if (func_00055234(0x10B) != 0) {
        return;
    }
    scene_ctx_pop5 = g_battle_scene_context;
    (*(s8 *)((s8 *)(scene_ctx_pop5) + (0x6072))) = (*(u8 *)((s8 *)(scene_ctx_pop5) + (0x6072))) - 1;
    return;
state_6:
    if (menu_state != 6) {
        goto state_7;
    }
    if (func_00055234(0x100A) != 0) {
        return;
    }
    scene_ctx_pop6 = g_battle_scene_context;
    (*(s8 *)((s8 *)(scene_ctx_pop6) + (0x6072))) = (*(u8 *)((s8 *)(scene_ctx_pop6) + (0x6072))) - 1;
    return;
state_7:
    if (menu_state != 7) {
        goto state_8_or_later;
    }
    item_buttons = D_800E8100;
    if (item_buttons & 0x8000) {
        if (func_001F21A4((u8)(*(s8 *)((s8 *)(scene_ctx) + (0x57DC)))) != 0) {
            scene_ctx_equip = g_battle_scene_context;
            (*(s32 *)((s8 *)(scene_ctx_equip) + (0x57D8))) = 0;
            (*(s16 *)((s8 *)(scene_ctx_equip) + (0x6076))) = (s16)((u8)(*(s8 *)((s8 *)(scene_ctx_equip) + (0x57DC))) | 0x8000);
            func_00208DC8(D_800EB1F0, 0);
            scene_ctx_use = g_battle_scene_context;
            (*(u8 *)((s8 *)(scene_ctx_use) + (0x6072))) = 0U;
            scene_ctx_clear = g_battle_scene_context;
            (*(u32 *)((s8 *)(scene_ctx_use) + (0x1B0))) = 0U;
            (*(f32 *)((s8 *)(scene_ctx_use) + (0x1AC))) = 0.0f;
            (*(s8 *)((s8 *)((scene_ctx_clear + (*(u8 *)((s8 *)(scene_ctx_clear) + (0x6072))))) + (0x606E))) = 0;
            alloc_size = 0x6094;
            D_801CE8C4 = 1;
            goto block_122;
        }
        if (func_00055234(0x10B) == 0) {
            func_00054e24(0x46077, 0xB, 0x96, 0x28, 0xAA, 0x3C, 0x1E, 0x1E, 0x122, 0x46);
            item_panel = func_00055234(0x10B);
            func_000238B0((char *)msg_buf, D_801E6694, item_get_name((u8)(*(s8 *)((s8 *)(g_battle_scene_context) + (0x57DC))) + 0x27));
            func_0002C950(item_panel->content->text, msg_buf);
            panel_content = item_panel->content;
            panel_content->rows[0] = panel_content->text;
            item_panel->content->field5F5 = 1;
            push_ctx = g_battle_scene_context;
            next_state_val = (*(u8 *)((s8 *)(push_ctx) + (0x6072)));
            sfx_channel = D_800EB1F0;
            sfx_request = 9;
            next_state_val += 1;
            goto block_94_after_increment;
        }
    } else {
        if (!(item_buttons & 0x4000)) {
            goto block_90;
        }
        (*(s32 *)((s8 *)(scene_ctx) + (0x57D8))) = 0;
        func_00208DC8(D_800EB1F0, 1);
        scene_ctx_cancel = g_battle_scene_context;
        (*(s16 *)((s8 *)(scene_ctx_cancel) + (0x6076))) = 0;
        (*(s8 *)((s8 *)(scene_ctx_cancel) + (0x6072))) = (*(u8 *)((s8 *)(scene_ctx_cancel) + (0x6072))) - 1;
        return;
block_90:
        if (!(item_buttons & 0x1000)) {
            goto block_96;
        }
        if (func_00055234(0x10C) != 0) {
            return;
        }
        panel_slot = 0xC;
        box_left = 0x96;
        box_top = 0x28;
        dialog_id = D_801CE902[(u8)(*(s8 *)(g_battle_scene_context + 0x57DC)) * 6] | 0x3F000;
        func_00054e24(dialog_id, panel_slot, box_left, box_top, 0xAA, 0x3C, 0x1E, 0x1E, 0x122, 0x46);
block_after_93:
        push_ctx = g_battle_scene_context;
        sfx_channel = D_800EB1F0;
        sfx_request = 0;
        next_state_val = (*(u8 *)((s8 *)(push_ctx) + (0x6072)));
        next_state_val += 1;
block_94_after_increment:
        (*(s8 *)((s8 *)(push_ctx) + (0x6072))) = next_state_val;
        push_ctx += next_state_val & 0xFF;
        next_state_val = 5;
block_95:
        (*(s8 *)((s8 *)(push_ctx) + (0x606E))) = next_state_val;
        func_00208DC8(sfx_channel, sfx_request);
        return;
block_96:
        if (!(D_800E8700 & 0xC00)) {
            return;
        }
        cursor_slot = (u8)(*(s8 *)((s8 *)(g_battle_scene_context) + (0x57DC)));
        table_offset = cursor_slot * 6;
loop_98:
        dpad_repeat = D_800E8700;
        if (dpad_repeat & 0x800) {
            goto block_100;
        }
        goto block_104;
block_100:
        table_offset -= 6;
        if (cursor_slot == 0) {
            goto block_103;
        }
        cursor_slot -= 1;
        goto block_108;
block_103:
        table_offset = 0x1E;
        cursor_slot = 5;
        goto block_108;
block_104:
        if (!(dpad_repeat & 0x400)) {
            goto block_108;
        }
        table_offset += 6;
        if (cursor_slot >= 5) {
            goto block_107;
        }
        cursor_slot += 1;
        goto block_108;
block_107:
        table_offset = 0;
        cursor_slot = 0;
block_108:
        if (event_flag_test(*(s16 *)((u8 *)D_801CE904 + table_offset)) != 0) {
            goto block_110;
        }
        if ((u8)(*(s8 *)(g_battle_scene_context + 0x57DC)) != cursor_slot) {
            goto loop_98;
        }
block_110:
        if ((u8)(*(s8 *)((s8 *)(g_battle_scene_context) + (0x57DC))) == cursor_slot) {
            return;
        }
        func_00208DC8(D_800EB1F0, 2);
        (*(s8 *)((s8 *)(g_battle_scene_context) + (0x57DC))) = (s8)cursor_slot;
        return;
    }
    return;
state_8_or_later:
    if (menu_state == 8) {
        return;
    }
    if (menu_state == 9) {
        return;
    }
    if (menu_state != 10) {
        goto state_11;
    }
    if (func_00055234(0x100A) == 0) {
        goto block_120;
    }
    return;
state_11:
    if (menu_state != 11) {
        return;
    }
    if (func_00055234(0x100A) != 0) {
        goto state_11_tail;
    }
    scene_ctx_s11 = g_battle_scene_context;
    (*(u8 *)((s8 *)(scene_ctx_s11) + (0x6072))) = (u8)((*(u8 *)((s8 *)(scene_ctx_s11) + (0x6072))) - 1);
block_120:
    (*(u8 *)((s8 *)(g_battle_scene_context) + (0x6072))) = 0U;
    scene_ctx_reset = g_battle_scene_context;
    (*(s8 *)((s8 *)((scene_ctx_reset + (*(u8 *)((s8 *)(scene_ctx_reset) + (0x6072))))) + (0x606E))) = 0;
    alloc_size = 0x6094;
    D_801CE8C4 = 1;
block_122:
    snapshot_resume = func_80070F30(alloc_size);
    scene_ctx_copy = g_battle_scene_context;
    /* KMC scheduling workaround: identical operations in both arms.
     * The test disappears; no meaning is assigned to this owner bit.
     */
    if ((u32)scene_ctx_copy & 1) {
        (*(s32 *)((s8 *)(g_battle_command_stream) + (0x814))) = 0;
        func_00023460(scene_ctx_copy, snapshot_resume, 0x6094);
        saved_stream_byte_b = (*(u8 *)((s8 *)(g_battle_command_stream) + (0x82E)));
    } else {
        (*(s32 *)((s8 *)(g_battle_command_stream) + (0x814))) = 0;
        func_00023460(scene_ctx_copy, snapshot_resume, 0x6094);
        saved_stream_byte_b = (*(u8 *)((s8 *)(g_battle_command_stream) + (0x82E)));
    }
    func_801EFAAC();
    (*(u8 *)((s8 *)(g_battle_command_stream) + (0x82E))) = saved_stream_byte_b;
    func_00023460(snapshot_resume + 0x1C4, g_battle_scene_context + 0x1C4, 0x1360);
    func_00023460(snapshot_resume + 0x1524, g_battle_scene_context + 0x1524, 0x3C00);
    func_00023460(snapshot_resume + 0x5124, g_battle_scene_context + 0x5124, 0x19C);
    func_00023460(snapshot_resume + 0x52C0, g_battle_scene_context + 0x52C0, 0x400);
    (*(s32 *)((s8 *)(g_battle_scene_context) + (0x56C0))) = (s32)(*(s32 *)((s8 *)(snapshot_resume) + (0x56C0)));
    func_800712C4(snapshot_resume);
block_123:
    battle_roster_write_back_members();
    return;
state_11_tail:
    confirm_selection = D_8018FDC0->fieldD4;
    if (confirm_selection < 2U) {
        D_800E9C12 = (u8)(confirm_selection == 0);
    }
    return;
}
