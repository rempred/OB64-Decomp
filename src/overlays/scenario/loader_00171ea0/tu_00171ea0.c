#include "game/boot_command_stream.h"
#include "game/boot_state_slot_callbacks.h"
#include "game/cutscene_panels.h"
#include "game/icon_coordinate.h"
#include "game/map_unit.h"
#include "game/panel_constructor.h"
#include "game/scenario_loader_171ea0.h"
#include "game/scenario_loader_draw.h"
#include "game/stage_site.h"
#include "game/texture_load_calls.h"

/* Use the six-argument drawing macro for the rectangles below. */
#undef PANEL_RECT
#include "game/scenario_panel_rect.h"

typedef struct {
    u8 unk00[0x5C];
    s16 site_index;
    u8 site_mode, unk5F;
    void *label;
    u8 phase, timer, unk66[2];
    Panel *label_panel, *image_panel;
    u8 *strips70, *image74, *strips78, *image7C;
} SitePanelState;

typedef struct {
    u16 flags;
    u8 flags2;
    u8 flags3;
    u8 unk04[0x10];
    BootStateSlotCallback update;
    BootStateSlotCallback draw;
    BootStateSlotCallback exit;
    u16 size;
    u8 unk22[2];
    s32 field_24;
} SceneSlot;

typedef struct {
    u8 prefix[0x1c];
    u16 flags;
    u8 field_1E, pad1F;
    u16 value, pad22;
} SiteRecord;

extern s16 D_8021AFB0;
u8 D_8021AFB2;
s8 D_8021AFB3;
u8 D_8021AFB4;
extern u8 D_80214E84;
extern u8 D_800E91D0[];
static SitePanelState *D_8021AA70 = (SitePanelState *)D_800E91D0;
static u8 dataPadding[12] = { 0 };
extern SceneSlot D_800E7A30;
extern u8 D_800E7A33;
extern u16 *D_800C4BDC;
extern s32 D_801F1070;
extern SiteRecord D_801951B0[];
extern s32 D_801F0DE0;
extern u8 D_80219010[];
extern u8 D_80219690[];
extern u8 D_80219890[];
extern u8 D_80219F10[];
extern u8 D_8021A590[];
extern u8 D_8021A730[];
extern u8 D_801F365D;
extern s32 D_801F0DE8;
extern s32 D_801F3658;
extern u8 D_801F0FDF;
extern u8 D_801F0FE0;
extern u8 D_801F0FE1;
extern u8 D_80210219;

int func_0000735C(unsigned short, void *, short, short, unsigned short, unsigned short, unsigned short);
void D_8017C384(struct Panel *);
void D_8020CDA0(s32 se);
s32 func_0005148c(void *record);
s32 func_801DD244(void);
void D_80179018(void);
u8 D_801DADF0(void *unit);
s32 D_801DD244(void);
s32 D_80186210(s32 a);

void func_00171F1C(int slot);
void func_00171FE8(int slot);
static void func_00172298(void);
static void func_00172364(void);
void func_00173BF8(int slot);

void func_00171EA0(s16 site_index, u8 strip_index, u8 image_index, u8 image74_index) {
    D_8021AFB0 = site_index;
    D_8021AFB2 = strip_index;
    D_8021AFB3 = image_index;
    D_8021AFB4 = image74_index;
    func_0000735C(0xC000, func_00171F1C, 0x66, 0x41, 0x70, 0x4B, 0xC8);
    D_80214E84 = 1;
}

unsigned char func_00171F10(void)
{
    return *(unsigned char *)0x80214E84;
}

void func_00171F1C(int slot) {
    D_800E7A30.flags2 |= 8;
    D_800E7A33 |= 1;
    D_800E7A30.flags2 |= 1;
    D_800E7A30.flags |= 0x200;
    D_800E7A30.update = func_00171FE8;
    D_800E7A30.draw = func_00173BF8;
    D_800E7A30.size = 0x80;
    D_800E7A30.field_24 = 0;
    D_8021AA70->site_index = D_8021AFB0;
    D_8021AA70->site_mode = 0;
    D_8021AA70->label = 0;
    D_8021AA70->phase = 0;
    D_8021AA70->timer = 0;
    D_8021AA70->label_panel = 0;
    D_8021AA70->image_panel = 0;
    D_8021AA70->strips70 = 0;
    D_8021AA70->image74 = 0;
    D_8021AA70->strips78 = 0;
    D_8021AA70->image7C = 0;
    func_00172298();
}

