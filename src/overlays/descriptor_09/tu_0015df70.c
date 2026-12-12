#include "game/character_record.h"
#include "game/cold_boot_loader_panels.h"
#include "game/ovl09_draw.h"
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

extern void *D_80213EE8;
extern u8 D_801F36A0;
extern s32 D_801F401C;
extern u8 D_80213EA4[];
extern MarkerList D_80213EA0[];
extern u8 D_80213EEC;
extern u8 D_801939D4;
extern u8 D_801939D3;
extern u16 *D_801F0CA0;
extern u16 *D_800C4BDC;
extern u16 *D_800C4C4C;
extern u8 data_00165060[];
extern u8 D_8018F481_check1;
extern u8 D_80193BC0_copy[][0x38];
extern u8 D_80195560_copy[][0x34];
extern u16 D_801F36BC;
extern u8 D_801F401F;

void *D_8009DD38(unsigned int id);
void *func_000016C4(void *p);
void func_0015DF10(u32 sound);
unsigned char D_8016DEC4(int, int);

static s32 func_0015E498(u8 kind);

void func_0015DF70(void)
{
    D_80213EE8 = 0;
}

void func_0015DF7C(void) {
    u8 flags;
    if (D_80213EE8 == 0) {
        D_80213EE8 = D_8009DD38(0x1DC326E);
    }
    flags = D_801F36A0;
    if ((flags & 1) && !(flags & 4) && D_801F401C < 100) {
        s32 offset;
        if (!(flags & 2)) {
            offset = 0x30;
        } else {
            offset = 0x18;
        }
        D_80213EA4[offset] = 1;
    }
}

void func_0015DFFC(void) {
    if (D_80213EE8 != 0) {
        func_000016C4(D_80213EE8);
    }
    D_80213EE8 = 0;
}

void func_0015E02C(u8 selector)
{
    u8 current, before, selection;
    s32 index, offset;
    Marker *markers;
    Panel *panel;
    D_80213EEC++;
    markers = D_80213EA0[selector].markers;
    current = D_80213EA0[selector].current;
    if ((*D_800C4BDC & *D_801F0CA0) && !func_0005526c(0x300)) {
        u16 flags = markers[current].flags;
        s32 key = flags & 0x4000 ? func_0015E498((u8)flags) : D_80213EA0[selector].key | (u8)flags;
        D_801939D3 = D_801F36A0 & 1;
        D_801939D4 = D_801F401C;
        func_00054e24(key | 0x30000, 0x200, 152, 142, 168, 158, 24, 130, 296, 170);
        panel = func_0005526c(0x300);
        panel->content->field5F4 = 2;
        panel->content->field5F0 = 255;
        func_0015DF10(16);
        return;
    }
    panel = func_0005526c(0x300);
    if (panel) {
        if (panel->content->field5F0 == 255) panel->content->field5F0 = 0;
        return;
    }
    before = D_80213EA0[selector].current;
    if (*D_800C4BDC & 0x4000) {
        D_80213EA0[selector].current = D_80213EA0[selector].field05 = 0;
    } else if (*D_800C4C4C & 0x200) {
        D_80213EA0[selector].current = markers[current].left;
    } else if (*D_800C4C4C & 0x100) {
        D_80213EA0[selector].current = markers[current].right;
    } else if (*D_800C4C4C & 0x800) {
        D_80213EA0[selector].current = markers[current].up;
    } else if (*D_800C4C4C & 0x400) {
        D_80213EA0[selector].current = markers[current].down;
    }
    index = selector;
    offset = index * sizeof(MarkerList);
    if (before != ((MarkerList *)((u8 *)D_80213EA0 + offset))->current) {
        func_0015DF10(2);
    }
    selection = ((MarkerList *)((u8 *)D_80213EA0 + offset))->current;
    if (selection & 128) {
        if (index == 0) {
            if (D_801F36A0 & 4) D_80213EA0[0].current = D_80213EA4[0] & 127;
            else D_80213EA0[0].current = 5;
        } else {
            u8 target;
            if ((index == 2) | (index == 4)) target = (D_801F36A0 & 4) ? selection & 127 : 1;
            else target = selection & 127;
            ((MarkerList *)((u8 *)D_80213EA0 + offset))->current = target;
        }
    }
}

static inline void draw_image_at(s32 y, s32 right, u16 flags, s32 x) {
    if (flags & 0x8000)
        func_00151F40(right, y, 55);
    else
        func_00151F40(x, y, 56);
}

static inline void draw_marker(Marker *marker, s16 x, u32 width, u32 height, u8 *texture) {
    s32 y;
    s32 left;
    u32 frame;
    u8 *image, *palette;

    left = x;
    frame = D_80213EEC;
    image = texture + 64;
    palette = texture + ((frame << 3) & 32);
    y = marker->y;
    COMBAT_DRAW_PAIR(0xDE000000, (u32)data_00165060);
    func_001520E0(palette, image, width, height, 1);

    /* KMC needs the halfword round trip to keep the palette and cursor loads in order. */
    x = left;
    left = x;
    draw_image_at(y, x + 16, marker->flags, left);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

void func_0015E380(u8 selector) {
    Marker *marker;
    marker = (Marker *)(D_80213EA0[selector].current * sizeof(Marker) +
                       (u32)D_80213EA0[selector].markers);

    draw_marker(marker, marker->x, 32, 16, D_80213EE8);
}

static s32 func_0015E498(u8 kind) {
    enum {
        PRIMARY_CLASS_OFFSET = (u32)&((CharacterRecord *)0)->primary_class_id,
        SECONDARY_CLASS_OFFSET = (u32)&((CharacterRecord *)0)->secondary_class_id
    };
    u8 class_id;
    u8 secondary_class_id;
    switch (kind) {
        case 0:
            if (D_801F401F >= PLAYER_CHARACTER_TABLE_COUNT || D_801F401F == 0) {
                class_id = 1;
            } else if (D_801F36A0 & 1) {
                class_id = D_80195560_copy[D_801F401F][SECONDARY_CLASS_OFFSET];
            } else {
                class_id = D_80193BC0_copy[D_801F401F][SECONDARY_CLASS_OFFSET];
            }
            if (D_8018F481_check1 == 4 && class_id == 0x62) {
                class_id = 0xE0;
            }
            return class_id | 0x5000;
        case 4:
            secondary_class_id = 0;
            if (D_801F401F >= PLAYER_CHARACTER_TABLE_COUNT || D_801F401F == 0) {
                class_id = 0;
            } else if (D_801F36A0 & 1) {
                class_id = D_80195560_copy[D_801F401F][PRIMARY_CLASS_OFFSET];
                secondary_class_id = D_80195560_copy[D_801F401F][SECONDARY_CLASS_OFFSET];
            } else {
                class_id = D_80193BC0_copy[D_801F401F][PRIMARY_CLASS_OFFSET];
                secondary_class_id = D_80193BC0_copy[D_801F401F][SECONDARY_CLASS_OFFSET];
            }
            return D_8016DEC4(class_id, secondary_class_id) == 2 ? 0x4005 : 0x4004;
        case 15:
            return ((D_801F36BC >> 8) + 15) | 0x4000;
        case 18:
            return ((D_801F36BC >> 8) + 18) | 0x4000;
        default:
            return 0x40000;
    }
}
