#include "common/syncprintf.h"
#include "common/types.h"
#include "game/army_records.h"
#include "game/map_unit.h"
#include "game/ovl03_terrain_height.h"
#include "game/stage_map_site.h"
#include "game/unit_cleanup.h"
#include "game/unit_record_lookup.h"

typedef float f32;

typedef struct RuntimeUnit {
    u32 unk_00;
    u32 unk_04;
    f32 unk_08, unk_0C, unk_10;
    s32 unk_14;
    f32 unk_18, unk_1C;
    u8 unk_20;
    u8 pad_21[3];
    s32 unk_24;
    u8 pad_28[0x24];
    f32 unk_4C, unk_50, unk_54;
    u8 pad_58[0xC];
    s32 unk_64;
    u8 pad_68[0x18];
    s32 unk_80, unk_84;
    u8 pad_88[9];
    u8 unk_91, unk_92;
} RuntimeUnit;

typedef struct { u8 bytes[18]; } WakeRecord18;

typedef double f64;

/* Four contiguous float operands form a typed view of the existing data.
   The member accesses reproduce this compiler's per-point alias/reload behavior;
   this does not establish the original source declaration. */
typedef struct WakeBounds {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    f32 field_0C;
} WakeBounds;

/* Numeric offsets and the 12-byte point stride are observed in this owner. */
typedef struct WakePoint { f32 x, y, z; } WakePoint;

typedef struct WakeOwnerView {
    u8 bytes_00[0x20];
    u8 count;
    u8 bytes_21[7];
    WakePoint points[3];
    f32 backup_x, backup_y, backup_z;
    s32 cells[3];
    s32 backup_cell;
} WakeOwnerView;

extern f32 D_801F0D9C[];
/* Reload the upper bounds for every point in a multi-point update. */
extern volatile f32 D_801F0DA0;
extern volatile f32 D_801F0DA4;
extern u8 D_801971F1[][25];
extern WakeRecord18 D_801F0E76[];
extern WakeBounds D_801F0D98;
extern u8 D_800E7AB9;

static const f64 D_801EE610;
static const f64 D_801EE618;
static const f64 D_801EE620;
static const f64 D_801EE628;
static const f64 D_801EE630;

extern u8 D_801F0E1A[][10];
extern u8 D_801F0E1B[][10];
extern u8 D_801F0E1C[][10];
extern u8 D_801F0E1D[][10];
extern u8 D_801F0E1E[][10];
extern u8 D_801F0E1F[][10];
extern u8 D_801971F2[][25];
extern u16 D_80195578[][26];
extern u16 D_80195576[][26];
extern u8 D_80195593[][52];
extern u8 D_80195592[][52];
extern u16 g_stage_clock_hour;
extern u16 D_801F0EBA;
extern u8 D_801F0FDE;
extern u8 D_801F0EBF[][18];
extern u8 D_801F0ECF[][18];
extern u8 D_801F0E80[][18];
extern u8 D_8018F481;
extern u16 D_801951F0;
extern u16 D_80195214;
extern u16 D_80195238;
extern u16 D_801952A4;
extern char D_801EE638[];
extern u16 D_8019532C[];

extern void map_unit_set_squad_deployed_flag(const void *unit);
extern void D_801B2B78(void *unit);
extern void func_0005c090(s32 index, s32 value);
extern s32 func_0005c110(s32 index);
extern u32 func_0014F300(s32 source_word);
extern void stage_squad_compact_items(void *record);
extern void func_00131050(void);
extern void func_00147FB8(int unused_first, int source_word);
extern void func_0015DF10(u32 value);

static void eset_apply_section2_node(RuntimeUnit *unit, WakeRecord18 *record);

/* Complete logical body; original four-byte physical lead stays in ASM. */
void func_00120BC0(RuntimeUnit *unit, f32 arg1, f32 arg2, f32 arg3, s32 arg4)
{
    unit->unk_0C = arg2;
    unit->unk_08 = arg1;
    unit->unk_10 = arg3;
    /* Reuse the float arguments so KMC preserves the native calculation order. */
    arg3 -= D_801F0D9C[0];
    arg3 *= 64.0f;
    arg3 /= D_801F0DA4 - D_801F0D9C[0];
    arg1 -= D_801F0D98.field_00;
    arg1 *= 64.0f;
    arg1 /= D_801F0DA0 - D_801F0D98.field_00;
    unit->unk_14 = ((s32)arg3 << 6) + (s32)arg1;
    unit->unk_4C = unit->unk_08;
    unit->unk_50 = unit->unk_0C;
    unit->unk_54 = unit->unk_10;
    unit->unk_64 = unit->unk_14;
    unit->unk_18 = 0.75f;
    unit->unk_1C = 0.75f;
    unit->unk_00 |= 1;
    map_unit_set_squad_deployed_flag(unit);
    unit->unk_84 = -1;
    unit->unk_80 = -1;
    unit->unk_91 = 0;
    unit->unk_92 = 0;
    unit->unk_20 = 0;
    unit->unk_24 = 0;
    unit->unk_00 &= ~4;
    unit->unk_00 &= ~0x200;
    if (arg4) {
        /* The final conditional flag update reloads the word in retail. */
        ((volatile RuntimeUnit *)unit)->unk_00 |= 0x00800000;
    }
}

#define UNIT_FIELD(type, offset) (*(type *)((u8 *)unit + (offset)))

void func_00120CF0(RuntimeUnit *unit, f32 arg1, f32 arg2, f32 arg3)
{
    u32 flags;
    func_001072B8(unit);
    /* Byte views preserve this compiler's flag-read and reset-store order.
       A disjoint-field struct lets it move the resets past the float work. */
    flags = UNIT_FIELD(u32, 0x00);
    UNIT_FIELD(s32, 0x84) = -1;
    UNIT_FIELD(s32, 0x80) = -1;
    UNIT_FIELD(u8, 0x91) = 0;
    UNIT_FIELD(s32, 0x88) = 0;
    UNIT_FIELD(u8, 0x92) = 0;
    UNIT_FIELD(f32, 0x28) = arg1;
    UNIT_FIELD(f32, 0x2C) = arg2;
    UNIT_FIELD(f32, 0x30) = arg3;
    UNIT_FIELD(u32, 0x00) = flags & ~2;
    /* Destructive float updates retain the original saved-register lifetimes. */
    arg3 -= D_801F0D9C[0];
    arg3 *= 64.0f;
    arg3 /= D_801F0DA4 - D_801F0D9C[0];
    arg1 -= D_801F0D98.field_00;
    arg1 *= 64.0f;
    arg1 /= D_801F0DA0 - D_801F0D98.field_00;
    UNIT_FIELD(u8, 0x20) = 1;
    UNIT_FIELD(s32, 0x24) = 1;
    UNIT_FIELD(u32, 0x00) &= ~4;
    UNIT_FIELD(u32, 0x00) &= ~0x200;
    UNIT_FIELD(u32, 0x00) |= 2;
    UNIT_FIELD(u32, 0x00) &= ~0x00800000;
    UNIT_FIELD(s32, 0x58) = ((s32)arg3 << 6) + (s32)arg1;
}

static inline s32 CellP120(f32 x, f32 z) {
    f32 z0 = *(volatile f32 *)D_801F0D9C;
    f32 x0;
    z -= z0;
    z *= 64.0f;
    z /= D_801F0DA4 - z0;
    x0 = D_801F0D98.field_00;
    x -= x0;
    x *= 64.0f;
    x /= D_801F0DA0 - x0;
    return ((s32)z << 6) + (s32)x;
}

void func_00120E10(u8 *o, f32 x, f32 y, f32 z, f32 x2, f32 y2, f32 z2) {
    s32 c;
    D_801B2B78(o);
    (*(s32 *)((u8 *)(o) + (0x84))) = -1;
    (*(s32 *)((u8 *)(o) + (0x80))) = -1;
    o[0x91] = 0;
    (*(s32 *)((u8 *)(o) + (0x88))) = 0;
    o[0x92] = 0;
    (*(f32 *)((u8 *)(o) + (0x28))) = x;
    (*(f32 *)((u8 *)(o) + (0x2C))) = y;
    (*(f32 *)((u8 *)(o) + (0x30))) = z;
    (*(u32 *)((u8 *)(o) + (0))) &= ~2;
    c = CellP120(x, z);
    (*(f32 *)((u8 *)(o) + (0x34))) = x2;
    (*(f32 *)((u8 *)(o) + (0x38))) = y2;
    (*(f32 *)((u8 *)(o) + (0x3C))) = z2;
    (*(s32 *)((u8 *)(o) + (0x58))) = c;
    c = CellP120(x2, z2);
    o[0x20] = 2;
    (*(s32 *)((u8 *)(o) + (0x24))) = 1;
    (*(u32 *)((u8 *)(o) + (0))) &= ~4;
    (*(u32 *)((u8 *)(o) + (0))) &= ~0x200;
    (*(u32 *)((u8 *)(o) + (0))) |= 2;
    (*(u32 *)((u8 *)(o) + (0))) &= ~0x800000;
    (*(s32 *)((u8 *)(o) + (0x5C))) = c;
}

