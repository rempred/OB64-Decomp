#include "game/scenario_loader_1a4c10.h"
/* Keep the alternate header declarations separate. The code uses the shared character records. */
#define g_player_character_records scenario_item_characters
#include "game/scenario_item_views.h"
#undef g_player_character_records
#include "game/map_unit.h"
#include "game/dialog134.h"
#include "game/panel_constructor.h"
#include "game/ovl09_draw.h"
#include "game/scenario_loader_draw.h"
#include "game/class_field_lookups.h"
#include "game/character_record.h"
#include "game/unit_record_lookup.h"
#include "game/panel_rect_call.h"

static u8 D_80219620;
static u8 D_80219621[9];
static u8 D_8021962A;
static u8 D_8021962B;
static u8 D_8021962C;

u8 D_80219649;
Panel *D_80219650;
s32 D_80219654;
s32 D_80219658;

extern u8 D_80210219;
extern s32 D_801F3658;
extern s32 D_801ED5B0;
extern void *D_80214E80;
extern u8 D_80193BD8[];
extern u8 D_80193BF3[];
extern s32 D_801F3618;
extern u8 D_80213648[];

static const u32 D_802195DC = 0;
static const u8 D_802195E0[] = {
    0x81, 0x7C, 0x81, 0x7C, 0x81, 0x7C, 0x81, 0x7C,
    0x81, 0x7C, 0x81, 0x7C, 0x81, 0x7C, 0x81, 0x7C,
};

extern u16 g_player_soldier_hp_table[];
extern u8 D_80187C59[];
extern u8 D_80187C1A[];
extern u8 D_80219590;
extern s32 D_801F0DE0;
extern u8 D_801F0FDF;
extern u8 D_801F0FE0;
extern u8 D_801F0FE1;
extern u16 *D_800C4BDC;
extern u16 *D_800C4C4C;
extern u16 *D_801F0CA0;

void memset_00023780(void *buffer, s32 bytes);
void *resource_load_decompressed(u32 key);
void *func_000016C4(void *pointer);
void D_801B2D2C(void *unit);
s32 func_00147F1C(s32 id);
void func_0015DF10(u32 value);
void func_00052284(Panel *panel);
u8 class_get_leadership(s32 primary, s32 secondary);
void func_00147E94(s32 id);
u8 class_get_item_capacity(s32 primary, s32 secondary);
void func_00153ADC(s32 x, s32 y, s32 element);
void func_00153F80(s32 x, s32 y, u8 alignment);
void func_001540C4(s32 x, s32 y, u8 alignment);
void func_00153CE0(s32 x, s32 y, u8 value);
void func_00153A14(s32 x, s32 y, u16 hp, u16 max_hp);
void func_00155114(s32 x, s32 y);
s32 D_801DADF0(void *unit);
Panel *D_8017F36C(unsigned short id);
void D_8020CDA0(s32 se);

static void func_001A8318(void);
static s32 func_001A8C70(u8 primary, u8 secondary);

void func_001A7AC0(void)
{
    s32 slot;
    D_8021962B = 0;
    D_8021962C = 0;
    memset_00023780(D_80219621, sizeof(D_80219621));
    for (slot = 0; slot < SQUAD_MEMBER_SLOT_COUNT; slot++) {
        s32 member = D_801971F2[D_801F3658].members[slot];
        if (member) {
            D_80219621[D_801971F2[D_801F3658].positions[slot]] = member;
            if (slot == 0) {
                if (!g_player_character_records[member].record.hp)
                    D_8021962B = 1;
                else if (g_player_character_records[member].record.status_flags & CHARACTER_STATUS_PETRIFIED)
                    D_8021962C = 1;
            }
        }
    }
    D_80219650 = 0;
    D_80219654 = 0;
    D_80219658 = 0;
    D_80219649 = 0;
    D_8021962A = 0;
    D_801ED5B0 = D_801971F2[D_801F3658].positions[0];
    D_80214E80 = resource_load_decompressed(0x01DC2D10);
    D_80210219 = (D_80210219 & 15) | 0x20;
}

