#include "common/bcopy.h"
#include "common/syncprintf.h"
#include "common/types.h"
#include "game/army_records.h"
#include "game/dialog134.h"
#include "game/map_unit.h"
#include "game/runtime_unit_source.h"
#include "game/stage_map_camera.h"
#include "game/stage_map_command_data.h"
#include "game/stage_map_commands.h"
#include "game/stage_map_dialog_calls.h"
#include "game/stage_map_draw.h"
#include "game/stage_map_request.h"
#include "game/stage_map_requests.h"
#include "game/stage_map_selection.h"
#include "game/stage_map_site.h"
#include "game/unit_cleanup.h"
#include "game/unit_record_lookup.h"

typedef struct { u16 map_id; u8 pad02[18]; float speed; } MapZoom;

typedef float f32;

typedef struct Q7Unit Q7Unit;

typedef struct { f32 value; } CoordinateWord;

typedef void (*MenuAction)(void);

typedef struct {
    s32 index, kind, field08, field0C, field10, field14;
    MenuAction select;
    s32 field1C, field20;
} MenuEntry;

typedef struct {
    u8 bytes[10];
    u8 unit_number;
} UnitLink;

typedef struct RuntimeUnit RuntimeUnit;

typedef struct {
    float min_x, min_z, max_x, max_z;
} MapBounds;

typedef struct { s32 slot; } MapSelection;

typedef struct { u32 words[0x2580 / 4]; } UnitBank;

typedef struct { u32 words[0x2e0 / 4]; } MapState;

typedef struct { u32 words[0x58 / 4]; } CameraState;

typedef struct { void *allocation; u8 pad04[0x20]; } MapRecord;

/* Additional fields used when saving a unit's position or following its link. */
typedef struct {
    u8 pad00[0x4C];
    float saved_x, saved_y, saved_z;
    u8 pad58[0xC];
    s32 saved_cell;
    u8 pad68[0x14];
    s32 linked_index;
    u8 pad80[0x10];
    u32 state_bits;
} UnitDialogFields;

typedef struct {
    s32 value;
} DialogStateWord;

typedef struct {
    s8 value;
} MenuChoice;

typedef struct {
    u8 pad00[0x28];
    struct { f32 x, y, z; } points[3];
} UnitWaypoints;

typedef struct { signed short primary : 8, secondary : 8; } States;

extern MapZoom *D_801AB850;
extern u8 D_801F365D;
extern u8 D_801F105F[];
extern u8 D_801F105A;
extern u8 D_800E9C13;
extern u8 D_800E7AB9;
extern u16 *D_800C4BDC;
extern u16 *D_801F0CA0;
extern s32 D_801F3610;
extern s32 D_801F0DFC;
extern s32 D_801F0DF8[];
extern s32 D_801F0DF0;
extern s32 D_801F0BA8[];
extern s32 D_801F3658;
extern s32 D_801F3A30;
extern s32 *D_801F0BB0[];
extern float D_801F0BB4[3];
extern u8 D_801F0FE0;
extern s32 D_801F0DEC;
extern u8 D_80213781;
extern u8 D_80213782;
extern u8 overlay_a_icache_text_start[];
extern u8 overlay_a_icache_data_start[];
extern u8 overlay_a_dcache_data_start[];
extern u8 overlay_a_dcache_bss_start[];
extern u8 overlay_a_dma_rom_start[];
extern u8 overlay_a_dma_rom_end[];
extern u8 overlay_a_dma_text_start[];
extern u8 overlay_a_bss_start[];
extern u8 overlay_a_bss_end[];
extern u8 overlay_188b60_icache_text_start[];
extern u8 overlay_188b60_icache_data_start[];
extern u8 overlay_188b60_dcache_data_start[];
extern u8 overlay_188b60_dcache_bss_start[];
extern u8 overlay_188b60_dma_rom_start[];
extern u8 overlay_188b60_dma_rom_end[];
extern u8 overlay_188b60_dma_text_start[];
extern u8 overlay_188b60_bss_start[];
extern u8 overlay_188b60_bss_end[];
extern s32 D_801F0E04;
extern MapSelection D_801F0E00;
extern u8 D_800E9C16;
extern s32 D_801F36C4[];
extern f32 D_801F0DA0;
extern f32 D_801F0DA4;
extern void *D_8018F500;
extern u8 D_801971F2[];
extern u8 D_80193BD1[];
extern u8 D_801F1077[];
extern u8 D_801F3600;
extern f32 D_801F0DC8;
extern f32 D_801F0DCC;
extern f32 D_801F0DD0;
extern f32 D_801F3A38;
extern s32 D_801F0DF4;
extern u8 D_800E7AC2[];
extern u8 D_800E7AC3;

static const double D_801EE410;
static const char D_801EE418[32];

extern MenuEntry D_801F3A70[];
extern MenuEntry D_801E8690[];
extern MenuEntry D_801E8C78[];
extern MenuEntry D_801E89F0[];
extern MenuEntry D_801E89A8[];
extern MenuEntry D_801E8A80[];
extern MenuEntry D_801E8840[];
extern MenuEntry D_801E8864[];
extern MenuEntry D_801E8E60[];
extern s32 D_801E8CD0[];
extern s32 D_801E8D14[];
extern s32 D_801E8D74[];
extern s32 D_801E8DC4[];
extern s32 D_801E8DFC[];
extern s32 D_801E8CF4[];
extern s32 D_801E8FC8[];
extern s32 D_801E8FA4[];
extern s32 D_801E8FEC[];
extern s32 D_801E8C9C[];
extern u8 D_801F0FE1[];
extern u8 D_80210219;
extern u8 D_80214EB8[];
extern u8 D_80214EB9;
extern s8 D_801F0E0E;
extern UnitLink D_801969B0[];
extern s8 D_801F0E0F;
extern u8 D_80214A66;
extern s32 D_80186FF0;
extern s32 D_801F1074;
extern s32 D_801F36CC;
extern s32 D_801F36C8;
extern float D_801F0D9C[];
extern u8 D_80214A61;
extern u8 D_80214A62;
extern u8 D_80214A63;
extern s8 D_801F1039[];
extern u8 D_801F1052[];
extern u16 D_801F1042[];
extern u8 D_80214A60;
extern s32 D_801EACC4;

static s32 D_801F0B10;
static s32 D_801F0B14;
static s32 D_801F0B18;

extern u8 D_801969BA[][11];
extern u8 D_80213780[];
extern MapBounds D_801F0D98;
extern u8 D_801969B9[][11];
extern s32 D_801F1070;
extern s32 D_801951A8;
extern MapRecord D_801951C8[];
extern UnitBank D_801910F0;
extern UnitBank g_map_unit_pool;
extern MapState D_801936E8;
extern MapState D_801F0D90;
extern CameraState D_80193B60;
extern CameraState *D_8018F58C;
extern s32 D_801F0CA4;
extern void *D_8018F504;
extern void *D_8018F508;
extern u8 D_801F0E10;
extern char D_801EE460[];
extern s16 D_801F36D0;
extern s32 D_801F0DE0[];
extern s8 D_801F3680;
extern s8 D_801F3674;
extern s8 D_801F0E11;
extern s8 D_801F0FDF[];
extern u8 D_8019EE40;
extern u8 D_801F0E07;
extern u16 D_801E7D62;
extern u8 D_801F105E[];
extern u8 D_801F1078[];
extern s32 D_801F36C0[];
extern States D_801F0E12[];
extern s8 D_801F0E13;
extern u16 *D_800E8108;

extern void func_00131050(void);
extern void stage_update_units_fatigue_and_recovery(void);
extern void func_0015DF10(u32);
extern void func_00105CC0(s32);
extern s32 func_00156F38(void *, s32 *, s32);
extern s32 func_00156E90(u8);
extern void func_0013109C(s32);
extern void os_inval_icache(void *, s32);
extern void os_inval_dcache(void *, s32);
extern void func_0002de50(u32, u8 *, u32);
extern void memset_00023780(void *, s32);
extern void func_0013A3D8(Q7Unit *, s32);
extern int func_801DD280(u32);
extern int func_801DD208(void);
extern f32 hypotf(f32, f32);
extern s32 func_00130794(void);
extern s32 func_0005c110(s32);
extern s32 func_801DD244(void);
extern void func_0005c090(s32, s32);
extern void func_00155290(u8, s32 *, u8, u8);
extern s32 func_00131660(void);
extern void func_00106F34(RuntimeUnit *);
extern void func_00109C04(void);
extern void func_00127E98(void *);
extern void func_0012896C(void *);
extern int func_0012E950(int);
extern int stage_map_check_cell_passable(float, float, int);
extern void func_00019e10(void);
extern void func_001495D4(void);
extern void func_00118D0C(struct RuntimeUnit *);
extern void *resource_free(void *);
extern void stage_prepare_battle_clash(s32, s32);
extern s32 func_0004813c(s32);
extern void func_80214F80(void);
extern s32 func_000f7e5c(s32, u8);
extern void func_0010D2B0(void);
extern s32 func_00108AA0(f32, f32, s32);

void func_0011D8D4(s32 arg0);