void func_00120FC4(u8 *o, f32 x, f32 y, f32 z, f32 x2, f32 y2, f32 z2, f32 x3, f32 y3, f32 z3) {
    s32 c;
    D_801B2B78(o);
    (*(s32 *)((u8 *)(o) + (0x84))) = -1;
    (*(s32 *)((u8 *)(o) + (0x80))) = -1;
    o[0x91] = 0;
    (*(s32 *)((u8 *)(o) + (0x88))) = 0;
    o[0x92] = 0;
    (*(f32 *)((u8 *)(o) + (0x28))) = x;
    (*(f32 *)((u8 *)(o) + (0x2C))) = y;
    (*(f32 *)((u8 *)(o) + (0x30))) = z;
    (*(u32 *)((u8 *)(o) + (0))) &= ~2;
    c = CellP120(x, z);
    (*(f32 *)((u8 *)(o) + (0x34))) = x2;
    (*(f32 *)((u8 *)(o) + (0x38))) = y2;
    (*(f32 *)((u8 *)(o) + (0x3C))) = z2;
    (*(s32 *)((u8 *)(o) + (0x58))) = c;
    c = CellP120(x2, z2);
    (*(f32 *)((u8 *)(o) + (0x40))) = x3;
    (*(f32 *)((u8 *)(o) + (0x44))) = y3;
    (*(f32 *)((u8 *)(o) + (0x48))) = z3;
    (*(s32 *)((u8 *)(o) + (0x5C))) = c;
    c = CellP120(x3, z3);
    o[0x20] = 3;
    (*(s32 *)((u8 *)(o) + (0x24))) = 1;
    (*(s32 *)((u8 *)(o) + (0x60))) = c;
    (*(u32 *)((u8 *)(o) + (0))) &= ~4;
    (*(u32 *)((u8 *)(o) + (0))) &= ~0x200;
    (*(u32 *)((u8 *)(o) + (0))) |= 2;
    (*(u32 *)((u8 *)(o) + (0))) &= ~0x800000;
}

void func_001211F8(u8 *o, f32 x, f32 y, f32 z) {
    D_801B2B78(o);
    o[0x91] = 0;
    (*(s32 *)((u8 *)(o) + (0x84))) = -1;
    (*(s32 *)((u8 *)(o) + (0x80))) = -1;
    (*(s32 *)((u8 *)(o) + (0x88))) = 0;
    o[0x92] = 0;
    (*(f32 *)((u8 *)(o) + (0x28))) = x;
    (*(f32 *)((u8 *)(o) + (0x2C))) = y;
    (*(f32 *)((u8 *)(o) + (0x30))) = z;
    (*(u32 *)((u8 *)(o) + (0))) &= ~2;
    z -= D_801F0D9C[0];
    z *= 64.0f;
    z /= D_801F0DA4 - D_801F0D9C[0];
    x -= D_801F0D98.field_00;
    x *= 64.0f;
    x /= D_801F0DA0 - D_801F0D98.field_00;
    o[0x20] = 1;
    (*(s32 *)((u8 *)(o) + (0x24))) = 1;
    (*(u32 *)((u8 *)(o) + (0))) &= ~4;
    (*(u32 *)((u8 *)(o) + (0))) &= ~0x200;
    (*(u32 *)((u8 *)(o) + (0))) |= 2;
    (*(u32 *)((u8 *)(o) + (0))) &= ~0x800000;
    o[0x91] = 1;
    (*(s32 *)((u8 *)(o) + (0x84))) = -1;
    (*(s32 *)((u8 *)(o) + (0x58))) = ((s32)z << 6) + (s32)x;
}

static inline s32 CellV120(f32 x, f32 z) {
    f32 z0 = D_801F0D9C[0];
    f32 x0;
    z -= z0;
    z *= 64.0f;
    z /= D_801F0DA4 - z0;
    x0 = D_801F0D98.field_00;
    x -= x0;
    x *= 64.0f;
    x /= D_801F0DA0 - x0;
    return ((s32)z << 6) + (s32)x;
}

void func_00121320(u8 *o, f32 x, f32 y, f32 z, f32 x2, f32 y2, f32 z2) {
    s32 c;
    D_801B2B78(o);
    o[0x91] = 0;
    (*(s32 *)((u8 *)(o) + (0x84))) = -1;
    (*(s32 *)((u8 *)(o) + (0x80))) = -1;
    (*(s32 *)((u8 *)(o) + (0x88))) = 0;
    o[0x92] = 0;
    (*(f32 *)((u8 *)(o) + (0x28))) = x;
    (*(f32 *)((u8 *)(o) + (0x2C))) = y;
    (*(f32 *)((u8 *)(o) + (0x30))) = z;
    (*(u32 *)((u8 *)(o) + (0))) &= ~2;
    c = CellV120(x, z);
    (*(f32 *)((u8 *)(o) + (0x34))) = x2;
    (*(f32 *)((u8 *)(o) + (0x38))) = y2;
    (*(f32 *)((u8 *)(o) + (0x3C))) = z2;
    (*(s32 *)((u8 *)(o) + (0x58))) = c;
    c = CellV120(x2, z2);
    o[0x20] = 2;
    (*(s32 *)((u8 *)(o) + (0x24))) = 1;
    (*(u32 *)((u8 *)(o) + (0))) &= ~4;
    (*(u32 *)((u8 *)(o) + (0))) &= ~0x200;
    (*(u32 *)((u8 *)(o) + (0))) |= 2;
    (*(u32 *)((u8 *)(o) + (0))) &= ~0x800000;
    o[0x91] = 1;
    (*(s32 *)((u8 *)(o) + (0x84))) = -1;
    (*(s32 *)((u8 *)(o) + (0x5C))) = c;
}

void func_001214E0(u8 *o, f32 x, f32 y, f32 z, f32 x2, f32 y2, f32 z2, f32 x3, f32 y3, f32 z3) {
    s32 c;
    D_801B2B78(o);
    o[0x91] = 0;
    (*(s32 *)((u8 *)(o) + (0x84))) = -1;
    (*(s32 *)((u8 *)(o) + (0x80))) = -1;
    (*(s32 *)((u8 *)(o) + (0x88))) = 0;
    o[0x92] = 0;
    (*(f32 *)((u8 *)(o) + (0x28))) = x;
    (*(f32 *)((u8 *)(o) + (0x2C))) = y;
    (*(f32 *)((u8 *)(o) + (0x30))) = z;
    (*(u32 *)((u8 *)(o) + (0))) &= ~2;
    c = CellV120(x, z);
    (*(f32 *)((u8 *)(o) + (0x34))) = x2;
    (*(f32 *)((u8 *)(o) + (0x38))) = y2;
    (*(f32 *)((u8 *)(o) + (0x3C))) = z2;
    (*(s32 *)((u8 *)(o) + (0x58))) = c;
    c = CellV120(x2, z2);
    (*(f32 *)((u8 *)(o) + (0x40))) = x3;
    (*(f32 *)((u8 *)(o) + (0x44))) = y3;
    (*(f32 *)((u8 *)(o) + (0x48))) = z3;
    (*(s32 *)((u8 *)(o) + (0x5C))) = c;
    c = CellV120(x3, z3);
    o[0x20] = 3;
    (*(s32 *)((u8 *)(o) + (0x24))) = 1;
    (*(s32 *)((u8 *)(o) + (0x60))) = c;
    (*(u32 *)((u8 *)(o) + (0))) &= ~4;
    (*(u32 *)((u8 *)(o) + (0))) &= ~0x200;
    (*(u32 *)((u8 *)(o) + (0))) |= 2;
    (*(u32 *)((u8 *)(o) + (0))) &= ~0x800000;
    o[0x91] = 1;
    (*(s32 *)((u8 *)(o) + (0x84))) = -1;
}

void func_00121724(RuntimeUnit *unit, f32 arg1, f32 arg2, f32 arg3)
{
    u32 flags;
    func_001072B8(unit);
    /* Byte views preserve this compiler's flag-read and reset-store order.
       A disjoint-field struct lets it move the resets past the float work. */
    flags = UNIT_FIELD(u32, 0x00);
    UNIT_FIELD(u8, 0x91) = 0;
    UNIT_FIELD(s32, 0x84) = -1;
    UNIT_FIELD(s32, 0x80) = -1;
    UNIT_FIELD(s32, 0x88) = 0;
    UNIT_FIELD(u8, 0x92) = 0;
    UNIT_FIELD(f32, 0x28) = arg1;
    UNIT_FIELD(f32, 0x2C) = arg2;
    UNIT_FIELD(f32, 0x30) = arg3;
    UNIT_FIELD(u32, 0x00) = flags & ~2;
    /* Destructive float updates retain the original saved-register lifetimes. */
    arg3 -= D_801F0D9C[0];
    arg3 *= 64.0f;
    arg3 /= D_801F0DA4 - D_801F0D9C[0];
    arg1 -= D_801F0D98.field_00;
    arg1 *= 64.0f;
    arg1 /= D_801F0DA0 - D_801F0D98.field_00;
    UNIT_FIELD(u8, 0x20) = 1;
    UNIT_FIELD(s32, 0x24) = 1;
    UNIT_FIELD(u8, 0x91) = 2;
    UNIT_FIELD(s32, 0x88) = 90;
    UNIT_FIELD(u32, 0x00) &= ~4;
    UNIT_FIELD(u32, 0x00) &= ~0x200;
    UNIT_FIELD(u32, 0x00) |= 2;
    UNIT_FIELD(u32, 0x00) &= ~0x00800000;
    UNIT_FIELD(s32, 0x84) = -1;
    UNIT_FIELD(s32, 0x58) = ((s32)arg3 << 6) + (s32)arg1;
}

