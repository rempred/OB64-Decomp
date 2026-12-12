#include "common/bcopy.h"
#include "game/army_org_legion_projection.h"
#include "game/army_org_panel_draw.h"
#include "game/army_org.h"
#include "game/combat_draw_commands.h"
#include "game/character_record.h"
#include "game/army_org_class_panel_draw.h"

typedef float f32;

typedef struct {
    u8 index;
    u8 field_01;
    u16 flags;
} ProjectionEntry;

typedef struct {
    u8 pad0[0x14];
    u8 *icons;
    u8 pad18[0x20 - 0x18];
    u8 *big;
    u8 *small;
    u8 *smallAlt;
} ResBA9;

typedef struct {
    u8 reserved_00[0x14];
    u8 *icons;
    u8 reserved_18[8];
    u8 *large_portraits;
    u8 *small_portraits;
    u8 *alternate_portraits;
    u8 reserved_2C[0x48 - 0x2C];
    u8 *status_palettes;
    u8 *empty_hp_palettes;
} RosterImages;

extern u8 D_801EE7E8[];
extern u8 D_801EE868[];
extern u8 D_06002528[];
extern u8 D_06003498[];
extern u8 D_060035E8[];
extern u8 D_06002460[];
extern u8 D_06000330[];
extern u8 D_06005618[];
extern u8 D_06005738[];
extern u8 D_060068D8[];
extern u8 D_06006950[];
extern const LegionSlotOrder D_801EF984;
extern u8 D_8018ECE4[][6];
extern CombatDrawCommand D_06002470[];
extern CombatDrawCommand D_060025E8[];
extern CombatDrawCommand D_06002610[];
extern u8 D_80191010[];

void func_0004ef18(void);
void func_000225d0(void *, f32, f32, f32, f32, f32, f32, f32);
void func_000210c0(void *, f32, f32, f32, f32, f32, f32, f32, f32, f32);
void guMtxIdent(void *);
void memset_00023780(void *, s32);
void guTranslate(void *, f32, f32, f32);
void func_000b34c4(f32 *x, f32 *y, s32 index);
void func_000b362c(f32 *x, f32 *y, s32 index);
void func_00022c78(void *, f32, f32, f32, f32, f32, f32, f32);
void guScale(void *, f32, f32, f32);
void func_00088024(u8);
void func_000a9fec(void);
void func_000aaf74(s32, s32, s32);
s32 func_000b3448(u16);
void func_000aa0d8(s32);
u8 *func_000b8ec4(void);
void func_000a8370(s32 squad, s32 x, s32 y);
void func_000ab330(void);
void func_000ab5ec(void);
void func_000ab6d8(u16, u8, s32, s32, s32, s32);
void func_000ada74(u8 *, u16);
void func_000b24bc(void);
void func_000b3588(f32 *x, f32 *y, s32 index);
void guMtxL2F(f32 mf[4][4], void *m);
unsigned char D_8016DE1C(int, int);
int D_8016DF18(int, int);
int func_00043e18(int primary, int secondary);
u16 func_000b86f8(u8 member);
extern u8 class_get_leadership(s32 primary, s32 secondary);
void func_000aa2ec(u8 kind, s32 x, s32 y);

static s32 func_000a71c8(f32 x, f32 unused_y);
static void func_000a723c(void *m, s32 *x, s32 *y);
static void func_000a7360(u8 c);
static void func_000a7658(u8 slot);
static void func_000a7d7c(s32 member, s32 x, s32 y);

#define STATE g_army_org_workspace
#define HALF(off) (((u16 *)STATE)[(off) / 2])
#define WORD(off) (((s32 *)STATE)[(off) / 4])
#define REAL(off) (*(f32 *)(STATE + (off)))
#define LIST_MEMBER(n) (*(u16 *)(STATE + ((n) << 1) + 0x1C0E))
#define MEMBER_ENTRY(n) ((ProjectionEntry *)(STATE + ((n) * 4 + 0x32C)))
#define SQUAD_ENTRY(n) ((ProjectionEntry *)(STATE + ((n) * 4 + 0x4BC)))
#define EXTRA_ENTRY(n) ((ProjectionEntry *)(STATE + ((n) * 4 + 0x5B0)))
#define MEMBER_MTX(n) (buffer + ((n) * 64 + 0x1B10))
#define SQUAD_MTX(n) (buffer + ((n) * 64 + 0x950))
#define EXTRA_MTX(n) (buffer + ((n) * 64 + 0x1990))
#define PROJECTION_FLAGS HALF(0x130)
#define SQUAD_COUNT WORD(0x2B8)
#define EXTRA_COUNT WORD(0x2BC)
#define LIST_COUNT WORD(0x5C8)
#define MEMBER_COUNT WORD(0x5CC)
#define INDEPENDENT_COUNT WORD(0x5D0)
#define DRAW_COLOR STATE[0x5E4]
#define PHYSICAL(address) ((u32)(address) - 0x80000000u)

/* Building the low bits separately keeps the matrix command inside the layer loop. */
#define LOAD_MODELVIEW(address) { \
    CombatDrawCommand *cmd = g_display_list_cursor++; \
    cmd->first = 0xDA380000; \
    cmd->first |= 3; \
    cmd->second = PHYSICAL(address); \
}

#define SELECT_SLOT(entry, selected) { \
    if (STATE[0x14D]) { \
        if (((entry)->flags & 7) == HALF(0x198)) { \
            func_000a9fec(); \
            (selected) = 1; \
        } \
    } else { \
        (selected) = 1; \
    } \
}

static inline void load_squad_texture(void)
{
    COMBAT_DRAW_PAIR(0xFD500000, WORD(0x10));
    COMBAT_DRAW_PAIR(0xF5500000, 0x0709C250);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x073FF400);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5400400, 0x0009C250);
    COMBAT_DRAW_PAIR(0xF2000000, 0x0007C1FC);
}

