#include "common/syncprintf.h"
#include "common/types.h"
#include "game/army_records.h"
#include "game/battle_clash.h"
#include "game/map_unit.h"
#include "game/runtime_unit_source.h"
#include "game/scenario_19c760.h"
#include "game/scenario_loader_1a4c10.h"
#include "game/stage_map_camera.h"
#include "game/stage_map_events.h"
#include "game/stage_map_overlay_load.h"
#include "game/stage_map_selection.h"
#include "game/unit_cleanup.h"
#include "game/unit_record_lookup.h"

struct RuntimeUnit;

typedef struct {
    s8 field_0;
    s8 field_1;
    u8 field_2;
    u8 field_3;
    s8 field_4;
    s8 field_5;
} __attribute__((packed)) ScenarioB040Request;

typedef struct { u16 map_id; u8 pad02[6]; float x, y; } ScreenPoint;

extern u8 b040_icache_start[];
extern u8 b040_icache_end[];
extern u8 b040_dcache_start[];
extern u8 b040_dcache_end[];
extern u8 b040_dma_destination[];
extern u8 b040_bss_start[];
extern u8 b040_bss_end[];
extern u8 D_00165FC0[];
extern u8 D_00171EA0[];
extern s32 D_801F3658;
extern s32 D_801F0DE0;
extern u8 D_801F365D;
extern u8 D_80210219;
extern s32 D_801F1074;
extern s32 D_801F0DE8;
extern s32 D_801F0BAC;
extern u8 D_801F3674;
extern s16 D_801F36D0;
extern s32 D_801F0E00;
extern s32 D_801F0E04;
extern s32 D_801F0DFC;
extern void *D_8018F58C;
extern u8 D_801E900C;
extern char D_801EE1C0[];
extern char D_801EE1E4[];
extern u8 b46c_icache_start[];
extern u8 b46c_icache_end[];
extern u8 b46c_dcache_start[];
extern u8 b46c_dcache_end[];
extern u8 b46c_dma_destination[];
extern u8 b46c_bss_start[];
extern u8 b46c_bss_end[];
extern u8 D_00177ED0[];
extern u8 D_0017F9C0[];
extern u8 D_8018F53E;
extern u16 D_801E7D62;
extern u8 b598_icache_start[];
extern u8 b598_icache_end[];
extern u8 b598_dcache_start[];
extern u8 b598_dcache_end[];
extern u8 b598_dma_destination[];
extern u8 b598_bss_start[];
extern u8 b598_bss_end[];
extern u8 D_0019C760[];
extern u8 D_001A2C20[];
extern u8 D_801969BA[][11];
extern u8 b6a4_icache_start[];
extern u8 b6a4_icache_end[];
extern u8 b6a4_dcache_start[];
extern u8 b6a4_dcache_end[];
extern u8 b6a4_dma_destination[];
extern u8 b6a4_bss_start[];
extern u8 b6a4_bss_end[];
extern u8 D_00188B60[];
extern u8 D_0018F100[];
extern u8 s102_a_icache_start[];
extern u8 s102_a_icache_end[];
extern u8 s102_a_dcache_start[];
extern u8 s102_a_dcache_end[];
extern u8 s102_a_dma_destination[];
extern u8 s102_a_bss_start[];
extern u8 s102_a_bss_end[];
extern u8 ba0c_icache_start[];
extern u8 ba0c_icache_end[];
extern u8 ba0c_dcache_start[];
extern u8 ba0c_dcache_end[];
extern u8 ba0c_dma_destination[];
extern u8 ba0c_bss_start[];
extern u8 ba0c_bss_end[];
extern u8 D_00195410[];
extern u8 bb2c_icache_start[];
extern u8 bb2c_icache_end[];
extern u8 bb2c_dcache_start[];
extern u8 bb2c_dcache_end[];
extern u8 bb2c_dma_destination[];
extern u8 bb2c_bss_start[];
extern u8 bb2c_bss_end[];
extern u8 D_001977E0[];
extern u8 bc4c_icache_start[];
extern u8 bc4c_icache_end[];
extern u8 bc4c_dcache_start[];
extern u8 bc4c_dcache_end[];
extern u8 bc4c_dma_destination[];
extern u8 bc4c_bss_start[];
extern u8 bc4c_bss_end[];
extern u8 D_001A4C10[];
extern u8 D_001A9290[];
extern s32 D_801F0B94;
extern s32 D_801F0B98;
extern s32 D_801F3618;
extern s8 D_801F3680;
extern void *D_8018F500;
extern s32 D_8018F504;
extern s32 D_8018F508;
extern u8 c1a8_icache_start[];
extern u8 c1a8_icache_end[];
extern u8 c1a8_dcache_start[];
extern u8 c1a8_dcache_end[];
extern u8 c1a8_dma_destination[];
extern u8 c1a8_bss_start[];
extern u8 c1a8_bss_end[];
extern u8 D_001B2670[];
extern u8 D_800E7AC3;
extern u8 D_801F0FE0;
extern u8 D_801F0FE1;
extern u8 D_801F0FDF;
extern u16 D_801F1042[];
extern s8 D_801F1039[];
extern u8 D_801F1052[];
extern ScreenPoint *D_801AB850;
extern u8 D_801969C1[][11];
extern float D_801F39A4;
extern s8 D_801F365C;
extern u8 overlay_a_icache_text_start[];
extern u8 overlay_a_icache_data_start[];
extern u8 overlay_a_dcache_data_start[];
extern u8 overlay_a_dcache_bss_start[];
extern u8 overlay_a_dma_text_start[];
extern u8 overlay_a_bss_start[];
extern u8 overlay_a_bss_end[];
extern u8 overlay_a_dma_rom_start[];
extern u8 overlay_a_dma_rom_end[];
extern u8 D_80219550;
extern u8 D_801971F1[][25];
extern s32 *D_801F39A8;

