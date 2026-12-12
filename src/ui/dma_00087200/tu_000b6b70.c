#include "game/army_org.h"
#include "game/army_org_window_calls.h"
#include "common/bcopy.h"
#include "game/character_equipment_preview.h"

/* Use CharacterRecord56 for the player table and the scenario view for the soldier pool. */
#define g_player_character_records scenario_player_records_view
#include "game/scenario_item_views.h"
#undef g_player_character_records

extern u16 g_player_soldier_hp_table[];
extern u8 D_80191010[];
extern u8 D_80190F81;
extern u16 g_func_001957D0_normal_slots[];
extern u8 D_801936E0;

void D_801CC7D4(s32 a);
void *func_000016C4(void *ptr);
u8 *D_801CC410(s32 id);
s32 D_801CC3B8(s32 id);
void D_801C0798(s32 a, s32 b);
void D_801A7940(s32 unused, s32 window_address, u8 page);
void D_801A87F8(s32 unused, s32 window_address, u8 page);
u16 func_000bc464(u16 k);
u16 func_000bacec(void);
s32 army_org_find_squad_legion(s32 squad);
s32 inventory_find_item_index(s32 item);
void army_org_compact_squad_order(void);
void army_org_compact_legion_order(void);
void func_000badd4(void);
s32 func_000bd26c(s32 legion);
extern s32 army_org_get_squad_movement_type(s32);
void army_org_update_squad_item_capacity(s32 squad);
u16 func_000baad4(void);
void func_000b3210(s32 squad);
s32 func_000bd318(s32 legion);
void bzero(void *p, s32 n);
void D_801CC684(u8 *w, void (*f)(s32, s32, u8), s32 a, s32 b, s32 c, s32 d);
void D_801B6394(s32, s32, u8);
void D_801B3B00(s32 unused, s32 window_address, u8 page);
void func_000b4700(s16 *a, s16 *b, s16 *c, s16 *d);
void D_801B4AF4(s32, s32, u8);
void D_801B577C(s32 unused, s32 window_address, u8 page);
void func_000b47d8(s16 *a, s16 *b, s16 *c, s16 *d);
void D_801CC6D4(u8 *w, void (*f)(s32, s32, u8), void (*g)(s32, s32, u8), s32 a, s32 b, s32 c, s32 d);
void D_801B7F50(s32, s32, u8);
void D_801B74CC(s32, s32, u8);
void D_801CC72C(u8 *w, void (*f)(s32, s32, u8), void (*g)(s32, s32, u8), s32 a, s32 b, s32 c, s32 d);
void D_801CC5B4(u8 *w, s32 a, s32 b, s32 c, s32 d);
void D_801CC784(u8 *w, s32 a, s32 b, s32 c, s32 d);
int D_8016FEF4(signed short);
void D_801B10FC(s32 unused, s32 window_address, u8 page);
void D_801B1624(s32 unused, s32 window_address, u8 page);
void D_801B18FC(s32 unused, s32 window_address, u8 page);
u8 func_000bbad0(void);
void D_801B1FE0(s32 unused, s32 window_address, u8 page);

void func_000b7164(u16 r);
static void func_000b77f0(u16 id);
static u8 func_000b8600(void);
static u8 func_000b8634(void);
static u8 func_000b86c4(void);
u16 func_000b86f8(u8 member);

void func_000b6b70(void) {
    D_801CC7D4(0x400);
    D_801CC7D4(3);
    D_801CC7D4(5);
    g_army_org_workspace[0xA1] = 0;
}

static inline void open_desc_window(s32 a) {
    u8 *w = D_801CC410(5);
    u8 *x = w;
    if (w == ((void *)0)) {
        (*(s32 *)((u8 *)(g_army_org_workspace) + (0x10D0))) = func_000b93d4(5, 10, D_801A43F4, 0x9C, 0xD6, 0xA4, 0xDE, 0x18, 0xB6, 0x128, 0xDE);
    } else {
        func_000016C4((*(void * *)((u8 *)(x) + (0xF4))));
    }
    D_801C0798((s16)D_801CC3B8(5), a);
}