void func_00121858(u8 *o, f32 x, f32 y, f32 z, f32 x2, f32 y2, f32 z2) {
    s32 c;
    D_801B2B78(o);
    o[0x91] = 0;
    (*(s32 *)((u8 *)(o) + (0x84))) = -1;
    (*(s32 *)((u8 *)(o) + (0x80))) = -1;
    (*(s32 *)((u8 *)(o) + (0x88))) = 0;
    o[0x92] = 0;
    (*(f32 *)((u8 *)(o) + (0x28))) = x;
    (*(f32 *)((u8 *)(o) + (0x2C))) = y;
    (*(f32 *)((u8 *)(o) + (0x30))) = z;
    (*(u32 *)((u8 *)(o) + (0))) &= ~2;
    c = CellV120(x, z);
    (*(f32 *)((u8 *)(o) + (0x34))) = x2;
    (*(f32 *)((u8 *)(o) + (0x38))) = y2;
    (*(f32 *)((u8 *)(o) + (0x3C))) = z2;
    (*(s32 *)((u8 *)(o) + (0x58))) = c;
    c = CellV120(x2, z2);
    o[0x20] = 2;
    (*(s32 *)((u8 *)(o) + (0x24))) = 1;
    (*(u32 *)((u8 *)(o) + (0))) &= ~4;
    (*(u32 *)((u8 *)(o) + (0))) &= ~0x200;
    (*(u32 *)((u8 *)(o) + (0))) |= 2;
    (*(u32 *)((u8 *)(o) + (0))) &= ~0x800000;
    o[0x91] = 2;
    (*(s32 *)((u8 *)(o) + (0x84))) = -1;
    (*(s32 *)((u8 *)(o) + (0x88))) = 90;
    (*(s32 *)((u8 *)(o) + (0x5C))) = c;
}

void func_00121A1C(u8 *o, f32 x, f32 y, f32 z, f32 x2, f32 y2, f32 z2, f32 x3, f32 y3, f32 z3) {
    s32 c;
    D_801B2B78(o);
    o[0x91] = 0;
    (*(s32 *)((u8 *)(o) + (0x84))) = -1;
    (*(s32 *)((u8 *)(o) + (0x80))) = -1;
    (*(s32 *)((u8 *)(o) + (0x88))) = 0;
    o[0x92] = 0;
    (*(f32 *)((u8 *)(o) + (0x28))) = x;
    (*(f32 *)((u8 *)(o) + (0x2C))) = y;
    (*(f32 *)((u8 *)(o) + (0x30))) = z;
    (*(u32 *)((u8 *)(o) + (0))) &= ~2;
    c = CellV120(x, z);
    (*(f32 *)((u8 *)(o) + (0x34))) = x2;
    (*(f32 *)((u8 *)(o) + (0x38))) = y2;
    (*(f32 *)((u8 *)(o) + (0x3C))) = z2;
    (*(s32 *)((u8 *)(o) + (0x58))) = c;
    c = CellV120(x2, z2);
    (*(f32 *)((u8 *)(o) + (0x40))) = x3;
    (*(f32 *)((u8 *)(o) + (0x44))) = y3;
    (*(f32 *)((u8 *)(o) + (0x48))) = z3;
    (*(s32 *)((u8 *)(o) + (0x5C))) = c;
    c = CellV120(x3, z3);
    o[0x20] = 3;
    (*(s32 *)((u8 *)(o) + (0x24))) = 1;
    (*(s32 *)((u8 *)(o) + (0x60))) = c;
    (*(u32 *)((u8 *)(o) + (0))) &= ~4;
    (*(u32 *)((u8 *)(o) + (0))) &= ~0x200;
    (*(u32 *)((u8 *)(o) + (0))) |= 2;
    (*(u32 *)((u8 *)(o) + (0))) &= ~0x800000;
    o[0x91] = 2;
    (*(s32 *)((u8 *)(o) + (0x84))) = -1;
    (*(s32 *)((u8 *)(o) + (0x88))) = 90;
}

void func_00121C68(u8 *u, f32 v) {
    D_801B2B78(u);
    (*(u32 *)((u8 *)(u) + (0))) &= ~2;
    u[0x91] = 0;
    (*(s32 *)((u8 *)(u) + (0x88))) = 0;
    u[0x92] = 0;
    (*(f32 *)((u8 *)(u) + (0x1C))) = v;
    (*(s32 *)((u8 *)(u) + (0x84))) = -1;
    (*(u32 *)((u8 *)(u) + (0))) |= 2;
}

void func_00121CCC(u8 *u) {
    D_801B2B78(u);
    (*(u32 *)((u8 *)(u) + (0))) &= ~2;
    u[0x91] = 0;
    (*(s32 *)((u8 *)(u) + (0x88))) = 0;
    (*(s32 *)((u8 *)(u) + (0x84))) = -1;
    u[0x92] = 1;
    (*(f32 *)((u8 *)(u) + (0x9C))) = -1.0f;
    (*(u32 *)((u8 *)(u) + (0))) &= ~0x800000;
}

void func_00121D38(u8 *u) {
    D_801B2B78(u);
    (*(u32 *)((u8 *)(u) + (0))) &= ~2;
    u[0x91] = 0;
    (*(s32 *)((u8 *)(u) + (0x88))) = 0;
    (*(f32 *)((u8 *)(u) + (0x88))) = 0.0f;
    (*(s32 *)((u8 *)(u) + (0x84))) = -1;
    u[0x92] = 2;
    (*(f32 *)((u8 *)(u) + (0x9C))) = -1.0f;
    (*(u32 *)((u8 *)(u) + (0))) &= ~0x800000;
}

void func_00121DA8(RuntimeUnit *unit)
{
    u32 flags = UNIT_FIELD(u32, 0x00);
    s32 state;
    u32 reset_flags;
    u32 stop_flags;
    f32 field08, field0C, field10;
    s32 field14;

    if (flags & 0x10) {
        UNIT_FIELD(u32, 0x00) = flags | 1;
        D_801971F1[UNIT_FIELD(u8, 0x04)][0] |= 4;
        func_0010746C(unit);
        reset_flags = UNIT_FIELD(u32, 0x00);
        field08 = UNIT_FIELD(f32, 0x08);
        field0C = UNIT_FIELD(f32, 0x0C);
        field10 = UNIT_FIELD(f32, 0x10);
        field14 = UNIT_FIELD(s32, 0x14);
        state = UNIT_FIELD(u8, 0xBA);
        UNIT_FIELD(s32, 0x88) = 0;
        UNIT_FIELD(u8, 0x92) = 0;
        UNIT_FIELD(u8, 0x91) = 0;
        UNIT_FIELD(s32, 0x80) = -1;
        UNIT_FIELD(s32, 0x84) = -1;
        reset_flags &= ~0x00800000;
        reset_flags &= ~0x2000;
        UNIT_FIELD(u32, 0x00) = reset_flags;
        UNIT_FIELD(f32, 0x4C) = field08;
        UNIT_FIELD(f32, 0x50) = field0C;
        UNIT_FIELD(f32, 0x54) = field10;
        UNIT_FIELD(s32, 0x64) = field14;
        switch (state) {
        case 0:
            break;
        case 1:
            break;
        case 2:
            UNIT_FIELD(u32, 0x00) |= 0x00800000;
            break;
        case 3:
            func_001072B8(unit);
            UNIT_FIELD(u32, 0x00) &= ~2;
            /* Preserve the second retail flag read after the preceding mask store.
               This is a compiler scheduling requirement, not an asynchronous-state claim. */
            stop_flags = *(volatile u32 *)unit;
            UNIT_FIELD(u8, 0x91) = 0;
            UNIT_FIELD(s32, 0x84) = -1;
            UNIT_FIELD(s32, 0x88) = 0;
            UNIT_FIELD(u8, 0x92) = 1;
            UNIT_FIELD(f32, 0x9C) = -1.0f;
            stop_flags &= ~0x00800000;
            UNIT_FIELD(u32, 0x00) = stop_flags;
            break;
        default:
            eset_apply_section2_node(unit, &D_801F0E76[UNIT_FIELD(u8, 0xBA)]);
            break;
        }
    }
}

#define WAKE_FIELD(base,type,offset) (*(type)((s8 *)(base)+(offset)))

/* By-value publishers retain each point across the cleanup call. Count-three
   publishers carry the middle components as raw words, as in the retail copy. */
static inline s32 wake_grid_cell(f32 x, f32 z)
{
    f32 base_z;
    f32 base_x;
    /* Keep the member reads with each point conversion. The typed view retains
       the observed bound reloads across the preceding point stores. */
    base_z = D_801F0D98.field_04;
    z -= base_z;
    z *= 64.0f;
    z /= D_801F0D98.field_0C - base_z;
    base_x = D_801F0D98.field_00;
    x -= base_x;
    x *= 64.0f;
    x /= D_801F0D98.field_08 - base_x;
    return ((s32)z << 6) + (s32)x;
}

static inline void wake_publish1_mode0(void *unit, f32 x0, f32 y0, f32 z0, s32 tag)
{
    u32 flags;
    func_001072B8(unit);
    flags = WAKE_FIELD(unit, u32 *, 0);
    WAKE_FIELD(unit, s32 *, 0x84) = -1;
    WAKE_FIELD(unit, s32 *, 0x80) = -1;
    WAKE_FIELD(unit, u8 *, 0x91) = 0;
    WAKE_FIELD(unit, s32 *, 0x88) = 0;
    WAKE_FIELD(unit, u8 *, 0x92) = 0;
    WAKE_FIELD(unit, u32 *, 0) = flags & ~2;
    WAKE_FIELD(unit, f32 *, 0x28) = x0;
    WAKE_FIELD(unit, f32 *, 0x2c) = y0;
    WAKE_FIELD(unit, f32 *, 0x30) = z0;
    WAKE_FIELD(unit, s32 *, 0x58) = wake_grid_cell(x0, z0);
    WAKE_FIELD(unit, u8 *, 0x20) = 1;
    WAKE_FIELD(unit, s32 *, 0x24) = tag;
    WAKE_FIELD(unit, u32 *, 0) &= ~4;
    WAKE_FIELD(unit, u32 *, 0) &= ~0x200;
    WAKE_FIELD(unit, u32 *, 0) |= 2;
    WAKE_FIELD(unit, u32 *, 0) &= ~0x00800000;
}