extern void func_8021A270(ScenarioB040Request);
extern s32 func_0012E950(s32);
extern void func_0015DF10(u32);
extern void func_00118644(u8 a, s32 loc);
extern s32 D_8017223C(s32 k);
extern void D_80186190(s32 a, s32 b);
extern s32 D_801AB0FC(s32, u8);
extern s32 func_801DA228(void *);
extern void *func_80070F30(u32);
extern void *func_800712C4(void *);
extern void func_80218700(s32 *);
extern void func_0013109C(s32);
extern void func_8021AF8C(s32);
extern void func_802195E0(s32);
extern void func_80217E30(void);
extern void func_0018F27C(void);
extern void D_8020CDA0(s32 k);
extern s32 stage_unit_is_at_liberated_site(u8 *);
extern s32 stage_unit_has_fatigue_at_least_10(u8 *);
extern s32 stage_unit_fatigue_below_90(u8 *);
extern void func_000f6b10(void *, float *, float *, float *);
extern void func_00109A48(struct RuntimeUnit *);
extern void os_inval_icache(void *, s32);
extern void os_inval_dcache(void *, s32);
extern void func_0002de50(u32, u8 *, u32);
extern void memset_00023780(void *, s32);
extern s32 func_00130794(void);
extern s32 D_80186210(s32 k);
extern s32 func_0012F010(s32 index);
extern void *resource_alloc(u32 bytes);
extern void func_801F69FC(struct RuntimeUnit *unit);
extern s32 func_801DD244(void);
extern s32 func_00156F38(void *, s32 *, s32);
extern void func_00131050(void);
extern void func_00147BDC(void *);
extern void *resource_free(void *);

void func_0010D2B0(void);

void func_0010B040(void)
{
    ScenarioB040Request request;
    MapUnit *record;

    func_800900C0(b040_icache_start, b040_icache_end - b040_icache_start);
    func_80090010(b040_dcache_start, b040_dcache_end - b040_dcache_start);
    func_8009DA50((u32)D_00165FC0, b040_dma_destination,
        (u32)D_00171EA0 - (u32)D_00165FC0);
    if (&b040_bss_start[0] != &b040_bss_end[0]) {
        func_80093380(b040_bss_start, b040_bss_end - b040_bss_start);
    }
    record = g_map_unit_ptrs[D_801F3658];
    D_801F0DE0 = 0x2B;
    /* Keep separate nibble writes: the pinned compiler folds the byte store
     * but retains two unused homes, reproducing the retail frame. */
    D_80210219 = (D_80210219 & 0xF0) | 2;
    D_80210219 = (D_80210219 & 0x0F) | 0x20;
    D_801F365D |= 1;
    /* Retail writes only bytes 2..5 of this six-byte argument. */
    if (record->flags & 0x2000) {
        request.field_2 = record->byte_98;
    } else {
        request.field_2 = record->bytes_90[1];
    }
    request.field_3 = record->bytes_90[2];
    request.field_4 = record->location != -1;
    if (record->flags & 0x2002) {
        request.field_5 = 1;
    } else {
        request.field_5 = 0;
    }
    func_8021A270(request);
}

void func_0010B18C(void)
{
    MapUnit *unit = g_map_unit_ptrs[D_801F3658];
    if (unit->flags & MAP_UNIT_FLAG_LEGION_FOLLOWER) {
        s32 member;
        D_801F1074 = D_801F3658;
        member = func_0012E950(D_801969BA[func_0012E968(unit)][0]);
        unit = g_map_unit_ptrs[member];
        D_801F3658 = member;
    }
    if (!unit->field_20) {
        if (unit->flags & MAP_UNIT_FLAG_LEGION_FOLLOWER)
            D_801F3658 = D_801F1074;
        D_801F0DE0 = 9;
        D_801F3680 = 15;
        D_801F36D0 = 108;
        D_801F3674 = 1;
        func_0015DF10(9);
        return;
    }
    func_800900C0(b040_icache_start, b040_icache_end - b040_icache_start);
    func_80090010(b040_dcache_start, b040_dcache_end - b040_dcache_start);
    func_8009DA50((u32)D_00165FC0, b040_dma_destination, (u32)D_00171EA0 - (u32)D_00165FC0);
    if (&b040_bss_start[0] != &b040_bss_end[0])
        func_80093380(b040_bss_start, b040_bss_end - b040_bss_start);
    D_801F0DE0 = 0x2A;
    D_801F0DE8 = 0;
    D_801F0BAC = 0;
    D_80210219 = (D_80210219 & 0xF0) | 2;
    D_80210219 = (D_80210219 & 0x0F) | 0x20;
    D_801F365D &= ~1;
}