void func_000b6ba8(void) {
    u16 k = *(u16 *)&ARMY_ORG_WORKSPACE->list_entries[*(s16 *)(g_army_org_workspace + 0x1BDA)];
    s32 msg;
    u8 *w;
    g_army_org_workspace[0xA1] = 1;
    if ((g_army_org_workspace + g_army_org_workspace[0x9D])[0x1E00] >= 7) {
        msg = g_item_inventory[k].field00 | 0x1B0000;
    } else {
        msg = g_equipment_inventory[k].equipment_id | 0x130000;
    }
    w = g_army_org_workspace + ((s16)func_000b93d4(0x400, 10, D_801A87F8, 0x18, 0x16, 0x20, 0x1E, 0x18, 0x16,
                                               0xB2, 0xB0) * 0x108 + 0x650);
    w[0xE6] |= 4;
    func_000b93d4(3, 10, D_801A7940, 0x120, 0x18, 0x128, 0x20, 0xBC, 0x18, 0x128, 0xAE);
    open_desc_window(msg);
}

void func_000b6d88(void) {
    s32 i;
    g_army_org_workspace[0x9D] = 0;
    g_army_org_workspace[0x1DFF] = 0;
    for (i = 0; i < 8; i++) {
        (g_army_org_workspace + i)[0x1E00] = 0;
        (g_army_org_workspace + i)[0x1DF6] = 0;
        (g_army_org_workspace + i)[0x1DEE] = 0;
        if (func_000bc464(i)) {
            u8 *st = g_army_org_workspace;
            u8 n = st[0x1DFF];
            st[0x1DFF] = n + 1;
            st[n + 0x1E00] = i + 1;
        }
    }
    g_army_org_workspace[0x1DFE] = 3;
    g_army_org_workspace[0x9B] = 0;
    g_army_org_workspace[0x9A] = 0;
    ARMY_ORG_WORKSPACE->field_1DED = func_000bc464((g_army_org_workspace + g_army_org_workspace[0x9D])[0x1E00] - 1);
    (*(s16 *)((u8 *)(g_army_org_workspace) + (0x1BDA))) = 0;
    (*(s16 *)((u8 *)(g_army_org_workspace) + (0x1BDC))) = 0;
    (*(s16 *)((u8 *)(g_army_org_workspace) + (0x1BDE))) = 8;
    (*(s16 *)((u8 *)(g_army_org_workspace) + (0x1BE0))) = ARMY_ORG_WORKSPACE->field_1DED - 1;
    func_000b6ba8();
}

void func_000b6eac(u8 *sq) {
    ArmyOrgLegion *legion = (ArmyOrgLegion *)sq;
    ArmyOrgSquad *m;
    u8 *p;
    s32 i;
    s32 j;
    s32 n;
    u8 c;
    n = 1;
    m = &ARMY_ORG_WORKSPACE->squads[legion->squads[0]];
    for (i = 0; i < 9; i++) {
        c = m->members[i];
        n += (c != 0xFF) & (c >= 100);
        if (c != 0xFF) {
            p = g_army_org_workspace + (c * sizeof(ArmyOrgMember) + ARMY_ORG_OFFSETOF(ArmyOrgWorkspace, members));
            *p &= 0xDF;
        }
    }
    legion->capacity = n;
    for (j = 4; n < legion->count && j != 0; j--) {
        c = legion->squads[j];
        if (c != 0xFF) {
            m = &ARMY_ORG_WORKSPACE->squads[c];
            if (m->flags & 8) {
                ARMY_ORG_WORKSPACE->independent_squads++;
            }
            m->flags = 0;
            m->legion = 0xFF;
            legion->squads[j] = 0xFF;
            legion->count--;
        }
    }
    func_000bacec();
}