void func_000a4a00(u8 *buffer)
{
    s32 i, layer, slot_index, index, flagged;
    struct {
        f32 entry_x;
        f32 entry_y;
        f32 list_x;
        f32 list_y;
        f32 member[2];
        f32 group_x;
        f32 group_y;
        f32 squad_x;
        f32 squad_y;
        LegionSlotOrder extra_order;
        u32 align_extra;
        f32 extra_x;
        f32 extra_y;
        LegionSlotOrder legion_order;
        u32 align_legion;
        f32 legion[2];
        s32 free_x;
        s32 free_y;
        s32 independent_x;
        s32 independent_y;
        s32 slot_x;
        s32 slot_y;
        s32 special_x;
        s32 special_y;
        u32 edges[4][10];
    } draw;

    if (STATE && *(s16 *)(STATE + 0x120) > 0) {
        func_0004ef18();
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xDB060018, PHYSICAL(ARMY_ORG_PANEL_ASSETS->reserved));
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        func_000225d0(buffer, -160.0f, 160.0f, -120.0f, 120.0f, -10.0f, 100.0f, 1.0f);
        func_000210c0(buffer + 0x140, 0.0f, 0.0f, -10.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f);
        func_000b24bc();
        func_000210c0(buffer + 0x100, REAL(0x5F8), REAL(0x5FC), -10.0f, REAL(0x5F8), REAL(0x5FC), 0.0f, 0.0f, 1.0f, 0.0f);
        guMtxIdent(buffer + 0x40);
        COMBAT_DRAW_PAIR(0xDE000000, (u32)D_801EE7E8);
        if (STATE[0x88]) {
            u8 *bank;
            s32 tile;
            COMBAT_DRAW_PAIR(0xDA380007, PHYSICAL(buffer));
            COMBAT_DRAW_PAIR(0xDA380005, PHYSICAL(buffer + 0x140));
            COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
            COMBAT_DRAW_PAIR(0xD7000002, 0x80008000);
            tile = STATE[0x88] - 1;
            bank = *(u8 **)(STATE + 12);
            func_00087b30(bank + tile * 32, bank + (tile * 2048 + 64), 64, 64, 0);
            COMBAT_DRAW_PAIR(0xDA380003, PHYSICAL(buffer + 64));
            COMBAT_DRAW_PAIR(0xDE000000, (u32)D_06002528);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
        }

        /* List entries and free members share a matrix bank. Squads and extra slots have their own. */
        MEMBER_COUNT = 0;
        INDEPENDENT_COUNT = 0;
        SQUAD_COUNT = 0;
        EXTRA_COUNT = 0;
        LIST_COUNT = 0;
        memset_00023780(STATE + 0x32C, 0x190);
        memset_00023780(STATE + 0x4BC, 0xF0);
        memset_00023780(STATE + 0x5B0, 0x18);
        for (i = 0; i < 10; i++) {
            memcpy(ARMY_ORG_WINDOWS->windows[i].vertices, buffer + (i * 64 + 0x200), 64);
        }
        if (PROJECTION_FLAGS & 0x100) {
            for (i = 0; i < 21; i++) {
                ProjectionEntry *entry = MEMBER_ENTRY(LIST_COUNT);
                if (LIST_MEMBER(i) == 0) {
                    entry->flags = 0;
                    break;
                }
                func_000b3588(&draw.entry_x, &draw.entry_y, i);
                entry->index = LIST_MEMBER(i);
                entry->flags = 1;
                guTranslate(MEMBER_MTX(LIST_COUNT), draw.entry_x, draw.entry_y, 0.0f);
                LIST_COUNT++;
            }
        }
        if (PROJECTION_FLAGS & 0x200) {
            for (i = 0; i < HALF(0x1BFC); i++) {
                ProjectionEntry *entry = MEMBER_ENTRY(LIST_COUNT);
                if (LIST_MEMBER(i) == 0) {
                    entry->flags = 0;
                    break;
                }
                func_000b3588(&draw.list_x, &draw.list_y, i);
                entry->index = LIST_MEMBER(i);
                entry->flags = 1;
                guTranslate(MEMBER_MTX(LIST_COUNT), draw.list_x, draw.list_y, 0.0f);
                LIST_COUNT++;
            }
        }
        if (PROJECTION_FLAGS & 3) {
            for (i = 0; i < ARMY_ORG_WORKSPACE->free_members; i++) {
                ProjectionEntry *entry;
                func_000b34c4(&draw.member[0], &draw.member[1], i);
                entry = MEMBER_ENTRY(MEMBER_COUNT);
                entry->index = (STATE + i)[0x1A2E];
                if ((u8)func_000a71c8(draw.member[0], draw.member[1])) {
                    entry->flags = 1;
                    guTranslate(MEMBER_MTX(MEMBER_COUNT), *draw.member, draw.member[1], 0.0f);
                    MEMBER_COUNT++;
                } else {
                    entry->flags = 0;
                }
            }
        }
        if (PROJECTION_FLAGS & 0xC0) {
            s16 group = (s16)HALF(0x186) / 6;
            func_000b34c4(&draw.group_x, &draw.group_y, group * 6);
            draw.group_x += 25.0f;
            draw.group_y += 15.0f;
            guTranslate(buffer + 0x3B10, draw.group_x, draw.group_y, 0.0f);
        }
        if (PROJECTION_FLAGS & 5) {
            s32 entry_offset;
            for (i = 0; i < ARMY_ORG_WORKSPACE->independent_squads; i++) {
                func_000b362c(&draw.squad_x, &draw.squad_y, i);
                entry_offset = i * 4 + 0x4BC;
                STATE[entry_offset] = (STATE + i)[0x1A92];
                guTranslate(SQUAD_MTX(SQUAD_COUNT), draw.squad_x, draw.squad_y, 0.0f);
                INDEPENDENT_COUNT++;
                SQUAD_COUNT++;
            }
        }
        if (PROJECTION_FLAGS & 0x10) {
            ProjectionEntry *entry = EXTRA_ENTRY(EXTRA_COUNT);
            entry->index = 30;
            if (HALF(0xA4) & 1) {
                entry->flags = 0;
            } else {
                entry->flags = HALF(0x18C) >= 128 ? 0x2000 : 0;
            }
            memcpy(STATE + 0x1B0, EXTRA_MTX(EXTRA_COUNT), 64);
            EXTRA_COUNT++;
        }
        if (PROJECTION_FLAGS & 0x800) {
            ProjectionEntry *entry = EXTRA_ENTRY(EXTRA_COUNT);
            entry->index = 31;
            entry->flags = HALF(0x18C) >= 128 ? 0x2000 : 0;
            memcpy(STATE + 0x1F0, EXTRA_MTX(EXTRA_COUNT), 64);
            EXTRA_COUNT++;
            guTranslate(buffer + 0x3B90, -7.5f, -44.5f, 0.0f);
            guTranslate(buffer + 0x3BD0, -36.0f, 10.0f, 0.0f);
        }
        if (PROJECTION_FLAGS & 0x20) {
            draw.extra_order = D_801EF984;
            for (i = 0; i < ARMY_ORG_LEGION_SQUAD_SLOTS; i++) {
                s32 independent = ARMY_ORG_WORKSPACE->independent_squads;
                s32 legions = ARMY_ORG_WORKSPACE->legion_count;
                ProjectionEntry *entry;
                u8 squad;
                s16 bits;
                index = draw.extra_order.position[i];
                /* Project the extra slots using a temporary one-legion layout. */
                ARMY_ORG_WORKSPACE->independent_squads = 0;
                ARMY_ORG_WORKSPACE->legion_count = 1;
                func_000b3830(&draw.extra_x, &draw.extra_y, 0, index);
                ARMY_ORG_WORKSPACE->legion_count = legions;
                ARMY_ORG_WORKSPACE->independent_squads = independent;
                entry = EXTRA_ENTRY(EXTRA_COUNT);
                squad = ARMY_ORG_WORKSPACE->legions[10].squads[index];
                entry->index = squad;
                if (squad != ARMY_ORG_EMPTY_SLOT) {
                    bits = index - 0x8000;
                } else {
                    bits = index + 0x2060;
                }
                entry->flags = bits;
                func_00022c78(EXTRA_MTX(EXTRA_COUNT), 0.0f, 0.0f, 0.0f, 0.7f,
                              draw.extra_x * 0.7f - 48.0f, draw.extra_y * 0.7f + 24.0f, 0.0f);
                EXTRA_COUNT++;
            }
        }
        if (PROJECTION_FLAGS & 9) {
            draw.legion_order = D_801EF984;
            for (i = 0; i < ARMY_ORG_WORKSPACE->legion_count; i++) {
                index = (STATE + i)[0x1AB0];
                for (slot_index = 0; slot_index < ARMY_ORG_LEGION_SQUAD_SLOTS; slot_index++) {
                    s32 slot = draw.legion_order.position[slot_index];
                    ProjectionEntry *entry;
                    u8 squad;
                    s16 bits;
                    func_000b3830(&draw.legion[0], &draw.legion[1], i, slot);
                    entry = SQUAD_ENTRY(SQUAD_COUNT);
                    squad = ARMY_ORG_WORKSPACE->legions[index].squads[slot];
                    entry->index = squad;
                    if (squad != ARMY_ORG_EMPTY_SLOT) {
                        bits = slot - 0x8000;
                    } else {
                        bits = ((u32)index << 4) + (slot + 0x2000);
                    }
                    entry->flags = bits;
                    guTranslate(SQUAD_MTX(SQUAD_COUNT), *draw.legion, draw.legion[1], 0.0f);
                    SQUAD_COUNT++;
                }
            }
        }
        if (PROJECTION_FLAGS & 0x400) {
            guScale(buffer + 0xC0, REAL(0x24F8), REAL(0x24F8), 1.0f);
        }
        COMBAT_DRAW_PAIR(0xE200001C, 0x0F0A7008);
        COMBAT_DRAW_PAIR(0xFC119623, 0xFF2FFFFF);
        if (PROJECTION_FLAGS & 0x300) {
            COMBAT_DRAW_PAIR(0xDA380007, PHYSICAL(buffer));
            COMBAT_DRAW_PAIR(0xDA380005, PHYSICAL(buffer + 0x100));
            for (i = 0; i < LIST_COUNT; i++) {
                ProjectionEntry *entry = MEMBER_ENTRY(i);
                if (entry->flags) {
                    COMBAT_DRAW_PAIR(0xDA380003, PHYSICAL(MEMBER_MTX(i)));
                    COMBAT_DRAW_PAIR(0xE3001001, 0);
                    COMBAT_DRAW_PAIR(0xD7000002, 0x80008000);
                    if ((entry->index & 0x7F) == HALF(0x5E8)) {
                        DRAW_COLOR = entry->index & 0x80 ? 5 : 0;
                    } else {
                        DRAW_COLOR = entry->index & 0x80 ? 6 : 4;
                    }
                    func_00088024(DRAW_COLOR);
                    func_000a7360(entry->index & 0x7F);
                }
            }
        }

        /* The workspace supplies the order of the five drawing passes. */
        for (layer = 0; layer < 5; layer++) {
            COMBAT_DRAW_PAIR(0xDA380007, PHYSICAL(buffer));
            switch ((STATE + layer)[0x92]) {
            case 1:
                if (MEMBER_COUNT) {
                    COMBAT_DRAW_PAIR(0xDA380005, PHYSICAL(buffer + 0x100));
                    COMBAT_DRAW_PAIR(0xE3001001, 0);
                    COMBAT_DRAW_PAIR(0xE3001201, 0);
                    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_06002460);
                    for (i = 0; i < ARMY_ORG_WORKSPACE->free_members; i++) {
                        ProjectionEntry *entry = MEMBER_ENTRY(i);
                        if (entry->flags) {
                            LOAD_MODELVIEW(MEMBER_MTX(i));
                            func_000a723c(MEMBER_MTX(i), &draw.free_x, &draw.free_y);
                            index = entry->index;
                            if (ARMY_ORG_WORKSPACE->members[index].flags & 0x80) {
                                if (HALF(0x134) == 2 && (STATE + HALF(0x14E))[0x1A2E] == index) {
                                    DRAW_COLOR = 5;
                                } else {
                                    DRAW_COLOR = 6;
                                }
                            } else {
                                if (HALF(0x134) == 2 && (STATE + HALF(0x14E))[0x1A2E] == index) {
                                    DRAW_COLOR = 0;
                                } else {
                                    DRAW_COLOR = 4;
                                }
                            }
                            func_00088024(DRAW_COLOR);
                            func_000a7d7c(index, draw.free_x, draw.free_y);
                        }
                    }
                }
                break;
            case 2:
                COMBAT_DRAW_PAIR(0xDA380005, PHYSICAL(buffer + 0x100));
                COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
                for (i = (INDEPENDENT_COUNT - 1) / 3 * 3; i >= 0; i -= 3) {
                    for (index = i; index < i + 3; index++) {
                        ProjectionEntry *entry;
                        s32 squad_index;

                        if (index >= INDEPENDENT_COUNT) {
                            break;
                        }
                        COMBAT_DRAW_PAIR(0xE7000000, 0);
                        LOAD_MODELVIEW(SQUAD_MTX(index));
                        entry = SQUAD_ENTRY(index);
                        squad_index = entry->index;
                        if (ARMY_ORG_WORKSPACE->squads[(u8)squad_index].flags & 0x80) {
                            if (HALF(0x134) == 3 && squad_index == STATE[0x18D]) {
                                if (STATE[0x14D] == 2) {
                                    func_000a9fec();
                                }
                                DRAW_COLOR = 5;
                            } else {
                                DRAW_COLOR = 6;
                            }
                        } else {
                            if (HALF(0x134) == 3 && squad_index == STATE[0x18D]) {
                                if (STATE[0x14D] == 2) {
                                    func_000a9fec();
                                }
                                DRAW_COLOR = 0;
                            } else {
                                DRAW_COLOR = 4;
                            }
                        }
                        COMBAT_DRAW_PAIR(0xD7000002, 0x80008000);
                        load_squad_texture();
                        func_000a723c(SQUAD_MTX(index), &draw.independent_x, &draw.independent_y);
                        func_000a8370(entry->index, draw.independent_x, draw.independent_y);
                        if (STATE[0x1E2D] && HALF(0x18C) == entry->index && STATE[0x14D] == 2) {
                            func_000aaf74(HALF(0x18C), draw.independent_x, draw.independent_y);
                        }
                        COMBAT_DRAW_PAIR(0xE3000C00, 0x80000);
                        COMBAT_DRAW_PAIR(0xD7000000, 0x80008000);
                    }
                }
                break;
            case 3:
                COMBAT_DRAW_PAIR(0xDA380005, PHYSICAL(buffer + 0x100));
                COMBAT_DRAW_PAIR(0xE3001201, 0x3000);
                COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
                for (i = INDEPENDENT_COUNT; i < SQUAD_COUNT; i++) {
                    ProjectionEntry *entry;
                    s32 selected;
                    COMBAT_DRAW_PAIR(0xE7000000, 0);
                    LOAD_MODELVIEW(SQUAD_MTX(i));
                    COMBAT_DRAW_PAIR(0xD7000002, 0x80008000);
                    flagged = 0;
                    selected = 0;
                    entry = SQUAD_ENTRY(i);
                    if (HALF(0x134) == 4) {
                        if (entry->flags & 0x2000) {
                            if (((entry->flags >> 4) & 7) == HALF(0x18E)) {
                                SELECT_SLOT(entry, selected);
                            }
                        } else if (ARMY_ORG_WORKSPACE->squads[entry->index].legion == HALF(0x18E)) {
                            SELECT_SLOT(entry, selected);
                        }
                    }
                    if (entry->index != ARMY_ORG_EMPTY_SLOT) {
                        s32 squad = entry->index;
                        if ((ARMY_ORG_WORKSPACE->legions[ARMY_ORG_WORKSPACE->squads[squad].legion].flags & 0x80) ||
                            (ARMY_ORG_WORKSPACE->squads[squad].flags & 0x80)) {
                            flagged++;
                        }
                    }
                    if (flagged) {
                        u8 *state = STATE;
                        if (selected) {
                            state[0x5E4] = 5;
                        } else {
                            state[0x5E4] = 6;
                        }
                    } else {
                        u8 *state = STATE;
                        if (!selected) {
                            state[0x5E4] = 4;
                        } else {
                            state[0x5E4] = 0;
                        }
                    }
                    if (entry->flags & 0x2000) {
                        func_00088024(DRAW_COLOR);
                        COMBAT_DRAW_PAIR(0xDE000000, (u32)D_06000330);
                    } else {
                        load_squad_texture();
                        func_000a723c(SQUAD_MTX(i), &draw.slot_x, &draw.slot_y);
                        func_000a8370(entry->index, draw.slot_x, draw.slot_y);
                        if (STATE[0x1E2D] && HALF(0x18C) == entry->index && STATE[0x14D] == 2) {
                            func_000aaf74(HALF(0x18C), draw.slot_x, draw.slot_y);
                        }
                    }
                    COMBAT_DRAW_PAIR(0xE3000C00, 0x80000);
                    COMBAT_DRAW_PAIR(0xD7000000, 0x80008000);
                }
                break;
            case 4:
                if (PROJECTION_FLAGS & 0x800) {
                    COMBAT_DRAW_PAIR(0xE3000C00, 0);
                    COMBAT_DRAW_PAIR(0xFCFFFFFF, 0xFFFDF6FB);
                    COMBAT_DRAW_PAIR(0xE200001C, 0x005041C8);
                    COMBAT_DRAW_PAIR(0xFA000000, 0x80);
                    COMBAT_DRAW_PAIR(0xE7000000, 0);
                    COMBAT_DRAW_PAIR(0xE4440390, 0x000C0140);
                    COMBAT_DRAW_PAIR(0xE1000000, 0);
                    COMBAT_DRAW_PAIR(0xF1000000, 0);
                    COMBAT_DRAW_PAIR(0xE7000000, 0);
                    COMBAT_DRAW_PAIR(0xE7000000, 0);
                    COMBAT_DRAW_PAIR(0xE3000C00, 0x80000);
                    COMBAT_DRAW_PAIR(0xE200001C, 0x0F0A7008);
                    COMBAT_DRAW_PAIR(0xFC119623, 0xFF2FFFFF);
                }
                COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
                COMBAT_DRAW_PAIR(0xDA380005, PHYSICAL(buffer + 0x140));
                for (i = 0; i < EXTRA_COUNT; i++) {
                    ProjectionEntry *entry;
                    COMBAT_DRAW_PAIR(0xE7000000, 0);
                    COMBAT_DRAW_PAIR(0xE3001201, 0x3000);
                    COMBAT_DRAW_PAIR(0xE200001C, 0x0F0A7008);
                    COMBAT_DRAW_PAIR(0xFC119623, 0xFF2FFFFF);
                    LOAD_MODELVIEW(EXTRA_MTX(i));
                    COMBAT_DRAW_PAIR(0xD7000002, 0x80008000);
                    entry = EXTRA_ENTRY(i);
                    if (PROJECTION_FLAGS & 0x20) {
                        if (STATE[0x9A] == 0) {
                            flagged = 0;
                            if (entry->index != ARMY_ORG_EMPTY_SLOT) {
                                u8 legion = ARMY_ORG_WORKSPACE->squads[entry->index].legion;
                                flagged = ARMY_ORG_WORKSPACE->legions[legion].flags >> 7;
                            }
                            if (flagged) {
                                DRAW_COLOR = 5;
                            } else {
                                DRAW_COLOR = 3;
                            }
                        } else if (STATE[0x9A] == 1) {
                            if ((entry->flags & 7) == HALF(0x198)) {
                                func_000a9fec();
                                DRAW_COLOR = 3;
                            } else {
                                DRAW_COLOR = 4;
                            }
                        } else {
                            goto default_color;
                        }
                    } else {
default_color:
                        DRAW_COLOR = 3;
                    }
                    if (entry->flags & 0x2000) {
                        func_00088024(DRAW_COLOR);
                        COMBAT_DRAW_PAIR(0xDE000000, (u32)D_06000330);
                    } else {
                        load_squad_texture();
                        func_000a723c(EXTRA_MTX(i), &draw.special_x, &draw.special_y);
                        func_000a8370(entry->index, draw.special_x, draw.special_y);
                    }
                    COMBAT_DRAW_PAIR(0xE3000C00, 0x80000);
                    if (PROJECTION_FLAGS & 0x800) {
                        LOAD_MODELVIEW(buffer + 0x1990);
                        COMBAT_DRAW_PAIR(0xDA380001, PHYSICAL(buffer + 0x3B90));
                        func_000a7658(0);
                        COMBAT_DRAW_PAIR(0xDA380001, PHYSICAL(buffer + 0x3BD0));
                        func_000a7658(1);
                        COMBAT_DRAW_PAIR(0xDA380001, PHYSICAL(buffer + 0x3BD0));
                        func_000a7658(2);
                        COMBAT_DRAW_PAIR(0xDA380001, PHYSICAL(buffer + 0x3BD0));
                        func_000a7658(3);
                    }
                    COMBAT_DRAW_PAIR(0xD7000000, 0x80008000);
                }
                break;
            case 0:
                COMBAT_DRAW_PAIR(0xDA380005, PHYSICAL(buffer + 0x100));
                COMBAT_DRAW_PAIR(0xE3001201, 0x3000);
                COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
                if (PROJECTION_FLAGS & 0xC0) {
                    u16 *mode = (u16 *)(STATE + 0x134);
                    LOAD_MODELVIEW(buffer + 0x3B10);
                    if (!func_000b3448(HALF(0x18C))) {
                        DRAW_COLOR = 5;
                    } else if (*mode == 0) {
                        DRAW_COLOR = 3;
                    } else {
                        DRAW_COLOR = 4;
                    }
                    func_00088024(DRAW_COLOR);
                    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_06005618);
                    if (!func_000b3448(HALF(0x18C))) {
                        DRAW_COLOR = 5;
                    } else if (*mode == 1) {
                        DRAW_COLOR = 3;
                    } else {
                        DRAW_COLOR = 4;
                    }
                    func_00088024(DRAW_COLOR);
                    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_06005738);
                }
                break;
            }
        }
        COMBAT_DRAW_PAIR(0xDA380007, PHYSICAL(buffer));
        COMBAT_DRAW_PAIR(0xDA380005, PHYSICAL(buffer + 0x140));
        for (i = 0; i < 2; i++) {
            if ((*(u16 *)(STATE + (i * 2 + 0x10C4))) == 1) {
                func_000aa0d8(i);
            }
        }
        if (PROJECTION_FLAGS & 0x400) {
            COMBAT_DRAW_PAIR(0xDA380003, PHYSICAL(buffer + 0xC0));
            if (!STATE[0x5E5]) {
                COMBAT_DRAW_PAIR(0xDE000000, (u32)D_060068D8);
            } else {
                COMBAT_DRAW_PAIR(0xDB040004, 5);
                COMBAT_DRAW_PAIR(0xDB04000C, 5);
                COMBAT_DRAW_PAIR(0xDB040014, 0xFFFB);
                COMBAT_DRAW_PAIR(0xDB04001C, 0xFFFB);
                COMBAT_DRAW_PAIR(0xFD180000, WORD(0x64) + 0x5E0);
                COMBAT_DRAW_PAIR(0xF5180000, 0x070D0340);
                COMBAT_DRAW_PAIR(0xE6000000, 0);
                COMBAT_DRAW_PAIR(0xF3000000, 0x070FF100);
                COMBAT_DRAW_PAIR(0xE7000000, 0);
                COMBAT_DRAW_PAIR(0xF5180800, 0x000D0340);
                COMBAT_DRAW_PAIR(0xF2000000, 0x0003C03C);
                COMBAT_DRAW_PAIR(0xF2140140, 0x001C01C0);
                COMBAT_DRAW_PAIR(0xDE000000, (u32)D_06006950);
                COMBAT_DRAW_PAIR(0xDB040004, 2);
                COMBAT_DRAW_PAIR(0xDB04000C, 2);
                COMBAT_DRAW_PAIR(0xDB040014, 0xFFFE);
                COMBAT_DRAW_PAIR(0xDB04001C, 0xFFFE);
            }
        }
        COMBAT_DRAW_PAIR(0xDA380003, PHYSICAL(buffer + 0x40));
        COMBAT_DRAW_PAIR(0xDE000000, (u32)D_801EE868);
        {
            ArmyOrgWindow *active = (ArmyOrgWindow *)func_000b8ec4();
            u32 sync;
            u8 *palette;
            s32 dim = 0;

            if (active) {
                dim = (active->flags >> 4) & 1;
            }
            for (i = 0; i < 10; i++) {
                ArmyOrgWindow *window = &ARMY_ORG_WINDOWS->windows[i];
                sync = 0xE7000000;
                palette = D_06003498;
                if (window->flags) {
                    COMBAT_DRAW_PAIR(sync, 0);
                    if (window->flags & 2) {
                        COMBAT_DRAW_PAIR(0xDE000000, (u32)D_060035E8);
                        if (!(window->flags & 0x10) && (dim & 0xFF)) {
                            COMBAT_DRAW_PAIR(0xFD100000, (u32)palette);
                            COMBAT_DRAW_PAIR(0xE8000000, 0);
                            COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
                            COMBAT_DRAW_PAIR(0xE6000000, 0);
                            COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000);
                            COMBAT_DRAW_PAIR(sync, 0);
                        }
                        COMBAT_DRAW_PAIR(0x01004008, (u32)(buffer + (i * 64 + 0x200)));
                        COMBAT_DRAW_PAIR(0x06000204, 0x406);
                        COMBAT_DRAW_PAIR(sync, 0);
                        func_000ab6d8(window->id, window->field_F0, window->current[0], window->current[1],
                                      window->current[2], window->current[3]);
                    }
                    COMBAT_DRAW_PAIR(sync, 0);
                    if (window->callback) {
                        CombatDrawCommand *clip;
                        u32 right, bottom;
                        draw.edges[0][i] = window->current[0] >= 0 ? window->current[0] + 1 : 0;
                        draw.edges[1][i] = window->current[1] >= 0 ? window->current[1] + 1 : 0;
                        draw.edges[2][i] = window->current[2] >= 0 ? window->current[2] - 1 : 0;
                        draw.edges[3][i] = window->current[3] >= 0 ? window->current[3] - 1 : 0;
                        COMBAT_DRAW_PAIR(sync, 0);
                        clip = g_display_list_cursor++;
                        clip->first = 0xED000000 | COMBAT_DRAW_FIELD((s32)(draw.edges[0][i] * 4.0f), 12, 12) |
                                      COMBAT_DRAW_FIELD((s32)(draw.edges[1][i] * 4.0f), 0, 12);
                        right = draw.edges[2][i] == 320 ? 0x4FC000 : COMBAT_DRAW_FIELD((s32)(draw.edges[2][i] * 4.0f), 12, 12);
                        if (draw.edges[3][i] != 240) {
                            bottom = right | COMBAT_DRAW_FIELD((s32)(draw.edges[3][i] * 4.0f), 0, 12);
                        } else {
                            bottom = right | 0x3BC;
                        }
                        clip->second = bottom;
                        COMBAT_DRAW_PAIR(sync, 0);
                        window->callback((s32)buffer, (s32)window, 0);
                        if (window->pending) {
                            window->pending((s32)buffer, (s32)window, 1);
                        }
                        army_org_panel_reset_scissor();
                    }
                }
                func_000ab330();
            }

            /* Compact the window array after the callbacks have run. */
            index = 0;
            for (i = 0; i < 10; i++) {
                ArmyOrgWindow *window = &ARMY_ORG_WINDOWS->windows[i];
                if (window->flags) {
                    if (i != index) {
                        memcpy(window, &ARMY_ORG_WINDOWS->windows[index], sizeof(*window));
                        memset_00023780(window, sizeof(*window));
                        window->pending = 0;
                        window->callback = 0;
                        window->flags = 0;
                    }
                    index++;
                }
            }
        }
        {
            u8 *state = g_army_org_workspace;
            if (state[0x180] && *(s16 *)(state + 0x120) != 11) {
                u16 phase;
                s32 above, below;
                func_00088024(3);
                COMBAT_DRAW_PAIR(0xDE000000, (u32)D_801EE868);
                func_00087b30(ARMY_ORG_PANEL_ASSETS->palette + 0x5C0, ARMY_ORG_PANEL_ASSETS->image + 0x4A00, 48, 11, 2);
                phase = *(u16 *)(g_army_org_workspace + 0x1AA);
                above = *(s16 *)(state + 0x17E) - 8;
                func_00087200(*(s16 *)(state + 0x17C), above + ((phase >> 3) & 1), 0x85);
                below = *(s16 *)(state + 0x17E) + 8;
                func_00087200(*(s16 *)(state + 0x17C), below + ((phase >> 2) & 1), 0x86);
                func_00087200(*(s16 *)(state + 0x17C) - 8, *(s16 *)(state + 0x17E) + ((phase >> 1) & 1), 0x87);
                func_00087200(*(s16 *)(state + 0x17C) + 8, *(s16 *)(state + 0x17E) + (phase & 1), 0x88);
            }
        }
        if (*(u16 *)(g_army_org_workspace + 0x1BCC)) {
            func_000ada74(buffer, 1);
        }
        if (g_army_org_workspace[0x60D] == 1) {
            func_000ab5ec();
        }
    }
}

