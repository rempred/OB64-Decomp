#include "common/types.h"
#include "game/boot_command_stream.h"
#include "game/boot_euler_matrix.h"
#include "game/camera_f63_view.h"
#include "game/map_unit.h"
#include "game/scenario_loader_171ea0.h"
#include "game/stage_map_lighting.h"
#include "game/stage_map_site.h"
#include "game/dialog134.h"
#include "game/stage_map_camera.h"
#include "game/stage_site.h"
#include "game/combat_draw_commands.h"

typedef struct {
    u8 pad00[4], level, pad05[0xB];
    float angle, speed;
} MapZoom;

extern u8 D_8018F550;
extern u8 D_8018F551;
extern u8 D_8018F552;

static s32 D_8021AFC0;
static s32 D_8021AFC4;
static void *D_8021AFC8;
static void *D_8021AFCC;
static s32 D_8021AFD0;
static s32 D_8021AFD4;
static u8 D_8021AFD8;
static u8 D_8021AFD9;
static u8 D_8021AFDA;
static s32 D_8021AFDC;
static s32 D_8021AFE0;
static s8 D_8021AFE4;
static s8 D_8021AFE5;
static s8 D_8021AFE6;
static u8 D_8021AFE7;
static u8 D_8021AFE8;
static u8 D_8021AFE9;
static u8 D_8021AFEA;
static u8 D_8021AFEB;

extern s32 D_8018F548;
extern s32 D_8018F54C;
extern s32 D_801F0DE0;
extern s32 D_801F0DE8;
extern s32 D_80214F64;
extern float D_8018F574[];
extern MapZoom *D_801AB850;
extern CamF63 *D_8018F58C;
extern float D_8018F570;
extern float D_8018F578;
extern float D_8018F580;
extern float D_8018F584;
extern float D_8018F588;
extern u8 D_80197AE6;
extern u8 D_801F1038;
extern u8 D_8018F481;

static u8 D_8021AC18 = 0;
static s32 D_8021AC1C = 0;
static Panel *D_8021AC20 = 0;

extern s32 D_801F3658;
extern s32 D_8021AC28;
extern u8 D_8021AC2C;
extern u8 D_80214E84;
extern u8 D_801F365D;
extern u8 D_801F0FE0;
extern u8 D_801F0E0C;
extern void *D_8018F500;
extern void *D_8018F504;
extern void *D_8018F508;
extern void *D_8021AC24;
extern Panel *D_801ED56C;
extern u16 *D_800C4BDC;
extern u16 *D_801F0CA0;
extern u8 D_80193BF8[];
extern s32 D_801F1070;
extern CombatDrawCommand D_80186BD0[];
extern float *D_801F0D28;
extern u8 D_801974E0;
extern u8 D_801974F9;
extern u8 g_scenario_character_records[][0x34];

s32 func_00130794(void);
s32 func_0005c110(s32 flag);
void stage_update_day_night_class_forms(s32 mode);
void func_0013109C(s32 site);
void func_00052284(Panel *panel);
void func_0005c090(s32 flag, s32 value);
void func_0015DF10(u32 value);
s32 func_00131660(void);
Panel *func_00054f10(void *, u16, s16, s16, s16, s16, s16, s16, s16, s16);
int func_00130C2C(void);
struct Panel *D_8017F36C(unsigned short id);

#define COLOR_STEP(step, target, current, frames) { \
    s8 to = *(s8 *)&(target); \
    s8 from = *(s8 *)&(current); \
    (step) = (to - from) / (frames); \
    if ((u8)to != (u8)from && !(step)) { \
        if ((u8)from < (u8)to) (step) = 1; \
        else (step) = -1; \
    } \
}