static inline void wake_publish1_mode1(void *unit, f32 x0, f32 y0, f32 z0, s32 tag)
{
    u32 flags;
    func_001072B8(unit);
    flags = WAKE_FIELD(unit, u32 *, 0);
    WAKE_FIELD(unit, u8 *, 0x91) = 0;
    WAKE_FIELD(unit, s32 *, 0x84) = -1;
    WAKE_FIELD(unit, s32 *, 0x80) = -1;
    WAKE_FIELD(unit, s32 *, 0x88) = 0;
    WAKE_FIELD(unit, u8 *, 0x92) = 0;
    WAKE_FIELD(unit, u32 *, 0) = flags & ~2;
    WAKE_FIELD(unit, f32 *, 0x28) = x0;
    WAKE_FIELD(unit, f32 *, 0x2c) = y0;
    WAKE_FIELD(unit, f32 *, 0x30) = z0;
    WAKE_FIELD(unit, s32 *, 0x58) = wake_grid_cell(x0, z0);
    WAKE_FIELD(unit, u8 *, 0x20) = 1;
    WAKE_FIELD(unit, u8 *, 0x91) = 1;
    WAKE_FIELD(unit, s32 *, 0x24) = tag;
    WAKE_FIELD(unit, s32 *, 0x84) = -1;
    WAKE_FIELD(unit, u32 *, 0) &= ~4;
    WAKE_FIELD(unit, u32 *, 0) &= ~0x200;
    WAKE_FIELD(unit, u32 *, 0) |= 2;
    WAKE_FIELD(unit, u32 *, 0) &= ~0x00800000;
}

static inline void wake_publish1_mode2(void *unit, f32 x0, f32 y0, f32 z0, s32 tag)
{
    u32 flags;
    func_001072B8(unit);
    flags = WAKE_FIELD(unit, u32 *, 0);
    WAKE_FIELD(unit, u8 *, 0x91) = 0;
    WAKE_FIELD(unit, s32 *, 0x84) = -1;
    WAKE_FIELD(unit, s32 *, 0x80) = -1;
    WAKE_FIELD(unit, s32 *, 0x88) = 0;
    WAKE_FIELD(unit, u8 *, 0x92) = 0;
    WAKE_FIELD(unit, u32 *, 0) = flags & ~2;
    WAKE_FIELD(unit, f32 *, 0x28) = x0;
    WAKE_FIELD(unit, f32 *, 0x2c) = y0;
    WAKE_FIELD(unit, f32 *, 0x30) = z0;
    WAKE_FIELD(unit, s32 *, 0x58) = wake_grid_cell(x0, z0);
    WAKE_FIELD(unit, u8 *, 0x20) = 1;
    WAKE_FIELD(unit, u8 *, 0x91) = 2;
    WAKE_FIELD(unit, s32 *, 0x88) = 90;
    WAKE_FIELD(unit, s32 *, 0x24) = tag;
    WAKE_FIELD(unit, s32 *, 0x84) = -1;
    WAKE_FIELD(unit, u32 *, 0) &= ~4;
    WAKE_FIELD(unit, u32 *, 0) &= ~0x200;
    WAKE_FIELD(unit, u32 *, 0) |= 2;
    WAKE_FIELD(unit, u32 *, 0) &= ~0x00800000;
}

static inline void wake_publish2_mode0(void *unit, f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, s32 tag)
{
    u32 flags;
    func_001072B8(unit);
    flags = WAKE_FIELD(unit, u32 *, 0);
    WAKE_FIELD(unit, s32 *, 0x84) = -1;
    WAKE_FIELD(unit, s32 *, 0x80) = -1;
    WAKE_FIELD(unit, u8 *, 0x91) = 0;
    WAKE_FIELD(unit, s32 *, 0x88) = 0;
    WAKE_FIELD(unit, u8 *, 0x92) = 0;
    WAKE_FIELD(unit, u32 *, 0) = flags & ~2;
    WAKE_FIELD(unit, f32 *, 0x28) = x0;
    WAKE_FIELD(unit, f32 *, 0x2c) = y0;
    WAKE_FIELD(unit, f32 *, 0x30) = z0;
    WAKE_FIELD(unit, s32 *, 0x58) = wake_grid_cell(x0, z0);
    WAKE_FIELD(unit, f32 *, 0x34) = x1;
    WAKE_FIELD(unit, f32 *, 0x38) = y1;
    WAKE_FIELD(unit, f32 *, 0x3c) = z1;
    WAKE_FIELD(unit, s32 *, 0x5c) = wake_grid_cell(x1, z1);
    WAKE_FIELD(unit, u8 *, 0x20) = 2;
    WAKE_FIELD(unit, s32 *, 0x24) = tag;
    WAKE_FIELD(unit, u32 *, 0) &= ~4;
    WAKE_FIELD(unit, u32 *, 0) &= ~0x200;
    WAKE_FIELD(unit, u32 *, 0) |= 2;
    WAKE_FIELD(unit, u32 *, 0) &= ~0x00800000;
}

static inline void wake_publish2_mode1(void *unit, f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, s32 tag)
{
    u32 flags;
    func_001072B8(unit);
    flags = WAKE_FIELD(unit, u32 *, 0);
    WAKE_FIELD(unit, u8 *, 0x91) = 0;
    WAKE_FIELD(unit, s32 *, 0x84) = -1;
    WAKE_FIELD(unit, s32 *, 0x80) = -1;
    WAKE_FIELD(unit, s32 *, 0x88) = 0;
    WAKE_FIELD(unit, u8 *, 0x92) = 0;
    WAKE_FIELD(unit, u32 *, 0) = flags & ~2;
    WAKE_FIELD(unit, f32 *, 0x28) = x0;
    WAKE_FIELD(unit, f32 *, 0x2c) = y0;
    WAKE_FIELD(unit, f32 *, 0x30) = z0;
    WAKE_FIELD(unit, s32 *, 0x58) = wake_grid_cell(x0, z0);
    WAKE_FIELD(unit, f32 *, 0x34) = x1;
    WAKE_FIELD(unit, f32 *, 0x38) = y1;
    WAKE_FIELD(unit, f32 *, 0x3c) = z1;
    WAKE_FIELD(unit, s32 *, 0x5c) = wake_grid_cell(x1, z1);
    WAKE_FIELD(unit, u8 *, 0x20) = 2;
    WAKE_FIELD(unit, u32 *, 0) &= ~4;
    WAKE_FIELD(unit, u32 *, 0) &= ~0x200;
    WAKE_FIELD(unit, u32 *, 0) |= 2;
    WAKE_FIELD(unit, u32 *, 0) &= ~0x00800000;
    WAKE_FIELD(unit, s32 *, 0x24) = tag;
    WAKE_FIELD(unit, u8 *, 0x91) = 1;
    WAKE_FIELD(unit, s32 *, 0x84) = -1;
}

static inline void wake_publish2_mode2(void *unit, f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, s32 tag)
{
    u32 flags;
    func_001072B8(unit);
    flags = WAKE_FIELD(unit, u32 *, 0);
    WAKE_FIELD(unit, u8 *, 0x91) = 0;
    WAKE_FIELD(unit, s32 *, 0x84) = -1;
    WAKE_FIELD(unit, s32 *, 0x80) = -1;
    WAKE_FIELD(unit, s32 *, 0x88) = 0;
    WAKE_FIELD(unit, u8 *, 0x92) = 0;
    WAKE_FIELD(unit, u32 *, 0) = flags & ~2;
    WAKE_FIELD(unit, f32 *, 0x28) = x0;
    WAKE_FIELD(unit, f32 *, 0x2c) = y0;
    WAKE_FIELD(unit, f32 *, 0x30) = z0;
    WAKE_FIELD(unit, s32 *, 0x58) = wake_grid_cell(x0, z0);
    WAKE_FIELD(unit, f32 *, 0x34) = x1;
    WAKE_FIELD(unit, f32 *, 0x38) = y1;
    WAKE_FIELD(unit, f32 *, 0x3c) = z1;
    WAKE_FIELD(unit, s32 *, 0x5c) = wake_grid_cell(x1, z1);
    WAKE_FIELD(unit, u8 *, 0x20) = 2;
    WAKE_FIELD(unit, u32 *, 0) &= ~4;
    WAKE_FIELD(unit, u32 *, 0) &= ~0x200;
    WAKE_FIELD(unit, u32 *, 0) |= 2;
    WAKE_FIELD(unit, u32 *, 0) &= ~0x00800000;
    WAKE_FIELD(unit, s32 *, 0x24) = tag;
    WAKE_FIELD(unit, u8 *, 0x91) = 2;
    WAKE_FIELD(unit, s32 *, 0x84) = -1;
    WAKE_FIELD(unit, s32 *, 0x88) = 90;
}

