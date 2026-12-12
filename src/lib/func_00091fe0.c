#include "common/bcopy.h"
#include "game/army_org_menu_panel.h"
#include "game/army_org_motion.h"
#include "game/army_org_selection_list.h"
#include "game/boot_euler_matrix.h"
#include "game/character_record.h"
#include "game/character_equipment.h"
#include "game/ovl01_sprite.h"
#include "game/sprite_sequence.h"

extern u8 data_000db980[];
extern const u8 data_000dbed4[];
void func_0008754c(s32 x, s32 y, s32 right, s32 index);
void func_00090afc(s32 x, s32 y, u8 index);
void func_000bfd90(ArmyOrgMotion *motion, s32 *x, s32 *y);

#define RING_PI (*(const double *)(data_000dbed4 + 0x4BC))
#define WORK g_army_org_workspace
#define ASSETS (((u8 **)WORK)[0x64 / 4])
#define BANK (*(u32 *)(WORK + 0x18))
#define PANEL_ALPHA(win, layer) ((s16 *)((u8 *)(win) + ARMY_ORG_OFFSETOF(ArmyOrgWindow, alpha)))[layer]

static inline void load_ring_palette(u8 *palette)
{
    COMBAT_DRAW_PAIR(0xFD100000, (u32)palette);
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

static inline void load_equipment_palette(u32 palette)
{
    COMBAT_DRAW_PAIR(0xFD100000, palette);
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x073FC000);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

static inline void draw_panel_sprite(s32 offset, s32 x, s32 y, s32 dy)
{
    SpriteSequence *sequence = (SpriteSequence *)(WORK + offset);
    func_0006e660(sequence);
    func_00090afc(x + sequence->x, y + (sequence->y + dy), sequence->frame);
}

static inline void draw_equipment_tile(u16 item, s32 x, s32 y)
{
    u16 tile = item - 1;
    u32 offset = tile * 256 + 512;
    COMBAT_DRAW_PAIR(0xFD500000, ((u32 *)WORK)[0x18 / 4] + offset);
    COMBAT_DRAW_PAIR(0xF5500000, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x0707F400);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5480400, 0);
    COMBAT_DRAW_PAIR(0xF2000000, 0x0003C03C);
    func_00087200(x, y, 0x1B);
}