void func_0011B430(void)
{
    /* Retail reserves eight bytes above the outgoing argument area. */
    u32 frame_space[2];
    s32 index;
    MapLocation *site;
    if (!(D_801F365D & 2) && !D_801F3610) {
        func_001172B0();
        if (D_801F0DFC || D_801F0DE0[0]) return;
    }
    if (*D_800C4BDC & D_801F0CA0[15]) {
        D_801F105F[0] ^= 1;
        func_0015DF10(6);
    } else if ((*D_800C4BDC & D_801F0CA0[3]) && !D_801F3610) {
        if (D_801F365D & 2) D_801F365D &= ~2;
        else D_801F365D |= 2;
        func_0015DF10(0x2d6);
    }
    if (D_801AB850->speed == 0.0f && !D_801F3610) {
        if (*D_800C4BDC & D_801F0CA0[11]) {
            D_801F0DE0[0] = 3;
            D_801F0FE0 = 0;
            D_801F365D |= 1;
            func_0015DF10(6);
        } else if (*D_800C4BDC & D_801F0CA0[0]) {
            if (*D_801F0BB0[0] != -1 || D_801F0BA8[0] != -1) {
                func_00131050();
                D_801F0BB0[0] = func_0012DC0C(D_801F0BB0[0], 1);
                D_801F0DE0[0] = 7;
                D_801F0DF0 = 0;
                D_801F365D |= 1;
                index = 0;
                if (D_801F0BB0[0][0] != -1) {
                    do {
                        ++index;
                    } while (D_801F0BB0[0][index] != -1);
                }
                index += D_801F0BA8[0] != -1;
                D_801F0DF8[0] = index;
                site = D_801F0BA8[0] == -1 ? 0 : &D_801951B0[D_801F0BA8[0]];
                if (D_801F0DF8[0] >= 2) {
                    func_00131050();
                    func_00156F38(site, D_801F0BB0[0], -1);
                } else if (*D_801F0BB0[0] != -1) {
                    D_801F3658 = *D_801F0BB0[0];
                    func_0010D484(D_801F0BB4[0], D_801F0BB4[1], D_801F0BB4[2], D_8018F58C, 2);
                    D_801F3A30 = D_801F3658;
                } else {
                    D_801F3658 = -1;
                    func_0010D484(D_801F0BB4[0], D_801F0BB4[1], D_801F0BB4[2], D_8018F58C, 2);
                    D_801F3A30 = D_801F0BA8[0] + 100;
                }
                func_0015DF10(6);
            }
        } else if (*D_800C4BDC & (D_801F0CA0[10] | D_801F0CA0[2])) {
            D_801F0DE0[0] = 14;
            D_801F365D |= 1;
            func_00131050();
            func_00156E90(0);
        }
    }
    if (!(D_801F365D & 2) && !D_801F3610) {
        s32 steps = D_800E9C13 + 1;
        if (!steps) steps = 1;
        index = 0;
        if (steps != 0) {
            do {
                if (!D_801F105A) stage_update_units_fatigue_and_recovery();
                else if (!index) stage_update_units_fatigue_and_recovery();
                func_00105CC0(D_800E7AB9);
            } while (++index < steps);
        }
    }
}

void func_0011B83C(void)
{
    float point[3];
    MapUnit *unit;

    if (D_801F0DF8[0] >= 2) {
        if (D_80213780[0]) {
            switch (D_80213781) {
            case 0xff:
                D_801F3658 = -1;
                D_801F0DE0[0] = 0;
                D_801F0DE8[0] = 0;
                D_801F365D &= ~1;
                break;
            case 1:
                D_801F3658 = -1;
                func_0012EA80(D_801F0BA8[0], point);
                func_0010D484(point[0], point[1], point[2], D_8018F58C, 2);
                D_801F3A30 = D_801F0BA8[0] + 100;
                break;
            case 0:
                D_801F3658 = D_80213782;
                unit = g_map_unit_ptrs[D_801F3658];
                func_0010D484(unit->pos[0], unit->pos[1], unit->pos[2], D_8018F58C, 2);
                D_801F3A30 = D_801F3658;
                break;
            case 2:
                break;
            }
        }
    } else if (D_801F0BA8[0] != -1) {
        os_inval_icache(overlay_a_icache_text_start, overlay_a_icache_data_start - overlay_a_icache_text_start);
        os_inval_dcache(overlay_a_dcache_data_start, overlay_a_dcache_bss_start - overlay_a_dcache_data_start);
        func_0002de50((u32)overlay_a_dma_rom_start, overlay_a_dma_text_start,
            (u32)overlay_a_dma_rom_end - (u32)overlay_a_dma_rom_start);
        if (&overlay_a_bss_start[0] != &overlay_a_bss_end[0])
            memset_00023780(overlay_a_bss_start, overlay_a_bss_end - overlay_a_bss_start);
        func_0013109C((u16)D_801F0BA8[0]);
        D_801F0DF0 = 0;
        D_801F0DE0[0] = 10;
        D_801F365D |= 1;
    } else {
        D_801F3658 = *D_801F0BB0[0];
        if (D_801F3658 >= 30) {
            os_inval_icache(overlay_188b60_icache_text_start, overlay_188b60_icache_data_start - overlay_188b60_icache_text_start);
            os_inval_dcache(overlay_188b60_dcache_data_start, overlay_188b60_dcache_bss_start - overlay_188b60_dcache_data_start);
            func_0002de50((u32)overlay_188b60_dma_rom_start, overlay_188b60_dma_text_start,
                (u32)overlay_188b60_dma_rom_end - (u32)overlay_188b60_dma_rom_start);
            if (&overlay_188b60_bss_start[0] != &overlay_188b60_bss_end[0])
                memset_00023780(overlay_188b60_bss_start, overlay_188b60_bss_end - overlay_188b60_bss_start);
            D_801F0DE0[0] = 20;
            D_801F365D |= 1;
        }
        {
            s32 index = D_801F3658;
            D_801F0DE0[0] = 4;
            /* KMC barrier: preserves state store scheduling ahead of unit lookup. */
            do {} while (0);
            D_801F0FE1[0] = func_0012F530(g_map_unit_ptrs[index]);
        }
        D_801F0FE0 = 0;
        D_801F0FDF[0] = 0;
        D_801F0DEC = 0;
        D_801F0DF0 = 0;
        D_801F365D |= 1;
    }
}

#define FIELD(p, type, offset) (*(type *)((u32)(p) + (offset)))

void func_0011BB4C(void)
{
    s32 state = D_801F0DF8[0];
    MapUnit *unit;
    MapUnit *other;
    s32 *initial_pointer;
    s32 selected;
    s32 first_index;
    /* Retail reserves sixteen scratch bytes; only three coordinates are used. */
    f32 point[4];
    /* These exclusive paths share the real flag-mask and call-result phases.
     * Separate scalars change KMC GCC 2.7.2 register allocation. */
    s32 word_work;

    if (state == 0) {
        D_801F0DE0[0] = 1;
        D_801F365D &= 0xFE;
        return;
    }
    if (state != 1) {
        D_801F0DE0[0] = 8;
        return;
    }
    unit = g_map_unit_ptrs[D_801F3658];
    if (D_801F105E[0] == 0 && (first_index = D_801F0BA8[0]) != -1) {
        f32 scaled0, scaled1;
        u8 byte_state;
        u32 coordinate_offset, byte_index;
        selected = first_index;
        func_0012EA80_row(first_index, point);
        if (FIELD(unit, u8, 0x20) == 0 && FIELD(unit, s32, 0x74) == selected) {
            if (!(FIELD(unit, u32, 0) & 0x40))
                goto reset_unit;
            goto bit40;
        }
        scaled0 = (point[2] - D_801F0D9C[0]) * 64.0f / (D_801F0DA4 - D_801F0D9C[0]);
        scaled1 = (point[0] - D_801F0D98.min_x) * 64.0f / (D_801F0DA0 - D_801F0D98.min_x);
        D_801F36C4[FIELD(unit, u8, 0x20)] = ((s32)scaled0 << 6) + (s32)scaled1;
        byte_index = FIELD(unit, u8, 0x20);
        FIELD(unit, u8, 0xBD + byte_index) = selected - 128;
        coordinate_offset = FIELD(unit, u8, 0x20) * 12;
        FIELD(unit, f32, 0x28 + coordinate_offset) = point[0];
        coordinate_offset = FIELD(unit, u8, 0x20) * 12;
        FIELD(unit, f32, 0x2C + coordinate_offset) = point[1];
        coordinate_offset = FIELD(unit, u8, 0x20) * 12;
        FIELD(unit, f32, 0x30 + coordinate_offset) = point[2];
        ++FIELD(unit, u8, 0x20);
        byte_state = D_801F365D;
        word_work = ~4;
        FIELD(unit, u32, 0) = (FIELD(unit, u32, 0) & word_work) | 0x200;
        D_801F0DE0[0] = 1;
        D_801F365D = byte_state & 0xFE;
        return;
    }

    /* Cache the initial view; the append path later rereads the pointer object. */
    initial_pointer = D_801F0BB0[0];
    other = g_map_unit_ptrs[*initial_pointer];
    point[0] = other->pos[0];
    point[1] = other->pos[1];
    point[2] = other->pos[2];
    if (*initial_pointer != D_801F3658)
        goto append_other;
    if (FIELD(unit, u32, 0) & 0x40)
        goto bit40;
    selected = (u8)func_801E5730(unit);
    if (selected == 0)
        goto reset_unit;
    func_0011D8D4(0);
    if (D_800E9C16 == 2) {
        u32 source_byte;
        D_801F0DE0[0] = 45;
        D_801F0DE8[0] = 0;
        D_801F36D0 = 366;
        D_8018F500 = func_0012E7E8(unit);
        D_801F3680 = 14;
        D_801F365D |= 1;
        source_byte = FIELD(unit, u8, 4);
        D_801F0E04 = selected;
        D_801F0E00.slot = source_byte;
        func_00131050();
        word_work = func_801DCF90(unit);
        func_000ec838(0, (u16)((u16)D_801F36D0 + word_work), 160, 120, 160, 50,
                     D_80193BD1[D_801971F2[FIELD(unit, u8, 4) * 25] * 56], 0, 0);
        return;
    }
    if (D_800E9C16 == 1) {
        u32 source_byte;
        D_801F0DE0[0] = 9;
        D_801F0DE8[0] = 0;
        D_801F36D0 = 44;
        D_8018F500 = func_0012E7E8(unit);
        D_801F3680 = 14;
        D_801F3674 = 2;
        D_801F365D |= 1;
        source_byte = FIELD(unit, u8, 4);
        D_801F0E04 = selected;
        D_801F0E00.slot = source_byte;
        return;
    }
    func_0013A3D8((Q7Unit *)unit, FIELD(unit, u8, 0x7F));
    func_001072B8(unit);
    FIELD(unit, u8, 0x90) = 0;
    FIELD(unit, u8, 0x92) = 0;
    FIELD(unit, u8, 0x91) = 0;
    FIELD(unit, s32, 0x84) = -1;
    FIELD(unit, s32, 0x80) = -1;
    FIELD(unit, u32, 0) &= ~0x800000;
    return;

reset_unit:
    func_0011D8D4(0);
    return;

bit40:
    FIELD(unit, u8, 0xB5) = 0xFF;
    D_801F365D |= 1;
    D_801F0E00.slot = D_801F3658;
    D_801F0E04 = func_0012E968(unit);
    func_0011D8D4(0);
    return;

append_other:
    {
        f32 scaled0, scaled1;
        u32 byte_state;
        s32 picked;
        u32 coordinate_offset, byte_index;
        scaled0 = (other->pos[2] - D_801F0D9C[0]) * 64.0f / (D_801F0DA4 - D_801F0D9C[0]);
        scaled1 = (other->pos[0] - D_801F0D98.min_x) * 64.0f / (D_801F0DA0 - D_801F0D98.min_x);
        D_801F36C4[FIELD(unit, u8, 0x20)] = ((s32)scaled0 << 6) + (s32)scaled1;
        coordinate_offset = FIELD(unit, u8, 0x20) * 12;
        FIELD(unit, f32, 0x28 + coordinate_offset) = point[0];
        coordinate_offset = FIELD(unit, u8, 0x20) * 12;
        FIELD(unit, f32, 0x2C + coordinate_offset) = point[1];
        coordinate_offset = FIELD(unit, u8, 0x20) * 12;
        FIELD(unit, f32, 0x30 + coordinate_offset) = point[2];
        byte_index = FIELD(unit, u8, 0x20);
        FIELD(unit, u8, 0xBD + byte_index) = *D_801F0BB0[0] + 64;
        ++FIELD(unit, u8, 0x20);
        byte_state = D_801F365D;
        picked = *D_801F0BB0[0];
        FIELD(unit, u32, 0) = (FIELD(unit, u32, 0) | 4) & ~0x200;
        D_801F365D = byte_state & 0xFE;
        FIELD(unit, s32, 0x80) = picked;
        D_801F0DE0[0] = 1;
    }
}