static void func_001A7C2C(void)
{
    func_000016C4(D_80214E80);
    if (D_8021962B != 0 || D_8021962C != 0) {
        u8 leader = D_801971F2[D_801F3658].members[0];
        if ((D_8021962B != 0 && *(u16 *)(D_80193BD8 + leader * sizeof(CharacterRecord56)) != 0) ||
            (D_8021962C != 0 && !(D_80193BF3[leader * sizeof(CharacterRecord56)] & CHARACTER_STATUS_PETRIFIED))) {
            MapUnit *unit = g_map_unit_ptrs[D_801F3658];
            D_801B2D2C(unit);
            unit->flags &= ~MAP_UNIT_FLAG_HAS_DEST;
            unit->bytes_90[2] = 0;
            unit->bytes_90[1] = 0;
            unit->bytes_b8[0] = 0;
            unit->words_7c[2] = -1;
            unit->words_7c[1] = -1;
            unit->dest_pos[0] = unit->pos[0];
            unit->dest_pos[1] = unit->pos[1];
            unit->dest_pos[2] = unit->pos[2];
            unit->home_tile = unit->map_cell;
            unit->flags &= ~0x02000000;
        }
    }
    D_80219658 = 0;
}

void func_001A7D74(void)
{
    /* Preserve the four unused words in the retail stack frame. */
    s32 frame_space[4];
    u8 member, primary, secondary;
    MapUnit *unit;
    func_001A8318();
    if (func_00147F1C((s32)g_map_unit_ptrs[D_801F3658])) {
        D_80219658 = 0;
        return;
    }
    if (D_80219658 == 0)
        return;
    if (D_80219649) {
        if (stage_map_update_message_dialog(D_80219620, 0, 0, 0, 1, 120) != 2) {
            D_80219649 = 0;
            D_80219658 = 0;
        }
    } else if (D_80219658 > 0) {
        member = D_80219621[D_801ED5B0];
        if (member != 0) {
            if (D_801971F2[D_801F3658].positions[0] == D_801ED5B0) {
                D_80219658 = 0;
                func_0015DF10(9);
                return;
            }
            if (member >= PLAYER_CHARACTER_TABLE_COUNT) {
                primary = secondary = 1;
            } else {
                primary = g_player_character_records[member].record.primary_class_id;
                secondary = g_player_character_records[member].record.secondary_class_id;
            }
            unit = g_map_unit_ptrs[D_801F3658];
            if (D_801F3658 == 0 && D_801971F2[0].positions[0] != D_801ED5B0) {
                D_80219620 = 0x4A;
                D_80219649 = 1;
                func_0015DF10(9);
            } else if (unit->flags & MAP_UNIT_FLAG_LEGION_ANCHOR) {
                if ((u8)func_001A8C70(primary, secondary) && g_player_character_records[member].record.hp &&
                    !(g_player_character_records[member].record.status_flags & CHARACTER_STATUS_PETRIFIED)) {
                    func_001A80EC();
                    func_0015DF10(0);
                    D_80219658 = 0;
                    return;
                }
                D_80219620 = member >= PLAYER_CHARACTER_TABLE_COUNT ||
                            (g_player_character_records[member].record.hp &&
                             !(g_player_character_records[member].record.status_flags & CHARACTER_STATUS_PETRIFIED))
                                ? 0x49 : 0x77;
                D_80219649 = 1;
                func_0015DF10(9);
            } else {
                if (class_get_leadership(primary, secondary) && g_player_character_records[member].record.hp &&
                    !(g_player_character_records[member].record.status_flags & CHARACTER_STATUS_PETRIFIED)) {
                    func_001A80EC();
                    func_0015DF10(0);
                    D_80219658 = 0;
                    return;
                }
                D_80219620 = member >= PLAYER_CHARACTER_TABLE_COUNT ||
                            (g_player_character_records[member].record.hp &&
                             !(g_player_character_records[member].record.status_flags & CHARACTER_STATUS_PETRIFIED))
                                ? 0x48 : 0x77;
                D_80219649 = 1;
                func_0015DF10(9);
            }
        } else {
            D_80219658 = 0;
            func_0015DF10(9);
        }
    } else {
        if (D_80219650)
            func_00052284(D_80219650);
        D_80210219 = 0x11;
        D_80219658 = -100;
        D_801F3618 = -1;
        func_0015DF10(1);
    }
}