void func_000b6fe8(u16 squad_index)
{
    ArmyOrgSquad *squad = &ARMY_ORG_WORKSPACE->squads[squad_index];
    s32 slot;

    if (squad->flags & ARMY_ORG_FLAG_ASSIGNED) {
        u8 legion = army_org_find_squad_legion((u8)squad_index);
        if (ARMY_ORG_WORKSPACE->legions[legion].squads[0] == squad_index) {
            func_000b7164(legion);
        }
    }
    for (slot = 0; slot < ARMY_ORG_SQUAD_FORMATION_SLOTS; slot++) {
        if (squad->members[slot] != ARMY_ORG_EMPTY_SLOT) {
            func_000b77f0(squad->members[slot]);
            squad->members[slot] = ARMY_ORG_EMPTY_SLOT;
        }
    }
    for (slot = 0; slot < ARMY_ORG_SQUAD_ITEM_SLOTS; slot++) {
        if (squad->items[slot]) {
            u16 inventory_index = inventory_find_item_index(squad->items[slot]);
            g_item_inventory[inventory_index].field02--;
            squad->items[slot] = 0;
        }
    }
    squad->leader = ARMY_ORG_EMPTY_SLOT;
    squad->number = 0;
    squad->flags = 0;
    if (squad_index != ARMY_ORG_PLAYER_SQUAD_LIMIT) {
        ARMY_ORG_WORKSPACE->independent_squads--;
        ARMY_ORG_WORKSPACE->squad_count--;
    }
    army_org_compact_squad_order();
    func_000bacec();
}

void func_000b7164(u16 r) {
    ArmyOrgLegion *row = &ARMY_ORG_WORKSPACE->legions[r];
    s32 c;
    s32 k;
    u8 u;
    u8 m;
    ArmyOrgSquad *rec;
    s32 o;
    for (c = 0; c < 5; c++) {
        u = row->squads[c];
        if (u == 0xFF) {
            continue;
        }
        rec = &ARMY_ORG_WORKSPACE->squads[u];
        rec->flags = 0;
        rec->legion = 0xFF;
        row->squads[c] = 0xFF;
        ARMY_ORG_WORKSPACE->independent_squads++;
        for (k = 0; k < 9; k++) {
            m = rec->members[k];
            if (m != 0xFF) {
                o = m * sizeof(ArmyOrgMember);
                ((ArmyOrgWorkspace *)(g_army_org_workspace + o))->members[0].flags &= ~0x20;
            }
        }
    }
    row->count = 0;
    row->number = 0;
    row->flags = 0;
    ARMY_ORG_WORKSPACE->legion_count--;
    army_org_compact_legion_order();
    func_000badd4();
}

static inline void ClearMemberFlag20(u8 u) {
    s32 k;
    for (k = 0; k < 9; k++) {
        s32 o;
        u8 m;
        o = u * sizeof(ArmyOrgSquad);
        m = ((ArmyOrgWorkspace *)(g_army_org_workspace + o + k))->squads[0].members[0];
        if (m != 0xFF) {
            o = m * sizeof(ArmyOrgMember);
            ((ArmyOrgWorkspace *)(g_army_org_workspace + o))->members[0].flags &= ~0x20;
        }
    }
}

void func_000b726c(u16 r, u16 c) {
    ArmyOrgLegion *row = &ARMY_ORG_WORKSPACE->legions[r];
    ArmyOrgLegion *cell = (ArmyOrgLegion *)((u8 *)row + c);
    u8 u = cell->squads[0];
    s32 off;
    u8 t;
    if (u == 0xFF) {
        return;
    }
    off = u * sizeof(ArmyOrgSquad);
    ((ArmyOrgWorkspace *)(g_army_org_workspace + off))->squads[0].flags = 0;
    ((ArmyOrgWorkspace *)(g_army_org_workspace + off))->squads[0].legion = 0xFF;
    cell->squads[0] = 0xFF;
    ARMY_ORG_WORKSPACE->independent_squads++;
    if ((u16)(c - 1) < 2) {
        t = cell->squads[2];
        cell->squads[2] = 0xFF;
        cell->squads[0] = t;
    }
    row->count--;
    ClearMemberFlag20(u);
}

void func_000b7360(void) {
    s32 i;
    s32 k;
    ArmyOrgLegion *row;
    ArmyOrgSquad *rec;
    u8 u;
    for (i = 0; i < 10; i++) {
        row = &ARMY_ORG_WORKSPACE->legions[i];
        if (row->count == 0) {
            continue;
        }
        for (k = 0; k < 5; k++) {
            u = row->squads[k];
            if (u == 0xFF) {
                continue;
            }
            rec = &ARMY_ORG_WORKSPACE->squads[u];
            if (!(rec->flags & 8)) {
                ARMY_ORG_WORKSPACE->independent_squads--;
                rec->flags |= 8;
            }
        }
        row->field_0A = func_000bd26c((u16)i);
    }
    army_org_compact_squad_order();
    army_org_compact_legion_order();
    func_000badd4();
    func_000bacec();
}