static inline void wake_publish3_mode0(void *unit, f32 x0, u32 y0, f32 z0, f32 x1, u32 y1, f32 z1, f32 x2, u32 y2, f32 z2, s32 tag)
{
    u32 flags;
    func_001072B8(unit);
    flags = WAKE_FIELD(unit, u32 *, 0);
    WAKE_FIELD(unit, s32 *, 0x84) = -1;
    WAKE_FIELD(unit, s32 *, 0x80) = -1;
    WAKE_FIELD(unit, u8 *, 0x91) = 0;
    WAKE_FIELD(unit, s32 *, 0x88) = 0;
    WAKE_FIELD(unit, u8 *, 0x92) = 0;
    WAKE_FIELD(unit, u32 *, 0) = flags & ~2;
    WAKE_FIELD(unit, f32 *, 0x28) = x0;
    WAKE_FIELD(unit, u32 *, 0x2c) = y0;
    WAKE_FIELD(unit, f32 *, 0x30) = z0;
    WAKE_FIELD(unit, s32 *, 0x58) = wake_grid_cell(x0, z0);
    WAKE_FIELD(unit, f32 *, 0x34) = x1;
    WAKE_FIELD(unit, u32 *, 0x38) = y1;
    WAKE_FIELD(unit, f32 *, 0x3c) = z1;
    WAKE_FIELD(unit, s32 *, 0x5c) = wake_grid_cell(x1, z1);
    WAKE_FIELD(unit, f32 *, 0x40) = x2;
    WAKE_FIELD(unit, u32 *, 0x44) = y2;
    WAKE_FIELD(unit, f32 *, 0x48) = z2;
    WAKE_FIELD(unit, s32 *, 0x60) = wake_grid_cell(x2, z2);
    WAKE_FIELD(unit, u8 *, 0x20) = 3;
    WAKE_FIELD(unit, s32 *, 0x24) = tag;
    WAKE_FIELD(unit, u32 *, 0) &= ~4;
    WAKE_FIELD(unit, u32 *, 0) &= ~0x200;
    WAKE_FIELD(unit, u32 *, 0) |= 2;
    WAKE_FIELD(unit, u32 *, 0) &= ~0x00800000;
}

static inline void wake_publish3_mode1(void *unit, f32 x0, u32 y0, f32 z0, f32 x1, u32 y1, f32 z1, f32 x2, u32 y2, f32 z2, s32 tag)
{
    u32 flags;
    func_001072B8(unit);
    flags = WAKE_FIELD(unit, u32 *, 0);
    WAKE_FIELD(unit, u8 *, 0x91) = 0;
    WAKE_FIELD(unit, s32 *, 0x84) = -1;
    WAKE_FIELD(unit, s32 *, 0x80) = -1;
    WAKE_FIELD(unit, s32 *, 0x88) = 0;
    WAKE_FIELD(unit, u8 *, 0x92) = 0;
    WAKE_FIELD(unit, u32 *, 0) = flags & ~2;
    WAKE_FIELD(unit, f32 *, 0x28) = x0;
    WAKE_FIELD(unit, u32 *, 0x2c) = y0;
    WAKE_FIELD(unit, f32 *, 0x30) = z0;
    WAKE_FIELD(unit, s32 *, 0x58) = wake_grid_cell(x0, z0);
    WAKE_FIELD(unit, f32 *, 0x34) = x1;
    WAKE_FIELD(unit, u32 *, 0x38) = y1;
    WAKE_FIELD(unit, f32 *, 0x3c) = z1;
    WAKE_FIELD(unit, s32 *, 0x5c) = wake_grid_cell(x1, z1);
    WAKE_FIELD(unit, f32 *, 0x40) = x2;
    WAKE_FIELD(unit, u32 *, 0x44) = y2;
    WAKE_FIELD(unit, f32 *, 0x48) = z2;
    WAKE_FIELD(unit, s32 *, 0x60) = wake_grid_cell(x2, z2);
    WAKE_FIELD(unit, u8 *, 0x20) = 3;
    WAKE_FIELD(unit, s32 *, 0x24) = tag;
    WAKE_FIELD(unit, u32 *, 0) &= ~4;
    WAKE_FIELD(unit, u32 *, 0) &= ~0x200;
    WAKE_FIELD(unit, u32 *, 0) |= 2;
    WAKE_FIELD(unit, u32 *, 0) &= ~0x00800000;
    WAKE_FIELD(unit, u8 *, 0x91) = 1;
    WAKE_FIELD(unit, s32 *, 0x84) = -1;
}

static inline void wake_publish3_mode2(void *unit, f32 x0, u32 y0, f32 z0, f32 x1, u32 y1, f32 z1, f32 x2, u32 y2, f32 z2, s32 tag)
{
    u32 flags;
    func_001072B8(unit);
    flags = WAKE_FIELD(unit, u32 *, 0);
    WAKE_FIELD(unit, u8 *, 0x91) = 0;
    WAKE_FIELD(unit, s32 *, 0x84) = -1;
    WAKE_FIELD(unit, s32 *, 0x80) = -1;
    WAKE_FIELD(unit, s32 *, 0x88) = 0;
    WAKE_FIELD(unit, u8 *, 0x92) = 0;
    WAKE_FIELD(unit, u32 *, 0) = flags & ~2;
    WAKE_FIELD(unit, f32 *, 0x28) = x0;
    WAKE_FIELD(unit, u32 *, 0x2c) = y0;
    WAKE_FIELD(unit, f32 *, 0x30) = z0;
    WAKE_FIELD(unit, s32 *, 0x58) = wake_grid_cell(x0, z0);
    WAKE_FIELD(unit, f32 *, 0x34) = x1;
    WAKE_FIELD(unit, u32 *, 0x38) = y1;
    WAKE_FIELD(unit, f32 *, 0x3c) = z1;
    WAKE_FIELD(unit, s32 *, 0x5c) = wake_grid_cell(x1, z1);
    WAKE_FIELD(unit, f32 *, 0x40) = x2;
    WAKE_FIELD(unit, u32 *, 0x44) = y2;
    WAKE_FIELD(unit, f32 *, 0x48) = z2;
    WAKE_FIELD(unit, s32 *, 0x60) = wake_grid_cell(x2, z2);
    WAKE_FIELD(unit, u8 *, 0x20) = 3;
    WAKE_FIELD(unit, s32 *, 0x24) = tag;
    WAKE_FIELD(unit, u32 *, 0) &= ~4;
    WAKE_FIELD(unit, u32 *, 0) &= ~0x200;
    WAKE_FIELD(unit, u32 *, 0) |= 2;
    WAKE_FIELD(unit, u32 *, 0) &= ~0x00800000;
    WAKE_FIELD(unit, u8 *, 0x91) = 2;
    WAKE_FIELD(unit, s32 *, 0x84) = -1;
    WAKE_FIELD(unit, s32 *, 0x88) = 90;
}

