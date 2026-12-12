#include "common/types.h"
#include "game/army_records.h"
#include "game/map_unit.h"
#include "game/unit_record_lookup.h"
#include "game/stage_site.h"

typedef struct {
    u8 unk00[0x11];
    u8 cls;
    u8 baseCls;
    u8 level;
    u8 gender;
    u16 maxHp;
    u16 hp;
    u8 element;
    u8 alignment;
    u16 str;
    u16 vit;
    u16 intl;
    u16 men;
    u16 agi;
    u16 dex;
    u8 luck;
    u16 items[4];
    u8 fatigue;
    u8 status;
} Character;

typedef struct {
    Character c;
    u8 unk34[4];
} Player132;

typedef struct {
    u32 flags;
    u8 index, pad05[0x6B];
    s32 kind;
    u8 pad74[0x42];
    u16 counter;
} MapCounterUnit;

extern u8 D_801969BA[][11];
extern Player132 D_80193BC0_copy[];
extern Character D_80195560_copy[];
extern s32 D_801EB2E0;
extern u8 D_801F0C3C[];
extern u8 D_800E7AC3;
extern u8 D_801F0E0A;
extern u8 D_801951B0[][0x24];
extern s32 D_801F0DE0;
extern u8 D_8018F481_check1;
extern u16 g_player_soldier_hp_table[];
extern u8 D_80191010[];
extern u16 D_8019532C[];
extern u8 D_80195480[];

extern void func_00131050(void);
s32 map_unit_squad_has_item(void *u, s32 a);
s32 func_00131984(void);

static void stage_unit_apply_fatigue_state(u8 *unit, s32 mode);
static s32 stage_unit_tick_rest_recovery(u8 *u);
static s32 stage_unit_tick_fatigue(void *unit);
static u8 stage_unit_increment_fatigue(u8 *u);
static u8 stage_unit_recover_fatigue_and_hp(u8 *u);

