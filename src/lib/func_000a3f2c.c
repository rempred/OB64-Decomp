#include "common/types.h"
#include "game/army_org.h"
#include "game/army_org_class_panel_draw.h"
#include "game/army_org_panel_draw.h"
#include "game/character_record.h"
#include "game/combat_draw_commands.h"
#include "game/ovl01_sprite.h"

extern u16 g_player_soldier_hp_table[];
extern unsigned char D_801EE868[];
extern s8 D_801EE4F0[][2];

void func_000893d0(s32 x, s32 y, s32 member, s32 alpha);
void func_0008e728(s32 x, s32 y, u8 table_mode, s32 character_index);
void func_00089544(s32 x, s32 y, s32 character, s32 alpha);
void func_0008c930(s32 x, s32 y, s32 member, s32 alpha);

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