static void eset_apply_section2_node(RuntimeUnit *unit, WakeRecord18 *record) {
    f32 points[9];
    void *height_point;
    f32 *previous_point;
    f32 *first_point;
    f32 first_z;
    f32 first_z_before_nudge;
    f32 second_z_before_nudge;
    f32 third_z_before_nudge;
    f32 first_x;
    f32 first_z_after_nudge;
    f32 second_z_after_nudge;
    f32 third_z_after_nudge;
    s32 member_offset;
    s32 count;
    u8 first_value;
    u8 second_value;
    u8 third_value;
    u8 command_flag;
    u8 publication_flag;
    u8 kind;
    u8 mode;
    void *current_point;
    void *current_point_2;
    void *previous_point_2;
    void *second_point;
    void *third_point;

    kind = WAKE_FIELD(record, u8 *, 1);
    switch (kind) {
    case 0:
        WAKE_FIELD(unit, u8 *, 0x91) = (u8) WAKE_FIELD(record, u8 *, 2);
        command_flag = WAKE_FIELD(record, u8 *, 3);
        WAKE_FIELD(unit, u8 *, 0x92) = command_flag;
        if ((command_flag & 0xFF) == 2) {
            WAKE_FIELD(unit, u8 *, 0x92) = 0U;
            WAKE_FIELD(unit, s32 *, 0) = (s32) (WAKE_FIELD(unit, s32 *, 0) | 0x800000);
            return;
        }
        return;
    case 1:
        first_value = WAKE_FIELD(record, u8 *, 4);
        count = 0;
        if (first_value != 0) {
            count = 1;
            if (WAKE_FIELD(record, u8 *, 5) != 0) {
                first_x = D_801F0D98.field_00 + (((D_801F0D98.field_08 - D_801F0D98.field_00) * (f32)first_value) / 256.0f);
                points[0] = first_x;
                first_z = D_801F0D98.field_04 + (((D_801F0D98.field_0C - D_801F0D98.field_04) * (f32)WAKE_FIELD(record, u8 *, 5)) / 256.0f);
                points[2] = first_z;
                height_point = &points[0];
                {
                    /* One store after the call paths join keeps the destination
                       pointer live; the compiler duplicates it into jump delay slots. */
                    f32 height;
                    if (WAKE_FIELD(unit, s32 *, 0x70) == 1)
                        height = func_000F3428(D_800E7AB9, first_x, first_z);
                    else
                        height = func_000F315C(D_800E7AB9, first_x, first_z);
                    WAKE_FIELD(height_point, f32 *, 4) = height;
                }
            } else {
                func_0012EA80(first_value - 1, &points[0]);
            }
            first_point = &points[(count - 1) * 3];
            if (WAKE_FIELD(unit, f32 *, 8) == WAKE_FIELD(first_point, f32 *, 0)) {
                if (WAKE_FIELD(unit, f32 *, 0x10) == WAKE_FIELD(first_point, f32 *, 8)) {
                    first_z_before_nudge = WAKE_FIELD(first_point, f32 *, 8);
                    if (((f64) first_z_before_nudge + D_801EE610) < (f64) D_801F0D98.field_0C) {
                        first_z_after_nudge = 0.0001f;
                        first_z_after_nudge = first_z_before_nudge + first_z_after_nudge;
                    } else {
                        first_z_after_nudge = 0.0001f;
                        first_z_after_nudge = first_z_before_nudge - first_z_after_nudge;
                    }
                    WAKE_FIELD(first_point, f32 *, 8) = first_z_after_nudge;
                }
            }
            second_value = WAKE_FIELD(record, u8 *, 6);
            if (second_value != 0) {
                count++;
                if (WAKE_FIELD(record, u8 *, 7) != 0) {
                    second_point = &points[(count - 1) * 3];
                    WAKE_FIELD(second_point, f32 *, 0) = D_801F0D98.field_00 + (((D_801F0D98.field_08 - D_801F0D98.field_00) * (f32)second_value) / 256.0f);
                    WAKE_FIELD(second_point, f32 *, 8) = D_801F0D98.field_04 + (((D_801F0D98.field_0C - D_801F0D98.field_04) * (f32)WAKE_FIELD(record, u8 *, 7)) / 256.0f);
                    height_point = second_point;
                    {
                        f32 height;
                        if (WAKE_FIELD(unit, s32 *, 0x70) == 1)
                            height = func_000F3428(D_800E7AB9, points[3], points[5]);
                        else
                            height = func_000F315C(D_800E7AB9, points[3], points[5]);
                        WAKE_FIELD(height_point, f32 *, 4) = height;
                    }
                } else {
                    func_0012EA80(second_value - 1, &points[3]);
                }
                if (count == 1) {
                    if ((WAKE_FIELD(unit, f32 *, 8) == points[0]) && (WAKE_FIELD(unit, f32 *, 0x10) == points[2])) {
                        if (((f64) points[2] + D_801EE618) < (f64) D_801F0D98.field_0C) {
                            points[2] += 0.0001f;
                        } else {
                            points[2] -= 0.0001f;
                        }
                    }
                } else {
                    previous_point = &points[(count - 2) * 3];
                    current_point = &points[(count - 1) * 3];
                    if (WAKE_FIELD(previous_point, f32 *, 0) == WAKE_FIELD(current_point, f32 *, 0)) {
                        if (WAKE_FIELD(previous_point, f32 *, 8) == WAKE_FIELD(current_point, f32 *, 8)) {
                            second_z_before_nudge = WAKE_FIELD(current_point, f32 *, 8);
                            if (((f64) second_z_before_nudge + D_801EE620) < (f64) D_801F0D98.field_0C) {
                                second_z_after_nudge = 0.0001f;
                        second_z_after_nudge = second_z_before_nudge + second_z_after_nudge;
                            } else {
                                second_z_after_nudge = 0.0001f;
                        second_z_after_nudge = second_z_before_nudge - second_z_after_nudge;
                            }
                            WAKE_FIELD(current_point, f32 *, 8) = second_z_after_nudge;
                        }
                    }
                }
                third_value = WAKE_FIELD(record, u8 *, 8);
                if (third_value != 0) {
                    count++;
                    if (WAKE_FIELD(record, u8 *, 9) != 0) {
                        third_point = &points[(count - 1) * 3];
                        WAKE_FIELD(third_point, f32 *, 0) = D_801F0D98.field_00 + (((D_801F0D98.field_08 - D_801F0D98.field_00) * (f32)third_value) / 256.0f);
                        WAKE_FIELD(third_point, f32 *, 8) = D_801F0D98.field_04 + (((D_801F0D98.field_0C - D_801F0D98.field_04) * (f32)WAKE_FIELD(record, u8 *, 9)) / 256.0f);
                        height_point = third_point;
                    {
                        f32 height;
                        if (WAKE_FIELD(unit, s32 *, 0x70) == 1)
                            height = func_000F3428(D_800E7AB9, points[6], points[8]);
                        else
                            height = func_000F315C(D_800E7AB9, points[6], points[8]);
                        WAKE_FIELD(height_point, f32 *, 4) = height;
                    }
                    } else {
                        func_0012EA80(third_value - 1, &points[6]);
                    }
                    if (count == 1) {
                        if ((WAKE_FIELD(unit, f32 *, 8) == points[0]) && (WAKE_FIELD(unit, f32 *, 0x10) == points[2])) {
                            if (((f64) points[2] + D_801EE628) < (f64) D_801F0D98.field_0C) {
                                points[2] += 0.0001f;
                            } else {
                                points[2] -= 0.0001f;
                            }
                        }
                    } else {
                        previous_point_2 = &points[(count - 2) * 3];
                        current_point_2 = &points[(count - 1) * 3];
                        if (WAKE_FIELD(previous_point_2, f32 *, 0) == WAKE_FIELD(current_point_2, f32 *, 0)) {
                            if (WAKE_FIELD(previous_point_2, f32 *, 8) == WAKE_FIELD(current_point_2, f32 *, 8)) {
                                third_z_before_nudge = WAKE_FIELD(current_point_2, f32 *, 8);
                                if (((f64) third_z_before_nudge + D_801EE630) < (f64) D_801F0D98.field_0C) {
                                    third_z_after_nudge = 0.0001f;
                        third_z_after_nudge = third_z_before_nudge + third_z_after_nudge;
                                } else {
                                    third_z_after_nudge = 0.0001f;
                        third_z_after_nudge = third_z_before_nudge - third_z_after_nudge;
                                }
                                WAKE_FIELD(current_point_2, f32 *, 8) = third_z_after_nudge;
                            }
                        }
                    }
                }
            }
        }
        mode = WAKE_FIELD(record, u8 *, 2);
        switch (mode) {
        case 0:
            switch (count) {
            case 1:
                wake_publish1_mode0(unit, points[0], points[1], points[2], 1);
                break;
            case 2:
                wake_publish2_mode0(unit, points[0], points[1], points[2], points[3], points[4], points[5], 1);
                break;
            case 3:
                wake_publish3_mode0(unit, points[0], WAKE_FIELD(&points[1], u32 *, 0), points[2], points[3], WAKE_FIELD(&points[4], u32 *, 0), points[5], points[6], WAKE_FIELD(&points[7], u32 *, 0), points[8], 1);
                break;
            default:
                WAKE_FIELD(unit, u8 *, 0x91) = 0;
                break;
            }
            goto publication_done;
        case 1:
            switch (count) {
            case 1:
                wake_publish1_mode1(unit, points[0], points[1], points[2], 1);
                break;
            case 2:
                wake_publish2_mode1(unit, points[0], points[1], points[2], points[3], points[4], points[5], 1);
                break;
            case 3:
                wake_publish3_mode1(unit, points[0], WAKE_FIELD(&points[1], u32 *, 0), points[2], points[3], WAKE_FIELD(&points[4], u32 *, 0), points[5], points[6], WAKE_FIELD(&points[7], u32 *, 0), points[8], 1);
                break;
            default:
                WAKE_FIELD(unit, u8 *, 0x91) = 0;
                break;
            }
            goto publication_done;
        case 2:
            switch (count) {
            case 1:
                wake_publish1_mode2(unit, points[0], points[1], points[2], 1);
                break;
            case 2:
                wake_publish2_mode2(unit, points[0], points[1], points[2], points[3], points[4], points[5], 1);
                break;
            case 3:
                wake_publish3_mode2(unit, points[0], WAKE_FIELD(&points[1], u32 *, 0), points[2], points[3], WAKE_FIELD(&points[4], u32 *, 0), points[5], points[6], WAKE_FIELD(&points[7], u32 *, 0), points[8], 1);
                break;
            default:
                WAKE_FIELD(unit, u8 *, 0x91) = 0;
                break;
            }
            goto publication_done;
        publication_done:
            publication_flag = WAKE_FIELD(record, u8 *, 3);
            WAKE_FIELD(unit, u8 *, 0x92) = publication_flag;
            if ((publication_flag & 0xFF) == 2) {
                WAKE_FIELD(unit, u8 *, 0x92) = 0;
                WAKE_FIELD(unit, u32 *, 0) |= 0x800000;
            }
            break;
        }
        if (WAKE_FIELD(unit, s32 *, 0) & 0x800000) {
            ((WakeOwnerView *)unit)->backup_x = ((WakeOwnerView *)unit)->points[((WakeOwnerView *)unit)->count - 1].x;
            ((WakeOwnerView *)unit)->backup_y = ((WakeOwnerView *)unit)->points[((WakeOwnerView *)unit)->count - 1].y;
            ((WakeOwnerView *)unit)->backup_z = ((WakeOwnerView *)unit)->points[((WakeOwnerView *)unit)->count - 1].z;
            ((WakeOwnerView *)unit)->backup_cell = ((WakeOwnerView *)unit)->cells[((WakeOwnerView *)unit)->count - 1];
            return;
        }
        break;
    case 2:
        WAKE_FIELD(unit, s32 *, 0) = (s32) (WAKE_FIELD(unit, s32 *, 0) & ~1);
        member_offset = WAKE_FIELD(unit, u8 *, 4) * 0x19;
        ((u8 *)D_801971F1)[member_offset] = (s8) (((u8 *)D_801971F1)[member_offset] & 0xFB);
        break;
    }
}