static s32 func_000a71c8(f32 x, f32 unused_y) {
    f32 d = (*(f32 *)((u8 *)(g_army_org_workspace) + (0x5F8))) - x - 10.0f;
    return ((180.0f < d) | (d < -160.0f)) ^ 1;
}

static void func_000a723c(void *m, s32 *x, s32 *y) {
    f32 mf[4][4];
    f32 dx;
    f32 dy;
    f32 rx;
    guMtxL2F(mf, m);
    dx = (*(f32 *)((u8 *)(g_army_org_workspace) + (0x5F8))) - mf[3][0];
    if (dx < 0.0f) {
        rx = dx - 0.5f;
    } else {
        rx = dx + 0.5f;
    }
    dy = (*(f32 *)((u8 *)(g_army_org_workspace) + (0x5FC))) - mf[3][1];
    if (dy < 0.0f) {
        dy -= 0.5f;
    } else {
        dy += 0.5f;
    }
    *x = rx + 160.0f - 36.0f;
    *y = dy + 120.0f + 8.0f;
}

static void func_000a7360(u8 c) {
    u8 pic = D_8016DF18(c, c);
    s32 mode;
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE3001201); _g->second = (0); };
    mode = (D_8016DE1C(c, c) == 2) ? 3 : 1;
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xFD100000); _g->second = ((u32)(((ResBA9 *)g_army_org_workspace)->icons + (mode << 12))); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xF5100000); _g->second = (0x7014060); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE6000000); _g->second = (0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xF3000000); _g->second = (0x77FF080); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xF5102000); _g->second = (0x14060); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xF2000000); _g->second = (0xFC07C); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xDE000000); _g->second = ((u32)D_06002470); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE3001001); _g->second = (0x8000); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE3001201); _g->second = (0); };
    if (mode == 3) {
        func_00087dec(((ResBA9 *)g_army_org_workspace)->big + 0x200, ((ResBA9 *)g_army_org_workspace)->big + 0x400 + pic * 0x380, 0x20, 0x1C);
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xDE000000); _g->second = ((u32)D_060025E8); };
    } else {
        u8 *t;
        if (D_8018ECE4[c][0] & 0x80) {
            t = ((ResBA9 *)g_army_org_workspace)->smallAlt;
        } else {
            t = ((ResBA9 *)g_army_org_workspace)->small;
        }
        func_00087dec(t + 0x200, t + 0x400 + pic * 0x180, 0x10, 0x18);
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xDE000000); _g->second = ((u32)D_06002610); };
    }
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (0); };
}