#define COUNT(unit) FIELD(unit, u8, 0x20)
#define TERRAIN FIELD(unit, u8, 0xBD + COUNT(unit))
#define GRID(value, low, high, extent) (((value) - (low)) * (extent) / ((high) - (low)))
/* The camera call passes the third coordinate in an integer argument register. */
#define CURSOR_COMPONENT(symbol) (((CoordinateWord *)&(symbol))->value)

void func_0011C114(void)
{
    MapUnit *unit = g_map_unit_ptrs[D_801F3658];
    MapUnit *other;
    s32 selected, dialog_offset;
    void *camera;
    u32 flags, clear_mask;
    f32 point[4];
    f32 location[4];

    if (D_801F0DF8[0] == 0) {
        u32 point_offset;
        f32 row, column;
        u8 *indices, first, second;
        u8 **layers, *primary, *alternate, *cell, *terrain;

        D_801F0DE8[0] = 3;
        func_0010D484(CURSOR_COMPONENT(D_801F0DC8), CURSOR_COMPONENT(D_801F0DCC),
                      CURSOR_COMPONENT(D_801F0DD0), D_8018F58C, 24);
        D_801F36C4[COUNT(unit)] = D_801F0DF4;
        point_offset = COUNT(unit) * 12;
        FIELD(unit, f32, 0x28 + point_offset) = (*(float *)0x801F0DC8u);
        point_offset = COUNT(unit) * 12;
        FIELD(unit, f32, 0x30 + point_offset) = (*(float *)0x801F0DD0u);
        point_offset = COUNT(unit) * 12;
        FIELD(unit, f32, 0x2C + point_offset) = (*(float *)0x801F0DCCu);
        row = GRID(D_801F0DD0, D_801F0D9C[0], D_801F0DA4, 256.0f);
        column = GRID(D_801F0DC8, D_801F0D98.min_x, D_801F0DA0, 256.0f);
        indices = D_800E7AC2;
        first = *indices;
        second = D_800E7AC3;
        layers = (u8 **)((u32)indices - 0x32);
        primary = layers[first];
        alternate = layers[second];
        cell = primary + (((u32)(s32)row << 8) + (s32)column);
        terrain = (u8 *)unit + COUNT(unit) + 0xBD;
        *terrain = func_801DD280(*cell) ? alternate[D_801F0DF4] : *cell;
        if (D_801F0BA8[0] != -1) {
            func_0012EA80_row(D_801F0BA8[0], location);
            if (hypotf(D_801F0DC8 - location[0], D_801F0DD0 - location[2]) <
                D_801F3A38 * D_801EE410)
                TERRAIN = 15;
        } else if (TERRAIN == 15) {
            TERRAIN = func_801DD208() ? 11 : 3;
        }
        ++COUNT(unit);
        FIELD(unit, u32, 0) &= ~4;
        FIELD(unit, u32, 0) &= ~0x200;
        D_801F1077[COUNT(unit)] = 0;
        return;
    }

    D_801F365D |= 1;
    if (D_801F0DF8[0] == 1) {
        func_0010D484(CURSOR_COMPONENT(D_801F0DC8), CURSOR_COMPONENT(D_801F0DCC),
                      CURSOR_COMPONENT(D_801F0DD0), D_8018F58C, 24);
        return;
    }
    if (!D_80213780[0])
        return;
    switch (D_80213781) {
    case 255:
        D_801F0DE0[0] = 1;
        D_801F365D &= 0xFE;
        return;
    case 0:
        break;
    default:
        return;
    }
    other = g_map_unit_ptrs[D_80213782];
    point[0] = other->pos[0];
    point[1] = other->pos[1];
    point[2] = other->pos[2];
    if (D_80213782 != D_801F3658)
        goto append_other;
    if (FIELD(unit, u32, 0) & 0x40)
        goto bit40;
    selected = (u8)func_801E5730(unit);
    if (selected == 0)
        goto reset_unit;
    if (D_800E9C16 == 2) {
        u32 source_byte;
        D_801F0DE0[0] = 45;
        D_801F0DE8[0] = 0;
        D_801F36D0 = 366;
        D_8018F500 = func_0012E7E8(unit);
        D_801F3680 = 14;
        D_801F365D |= 1;
        source_byte = FIELD(unit, u8, 4);
        D_801F0E04 = selected;
        D_801F0E00.slot = source_byte;
        func_00131050();
        dialog_offset = func_801DCF90(unit);
        func_000ec838(0, (u16)((u16)D_801F36D0 + dialog_offset), 160, 120, 160, 50,
                     D_80193BD1[D_801971F2[FIELD(unit, u8, 4) * 25] * 56], 0, 0);
        return;
    }
    if (D_800E9C16 == 1) {
        u32 source_byte;
        D_801F0DE0[0] = 9;
        D_801F0DE8[0] = 0;
        D_801F36D0 = 44;
        D_8018F500 = func_0012E7E8(unit);
        D_801F3680 = 14;
        D_801F3674 = 2;
        D_801F365D |= 1;
        source_byte = FIELD(unit, u8, 4);
        D_801F0E04 = selected;
        D_801F0E00.slot = source_byte;
        return;
    }
    func_0013A3D8((Q7Unit *)unit, FIELD(unit, u8, 0x7F));
    func_001072B8(unit);
    FIELD(unit, u8, 0x90) = 0;
    FIELD(unit, u8, 0x92) = 0;
    FIELD(unit, u8, 0x91) = 0;
    FIELD(unit, s32, 0x84) = -1;
    FIELD(unit, s32, 0x80) = -1;
    FIELD(unit, u32, 0) &= ~0x800000;
    return;

reset_unit:
    func_0011D8D4(0);
    return;

bit40:
    FIELD(unit, u8, 0xB5) = 0xFF;
    D_801F365D |= 1;
    D_801F0E00.slot = D_801F3658;
    D_801F0E04 = func_0012E968(unit);
    func_0011D8D4(0);
    return;

append_other:
    {
        f32 grid_row, grid_column;
        s32 picked;
        u32 coordinate_offset, byte_index;

        grid_row = GRID(other->pos[2], D_801F0D9C[0], D_801F0DA4, 64.0f);
        grid_column = GRID(other->pos[0], D_801F0D98.min_x, D_801F0DA0, 64.0f);
        D_801F36C4[COUNT(unit)] = ((u32)(s32)grid_row << 6) + (s32)grid_column;
        coordinate_offset = COUNT(unit) * 12;
        FIELD(unit, f32, 0x28 + coordinate_offset) = point[0];
        coordinate_offset = COUNT(unit) * 12;
        FIELD(unit, f32, 0x2C + coordinate_offset) = point[1];
        coordinate_offset = COUNT(unit) * 12;
        FIELD(unit, f32, 0x30 + coordinate_offset) = point[2];
        byte_index = COUNT(unit);
        FIELD(unit, u8, 0xBD + byte_index) = ((struct { u8 id; } *)&D_80213782)->id + 64;
        ++COUNT(unit);
        picked = D_80213782;
        clear_mask = ~0x200u;
        flags = FIELD(unit, u32, 0) | 4;
        /* KMC barrier: preserves camera load scheduling between flag ops. */
        do {
            camera = D_8018F58C;
        } while (0);
        flags &= clear_mask;
        FIELD(unit, u32, 0) = flags;
        FIELD(unit, s32, 0x80) = picked;
        D_801F0DE0[0] = 1;
        D_801F0DE8[0] = 3;
        {
            u32 last_point_offset = (COUNT(unit) - 1) * 12;
            func_0010D484(FIELD(unit, f32, 0x28 + last_point_offset),
                          FIELD(unit, f32, 0x2C + last_point_offset),
                          FIELD(unit, f32, 0x30 + last_point_offset), camera, 24);
        }
    }
    D_801F0DF8[0] = 0;
    D_801F3600 = 1;
    D_801F1077[COUNT(unit)] = 0;
}