void func_0010B330(void)
{
    MapUnit *location_unit;
    MapUnit *unit = g_map_unit_ptrs[D_801F3658];
    if (!(unit->flags & MAP_UNIT_FLAG_LEGION_FOLLOWER)) {
        location_unit = unit;
    } else {
        location_unit = g_map_unit_ptrs[D_801969BA[func_0012E968(unit)][0]];
    }
    func_00118644(unit->squad_index, location_unit->location);
    if (D_8017223C(4) != 0) {
        /* Load through scalar pointers so KMC publishes the location before reading the coordinates. */
        s32 *location = &location_unit->location;
        float *x = &unit->pos[0];
        float *y = &unit->pos[1];
        float *z = &unit->pos[2];

        D_801F0DFC = 1;
        D_801F0E00 = D_801F3658;
        D_801F0E04 = *location;
        func_0010D484(*x, *y, *z, D_8018F58C, 0x23);
        D_80186190(0x1D, 1);
    } else if (D_801E900C == 0) {
        D_801E900C = 1;
        func_00023940(D_801EE1C0);
    } else {
        D_801E900C = 0;
        func_00023940(D_801EE1E4);
    }
}

void func_0010B46C(void)
{
    func_800900C0(b46c_icache_start, b46c_icache_end - b46c_icache_start);
    func_80090010(b46c_dcache_start, b46c_dcache_end - b46c_dcache_start);
    func_8009DA50((u32)D_00177ED0, b46c_dma_destination,
        (u32)D_0017F9C0 - (u32)D_00177ED0);
    if (&b46c_bss_start[0] != &b46c_bss_end[0]) {
        func_80093380(b46c_bss_start, b46c_bss_end - b46c_bss_start);
    }
    D_801F0DE0 = 0x29;
    D_801F0DE8 = -1;
    D_8018F53E = 1;
    D_801F365D |= 1;
}

void func_0010B528(void)
{
    u16 a = D_801AB850->map_id;
    u16 v;
    D_801E7D62 = 0x500;
    v = D_801AB0FC(a, 15);
    D_801F0DE0 = 99;
    D_801E7D62 |= v;
    g_battle_side0_source.squad_index = D_801F3658;
    D_801F3658 = -1;
}

void func_0010B598(void)
{
    MapUnit *record;
    s32 value;

    func_800900C0(b598_icache_start, b598_icache_end - b598_icache_start);
    func_80090010(b598_dcache_start, b598_dcache_end - b598_dcache_start);
    func_8009DA50((u32)D_0019C760, b598_dma_destination,
        (u32)D_001A2C20 - (u32)D_0019C760);
    if (&b598_bss_start[0] != &b598_bss_end[0]) {
        func_80093380(b598_bss_start, b598_bss_end - b598_bss_start);
    }
    record = g_map_unit_ptrs[D_801F3658];
    D_801F0DE0 = 0x28;
    if (!(*(u32 *)record & MAP_UNIT_FLAG_LEGION_FOLLOWER)) {
        value = record->location;
    } else {
        value = g_map_unit_ptrs[D_801969BA[func_801DA228(record)][0]]->location;
    }
    func_8021B1B0(value);
}

void func_0010B6A4(void)
{
    MapUnit *record;
    MapUnit *other;
    s32 value, count, i, selected;
    u32 flags;
    s32 *list;

    func_800900C0(b6a4_icache_start, b6a4_icache_end - b6a4_icache_start);
    func_80090010(b6a4_dcache_start, b6a4_dcache_end - b6a4_dcache_start);
    func_8009DA50((u32)D_00188B60, b6a4_dma_destination,
        (u32)D_0018F100 - (u32)D_00188B60);
    if (&b6a4_bss_start[0] != &b6a4_bss_end[0]) {
        func_80093380(b6a4_bss_start, b6a4_bss_end - b6a4_bss_start);
    }
    selected = D_801F3658;
    D_801F0DE0 = 0x27;
    {
        MapUnit **slot = &g_map_unit_ptrs[selected];
        record = *slot;
    }
    if (!(record->flags & MAP_UNIT_FLAG_LEGION_FOLLOWER)) {
        value = record->location;
    } else {
        value = g_map_unit_ptrs[D_801969BA[func_801DA228(record)][0]]->location;
    }
    for (i = 0, count = 0; i < 30; i++) {
        other = g_map_unit_ptrs[i];
        if (record->squad_index != i) {
            flags = other->flags;
            if (flags & 1) {
                if ((flags & 0x50) == 0x10) {
                    if (!(flags & 2)) {
                        count += other->location == value;
                    }
                }
            }
        }
    }
    list = func_80070F30((count + 1) * sizeof(*list));
    for (i = 0, count = 0; i < 30; i++) {
        other = g_map_unit_ptrs[i];
        if (record->squad_index != i) {
            flags = other->flags;
            if (flags & 1) {
                if ((flags & 0x50) == 0x10) {
                    if (!(flags & 2)) {
                        if (other->location == value) {
                            list[count++] = other->squad_index;
                        }
                    }
                }
            }
        }
    }
    list[count] = -1;
    func_80218700(list);
    func_800712C4(list);
    D_801F365D |= 1;
}

