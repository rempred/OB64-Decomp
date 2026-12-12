#include "game/scenario_loader_draw.h"

typedef struct {
    s16 x, y;
    u8 right, left, down, up;
    u16 flags;
} Marker;

typedef struct {
    Marker *markers;
    u8 current, field05;
    u8 pad06[2];
    u32 key;
} MarkerList;

extern MarkerList D_80213EA0[];
extern u8 D_80213EEC, data_00165060[];
extern void *D_80213EE8;

static inline void draw_image_at(s32 y, s32 right, u16 flags, s32 x) {
    if (flags & 0x8000)
        func_00151F40(right, y, 55);
    else
        func_00151F40(x, y, 56);
}

static inline void draw_marker(Marker *m, s16 x, u32 width, u32 height, u8 *texture) {
    s32 y;
    s32 left;
    u32 frame;
    u8 *image, *palette;

    left = x;
    frame = D_80213EEC;
    image = texture + 64;
    palette = texture + ((frame << 3) & 32);
    y = m->y;
    COMBAT_DRAW_PAIR(0xDE000000, (u32)data_00165060);
    func_001520E0(palette, image, width, height, 1);

    /* KMC needs the halfword round trip to keep the palette and cursor loads in order. */
    x = left;
    left = x;
    draw_image_at(y, x + 16, m->flags, left);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

void func_0015E380(u8 selector) {
    Marker *m;
    m = (Marker *)(D_80213EA0[selector].current * sizeof(Marker) + (u32)D_80213EA0[selector].markers);

    draw_marker(m, m->x, 32, 16, D_80213EE8);
}