#define ROSTER_HALF(menu, off) (*(u16 *)((menu) + (off)))
#define ALTERNATE(id) (D_8018ECE4[id][0] & 0x80)
#define IMAGES(menu) ((RosterImages *)(menu))

static inline s8 roster_slot_id(const u8 *slot)
{
    return (s8)*slot;
}

static void func_000a7658(u8 slot)
{
    u8 *menu;
    s8 member;
    u8 primary, secondary, class_id;
    u8 icon, empty_hp;
    s32 petrified;
    u8 *texture, *palette;
    u8 *roster, *overlay, *active_menu;

    COMBAT_DRAW_PAIR(0xE3001201, 0x3000);
    COMBAT_DRAW_PAIR(0xE200001C, 0x0F0A7008);
    COMBAT_DRAW_PAIR(0xFC119623, 0xFF2FFFFF);
    COMBAT_DRAW_PAIR(0xFA000000, -1);
    COMBAT_DRAW_PAIR(0xFD100000, (u32)(IMAGES(g_army_org_workspace)->icons + 0x1000));
    menu = g_army_org_workspace;
    COMBAT_DRAW_PAIR(0xF5100000, 0x07014060);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x077FF080);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5102000, 0x14060);
    COMBAT_DRAW_PAIR(0xF2000000, 0xFC07C);
    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_06002470);

    if (menu[0x9A] != 1 ||
        ((slot != ROSTER_HALF(menu, 0x19A) - 9 || !(ROSTER_HALF(menu, 0x12C) & 8)) &&
         (slot != ROSTER_HALF(menu, 0x19C) - 9 || (ROSTER_HALF(menu, 0x12C) & 8)))) {
        member = roster_slot_id(g_army_org_workspace + slot + 0x1A2A);
        if ((u8)member != ARMY_ORG_EMPTY_SLOT) {
            if ((u8)member >= PLAYER_CHARACTER_TABLE_COUNT) {
                secondary = 1;
                primary = 1;
                icon = func_000b86f8((u8)member) - 1;
                empty_hp = 0;
                petrified = D_80191010[(u8)member] & CHARACTER_STATUS_PETRIFIED;
            } else {
                CharacterRecord *record = &g_player_character_records[(u8)member].record;
                primary = record->primary_class_id;
                secondary = record->secondary_class_id;
                icon = func_00043e18(primary, secondary);
                petrified = record->status_flags & CHARACTER_STATUS_PETRIFIED;
                empty_hp = record->hp == 0;
            }
            roster = g_army_org_workspace;
            if (((ArmyOrgWorkspace *)roster)->members[(u8)member].kind == 3) {
                if (empty_hp) {
                    palette = IMAGES(roster)->empty_hp_palettes + 0x400;
                } else if (petrified) {
                    palette = IMAGES(roster)->status_palettes + 0x400;
                } else {
                    palette = IMAGES(roster)->large_portraits + 0x200;
                }
                func_00087dec(palette, IMAGES(g_army_org_workspace)->large_portraits + (icon * 0x380 + 0x400), 32, 28);
                COMBAT_DRAW_PAIR(0xDE000000, (u32)D_060025E8);
            } else {
                class_id = (g_class_records[primary].related_class_id == secondary) ? primary : secondary;
                texture = ALTERNATE(class_id) ? IMAGES(roster)->alternate_portraits : IMAGES(roster)->small_portraits;
                if (empty_hp) {
                    if (ALTERNATE(class_id)) {
                        palette = IMAGES(g_army_org_workspace)->empty_hp_palettes + 0x200;
                    } else {
                        palette = IMAGES(g_army_org_workspace)->empty_hp_palettes;
                    }
                } else if (petrified) {
                    if (ALTERNATE(class_id)) {
                        palette = IMAGES(g_army_org_workspace)->status_palettes + 0x200;
                    } else {
                        palette = IMAGES(g_army_org_workspace)->status_palettes;
                    }
                } else {
                    palette = texture + 0x200;
                }
                func_00087dec(palette, texture + (icon * 0x180 + 0x400), 16, 24);
                COMBAT_DRAW_PAIR(0xDE000000, (u32)D_06002610);
            }
            COMBAT_DRAW_PAIR(0xE7000000, 0);
        }
    }
    overlay = g_army_org_workspace;
    if (overlay[0x9A] == 1 && ROSTER_HALF(overlay, 0x19A) - 9 == slot) {
        member = roster_slot_id(overlay + 0x18B);
        if ((u8)member != ARMY_ORG_EMPTY_SLOT) {
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            COMBAT_DRAW_PAIR(0xFA000000, -128);
            COMBAT_DRAW_PAIR(0xE200001C, 0x504240);
            COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
            if ((u8)member >= PLAYER_CHARACTER_TABLE_COUNT) {
                secondary = 1;
                primary = 1;
                icon = func_000b86f8((u8)member) - 1;
            } else {
                primary = g_player_character_records[(u8)member].record.primary_class_id;
                secondary = g_player_character_records[(u8)member].record.secondary_class_id;
                icon = func_00043e18(primary, secondary);
            }
            active_menu = g_army_org_workspace;
            if (((ArmyOrgWorkspace *)active_menu)->members[(u8)member].kind == 3) {
                u8 *image = IMAGES(active_menu)->large_portraits;
                func_00087dec(image + 0x200, image + (icon * 0x380 + 0x400), 32, 28);
                COMBAT_DRAW_PAIR(0xDE000000, (u32)D_060025E8);
            } else {
                u8 *selected_image;
                class_id = (g_class_records[primary].related_class_id == secondary) ? primary : secondary;
                selected_image = ALTERNATE(class_id) ? IMAGES(active_menu)->alternate_portraits : IMAGES(active_menu)->small_portraits;
                func_00087dec(selected_image + 0x200, selected_image + (icon * 0x180 + 0x400), 16, 24);
                COMBAT_DRAW_PAIR(0xDE000000, (u32)D_06002610);
            }
            COMBAT_DRAW_PAIR(0xE7000000, 0);
        }
    }
}