void func_0010B8E0(void)
{
    MapUnit *unit;
    s32 site, selected;

    func_800900C0(s102_a_icache_start, s102_a_icache_end - s102_a_icache_start);
    func_80090010(s102_a_dcache_start, s102_a_dcache_end - s102_a_dcache_start);
    func_8009DA50((u32)D_00171EA0, s102_a_dma_destination, (u32)D_00177ED0 - (u32)D_00171EA0);
    if (&s102_a_bss_start[0] != &s102_a_bss_end[0])
        func_80093380(s102_a_bss_start, s102_a_bss_end - s102_a_bss_start);
    /* KMC barrier: preserves mode store scheduling ahead of unit lookup. */
    do {
        selected = D_801F3658;
        D_801F0DE0 = 0x26;
    } while (0);
    unit = g_map_unit_ptrs[selected];
    if (!(unit->flags & MAP_UNIT_FLAG_LEGION_FOLLOWER))
        site = unit->location;
    else
        site = g_map_unit_ptrs[D_801969BA[func_0012E968(unit)][0]]->location;
    func_0013109C((u16)site);
    D_80210219 = (D_80210219 & 0xF0) | 2;
    D_80210219 = (D_80210219 & 0x0F) | 0x20;
    D_801F365D |= 1;
}

void func_0010BA0C(void)
{
    MapUnit *record;
    s32 value, selected;

    func_800900C0(ba0c_icache_start, ba0c_icache_end - ba0c_icache_start);
    func_80090010(ba0c_dcache_start, ba0c_dcache_end - ba0c_dcache_start);
    func_8009DA50((u32)D_0018F100, ba0c_dma_destination,
        (u32)D_00195410 - (u32)D_0018F100);
    if (&ba0c_bss_start[0] != &ba0c_bss_end[0]) {
        func_80093380(ba0c_bss_start, ba0c_bss_end - ba0c_bss_start);
    }
    selected = D_801F3658;
    D_801F0DE0 = 0x25;
    {
        MapUnit **slot = &g_map_unit_ptrs[selected];
        record = *slot;
    }
    if (!(record->flags & MAP_UNIT_FLAG_LEGION_FOLLOWER)) {
        value = record->location;
    } else {
        value = g_map_unit_ptrs[D_801969BA[func_801DA228(record)][0]]->location;
    }
    func_8021AF8C(value);
    D_801F365D |= 1;
}

void func_0010BB2C(void)
{
    MapUnit *record;
    s32 value, selected;

    func_800900C0(bb2c_icache_start, bb2c_icache_end - bb2c_icache_start);
    func_80090010(bb2c_dcache_start, bb2c_dcache_end - bb2c_dcache_start);
    func_8009DA50((u32)D_001977E0, bb2c_dma_destination,
        (u32)D_0019C760 - (u32)D_001977E0);
    if (&bb2c_bss_start[0] != &bb2c_bss_end[0]) {
        func_80093380(bb2c_bss_start, bb2c_bss_end - bb2c_bss_start);
    }
    selected = D_801F3658;
    D_801F0DE0 = 0x24;
    {
        MapUnit **slot = &g_map_unit_ptrs[selected];
        record = *slot;
    }
    if (!(record->flags & MAP_UNIT_FLAG_LEGION_FOLLOWER)) {
        value = record->location;
    } else {
        value = g_map_unit_ptrs[D_801969BA[func_801DA228(record)][0]]->location;
    }
    func_802195E0(value);
    D_801F365D |= 1;
}

void func_0010BC4C(void)
{
    func_800900C0(bc4c_icache_start, bc4c_icache_end - bc4c_icache_start);
    func_80090010(bc4c_dcache_start, bc4c_dcache_end - bc4c_dcache_start);
    func_8009DA50((u32)D_001A4C10, bc4c_dma_destination,
        (u32)D_001A9290 - (u32)D_001A4C10);
    if (&bc4c_bss_start[0] != &bc4c_bss_end[0]) {
        func_80093380(bc4c_bss_start, bc4c_bss_end - bc4c_bss_start);
    }
    D_801F0DE0 = 0x23;
    D_801F0B94 = 0x74;
    D_801F0B98 = 0x6C;
    D_801F3618 = D_801F3658;
    func_80217E30();
}

void func_0010BD08(void)
{
    u32 flags;
    MapUnit **selected_unit;
    D_801F0DE0 = 9;
    selected_unit = &g_map_unit_ptrs[D_801F3658];
    flags = (*selected_unit)->flags;
    D_801F3680 = 7;
    if (!(flags & MAP_UNIT_FLAG_LEGION_FOLLOWER)) {
        D_801F36D0 = 0x1E;
    } else if (flags & MAP_UNIT_FLAG_LEGION_ANCHOR) {
        D_801F36D0 = 0x7D;
    } else {
        D_801F36D0 = 0x80;
    }
    D_801F3674 = 2;
    D_8018F500 = func_0012E7E8(g_map_unit_ptrs[D_801F3658]);
    D_8018F504 = 0;
    D_8018F508 = 0;
}