s32 func_0011C874(u32 *u) {
    u8 v;
    if (!(*u & 0x40)) {
        v = ((u8 *)u)[4];
    } else {
        v = D_801969BA[func_0012E968(u)][0];
    }
    return v == 0;
}

#define MEMBER_NUMBER(unit) D_801969B0[func_0012E968(unit)].unit_number
#define MEMBER_UNIT(unit) g_map_unit_ptrs[MEMBER_NUMBER(unit)]
#define ENTRY D_801F3A70[input_index + adjustment]
#define COPY_ENTRY(src) bcopy((src), &ENTRY, sizeof(ENTRY))
#define APPEND_ENTRY(src) do { \
    COPY_ENTRY(src); \
    ENTRY.index = input_index + adjustment; \
    ++adjustment; \
} while (0)
#define LOCATION_FLAGS D_801951B0[location].flags

s32 func_0011C8C8(void)
{
    /* The return value is the word at sp+0x14 in the retail 0x58-byte frame. */
    struct { s32 reserved0, value, reserved8[3]; } reply;
    s32 selected_second_command = 2;
    /* This work value holds the command, then the matching-unit flags. */
    s32 command_flags;
    MenuEntry *standard = D_801E89A8;
    s32 *commands = 0;
    MapUnit *unit;
    s32 input_index, adjustment, location;
    MapUnit *other;
    MenuEntry *entries;
    u8 selection;

    D_80210219 = 17;
    reply.value = 0;
    D_801F365D |= 1;
    unit = g_map_unit_ptrs[D_801F3658];
    switch (*D_801F0FE1) {
    case 2: commands = D_801E8CD0; break;
    case 3: commands = D_801E8D14; break;
    case 4: commands = D_801E8D74; break;
    case 5: commands = D_801E8DC4; break;
    case 6: commands = D_801E8DFC; break;
    case 9: commands = D_801E8CF4; break;
    case 8:
        if (func_00130794()) commands = D_801E8FC8;
        else if (func_0005c110(17)) commands = D_801E8FEC;
        else commands = D_801E8FA4;
        break;
    case 1:
    case 7: commands = D_801E8C9C; break;
    case 0: func_00023940(D_801EE418); break;
    }

    location = -1;
    input_index = 0;
    adjustment = 0;
    for (; commands[input_index] != -1; ++input_index) {
        if (commands[input_index] == 10) {
            if (!(unit->flags & 0x40)) {
                COPY_ENTRY(D_801E8C78);
                ENTRY.index = input_index + adjustment;
                if (((unit->flags & 0x42) == 2 && unit->field_20) ||
                    ((unit->flags & 0x40) && (MEMBER_UNIT(unit)->flags & 2))) {
                    ++adjustment;
                    COPY_ENTRY(&D_801E8690[commands[input_index]]);
                }
            } else {
                MapUnit *member = MEMBER_UNIT(unit);
                if (!(member->flags & 2)) { --adjustment; continue; }
                if (!member->field_20) { --adjustment; continue; }
                COPY_ENTRY(&D_801E8690[commands[input_index]]);
            }
        } else {
            command_flags = commands[input_index];
            if (command_flags == 11) {
                int skip;
                if (!(unit->flags & 0x40)) skip = unit->squad_index == 0;
                else skip = MEMBER_NUMBER(unit) == 0;
                if (skip) { --adjustment; continue; }
            }
            if (commands[input_index] == 18 && (unit->flags & 0x20000)) {
                --adjustment;
                continue;
            }
            if (commands[input_index] == 12 || commands[input_index] == 13) {
                --adjustment;
                continue;
            }
            COPY_ENTRY(&D_801E8690[commands[input_index]]);
        }

        if ((ENTRY.index == 39) & (location == -1)) {
            if (!(unit->flags & 2) && func_0012DA10(unit) && !func_0012DA9C(unit)) {
                if (!(unit->flags & 0x40)) location = unit->location;
                else {
                    other = MEMBER_UNIT(unit);
                    location = (other->flags & 2) ? -1 : other->location;
                }
            }
            if (location != -1 && !(unit->flags & 0x20000)) {
                if (func_801DD244() && !(LOCATION_FLAGS & 6)) {
disabled_entry:
                    COPY_ENTRY(D_801E89F0);
                    ENTRY.field0C = -1;
                    ENTRY.index = input_index + adjustment;
                    ENTRY.kind = 0;
                    ENTRY.field08 = 0;
                    ENTRY.field10 = -1;
                    ++adjustment;
                } else {
                    s32 i;
                    command_flags = 0;
                    for (i = 0; i < 30; ++i) {
                        other = g_map_unit_ptrs[i];
                        if (unit->squad_index != i && (other->flags & 1) && (other->flags & 0x12) == 0x10) {
                            s32 other_location;
                            if (!(other->flags & 0x40)) other_location = other->location;
                            else other_location = MEMBER_UNIT(other)->location;
                            if (other_location != location) continue;
                            command_flags |= 1;
                            if ((unit->flags & 0x80) &&
                                (!(other->flags & 0x40) || func_0012E968(other) == func_0012E968(unit))) {
                                command_flags |= 4;
                            }
                        }
                    }
                    if (func_801DD244() && !command_flags) {
                        func_0005c090(30, 1);
                        goto disabled_entry;
                    } else {
                        APPEND_ENTRY(standard);
                        if (!func_801DD244()) APPEND_ENTRY(&standard[1]);
                        COPY_ENTRY(&standard[2]);
                        ENTRY.index = input_index + adjustment;
                        ++adjustment;
                        if (LOCATION_FLAGS & 0x100) { APPEND_ENTRY(&standard[3]); }
                        else if (LOCATION_FLAGS & 0x200) { APPEND_ENTRY(&standard[4]); }
                        if (command_flags) {
                            s32 first_slot = input_index + adjustment;
                            s32 next_slot;
                            bcopy(D_801E8A80, &D_801F3A70[first_slot], sizeof(ENTRY));
                            ++adjustment;
                            next_slot = input_index + adjustment;
                            D_801F3A70[first_slot].index = first_slot;
                            bcopy(&D_801E8A80[1], &D_801F3A70[next_slot], sizeof(ENTRY));
                            D_801F3A70[next_slot].index = next_slot;
                            ++adjustment;
                            if (command_flags & 4) APPEND_ENTRY(&D_801E8A80[2]);
                        }
                    }
                }
                /* Keep this command at the cursor while inserting entries. */
                --input_index;
                continue;
            }
            if (func_0012DA10(unit) && !func_0012DA9C(unit)) {
                if (unit->flags & 0x20000) COPY_ENTRY(D_801E8864);
                else COPY_ENTRY(D_801E8840);
                ENTRY.index = input_index + adjustment;
                ++adjustment;
                --input_index;
                if (location == -1) location = 0;
                continue;
            }
        }
        ENTRY.index = input_index + adjustment;
        if (ENTRY.kind == -1) ENTRY.index = -1;
    }
    entries = D_801F3A70;
    if (*D_801F0FE1 == 7) entries = D_801E8E60;
    if (!D_801F0E0E) {
        func_00131050();
        func_00155290(1, (s32 *)entries, D_801F0FE0, D_801F0FDF[0]);
        D_801F0E0E = 1;
    } else {
        /* The low byte of the adjacent menu-state pair is the observed selection. */
        selection = D_80214EB8[1];
        if ((selection & 255) == 255) {
            D_801F0E0E = 0;
            D_801F3658 = -1;
            D_801F0DE0[0] = 0;
            D_801F0DE8[0] = 0;
            D_801F365D &= ~1;
            func_0005c090(30, 0);
        } else if (!(selection & 128)) {
            s32 chosen = D_80214EB9;
            D_801F0E0E = 0;
            /* KMC keeps the menu base first in the indexed callback address. */
            (*(MenuAction *)((u32)&entries->select - (0U - (u32)chosen * sizeof(*entries))))();
            if (*D_801F0FE1 == 8 && D_80214EB9 == 1) {
                reply.value = selected_second_command;
            }
        }
    }
    return reply.value;
}

s32 func_0011D3B8(void)
{
    s32 result = 0;
    s8 *phase;
    phase = &D_801F0E0F;
    if (*phase == 0) {
        s32 *list;
        s32 count;
        if (func_00130794())
            list = D_801E8FC8;
        else if (func_0005c110(17))
            list = D_801E8FEC;
        else
            list = D_801E8FA4;
        count = 0;
        /* Slot 0x29 is conditional. Each accepted descriptor occupies 0x24 bytes. */
        if (*list != -1) {
            s32 pos = 0;
            do {
                if (list[pos] != 0x29 || func_00131660()) {
                    memcpy(&D_801E8690[list[pos]], &D_801F3A70[count], sizeof(MenuEntry));
                    D_801F3A70[count].index = count;
                    if (D_801F3A70[count].kind == -1)
                        D_801F3A70[count].index = -1;
                    ++count;
                }
                ++pos;
            } while (list[pos] != -1);
        }
        func_00131050();
        func_00155290(1, (s32 *)D_801F3A70, D_801F0FE0, 0);
        *phase = 1;
    } else {
        u32 selected = D_80214EB9;
        if ((u8)selected == 0xFF) {
            *phase = 0;
            D_801F3658 = -1;
            D_801F0DE0[0] = 0;
            D_801F0DE8[0] = 0;
            D_80214A66 = 0;
            D_801F365D &= ~1;
        } else if (!(selected & 0x80)) {
            *phase = 0;
            D_801F3A70[(u8)selected].select();
            if ((D_80186FF0 == 2) | (D_80186FF0 == -1))
                result = D_80186FF0;
        }
    }
    return result;
}

#undef FIELD
#define FIELD(type, off) (*(type *)((u8 *)unit + (off)))
/* The retail code addresses all four map bounds from the z minimum. */
#define MIN_X (*(float *)((u32)D_801F0D9C - sizeof(float)))
#define MIN_Z D_801F0D9C[0]
#define MAX_X D_801F0D9C[1]
#define MAX_Z D_801F0D9C[2]

