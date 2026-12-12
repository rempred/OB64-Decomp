#include "common/ob64_runtime_strings.h"
#include "game/army_org_class_panel_draw.h"
#include "game/army_org_inventory_menu.h"
#include "game/equipment_data.h"
#include "game/character_equipment.h"
#include "game/scenario_panel_rect.h"

extern EquipmentStatAdjustment D_801EF298[];
extern AlternateEquipmentStatAdjustment D_801EF2B0[];
extern u8 D_06000100[], D_06000120[], D_060000C0[], D_060063C8[], D_06005EC0[];
extern s8 D_801EEE00[], D_801EEE0C[], D_801EEE14[], D_801EEE1C[], D_801EF938[], D_801EF93C[];
extern s8 *D_801EE404[], *D_801EE46C[], *D_801EE480[], *D_801EE494[], *D_801EE4A4[], *D_80187BD4[];

int func_0005148c(void *text);
int strlen(const s8 *text);
int equipment_get_inflict_flags(int arg0);
u8 equipment_get_protect_flags(int arg0);
u8 func_00045400(int arg0);
u8 func_00045440(int arg0);

static inline s32 panel_coord(s32 base, s32 offset)
{
    return base + offset;
}

static inline void load_stat_palette(u32 palette)
{
    COMBAT_DRAW_PAIR(0xFD100000, palette);
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

static inline void select_stat_palette(s32 value)
{
    if (value > 0) {
        load_stat_palette((u32)D_06000100);
    } else if (value < 0) {
        load_stat_palette((u32)D_06000120);
    } else {
        load_stat_palette((u32)D_060000C0);
    }
}

void func_000943a0(s32 unused, s32 address, u8 page)
{
    ArmyOrgWindow *window = (ArmyOrgWindow *)address;
    s32 alpha = ((s16 *)((u8 *)window + 0xE0))[page];
    s32 x, y, row, length;
    u8 *state;
    s8 text[64];
    u16 id;
    s32 item;
    u8 inflict, protect;
    s8 *name;

    if (!alpha) {
        return;
    }
    x = window->current[0];
    y = window->current[1];
    army_org_panel_set_alpha(alpha);
    state = g_army_org_workspace;
    if (CATEGORY(state) < 7) {
        id = g_equipment_inventory[ROW_INDEX(state, SELECTION(state))].equipment_id;
        item = (u16)id;
        name = D_801EE404[(u8)equipment_get_category(item)];
        {
            s32 center = func_0005148c(name) / 2 - 52;
            func_0004ef34(name, x - center, y + 2);
        }
        inflict = equipment_get_inflict_flags(item) & 14;
        protect = equipment_get_protect_flags(item) & 14;
        if ((inflict != 0) | (protect != 0)) {
            text[0] = 14;
            strcpy_0002c950((unsigned char *)(text + 1), (const unsigned char *)D_801EEE00);
            strcat_0002ca20((unsigned char *)text, (const unsigned char *)D_801EF938);
            strcat_0002ca20((unsigned char *)text, (const unsigned char *)D_80187BD4[(u8)equipment_get_element(item)]);
            length = strlen(text);
            text[length] = 15;
            text[length + 1] = 0;
            func_0004ef34(text, x + 2, y + 16);
            if (inflict) {
                s32 index = 0;
                do {
                    inflict >>= 1;
                    ++index;
                } while (!(inflict & 1));
                text[0] = 14;
                strcpy_0002c950((unsigned char *)(text + 1), (const unsigned char *)D_801EE4A4[index]);
                strcat_0002ca20((unsigned char *)text, (const unsigned char *)D_801EF93C);
                strcat_0002ca20((unsigned char *)text, (const unsigned char *)D_801EEE0C);
                length = strlen(text);
                text[length] = 15;
                text[length + 1] = 0;
            } else if (protect) {
                s32 index;
                if ((u8)equipment_get_protect_flags(item) == 0x2E) {
                    index = 8;
                } else {
                    index = 0;
                    do {
                        protect >>= 1;
                        ++index;
                    } while (!(protect & 1));
                }
                text[0] = 14;
                strcpy_0002c950((unsigned char *)(text + 1), (const unsigned char *)D_801EE4A4[index]);
                strcat_0002ca20((unsigned char *)text, (const unsigned char *)D_801EF93C);
                strcat_0002ca20((unsigned char *)text, (const unsigned char *)D_801EEE14);
                length = strlen(text);
                text[length] = 15;
                text[length + 1] = 0;
            }
            func_0004ef34(text, x + 8, y + 29);
        } else {
            func_0004ef34(D_801EEE00, x + 4, y + 16);
            func_0004ef34(D_80187BD4[(u8)equipment_get_element(item)], x + 32, y + 29);
        }
        load_panel_numbers();
        for (row = 0; row < 7; row++) {
            s32 stat = D_801EF298[row](id);
            s32 resistance = D_801EF2B0[row](id);
            if (row < 6) {
                select_stat_palette(stat);
                func_000885a8(panel_coord(x, row / 3 * 54 + 20), panel_coord(y, row % 3 * 10 + 44), stat, -4);
            }
            select_stat_palette(resistance);
            func_000885a8(x + 74, panel_coord(y, row * 10 + 80), resistance, -4);
        }
        COMBAT_DRAW_PAIR(0xDE000000, (u32)D_060047A0);
        func_00087b30(ARMY_ORG_PANEL_ASSETS->palette + 0x3A0, ARMY_ORG_PANEL_ASSETS->image + 0x2F48, 32, 48, 2);
        for (row = 0; row < 7; row++) {
            if (row < 6) {
                CombatDrawCommand *rectangle;
                CombatDrawCommand *cmd;
                s32 dx, dy, x0, y0;
                u32 s_field, t_base;
                s32 dy_clip, y_clip;

                COMBAT_DRAW_PAIR(COMBAT_DRAW_FIELD(0xe7, 24, 8), 0);
                rectangle = g_display_list_cursor++;
                dx = row / 3 * 54 + 4;
                x0 = x + dx;
                {
                    u32 hi = COMBAT_DRAW_FIELD(PANEL_POSITIVE(PANEL_QUARTER(x0 + 22)), 12, 12);
                    dy = row % 3 * 10 + 44;
                    y0 = y + dy;
                    rectangle->first = COMBAT_DRAW_FIELD(0xe4, 24, 8) | hi |
                                       COMBAT_DRAW_FIELD(PANEL_POSITIVE(PANEL_QUARTER(y0 + 8)), 0, 12);
                }
                rectangle->second = COMBAT_DRAW_FIELD(0, 24, 3) |
                                    COMBAT_DRAW_FIELD(PANEL_POSITIVE(PANEL_QUARTER(x0)), 12, 12) |
                                    COMBAT_DRAW_FIELD(PANEL_POSITIVE(PANEL_QUARTER(y0)), 0, 12);
                cmd = g_display_list_cursor++;
                cmd->first = COMBAT_DRAW_FIELD(0xe1, 24, 8);
                t_base = (row * 8) << 5;
                s_field = COMBAT_DRAW_FIELD(0 - PANEL_CLIP(x0, PANEL_QUARTER(x0), 1 << 10), 16, 16);
                dy_clip = row % 3 * 10 + 44;
                y_clip = y + dy_clip;
                cmd->second = s_field | COMBAT_DRAW_FIELD(t_base - PANEL_CLIP(y_clip, y_clip << 2, 1 << 10), 0, 16);
                COMBAT_DRAW_PAIR(COMBAT_DRAW_FIELD(0xf1, 24, 8),
                    COMBAT_DRAW_FIELD(1 << 10, 16, 16) | COMBAT_DRAW_FIELD(1 << 10, 0, 16));
                COMBAT_DRAW_PAIR(COMBAT_DRAW_FIELD(0xe7, 24, 8), 0);
            }
            func_00087200(x + 72, panel_coord(y, row * 10 + 80), 0x27);
        }
        COMBAT_DRAW_PAIR(0xDE000000, (u32)D_060063C8);
        for (row = 0; row < 7; row++) {
            s32 dy = row * 10 + 80;
            if (!(row & 1)) {
                load_stat_palette((u32)(D_06005EC0 + row * 16));
            }
            PANEL_RECT(x + 4, y + dy, x + 12, y + dy + 8, (row & 1) * 8, 0);
            func_00087200(x + 16, y + dy, 0x50);
            {
                COMBAT_DRAW_PAIR(COMBAT_DRAW_FIELD(0xe7, 24, 8), 0);
                {
                    CombatDrawCommand *rectangle = g_display_list_cursor++;
                    s32 dy_clip;
                    rectangle->first = COMBAT_DRAW_FIELD(0xe4, 24, 8) |
                                       COMBAT_DRAW_FIELD(PANEL_POSITIVE(PANEL_QUARTER(x + 68)), 12, 12) |
                                       COMBAT_DRAW_FIELD(PANEL_POSITIVE(PANEL_QUARTER(y + dy + 8)), 0, 12);
                    rectangle->second = COMBAT_DRAW_FIELD(0, 24, 3) |
                                        COMBAT_DRAW_FIELD(PANEL_POSITIVE(PANEL_QUARTER(x + 36)), 12, 12) |
                                        COMBAT_DRAW_FIELD(PANEL_POSITIVE(PANEL_QUARTER(y + dy)), 0, 12);
                    COMBAT_DRAW_PAIR(COMBAT_DRAW_FIELD(0xe1, 24, 8),
                        COMBAT_DRAW_FIELD(((0) << 5) - PANEL_CLIP(x + 36, PANEL_QUARTER(x + 36), 1 << 10), 16, 16) |
                        COMBAT_DRAW_FIELD(((16 + row * 8) << 5) -
                            PANEL_CLIP(y + dy_clip, (dy_clip = row * 10 + 80, (y + dy_clip) << 2), 1 << 10), 0, 16));
                    COMBAT_DRAW_PAIR(COMBAT_DRAW_FIELD(0xf1, 24, 8),
                        COMBAT_DRAW_FIELD(1 << 10, 16, 16) | COMBAT_DRAW_FIELD(1 << 10, 0, 16));
                }
                COMBAT_DRAW_PAIR(COMBAT_DRAW_FIELD(0xe7, 24, 8), 0);
            }
        }
    } else {
        id = g_item_inventory[ROW_INDEX(state, SELECTION(state))].field00;
        func_0004ef34(D_801EE46C[func_00045400(id)], x + 4, y + 4);
        func_0004ef34(D_801EE480[func_00045400(id)], x + 32, y + 17);
        func_0004ef34(D_801EEE1C, x + 4, y + 34);
        func_0004ef34(D_801EE494[func_00045440(id)], x + 32, y + 47);
    }
}