void func_000b745c(void) {
    ArmyOrgLegion *b = &ARMY_ORG_WORKSPACE->legions[10];
    s32 i;
    u8 s;
    for (i = 0; i < 5; i++) {
        s = b->squads[i];
        if (s != 0xFF) {
            ArmyOrgSquad *q = &ARMY_ORG_WORKSPACE->squads[s];
            q->flags &= 0xFD;
        }
    }
}

void func_000b74c4(void) {
    ArmyOrgSquad *slots = &ARMY_ORG_WORKSPACE->squads[30];
    s32 i;
    u8 u;
    u8 *p;
    for (i = 0; i < 9; i++) {
        u = slots->members[i];
        if (u == 0xFF) {
            continue;
        }
        p = g_army_org_workspace + (u * sizeof(ArmyOrgMember) + ARMY_ORG_OFFSETOF(ArmyOrgWorkspace, members));
        if (u < 100) {
            if (*p & 2) {
                *p &= ~2;
            }
        } else {
            if (*p & 2) {
                *p &= ~0x42;
            }
            ((u8 *)g_player_soldier_hp_table)[0xC5] += func_000b86f8(u);
            g_player_soldier_hp_table[u] = 0;
            D_80191010[u] = 0;
        }
    }
}

void army_org_commit_squad(s32 selected)
{
    int squad;
    int slot;
    if (selected >= 0x80) return;
    if (selected == 30) {
        ArmyOrgSquad *draft;
        int item;
        squad = func_000b8600();
        draft = &ARMY_ORG_WORKSPACE->squads[30];
        draft->number = func_000b8634();
        draft->legion = 0xFF;
        draft->item_count = 0;
        draft->source = 0xFF;
        draft->field_1F = 0;
        draft->field_1E = 0;
        draft->flags = 0;
        draft->field_1D = army_org_get_squad_movement_type(30);
        for (item = 9; item >= 0; item--) {
            draft->items[item] = 0;
        }
        bcopy((u8 *)&ARMY_ORG_WORKSPACE->squads[30], (u8 *)&ARMY_ORG_WORKSPACE->squads[(u16)squad], sizeof(ArmyOrgSquad));
        ARMY_ORG_WORKSPACE->independent_squads++;
        ARMY_ORG_WORKSPACE->squad_count++;
    } else {
        squad = selected;
    }
    for (slot = 0; slot < 9; slot++) {
        u8 member = ARMY_ORG_WORKSPACE->squads[(u16)squad].members[slot];
        u8 *flags = &ARMY_ORG_WORKSPACE->members[member].flags;
        if (member != 0xFF && !(*flags & 8)) {
            *flags &= 0x7F;
            if (*flags & 0x40) {
                *flags |= 0x48;
            } else {
                *flags |= 8;
                ARMY_ORG_WORKSPACE->free_members--;
            }
            if (ARMY_ORG_WORKSPACE->squads[(u16)squad].legion != 0xFF) {
                *flags |= 0x20;
            }
        }
    }
    if (selected != 30 && (u8)army_org_is_legion_commander_squad(selected)) {
        int legion = army_org_find_squad_legion((u8)selected);
        ARMY_ORG_WORKSPACE->legions[(u8)legion].capacity = army_org_count_squad_soldier_slots(selected) + 1;
    }
    army_org_update_squad_item_capacity((u16)squad);
    army_org_compact_squad_order();
    func_000baad4();
    func_000bacec();
}

static void func_000b77f0(u16 id) {
    if (id != 0xFF) {
        if (id >= 100) {
            u16 r = func_000b86f8(id);
            s32 o = id * sizeof(ArmyOrgMember);
            *(u16 *)((u8 *)g_player_soldier_hp_table + o) = 0;
            D_80191010[id] = 0;
            D_80190F81 += r;
            ((ArmyOrgWorkspace *)(g_army_org_workspace + o))->members[0].flags = 0;
        }
        {
            s32 o = id * sizeof(ArmyOrgMember);
            if (((ArmyOrgWorkspace *)(g_army_org_workspace + o))->members[0].flags & 8) {
                ARMY_ORG_WORKSPACE->free_members++;
            }
            ((ArmyOrgWorkspace *)(g_army_org_workspace + o))->members[0].flags = 0;
        }
        func_000baad4();
    }
}

