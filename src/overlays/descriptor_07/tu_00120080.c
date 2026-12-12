#include "common/types.h"
#include "game/map_unit.h"
#include "game/runtime_unit_source.h"
#include "game/stage_map_camera.h"
#include "game/stage_map_dialog_calls.h"
#include "game/stage_map_site.h"
#include "game/unit_record_lookup.h"

struct Q7Unit;

typedef float f32;

typedef struct {
    u16 field_00;
    u8 pad[0x3E];
} Slot11B;

extern s32 D_801F0E04;
extern s32 D_801F0DE0;
extern s32 D_801F0DE8;
extern s32 D_801F3658;
extern u8 D_801F365D;
extern u8 D_801F0FE0;
extern volatile s32 D_801F0E00;
extern s8 D_801F3680;
extern s16 D_801F36D0;
extern u8 D_80213780;
extern u8 D_80213781;
extern u8 D_80213782;
extern void *D_801F39A8;
extern u8 D_801F3674;
extern s8 D_801F0B20[];
extern void *D_8018F500;
extern s32 D_8018F504;
extern s32 D_8018F508;
extern u8 D_801969C0[];
extern u8 D_80214EB8;
extern u8 D_801F0FDF;
extern u8 D_801F0FE1;
extern u8 D_80214EB9;
extern u8 D_801969BA[];
extern void *D_8018F58C;
extern struct {
    f32 x0;
    f32 z0;
    f32 x1;
    f32 z1;
} D_801F0D98;
extern struct {
    u8 pad[0x33];
    u8 b33;
} g_scenario_resource_containers;
extern u8 D_8018F481_check1;
extern s32 D_801EACC8;
extern Slot11B D_801F3706[];
extern u8 D_801F0E07;
extern s32 D_801EACCC;

u32 *D_801F0D54;

extern u8 D_8018F481;
extern u16 g_stage_clock_hour;

extern void D_8020CDA0(s32 k);
extern void *func_000016C4(void *ptr);
extern s32 func_0010D1E8(void);
extern void func_0012DBB4(s32, s8 *);
extern void func_0011D5EC(s32 k);
extern void func_0011D8D4(s32 k);
extern s32 func_0012E950(s32);
extern void D_801B2B78(void *unit);
extern void func_0013A3D8(struct Q7Unit *, s32);
extern void D_801D25E4(void *unit);
extern s32 func_0005c110(s32);
extern void func_0005c090(s32, s32);
extern void func_00131050(void);

void func_00120080(void)
{
    u8 *request = &D_80213780;
    MapUnit *unit;
    if (request[0] == 0) {
        return;
    }
    func_000016C4(D_801F39A8);
    D_801F39A8 = 0;
    if (D_80213781 != 0) {
        if (D_80213781 == 0xFF) {
            D_801F3658 = -1;
            D_801F0DE0 = 3;
            D_801F0DE8 = 0;
            D_801F0FE0 = 0;
            D_801F365D |= 1;
        }
        return;
    }
    unit = g_map_unit_ptrs[D_80213782];
    if (unit->flags & MAP_UNIT_FLAG_LEGION_FOLLOWER) {
        s32 available = func_0010D1E8();
        s32 required = func_0012E8EC(unit);
        if (available < required) {
            s8 *text;
            D_801F0DE0 = 9;
            D_801F3680 = -1;
            D_801F36D0 = 0x19;
            D_8020CDA0(9);
            text = D_801F0B20;
            D_801F3674 = 1;
            func_0012DBB4(required, text);
            D_8018F500 = text;
            func_0012DBB4(10 - available, text + 8);
            D_8018F504 = (s32)(text + 8);
            func_0012DBB4(available, text + 0x10);
            D_8018F508 = (s32)(text + 0x10);
            return;
        }
        if (unit->flags & MAP_UNIT_FLAG_LEGION_FOLLOWER) {
            D_801F0E04 = func_0012E968(unit);
        }
    }
    D_801F0DE0 = 9;
    D_801F0E00 = request[2];
    D_8018F500 = func_0012E7E8(unit);
    {
        u32 flags = *(u32 *)unit;
        D_801F3680 = 2;
        if (flags & MAP_UNIT_FLAG_LEGION_FOLLOWER) {
            D_801F36D0 = 0x7C;
        } else {
            D_801F36D0 = 0x1D;
        }
    }
    D_801F3674 = 2;
}