static __inline__ void clear_route_flags(MapUnit *unit)
{
    u32 flags, masked;
    {
        u32 entry_flags = FIELD(u32, 0);
        u32 active = 4;
        if ((entry_flags & 0x204) == active)
            FIELD(u32, 0) = entry_flags | 4;
        flags = FIELD(u32, 0);
        masked = flags & ~0x200;
        FIELD(u32, 0) = masked;
        if ((flags & active) != active)
            FIELD(u32, 0) = masked & ~4;
        flags = FIELD(u32, 0);
        masked = flags & ~0x200;
        FIELD(u32, 0) = masked;
        if ((flags & active) != active)
            FIELD(s32, 0x80) = -1;
    }
}

void func_0011D5EC(s32 restore)
{
    MapUnit *unit = g_map_unit_ptrs[D_801F3658];
    s32 i;
    u32 flags;
    /* Additional stack space in the retail frame. */
    volatile u8 frame_padding[16];
    u8 previous;
    u32 masked;
    u8 mode_flags;
    func_00109C04();
    func_001072B8(unit);
    flags = FIELD(u32, 0);
    if (flags & 0x2000) {
        masked = ~0x2000;
        masked &= flags;
        FIELD(volatile u32, 0) = masked;
        previous = FIELD(volatile u8, 0x98);
        FIELD(u8, 0x98) = 0;
        masked = -1;
        FIELD(s32, 0x84) = masked;
        FIELD(u8, 0x91) = previous;
        FIELD(float, 0x9C) = -1.0f;
    }
    D_801F36C4[0] = D_801F36C8 = D_801F36CC = -1;
    FIELD(s32, 0x24) = 1;
    for (i = 0; i < FIELD(u8, 0x20); i++) {
        u8 *cell = (u8 *)unit + i * 4;
        u8 *point = (u8 *)unit + i * 12;

        s32 row = (s32)((*(float *)(point + 0x30) - MIN_Z) * 64.0f / (MAX_Z - MIN_Z));
        s32 col = (s32)((*(float *)(point + 0x28) - MIN_X) * 64.0f / (MAX_X - MIN_X));
        *(s32 *)(cell + 0x58) = row * 64 + col;
    }
    func_00106F34((RuntimeUnit *)unit);
    {
        u32 route_flags;
        mode_flags = D_801F365D;
        D_801F0DE8[0] = 0;
        D_801F0DE0[0] = 0;
        route_flags = FIELD(u32, 0);
        FIELD(s32, 0x6C) = 1;
        D_801F365D = mode_flags & ~1;
        FIELD(u32, 0) = route_flags | 2;
    }
    if (restore) {
        FIELD(u8, 0x90) = D_80214A61;
        FIELD(u8, 0x91) = D_80214A62;
        FIELD(u8, 0x92) = D_80214A63;
    }
    FIELD(u8, 0x98) = 0;
    D_801F3658 = -1;
    D_801F1074 = -1;
    FIELD(float, 0x9C) = -1.0f;
    if (FIELD(u8, 0x91) == 1)
        func_00127E98(unit);
    else if (FIELD(u8, 0x91) == 2)
        func_0012896C(unit);
    if (FIELD(u32, 0) & 0x80)
        FIELD(s32, 0x88) = 0;
    clear_route_flags(unit);
    D_80210219 = 0x11;
    FIELD(s32, 0x84) = -1;
    FIELD(u32, 0) &= ~0x800000;
    for (i = 0; i < 8; ++i)
        if (D_801F1039[i] == FIELD(u8, 4))
            break;
    if (i != 8) {
        D_801F1039[i] = -1;
        D_801F1042[i] = 0xFFFF;
        D_801F1052[i] = 0;
    }
}

#undef FIELD
#define FIELD(p, type, offset) (*(type *)((u8 *)(p) + (offset)))

static __inline__ u32 clear_flag(u32 value, u32 flag)
{
    return value & ~flag;
}

void func_0011D8D4(s32 arg0)
{
    MapUnit *unit = g_map_unit_ptrs[D_801F3658];
    u32 previous;
    u32 flags;
    f32 x, y, z;
    s32 word_work;
    /* Preserve the observed 48-byte frame without adding instructions. */
    volatile u8 frame_pad[16];
    u32 first_flags;
    u32 state;
    s32 word74;
    f32 negative;
    s32 reset_value;
    u8 byte98;

    func_00109C04();
    func_001072B8(unit);
    first_flags = FIELD(unit, u32, 0);
    /* The real intervening byte and predicate phases keep the two sentinel
     * materializations separate in KMC GCC 2.7.2. */
    reset_value = -1;
    FIELD(unit, s32, 0x84) = reset_value;
    if (first_flags & 0x2000) {
        /* Reuse the later word-copy temporary through the mask constant and
         * its result; separate temporaries change the first register choices. */
        word_work = ~0x2000;
        word_work &= first_flags;
        /* These ordered accesses retain clear-before-byte-copy scheduling. */
        FIELD(unit, volatile u32, 0) = word_work;
        byte98 = FIELD(unit, volatile u8, 0x98);
        unit->byte_98 = 0;
        FIELD(unit, s32, 0x84) = reset_value;
        reset_value = byte98;
        FIELD(unit, u8, 0x91) = (u8)reset_value;
        FIELD(unit, f32, 0x9C) = -1.0f;
    }
    reset_value = arg0;
    if (reset_value != 0)
        FIELD(unit, u8, 0x92) = D_80214A63;
    state = D_801F365D;
    negative = -1.0f;
    D_801F0DE8[0] = 0;
    D_801F0DE0[0] = 0;
    previous = FIELD(unit, u32, 0);
    word74 = unit->location;
    /* The real intervening byte and predicate phases keep the two sentinel
     * materializations separate in KMC GCC 2.7.2. */
    reset_value = -1;
    D_801F3658 = reset_value;
    D_801F1074 = reset_value;
    FIELD(unit, s32, 0x6C) = 0;
    D_801F365D = state & 0xFE;
    flags = clear_flag(clear_flag(clear_flag(previous, 2), 4), 0x200);
    unit->field_20 = 0;
    FIELD(unit, u8, 0x98) = 0;
    unit->float_9c = negative;
    FIELD(unit, u32, 0) = flags;
    if (word74 != reset_value && FIELD(unit, u8, 0x92) == 0 &&
        (!(previous & 0x40) || FIELD(unit, u8, 0x91) == 0)) {
        /* Keep the three float reads before the word read. With ordinary
         * reads GCC hoists the reused word temporary ahead of them. */
        x = FIELD(unit, volatile f32, 0x08);
        y = FIELD(unit, volatile f32, 0x0C);
        z = FIELD(unit, volatile f32, 0x10);
        word_work = FIELD(unit, volatile s32, 0x14);
        FIELD(unit, u32, 0) = flags | 0x800000;
        unit->dest_pos[0] = x;
        unit->dest_pos[1] = y;
        unit->dest_pos[2] = z;
        unit->home_tile = word_work;
    }
    D_80210219 = 0x11;
}

static void func_0011DA44(s32 *state)
{
    s32 restore = 0;

    if (*state == 1) {
        if (D_80214A60 == 1) {
            func_0011D5EC(1);
            *state = 0;
        } else if (D_80214A60 == 2) {
            D_801F0DE0[0] = 1;
            D_801F365D &= ~1;
            *state = 0;
            restore = 1;
        }
    } else if (*state == 2) {
        if (D_80214A60 == 1) {
            func_0011D8D4(1);
            *state = 0;
        } else if (D_80214A60 == 2) {
            D_801F0DE0[0] = 1;
            D_801F365D &= ~1;
            *state = 0;
            restore = 1;
        }
    }

    if (restore && D_801EACC4) {
        D_801EACC4 = 0;
        D_801F36C4[0] = D_801F0B10;
        D_801F36C8 = D_801F0B14;
        D_801F36CC = D_801F0B18;
    }
}

#define MAP_SELECTED_SLOT_ADDRESS ((s32 *)0x801F0E00u)
#define UNIT_ID(arg) D_801969BA[(arg) & 0x7F][0]
#define SELECT_UNIT(id) g_map_unit_ptrs[func_0012E950(id)]
#define PROJECT(scale) { \
    row = z; \
    column = x; \
    row -= D_801F0D98.min_z; \
    row *= scale; \
    row /= D_801F0D98.max_z - D_801F0D98.min_z; \
    column -= D_801F0D98.min_x; \
    column *= scale; \
    column /= D_801F0D98.max_x - D_801F0D98.min_x; \
}
#define CELL_INDEX(bits) (((u32)(s32)row << (bits)) + (s32)column)
#define POSITION_CAMERA(unit) func_0010D484((unit)->pos[0], (unit)->pos[1], (unit)->pos[2], D_8018F58C, 25)