void func_00173D50(void)
{
    float position[3], radians, radius, horizontal_radius;
    CamF63 *camera;
    s32 index, site;

    if (func_00130794() && D_80197AE6 != 1) {
        s32 current = D_80197AE6;
        if (current == 2) site = 1;
        else if (current == 3) site = 1;
        else if (current == 4) site = 3;
        else if (current == 5) site = 3;
        else if (current == 6) site = 3;
        else if (current == 7) site = 3;
        else site = current == 8 ? 3 : -1;
    } else {
        site = -1;
    }

    func_0012EA80(site, position);
    D_8018F58C->at[0] = position[0];
    D_8018F58C->at[1] = position[1];
    D_8018F58C->at[2] = position[2];
    D_801AB850->level = 2;
    /* Keep both zoom stores ahead of the field-of-view loads. */
    *(volatile float *)&D_801AB850->angle = D_8018F574[0];
    *(volatile float *)&D_801AB850->speed = 0;
    camera = D_8018F58C;
    {
        float angle = D_801AB850->angle;
        float lower = D_8018F570;
        camera->fov = D_8018F584 + (D_8018F588 - D_8018F584) *
            (angle - lower) / (D_8018F574[0] - lower);
    }
    radians = D_801AB850->angle / 360.0f * 6.2831855f;
    {
        float cosine = func_00020bf0(radians);
        radius = D_8018F578;
        horizontal_radius = radius * D_8018F580;
        camera->eye[2] = camera->at[2] + radius * cosine;
    }
    camera = D_8018F58C;
    camera->eye[1] = camera->at[1] + horizontal_radius * sinf(radians);
    D_8018F58C->eye[0] = D_8018F58C->at[0];
    D_8021AC1C = 0;
    /* Retail ROM at 0x00173EF4 omits  when calling stage_map_update_time_of_day_lighting (config/c-interface-retail-calls.json). */
    ((void (*)(void))stage_map_update_time_of_day_lighting)();

    D_8021AFD0 = D_8018F548;
    D_8021AFD4 = D_8018F54C;
    D_8021AFD8 = D_8018F550;
    D_8021AFD9 = D_8018F551;
    D_8021AFDA = D_8018F552;
    D_8018F550 = 10;
    D_8018F551 = 10;
    D_8018F552 = 10;
    D_8018F548 = 640;
    D_8018F54C = 200;
    D_8021AFDC = (D_8021AFD0 - D_8018F548) / 30;
    if (D_8021AFD0 != D_8018F548 && !D_8021AFDC) {
        if (D_8021AFD0 > D_8018F548) D_8021AFDC = 1;
        else D_8021AFDC = -1;
    }
    D_8021AFE0 = (D_8021AFD4 - D_8018F54C) / 30;
    if (D_8021AFD4 != D_8018F54C && !D_8021AFE0) {
        if (D_8021AFD4 > D_8018F54C) D_8021AFE0 = 1;
        else D_8021AFE0 = -1;
    }
    COLOR_STEP(D_8021AFE4, D_8021AFD8, D_8018F550, 40);
    COLOR_STEP(D_8021AFE5, D_8021AFD9, D_8018F551, 30);
    COLOR_STEP(D_8021AFE6, D_8021AFDA, D_8018F552, 30);

    stage_update_day_night_class_forms(2);
    if (func_0005c110(17) || (u32)(D_8018F481 - 63) < 2) {
        D_8018F548 = D_8021AFD0;
        D_8018F54C = D_8021AFD4;
        D_8018F550 = D_8021AFD8;
        D_8018F551 = D_8021AFD9;
        D_8018F552 = D_8021AFDA;
        return;
    }

    D_801F0DE0 = 26;
    D_801F0DE8 = -1;
    D_8021AFC8 = boot_command_stream_dispatch(0x0218E9B4, 25, -3, 1);
    D_8021AFCC = boot_command_stream_dispatch(0x0218E9B4, 25, -3, 4);
    D_8021AFE7 = 0;
    func_00175B48();
    D_80214F64 = 0;
    D_8021AFE9 = 0;
    D_8021AFEA = 0;
    D_8021AFEB = D_801F1038;

    for (index = 0; index < *(const s32 *)&g_map_unit_active_count; ++index) {
        MapUnit *unit = g_map_unit_ptrs[index];
        if (unit->flags & MAP_UNIT_FLAG_MOVING) {
            unit->flags &= ~MAP_UNIT_FLAG_MOVING;
        }
    }
}

#undef COLOR_STEP

#define COLOR_STEP(step, target, current, frames) { \
    s8 to = *(s8 *)&(target); \
    s8 from = *(s8 *)&(current); \
    (step) = (to - from) / (frames); \
    if ((u8)to != (u8)from && !(step)) { \
        if ((u8)from < (u8)to) (step) = 1; \
        else (step) = -1; \
    } \
}