void func_00120280(void)
{
    MapUnit **selected_unit;
    D_801969C0[D_801F0E04 * 11] = D_80214EB8 + 1;
    D_801F0DE0 = 4;
    selected_unit = &g_map_unit_ptrs[D_801F3658];
    D_801F0FE1 = func_0012F530(*selected_unit);
    D_801F0FDF = 3;
    D_801F0FE0 = 0;
}

void func_00120308(void)
{
    u8 selection = D_80214EB9;
    if (selection == 0xFF) {
        D_801F0DE0 = 1;
        D_801F3658 = D_801F0E00;
        D_801F365D &= 0xFE;
    } else if (!(selection & 0x80)) {
        MapUnit *unit = g_map_unit_ptrs[D_801F0E00];
        s32 *current_legion;
        s32 legion_index;
        D_801969C0[func_0012E968(unit) * 11] = D_80214EB8 + 1;
        legion_index = func_0012E968(unit);
        current_legion = &D_801F0E04;
        if (*current_legion != 0) {
            *current_legion = legion_index;
            func_0011D8D4(0);
        } else {
            *current_legion = legion_index;
            func_0011D5EC(0);
            unit->word_78 &= ~1;
        }
    }
}

void func_00120408(void)
{
    float point[3];
    volatile MapUnit *unit;
    s32 index;

    if (D_80213780) {
        D_801F0DE0 = 0;
        D_801F0DE8 = 0;
        switch (D_80213781) {
        case 0:
            index = D_80213782;
            goto select_unit;
        case 1:
            func_0012EA80(D_80213782, point);
            D_801F0E00 = D_80213782;
            func_0010D484(point[0], point[1], point[2], D_8018F58C, 0x16);
            break;
        case 2:
            index = D_801969BA[(D_80213782 & 0x7F) * 11];
        select_unit:
            index = func_0012E950(index);
            D_801F0E00 = index;
            unit = g_map_unit_ptrs[index];
            D_801F3658 = index;
            func_0010D484(unit->pos[0], unit->pos[1], unit->pos[2], D_8018F58C, 0x17);
            break;
        default:
            D_801F365D &= ~1;
        }
    }
}

void func_00120558(void)
{
    s32 moved = 0;
    s32 i;
    u8 *map = (u8 *)((s32 *)&g_scenario_resource_containers)[g_scenario_resource_containers.b33];
    for (i = 0; i < 50; i++) {
        MapUnit *unit = g_map_unit_ptrs[i];
        u32 flags;
        s32 cell;
        D_801B2B78(unit);
        if ((unit->flags & 0x11) != 0x11) {
            continue;
        }
        if (unit->unit_kind == 1) {
            continue;
        }
        if (map[unit->map_cell] != 0x17) {
            continue;
        }
        if (D_8018F481_check1 == 0xD) {
            unit->pos[2] -= 0.15625f;
        } else {
            unit->pos[0] -= 0.15625f;
        }
        moved = 1;
        cell = ((s32)((unit->pos[2] - D_801F0D98.z0) * 64.0f / (D_801F0D98.z1 - D_801F0D98.z0)) << 6) +
               (s32)((unit->pos[0] - D_801F0D98.x0) * 64.0f / (D_801F0D98.x1 - D_801F0D98.x0));
        flags = unit->flags;
        unit->flags = flags & ~MAP_UNIT_FLAG_HAS_DEST;
        unit->map_cell = cell;
        if (!(flags & 2)) {
            unit->dest_pos[0] = unit->pos[0];
            unit->dest_pos[1] = unit->pos[1];
            unit->dest_pos[2] = unit->pos[2];
            unit->home_tile = unit->map_cell;
        }
    }
    if (--D_801EACC8 == 0) {
        D_801EACC8++;
        if (!moved) {
            D_801EACC8 = 60;
            D_801F0DE0 = 0;
            D_801F365D &= 0xFE;
            for (i = 0; i < 8; i++) {
                D_801F3706[i].field_00 = 0xFFFF;
            }
            D_801F0DE0 = 0x31;
            D_801F365D |= 1;
        }
    }
}