void func_0011DB44(s32 *pending)
{
    MapUnit *unit, *other;
    u8 *request;
    float position[3];
    float x, y, z, row, column;
    u8 *indices;
    u32 first, second;
    u8 **layers, *primary, *alternate, *cell, *unit_cell;
    u32 point_offset;
    s32 slot;
    u8 id;
    int terrain;

    request = D_80213780;
    if (!request[0])
        return;
    D_801F0DE0[0] = 1;
    D_801F0DE8[0] = 1;
    *pending = 0;
    switch (D_80213781) {
    case 0:
        slot = func_0012E950(D_80213782);
        unit = g_map_unit_ptrs[slot];
        D_801F0E00.slot = slot;
        x = unit->pos[0];
        y = unit->pos[1];
        z = unit->pos[2];
        break;
    case 1:
        func_0012EA80(D_80213782, position);
        x = position[0];
        y = position[1];
        z = position[2];
        D_801F0E00.slot = -1;
        break;
    case 2:
        slot = func_0012E950(UNIT_ID(D_80213782));
        unit = g_map_unit_ptrs[slot];
        D_801F0E00.slot = slot;
        x = unit->pos[0];
        y = unit->pos[1];
        z = unit->pos[2];
        break;
    default:
        D_801F365D &= ~1;
        if (g_map_unit_ptrs[D_801F3658]->field_20 == 3)
            D_801F0DE8[0] = 3;
        return;
    }
    unit = g_map_unit_ptrs[D_801F3658];
    if (stage_map_check_cell_passable(x, z, D_801F3658) >= 0 && unit->field_20 < 3 &&
        (unit->flags & 0x204) != 4) {
        PROJECT(64.0f);
        indices = D_800E7AC2;
        first = *indices;
        second = D_800E7AC3;
        indices = (u8 *)((u32)indices - 0x32);
        layers = (u8 **)indices;
        primary = layers[first];
        alternate = layers[second];
        D_801F36C4[unit->field_20] = CELL_INDEX(6);
        point_offset = unit->field_20 * 12;
        *(float *)((u32)unit + point_offset + 0x28) = x;
        point_offset = unit->field_20 * 12;
        *(float *)((u32)unit + point_offset + 0x2C) = y;
        point_offset = unit->field_20 * 12;
        *(float *)((u32)unit + point_offset + 0x30) = z;
        terrain = *MAP_SELECTED_SLOT_ADDRESS;
        if (terrain >= 0) {
            int use_location_flag = 0;
            MapUnit *selected_unit;
            other = g_map_unit_ptrs[terrain];
            if (!(other->flags & 8)) {
                int use_location = 0;
                selected_unit = other;
                if (D_801F105E[0] == 1) {
                    unit->flags = (unit->flags | 4) & ~0x200;
                    terrain += 0x40;
                    unit->words_7c[1] = D_801F0E00.slot;
                } else {
                    float column, row;
                    PROJECT(256.0f);
                    cell = primary + CELL_INDEX(8);
                    terrain = func_801DD280(*cell) ? alternate[D_801F36C4[unit->field_20]] : *cell;
                    if (selected_unit->location != -1) {
                        terrain = 15;
                        if (!D_801F105E[0]) {
                            terrain = selected_unit->location - 0x80;
                            use_location = 1;
                        }
                    }
                    if (use_location)
                        unit->flags = (unit->flags & ~4) | 0x200;
                }
                unit->bytes_bb[2 + (unit->field_20)] = terrain;
            } else {
                float column, row;
                selected_unit = other;
                PROJECT(256.0f);
                unit_cell = primary + CELL_INDEX(8);
                unit->bytes_bb[2 + (unit->field_20)] = func_801DD280(*unit_cell)
                    ? alternate[D_801F36C4[unit->field_20]] : *unit_cell;
                if (selected_unit->location != -1) {
                    terrain = 15;
                    if (!D_801F105E[0]) {
                        terrain = selected_unit->location - 0x80;
                        use_location_flag = 1;
                    }
                    unit->bytes_bb[2 + (unit->field_20)] = terrain;
                }
                unit->flags &= ~4;
                unit->flags &= ~0x200;
                if (use_location_flag)
                    unit->flags |= 0x200;
            }
        } else {
            terrain = 15;
            if (!D_801F105E[0])
                terrain = request[2] - 0x80;
            unit->bytes_bb[2 + (unit->field_20)] = terrain;
            unit->flags = (unit->flags & ~4) | 0x200;
        }
        unit->field_20++;
        D_801F0DE0[0] = 1;
        D_801F0DE8[0] = 1;
        D_801F3600 = 1;
        D_801F365D &= ~1;
    } else {
        D_801F0DE0[0] = 1;
        D_801F0DE8[0] = 3;
        D_801F365D &= ~1;
    }
    switch (request[1]) {
    case 0:
        id = request[2];
        goto position_unit_camera;
    case 1:
        func_0012EA80(request[2], position);
        func_0010D484(position[0], position[1], position[2], D_8018F58C, 25);
        break;
    case 2:
        id = UNIT_ID(request[2]);
position_unit_camera:
        unit = SELECT_UNIT(id);
        POSITION_CAMERA(unit);
        break;
    }
}

void func_0011E1E4(void)
{
    s32 i;
    func_00019e10();
    for (i = 0; i < g_map_unit_active_count; i++) {
        MapUnit *unit = g_map_unit_ptrs[i];
        if (!(unit->flags & 0x10)) {
            unit->flags &= ~1;
            func_001072B8(unit);
        } else if ((unit->flags & 0x39) == 0x19) {
            func_00118D0C((void *)unit);
            unit->flags &= ~1;
            unit->flags |= 0x20;
            func_00129918(unit);
            unit->flags &= ~0x200000;
            if (unit->flags & 0x80)
                D_801969B9[func_0012E968(unit)][0] &= ~4;
        } else {
            func_001072B8(unit);
        }
        if (unit->runtime_a0[2]) {
            resource_free((void *)unit->runtime_a0[2]);
            unit->runtime_a0[2] = 0;
        }
        if (unit->flags & 0x04000000)
            unit->flags &= ~0x04000000;
    }
    if (D_801F0BB0[0]) {
        resource_free(D_801F0BB0[0]);
        D_801F0BB0[0] = 0;
    }
    for (i = 0; i < D_801F1070; i++) {
        if (D_801951C8[i].allocation) {
            resource_free(D_801951C8[i].allocation);
            D_801951C8[i].allocation = 0;
        }
    }
    func_001495D4();
    memset_00023780(&D_801910F0, sizeof(D_801910F0));
    memset_00023780(&D_801936E8, sizeof(D_801936E8));
    memset_00023780(&D_801951A8, sizeof(D_801951A8));
    memset_00023780(&D_80193B60, sizeof(D_80193B60));
    D_801910F0 = g_map_unit_pool;
    D_801936E8 = D_801F0D90;
    D_801951A8 = g_map_unit_active_count;
    D_80193B60 = *D_8018F58C;
    memset_00023780(&g_map_unit_pool, sizeof(g_map_unit_pool));
    memset_00023780(&D_801F0D90, sizeof(D_801F0D90));
    memset_00023780(&g_map_unit_active_count, sizeof(g_map_unit_active_count));
    memset_00023780(D_8018F58C, sizeof(*D_8018F58C));
    D_80186FF0 = 1;
    func_0005c090(0x24, 0);
}

s32 func_0011E514(void)
{
    MapUnit *unit;
    u8 *state = &D_801F0E10;
    void *first, *second, *third;
    s32 result;
    stage_prepare_battle_clash(D_801F0E00.slot, D_801F0E04);
    unit = g_map_unit_ptrs[D_801F0E00.slot];
    if (D_801F36D0 == -1) {
        func_00023940(D_801EE460);
        for (;;) {
        }
    }
    first = D_8018F500;
    second = D_8018F504;
    third = D_8018F508;
    if (D_801F0CA4 == 0x2E && D_800E9C16 == 2 && func_0012DA10(unit) && !func_0012DA9C(unit)) {
        result = 0;
        if (func_000ec9ec(0) & 1) {
            result = 1;
            *state = 0;
            if (func_0004813c(8)) {
                D_80186FF0 = 1;
                D_801F0DE0[0] = 0;
                D_801F365D &= ~1;
                result = 3;
            }
        }
    } else if (func_801DD2B0(unit) || D_801F0CA4 == 0x2E || !func_0012DA10(unit) ||
               func_0012DA9C(unit)) {
        u8 choice;
        choice = func_00134830(D_801F36D0, first, second, third, 2, -1);
        result = 0;
        if ((choice == 1) | (choice == 3)) {
            *state = 0;
            result = 1;
            if (func_0004813c(8)) {
                D_80186FF0 = 1;
                D_801F0DE0[0] = 0;
                *state = 0;
                D_801F365D &= ~1;
                result = 3;
            }
        }
    } else {
        result = 0;
        func_80214F80();
        if (func_000ec9ec(0) & 1) {
            result = 1;
            *state = 0;
            if (func_0004813c(8)) {
                D_80186FF0 = 1;
                D_801F0DE0[0] = 0;
                *state = 0;
                D_801F365D &= ~1;
                result = 3;
            }
        }
    }
    return result;
}

#define DIALOG_FIELDS(unit) ((UnitDialogFields *)(unit))
#define FLAGS(u) ((u)->flags)
#define LINKS(u) ((u)->word_78)
/* Both expressions address the selection word eight bytes after the command.
 * Keeping the two offsets distinct lets KMC share the command's base register. */
#define INITIAL_SELECTION(state) (((DialogStateWord *)(~(~(u32)(state) - 1U) + 7U))->value)
#define REOPENED_SELECTION(state) (((DialogStateWord *)(-(-(u32)(state) - 8U)))->value)
#define CLOSE_DIALOG() \
    { \
        *dialog_active = 0; \
        D_801F36D0 = -1; \
        D_801F3680 = -1; \
    }
#define DIALOG_FINISHED ((response == 1) | (response == 3))
#define MENU_UNIT() g_map_unit_ptrs[D_801F3658]
#define RESTORE_MENU() \
    { \
        MapUnit *selected; \
        *dialog_active = 0; \
        D_801F0DE0[0] = 4; \
        selected = MENU_UNIT(); \
        D_801F36D0 = -1; \
        D_801F3680 = -1; \
        D_801F0FE1[0] = func_0012F530(selected); \
    }
#define FOLLOW_MEMBER() \
    { \
        if (FLAGS(unit) & 0x40) { \
            D_801F3658 = D_801F1074; \
            unit = units[D_801F1074]; \
            D_801F1074 = -1; \
        } \
    }
#define CLEAR_UNIT_LINK(u) \
    { \
        if (LINKS(u) & 16) { \
            LINKS(units[DIALOG_FIELDS(u)->linked_index]) &= ~16; \
            LINKS(u) &= ~16; \
        } \
    }