static inline void ClearMemberFlag4(u16 sq) {
    s32 i;
    for (i = 0; i < 9; i++) {
        s32 o;
        u8 m;
        o = sq * sizeof(ArmyOrgSquad);
        m = ((ArmyOrgWorkspace *)(g_army_org_workspace + o + i))->squads[0].members[0];
        if (m != 0xFF) {
            o = m * sizeof(ArmyOrgMember);
            ((ArmyOrgWorkspace *)(g_army_org_workspace + o))->members[0].flags &= ~4;
        }
    }
}

void func_000b78ac(u16 sq) {
    ClearMemberFlag4(sq);
}

void func_000b7910(u16 sq, u16 v) {
    ArmyOrgSquad *q = &ARMY_ORG_WORKSPACE->squads[sq];
    if (q->members[v] != 0xFF) {
        q->leader = v;
    }
    q->field_1D = army_org_get_squad_movement_type(sq);
}

void func_000b7978(u16 sa, u16 a, u16 sb, u16 b) {
    u8 moved = 0;
    u8 *pa;
    u8 *pb;
    ArmyOrgSquad *row;
    u8 t;
    if (a >= 9) {
        pa = g_army_org_workspace + (a + 0x1A21);
    } else {
        row = &ARMY_ORG_WORKSPACE->squads[sa];
        pa = &row->members[a];
        if (row->leader == a) {
            row->leader = b;
            moved = 1;
        }
    }
    if (b >= 9) {
        pb = g_army_org_workspace + (b + 0x1A21);
    } else {
        row = &ARMY_ORG_WORKSPACE->squads[sb];
        pb = &row->members[b];
        if (!moved && row->leader == b) {
            row->leader = a;
        }
    }
    if (*pb == 0xFF) {
        *pb = *pa;
        *pa = 0xFF;
    } else {
        t = *pa;
        *pa = *pb;
        *pb = t;
    }
    ClearMemberFlag4(sa);
    ClearMemberFlag4(sb);
    func_000b3210(sa);
    func_000b3210(sb);
}

void func_000b7b5c(s32 sq, s32 a, s32 b) {
    ArmyOrgSquad *s = &ARMY_ORG_WORKSPACE->squads[(u16)sq];
    ArmyOrgSquad *pb = (ArmyOrgSquad *)((u8 *)s + (u16)b);
    u8 t = pb->members[0];
    if (t == 0xFF) {
        ArmyOrgSquad *pa = (ArmyOrgSquad *)((u8 *)s + (u16)a);
        pb->members[0] = pa->members[0];
        pa->members[0] = 0xFF;
    } else {
        ArmyOrgSquad *pa = (ArmyOrgSquad *)((u8 *)s + (u16)a);
        u8 x = pa->members[0];
        pa->members[0] = t;
        pb->members[0] = x;
    }
    if (s->leader == (u16)a) {
        s->leader = b;
    } else if (s->leader == (u16)b) {
        s->leader = a;
    }
    ClearMemberFlag4(sq);
    s->field_1D = army_org_get_squad_movement_type((u16)sq);
    func_000b3210((u16)sq);
}

#define RESERVE_COUNT (((u8 *)g_player_soldier_hp_table)[0xC5])
#define MENU_MODE (*(u16 *)(g_army_org_workspace + 0x182))
#define MENU_SELECTED_SQUAD (*(u8 *)(g_army_org_workspace + 0x18D))
#define MENU_COLUMN (*(u16 *)(g_army_org_workspace + 0x198))
#define MEMBER(squad, slot) (ARMY_ORG_WORKSPACE->squads[squad].members[slot])
#define FLAGS(member) (ARMY_ORG_WORKSPACE->members[member].flags)

static inline void clear_squad_flags(u16 squad)
{
    s32 slot;
    for (slot = 0; slot < 9; slot++) {
        u8 member = MEMBER(squad, slot);
        if (member != 0xFF) FLAGS(member) &= ~4;
    }
}