/* Retained edge-only overlay interface, with the retail call's explicit a0 input. */
static s32 eset_evaluate_section3_condition(s32 row, MapUnit *unit)
{
    s32 kind;
    /* Both coordinate producers feed the same integer cast/comparison tail. */
    s32 cell_10, cell_08;
    MapUnit *other;

    row--;
    kind = D_801F0E1A[row][0];
    if (kind == 27) {
        if (!(UNIT_FIELD(u32, 0x00) & 2)) {
            if (UNIT_FIELD(s32, 0x74) == D_801F0E1F[row][0] - 1) return 1;
        }
        return 0;
    } else if (kind == 25) {
        /* Inspect the persistent member's HP, fatigue and status. */
        s32 valid = 1;
        u8 *member = D_801971F2[UNIT_FIELD(u8, 0x04)];
        u8 *end = member + 5;
        do {
            s32 member_index = *member;
            if (member_index != 0) {
                u32 hp;
                if (member_index >= 100) goto next_member;
                hp = D_80195578[member_index][0];
                if (hp != 0 && !(D_80195593[member_index][0] & 4)) {
                    valid &= -(hp >= D_80195576[member_index][0]);
                    valid &= -(D_80195592[member_index][0] == 0);
                }
            }
next_member:
            member++;
        } while ((s32)member < (s32)end);
        return valid != 0;
    } else if (kind == 26) {
        u32 flags;
        if (func_801DD2B0(unit) != 0) {
            flags = UNIT_FIELD(u32, 0x00);
            if (flags & 0x01000000) {
                UNIT_FIELD(u32, 0x00) = flags & ~0x01000000;
                return 1;
            }
        }
        return 0;
    } else if (kind == 24) {
        u32 state = UNIT_FIELD(u8, 0x20);
        if (state == UNIT_FIELD(s32, 0x24)) return 1;
        return state == 0;
    } else if (kind == 16) {
        f32 scaled_10, scaled_08;
        u32 lower_10, upper_08;
        f32 span_08;
        scaled_10 = UNIT_FIELD(f32, 0x10);
        scaled_10 -= D_801F0D9C[0];
        scaled_10 *= 256.0f;
        scaled_10 /= D_801F0DA4 - D_801F0D9C[0];
        span_08 = D_801F0DA0 - D_801F0D98.field_00;
        scaled_08 = ((UNIT_FIELD(f32, 0x08) - D_801F0D98.field_00) * 256.0f) / span_08;
        /* These are the E1C/E1D bytes through the existing ten-byte row view.
           The distinct view keeps this producer separate until the shared tail. */
        lower_10 = D_801F0E1A[row][2];
        upper_08 = D_801F0E1A[row][3];
        {
            u32 lower_08, upper_10;
            cell_10 = (s32)scaled_10;
            cell_08 = (s32)scaled_08;
            lower_08 = D_801F0E1B[row][0];
            upper_10 = D_801F0E1E[row][0];
            if ((cell_08 >= (s32)lower_08) & ((s32)upper_08 >= cell_08)) {
                if ((cell_10 >= (s32)lower_10) & ((s32)upper_10 >= cell_10)) {
                    return 1;
                }
            }
            return 0;
        }
    } else if (kind == 23) {
        f32 scaled_10, scaled_08;
        u32 lower_10, upper_08;
        f32 span_08;
        other = g_map_unit_ptrs[D_801F0E1F[row][0]];
        scaled_10 = ((other->pos[2] - D_801F0D9C[0]) * 256.0f) /
                    (D_801F0DA4 - D_801F0D9C[0]);
        span_08 = D_801F0DA0 - D_801F0D98.field_00;
        scaled_08 = ((other->pos[0] - D_801F0D98.field_00) * 256.0f) / span_08;
        lower_10 = D_801F0E1C[row][0];
        upper_08 = D_801F0E1D[row][0];
        {
            u32 lower_08, upper_10;
            cell_10 = (s32)scaled_10;
            cell_08 = (s32)scaled_08;
            lower_08 = D_801F0E1B[row][0];
            upper_10 = D_801F0E1E[row][0];
            if ((cell_08 >= (s32)lower_08) & ((s32)upper_08 >= cell_08)) {
                if ((cell_10 >= (s32)lower_10) & ((s32)upper_10 >= cell_10)) {
                    return 1;
                }
            }
            return 0;
        }
    } else if (kind == 21) {
        u32 flags;
        flags = UNIT_FIELD(u32, 0x00);
        if ((s32)flags < 0) {
            UNIT_FIELD(u32, 0x00) = flags & 0x7FFFFFFF;
            return 1;
        }
        return 0;
    } else if (kind == 22) {
        u32 flags;
        flags = UNIT_FIELD(u32, 0x00);
        if (!(flags & 0x00040000) && g_stage_clock_hour == D_801F0E1F[row][0]) {
            UNIT_FIELD(u32, 0x00) = flags | 0x00040000;
            return 1;
        }
        return 0;
    } else {
        u16 *event_bits = &D_801F0EBA;
        s32 bits = *event_bits;
        if ((bits >> row) & 1) {
            if (kind == 9) *event_bits = bits & ~(1 << row);
            return 1;
        }
        return 0;
    }
}

static inline s32 return_qualified_fallback(u8 mode_two, s32 ready, s32 fallback)
{
    if (!mode_two || (ready & mode_two)) {
        return fallback;
    }
    return 0;
}

static inline s32 eval_and_return_fallback(s32 condition, MapUnit *unit, u8 mode_two, s32 ready, s32 fallback)
{
    if (!eset_evaluate_section3_condition(condition, unit)) {
        return 0;
    }
    return return_qualified_fallback(mode_two, ready, fallback);
}

static inline void advance_gate_cycle(s32 clear_flag, s32 set_flag)
{
    func_0005c090(25, 0);
    func_0005c090(clear_flag, 0);
    func_0005c090(set_flag, 1);
    func_0005c090(27, 0);
}

s32 eset_resolve_section2_gate(MapUnit *unit)
{
    s32 code = unit->eset_node_id;
    u8 mode_two;
    s32 ready;
    s32 index;
    s32 fallback;
    /* All result paths return before the descriptor is needed again.
       Keep their disjoint storage together for the retail saved-register reuse. */
    union {
        u8 *descriptor;
        s32 result;
    } record_value;
    s32 kind;
    s32 accumulated;
    s32 condition;

    if (code < 4) {
        return 0;
    }
    if (code >= 20) {
        if (D_801F0FDE < 15) {
            return code - 19;
        }
        return 0;
    }
    if (!(unit->flags & (MAP_UNIT_FLAG_ACTIVE | MAP_UNIT_FLAG_WAKEABLE))) {
        return 0;
    }
    index = code - 4;
    /* The byte carries the descriptor mode before becoming the mode-two flag. */
    mode_two = D_801F0EBF[index][0];
    mode_two = mode_two == 2;
    ready = 0;
    if (mode_two) {
        if (D_801F0FDE < 15) {
            if (unit->flags & MAP_UNIT_FLAG_LEGION_FOLLOWER) {
                s32 available = 15 - D_801F0FDE;
                ready = available >= func_0012E8EC(unit);
            } else {
                ready = 1;
            }
        }
    }
    fallback = D_801F0ECF[code - 4][0];
    if (fallback == 0) {
        return 0;
    }
    record_value.descriptor = D_801F0E80[code];
    kind = D_801F0E1A[record_value.descriptor[0] - 1][0];

    if (kind == 14) {
        if (!eset_evaluate_section3_condition(record_value.descriptor[0], unit)) {
            return 0;
        }
        if (D_801951F0 & 2) {
            return record_value.descriptor[4];
        }
        if (D_80195214 & 2) {
            return record_value.descriptor[5];
        }
        if (D_80195238 & 2) {
            goto return_row_six;
        }
        if (D_801952A4 & 2) {
            return record_value.descriptor[7];
        }
    } else if (kind == 20 && D_8018F481 == 0x36) {
        if (!func_0005c110(20)) {
            if (!mode_two || (ready & mode_two)) {
                func_0005c090(21, 0);
                func_0005c090(22, 0);
                func_0005c090(23, 0);
                func_0005c090(24, 0);
                if (code == 4) {
                    func_0005c090(22, 1);
                    func_0005c090(27, 1);
                } else if (code == 8) {
                    func_0005c090(23, 1);
                    func_0005c090(27, 1);
                } else if (code == 6) {
                    func_0005c090(24, 1);
                    func_0005c090(27, 1);
                } else {
                    func_0005c090(21, 1);
                    func_0005c090(27, 0);
                }
                return fallback;
            }
        } else {
            record_value.result = 0;
            if (!func_0005c110(25)) {
                return 0;
            }
            if (mode_two && !(ready & mode_two)) {
                return 0;
            }
            if (code == 4 && func_0005c110(21) && func_0005c110(27)) {
                advance_gate_cycle(21, 22);
                record_value.result = fallback;
            } else if (code == 8 && func_0005c110(22) && func_0005c110(27)) {
                advance_gate_cycle(22, 23);
                record_value.result = fallback;
            } else if (code == 6 && func_0005c110(23) && func_0005c110(27)) {
                advance_gate_cycle(23, 24);
                record_value.result = fallback;
            } else if (code == 10 && func_0005c110(24) && func_0005c110(27)) {
                advance_gate_cycle(24, 21);
                record_value.result = fallback;
            }
            return record_value.result;
        }
    }

    if (record_value.descriptor[1] == 0) {
        condition = record_value.descriptor[0];
        if (condition != 0) {
            return eval_and_return_fallback(condition, unit, mode_two, ready, fallback);
        }
        return fallback & -(D_801F0FDE < 15);
    }

    accumulated = eset_evaluate_section3_condition(record_value.descriptor[0], unit);
    if (record_value.descriptor[3] == 0) {
        condition = record_value.descriptor[2];
        if (condition != 0) {
            if (record_value.descriptor[1] == 1) {
                if (!accumulated) {
                    return eval_and_return_fallback(condition, unit, mode_two, ready, fallback);
                }
                if (mode_two && !(ready & mode_two)) {
                    return 0;
                }
return_row_six:
                return record_value.descriptor[6];
            } else if (record_value.descriptor[1] == 2) {
                if (accumulated && eset_evaluate_section3_condition(condition, unit)) {
                    return return_qualified_fallback(mode_two, ready, fallback);
                }
                return 0;
            } else if (record_value.descriptor[1] == 3) {
                if (accumulated || eset_evaluate_section3_condition(condition, unit)) {
                    return return_qualified_fallback(mode_two, ready, fallback);
                }
                return 0;
            }
        } else {
            func_00023940(D_801EE638);
            for (;;) {}
        }
    } else {
        if (record_value.descriptor[1] == 2) {
            accumulated &= eset_evaluate_section3_condition(record_value.descriptor[2], unit);
        } else if (record_value.descriptor[1] == 3) {
            accumulated |= eset_evaluate_section3_condition(record_value.descriptor[2], unit);
        }
        if (record_value.descriptor[5] == 0) {
            condition = record_value.descriptor[4];
            if (condition != 0) {
                u8 operation = record_value.descriptor[3];

                if (operation == 2) {
                    if (accumulated && eset_evaluate_section3_condition(condition, unit)) {
                        return return_qualified_fallback(mode_two, ready, fallback);
                    }
                    return 0;
                } else if (operation == 3) {
                    if (accumulated || eset_evaluate_section3_condition(condition, unit)) {
                        return return_qualified_fallback(mode_two, ready, fallback);
                    }
                    return 0;
                }
                return 0;
            } else {
                func_00023940(D_801EE638);
                for (;;) {}
            }
        } else {
            if (record_value.descriptor[3] == 2) {
                accumulated &= eset_evaluate_section3_condition(record_value.descriptor[4], unit);
            } else if (record_value.descriptor[3] == 3) {
                accumulated |= eset_evaluate_section3_condition(record_value.descriptor[4], unit);
            }
            condition = record_value.descriptor[6];
            if (condition != 0) {
                u8 operation = record_value.descriptor[5];

                if (operation == 2) {
                    if (accumulated && eset_evaluate_section3_condition(condition, unit)) {
                        return return_qualified_fallback(mode_two, ready, fallback);
                    }
                    return 0;
                } else if (operation == 3) {
                    if (accumulated || eset_evaluate_section3_condition(condition, unit)) {
                        return return_qualified_fallback(mode_two, ready, fallback);
                    }
                    return 0;
                }
                return 0;
            } else {
                func_00023940(D_801EE638);
                for (;;) {}
            }
        }
    }
    return 0;
}