void func_0010BDB8(void)
{
    D_801F0DE0 = 0x19;
    func_800900C0(bc4c_icache_start,
        (u32)bc4c_icache_end - (u32)bc4c_icache_start);
    func_80090010(bc4c_dcache_start,
        (u32)bc4c_dcache_end - (u32)bc4c_dcache_start);
    func_8009DA50((u32)D_001A4C10, bc4c_dma_destination,
        (u32)D_001A9290 - (u32)D_001A4C10);
    if (&bc4c_bss_start[0] != &bc4c_bss_end[0]) {
        func_80093380(bc4c_bss_start,
            (u32)bc4c_bss_end - (u32)bc4c_bss_start);
    }
    func_001A59F0();
    D_801F365D |= 1;
}

void func_0010BE64(void)
{
    func_800900C0(b6a4_icache_start,
        (u32)b6a4_icache_end - (u32)b6a4_icache_start);
    func_80090010(b6a4_dcache_start,
        (u32)b6a4_dcache_end - (u32)b6a4_dcache_start);
    func_8009DA50((u32)D_00188B60, b6a4_dma_destination,
        (u32)D_0018F100 - (u32)D_00188B60);
    if (&b6a4_bss_start[0] != &b6a4_bss_end[0]) {
        func_80093380(b6a4_bss_start,
            (u32)b6a4_bss_end - (u32)b6a4_bss_start);
    }
    D_801F0DE0 = 0x14;
    D_801F365D |= 1;
    D_80210219 = (D_80210219 & 0x0F) | 0x20;
}

void func_0010BF20(void)
{
    func_800900C0(ba0c_icache_start,
        (u32)ba0c_icache_end - (u32)ba0c_icache_start);
    func_80090010(ba0c_dcache_start,
        (u32)ba0c_dcache_end - (u32)ba0c_dcache_start);
    func_8009DA50((u32)D_0018F100, ba0c_dma_destination,
        (u32)D_00195410 - (u32)D_0018F100);
    if (&ba0c_bss_start[0] != &ba0c_bss_end[0]) {
        func_80093380(ba0c_bss_start,
            (u32)ba0c_bss_end - (u32)ba0c_bss_start);
    }
    D_801F0DE0 = 0x18;
    D_801F0B94 = 0x74;
    D_801F0B98 = 0x6C;
    D_801F3618 = D_801F3658;
    func_0018F27C();
}

void func_0010BFDC(void)
{
    MapUnit *unit = g_map_unit_ptrs[D_801F3658];
    s32 legion_index = func_0012E968(unit);
    s32 unit_index;
    if (!(unit->flags & MAP_UNIT_FLAG_LEGION_ANCHOR)) {
        unit_index = func_0012E950(D_801969BA[legion_index][0]);
        unit = g_map_unit_ptrs[unit_index];
    } else {
        unit_index = D_801F3658;
    }
    if (!(unit->flags & MAP_UNIT_FLAG_FORCE_PATTERN_0)) {
        D_801F0DE0 = 0x10;
        D_801F0E00 = unit_index;
        D_801F0E04 = legion_index;
    } else {
        D_801F0DE0 = 9;
        D_801F3680 = 0xC;
        D_801F36D0 = 0xE;
        D_8020CDA0(9);
        D_801F3674 = 1;
    }
}

void func_0010C0E0(void)
{
    func_800900C0(ba0c_icache_start,
        (u32)ba0c_icache_end - (u32)ba0c_icache_start);
    func_80090010(ba0c_dcache_start,
        (u32)ba0c_dcache_end - (u32)ba0c_dcache_start);
    func_8009DA50((u32)D_0018F100, ba0c_dma_destination,
        (u32)D_00195410 - (u32)D_0018F100);
    if (&ba0c_bss_start[0] != &ba0c_bss_end[0]) {
        func_80093380(ba0c_bss_start,
            (u32)ba0c_bss_end - (u32)ba0c_bss_start);
    }
    D_801F0DE0 = 0x17;
    D_801F365D |= 1;
}

void func_0010C184(void)
{
    D_801F0E00 = -1;
    func_0010D2B0();
}

void func_0010C1A8(void)
{
    func_800900C0(c1a8_icache_start, c1a8_icache_end - c1a8_icache_start);
    func_80090010(c1a8_dcache_start, c1a8_dcache_end - c1a8_dcache_start);
    func_8009DA50((u32)D_001A9290, c1a8_dma_destination,
        (u32)D_001B2670 - (u32)D_001A9290);
    if (&c1a8_bss_start[0] != &c1a8_bss_end[0]) {
        func_80093380(c1a8_bss_start, c1a8_bss_end - c1a8_bss_start);
    }
    D_801F0DE0 = 0x16;
    D_801F365D |= 1;
}