s32 stage_unit_has_fatigue_at_least_10(u8 *u) {
    MapUnit *unit = (MapUnit *)u;
    u8 max = 0;
    s32 i;
    s32 k;
    s32 id;
    u8 *l;

    if (!(unit->flags & MAP_UNIT_FLAG_LEGION_FOLLOWER)) {
        for (i = 0; i < 5; i++) {
            id = g_squad_records[unit->squad_index].members[i];
            if (id != 0) {
                if (id < 100) {
                    if (unit->squad_index < 30) {
                        if (D_80193BC0_copy[id].c.hp != 0 && max < D_80193BC0_copy[id].c.fatigue) {
                            max = D_80193BC0_copy[id].c.fatigue;
                        }
                    } else {
                        if (D_80195560_copy[id].hp != 0 && max < D_80195560_copy[id].fatigue) {
                            max = D_80195560_copy[id].fatigue;
                        }
                    }
                }
            }
        }
    } else {
        l = D_801969BA[func_0012E968(unit)];
        for (k = 0; k < 5; k++) {
            if (l[k] != 0xFF) {
                for (i = 0; i < 5; i++) {
                    id = g_squad_records[l[k]].members[i];
                    if (id != 0) {
                        if (id < 100) {
                            if (unit->squad_index < 30) {
                                if (D_80193BC0_copy[id].c.hp != 0 && max < D_80193BC0_copy[id].c.fatigue) {
                                    max = D_80193BC0_copy[id].c.fatigue;
                                }
                            } else {
                                if (D_80195560_copy[id].hp != 0 && max < D_80195560_copy[id].fatigue) {
                                    max = D_80195560_copy[id].fatigue;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return !(max < 10);
}

s32 stage_unit_is_at_liberated_site(u8 *u) {
    s32 r = 0;
    MapUnit *l;
    if (!((*(u32 *)((u8 *)(u) + (0))) & 0x40)) {
        if (!((*(u32 *)((u8 *)(u) + (0))) & 0x40000)) {
            if ((*(s32 *)((u8 *)(u) + (0x74))) != -1) {
                if (g_stage_site_records[*(s32 *)((u8 *)(u) + (0x74))].flags & 2) {
                    r = 1;
                }
            }
        }
    } else {
        l = g_map_unit_ptrs[D_801969BA[func_0012E968(u)][0]];
        if (!(l->flags & MAP_UNIT_FLAG_MOVING)) {
            if (l->location != -1 && (g_stage_site_records[l->location].flags & 2)) {
                r = 1;
            }
        }
    }
    return r;
}

s32 stage_unit_fatigue_below_90(u8 *u) {
    MapUnit *unit = (MapUnit *)u;
    u8 max = 0;
    s32 i;
    s32 k;
    s32 id;
    u8 *l;

    if (!(unit->flags & MAP_UNIT_FLAG_LEGION_FOLLOWER)) {
        for (i = 0; i < 5; i++) {
            id = g_squad_records[unit->squad_index].members[i];
            if (id != 0) {
                if (id < 100) {
                    if (unit->squad_index < 30) {
                        if (D_80193BC0_copy[id].c.hp != 0 && max < D_80193BC0_copy[id].c.fatigue) {
                            max = D_80193BC0_copy[id].c.fatigue;
                        }
                    } else {
                        if (D_80195560_copy[id].hp != 0 && max < D_80195560_copy[id].fatigue) {
                            max = D_80195560_copy[id].fatigue;
                        }
                    }
                }
            }
        }
    } else {
        l = D_801969BA[func_0012E968(unit)];
        for (k = 0; k < 5; k++) {
            if (l[k] != 0xFF) {
                for (i = 0; i < 5; i++) {
                    id = g_squad_records[l[k]].members[i];
                    if (id != 0) {
                        if (id < 100) {
                            if (unit->squad_index < 30) {
                                if (D_80193BC0_copy[id].c.hp != 0 && max < D_80193BC0_copy[id].c.fatigue) {
                                    max = D_80193BC0_copy[id].c.fatigue;
                                }
                            } else {
                                if (D_80195560_copy[id].hp != 0 && max < D_80195560_copy[id].fatigue) {
                                    max = D_80195560_copy[id].fatigue;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return max < 90;
}

void stage_update_units_fatigue_and_recovery(void) {
    s32 i;
    MapUnit *u;
    s32 r;
    for (i = D_801EB2E0; i < D_801EB2E0 + 10; i++) {
        if (i >= 200) {
            break;
        }
        if (D_801F0C3C[i - 100] == 0) {
            if (i < 100) {
                if (D_80193BC0_copy[i].c.fatigue >= 4) {
                    D_80193BC0_copy[i].c.fatigue -= 4;
                } else {
                    D_80193BC0_copy[i].c.fatigue = 0;
                }
                if (D_80193BC0_copy[i].c.maxHp >= D_80193BC0_copy[i].c.hp + 4) {
                    D_80193BC0_copy[i].c.hp += 4;
                } else {
                    D_80193BC0_copy[i].c.hp = D_80193BC0_copy[i].c.maxHp;
                }
            } else {
                if (D_80195560_copy[i - 100].fatigue >= 4) {
                    D_80195560_copy[i - 100].fatigue -= 4;
                } else {
                    D_80195560_copy[i - 100].fatigue = 0;
                }
                if (D_80195560_copy[i - 100].maxHp >= D_80195560_copy[i - 100].hp + 4) {
                    D_80195560_copy[i - 100].hp += 4;
                } else {
                    D_80195560_copy[i - 100].hp = D_80195560_copy[i - 100].maxHp;
                }
            }
        }
    }
    D_801EB2E0 += 10;
    if (D_801EB2E0 >= 200) {
        D_801EB2E0 = 0;
    }
    for (i = 0; i < g_map_unit_active_count; i++) {
        u = g_map_unit_ptrs[i];
        if (u->flags & MAP_UNIT_FLAG_WAKEABLE) {
            if (!(u->flags & MAP_UNIT_FLAG_NO_DORMANT)) {
                r = stage_unit_tick_fatigue((u8 *)u);
                if (r == -1) {
                    r = stage_unit_tick_rest_recovery((u8 *)u);
                    if (r == -1) {
                        continue;
                    }
                }
                stage_unit_apply_fatigue_state((u8 *)u, r);
            }
        }
    }
}

static void stage_unit_apply_fatigue_state(u8 *unit, s32 mode)
{
    s32 i;
    u8 *members;
    u32 flags;
    if (mode == -1)
        return;
    if (mode == 0) {
        flags = *(u32 *)unit;
        if (flags & 0x20000) {
            if ((flags & 8) && unit[4] < 30) {
                *(u32 *)(unit + 0x78) |= 0x4000;
            } else {
                func_00131050();
                *(u32 *)unit &= ~0x20000;
            }
        }
    } else if (mode == 100) {
        flags = *(u32 *)unit;
        if (!(flags & 0x21000)) {
            if ((flags & 8) && unit[4] < 30) {
                if (flags & 0x40) {
                    members = D_801969BA[func_0012E968(unit)];
                    for (i = 0; i < 5; ++i) {
                        s32 id = members[i];
                        if (id != 255) {
                            MapUnit *member = g_map_unit_ptrs[id];
                            if (member->flags & 0x20000) {
                                *(u32 *)(unit + 0x78) |= 0x2000;
                                break;
                            }
                            if (member->word_78 & 0x2000)
                                break;
                        }
                    }
                    if (i != 5)
                        return;
                } else {
                    u8 *selector = &D_800E7AC3;
                    u8 *map = *(u8 **)((u32)selector - *selector * -4 - 0x33);
                    s32 tile = map[*(s32 *)(unit + 0x14)];
                    if ((((u16)(tile & 0xFFFF) == 8) | ((u16)tile == 15)) ||
                        (((u32)(tile - 16) < 2) | ((u16)tile == 18)) || (u16)tile == 19)
                        return;
                }
                *(u32 *)(unit + 0x78) |= 0x2000;
            } else {
                func_00131050();
                if (!(*(u32 *)unit & 0x40)) {
                    *(u32 *)unit |= 0x20000;
                } else {
                    s32 member_index;
                    LegionRecord *group = &g_legion_records[func_0012E968(unit)];
                    for (member_index = 0; member_index < 5; ++member_index) {
                        s32 id = *((u8 *)((u32)group + (u32)member_index) + 2);
                        if (id != 255)
                            g_map_unit_ptrs[id]->flags |= 0x20000;
                    }
                }
            }
        }
    }
}

static s32 stage_unit_tick_rest_recovery(u8 *u) {
    u8 rest = 0;
    s32 r = -1;
    u8 step;
    s32 t;
    u8 *loc;
    MapUnit *l;
    s32 m;
    if (!((*(u32 *)((u8 *)(u) + (0))) & 1)) {
        goto yes;
    }
    if ((*(u32 *)((u8 *)(u) + (0))) & 0x20000) {
        goto yes;
    }
    if ((((*(u32 *)((u8 *)(u) + (0))) & 0x40000) || (*(s32 *)((u8 *)(u) + (0x74))) == -1) && u[4] != 30) {
    } else {
        loc = D_801951B0[(*(s32 *)((u8 *)(u) + (0x74)))];
        if (((*(u32 *)((u8 *)(u) + (0))) & 8) && ((*(u16 *)((u8 *)(loc) + (0x1C))) & 2)) {
            goto yes;
        }
        if ((*(u16 *)((u8 *)(loc) + (0x1C))) & 4) {
            goto yes;
        }
        if (func_00131984() != 0) {
            goto yes;
        }
    }
    if (((*(u32 *)((u8 *)(u) + (0))) & 0x40040) == 0x40) {
        l = g_map_unit_ptrs[D_801969BA[func_0012E968(u)][0]];
        if (!(l->flags & MAP_UNIT_FLAG_MOVING) && l->location != -1) {
            loc = D_801951B0[l->location];
            if ((*(u32 *)((u8 *)(u) + (0))) & 8) {
                m = (*(u16 *)((u8 *)(loc) + (0x1C))) & 2;
            } else {
                m = (*(u16 *)((u8 *)(loc) + (0x1C))) & 4;
            }
            if (m != 0) {
            yes:
                rest = 1;
            }
        }
    }
    if (rest == 1) {
        step = 3;
        if (map_unit_squad_has_item(u, 0x1B) != 0) {
            step = 6;
        }
        if ((*(u16 *)((u8 *)(u) + (0xB6))) >= step) {
            (*(u16 *)((u8 *)(u) + (0xB6))) -= step;
        } else {
            (*(u16 *)((u8 *)(u) + (0xB6))) = 180;
            t = stage_unit_recover_fatigue_and_hp(u);
            if (r < t) {
                r = t;
            }
        }
        if ((u32)(D_801F0E0A - 6) >= 12) {
            if ((*(u16 *)((u8 *)(u) + (0xB6))) >= 2) {
                (*(u16 *)((u8 *)(u) + (0xB6))) -= 2;
            } else {
                (*(u16 *)((u8 *)(u) + (0xB6))) = 180;
                t = stage_unit_recover_fatigue_and_hp(u);
                if (r < t) {
                    r = t;
                }
            }
        }
    }
    return r;
}

static s32 stage_unit_tick_fatigue(void *unit)
{
    MapCounterUnit *record = unit;
    u32 flags = record->flags;

    u32 step;
    s32 best = -1;
    s32 value;

    if (!(flags & 1)) return -1;
    if (flags & 0x20000) return -1;
    if (D_801F0DE0) return -1;
    if (!(flags & 0x40000) || record->index == 0x1E)
        return -1;
    step = 2;
    if (!(flags & 0x40))
        step = record->kind == 1 ? 3 : 2;
    if (map_unit_squad_has_item(record, 0x1A))
        step >>= 1;
    {
        s32 previous = record->counter;
        record->counter = step + previous;
    }
    if (record->counter > 180) {
        record->counter -= 180;
        value = stage_unit_increment_fatigue((u8 *)record);
        if (best < value)
            best = value;
    }
    if (D_801F0E0A < 6 || D_801F0E0A >= 18) {
        ++record->counter;
        if (record->counter > 180) {
            record->counter -= 180;
            value = stage_unit_increment_fatigue((u8 *)record);
            if (best < value)
                best = value;
        }
    }
    return best;
}

static u8 stage_unit_increment_fatigue(u8 *u) {
    u8 max = 0;
    s32 i;
    for (i = 0; i < 5; i++) {
        s32 id = g_squad_records[u[4]].members[i];
        if (id != 0) {
            if (id < 100) {
                u8 *f;
                u16 *hp;
                if (u[4] < 30) {
                    if (D_80193BC0_copy[id].c.hp != 0 && !(D_80193BC0_copy[id].c.status & 4)) {
                        f = &D_80193BC0_copy[id].c.fatigue;
                        hp = &D_80193BC0_copy[id].c.hp;
                        goto tire;
                    }
                } else {
                    if (D_80195560_copy[id].hp != 0 && !(D_80195560_copy[id].status & 4)) {
                        f = &D_80195560_copy[id].fatigue;
                        hp = &D_80195560_copy[id].hp;
                    tire:
                        if (*hp != 0) {
                            u32 cap = 100;
                            if ((u32)(D_8018F481_check1 - 0x3F) < 2) {
                                cap = 50;
                            }
                            if (*f < cap) {
                                (*f)++;
                            }
                            if (max < *f) {
                                max = *f;
                            }
                        }
                    }
                }
            }
        }
    }
    return max;
}

static u8 stage_unit_recover_fatigue_and_hp(u8 *u) {
    u8 max = 0;
    s32 k;
    s32 c;
    u16 *p;
    u16 *cap;
    u8 *f;
    for (k = 0; k < 5; k++) {
        c = g_squad_records[u[4]].members[k];
        if (c == 0) {
            continue;
        }
        if (c >= 100) {
            u16 m;
            u16 t;
            u16 v;
            if ((*(u32 *)((u8 *)(u) + (0))) & 8) {
                if (D_80191010[c] & 4) {
                    continue;
                }
                p = &g_player_soldier_hp_table[c];
                cap = &g_player_soldier_hp_table[99];
            } else {
                if (D_80195480[c] & 4) {
                    continue;
                }
                p = &D_8019532C[c];
                cap = &D_8019532C[99];
            }
            m = *cap;
            t = m / 3;
            v = *p;
            if (t >= v) {
                *p = v + 1;
                if (t < *p) {
                    *p = t;
                }
            } else {
                s32 t2 = t * 2;
                if (t2 >= v) {
                    *p = v + 1;
                    if (t2 < *p) {
                        *p = t2;
                    }
                } else if (m >= v) {
                    *p = v + 1;
                    if (*cap < *p) {
                        *p = *cap;
                    }
                } else {
                    *p = m;
                }
            }
            continue;
        }
        if (u[4] < 30) {
            if (D_80193BC0_copy[c].c.baseCls == 0 || D_80193BC0_copy[c].c.hp == 0 || (D_80193BC0_copy[c].c.status & 4)) {
                continue;
            }
            f = &D_80193BC0_copy[c].c.fatigue;
            p = &D_80193BC0_copy[c].c.hp;
            cap = &D_80193BC0_copy[c].c.maxHp;
        } else {
            if (D_80195560_copy[c].baseCls == 0 || D_80195560_copy[c].hp == 0 || (D_80195560_copy[c].status & 4)) {
                continue;
            }
            f = &D_80195560_copy[c].fatigue;
            p = &D_80195560_copy[c].hp;
            cap = &D_80195560_copy[c].maxHp;
        }
        if (*p == 0) {
            continue;
        }
        if (*f >= 2) {
            *f -= 2;
        } else {
            *f = 0;
        }
        if (max < *f) {
            max = *f;
        }
        if (*p < *cap) {
            *p += 1;
            if (*cap < *p) {
                *p = *cap;
            }
        }
    }
    return max;
}