void func_00171FE8(int slot) {
    SiteRecord *site = &D_801951B0[0];
    if ((u16)D_8021AA70->site_index < D_801F1070) {
        site = &D_801951B0[(u16)D_8021AA70->site_index];
    } else {
        D_800E7A30.flags2 |= 2;
    }
    if (!(site->flags & 6)) {
        D_8021AA70->site_mode = 0;
    } else if (site->flags & 2) {
        D_8021AA70->site_mode = 1;
    } else {
        D_8021AA70->site_mode = 2;
    }
    D_8021AA70->label = site;
    switch (D_8021AA70->phase) {
        case 0:
            if (D_8021AA70->label_panel == 0) {
                Panel *label_panel;
                Panel *image_panel;
                label_panel = D_8017BFB0(0, 0, func_001723B4, 100, 110, 220, 210, 80, 90, 240, 230);
                D_8021AA70->label_panel = label_panel;
                label_panel->flags |= 3;
                image_panel = D_8017BFB0(0, 0, func_001726A0, 80, 40, 240, 190, 60, 20, 260, 210);
                D_8021AA70->image_panel = image_panel;
                image_panel->flags |= 3;
            }
            if (D_8021AA70->timer >= 9) {
                D_8021AA70->phase = 1;
                D_8021AA70->timer = 0;
            } else {
                D_8021AA70->timer++;
            }
            break;
        case 1:
            if (*D_800C4BDC & 0xC000) {
                D_8021AA70->phase = 2;
                D_8020CDA0(1);
            }
            break;
        case 2:
            if (D_8021AA70->label_panel != 0) {
                D_8017C384(D_8021AA70->label_panel);
                D_8017C384(D_8021AA70->image_panel);
                D_8021AA70->label_panel = 0;
                D_8021AA70->image_panel = 0;
            }
            if (D_8021AA70->timer >= 17) {
                D_8021AA70->phase = 3;
                D_8021AA70->timer = 0;
            } else {
                D_8021AA70->timer++;
            }
            break;
        case 3:
            func_00172364();
            D_80214E84 = 0;
            D_800E7A30.flags2 |= 2;
            break;
    }
}

static void func_00172298(void) {
    if (D_8021AA70->strips70 == 0) {
        D_8021AA70->strips70 = func_0000978C(0x218E9B4, 0x16, -3, 0);
        D_8021AA70->image74 = func_0000978C(0x218E9B4, 0x16, -3, D_8021AFB4 + 0x14);
        D_8021AA70->strips78 = func_0000978C(0x218E9B4, 0x16, -3, D_8021AFB2 + 1);
        D_8021AA70->image7C = func_0000978C(0x218E9B4, 0x16, -3, D_8021AFB3 + 0xC);
    }
}

static void func_00172364(void) {
    if (D_8021AA70->strips70 != 0) {
        D_80079618(0x218E9B4, 0x16, -0x11);
        D_8021AA70->strips70 = 0;
        D_8021AA70->image74 = 0;
        D_8021AA70->strips78 = 0;
        D_8021AA70->image7C = 0;
    }
}

static inline u32 label_width(u32 measured, u8 minimum)
{
    if ((u8)measured < minimum) {
        return minimum;
    }
    return measured;
}