void func_00120798(void)
{
    if (D_8019FC8C(0) & 1) {
        switch (D_801F3680) {
        case 5:
            D_8020CDA0(0x17C);
            g_map_unit_ptrs[D_801F3658]->flags &= ~0x20;
            break;
        case 14: {
            MapUnit *unit = g_map_unit_ptrs[D_801F0E00];
            func_0013A3D8((struct Q7Unit *)unit, D_801F0E07);
            D_801B2B78(unit);
            unit->bytes_90[0] = 0;
            unit->bytes_90[2] = 0;
            unit->bytes_90[1] = 0;
            unit->words_7c[2] = -1;
            unit->words_7c[1] = -1;
            unit->flags &= ~MAP_UNIT_FLAG_HAS_DEST;
            break;
        }
        }
        D_801F3658 = -1;
        D_801F3680 = -1;
        D_801F0DE0 = 0;
        D_801F0DE8 = 0;
        D_801F36D0 = -1;
        D_801F365D &= 0xFE;
    }
}

void func_001208C0(void)
{
    s32 i;
    s32 any_pending;
    i = 0;
    any_pending = 0;
    for (; i < g_map_unit_active_count; i++) {
        MapUnit *unit = g_map_unit_ptrs[i];
        if (unit->flags & MAP_UNIT_FLAG_NO_DORMANT) {
            D_801D25E4(unit);
            unit->flags |= MAP_UNIT_FLAG_MOVING;
            if (unit->flags & MAP_UNIT_FLAG_NO_DORMANT) {
                any_pending = 1;
            }
        }
    }
    if (!any_pending) {
        D_801F0DE0 = 0;
        D_801F0DE8 = 0;
        D_801F365D &= 0xFE;
    }
}

void func_00120994(void)
{
    float point[3];
    s32 message = 0;
    if (D_801EACCC == 0) {
        if (D_8018F481 == 13 && !func_0005c110(14) && !(*D_801F0D54 & 0x10)) {
            D_801F0DE0 = 0;
            D_801EACCC = 0;
            D_801F365D &= ~1;
            return;
        }
        func_0012EA80(-1, point);
        func_0010D484(point[0], point[1], point[2], D_8018F58C, 0x33);
        ++D_801EACCC;
    } else if (D_801EACCC == 1) {
        if (D_8018F481 == 13 && !func_0005c110(14)) {
            message = 0x26B;
        } else if (D_8018F481 == 13 && func_0005c110(14)) {
            message = 0x26C;
        } else {
            s32 stage = D_8018F481;
            s32 offset;
            if ((u8)stage == 17) {
                message = 0x26D;
            } else {
                if ((u8)stage == 0x27)
                    offset = 0;
                else if ((u32)(stage - 0x2F) < 2 || (u32)(stage - 0x3C) < 2)
                    offset = 3;
                else
                    offset = 6;
                switch (g_stage_clock_hour) {
                case 13:
                    message = offset + 0x26E;
                    func_0005c090(0x25, 0);
                    break;
                case 16:
                    message = offset + 0x26F;
                    func_0005c090(0x25, 0);
                    break;
                case 18:
                    message = offset + 0x270;
                    func_0005c090(0x25, 0);
                    break;
                }
            }
        }
        func_00131050();
        func_000ec838(0, (u16)message, 160, 120, 160, 50, 125, 0, 0);
        ++D_801EACCC;
    } else if (func_000ec9ec(0) & 1) {
        D_801F0DE0 = 0;
        D_801EACCC = 0;
        D_801F365D &= ~1;
    }
}