s32 func_0011E750(void)
{
    void *dialog_arg0 = D_8018F500, *dialog_arg1 = D_8018F504;
    s32 dialog_id = D_801F36D0;
    void *dialog_arg2 = D_8018F508;
    s8 *dialog_active = &D_801F0E11;
    u8 response;
    s32 menu_choice;
    MapUnit *unit, **units;

    float position[8];

    switch (dialog_id) {
    case 0x1d:
    case 0x1e:
    case 0x23:
    case 0x2f:
    case 0x35:
    case 0x7c:
    case 0x7d:
    case 0x80:
        response = func_001349BC(D_801F36D0, dialog_arg0, dialog_arg1, dialog_arg2, 0, D_801F3674, -1);
        break;
    default:
        response = func_00134830(D_801F36D0, dialog_arg0, dialog_arg1, dialog_arg2, D_801F3674, -1);
        break;
    }
    if (D_801F3680 < 0) {
        if (D_801F3680 == -4) {
            if (response == 1) {
                if (D_8019EE40 == 0) {
                    D_801F0DE0[0] = 0;
                    D_801F0DE8[0] = 0;
                    *dialog_active = 0;
                    unit = g_map_unit_ptrs[D_801F0E00.slot];
                    units = g_map_unit_ptrs;
                    D_801F36D0 = -1;
                    D_801F3680 = -1;
                    D_801F365D &= ~1;
                    if (!(FLAGS(unit) & 0x40))
                        FLAGS(unit) &= ~0x20;
                    else {
                        s32 group = func_0012E968(unit);
                        s32 slot;
                        u8 *entries = D_801969BA[group];
                        for (slot = 0; slot < 5; slot++) {
                            s32 entry = entries[slot];
                            if (entry != 255)
                                FLAGS(g_map_unit_ptrs[func_0012E950(entry)]) &= ~0x20;
                        }
                    }
                } else if (D_8019EE40 == 1) {
                    D_801F36D0 = -1;
                    D_801F0DE0[0] = 0;
                    D_801F0DE8[0] = 0;
                    D_801F3680 = -1;
                    *dialog_active = 0;
                    D_801F365D &= ~1;
                }
            } else if (response == 3) {
                D_801F36D0 = -1;
                D_801F0DE0[0] = 0;
                D_801F0DE8[0] = 0;
                D_801F3680 = -1;
                *dialog_active = 0;
                D_801F365D &= ~1;
            }
        } else if (DIALOG_FINISHED) {
            s32 *state = &D_801F0DE0[0];
            *dialog_active = 0;
            D_801F3680 = -1;
            ((DialogStateWord *)state)->value = 0;
            D_801F3658 = -1;
            INITIAL_SELECTION(state) = 0;
            D_801F365D &= ~1;
            if (D_801F36D0 == 0x33)
                D_801F0DFC = 0;
            if ((u16)(D_801F36D0 - 8) < 2U) {
                state[0] = 3;
                REOPENED_SELECTION(state) = 0;
                D_801F365D |= 1;
                D_801F0FE0 = 0;
            }
            D_801F36D0 = -1;
        }
    } else {
        switch (D_801F3680) {
        case 1:
            if (DIALOG_FINISHED) {
                MapUnit *unit;
                unit = g_map_unit_ptrs[D_801F0E00.slot];
                *dialog_active = 0;
                D_801F0DE0[0] = 0;
                D_801F0DE8[0] = 0;
                D_801F36D0 = -1;
                D_801F3680 = -1;
                LINKS(unit) &= ~1;
                ((DialogStateWord *)&D_801F0DFC)->value = 0;
                if (response == 1 && D_8019EE40 == 0) {
                    D_801F3658 = D_801F0E00.slot;
                    func_0010D484(unit->pos[0], unit->pos[1], unit->pos[2], D_8018F58C, 1);
                } else if (response == 3 || (response == 1 && D_8019EE40 == 1))
                    D_801F365D &= ~1;
                if (unit->location != -1 && !(DIALOG_FIELDS(unit)->state_bits & 0xFFFF00)) {
                    FLAGS(unit) |= 0x800000;
                    unit->dest_pos[0] = unit->pos[0];
                    unit->dest_pos[1] = unit->pos[1];
                    unit->dest_pos[2] = unit->pos[2];
                    unit->home_tile = unit->map_cell;
                }
            }
            break;
        case 2:
            if (DIALOG_FINISHED) {
                CLOSE_DIALOG();
                if (response == 1 && D_8019EE40 == 0) {
                    func_0012EA80(-1, position);
                    func_0010D484(position[0], position[1], position[2], D_8018F58C, 0x15);
                } else
                    func_0010D2B0();
            }
            break;
        case 3:
            if (response == 1) {
                CLOSE_DIALOG();
                func_0011D5EC(0);
            } else if (response == 3) {
                CLOSE_DIALOG();
                D_801F0DE0[0] = 1;
                D_801F365D &= ~1;
            }
            break;
        case 4:
            if (response == 1) {
                CLOSE_DIALOG();
                func_0011D8D4(0);
            } else if (response == 3) {
                CLOSE_DIALOG();
                D_801F0DE0[0] = 1;
                D_801F365D &= ~1;
            }
            break;
        case 5:
            if (DIALOG_FINISHED) {
                unit = MENU_UNIT();
                func_0015DF10(0x17c);
                {
                    u32 clear_selection_mask = ~0x20U;
                    u32 unit_flags = unit->flags;
                    clear_selection_mask &= unit_flags;
                    *(u32 *)unit = clear_selection_mask;
                }
                CLOSE_DIALOG();
                D_801F0DE0[0] = 0;
                D_801F0DE8[0] = 0;
                D_801F3658 = -1;
                D_801F365D &= ~1;
            }
            break;
        case 7:
            if (DIALOG_FINISHED) {
                MapUnit *unit;
                MapUnit **units;
                if (response == 1 && D_8019EE40 == 0) {
                    func_0015DF10(0x17c);
                    D_801F0DE0[0] = 0;
                    D_801F0DE8[0] = 0;
                    unit = MENU_UNIT();
                    units = g_map_unit_ptrs;
                    D_801F365D &= ~1;
                    if (!(FLAGS(unit) & 0x40)) {
                        CLEAR_UNIT_LINK(unit);
                        func_0010746C(unit);
                        FLAGS(unit) &= ~0x20;
                    } else {
                        s32 group = func_0012E968(unit);
                        s32 slot_index;
                        for (slot_index = 0; slot_index < 5; slot_index++) {
                            s32 member_index = g_legion_records[group].squads[slot_index];
                            if (member_index != 255) {
                                MapUnit **slot = &g_map_unit_ptrs[member_index];
                                if (LINKS(*slot) & 16) {
                                    LINKS(g_map_unit_ptrs[DIALOG_FIELDS(*slot)->linked_index]) &= ~16;
                                    LINKS(*slot) &= ~16;
                                }
                                func_0010746C(*slot);
                                FLAGS(*slot) &= ~0x20;
                            }
                        }
                    }
                    D_801F3658 = -1;
                } else {
                    units = g_map_unit_ptrs;
                    unit = MENU_UNIT();
                    D_801F0DE0[0] = 4;
                    D_801F0FE1[0] = func_0012F530(unit);
                    if (!(FLAGS(unit) & 0x40)) {
                        if (FLAGS(unit) & 2) {
                            if (unit->field_20)
                                D_801F0FE0 = 4;
                            else
                                D_801F0FE0 = 3;
                        } else
                            D_801F0FE0 = 3;
                    } else {
                        unit = units[D_801969BA[func_0012E968(unit)][0]];
                        if (FLAGS(unit) & 2) {
                            if (unit->field_20)
                                D_801F0FE0 = 3;
                            else
                                D_801F0FE0 = 2;
                        } else
                            D_801F0FE0 = 2;
                    }
                    D_801F0FDF[0] = 1;
                }
            }
            break;
        case 8:
            if (DIALOG_FINISHED) {
                RESTORE_MENU();
                D_801F0FDF[0] = 0;
                ((MenuChoice *)&D_801F0FE0)->value = 2;
                if ((MENU_UNIT()->flags) & 0x40)
                    D_801F0FE0 = 3;
            }
            break;
        case 9:
            if (DIALOG_FINISHED) {
                MapUnit *unit;
                MapUnit **units;
                unit = MENU_UNIT();
                units = g_map_unit_ptrs;
                *dialog_active = 0;
                D_801F0DE0[0] = 4;
                D_801F36D0 = -1;
                D_801F3680 = -1;
                FOLLOW_MEMBER();
                D_801F0FE1[0] = func_0012F530(unit);
                D_801F0FDF[0] = 1;
            }
            break;
        case 10:
            if (DIALOG_FINISHED) {
                MapUnit *unit;
                MapUnit **units;
                unit = MENU_UNIT();
                units = g_map_unit_ptrs;
                *dialog_active = 0;
                D_801F0DE0[0] = 4;
                D_801F3680 = -1;
                FOLLOW_MEMBER();
                D_801F0FE1[0] = func_0012F530(unit);
                if (D_801F36D0 == 0x78)
                    D_801F0FE0 = 1;
                else
                    D_801F0FE0 = 0;
                D_801F36D0 = -1;
                D_801F0FDF[0] = 1;
            }
            break;
        case 11:
            if (DIALOG_FINISHED) {
                RESTORE_MENU();
                D_801F0FDF[0] = 0;
                ((MenuChoice *)&D_801F0FE0)->value = 1;
                if ((MENU_UNIT()->flags) & 0x40) {
                    menu_choice = 2;
                    goto save_menu_choice;
                }
            }
            break;
        case 12:
            if (DIALOG_FINISHED) {
                RESTORE_MENU();
                D_801F0FDF[0] = 3;
                D_801F0FE0 = 0;
            }
            break;
        case 13:
            if (DIALOG_FINISHED) {
                *dialog_active = 0;
                D_801F3658 = -1;
                D_801F365D &= ~1;
                if (response == 1 && D_8019EE40 == 0) {
                    func_0005c090(0x21, 1);
                    {
                        u16 map_id = D_801AB850->map_id;
                        D_801E7D62 = 0x400;
                        D_801E7D62 |= func_000f7e5c(map_id, 15);
                    }
                    D_801F0DE0[0] = 99;
                } else {
                    D_801F0DE0[0] = 3;
                    D_801F3658 = -1;
                    D_801F0DE8[0] = 0;
                    D_801F0FE0 = 5;
                    D_801F365D |= 1;
                    if (func_0005c110(0x11))
                        D_801F0FE0 = 4;
                    if (func_00131660())
                        D_801F0FE0++;
                }
            }
            break;
        case 14:
            if (DIALOG_FINISHED) {
                unit = g_map_unit_ptrs[D_801F0E00.slot];
                D_801F3658 = -1;
                *dialog_active = 0;
                D_801F365D &= ~1;
                func_0013A3D8((struct Q7Unit *)unit, D_801F0E07);
                D_801F0DE0[0] = 0;
                func_001072B8(unit);
                unit->bytes_90[0] = 0;
                unit->bytes_90[2] = 0;
                unit->bytes_90[1] = 0;
                unit->words_7c[2] = -1;
                unit->words_7c[1] = -1;
                FLAGS(unit) &= ~0x800000;
            }
            break;
        case 15:
            if (DIALOG_FINISHED) {
                RESTORE_MENU();
                D_801F0FDF[0] = 1;
                D_801F0FE0 = 2;
            }
            break;
        save_menu_choice:
            D_801F0FE0 = menu_choice;
            break;
        case 100:
            break;
        }
    }
    D_80210219 = 0x11;
    return 0;
}