void func_001723B4(Panel *panel, s32 index)
{
    s32 left, y;
    u32 width;
    u32 text_width;

    if (PANEL_ALPHA(panel, index)) {
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        func_000523b4(PANEL_ALPHA(panel, index));
        COMBAT_DRAW_PAIR(0xE200001C, 0x00504240);
        COMBAT_DRAW_PAIR(0xFC119623, 0xFF2FFFFF);
        COMBAT_DRAW_PAIR(0xFA000000, 0xffffff00 | (u8)PANEL_ALPHA(panel, index));
        COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
        COMBAT_DRAW_PAIR(0xD7000002, 0x80008000);
        text_width = func_0005148c(D_8021AA70->label);
        width = label_width((u8)text_width, 77);
        left = 144 - (width >> 1);
        y = 146;
        func_001520E0(D_801F36C0 + 0x520, D_801F0B90 + 0x3e28, 32, 45, 10);
        func_00151F40(left, y, 118);
        PANEL_RECT(left + 16, y + 3, left + ((u16)width + 16), y + 24, 0, 24);
        {
            s32 span = (u16)width + 16;
            func_00151F40(left + span, y, 119);
        }
        if ((u8)text_width < 77) {
            left = 160 - ((u8)text_width >> 1);
        } else {
            left += 16;
        }
        func_0004ef34(D_8021AA70->label, left, y + 6);
    }
}

#define EMIT COMBAT_DRAW_PAIR
#define SYNC() EMIT(0xE7000000, 0)
#define LOAD_IMAGE(image, format, tile_flags, block, tile, wrap, size) { \
    EMIT(format, (u32)(image)); \
    EMIT((format) == 0xfd100000 ? 0xf5100000 : 0xf5500000, tile_flags); \
    EMIT(0xe6000000, 0); \
    EMIT(0xf3000000, block); \
    SYNC(); \
    EMIT(tile, wrap); \
    EMIT(0xf2000000, size); \
}
#define RECT(x0,y0,x1,y1,s) PANEL_RECT(x0,y0,x1,y1,s,0)