static inline void remove_member(u16 member)
{
    if (member != 0xFF) {
        if (member >= 100) {
            u16 count = func_000b86f8(member);
            g_player_soldier_hp_table[member] = 0;
            ((u8 *)g_player_soldier_hp_table + 0x154)[member] = 0;
            D_80190F81 += count;
            FLAGS(member) = 0;
        }
        if (FLAGS(member) & 8) ARMY_ORG_WORKSPACE->free_members++;
        FLAGS(member) = 0;
        func_000baad4();
    }
}

void func_000b7c7c(u16 squad, u16 slot, u16 replacement)
{
    ArmyOrgSquad *row = &ARMY_ORG_WORKSPACE->squads[squad];
    ArmyOrgMember *replacement_state = &ARMY_ORG_WORKSPACE->members[replacement];
    u8 old_member = MEMBER(squad, slot);
    u8 leader_removed = 0;
    u8 special;
    u16 mode = MENU_MODE;

    if (((mode == 6) | (mode == 0)) || mode == 1) special = 0;
    else special = replacement_state->kind == 3;
    clear_squad_flags(squad);

    if (MENU_MODE == 0) {
        u8 clear_row = 1;
        if (row->flags & 8) {
            u8 index = army_org_find_squad_legion((u8)squad);
            ArmyOrgLegion *assignment = &ARMY_ORG_WORKSPACE->legions[index];
            u16 column = MENU_COLUMN;
            if (column == 0) {
                if (row->members[row->leader] == old_member) {
                    func_000b7164(index);
                } else if ((old_member != 0xFF) & (old_member >= 100)) {
                    u8 other = army_org_find_squad_legion(MENU_SELECTED_SQUAD);
                    func_000b6eac((u8 *)&ARMY_ORG_WORKSPACE->legions[other]);
                }
            } else {
                if (row->members[row->leader] != old_member) goto remove_from_squad;
                func_000b726c(index, column);
                assignment->field_0A = func_000bd26c(index);
                assignment->field_0B = func_000bd318(index);
            }
            func_000badd4();
            func_000bacec();
        }
remove_from_squad:
        if ((old_member != 0xFF) & (old_member >= 100)) clear_row = 0;
        remove_member(old_member);
        MEMBER(squad, slot) = 0xFF;
        if (ARMY_ORG_WORKSPACE->squads[squad].leader == slot) {
            func_000b6fe8(squad);
            leader_removed++;
        } else if (clear_row) {
            ARMY_ORG_WORKSPACE->squads[squad].field_1F = 0;
        }
    } else if (special) {
        remove_member(old_member);
        MEMBER(squad, slot) = replacement;
        replacement_state->flags |= 0x82;
    } else {
        remove_member(old_member);
        if (replacement == 0) {
            u8 member = func_000b86c4();
            u16 soldiers;
            u8 *reserve_count = &RESERVE_COUNT;

            MEMBER(squad, slot) = member;
            FLAGS(member) = 0xC2;
            soldiers = *reserve_count < 3 ? *reserve_count : 3;
            RESERVE_COUNT = *reserve_count - soldiers;
            if (soldiers == 3) {
                g_player_soldier_hp_table[member] = D_80190F82.pool.maximum;
            } else {
                g_player_soldier_hp_table[member] = soldiers * (D_80190F82.pool.maximum / 3U);
            }
            D_80191010[member] = 0;
        } else {
            MEMBER(squad, slot) = replacement;
            replacement_state->flags = 0x82;
            if (MENU_MODE == 2) ARMY_ORG_WORKSPACE->squads[squad].field_1F = 0;
        }
    }
    if (!leader_removed) {
        army_org_update_squad_item_capacity(squad);
        row->field_1D = army_org_get_squad_movement_type(squad);
        func_000b3210(squad);
    }
}

void army_org_refresh_squad(u16 squad)
{
    ArmyOrgSquad *row = &ARMY_ORG_WORKSPACE->squads[squad];
    int slot;
    row->field_1D = army_org_get_squad_movement_type(squad);
    if (row->flags & 8) {
        u8 legion = army_org_find_squad_legion((u8)squad);
        ARMY_ORG_WORKSPACE->legions[legion].field_0A = func_000bd26c(legion);
        ARMY_ORG_WORKSPACE->legions[legion].field_0B = func_000bd318(legion);
        if ((u8)army_org_is_legion_commander_squad(squad)) {
            int commander_legion = army_org_find_squad_legion((u8)squad);
            ARMY_ORG_WORKSPACE->legions[(u8)commander_legion].capacity = army_org_count_squad_soldier_slots(squad) + 1;
        }
    }
    for (slot = 0; slot < 9; slot++) {
        u8 member = row->members[slot];
        if (member != 0xFF) {
            u8 *flags = &ARMY_ORG_WORKSPACE->members[member].flags;
            if (row->flags & 8) {
                *flags |= 0x20;
            } else {
                *flags &= ~0x20;
            }
        }
    }
    army_org_update_squad_item_capacity(squad);
    func_000b3210(squad);
}