#define UNIT_WAYPOINTS(u) (((UnitWaypoints *)(u))->points)
/* KMC folds base + 1 into a separate absolute store. Subtracting the byte
 * offset from the unsigned negative address keeps the pair in one base register. */
#define SECOND_STATE(pair) (*(s8 *)(-(-(u32)(pair) - 1U)))

void func_0011F6A8(void)
{
    s32 primary_state, secondary_state;
    States *states = D_801F0E12;
    s32 hit, target, selection_code, count;

    MapUnit *unit;
    void *record;
    primary_state = states->primary;
    secondary_state = states->secondary;
    if (primary_state) {
        func_0011DA44(&primary_state);
        states->primary = primary_state;
        SECOND_STATE(states) = secondary_state;
        return;
    }
    if (secondary_state) {
        func_0011DB44(&secondary_state);
        states->primary = primary_state;
        SECOND_STATE(states) = secondary_state;
        return;
    }
    hit = stage_map_check_cell_passable(D_801F0DC8, D_801F0DD0, D_801F3658);
    if (hit >= 0) {
        D_801F0DE8[0] = 1;
    } else if (D_801F105E[0] == 1 && ((**D_801F0BB0 != -1) & (hit == -1))) {
        D_801F0DE8[0] = D_801F105E[0];
    } else {
        D_801F0DE8[0] = 2;
    }
    target = func_00108AA0(FIELD(D_801AB850, f32, 8), FIELD(D_801AB850, f32, 12), 1);
    if ((target != -1) & (target != 99)) {
        D_801F0DE8[0] = 3;
    } else if (target == 99 && D_801F105E[0] == 1) {
        D_801F0DE8[0] = 1;
    } else if (D_801F36CC != -1 || (FIELD(g_map_unit_ptrs[D_801F3658], u32, 0) & 0x204) == 4) {
        D_801F0DE8[0] = 3;
    }

    unit = g_map_unit_ptrs[D_801F3658];
    if (*D_800C4BDC & D_801F0CA0[1]) {
        if (unit->field_20) {
            if ((unit->flags & 0x204) == 4) unit->flags &= ~4;
            unit->flags &= ~0x200;
            D_801F36C0[unit->field_20] = -1;
            --unit->field_20;
            if (*D_801F0DE8 == 3) *D_801F0DE8 = 1;
        } else {
            D_801F36C4[0] = D_801F36C8 = D_801F36CC = -1;
            D_801F365D |= 1;
            func_00105C78((Unit105 *)unit);
            if (unit->flags & 0x40) {
                unit = g_map_unit_ptrs[D_801F1074];
                D_801F3658 = D_801F1074;
                D_801F1074 = -1;
            }
            D_801F0DE8[0] = 0;
            func_0010D484(unit->pos[0], unit->pos[1], FIELD(unit, f32, 16), D_8018F58C, 0);
        }
        func_0015DF10(1);
    } else if (*D_800C4BDC & D_801F0CA0[0]) {
        if (D_801F0DE8[0] == 3) {
            unit->target_angle = unit->angle;
            func_0015DF10(6);
            if (target != 99) {
                D_801F365D |= 1;
                if (func_0005c110(31) && (*D_800E8108 & D_801F0CA0[11])) {
                    unit->pos[0] = UNIT_WAYPOINTS(unit)[unit->field_20 - 1].x;
                    unit->pos[1] = UNIT_WAYPOINTS(unit)[unit->field_20 - 1].y;
                    FIELD(unit, f32, 16) = UNIT_WAYPOINTS(unit)[unit->field_20 - 1].z;
                    unit->map_cell = ((s32)((FIELD(unit, f32, 16) - D_801F0D9C[0]) * 64.0f / (D_801F0DA4 - D_801F0D9C[0])) << 6)
                                         + (s32)((unit->pos[0] - D_801F0D98.min_x) * 64.0f / (D_801F0DA0 - D_801F0D98.min_x));
                    func_0011D5EC(0);
                    func_0010746C(unit);
                    unit->flags &= ~0x800000;
                    unit->word_78 &= ~1;
                } else if (!(unit->flags & 0x40)) {
                    func_0011D5EC(0);
                    unit->word_78 &= ~1;
                    return;
                } else {
                    unit->bytes_b4[1] = 255;
                    D_801F365D |= 1;
                    D_801F0E00.slot = D_801F3658;
                    D_801F0E04 = func_0012E968(unit);
                    func_0011D5EC(0);
                    unit->word_78 &= ~1;
                }
            } else if (!(unit->flags & 0x40)) {
                selection_code = (u8)func_801E5730(unit);
                if (selection_code) {
                    if (D_800E9C16 == 2) {
                        D_801F0DE0[0] = 45;
                        D_801F0DE8[0] = 0;
                        D_801F36D0 = 366;
                        D_8018F500 = func_0012E7E8(unit);
                        D_801F3680 = 14;
                        D_801F365D |= 1;
                        D_801F0E00.slot = unit->squad_index;
                        D_801F0E04 = selection_code;
                        func_00131050();
                        func_000ec838(0, (u16)((u16)D_801F36D0 + func_801DCF90(unit)), 160, 120, 160, 50,
                                     D_80193BD1[D_801971F2[unit->squad_index * 25] * 56], 0, 0);
                    } else if (D_800E9C16 == 1) {
                        D_801F0DE0[0] = 9;
                        D_801F0DE8[0] = 0;
                        D_801F36D0 = 44;
                        D_8018F500 = func_0012E7E8(unit);
                        D_801F3680 = 14;
                        D_801F3674 = 2;
                        D_801F365D |= 1;
                        D_801F0E00.slot = unit->squad_index;
                        D_801F0E04 = selection_code;
                    } else {
                        func_0013A3D8((struct Q7Unit *)unit, ((u8 *)&unit->words_7c[0])[3]);
                        func_001072B8(unit);
                        unit->bytes_90[0] = 0;
                        unit->bytes_90[2] = 0;
                        unit->bytes_90[1] = 0;
                        unit->words_7c[1] = unit->words_7c[2] = -1;
                        unit->flags &= ~0x800000;
                    }
                } else if (func_0012DA10(unit)) {
                    func_0011D8D4(0);
                } else {
                    /* Retail writes only bytes 2 and 3 before passing all six by value. */
                    Arg167 request;
                    request.b[2] = 0;
                    request.b[3] = 0;
                    func_0016B3BC(request, 0);
                    {
                        u32 flags = unit->flags;
                        primary_state = 1;
                        unit->flags = flags & ~0x800000;
                    }
                }
            } else {
                unit->bytes_b4[1] = 255;
                D_801F365D |= 1;
                D_801F0E00.slot = D_801F3658;
                D_801F0E04 = func_0012E968(unit);
                func_0011D8D4(0);
            }
        } else if (D_801F0DE8[0] == 1) {
            D_801F0DE0[0] = 8;
            D_801F0DF0 = 0;
            D_801F365D |= 1;
            if (D_801F105E[0] == 1) {
                s32 i;
                count = 0;
                for (i = 0; ; ++i) {
                    s32 index = (*D_801F0BB0)[i];
                    if (index == -1) break;
                    if (!(FIELD(g_map_unit_ptrs[index], s32, 0) & 8)) ++count;
                }
            } else {
                count = 0;
            }
            D_801F1078[unit->field_20] = 0;
            if (D_801F105E[0] == 0 && D_801F0BA8[0] != -1) {
                ++count;
                D_801F1078[unit->field_20] = 1;
            }
            D_801F0DF8[0] = count;
            if (!count) D_801F0DF4 = hit;
            record = 0;
            if (D_801F105E[0] == 0 && D_801F0BA8[0] != -1) record = &D_801951B0[D_801F0BA8[0]];
            if (D_801F0DF8[0] >= 2) {
                *D_801F0BB0 = func_0012DC0C(*D_801F0BB0, 1);
                func_00131050();
                func_00156F38(record, *D_801F0BB0, -1);
            }
            func_0015DF10(6);
        } else func_0015DF10(9);
    } else if (*D_800C4BDC & (D_801F0CA0[10] | D_801F0CA0[2])) {
        s32 next_mode = 1;
        switch (D_801F105E[0]) {
        case 0: break;
        case 1: next_mode = 2; break;
        }
        secondary_state = 1;
        D_801F365D |= 1;
        func_00131050();
        func_00156E90(next_mode);
    } else if (*D_800C4BDC & D_801F0CA0[11]) {
        if (++D_801F105E[0] >= 3) D_801F105E[0] = 0;
        func_0015DF10(6);
    } else if (*D_800C4BDC & D_801F0CA0[15]) {
        D_801F105F[0] ^= 1;
        func_0015DF10(6);
    }
    D_801F0E12[0].primary = primary_state;
    D_801F0E13 = secondary_state;
}

/* Define these after the functions so KMC loads the named doubles. */
static const double D_801EE410 = 0.25;
static const char D_801EE418[32] = "unitcommandnumbererror!\n";