void func_001726A0(Panel *panel, s32 index)
{
    SiteRecord *site = D_801951B0;
    s32 field_index;
    s32 strip, x, y;
    u8 *image;
    if (!PANEL_ALPHA(panel, index)) {
        return;
    }
    x = 114;
    y = 72;
    site += (u16)D_8021AA70->site_index;
    SYNC();
    func_000523b4(PANEL_ALPHA(panel, index));
    SYNC();
    EMIT(0xe200001c, 0x00504240);
    EMIT(0xfcff9bff, 0xff34fe7f);
    EMIT(0xe3001201, 0x2000);
    EMIT(0xe3001001, 0);
    EMIT(0xfb000000, (u8)PANEL_ALPHA(panel, index));
    image = D_8021AA70->strips70;
    for (strip = 0; strip < 19; ++strip) {
        LOAD_IMAGE(image + strip * 0x2e0, 0xfd100000, 0x07014070, 0x0716f05a, 0xf5102e00, 0x14070, 0x16c00c);
        func_00151F40(x, y + strip * 4, 114);
        SYNC();
    }
    image = D_8021AA70->strips78;
    for (strip = 0; strip < 2; ++strip) {
        LOAD_IMAGE(image + strip * 0xfc0, 0xfd100000, 0x07014070, 0x077df062, 0xf5102a00, 0x14070, 0x14c05c);
        func_00151F40(x, y + strip * 24, 115);
        SYNC();
    }
    LOAD_IMAGE(image + strip * 0xfc0, 0xfd100000, 0x07014070, 0x0763b062, 0xf5102a00, 0x14070, 0x14c048);
    func_00151F40(x, y + strip * 24, 116);
    SYNC();
    if (D_8021AFB3 >= 0) {
        LOAD_IMAGE(D_8021AA70->image7C, 0xfd100000, 0x07000000, 0x0718f19a, 0xf5100a00, 0, 0x4c04c);
        func_00151F40(x + 68, y, 117);
        SYNC();
    }
    if (D_801F0DE0 != 26 && !func_801DD244()) {
        if (site->flags & 0x300) {
            func_000E4FE4(0x0218e9b4, 1, 2, site->flags & 0x100 ? 20 : 21, 16);
            RECT(x + 5, y + 54, x + 21, y + 70, 0);
            SYNC();
            LOAD_IMAGE(D_80219010, 0xfd100000, 0x07000000, 0x0733f100, 0xf5101000, 0, 0x7c064);
            RECT(x, y + 50, x + 32, y + 76, 0);
            SYNC();
        }
        {
            u8 saved_mode;

            SYNC();
            saved_mode = D_8018F480;
            D_8018F480 = 2;
            EMIT(0xed000000, 0x4fc3bc);
            SYNC();
            EMIT(0xe3001001, 0x8000);
            EMIT(0xfd100000, (u32)D_80219690);
            EMIT(0xe8000000, 0);
            EMIT(0xf5000100, 0x07000000);
            EMIT(0xe6000000, 0);
            EMIT(0xf0000000, 0x073fc000);
            SYNC();
            LOAD_IMAGE(D_80219890, 0xfd500000, 0x07000070, 0x0733f09e, 0xf5481a00, 0x70, 0x19c03c);
            RECT(x - 20, y + 105, x + 84, y + 121, 0);
            SYNC();
            LOAD_IMAGE(D_80219F10, 0xfd500000, 0x07000070, 0x0733f09e, 0xf5481a00, 0x70, 0x19c03c);
            RECT(x - 20, y + 121, x + 84, y + 137, 0);
            SYNC();
            LOAD_IMAGE(D_8021A590, 0xfd500000, 0x07000060, 0x070cf09e, 0xf5481a00, 0x60, 0x19c00c);
            RECT(x + 84, y + 119, x + 119, y + 123, 0);
            RECT(x + 84, y + 133, x + 119, y + 137, 0);
            SYNC();
            for (field_index = 0; field_index < 2; ++field_index) {
                u32 row = field_index == 0 ? 5 : 19;
                u8 value = site->field_1E;
                u32 hundreds, tens, ones;
                value = (u8)value != 255 ? ((value & 128) ? (value & 127) : value) : 50;
                LOAD_IMAGE(D_8021A730, 0xfd500000, 0x07000070, 0x0719f09e, 0xf5481a00, 0x70, 0x19c01c);
                hundreds = field_index == 0 ? (u16)(site->value / 100) : (u8)((u8)value / 100);
                if (hundreds) {
                    RECT(x + 84, (s16)(y + (row + 105)), x + 92, (s16)(y + (row + 105)) + 8, hundreds * 8);
                }
                tens = field_index == 0 ? (u16)(site->value % 100) / 10 : (u8)((u8)value % 100) / 10;
                if ((hundreds != 0) | (tens != 0)) {
                    RECT(x + 92, (s16)(y + (row + 105)), x + 100, (s16)(y + (row + 105)) + 8, tens * 8);
                }
                ones = field_index == 0 ? site->value % 10 : (u8)value % 10;
                RECT(x + 100, (s16)(y + (row + 105)), x + 108, (s16)(y + (row + 105)) + 8, ones * 8);
                SYNC();
            }
            D_8018F480 = saved_mode;
        }
    }
}

#undef EMIT
#undef SYNC
#undef LOAD_IMAGE
#undef RECT

void func_00173BF8(int slot) {
    D_80179018();
    D_8018F480 = 0;
}

void func_00173C1C(void) {
    if (D_80214E84 == 0) {
        D_801F0DE0 = 0;
        D_801F0DE8 = 0;
        D_801F365D &= 0xFE;
    }
}

void func_00173C58(void) {
    MapUnit *unit = g_map_unit_ptrs[D_801F3658];
    /* KMC reserves these bytes in the original stack frame. */
    u8 frame_storage[16];
    if (D_80214E84 != 0) {
        return;
    }
    D_801F0DE0 = 4;
    D_801F0FE1 = D_801DADF0(unit);
    D_801F0FDF = 5;
    D_801F0FE0 = 1;
    if ((D_801DD244() && !(g_stage_site_records[unit->location].flags & 6)) || D_80186210(30)) {
        D_801F0FDF = 0;
        D_801F0FE0 = 2;
    } else if (D_801DD244()) {
        D_801F0FE0 = 0;
    }
    D_80210219 = 0x11;
}