void func_001A80EC(void)
{
    s32 slot;
    u8 saved;
    g_player_character_records[D_801971F2[D_801F3658].members[0]].record.status_flags &= ~CHARACTER_STATUS_SQUAD_LEADER;
    g_player_character_records[D_80219621[D_801ED5B0]].record.status_flags |= CHARACTER_STATUS_SQUAD_LEADER;
    for (slot = 1; slot < SQUAD_MEMBER_SLOT_COUNT; slot++) {
        if (D_801971F2[D_801F3658].members[slot] == D_80219621[D_801ED5B0]) {
            saved = D_801971F2[D_801F3658].members[0];
            D_801971F2[D_801F3658].members[0] = D_801971F2[D_801F3658].members[slot];
            D_801971F2[D_801F3658].members[slot] = saved;
            saved = D_801971F2[D_801F3658].positions[0];
            D_801971F2[D_801F3658].positions[0] = D_801971F2[D_801F3658].positions[slot];
            D_801971F2[D_801F3658].positions[slot] = saved;
            break;
        }
    }
    memset_00023780(D_80219621, sizeof(D_80219621));
    for (slot = 0; slot < SQUAD_MEMBER_SLOT_COUNT; slot++) {
        u8 member = D_801971F2[D_801F3658].members[slot];
        if (member)
            D_80219621[D_801971F2[D_801F3658].positions[slot]] = member;
    }
    func_00147E94((s32)g_map_unit_ptrs[D_801F3658]);
}

static void func_001A8318(void)
{
    Panel **panel_slot = &D_80219650;
    if (*panel_slot == 0) {
        *panel_slot = D_8017BFB0(0, 0, func_001A838C, 0x18, 0x18, 0x20, 0x20, 0x18, 0x18, 0x128, 0x3C);
    }
}

void func_001A838C(Panel *panel, s32 page)
{
    s32 x, y, member, slot;
    s32 primary, secondary;
    u8 formation, slots[5];
    CharacterRecord56 *character;
    MapUnit *unit;
    if (!PANEL_ALPHA(panel, page))
        return;
    x = panel->field2C;
    y = panel->field30;
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    func_000523b4(PANEL_ALPHA(panel, page));
    member = D_80219621[D_801ED5B0];
    if (member >= PLAYER_CHARACTER_TABLE_COUNT) {
        secondary = 1;
        primary = 1;
        character = &g_player_character_records[0];
    } else {
        character = &g_player_character_records[member];
        primary = character->record.primary_class_id;
        secondary = character->record.secondary_class_id;
    }
    if (!member) {
        func_00153ADC(x + 14, y + 18, 0);
        func_0015394C();
        func_00151F40(x + 2, y + 5, 0);
        func_00151F40(x + 88, y + 5, 1);
        func_00151F40(x + 124, y + 5, 3);
        func_00151F40(x + 198, y + 5, 2);
        func_00151F40(x + 240, y + 5, 7);
        func_001518FC(255, x + 237, y + 20);
        func_00155114(x + 168, y + 4);
        DRAW_EMPTY_PANEL(panel, page, x + 64, y);
        return;
    }
    if (secondary != 1) {
        func_00153F80(x + 32, y + 18, character->record.alignment);
        func_00153CE0(x + 2, y + 17, class_get_leadership(primary, secondary));
    }
    func_00153ADC(x + 14, y + 18, character->record.element);
    func_001520E0(D_801F36C0 + 0x420, D_801F0B90 + 0x39C8, 64, 16, 2);
    unit = g_map_unit_ptrs[D_801F3658];
    func_00151F40(x + 63, y + 1, 0x17);
    func_0015394C();
    if (member < PLAYER_CHARACTER_TABLE_COUNT) {
        func_001540C4(x + 32, y + 18, character->record.alignment);
        func_00151F40(x + 2, y + 5, 0);
        func_00151F40(x + 88, y + 5, 1);
        func_00151F40(x + 124, y + 5, 3);
        func_00153A14(x + 198, y + 5, character->record.hp, character->record.max_hp);
        func_00151318(x + 19, y + 5, character->field_34, 2);
        func_00151318(x + 103, y + 5, character->record.level, 0);
        func_00151318(x + 143, y + 5, character->experience, 0);
        func_00151318(x + 178, y + 5, class_get_item_capacity(primary, secondary), 1);
    } else {
        func_00151318(x + 8, y + 5, func_00152638(member), 1);
        func_00151F40(x + 19, y + 5, 7);
        func_00151318(x + 31, y + 5, 3, 1);
        func_00151318(x + 178, y + 5, 1, 1);
        func_00153A14(x + 198, y + 5, g_player_soldier_hp_table[member], D_80190F82.pool.maximum);
    }
    func_001518FC(class_get_movement_type(primary, secondary) - 1, x + 237, y + 20);
    func_00155114(x + 168, y + 4);
    if (unit->flags & MAP_UNIT_FLAG_LEGION_FOLLOWER) {
        s32 position;
        formation = func_0012E968(unit);
        COMBAT_DRAW_PAIR(0xDE000000, (u32)D_80213648);
        func_001520E0(D_801F36C0 + 0x360, D_801F0B90 + ((g_legion_records[formation].formation << 7) + 0x11C8), 16, 16, 2);
        func_00151F40(x + 42, y + 1, 0x21);
        func_001520E0(D_801F36C0 + 0x1A0, D_801F0B90 + 0x1648, 16, 4, 2);
        func_0012AE10(slots, (u8 *)&g_legion_records[formation], g_legion_records[formation].formation);
        for (slot = 0; slot < SQUAD_MEMBER_SLOT_COUNT; slot++)
            if (slots[slot] == D_801F3658)
                break;
        position = D_80210217[g_legion_records[formation].formation][slot];
        {
            s32 column = (position >> 4) * 3 + 42;
            s32 row = (position & 15) + 1;
            func_00151F40(x + column, y + row, 0x36);
        }
    }
    if (member >= PLAYER_CHARACTER_TABLE_COUNT) {
        func_0004ef34((void *)D_802195E0, x + 54, y + 18);
        func_0004ef34((void *)class_get_name(primary, secondary), x + 148, y + 18);
    } else {
        func_0004ef34(character, x + 54, y + 18);
        func_0004ef34((void *)class_get_name(primary, secondary), x + 148, y + 18);
    }
}

