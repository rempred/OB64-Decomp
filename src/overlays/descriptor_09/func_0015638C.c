#include "game/display_list_cursor.h"
#include "game/ovl09_menu.h"
#include "game/scenario_loader_draw.h"
#include "game/texture_load_calls.h"

extern u8 D_800E9C0E;
extern void *D_80214F5C;
void func_0004cb6c(s32, s32, s32, s32, s32, s32, s32);

#define ENTRY_HALF(entry, offset) (*(u16 *)((u8 *)(entry) + (offset)))

void func_0015638C(s32 x, s32 spacing, s16 alpha, u8 count, u8 position, u8 group, u8 selected, u8 returning,
                   u8 draw) {
    s32 texture_x, texture_y;
    u32 strip_rect;
    s32 background_offset;
    u32 left_word;
    s32 clip_mask;
    s32 top;
    u32 mode_word;
    MenuEntry *entry;
    s32 background_right;
    s32 texture_offset;
    s32 bank;
    /* Share the mode prefix, signed quarter-pixel X and image index to keep KMC allocation. */
    s32 texture_work;
    s32 entry_x;
    s32 visible_index;
    u32 entry_index;
    u32 origin_word;
    u32 strip_width;
    u32 resource;
    CombatDrawCommand *setup_commands;
    CombatDrawCommand *origin_command;
    CombatDrawCommand *sync_commands;
    CombatDrawCommand *strip_commands;
    CombatDrawCommand *icon_commands;
    CombatDrawCommand *color_command;

    /* Both callers pass a ninth byte, unused here. */
    (void)draw;

    if (alpha == 255) {
        /* KMC folds this repeated assignment and keeps the mode prefix in the delay slot. */
        texture_work = (s32)0xE3000000U;
        if (x < 0) {
            texture_work = (s32)0xE3000000U;
        }
        if (D_800E9C0E != 0) {
            /* Keep the top between the two halves of the mode word. */
            do {
                top = 135;
            } while (0);
            mode_word = texture_work | 0x1001;
            setup_commands = g_display_list_cursor;
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            COMBAT_DRAW_PAIR(0xFA000000, 0xFFFFFFC0);
            COMBAT_DRAW_PAIR(mode_word, 0);
            COMBAT_DRAW_PAIR(0xE200001C, 0x504240);
            COMBAT_DRAW_PAIR(0xFC119623, 0xFF2FFFFF);
            COMBAT_DRAW_PAIR(0xD7000002, 0x80008000);
            COMBAT_DRAW_PAIR(0xFD180000, (u32)D_80214F5C);
            COMBAT_DRAW_PAIR(0xF5180000, 0x07054150);
            COMBAT_DRAW_PAIR(0xE6000000, 0);
            COMBAT_DRAW_PAIR(0xF3000000, 0x073FF080);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            COMBAT_DRAW_PAIR(0xF5181000, 0x54150);
            COMBAT_DRAW_PAIR(0xF2000000, 0x7C07C);
            COMBAT_DRAW_PAIR(0xE7000000, 0);

            origin_command = setup_commands + 15;
            gTitleCardDisplayListCursor = origin_command;
            gTitleCardDisplayListCursor = setup_commands + 16;
            origin_command->first = 0xE1000000;
            background_offset = position * spacing - 23;
            entry_x = x + background_offset;
            background_right = entry_x + 0x40;
            setup_commands[14].first =
                ((((background_right * 4) & (~(s16)(background_right * 4) >> 31) & 0xFFC) << 12) |
                 0xE400029C);
            /* The one-trip scope keeps the right corner ahead of the left clip. */
            do {
                left_word = entry_x * 4;
                texture_work = (s16)left_word;
                clip_mask = ~texture_work >> 31;
                left_word &= clip_mask;
                left_word &= 0xFFC;
                left_word <<= 12;
                setup_commands[14].second = left_word | 0x21C;
            } while (0);
            if (texture_work < 0) {
                texture_offset = texture_work * 8;
                origin_word = (0U - (texture_offset & -(texture_offset <= 0))) << 16;
            } else {
                origin_word = 0;
            }
            origin_command->second = origin_word;
            if (top * 4 < 0) {
                /* The fixed top needs no adjustment. Retail retains the second store. */
                origin_command->second = origin_word;
            }
            COMBAT_DRAW_PAIR(0xF1000000, 0x04000800);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            COMBAT_DRAW_PAIR(0xFC119623, 0xFF2FFFFF);
            COMBAT_DRAW_PAIR(0xE200001C, 0x0F0A4000);
            COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
        }
    }

    func_000523b4(alpha);
    color_command = gTitleCardDisplayListCursor;
    entry_x = x;
    gTitleCardDisplayListCursor = color_command + 1;
    color_command[0].first = 0xFA000000;
    color_command[0].second = 0x50505000U | (u8)alpha;

    /* Entry indices scan the table. Only visible columns advance X. */
    entry_index = 0;
    visible_index = 0;
    /* KMC places the first comparison spill before the loop invariants with this guard. */
    if (visible_index < count) {
        top = 120;
        for (; visible_index < count; entry_index++) {
            if (returning != 0) {
                entry = &D_80213670->entries[(u8)entry_index];
                if (entry->group != group) {
                    continue;
                }
                resource = 0x0218E9B4;
                bank = 1;
                texture_work = 0;
            } else {
                resource = 0x02093576;
                bank = 2;
                texture_work = 9;
            }
            func_000E4BE0(resource, bank, texture_work);
            if (position != visible_index || alpha != 255) {
                func_0004cb6c(entry_x, top, entry_x + 17, top + 20, 0, 0, 0);
            } else if (position == visible_index && alpha == 255) {
                COMBAT_DRAW_PAIR(0xFA000000, 0xFFFFFF00U | (u8)alpha);
                func_0004cb6c(entry_x, top, entry_x + 17, top + 20, 0, 0, 0);
                COMBAT_DRAW_PAIR(0xFA000000, 0x50505000U | (u8)alpha);
            }
            visible_index += 1;
            entry_x += spacing;
        }
    }

    sync_commands = gTitleCardDisplayListCursor;
    gTitleCardDisplayListCursor = sync_commands + 1;
    sync_commands[0].first = 0xE7000000;
    sync_commands[0].second = 0;

    /* Retail keeps both selection and opacity tests inside the opaque underline pass. */
    if (alpha == 255) {
        entry_x = x;
        gTitleCardDisplayListCursor = sync_commands + 2;
        sync_commands[1].first = 0xFA000000;
        sync_commands[1].second = 0x50505000U | (u8)alpha;
        visible_index = 0;
        for (entry_index = 0; visible_index < count; entry_index++) {
            if (returning != 0) {
                entry = &D_80213670->entries[(u8)entry_index];
                if (entry->group != group) {
                    continue;
                }
                if (entry->next > 0 && entry->flag != 0x26) {
                    func_000E4BE0(0x0218E9B4U, 1, 1);
                    if (position != visible_index || alpha != 255) {
                        func_0004cb6c(entry_x, 117, entry_x + 17, 120, 0, 0, 0);
                    } else if (position == visible_index && alpha == 255) {
                        COMBAT_DRAW_PAIR(0xFA000000, 0xFFFFFF00U | (u8)alpha);
                        func_0004cb6c(entry_x, 117, entry_x + 17, 120, 0, 0, 0);
                        COMBAT_DRAW_PAIR(0xFA000000, 0x50505000U | (u8)alpha);
                    }
                }
            }
            visible_index += 1;
            entry_x += spacing;
        }
        COMBAT_DRAW_PAIR(0xE7000000, 0);
    }

    entry_x = x + 1;
    top = 122;
    texture_x = 0;
    texture_y = 0;
    visible_index = 0;
    for (entry_index = 0; visible_index < count; entry_index++) {
        if (returning != 0) {
            entry = &D_80213670->entries[(u8)entry_index];
            if (entry->group != group) {
                continue;
            }
            func_000E4FE4(0x0218E9B4U, 1, 2, (u16)(ENTRY_HALF(entry, 0x1E) >> 4), 16);
        } else {
            func_000E4BE0(0x02093576U, 2, 10);
        }
        icon_commands = gTitleCardDisplayListCursor;
        icon_commands[0].first = 0xE7000000;
        icon_commands[0].second = 0;
        gTitleCardDisplayListCursor = icon_commands + 1;
        if (position == visible_index && alpha == 255) {
            func_000523b4(alpha);
            if (returning) {
                func_0004cb6c(entry_x, top, entry_x + 15, top + 15, 0, 0, 0);
            } else {
                func_0004cb6c(entry_x, top, entry_x + 15, top + 15, texture_x, texture_y, 0);
            }
        } else {
            gTitleCardDisplayListCursor = icon_commands + 2;
            icon_commands[1].first = 0xFA000000;
            icon_commands[1].second = 0x50505000U | (u8)alpha;
            if (returning) {
                func_0004cb6c(entry_x, top, entry_x + 15, top + 15, 0, 0, 0);
            } else {
                func_0004cb6c(entry_x, top, entry_x + 15, top + 15, texture_x, texture_y, 0);
            }
        }
        /* Keep the sync ahead of the coordinate updates in KMC. */
        do {
            icon_commands = gTitleCardDisplayListCursor;
            gTitleCardDisplayListCursor = icon_commands + 1;
            icon_commands->first = 0xE7000000;
            icon_commands->second = 0;
        } while (0);
        visible_index += 1;
        entry_x += spacing;
        texture_x += 16;
        if (visible_index == 4) {
            texture_x = 0;
            texture_y = 16;
        }
    }

    if ((alpha == 255) && (D_800E9C0E != 0)) {
        func_000523b4(255);
        if (returning != 0) {
            entry = &D_80213670->entries[selected];
            strip_width = func_000E4FE4(0x0218E9B4U, 1, 3, (u16)(ENTRY_HALF(entry, 0x20) / 13), 13);
        } else {
            strip_width = func_000E4FE4(0x02093576U, 2, 11, position, 13);
        }

        /* Reserve the rectangle at packet 2 and fill it after centering the strip. */
        strip_rect = 0xE4000270;
        strip_commands = gTitleCardDisplayListCursor;
        gTitleCardDisplayListCursor = strip_commands + 1;
        gTitleCardDisplayListCursor = strip_commands + 2;
        gTitleCardDisplayListCursor = strip_commands + 3;
        gTitleCardDisplayListCursor = strip_commands + 4;
        strip_commands[3].first = 0xE1000000;
        gTitleCardDisplayListCursor = strip_commands + 5;
        strip_commands[0].first = 0xE7000000;
        strip_commands[0].second = 0;
        strip_commands[1].first = 0xE7000000;
        strip_commands[1].second = 0;
        strip_commands[3].second = 0;
        strip_commands[4].first = 0xF1000000;
        strip_commands[4].second = 0x04000400;
        strip_commands[5].first = 0xE7000000;
        strip_commands[5].second = 0;
        gTitleCardDisplayListCursor = strip_commands + 6;
        gTitleCardDisplayListCursor = strip_commands + 7;
        strip_commands[6].first = 0xE7000000;
        strip_commands[6].second = 0;

        entry_x = x + (18 - (s32)strip_width) / 2 + (position * spacing);
        strip_commands[2].first = COMBAT_DRAW_FIELD((entry_x + strip_width) * 4, 12, 12) | strip_rect;
        strip_commands[2].second = COMBAT_DRAW_FIELD(entry_x * 4, 12, 12) | 0x23C;
    }
}
