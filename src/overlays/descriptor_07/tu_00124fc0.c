#include "common/syncprintf.h"
#include "common/types.h"
#include "game/map_unit.h"

typedef float f32;

typedef struct RuntimeUnit RuntimeUnit;

typedef struct MovementAux {
    u8 unk_00[0x3C];
    u8 *grid;
} MovementAux;

/* Two adjacent signed dimension words; no grid capacity is inferred. */
extern s32 D_801F0DA8[2];
extern f32 D_801F3A38;
static const char D_801EE710[32] = "MemError on SetDeadEnd()\n";

extern void *resource_alloc(u32 bytes);
extern void *resource_free(void *object);
extern f32 func_0002CB80(f32 first, f32 second);
/* Only the two passed arguments are used here; the return is ignored. */
extern void func_801D0880(u8 *buffer, s32 index);

static void func_00124FC0(u8 *grid, s32 cell)
{
    s32 column = cell % 64;
    s32 row = cell / 64;

    /* The seven rows span 3, 5, 7, 7, 7, 5 and 3 cells before clipping. */
    if (row >= 3) {
        if (column >= 1)
            grid[row * 64 + column - 3 * 64 - 1] = 1;
        grid[row * 64 + column - 3 * 64] = 1;
        if (column < 63)
            grid[row * 64 + column - 3 * 64 + 1] = 1;
    }

    if (row >= 2) {
        if (column >= 2)
            grid[row * 64 + column - 2 * 64 - 2] = 1;
        if (column >= 1)
            grid[row * 64 + column - 2 * 64 - 1] = 1;
        grid[row * 64 + column - 2 * 64] = 1;
        if (column < 63)
            grid[row * 64 + column - 2 * 64 + 1] = 1;
        if (column < 62)
            grid[row * 64 + column - 2 * 64 + 2] = 1;
    }

    if (row >= 1) {
        if (column >= 3)
            grid[row * 64 + column - 64 - 3] = 1;
        if (column >= 2)
            grid[row * 64 + column - 64 - 2] = 1;
        if (column >= 1)
            grid[row * 64 + column - 64 - 1] = 1;
        grid[row * 64 + column - 64] = 1;
        if (column < 63)
            grid[row * 64 + column - 64 + 1] = 1;
        if (column < 62)
            grid[row * 64 + column - 64 + 2] = 1;
        if (column < 61)
            grid[row * 64 + column - 64 + 3] = 1;
    }

    if (column >= 3)
        grid[row * 64 + column - 3] = 1;
    if (column >= 2)
        grid[row * 64 + column - 2] = 1;
    if (column >= 1)
        grid[row * 64 + column - 1] = 1;
    grid[row * 64 + column] = 1;
    if (column < 63)
        grid[row * 64 + column + 1] = 1;
    if (column < 62)
        grid[row * 64 + column + 2] = 1;
    if (column < 61)
        grid[row * 64 + column + 3] = 1;

    if (row < 63) {
        if (column >= 3)
            grid[row * 64 + column + 64 - 3] = 1;
        if (column >= 2)
            grid[row * 64 + column + 64 - 2] = 1;
        if (column >= 1)
            grid[row * 64 + column + 64 - 1] = 1;
        grid[row * 64 + column + 64] = 1;
        if (column < 63)
            grid[row * 64 + column + 64 + 1] = 1;
        if (column < 62)
            grid[row * 64 + column + 64 + 2] = 1;
        if (column < 61)
            grid[row * 64 + column + 64 + 3] = 1;
    }

    if (row < 62) {
        if (column >= 2)
            grid[row * 64 + column + 2 * 64 - 2] = 1;
        if (column >= 1)
            grid[row * 64 + column + 2 * 64 - 1] = 1;
        grid[row * 64 + column + 2 * 64] = 1;
        if (column < 63)
            grid[row * 64 + column + 2 * 64 + 1] = 1;
        if (column < 62)
            grid[row * 64 + column + 2 * 64 + 2] = 1;
    }

    if (row < 61) {
        if (column >= 1)
            grid[row * 64 + column + 3 * 64 - 1] = 1;
        grid[row * 64 + column + 3 * 64] = 1;
        if (column < 63)
            grid[row * 64 + column + 3 * 64 + 1] = 1;
    }
}

#define MOVEMENT_AUX(unit) ((MovementAux *)(unit)->runtime_a0[0])

s32 func_00125298(RuntimeUnit *unit)
{
    MapUnit *current = (MapUnit *)unit;
    s32 *list;
    s32 position;
    MapUnit *other;
    u8 *buffer = MOVEMENT_AUX(current)->grid;

    if (buffer != 0) {
        resource_free(buffer);
        MOVEMENT_AUX(current)->grid = 0;
    }
    list = (s32 *)current->runtime_a0[2];
    position = 0;
    if (list == 0)
        return 1;
    for (;;) {
        s32 index = list[position];
        if (index == -1)
            return 1;
        if (index != (s32)current->words_7c[1]) {
            other = g_map_unit_ptrs[index];
            if ((other->flags & 0x31) == 0x31) {
                if (func_0002CB80(current->pos[0] - other->pos[0],
                                  current->pos[2] - other->pos[2]) <= D_801F3A38 * 3.0f) {
                    if (MOVEMENT_AUX(current)->grid == 0) {
                        s32 i;
                        MOVEMENT_AUX(current)->grid = resource_alloc(D_801F0DA8[0] * D_801F0DA8[1]);
                        if (MOVEMENT_AUX(current)->grid == 0) {
                            func_00023940(D_801EE710);
                            return 0;
                        }
                        /* Keep the global product at each guard. GCC forms the
                         * allocation and clear-loop address lifetimes separately. */
                        for (i = 0; i < D_801F0DA8[0] * D_801F0DA8[1]; ++i)
                            MOVEMENT_AUX(current)->grid[i] = 0;
                    }
                    func_801D0880(MOVEMENT_AUX(current)->grid, other->map_cell);
                }
            }
        }
        ++position;
    }
}