void func_001742D0(int mode)
{
    s32 index;
    D_801F0DE0 = 26;
    D_801F0DE8 = -1;
    D_8021AFC8 = boot_command_stream_dispatch(0x0218e9b4, 25, -3, 1);
    D_8021AFCC = boot_command_stream_dispatch(0x0218e9b4, 25, -3, 4);
    D_8021AFE7 = 0;
    D_8021AFD0 = D_8018F548;
    D_8021AFD4 = D_8018F54C;
    D_8021AFD8 = D_8018F550;
    D_8021AFD9 = D_8018F551;
    D_8021AFDA = D_8018F552;
    D_8021AFDC = 0;
    D_8021AFE0 = 0;
    COLOR_STEP(D_8021AFE4, D_8021AFD8, D_8018F550, 40);
    COLOR_STEP(D_8021AFE5, D_8021AFD9, D_8018F551, 30);
    COLOR_STEP(D_8021AFE6, D_8021AFDA, D_8018F552, 30);
    func_00175B48();
    D_8021AFC0 = 2;
    D_80214F64 = 0;
    D_8021AFE9 = 0;
    D_8021AFEA = 1;
    D_8021AFEB = mode;
    /* One count load supplies the entry check and the entire unit scan. */
    for (index = 0; index < *(const s32 *)&g_map_unit_active_count; ++index) {
        MapUnit *unit = g_map_unit_ptrs[index];
        if (unit->flags & MAP_UNIT_FLAG_MOVING) {
            unit->flags &= ~MAP_UNIT_FLAG_MOVING;
        }
    }
}

#undef COLOR_STEP

#define PRESSED() ((*D_800C4BDC & D_801F0CA0[0]) || (*D_800C4BDC & D_801F0CA0[1]))
#define SHOW(id, first, count, width) { \
    args[0] = (first); \
    args[1] = D_8018F504; \
    args[2] = D_8018F508; \
    func_00134830(id, args[0], args[1], args[2], count, width); \
}
#define ADVANCE(current, step, target) { \
    current += step; \
    if ((step) >= 0) { \
        if ((current) >= (target)) { \
            (current) = (target); \
            ++D_8021AC28; \
        } \
    } \
    else if ((current) < (target)) { \
        (current) = (target); \
        ++D_8021AC28; \
    } \
}