void func_000b848c(u16 i) {
    bcopy(&ARMY_ORG_WORKSPACE->squads[i], &ARMY_ORG_WORKSPACE->squads[31], sizeof(ArmyOrgSquad));
}

void func_000b84d4(u16 i) {
    bcopy(&ARMY_ORG_WORKSPACE->squads[31], &ARMY_ORG_WORKSPACE->squads[i], sizeof(ArmyOrgSquad));
}

void func_000b851c(u16 squad) {
    u8 sq = (u8)squad;
    ArmyOrgSquad *q = &ARMY_ORG_WORKSPACE->squads[sq];
    s32 k;
    q->flags = 0;
    q->legion = 0xFF;
    q->leader = 0xFF;
    q->source = 0xFF;
    q->item_count = 0;
    q->field_1E = 0;
    q->field_1D = 0;
    for (k = 0; k < 9; k++) {
        q->members[k] = 0xFF;
    }
    for (k = 0; k < 10; k++) {
        q->items[k] = 0;
    }
    func_000b3210(sq);
}

void func_000b85b4(void)
{
    ArmyOrgWorkspace *st = ARMY_ORG_WORKSPACE;
    long new_var;
    ArmyOrgLegion *p = (ArmyOrgLegion *)((u8 *)&st->legions[10] + 4);
    s32 i;
    st->legions[10].field_07 = 1;
    st->legions[10].capacity = 0;
    st->legions[10].count = 0;
    st->legions[10].source = 0xFF;
    st->legions[10].field_0B = 0;
    new_var = 0xFF;
    st->legions[10].field_0C = 0;
    for (i = 4; i >= 0; i--) {
        p->squads[0] = new_var;
        p = (ArmyOrgLegion *)((u8 *)p - 1);
    }
}

static u8 func_000b8600(void) {
    ArmyOrgWorkspace *st = ARMY_ORG_WORKSPACE;
    s32 i;
    for (i = 0; i < 30; i++) {
        if (st->squads[i].leader == 0xFF) {
            break;
        }
    }
    return i;
}

static u8 func_000b8634(void) {
    u8 used[30];
    s32 i;
    bzero(used, 30);
    for (i = 0; i < 30; i++) {
        ArmyOrgSquad *q = &ARMY_ORG_WORKSPACE->squads[i];
        if (q->leader != 0xFF) {
            used[q->number - 1] = 1;
        }
    }
    for (i = 0; i < 30; i++) {
        if (used[i] == 0) {
            break;
        }
    }
    return i + 1;
}

static u8 func_000b86c4(void) {
    s32 i;
    for (i = 0; i < 120; i++) {
        if (g_func_001957D0_normal_slots[i] == 0) {
            break;
        }
    }
    return i + 100;
}

u16 func_000b86f8(u8 member)
{
    /* Retail reserves an eight-byte leaf frame without accessing it. */
    u8 frame_padding[8];
    u16 step = D_80190F82.pool.maximum / 3U;
    s32 remaining = g_player_soldier_hp_table[member];
    u16 groups = 0;

    do {
        remaining -= step;
        groups++;
    } while ((remaining > 0) & (groups < 3U));
    if (groups > 3U) groups = 3;
    return groups;
}

void func_000b876c(signed short x, signed short y, signed char enabled) {
    unsigned char *state = *(unsigned char **)0x80196AF8;

    *(signed char *)(state + 0x180) = enabled;
    if (enabled & 0xFF) {
        *(signed short *)(state + 0x17C) = x;
        *(signed short *)(state + 0x17E) = y;
    }
}

