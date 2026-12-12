#include "common/types.h"
#include "game/map_unit.h"
#include "game/ovl03_terrain_height.h"

typedef float f32;

extern u8 D_800E7AC5;
extern u8 D_800E7AB9;
extern s32 D_801F1070;
extern s32 D_801F3658;
extern float *D_801F0D28;
extern float D_801F0DC8[];
extern u8 *D_8018F58C;
extern f32 D_801F0DD0;
extern struct {
    u8 pad[0x29];
    u8 b29;
    u8 pad2A[6];
    u8 b30;
    u8 b31;
    u8 b32;
    u8 b33;
    u8 b34;
    u8 b35;
} g_scenario_resource_containers;
extern float D_801F0D98;
extern float D_801F0D9C;
extern float D_801F0DA0;
extern float D_801F0DA4;
extern s32 D_801F0DA8;
extern s32 D_801F0DAC;
extern u8 D_800E7AC3;
extern u8 D_8018F481;
extern u8 *D_801F361C;
extern u16 D_801F36D8[][32];

extern s32 func_801DD244(void);
extern void func_000f6b10(void *, float *, float *, float *);
extern float hypotf(float, float);
extern f32 func_0002CB80(f32 x, f32 y);
extern void D_801A9DB0(void *camera, f32 *point, f32 *sx, f32 *sy);
extern void func_0013A558(u8, u8, u8 *, u8 *);
extern void func_0013AA40(u8, u8, u8 *, u8 *);
extern void func_0013B350(u8, u8, u8 *, u8 *);

s32 stage_map_check_cell_passable(float x, float z, s32 index);

s32 func_00108500(float *screen_x, float *screen_y, s32 wide)
{
    float point[3];
    float projected_x, projected_y;
    u8 *selector, *camera_selector;
    void **cameras;
    float *first;
    s32 selected = -1, i;
    selector = &D_800E7AC5;
    /* The selected descriptor points to coordinate pairs beginning at offset 0x1C. */
    first = *(float **)((u32)selector - *selector * -4 - 0x35) + 7;

    i = 0;
    if (i < D_801F1070) {
        do {
            float distance, x, z;
            float *map_point = D_801F0DC8;
            camera_selector = (u8 *)((u32)selector - 5);
            cameras = (void **)((u32)selector - 0x5D);
            if (i == 0 && func_801DD244()) {
                point[0] = x = D_801F0D28[2];
                z = D_801F0D28[4];
                point[1] = func_000F315C(D_800E7AB9, x, point[2] = z);
            } else {
                point[0] = x = first[2 * i];
                z = first[2 * i + 1];
                point[1] = func_000F315C(D_800E7AB9, x, point[2] = z);
            }
            if (D_801F3658 != -1 && stage_map_check_cell_passable(map_point[0], map_point[2], D_801F3658) < 0)
                goto advance;
            func_000f6b10(cameras[*camera_selector], point, &projected_x, &projected_y);
            distance = hypotf(projected_x - *screen_x, projected_y - *screen_y);
            if (distance <= 25.0f) {
                if (wide) {
                    selected = i;
                    break;
                }
                if (!(distance <= 12.0f))
                    goto advance;
                selected = i;
                break;
            }
        advance:
            ++i;
        } while (i < D_801F1070);
    }
    return selected;
}

s32 func_001086D8(f32 *px, f32 *py, s32 k, s32 near) {
    MapUnit *u = g_map_unit_ptrs[k];
    f32 sx;
    f32 sy;
    f32 d;
    s32 r = -1;
    func_0002CB80(*(f32 *)(D_8018F58C + 0x14) - D_801F0DC8[0], *(f32 *)(D_8018F58C + 0x1C) - D_801F0DD0);
    func_0002CB80(*(f32 *)(D_8018F58C + 0x14) - u->pos[0], *(f32 *)(D_8018F58C + 0x1C) - u->pos[2]);
    D_801A9DB0(((void **)&g_scenario_resource_containers)[g_scenario_resource_containers.b30 - 10], u->pos, &sx, &sy);
    d = func_0002CB80(sx - *px, sy - *py);
    if (d <= 25.0f) {
        if (near != 0) {
            r = k;
        } else if (d <= 12.0f) {
            r = k;
        }
    }
    return r;
}

static __inline__ s32 checked_cell(s32 kind, s32 tile, s32 cell)
{
    if (D_801F36D8[kind][tile] == 0xFFFF || ((tile == 2) | (tile == 10)) || tile == 0x17)
        return -1;
    return cell;
}

s32 stage_map_check_cell_passable(float x, float z, s32 index)
{
    u8 result[2];
    s32 column, row, cell, kind, stage;
    s32 tile;
    MapUnit *unit;
    u8 *selector, *map;
    if (x <= D_801F0D98)
        goto early_out;
    if (D_801F0DA0 <= x || z <= D_801F0D9C || D_801F0DA4 <= z)
        return -1;
    unit = g_map_unit_ptrs[index];
    kind = unit->unit_kind;
    if (kind == 1)
        kind = 2;
    row = (s32)((z - D_801F0D9C) * D_801F0DAC / (D_801F0DA4 - D_801F0D9C));
    column = (s32)((x - D_801F0D98) * D_801F0DA8 / (D_801F0DA0 - D_801F0D98));
    cell = row * D_801F0DA8 + column;
    selector = &D_800E7AC3;
    map = *(u8 **)((u32)selector - *selector * -4 - 0x33);
    tile = map[cell];
    if (D_801F361C && unit->unit_kind != 1) {
        u8 region;
        stage = D_8018F481;
        if ((u8)stage == 0x27) {
            region = D_801F361C[row * 64 + column];
            if (region >= 10)
                return -2;
            func_0013A558(D_801F361C[unit->map_cell], region, &result[0], &result[1]);
        } else if ((u32)(stage - 0x2F) < 2 || (u32)(stage - 0x3C) < 2) {
            region = D_801F361C[row * 64 + column];
            if (region >= 19)
                return -2;
            func_0013AA40(D_801F361C[unit->map_cell], region, &result[0], &result[1]);
        } else if ((u8)stage == 0x33) {
            region = D_801F361C[row * 64 + column];
            if (region >= 10)
                return -2;
            func_0013B350(D_801F361C[unit->map_cell], region, &result[0], &result[1]);
        } else
            goto check_tile;
        if (!result[1])
            return -1;
    }
    goto check_tile;
early_out:
    return -1;
check_tile:
    return checked_cell(kind, tile, cell);
}