static s32 func_001A8C70(u8 primary, u8 secondary)
{
    if (D_80187C59[primary * sizeof(CharacterClassRecord)] != secondary) {
        return D_80187C1A[secondary * sizeof(CharacterClassRecord)] == 2;
    }
    return D_80187C1A[primary * sizeof(CharacterClassRecord)] == 2;
}

void func_001A8CCC(void)
{
    s32 selection;
    s32 previous;
    if (D_80219658 == -100) {
        if (++D_80219590 >= 11) {
            func_001A7C2C();
            D_801F0FE1 = D_801DADF0(g_map_unit_ptrs[(D_801F0DE0 = 4, D_801F3658)]);
            D_801F0FDF = 2;
            D_801F0FE0 = 3;
        }
        return;
    }
    if ((*D_800C4BDC & D_801F0CA0[3]) && D_8017F36C(0x300) == 0) {
        D_8017EF24(0x31051, 0x200, 0x98, 0x70, 0xA8, 0x80, 0x18, 0x64, 0x128, 0x8C);
        D_8020CDA0(0x10);
        return;
    }
    if (D_8017F36C(0x300) != 0) {
        return;
    }
    selection = D_801ED5B0;
    previous = selection;
    if (D_80219649 == 0) {
        if (*D_800C4C4C & 0x800) {
            if (selection >= 3) {
                selection -= 3;
            }
        } else if (*D_800C4C4C & 0x400) {
            if (selection < 6) {
                selection += 3;
            }
        }
        if (*D_800C4C4C & 0x200) {
            if (selection < 3) {
                selection += selection < 2;
            } else if (selection < 6) {
                selection += selection < 5;
            } else {
                selection += selection < 8;
            }
        } else if (*D_800C4C4C & 0x100) {
            if (selection < 3) {
                selection -= selection > 0;
            } else if (selection < 6) {
                selection -= selection >= 4;
            } else {
                selection -= selection >= 7;
            }
        }
        if (selection != previous) {
            D_8020CDA0(2);
        }
    }
    D_801ED5B0 = selection;
    if (*D_800C4BDC & D_801F0CA0[0]) {
        D_80219658 = 1;
    } else if (*D_800C4BDC & D_801F0CA0[1]) {
        D_80219658 = -1;
    }
    func_001A7D74();
}