s32 func_00123E38(s32 source_word, s32 member)
{
    s32 eligible = 0;
    s32 index;
    s32 count;
    SquadRecord *record;

    /* The aligned base preserves the retail indexed field loads and stores. */
    if (member < 100) {
        u8 *row = (u8 *)0x80190000 + member * 52;
        if (*(u16 *)(row + 0x5578) != 0) {
            if ((row[0x5593] & 4) != 0)
                eligible = 1;
        }
    } else {
        u8 *row = (u8 *)0x80190000;
        if (*(u16 *)(row + member * 2 + 0x532C) != 0) {
            if ((row[member + 0x5480] & 4) != 0)
                eligible = 1;
        }
    }

    if (eligible != 0) {
        count = (u16)func_0014F300((u8)source_word);
        record = &g_squad_records[source_word];
        for (index = 0; index < count; ++index) {
            if (record->items[index] == 6) {
                if (member < 100) {
                    u8 *row = (u8 *)0x80190000 + member * 52;
                    row[0x5593] &= 0xFB;
                } else {
                    u8 *row = (u8 *)0x80190000;
                    row[member + 0x5480] &= 0xFB;
                }
                /* Separate used pointer lifetimes retain the retail induction. */
                {
                    u8 *clear_entry = (u8 *)record + index;
                    clear_entry[13] = 0;
                }
                stage_squad_compact_items(record);
                if ((g_map_unit_ptrs[source_word]->flags & 0x20) != 0) {
                    func_00131050();
                    func_00147FB8(6, source_word);
                    func_0015DF10(19);
                }
                break;
            }
        }
        /* Retain the shared result register; exhaustion returns zero. */
        eligible &= -(index != count);
    }
    return eligible;
}

s32 func_00124018(s32 source_word, s32 selector, s32 member)
{
    /* This default also supplies the retail setup before the prologue. */
    f32 ratio = 0.25f;
    s32 eligible;
    s32 index;
    s32 count;
    SquadRecord *record;

    if (selector == 1)
        ratio = 0.35f;
    eligible = 0;
    if (member < 100) {
        u8 *row = (u8 *)0x80190000 + member * 52;
        s32 current = *(u16 *)(row + 0x5578);
        if (current != 0) {
            f32 reference = (f32)*(u16 *)(row + 0x5576);
            if ((f32)current < ratio * reference)
                eligible = 1;
        }
    }

    if (eligible != 0) {
        count = (u16)func_0014F300((u8)source_word);
        record = &g_squad_records[source_word];
        for (index = 0; index < count; ++index) {
            u8 *entry = (u8 *)record + index;
            s32 value = entry[13];
            if (value == 1) {
                u8 *row = (u8 *)0x80190000 + member * 52;
                u32 next = *(u16 *)(row + 0x5578) + 100;
                u32 reference = *(u16 *)(row + 0x5576);
                /* Wrap to16 bits before comparing with the reference. */
                *(u16 *)(row + 0x5578) = next;
                if ((u16)next > reference)
                    *(u16 *)(row + 0x5578) = reference;
                entry[13] = 0;
                stage_squad_compact_items(record);
                break;
            } else if (value == 2) {
                u8 *row = (u8 *)0x80190000 + member * 52;
                u32 next = *(u16 *)(row + 0x5578) + 300;
                u32 reference = *(u16 *)(row + 0x5576);
                *(u16 *)(row + 0x5578) = next;
                if ((u16)next > reference)
                    *(u16 *)(row + 0x5578) = reference;
                entry[13] = 0;
                stage_squad_compact_items(record);
                break;
            } else if (value == 3) {
                s32 slot;
                entry[13] = 0;
                stage_squad_compact_items(record);
                for (slot = 0; slot < 5; ++slot) {
                    member = record->members[slot];
                    if (member != 0) {
                        if (member < 100) {
                            u8 *row = (u8 *)0x80190000 + member * 52;
                            u32 current = *(u16 *)(row + 0x5578);
                            if (current != 0) {
                                u32 reference = *(u16 *)(row + 0x5576);
                                u32 next = current + 150;
                                *(u16 *)(row + 0x5578) = next;
                                if ((u16)next > reference)
                                    *(u16 *)(row + 0x5578) = reference;
                            }
                        } else {
                            u16 *field = &D_8019532C[member];
                            u32 current = *field;
                            if (current != 0) {
                                u32 next = current + 150;
                                u32 reference;
                                *field = next;
                                reference = D_8019532C[99];
                                if ((u16)next > reference)
                                    *field = reference;
                            }
                        }
                    }
                }
                break;
            }
        }
        if (index == count) {
            eligible = 0;
        } else {
            if ((g_map_unit_ptrs[source_word]->flags & 0x20) != 0) {
                func_00131050();
                func_00147FB8(1, source_word);
                func_0015DF10(19);
            }
        }
    }
    return eligible;
}

s32 func_00124328(s32 source_word, s32 member)
{
    s32 eligible = 0;
    s32 amount;
    s32 index;
    s32 count;
    SquadRecord *record;

    if (member < 100) {
        u8 *row = (u8 *)0x80190000 + member * 52;
        if (*(u16 *)(row + 0x5578) != 0)
            eligible = row[0x5592] >= 70;
    }

    if (eligible != 0) {
        count = (u16)func_0014F300((u8)source_word);
        amount = 0;
        record = &g_squad_records[source_word];
        for (index = 0; index < count; ++index) {
            s32 value = record->items[index];
            if (value == 4)
                amount = 20;
            else if (value == 5)
                amount = 50;
            if (amount != 0) {
                s32 slot;
                /* Keep the two actual pointer uses in separate lifetimes. */
                {
                    u8 *clear_entry = (u8 *)record + index;
                    clear_entry[13] = 0;
                }
                stage_squad_compact_items(record);
                for (slot = 0; slot < 5; ++slot) {
                    /* The initial member is dead; reuse its word variable to
                     * retain the retail argument-register preference. */
                    member = record->members[slot];
                    if (member != 0) {
                        if (member < 100) {
                            u8 *row = (u8 *)0x80190000 + member * 52;
                            if (*(u16 *)(row + 0x5578) != 0) {
                                s32 before = row[0x5592];
                                if (before >= amount)
                                    row[0x5592] = before - amount;
                                else
                                    row[0x5592] = 0;
                            }
                        }
                    }
                }
                break;
            }
        }
        if (index == count) {
            eligible = 0;
        } else {
            if ((g_map_unit_ptrs[source_word]->flags & 0x20) != 0) {
                func_00131050();
                func_00147FB8(4, source_word);
                func_0015DF10(19);
            }
        }
    }
    return eligible;
}

/* Define these after the functions so KMC loads the named doubles. */
static const f64 D_801EE610 = 0.0001;
static const f64 D_801EE618 = 0.0001;
static const f64 D_801EE620 = 0.0001;
static const f64 D_801EE628 = 0.0001;
static const f64 D_801EE630 = 0.0001;