void func_0010C24C(void)
{
    func_800900C0(c1a8_icache_start,
        (u32)c1a8_icache_end - (u32)c1a8_icache_start);
    func_80090010(c1a8_dcache_start,
        (u32)c1a8_dcache_end - (u32)c1a8_dcache_start);
    func_8009DA50((u32)D_001A9290, c1a8_dma_destination,
        (u32)D_001B2670 - (u32)D_001A9290);
    if (&c1a8_bss_start[0] != &c1a8_bss_end[0]) {
        func_80093380(c1a8_bss_start,
            (u32)c1a8_bss_end - (u32)c1a8_bss_start);
    }
    D_801F0DE0 = 0x15;
    D_801F0DE8 = -1;
    D_801F365D |= 1;
}

static __inline__ void show_message(s32 id)
{
    D_801F0DE0 = 9;
    D_801F3680 = 8;
    D_801F36D0 = id;
    func_0015DF10(9);
    D_801F3674 = 1;
}

void stage_map_cmd_enter_camp(void)
{
    MapUnit *unit = g_map_unit_ptrs[D_801F3658];
    u8 *selector, *map;
    LegionRecord *legion;
    s32 tile;
    s32 i;

    if (stage_unit_is_at_liberated_site((u8 *)unit)) {
        if (!(unit->flags & MAP_UNIT_FLAG_LEGION_FOLLOWER))
            show_message(19);
        else
            show_message(20);
        return;
    }
    selector = &D_800E7AC3;
    map = *(u8 **)((u32)selector - *selector * -4 - 0x33);
    tile = map[unit->map_cell];
    if ((((u16)(tile & 0xffff) == 8) | ((u16)tile == 16)) || (u32)(tile - 17) < 2) {
        show_message(48);
        return;
    }
    if (!stage_unit_has_fatigue_at_least_10((u8 *)unit))
        goto unavailable;
    if (unit->flags & MAP_UNIT_FLAG_LEGION_FOLLOWER) {
        legion = &g_legion_records[func_0012E968(unit)];
        for (i = 0; i < 5; ++i) {
            s32 member = legion->squads[i];
            if (member != 255) {
                s32 index = func_0012E950(member);
                if (i == 0)
                    func_001072B8(g_map_unit_ptrs[index]);
                g_map_unit_ptrs[index]->flags |= MAP_UNIT_FLAG_CLASH_ALT;
            }
        }
    } else {
        func_001072B8(unit);
        unit->flags |= MAP_UNIT_FLAG_CLASH_ALT;
    }
    D_801F0DE0 = 4;
    D_801F0FE1 = func_0012F530(unit);
    D_801F0FE0 = 0;
    D_801F0FDF = 0;
    for (i = 0; i < 8; ++i)
        if (D_801F1039[i] == unit->squad_index)
            break;
    if (i != 8) {
        D_801F1039[i] = -1;
        D_801F1042[i] = 0xFFFF;
        D_801F1052[i] = 0;
    }
    return;
unavailable:
    show_message(15);
}

void stage_map_cmd_exit_camp(void)
{
    MapUnit *unit = g_map_unit_ptrs[D_801F3658];
    if (stage_unit_fatigue_below_90((u8 *)unit) != 0) {
        if (unit->flags & MAP_UNIT_FLAG_LEGION_FOLLOWER) {
            LegionRecord *legion = &g_legion_records[func_0012E968(unit)];
            s32 i;
            for (i = 0; i < 5; i++) {
                u8 member = legion->squads[i];
                if (member != 0xFF) {
                    g_map_unit_ptrs[func_0012E950(member)]->flags &= ~MAP_UNIT_FLAG_CLASH_ALT;
                }
            }
        } else {
            unit->flags &= ~MAP_UNIT_FLAG_CLASH_ALT;
        }
        D_801F0DE0 = 4;
        D_801F0FE1 = func_0012F530(unit);
        D_801F0FE0 = 0;
        D_801F0FDF = 0;
    } else {
        D_801F0DE0 = 9;
        D_801F3680 = 0xB;
        D_801F36D0 = 0x10;
        D_8020CDA0(9);
        D_801F3674 = 1;
    }
}

void func_0010C73C(void)
{
    u16 a = D_801AB850->map_id;
    u16 v;
    D_801E7D62 = 0x100;
    v = D_801AB0FC(a, 15);
    D_801F0DE0 = 99;
    D_801E7D62 |= v;
}

