#include "common/types.h"
#include "game/army_org.h"
#include "game/army_org_class_panel_draw.h"
#include "game/character_record.h"
#include "game/class_field_lookups.h"
#include "game/combat_draw_commands.h"
#include "game/ovl01_sprite.h"

extern u16 g_player_soldier_hp_table[];
extern unsigned char D_801EE868[];
extern unsigned char D_80190F80[];
extern unsigned char D_80190F81[];
extern unsigned char D_80190F82[];
extern u16 D_801EE388[];
extern u8 D_801EE370[];
extern void *D_801EE4E8;
extern s8 D_801EE4F0[][2];
extern s32 D_801EEF50[];
extern u8 D_060059E8[];
extern u8 D_06005A70[];

void func_0008d454(s32 x, s32 y, u8 alignment);
u8 class_get_leadership(int primary_class_id, int secondary_class_id);
void func_0004ef34(void *text, s32 x, s32 y);
u8 class_get_item_capacity(int primary_class_id, int secondary_class_id);
u16 func_000b86f8(u8 member);
void func_000893d0(s32 x, s32 y, s32 member, s32 alpha);
void func_00089544(s32 x, s32 y, s32 character, s32 alpha);
void func_0008c930(s32 x, s32 y, s32 member, s32 alpha);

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

#define DETAIL_WS ((DetailWorkspace *)g_army_org_workspace)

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
            func_000885a8(x + 8, top, (s32)*D_80190F81, 3);
            func_00087200(x + 0x20, top, 7);
            func_000885a8(x + 0x2A, top, (s32)*D_80190F80, 3);
        }
        if (character_member) {
            s32 top;
            draw_alignment_mark(x + 32, y + 18, character->record.alignment);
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
                draw_hp(x + 198, top, g_player_soldier_hp_table[member], *(u16 *)D_80190F82);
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