static inline void draw_ring_faces(void)
{
    COMBAT_DRAW_PAIR(0x06000204, 0x00000406);
    COMBAT_DRAW_PAIR(0x06000608, 0x0000080A);
    COMBAT_DRAW_PAIR(0x06000A0C, 0x00000C02);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

static inline void set_ring_alpha(s32 alpha)
{
    COMBAT_DRAW_PAIR(0xFA000000, 0xFFFFFF00 | (u8)alpha);
    COMBAT_DRAW_PAIR(0xE3000C00, 0);
    COMBAT_DRAW_PAIR(0xE3001201, 0);
    if (alpha == 255) {
        COMBAT_DRAW_PAIR(0xE200001C, 0x0F0A7008);
    } else {
        COMBAT_DRAW_PAIR(0xE200001C, 0x00504240);
    }
    COMBAT_DRAW_PAIR(0xFC119623, 0xFF2FFFFF);
}

static inline void draw_equipment_panel(u8 *buffer, ArmyOrgWindow *window, u8 page)
{
    u16 equipment[4];
    s32 dx, dy, last_dx, last_dy;
    s32 x, y, index, member, portrait;
    s32 mask, palette_offset;
    const CharacterRecord *character;
    SpriteSequence *sequence;

    if (!PANEL_ALPHA(window, page))
        return;
    x = window->current[0];
    y = window->current[1];
    memcpy(*(void **)(WORK + 0x1ED0), buffer + 0x4C0, 0x210);
    portrait = *(u16 *)(WORK + 0x24EC);
    member = (s16)((ArmyOrgSelection *)WORK)->member;
    character = (const CharacterRecord *)((u32)g_player_character_records + member * sizeof(CharacterRecord56));
    army_org_panel_reset_scissor();
    COMBAT_DRAW_PAIR(0xFA000000, 0xFFFFFF00 | (u8)PANEL_ALPHA(window, page));
    COMBAT_DRAW_PAIR(0xDE000000, (u32)data_000db980);
    if ((member != 0) & (member < PLAYER_CHARACTER_TABLE_COUNT)) {
        COMBAT_DRAW_PAIR(0x0100700E, (u32)(buffer + 0x4C0));
        draw_ring_faces();
        COMBAT_DRAW_PAIR(0x0100E01C, (u32)(buffer + 0x530));
        if (WORK[0x7C] & 3) {
            COMBAT_DRAW_PAIR(0x050E1012, 0);
        }
        if (WORK[0x7C] & 6) {
            COMBAT_DRAW_PAIR(0x050E1214, 0);
        }
        if (WORK[0x7C] & 0x0C) {
            COMBAT_DRAW_PAIR(0x050E1416, 0);
        }
        if (WORK[0x7C] & 0x18) {
            COMBAT_DRAW_PAIR(0x050E1618, 0);
        }
        if (WORK[0x7C] & 0x30) {
            COMBAT_DRAW_PAIR(0x050E181A, 0);
        }
        if (WORK[0x7C] & 0x21) {
            COMBAT_DRAW_PAIR(0x050E1A10, 0);
        }
        draw_ring_faces();
        COMBAT_DRAW_PAIR(0x0100C018, (u32)(buffer + 0x610));
        COMBAT_DRAW_PAIR(0x06000204, 0x406);
        COMBAT_DRAW_PAIR(0x06080A0C, 0x00080C0E);
        COMBAT_DRAW_PAIR(0x06101214, 0x00101416);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
        set_ring_alpha(PANEL_ALPHA(window, page));
        func_00087b30(ASSETS + 0x260, ASSETS + 0xB920, 16, 8, 6);
        func_0008754c(108, 33, 134, 0x69);
        if ((*(u32 *)(WORK + 0x7C) & 0xFFFF00) == 0xFFFF00) {
            palette_offset = 0;
        } else {
            func_0008754c((s32)(WORK[0x7D] / 100.0f * 25.0f + 108.0f), 33,
                          (s32)(WORK[0x7E] / 100.0f * 25.0f + 108.0f), 0x6B);
            palette_offset = (WORK[0x7C] >> 1) & 32;
        }
        func_00087b30(ASSETS + (palette_offset + 0x280), ASSETS + 0xB960, 16, 65, 2);
        func_00087200(112, 20, 0x61);
        func_00087200((s32)((character->alignment / 100.0f * 25.0f + 106.0f) - 0.0f), 28, 0x6D);
        load_ring_palette(ASSETS + 0x2C0);
        func_00087200(108, 38, 0x64);
        func_00087200(133, 38, 0x64);
        func_00087200(106, 41, 0x63);
        func_00087200(132, 41, 0x62);
        mask = 1;
        for (index = 0; index < 6; index++) {
            float angle, radius = 33.0f;
            s32 left, top;
            if (((index == 0) | (index == 3)) != 0)
                radius = 28.0f;
            angle = (index * 60.0f + 90.0f) / 180.0f * RING_PI;
            left = (s32)(func_00020bf0(angle) * radius);
            top = (s32)(-sinf(angle) * radius);
            if (mask & WORK[0x7C]) {
                load_ring_palette(ASSETS + 0x2A0);
            } else {
                load_ring_palette(ASSETS + 0x280);
            }
            mask *= 2;
            func_00087200(left + 52, top + 49, (u16)(index + 0x5B));
        }
    } else {
        COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
        set_ring_alpha(PANEL_ALPHA(window, page));
    }

    load_equipment_palette((u32)ASSETS + 0x20);
    draw_panel_sprite(0x1E30, x, y, 0);
    load_equipment_palette(BANK);
    for (index = 0; index < 4; index++) {
        sequence = (SpriteSequence *)(WORK + 0x1E60) + index;
        equipment[index] = 0;
        if (sequence && sequence->flags) {
            if (sequence->frame >= 2) {
                /* KMC keeps the slot displacement separate from the workspace base. */
                equipment[index] = ((u16 *)((u32)WORK + (index << 1)))[0x1BFE / 2];
            } else if (sequence->frame == 1) {
                u8 class_id = WORK[0x5E9];
                equipment[index] = g_army_org_default_equipment_getters[index](class_id, class_id);
            }
            if (sequence->frame != 3) {
                func_0006e660(sequence);
                func_000bfd90((ArmyOrgMotion *)(WORK + 0x1ED4) + index, &dx, &dy);
                if (equipment[index]) {
                    /* The sequence update can change the frame. */
                    switch (sequence->frame) {
                    case 2:
                    case 3:
                        draw_equipment_tile(equipment[index], (index & 1) * 22 + dx + 30,
                                            index / 2 * 4 + dy + 140);
                        break;
                    case 1:
                        draw_equipment_tile(equipment[index], (index & 1) * 22 + dx + 250,
                                            index / 2 * 22 + dy + 56);
                        break;
                    }
                }
                equipment[index] = 0;
            }
        }
    }
    sequence = (SpriteSequence *)(WORK + 0x1E30);
    if ((!sequence->flags || sequence->frame) && ((SpriteTable **)(WORK + 0x24F0))[portrait]) {
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xE3001001, 0);
        COMBAT_DRAW_PAIR(0xE200001C, 0x005041C8);
        COMBAT_DRAW_PAIR(0xE3001201, 0x2000);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xED000000, 0x1403BC);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        if (WORK[0x60C]) {
            func_00070988(((SpriteTable **)(WORK + 0x24F0))[portrait], x + 34, window->current[3] - 2);
        }
        army_org_panel_reset_scissor();
        COMBAT_DRAW_PAIR(0xE200001C, 0x0F0A7008);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
    }
    army_org_panel_set_alpha(PANEL_ALPHA(window, page));
    COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
    load_equipment_palette((u32)ASSETS + 0x20);
    draw_panel_sprite(0x1E40, x, y, 20);
    draw_panel_sprite(0x1E50, x, y, 0);
    load_equipment_palette(BANK);
    for (index = 0; index < 4; index++) {
        if (equipment[index]) {
            sequence = (SpriteSequence *)(WORK + 0x1E60) + index;
            if (sequence->flags) {
                func_0006e660(sequence);
                func_000bfd90((ArmyOrgMotion *)(WORK + 0x1ED4) + index, &last_dx, &last_dy);
                draw_equipment_tile(equipment[index], (index & 1) * 22 + last_dx + 30,
                                    index / 2 * 4 + last_dy + 140);
            }
        }
    }
}

void func_00091fe0(s32 buffer, s32 window_address, u8 page)
{
    draw_equipment_panel((u8 *)buffer, (ArmyOrgWindow *)window_address, page);
}