void func_0017456C(void)
{
    float position[3];
    void *args[3];
    s32 site;
    switch (D_80214F64) {
    case 0:
        if (func_00175B5C() == 2) {
            ++D_80214F64;
            func_00175B9C(position);
            func_0010D484(position[0], position[1], position[2], D_8018F58C, 40);
        }
        break;
    case 1:
        func_00175C44();
        if (D_8018F481 == 2 && !func_0005c110(0)) {
            func_00175B48();
            D_80214F64 += 101;
        } else ++D_80214F64;
        break;
    case 2:
        if (D_8021AC2C) {
            if (func_00175B5C() == 1) {
                func_0012EA80(-1, position);
                func_0010D484(position[0], position[1], position[2], D_8018F58C, 40);
                D_8021AC2C = 0;
                ++D_80214F64;
            }
        } else {
            if (!D_8021AFE9) {
                if (D_80214E84) break;
            } else if (!PRESSED()) break;
            func_00052284(D_801ED56C);
            D_801ED540.id = -1;
            func_00175B48();
            D_8021AC2C = 1;
        }
        break;
    case 3:
        for (site = 0; site < D_801F1070; ++site) {
            if (g_stage_site_records[site].flags & 16) break;
        }
        func_0013109C((u16)site);
        SHOW(40, D_80193BF8, 2, 23);
        ++D_80214F64;
        break;
    case 4:
        if (!D_80214E84) {
            func_00052284(D_801ED56C);
            D_801ED540.id = -1;
            func_00175B48();
            ++D_80214F64;
        }
        break;
    case 5:
        if (func_00175B5C() == 1) {
            if (D_801F0E0C != 255) {
                SHOW(41, D_8018F500, 2, 120);
                ++D_80214F64;
            } else if (D_8018F481 == 4) {
                SHOW(116, D_8018F500, 2, 120);
                ++D_80214F64;
            } else D_80214F64 += 2;
        }
        /* Fall through to process the dialog in the same update. */
    case 6:
        if (D_801ED540.id != -1 && !D_801ED56C->field26 && PRESSED()) {
            func_00052284(D_801ED56C);
            D_801ED540.id = -1;
            if (D_8018F481 == 4) ++D_80214F64;
            else {
                D_80214F64 = 20;
                D_8021AFE8 = 15;
            }
        }
        break;
    case 20:
        if (!--D_8021AFE8) {
            SHOW(49, D_8018F500, 1, 100);
            func_0015DF10(9);
            ++D_80214F64;
        }
        break;
    case 21:
        if (D_801ED540.id != -1 && !D_801ED56C->field26 && PRESSED()) {
            func_00052284(D_801ED56C);
            D_801ED540.id = -1;
            D_8021AFE8 = 0;
            D_80214F64 = 7;
        }
        break;
    case 7:
        if (D_8021AFE7 >= 5) D_8021AFE7 -= 5;
        else {
            D_8021AFE7 = 0;
            D_8021AC18 = 0;
            ++D_80214F64;
            if (D_8021AFEA) D_80214F64 = 9;
        }
        break;
    case 8:
        D_8021AC28 = 0;
        if (!D_8021AC18) {
            if (D_8021AFE8 < 251) D_8021AFE8 += 5;
            else D_8021AFE8 = 255;
            if (D_8021AFE8 == 255) D_8021AC18 = 1;
        }
        ADVANCE(D_8018F548, D_8021AFDC, D_8021AFD0);
        ADVANCE(D_8018F54C, D_8021AFE0, D_8021AFD4);
        ADVANCE(D_8018F550, D_8021AFE4, D_8021AFD8);
        ADVANCE(D_8018F551, D_8021AFE5, D_8021AFD9);
        ADVANCE(D_8018F552, D_8021AFE6, D_8021AFDA);
        if (D_8021AC28 >= 5 && D_8021AC18 == 1) ++D_80214F64;
        break;
    case 9:
        if (D_8021AFE8 >= 5) D_8021AFE8 -= 5;
        else D_8021AFE8 = 0;
        if (!D_8021AFE8) D_8021AC18 = 0;
        if (!D_8021AC18) {
            s32 *state = &D_801F0DE0;
            boot_command_stream_resource_node_dispatch(0x0218E9B4, 25, -20, 1);
            boot_command_stream_resource_node_dispatch(0x0218E9B4, 25, -20, 4);
            D_80214F64 = 0;
            *state = 0;
            D_801F0DE8 = 0;
            D_801F365D &= ~1;
            if (!func_0005c110(34) && !func_00130794()) {
                *state = 47;
                D_801F365D |= 1;
                D_8021AC20 = func_00054f10(D_8021AC24, 0x100, 152, 82, 168, 98, 39, 70, 281, 140);
                D_8021AC20->content->field5F4 = 4;
                D_8021AC20->content->key = 0x10000;
                func_0005c090(34, 1);
            }
            if (D_8021AFEA) {
                D_801F0DE0 = 3;
                D_801F3658 = -1;
                D_801F0DE8 = 0;
                D_801F0FE0 = 4;
                D_801F365D |= 1;
                if (func_00131660()) ++D_801F0FE0;
            }
            if (D_8018F481 == 2 && func_0005c110(0) && !D_8021AFEB) {
                func_0012EA80(7, position);
                func_0010D484(position[0], position[1], position[2], D_8018F58C, 40);
                D_80214F64 = 10;
            }
        }
        break;
    case 10:
        D_801F0DE0 = 0;
        D_801F0DE8 = 0;
        D_80214F64 = 0;
        D_801F365D &= ~1;
        break;
    case 102:
        if (func_00175B5C() == 2) D_80214F64 -= 100;
        break;
    }
}

#undef PRESSED
#undef SHOW
#undef ADVANCE

void func_00175060(void) {
    D_8021AC1C += 2;
    if ((u32)(D_80214F64 - 8) >= 12) {
        if (D_8021AC1C >= 0x74) {
            D_8021AC1C = 0;
        }
    } else {
        D_8021AC1C = 0x60;
    }
    if (D_80214F64 < 7) {
        if (D_8021AC18 == 0) {
            D_8021AFE7 += 5;
            if (D_8021AFE7 >= 0x78) {
                D_8021AC18 = 1;
            }
        } else {
            D_8021AFE7 -= 5;
            if (D_8021AFE7 < 0x1F) {
                D_8021AC18 = 0;
            }
        }
    }
}

