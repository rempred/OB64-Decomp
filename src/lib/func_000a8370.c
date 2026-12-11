#include "common/types.h"
#include "game/character_record.h"
#include "game/army_org.h"
#include "game/combat_draw_commands.h"
#include "game/army_org_class_panel_draw.h"

extern unsigned char D_801EE7C4[], D_801EE7A0[], D_80191010[];
extern unsigned char D_06001BD8[], D_06001A30[], D_06000000[], D_06000060[], D_06000020[], D_06001890[],
    D_060016F0[], D_06002238[], D_06002050[], D_06001EE8[], D_06001D80[], D_06004FA8[], D_06004EE0[],
    D_06004C98[];
extern unsigned char D_8018ECE4[][6];
extern const unsigned char data_000dc3e8[];
extern const u32 D_801EE638[][15];

typedef struct {
    s16 x, y;
} CellOrigin;
extern CellOrigin D_801EE38C[];
extern unsigned char D_80190F81[];


void func_00088024(u8);
s32 func_000ab040(s32);
u16 func_000b86f8(u8);
int func_00043e18(int, int);
void func_000aa2ec(u8, s32, s32);
#define READ_HALF(base, offset) (*(u16 *)((base) + (offset)))
#define LOAD_FORMATION_PALETTE(palette)                                                                 \
    COMBAT_DRAW_PAIR(0xFD100000, (u32)(palette));                                                       \
    COMBAT_DRAW_PAIR(0xE8000000, 0);                                                                    \
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);                                                           \
    COMBAT_DRAW_PAIR(0xE6000000, 0);                                                                    \
    COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000);                                                           \
    COMBAT_DRAW_PAIR(0xE7000000, 0)

static inline int alternate_image(u8 id)
{
    return D_8018ECE4[id][0] & 0x80;
}
static inline void draw_large_image(void *palette, s32 icon)
{
    s32 offset = icon * 0x380 + 0x400;
    u8 *texture = *(u8 **)(g_army_org_workspace + 0x20);
    func_00087dec(palette, texture + offset, 32, 28);
}
static inline void draw_portrait_list(u8 **entries, s32 slot)
{
    CombatDrawCommand *cursor = g_display_list_cursor;
    u8 *address;
    cursor->first = 0xDE000000;
    address = entries[slot];
    g_display_list_cursor = cursor + 1;
    cursor->second = (u32)address;
}

static inline int member_kind(u8 *base, s32 index)
{
    return ((ArmyOrgWorkspace *)base)->members[index].kind;
}