void func_0010C790(void)
{
    float projected[6];
    MapUnit *unit = g_map_unit_ptrs[D_801F3658];
    s32 i;

    unit->flags &= ~0x400000;
    if (unit->flags & MAP_UNIT_FLAG_LEGION_FOLLOWER) {
        if (D_801969C1[func_0012E968(unit)][0] == 7) {
            D_801F1074 = D_801F3658;
            D_801F3658 = func_0012E950(D_801969BA[func_0012E968(unit)][0]);
            D_801F0DE0 = 9;
            D_801F3680 = 10;
            D_801F36D0 = 34;
            func_0015DF10(9);
            D_801F3674 = 1;
            return;
        }
        D_801F1074 = D_801F3658;
        D_801F3658 = func_0012E950(D_801969BA[func_0012E968(unit)][0]);
        unit = g_map_unit_ptrs[D_801F3658];
        func_000f6b10(D_8018F58C, unit->pos, &projected[0], &projected[1]);
        {
            ScreenPoint *screen = D_801AB850;
            float x = projected[0];
            float y = projected[1];
            screen->x = x;
            screen->y = y;
        }
    } else if (unit->unit_kind == 7) {
        D_801F0DE0 = 9;
        D_801F3680 = 10;
        D_801F36D0 = 24;
        func_0015DF10(9);
        D_801F3674 = 1;
        return;
    }
    for (i = 0; i < 8; ++i)
        if (D_801F1039[i] == unit->squad_index) break;
    if (i != 8) {
        D_801F0DE0 = 9;
        D_801F36D0 = 45;
        D_801F3680 = 9;
        func_0015DF10(9);
        D_801F3674 = 1;
        D_801F0FE0 = 0;
        return;
    }
    D_80210219 = 34;
    os_inval_icache(b040_icache_start, b040_icache_end - b040_icache_start);
    os_inval_dcache(b040_dcache_start, b040_dcache_end - b040_dcache_start);
    func_0002de50((u32)D_00165FC0, b040_dma_destination, (u32)D_00171EA0 - (u32)D_00165FC0);
    if (&b040_bss_start[0] != &b040_bss_end[0])
        memset_00023780(b040_bss_start, b040_bss_end - b040_bss_start);
    D_801F0DE0 = 1;
    D_801F365D &= ~1;
    func_00105C20(unit);
    func_00109A48((void *)g_map_unit_ptrs[D_801F3658]);
    unit->field_20 = 0;
    unit->flags &= ~4;
    unit->flags &= ~0x200;
    D_801F39A4 = 0.05f;
}

void func_0010CAB4(void)
{
    MapUnit *unit = g_map_unit_ptrs[D_801F3658];
    s32 i;
    unit->flags &= ~0x400000;
    if (unit->flags & MAP_UNIT_FLAG_LEGION_FOLLOWER) {
        D_801F1074 = D_801F3658;
        D_801F3658 = func_0012E950(D_801969BA[func_0012E968(unit)][0]);
        unit = g_map_unit_ptrs[D_801F3658];
        if (D_801969C1[func_0012E968(unit)][0] == 7) {
            D_801F0DE0 = 9;
            D_801F3680 = 10;
            D_801F36D0 = 120;
            func_0015DF10(9);
            D_801F3674 = 1;
            return;
        }
    }
    for (i = 0; i < 8; i++)
        if (D_801F1039[i] == unit->squad_index)
            break;
    if (i != 8) {
        D_801F0DE0 = 9;
        D_801F36D0 = 45;
        D_801F3680 = 9;
        func_0015DF10(9);
        D_801F3674 = 1;
        D_801F0FE0 = 1;
        return;
    }

    func_800900C0(b040_icache_start, b040_icache_end - b040_icache_start);
    func_80090010(b040_dcache_start, b040_dcache_end - b040_dcache_start);
    func_8009DA50((u32)D_00165FC0, b040_dma_destination, (u32)D_00171EA0 - (u32)D_00165FC0);
    if (&b040_bss_start[0] != &b040_bss_end[0])
        func_80093380(b040_bss_start, b040_bss_end - b040_bss_start);
    /* KMC barrier: preserves mode store scheduling ahead of angle math. */
    do {
        D_801F0DE0 = 5;
    } while (0);
    D_801F365C = (s8)(s32)(unit->target_angle * 8.0f + 0.5f) % 8;
}

void func_0010CD0C(void)
{
    D_801F3658 = -1;
    func_800900C0(overlay_a_icache_text_start,
        (u32)overlay_a_icache_data_start - (u32)overlay_a_icache_text_start);
    func_80090010(overlay_a_dcache_data_start,
        (u32)overlay_a_dcache_bss_start - (u32)overlay_a_dcache_data_start);
    func_8009DA50((u32)overlay_a_dma_rom_start, overlay_a_dma_text_start,
        (u32)overlay_a_dma_rom_end - (u32)overlay_a_dma_rom_start);
    if (&overlay_a_bss_start[0] != &overlay_a_bss_end[0]) {
        func_80093380(overlay_a_bss_start,
            (u32)overlay_a_bss_end - (u32)overlay_a_bss_start);
    }
    func_802173B0(1);
}

void func_0010CDA4(void)
{
    func_800900C0(bc4c_icache_start,
        (u32)bc4c_icache_end - (u32)bc4c_icache_start);
    func_80090010(bc4c_dcache_start,
        (u32)bc4c_dcache_end - (u32)bc4c_dcache_start);
    func_8009DA50((u32)D_001A4C10, bc4c_dma_destination,
        (u32)D_001A9290 - (u32)D_001A4C10);
    if (&bc4c_bss_start[0] != &bc4c_bss_end[0]) {
        func_80093380(bc4c_bss_start,
            (u32)bc4c_bss_end - (u32)bc4c_bss_start);
    }
    D_801F0DE0 = 0x20;
    D_80219550 = 1;
    D_801F3658 = -1;
    D_801F365D |= 1;
}