static inline void load_class_icon(u32 offset)
{
    {
        CombatDrawCommand *command = g_display_list_cursor;
        u32 address;

        command->first = 0xFD100000;
        address = (u32)(IMAGES(g_army_org_workspace)->icons + offset);
        g_display_list_cursor = command + 1;
        command->second = address;
    }
    COMBAT_DRAW_PAIR(0xF5100000, 0x07014060);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x077FF080);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5102000, 0x00014060);
    COMBAT_DRAW_PAIR(0xF2000000, 0x000FC07C);
}

static inline void draw_roster_member(s32 roster_index, u8 member, s32 x, s32 y)
{
    u8 primary, secondary, class_id, empty_hp, icon;
    s32 petrified, icon_bank;
    u8 *roster, *texture, *palette;
    if ((member != 0) & (member < PLAYER_CHARACTER_TABLE_COUNT)) {
        CharacterRecord *record = &g_player_character_records[member].record;
        primary = record->primary_class_id;
        secondary = record->secondary_class_id;
        icon = func_00043e18(primary, secondary);
        petrified = record->status_flags & CHARACTER_STATUS_PETRIFIED;
        empty_hp = record->hp == 0;
    } else {
        primary = 1;
        secondary = 1;
        icon = func_00043e18(1, 1);
        petrified = member ? D_80191010[member] & CHARACTER_STATUS_PETRIFIED : 0;
        empty_hp = 0;
    }
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    roster = g_army_org_workspace;
    if (((ArmyOrgWorkspace *)roster)->members[roster_index].kind == 3) {
        if (empty_hp) {
            palette = IMAGES(roster)->empty_hp_palettes + 0x400;
        } else if (petrified) {
            palette = IMAGES(roster)->status_palettes + 0x400;
        } else {
            palette = IMAGES(roster)->large_portraits + 0x200;
        }

        load_class_icon(0x3000);
        COMBAT_DRAW_PAIR(0xDE000000, (u32)D_06002470);
        func_00087dec(palette, IMAGES(g_army_org_workspace)->large_portraits + (icon * 0x380 + 0x400),
                      32, 28);
        COMBAT_DRAW_PAIR(0xDE000000, (u32)D_060025E8);
    } else {
        s32 primary_id = (u8)primary, secondary_id;
        class_id = secondary;
        secondary_id = (u8)class_id;
        if (g_class_records[primary_id].related_class_id == secondary_id) {
            class_id = primary;
        }
        icon_bank = 0;
        if (member) {
            icon_bank = class_get_leadership(primary_id, secondary_id) == 2 ? 2 : 1;
        }
        texture = ALTERNATE(class_id) ? IMAGES(g_army_org_workspace)->alternate_portraits
                                          : IMAGES(g_army_org_workspace)->small_portraits;
        if (empty_hp) {
            if (ALTERNATE(class_id)) {
                palette = IMAGES(g_army_org_workspace)->empty_hp_palettes + 0x200;
            } else {
                palette = IMAGES(g_army_org_workspace)->empty_hp_palettes;
            }
        } else if (petrified) {
            if (ALTERNATE(class_id)) {
                palette = IMAGES(g_army_org_workspace)->status_palettes + 0x200;
            } else {
                palette = IMAGES(g_army_org_workspace)->status_palettes;
            }
        } else {
            palette = texture + 0x200;
        }

        load_class_icon(icon_bank << 12);
        COMBAT_DRAW_PAIR(0xDE000000, (u32)D_06002470);
        func_00087dec(palette, texture + (icon * 0x180 + 0x400), 16, 24);
        COMBAT_DRAW_PAIR(0xDE000000, (u32)D_06002610);
    }
    roster = g_army_org_workspace;
    if (roster[0x1E2D] && roster[0x14D] == 1 && member == *(s16 *)(roster + 0x18A)) {
        func_000aa2ec(0, x, y);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xE200001C, 0x0F0A7008);
        COMBAT_DRAW_PAIR(0xE3000C00, 0x80000);
    }
}

static void func_000a7d7c(s32 member, s32 x, s32 y)
{
    draw_roster_member(member, (u8)member, x, y);
}