typedef struct {
    u8 reserved_00[0x18A];
    s16 selected_member;
} OverlaySelectionView;
static inline void wave_local_set_member_color(s32 member,u8 use_color){s32 color;u8 *state;u32 bits;if(!use_color){color=g_army_org_workspace[0x5e4];}else{state=g_army_org_workspace;bits=((ArmyOrgWorkspace*)state)->members[member].flags&0x88;if(bits==0x88){color=5;}else{color=state[0x5e4];}}done:func_00088024(color);}
void func_000a8370(s32 squad_index, s32 x, s32 y)
{
    struct PositionTable {
        s32 index[16];
    } positions;
    s32 cell;
    s32 origin_x;
    s32 origin_y;
    u8 use_member_color;

    s32 overlay_list;

    s32 image_base;
    s32 overlay_image_base;
    s32 image_index;

    u8 zero_hp;
    u8 petrified;
    s32 leader_texture_offset;

    u16 selected_squad;
    u16 overlay_mode;
    u32 layout;
    s32 member;

    u8 portrait_variant;

    u8 color;
    u8 image_class;
    u8 overlay_class;
    u8 primary_class;
    u8 secondary_class;
    u8 overlay_secondary_class;

    void *color_state;

    void *overlay_state;

    void *image_state;
    void *leader_state;

    void *overlay_image_state;
    const CharacterRecord *character_record;

    const ArmyOrgSquad *squad;
    void *cell_state;

    void *selection_state;

    void *initial_state;

    void *large_palette;
    void *small_palette;
    void *overlay_large_palette;
    void *overlay_small_palette;

    CombatDrawCommand *overlay_command;

    origin_y = y;
    origin_x = x;
    positions = *(const struct PositionTable *)(data_000dc3e8 + 0x30);
    initial_state = g_army_org_workspace;
    use_member_color = squad_index != 0x1E;
    squad = &((ArmyOrgWorkspace *)initial_state)->squads[squad_index];
    func_00088024(((u8 *)initial_state)[0x5E4]);

    COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
    COMBAT_DRAW_PAIR(0xE3001201, 0x3000);
    COMBAT_DRAW_PAIR(0xE200001C, 0x0F0A7008);
    COMBAT_DRAW_PAIR(0xFC119623, 0xFF2FFFFF);
    layout = func_000ab040(squad_index);
    switch (layout) {
    case 0:
        if (squad->flags & 0x10) {

            COMBAT_DRAW_PAIR(0xDE000000, (u32)D_06001BD8);
        } else {

            COMBAT_DRAW_PAIR(0xDE000000, (u32)D_06001A30);
        }
    default:
        break;
    case 1:
        if (squad->flags & 0x10) {

            COMBAT_DRAW_PAIR(0xDE000000, (u32)D_06001BD8);
        } else {

            COMBAT_DRAW_PAIR(0xDE000000, (u32)D_06001A30);
        }
        for (cell = 9; cell < 15; ++cell) {
            if ((cell & 1) == 0) {
                LOAD_FORMATION_PALETTE(D_06000000);
            } else if (squad->flags & 0x10) {
                LOAD_FORMATION_PALETTE(D_06000060);
            } else {
                LOAD_FORMATION_PALETTE(D_06000020);
            }
            {
                s32 kind =
                    ((ArmyOrgWorkspace *)g_army_org_workspace)->squads[squad_index].reserved_0E[cell];
                switch (kind) {
                case 1:
                case 2:
                case 3:
                    COMBAT_DRAW_PAIR(0xDE000000, D_801EE638[positions.index[kind]][cell]);
                    break;
                }
            }
        }
        break;
    case 2:
        if (squad->flags & 0x10) {

            COMBAT_DRAW_PAIR(0xDE000000, (u32)D_06001890);
        } else {

            COMBAT_DRAW_PAIR(0xDE000000, (u32)D_060016F0);
        }
        for (cell = 0; cell < 3; ++cell) {
            if ((cell & 1) == 0) {
                LOAD_FORMATION_PALETTE(D_06000000);
            } else if (squad->flags & 0x10) {
                LOAD_FORMATION_PALETTE(D_06000060);
            } else {
                LOAD_FORMATION_PALETTE(D_06000020);
            }
            {
                s32 kind =
                    ((ArmyOrgWorkspace *)g_army_org_workspace)->squads[squad_index].reserved_0E[cell];
                switch (kind) {
                case 3:
                case 7:
                case 11:
                case 15:
                    COMBAT_DRAW_PAIR(0xDE000000, D_801EE638[positions.index[kind]][cell]);
                    break;
                }
            }
        }
        for (cell = 0xC; cell < 15; ++cell) {
            if ((cell & 1) == 0) {
                LOAD_FORMATION_PALETTE(D_06000000);
            } else if (squad->flags & 0x10) {
                LOAD_FORMATION_PALETTE(D_06000060);
            } else {
                LOAD_FORMATION_PALETTE(D_06000020);
            }
            {
                s32 kind =
                    ((ArmyOrgWorkspace *)g_army_org_workspace)->squads[squad_index].reserved_0E[cell];
                switch (kind) {
                case 1:
                case 2:
                case 3:
                    COMBAT_DRAW_PAIR(0xDE000000, D_801EE638[positions.index[kind]][cell]);
                    break;
                }
            }
        }
        break;
    case 3:
        if (squad->flags & 0x10) {

            COMBAT_DRAW_PAIR(0xDE000000, (u32)D_06002238);
        } else {

            COMBAT_DRAW_PAIR(0xDE000000, (u32)D_06002050);
        }
        for (cell = 3; cell < 6; ++cell) {
            if ((cell & 1) == 0) {
                LOAD_FORMATION_PALETTE(D_06000000);
            } else if (squad->flags & 0x10) {
                LOAD_FORMATION_PALETTE(D_06000060);
            } else {
                LOAD_FORMATION_PALETTE(D_06000020);
            }
            {
                s32 kind =
                    ((ArmyOrgWorkspace *)g_army_org_workspace)->squads[squad_index].reserved_0E[cell];
                switch (kind) {
                case 3:
                case 7:
                case 11:
                case 15:
                    COMBAT_DRAW_PAIR(0xDE000000, D_801EE638[positions.index[kind]][cell]);
                    break;
                }
            }
        }
        for (cell = 9; cell < 12; ++cell) {
            if ((cell & 1) == 0) {
                LOAD_FORMATION_PALETTE(D_06000000);
            } else if (squad->flags & 0x10) {
                LOAD_FORMATION_PALETTE(D_06000060);
            } else {
                LOAD_FORMATION_PALETTE(D_06000020);
            }
            {
                s32 kind =
                    ((ArmyOrgWorkspace *)g_army_org_workspace)->squads[squad_index].reserved_0E[cell];
                switch (kind) {
                case 1:
                case 2:
                case 3:
                    COMBAT_DRAW_PAIR(0xDE000000, D_801EE638[positions.index[kind]][cell]);
                    break;
                }
            }
        }
        break;
    case 4:
        if (squad->flags & 0x10) {

            COMBAT_DRAW_PAIR(0xDE000000, (u32)D_06001EE8);
        } else {

            COMBAT_DRAW_PAIR(0xDE000000, (u32)D_06001D80);
        }
        for (cell = 0; cell < 6; ++cell) {
            if ((cell & 1) == 0) {
                LOAD_FORMATION_PALETTE(D_06000000);
            } else if (squad->flags & 0x10) {
                LOAD_FORMATION_PALETTE(D_06000060);
            } else {
                LOAD_FORMATION_PALETTE(D_06000020);
            }
            {
                s32 kind =
                    ((ArmyOrgWorkspace *)g_army_org_workspace)->squads[squad_index].reserved_0E[cell];
                switch (kind) {
                case 3:
                case 7:
                case 11:
                case 15:
                    COMBAT_DRAW_PAIR(0xDE000000, D_801EE638[positions.index[kind]][cell]);
                    break;
                }
            }
        }
        for (cell = 9; cell < 16; ++cell) {
            if ((cell & 1) == 0) {
                LOAD_FORMATION_PALETTE(D_06000000);
            } else if (squad->flags & 0x10) {
                LOAD_FORMATION_PALETTE(D_06000060);
            } else {
                LOAD_FORMATION_PALETTE(D_06000020);
            }
            {
                s32 kind =
                    ((ArmyOrgWorkspace *)g_army_org_workspace)->squads[squad_index].reserved_0E[cell];
                switch (kind) {
                case 1:
                case 2:
                case 3:
                    COMBAT_DRAW_PAIR(0xDE000000, D_801EE638[positions.index[kind]][cell]);
                    break;
                }
            }
        }
        break;
    }

    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE3001001, 0);
    COMBAT_DRAW_PAIR(0xE3001201, 0x3000);
    for (cell = 0; cell < 9; cell++) {

        cell_state = g_army_org_workspace;
        COMBAT_DRAW_PAIR(0xE3001201, 0);
        COMBAT_DRAW_PAIR(0xE200001C, 0x0F0A7008);
        COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
        petrified = 0;
        member = ((ArmyOrgWorkspace *)cell_state)->squads[squad_index].members[cell];
        zero_hp = 0;
        if (member != 0xFF) {
            {
                {
                    if (((u8 *)cell_state)[0x9C] == 1)
                        goto check_alternate;
                    if (READ_HALF((u8 *)cell_state, 0x130) & 0x800) {
                        if (squad_index != READ_HALF((u8 *)cell_state, 0x18C))
                            goto check_alternate;
                        if (((u8 *)cell_state)[0x9A] != 1)
                            goto check_alternate;
                    } else {
                        if (READ_HALF((u8 *)cell_state, 0xA4) & 2)
                            goto check_alternate;
                        if (squad_index != 30 && squad_index != READ_HALF((u8 *)cell_state, 0x18C))
                            goto check_alternate;
                        if (((u8 *)cell_state)[0x9A] != 1)
                            goto check_alternate;
                    }
                    if (cell != READ_HALF((u8 *)cell_state, 0x19A))
                        goto check_alternate;
                    if ((READ_HALF((u8 *)cell_state, 0x12C) & 8))
                        goto overlay;
                }
            check_alternate:;
                {
                    u8 *menu = g_army_org_workspace;
                    if (READ_HALF(menu, 0x182) != 1)
                        goto draw_portrait;
                    if (READ_HALF(menu, 0x130) & 0x800) {
                        if (squad_index != READ_HALF(menu, 0x190))
                            goto draw_portrait;
                        if (menu[0x9A] != 1)
                            goto draw_portrait;
                    } else {
                        if (squad_index != 30 && squad_index != READ_HALF(menu, 0x18C))
                            goto draw_portrait;
                        if (menu[0x9A] != 1)
                            goto draw_portrait;
                    }
                    if (cell != READ_HALF(menu, 0x19C))
                        goto draw_portrait;
                    if (!(READ_HALF(menu, 0x12C) & 8))
                        goto overlay;
                }
            draw_portrait:;
                {
                    {
                        if ((member != 0xFF) & (member >= 100)) {
                            image_index = (u16)func_000b86f8((u8)member) - 1;
                            if (image_index < 0)
                                image_index = 0;
                            secondary_class = 1;
                            primary_class = 1;
                            zero_hp = 0;
                            petrified = D_80191010[member] & 4;
                        } else {
                            character_record = &g_player_character_records[member].record;
                            primary_class = character_record->primary_class_id;
                            secondary_class = character_record->secondary_class_id;
                            image_index = func_00043e18((s32)primary_class, (s32)secondary_class) & 0xFF;
                            petrified = character_record->status_flags & CHARACTER_STATUS_PETRIFIED;
                            zero_hp = character_record->hp == 0;
                        }
                        if (member != 0xFF) {
                            wave_local_set_member_color(member,use_member_color);
image_state = g_army_org_workspace;
                            if (member_kind(image_state, member) == 3) {
                                if ((u8)zero_hp) {
                                    large_palette = (*(void **)((s8 *)(image_state) + (0x4C))) + 0x400;
                                } else if (petrified != 0) {
                                    large_palette = (*(void **)((s8 *)(image_state) + (0x48))) + 0x400;
                                } else {
                                    large_palette = (void *)((*(s32 *)((s8 *)(image_state) + (0x20))) + 0x200);
                                }
                                draw_large_image(large_palette, image_index);

                                draw_portrait_list((u8 **)D_801EE7C4, cell);
                            } else {
                                {
                                    s32 related;
                                    related = (int)g_class_records[primary_class].related_class_id -
                                              (int)secondary_class;
                                    image_class = secondary_class;
                                    if (related == 0)
                                        image_class = primary_class;
                                }
                                if (alternate_image(image_class)) {
                                    image_base = (*(s32 *)((s8 *)(image_state) + (0x28)));
                                } else {
                                    image_base = (*(s32 *)((s8 *)(image_state) + (0x24)));
                                }

                                if ((u8)zero_hp) {
                                    if (alternate_image(image_class)) {
                                        small_palette =
                                            (*(void **)((s8 *)(g_army_org_workspace) + (0x4C))) + 0x200;
                                        goto block_161;
                                    }
                                    small_palette = (*(void **)((s8 *)(g_army_org_workspace) + (0x4C)));

                                } else if (petrified != 0) {
                                    if (alternate_image(image_class)) {
                                        small_palette =
                                            (*(void **)((s8 *)(g_army_org_workspace) + (0x48))) + 0x200;
                                        goto block_161;
                                    }
                                    small_palette = (*(void **)((s8 *)(g_army_org_workspace) + (0x48)));

                                } else {
                                    small_palette = (void *)(image_base + 0x200);
                                block_161:
                                }
                                func_00087dec(small_palette,
                                              (u8 *)image_base + (image_index * 0x180 + 0x400), 16, 24);

                                draw_portrait_list((u8 **)D_801EE7A0, cell);
                                COMBAT_DRAW_PAIR(0xE7000000, 0);
                            }
                            leader_state = g_army_org_workspace;
                            if (((ArmyOrgWorkspace *)leader_state)->squads[squad_index].leader == cell) {
                                {
                                    u8 *menu;
                                    s32 is_current, enabled;
                                    s32 flags;
                                    s32 pending;
                                    u16 chosen;
                                    CombatDrawCommand *commands = g_display_list_cursor;
                                    CombatDrawCommand *entry0, *entry1;
                                    ((u32 *)commands)[1] = 0;
                                    entry0 = g_display_list_cursor;
                                    ((u32 *)commands)[0] = 0xE3001201;
                                    ((u32 *)commands)[2] = 0xDE000000;
                                    g_display_list_cursor = entry0 + 1;
                                    ((u32 *)commands)[3] = (u32)D_06004FA8;
                                    entry1 = g_display_list_cursor;
                                    g_display_list_cursor = entry1 + 1;
                                    flags = ((u16 *)leader_state)[0x98];
                                    if ((flags & 0x800) && (u32)(squad_index - 30) < 2) {
                                        chosen = squad_index == 30 ? ((u8 *)leader_state)[0x193]
                                                                   : ((u8 *)leader_state)[0x195];
                                        {
                                            s32 selected_index = (u8)chosen;
                                            s32 legion;
                                            ArmyOrgWorkspace *table;
                                            leader_state = g_army_org_workspace;
                                            table = (ArmyOrgWorkspace *)leader_state;
                                            legion = table->squads[selected_index].legion;
                                            leader_texture_offset = 0;
                                            if (legion != 255) {
                                                leader_texture_offset =
                                                    -(table->legions[legion].squads[0] ==
                                                      selected_index) &
                                                    0x50;
                                            }
                                        }
                                    } else {
                                        menu = g_army_org_workspace;
                                        enabled = (READ_HALF(menu, 0x130) >> 4) & 1;
                                        is_current = (squad_index == 30);
                                        pending = enabled & is_current;
                                        if (pending) {
                                            chosen = *(s32 *)(menu + 0x1bd4) == 32 ? menu[0x193]
                                                                                   : menu[0x18d];
                                            {
                                                s32 selected_index = (u8)chosen;
                                                s32 legion;
                                                ArmyOrgWorkspace *table;
                                                leader_state = g_army_org_workspace;
                                                table = (ArmyOrgWorkspace *)leader_state;
                                                legion = table->squads[selected_index].legion;
                                                leader_texture_offset = 0;
                                                if (legion != 255) {
                                                    leader_texture_offset =
                                                        -(table->legions[legion].squads[0] ==
                                                          selected_index) &
                                                        0x50;
                                                }
                                            }
                                        } else {
                                            s32 local_index = squad_index;
                                            ArmyOrgWorkspace *table = (ArmyOrgWorkspace *)menu;
                                            s32 legion = table->squads[local_index].legion;
                                            leader_texture_offset = 0;
                                            if (legion != 255) {
                                                leader_texture_offset =
                                                    -(table->legions[legion].squads[0] == local_index) &
                                                    0x50;
                                            }
                                        }
                                    }
                                }

                                COMBAT_DRAW_PAIR(0xFD500000,
                                                 (s32)(leader_texture_offset + (u32)D_06004EE0));
                                COMBAT_DRAW_PAIR(0xF5500000, 0x07000000);
                                COMBAT_DRAW_PAIR(0xE6000000, 0);
                                COMBAT_DRAW_PAIR(0xF3000000, 0x07027800);
                                COMBAT_DRAW_PAIR(0xE7000000, 0);
                                COMBAT_DRAW_PAIR(0xF5400200, 0);
                                COMBAT_DRAW_PAIR(0xF2000000, 0x3C024);
                                COMBAT_DRAW_PAIR(0x01004008, (s32)((cell << 6) + (u32)D_06004C98));
                                COMBAT_DRAW_PAIR(0x06000204, 0x406);
                                COMBAT_DRAW_PAIR(0xE7000000, 0);
                            }
                            selection_state = g_army_org_workspace;
                            if ((((u8 *)selection_state)[0x1E2D] != 0) &&
                                (((u8 *)selection_state)[0x14D] == 1) &&
                                (member == (*(s16 *)((s8 *)(selection_state) + (0x18A))))) {
                                {
                                    CellOrigin *position = (CellOrigin *)((u32)D_801EE38C + cell * 4);
                                    func_000aa2ec(0, origin_x + position->x + 12,
                                                  origin_y + position->y - 32);
                                }

                                COMBAT_DRAW_PAIR(0xE7000000, 0);
                                COMBAT_DRAW_PAIR(0xE200001C, 0x0F0A7008);
                                COMBAT_DRAW_PAIR(0xE3000C00, 0x80000);
                            }
                        }
                    }
                }
            }
        }
    overlay:;
        overlay_state = g_army_org_workspace;
        selected_squad = (*(u16 *)((s8 *)(overlay_state) + (0x18C)));
        member = (*(s16 *)((s8 *)(overlay_state) + (0x18A)));
        if ((((squad_index == selected_squad) | (squad_index == 0x1E)) != 0) &&
            (((u8 *)overlay_state)[0x9A] == 1) &&
            (cell == (*(u16 *)((s8 *)(overlay_state) + (0x19A)))) &&
            (((u8 *)overlay_state)[0x9C] == 0)) {
            overlay_mode = (*(u16 *)((s8 *)(overlay_state) + (0x182)));
            if (((overlay_mode != 0) & (overlay_mode != 6)) &&
                (!((*(u16 *)((s8 *)(overlay_state) + (0x130))) & 0x800) ||
                 (squad_index == selected_squad))) {
                if (member == 0) {
                    portrait_variant = *(u8 *)((u32)D_80190F81);
                    if (portrait_variant == 0) {
                        image_index = 0;
                    } else {
                        image_index = 2;
                        if (portrait_variant < 3U) {
                            image_index = portrait_variant - 1;
                        }
                    }
                    overlay_secondary_class = 1;
                    primary_class = 1;
                } else if (member >= 0x64) {
                    overlay_secondary_class = 1;
                    primary_class = 1;
                    image_index = (func_000b86f8(member & 0xFF) & 0xFFFF) - 1;
                    zero_hp = 0;
                    petrified = (*(u8 *)((s8 *)((member + 0x80190000)) + (0x1010))) & 4;
                } else {
                    character_record = &g_player_character_records[member].record;
                    primary_class = character_record->primary_class_id;
                    overlay_secondary_class = character_record->secondary_class_id;
                    image_index = func_00043e18((s32)primary_class, (s32)overlay_secondary_class) & 0xFF;
                    petrified = character_record->status_flags & CHARACTER_STATUS_PETRIFIED;
                    zero_hp = character_record->hp == 0;
                }
                if (member != 255) {
                    {
                        COMBAT_DRAW_PAIR(0xE7000000, 0);
                        COMBAT_DRAW_PAIR(0xFA000000, 0xFFFFFF80);
                        COMBAT_DRAW_PAIR(0xE200001C, 0x00504240);
                        COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
                        overlay_image_state = g_army_org_workspace;
                        if (member_kind(overlay_image_state,
                                        ((OverlaySelectionView *)overlay_image_state)->selected_member) == 3) {
                            if ((u8)zero_hp) {
                                overlay_large_palette =
                                    (*(void **)((s8 *)(overlay_image_state) + (0x4C))) + 0x400;
                            } else if (petrified != 0) {
                                overlay_large_palette =
                                    (*(void **)((s8 *)(overlay_image_state) + (0x48))) + 0x400;
                            } else {
                                overlay_large_palette =
                                    (void *)((*(s32 *)((s8 *)(overlay_image_state) + (0x20))) + 0x200);
                            }
                            draw_large_image(overlay_large_palette, image_index);
                            overlay_command = g_display_list_cursor;
                            overlay_command->first = 0xDE000000;
                            overlay_list = (u32)((const u8 **)D_801EE7C4)[cell];
                        } else {
                            {
                                s32 related;
                                related = (int)g_class_records[primary_class].related_class_id -
                                          (int)overlay_secondary_class;
                                overlay_class = overlay_secondary_class;
                                if (related == 0)
                                    overlay_class = primary_class;
                            }
                            if (alternate_image(overlay_class)) {
                                overlay_image_base = (*(s32 *)((s8 *)(overlay_image_state) + (0x28)));
                            } else {
                                overlay_image_base = (*(s32 *)((s8 *)(overlay_image_state) + (0x24)));
                            }

                            if ((u8)zero_hp) {
                                if (alternate_image(overlay_class)) {
                                    overlay_small_palette =
                                        (*(void **)((s8 *)(g_army_org_workspace) + (0x4C))) + 0x200;
                                    goto block_223;
                                }
                                overlay_small_palette =
                                    (*(void **)((s8 *)(g_army_org_workspace) + (0x4C)));

                            } else if (petrified != 0) {
                                if (alternate_image(overlay_class)) {
                                    overlay_small_palette =
                                        (*(void **)((s8 *)(g_army_org_workspace) + (0x48))) + 0x200;
                                    goto block_223;
                                }
                                overlay_small_palette =
                                    (*(void **)((s8 *)(g_army_org_workspace) + (0x48)));

                            } else {
                                overlay_small_palette = (void *)(overlay_image_base + 0x200);
                            block_223:
                            }
                            func_00087dec(overlay_small_palette,
                                          (u8 *)overlay_image_base + (image_index * 0x180 + 0x400), 16,
                                          24);
                            overlay_command = g_display_list_cursor;
                            overlay_command->first = 0xDE000000;
                            overlay_list = (u32)((const u8 **)D_801EE7A0)[cell];
                        }
                        g_display_list_cursor = overlay_command + 1;
                        overlay_command->second = overlay_list;
                    }
                }
            }
        }
    }
}