void func_000b8794(u8 *o) {
    s32 x = (*(s32 *)((u8 *)(o) + (0x24)));
    s32 y = (*(s32 *)((u8 *)(o) + (0x28)));
    s16 r = func_000b93d4(4, 0x12, D_801AA114, x - 12, y - 8, x - 4, y + 8, x - 0x54, y - 0x24,
                                     x - 4, y + 0x10);
    u8 *st = g_army_org_workspace;
    st += r * 0x108;
    st[0x737] = o[0xE7];
}

void func_000b8868(u8 *o) {
    s32 x = (*(s32 *)((u8 *)(o) + (0x24)));
    s32 y = (*(s32 *)((u8 *)(o) + (0x28)));
    s16 r = func_000b93d4(4, 0x12, D_801AA2B8, x - 12, y - 8, x - 4, y + 8, x - 0x3E, y - 0x10,
                                     x - 4, y + 0x10);
    u8 *st = g_army_org_workspace;
    st += r * 0x108;
    st[0x737] = o[0xE7];
}

void func_000b893c(void) {
    D_801CC684(D_801CC410(0), D_801B6394, 0x18, 0x14, 0x128, 0x8A);
}

void func_000b8980(void) {
    s16 a;
    s16 b;
    s16 c;
    s16 d;
    u8 *w = D_801CC410(0);
    func_000b4700(&a, &b, &c, &d);
    D_801CC7D4(2);
    D_801CC684(w, D_801B3B00, a, b, c, d);
}

void func_000b89ec(void) {
    u8 *w = D_801CC410(0);
    if (w != ((void *)0)) {
        D_801CC684(w, D_801B4AF4, (s16)(*(s32 *)((u8 *)(w) + (0xC))), (s16)(*(s32 *)((u8 *)(w) + (0x10))),
                                 (s16)((*(s32 *)((u8 *)(w) + (0xC))) + 0x82), (s16)((*(s32 *)((u8 *)(w) + (0x10))) + 0x30));
        func_000b93d4(2, 10, D_801B577C, 0x120, 0x14, 0x128, 0x1C, 0xA6, 0x14, 0x128, 0x44);
    }
}

void func_000b8a94(void) {
    s16 a, b, c, d;
    func_000b4700(&a, &b, &c, &d);
    func_000b94b0(0, 10, D_801B3B00, a, b, c, d);
}

void func_000b8aec(void) {
    s16 a;
    s16 b;
    s16 c;
    s16 d;
    u8 *w = D_801CC410(0);
    if (w != ((void *)0)) {
        func_000b47d8(&a, &b, &c, &d);
        D_801CC6D4(w, D_801B7F50, D_801B74CC, a, b, c, d);
    }
}

void func_000b8b60(void) {
    s16 a;
    s16 b;
    s16 c;
    s16 d;
    u8 *w = D_801CC410(0);
    if (w != ((void *)0)) {
        func_000b4700(&a, &b, &c, &d);
        D_801CC72C(w, D_801B3B00, D_801B74CC, a, b, c, d);
        D_801CC5B4(w, a, b, c, d);
    }
}

void func_000b8bf0(void) {
    u8 *w = D_801CC410(0);
    s16 a, b, c, d;
    if (w != ((void *)0)) {
        func_000b4700(&a, &b, &c, &d);
        D_801CC784(w, a, b, c, d);
    }
}

void func_000b8c4c(void)
{
  s16 option;
  s32 x;
  option = func_000bbad0() & 0xFF;
  x = 0xE8;
  if (option)
  {
    x = 0x128;
  }
  func_000b93d4(0x15U, 0xAU, D_801B10FC, 0x60, -8, 0xE0, 0, 0x18, 0x18, (s16) x, 0x34);
  func_000b93d4(6U, 0xAU, D_801B1624, 0x18, 0xD8, 0x20, 0xE0, 0x18, 0xC8, 0x6E, 0xE0);
  if ((D_801936E0 != 0) || (D_8016FEF4(0xB) != 0))
  {
    func_000b93d4(0x10U, 8U, D_801B18FC, 0x128, 0xF0, 0x124, 0xF4, 0x114, 0xC8, 0x128, 0xE0);
  }
}

void func_000b8d70(void) {
    if (D_801CC410(0x11) == ((void *)0)) {
        func_000b93d4(0x11, 8, D_801B1FE0, 0x144, 0xC8, 0x148, 0xE0, 0xD0, 0xC8, 0x128, 0xE0);
    }
}