void func_00175134(s32 x0, s32 y0, s32 x1, s32 y1, s32 s) {
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE4) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)(x1 << 2)) > (0) ? ((s16)(x1 << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)(y1 << 2)) > (0) ? ((s16)(y1 << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); _g->second = ((unsigned int)(((unsigned int)((0)) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)(x0 << 2)) > (0) ? ((s16)(x0 << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)(y0 << 2)) > (0) ? ((s16)(y0 << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)((0xE1)) & ((0x01 << (8)) - 1)) << (24))); _g->second = (unsigned int)((((unsigned int)(((unsigned int)(((s << 5) - (((s16)(x0 << 2) < 0) ? (((s16)(1 << 10) < 0) ? ((((((s16)(x0 << 2) * (s16)(1 << 10)) >> 7)) > (0) ? ((((s16)(x0 << 2) * (s16)(1 << 10)) >> 7)) : (0))) : ((((((s16)(x0 << 2) * (s16)(1 << 10)) >> 7)) < (0) ? ((((s16)(x0 << 2) * (s16)(1 << 10)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)(((0) - (((y0 << 2) < 0) ? (((s16)(1 << 10) < 0) ? ((((((s16)(y0 << 2) * (s16)(1 << 10)) >> 7)) > (0) ? ((((s16)(y0 << 2) * (s16)(1 << 10)) >> 7)) : (0))) : ((((((s16)(y0 << 2) * (s16)(1 << 10)) >> 7)) < (0) ? ((((s16)(y0 << 2) * (s16)(1 << 10)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (0))))); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)((0xF1)) & ((0x01 << (8)) - 1)) << (24))); _g->second = (unsigned int)((((unsigned int)(((unsigned int)((1 << 10)) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)((1 << 10)) & ((0x01 << (16)) - 1)) << (0))))); }; };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; };
}

#define EMIT COMBAT_DRAW_PAIR
#define SYNC() EMIT(0xE7000000, 0)
#define PALETTE(resource) { \
    SYNC(); \
    EMIT(0xE3001001, 0x8000); \
    EMIT(0xFD100000, (u32)(resource)); \
    EMIT(0xE8000000, 0); \
    EMIT(0xF5000100, 0x07000000); \
    EMIT(0xE6000000, 0); \
    EMIT(0xF0000000, 0x073FC000); \
}
#define STRIP(resource, offset, load, tile, size) { \
    SYNC(); \
    EMIT(0xFD500000, (u32)(resource) + (offset)); \
    EMIT(0xF5500000, 0x07080200); \
    EMIT(0xE6000000, 0); \
    EMIT(0xF3000000, load); \
    SYNC(); \
    EMIT(tile, 0x80200); \
    EMIT(0xF2000000, size); \
}

/* The optional draw can update the scroll offset. Reload it before placing the next strip. */
#define DRAW_ROW(top, bottom) { \
    if (D_8021AC1C < 96) { \
        func_00175134(0, top, 96 - D_8021AC1C, bottom, D_8021AC1C); \
        SYNC(); \
        x = 116 - D_8021AC1C; \
    } else { \
        x = 116 - D_8021AC1C; \
    } \
    func_00175134(x, top, x + 96, bottom, 0); \
    SYNC(); \
    x += 116; \
    func_00175134(x, top, x + 96, bottom, 0); \
    SYNC(); \
    x += 116; \
    func_00175134(x, top, x + 96, bottom, 0); \
}

void func_001752A8(void)
{
    s32 x, y;
    y = 190;
    EMIT(0xDE000000, (u32)D_80186BD0);
    EMIT(0xE200001C, 0x00504240);
    EMIT(0xFCFF9BFF, 0xFF34FE7F);
    EMIT(0xFB000000, 0xDFDFDF00 | D_8021AFE7);
    PALETTE(D_8021AFC8);
    STRIP(D_8021AFC8, 0x200, 0x071AF0AB, 0xF5481800, 0x17C020);
    DRAW_ROW(y, y + 9);
    STRIP(D_8021AFC8, 0x560, 0x071AF0AB, 0xF5481800, 0x17C020);
    y += 9;
    DRAW_ROW(y, y + 9);
    SYNC();
    EMIT(0xFCFF9BFF, 0xFF34FE7F);
    EMIT(0xFB000000, 0xDFDFDF00 | D_8021AFE8);
    PALETTE(D_8021AFCC);
    STRIP(D_8021AFCC, 0x200, 0x0727F080, 0xF5482000, 0x1FC024);
    func_00175134(D_8021AC1C, 108, D_8021AC1C + 128, 118, 0);
    STRIP(D_8021AFCC, 0x700, 0x0723F080, 0xF5482000, 0x1FC020);
    func_00175134(D_8021AC1C, 118, D_8021AC1C + 128, 128, 0);
    SYNC();
}

#undef EMIT
#undef SYNC
#undef PALETTE
#undef STRIP
#undef DRAW_ROW

void func_00175B48(void) {
    *(int *)0x8021AFC0 = 0;
    *(int *)0x8021AFC4 = 0;
}

s32 func_00175B5C(void) {
    if (++D_8021AFC4 >= 30) {
        D_8021AFC0++;
    }
    return D_8021AFC0;
}

#define COPY_COORDINATE(index) do { position[index] = current[2 + (index)]; } while (0)

void func_00175B9C(float *position) {
    const float *current;
    switch (D_8018F481) {
    case 2:
        func_0012EA80(-1, position);
        if (!func_0005c110(0)) break;
        /* Fall through to use the current position. */
    case 0x27:
    case 0x2f:
    case 0x30:
    case 0x33:
    case 0x3c:
    case 0x3d:
        current = D_801F0D28;
        COPY_COORDINATE(0);
        COPY_COORDINATE(1);
        COPY_COORDINATE(2);
        break;
    case 0x2d:
    case 0x2e:
        func_0012EA80(7, position);
        break;
    default:
        func_0012EA80(func_00130C2C(), position);
        break;
    }
}

#undef COPY_COORDINATE

void func_00175C44(void) {
    void *args[3];
    switch (D_8018F481) {
    case 2:
        if (!func_0005c110(0)) {
            args[0] = D_8018F500;
            args[1] = D_8018F504;
            args[2] = D_8018F508;
            func_00134830(0x2a, args[0], args[1], args[2], 2, 100);
            D_8021AFE9 = 1;
        } else {
            func_0013109C((u16)func_00130C2C());
            args[0] = D_8018F500;
            args[1] = D_8018F504;
            args[2] = D_8018F508;
            func_00134830(0x27, args[0], args[1], args[2], 2, 37);
        }
        break;
    case 0x27:
    case 0x2f:
    case 0x30:
    case 0x33:
    case 0x3c:
    case 0x3d:
        func_0013109C((u16)func_00130C2C());
        if (((D_8018F481 == 0x27) | (D_8018F481 == 0x30)) || ((D_8018F481 == 0x3d) | (D_8018F481 == 0x33)) || func_0005c110(0)) goto primary;
        args[0] = g_scenario_character_records[D_801974F9];
        goto selected;
    primary:
        args[0] = g_scenario_character_records[D_801974E0];
    selected:
        args[1] = D_8018F504;
        args[2] = D_8018F508;
        func_00134830(0x2b, args[0], args[1], args[2], 2, 37);
        break;
    case 0x2d:
    case 0x2e:
        func_0013109C(7);
        args[0] = D_8018F500;
        args[1] = D_8018F504;
        args[2] = D_8018F508;
        func_00134830(0x2e, args[0], args[1], args[2], 2, 37);
        break;
    default:
        func_0013109C((u16)func_00130C2C());
        args[0] = D_8018F500;
        args[1] = D_8018F504;
        args[2] = D_8018F508;
        func_00134830(D_8018F481 == 0x25 || D_8018F481 == 0x26 || D_8018F481 == 0x32 ? 0x7e : 0x27,
                       args[0], args[1], args[2], 2, 37);
        break;
    }
}

void func_00175EE8(void) {
    if (D_8017F36C(0x100) == 0) {
        D_801F0DE0 = 0;
        D_801F365D &= 0xFE;
    }
}