void func_0010CE60(void)
{
    D_801F0DE0 = 9;
    D_801F3680 = 13;
    if (func_00130794() != 0) {
        D_801F36D0 = 0x2F;
    } else if (D_80186210(0x11) != 0) {
        D_801F36D0 = 0x35;
    } else {
        D_801F36D0 = 0x23;
    }
    D_801F3674 = 2;
}

static __inline__ int members_available(u8 *member)
{
    int i;
    for (i = 0; i < 5; ++i)
        if (member[i] != 0xff && !func_0012DA10(g_map_unit_ptrs[member[i]]))
            return 0;
    return 1;
}

static s32 *func_0010CEC0(void)
{
    s32 count = 0, index = 0;
    /* These two passes independently scan the five-member rows. */
    u8 *fill_rows = (u8 *)D_801969BA;
    s32 *indices;
    MapUnit *unit;
    u32 flags;
    u8 *count_rows = (u8 *)D_801969BA;

    for (; index < 30; ++index) {
        unit = g_map_unit_ptrs[index];
        flags = unit->flags;
        if ((flags & 0x19) == 0x18) {
            if ((flags & MAP_UNIT_FLAG_LEGION_FOLLOWER) && (!(D_801971F1[unit->squad_index][0] & 2) ||
                    !members_available(count_rows + func_0012E968(unit) * 11)))
                continue;
            if (func_0012F010(index)) continue;
        } else {
            if ((flags & 0x39) != 0x19 || func_0012F010(index) || (unit->flags & 0xc0) == 0x40)
                continue;
        }
        if (func_0012DA10(unit) && !func_0012DA9C(unit))
            ++count;
    }
    if (count != 0) {
        indices = resource_alloc((count + 1) * sizeof(*indices));
        count = 0;
        for (index = 0; index < 30; ++index) {
            unit = g_map_unit_ptrs[index];
            flags = unit->flags;
            if ((flags & 0x19) == 0x18) {
                if ((flags & MAP_UNIT_FLAG_LEGION_FOLLOWER) && (!(D_801971F1[unit->squad_index][0] & 2) ||
                    !members_available(fill_rows + func_0012E968(unit) * 11)))
                    continue;
                if (func_0012F010(index)) continue;
            } else {
                if ((flags & 0x39) != 0x19 || func_0012F010(index) || (unit->flags & 0xc0) == 0x40)
                    continue;
            }
            if (func_0012DA10(unit) && !func_0012DA9C(unit))
                indices[count++] = index;
        }
        indices[count] = -1;
        return func_0012DC0C(indices, 0);
    }
    return 0;
}

static __inline__ s16 unit_limit(void)
{
    /* Both paths return ten. The short return preserves KMC's result copy. */
    if (func_801DD244()) {
        return 10;
    }
    return 10;
}

s32 func_0010D1E8(void)
{
    s32 index;
    s32 count = 0;
    s32 limit;
    /* The retail frame reserves 16 additional bytes without reading them. */
    u8 frame_padding[16];

    for (index = 0; index < g_map_unit_active_count; index++) {
        MapUnit *unit = g_map_unit_ptrs[index];
        if ((unit->flags & MAP_UNIT_FLAG_ACTIVE) && unit->squad_index < SQUAD_RECORD_COUNT) {
            if ((unit->flags & 0x30) == 0x30) {
                count++;
            }
        }
        if (!(unit->flags & 0x11)) {
            func_801F69FC((struct RuntimeUnit *)unit);
        }
    }
    limit = unit_limit();
    if (count >= limit) {
        return 0;
    }
    return limit - count;
}

void func_0010D2B0(void)
{
    s32 *list = func_0010CEC0();
    s32 i, count, remaining, limit;
    if (list) {
        count = 0;
        for (i = 0; i < g_map_unit_active_count; ++i) {
            MapUnit *unit = g_map_unit_ptrs[i];
            if ((unit->flags & MAP_UNIT_FLAG_ACTIVE) && unit->squad_index < SQUAD_RECORD_COUNT)
                count += (unit->flags & 0x30) == 0x30;
            if (!(unit->flags & 0x11))
                func_00147BDC(unit);
        }

        /* Both retail paths use the same capacity after querying the mode. */
        if (func_801DD244()) limit = 10;
        else limit = 10;
        remaining = 0;
        if (count < limit) remaining = limit - count;
        if (remaining) {
            D_801F0DE0 = 12;
            D_801F3658 = -1;
            D_801F39A8 = list;
            func_00131050();
            func_00156F38(0, D_801F39A8, D_801F0E00);
        } else {
            D_801F0DE0 = 9;
            D_801F3680 = -1;
            D_801F36D0 = 9;
            func_0015DF10(9);
            D_801F3674 = 1;
            resource_free(list);
        }
    } else {
        D_801F0DE0 = 9;
        D_801F3680 = -1;
        D_801F36D0 = 8;
        func_0015DF10(9);
        D_801F3674 = 1;
    }
}
