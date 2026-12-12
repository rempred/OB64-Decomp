#include "common/types.h"
#include "game/boot_command_stream.h"
#include "game/boot_euler_matrix.h"
#include "game/camera_f63_view.h"
#include "game/map_unit.h"
#include "game/scenario_loader_171ea0.h"
#include "game/stage_map_lighting.h"
#include "game/stage_map_site.h"

extern u8 D_8018F550, D_8018F551, D_8018F552;
extern u8 D_8021AFD8, D_8021AFD9, D_8021AFDA;
extern s8 D_8021AFE4, D_8021AFE5, D_8021AFE6;
extern u8 D_8021AFE7, D_8021AFE9, D_8021AFEA, D_8021AFEB;
extern s32 D_8018F548, D_8018F54C, D_8021AFD0, D_8021AFD4;
extern s32 D_8021AFDC, D_8021AFE0;
extern s32 D_801F0DE0, D_801F0DE8, D_80214F64;
extern void *D_8021AFC8, *D_8021AFCC;

#define COLOR_STEP(step, target, current, frames) { \
    s8 to = *(s8 *)&(target); \
    s8 from = *(s8 *)&(current); \
    (step) = (to - from) / (frames); \
    if ((u8)to != (u8)from && !(step)) { \
        if ((u8)from < (u8)to) (step) = 1; \
        else (step) = -1; \
    } \
}

typedef struct {
    u8 pad00[4], level, pad05[0xB];
    float angle, speed;
} MapZoom;

extern float D_8018F574[];
extern MapZoom *D_801AB850;
extern CamF63 *D_8018F58C;
extern float D_8018F570, D_8018F578, D_8018F580, D_8018F584, D_8018F588;
extern u8 D_80197AE6, D_801F1038, D_8018F481;
extern s32 D_8021AC1C;

s32 func_00130794(void);
s32 func_0005c110(s32 flag);
void stage_update_day_night_class_forms(s32 mode);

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
