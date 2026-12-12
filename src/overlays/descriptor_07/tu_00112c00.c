#include "game/stage_map_display.h"
#include "common/types.h"
#include "game/stage_map_draw.h"

typedef float f32;

typedef struct {
    u8 pad00[4], level, pad05;
    s8 dx, dy;
    float x, y;
    float angle, speed;
    u8 flags, pad19[3];
    s32 counter;
    u8 field20;
} Cursor;

extern Cursor *D_801AB850;
extern CamF63 *D_8018F58C;
extern u8 D_80196AEE[];
extern u8 D_801971E4[];
extern u8 D_801F365D;
extern u8 D_8018F481;
extern u8 D_801F0D88;
extern u8 g_scenario_resource_containers[];
extern u16 *D_801F0CA0;
extern u16 *D_800E8108;
extern int D_801E91C4;
extern int D_801E91C0;
extern int D_801F0DE0;
extern int D_801F3610;
extern int D_801F0DE8;
extern float D_801F0DB8;
extern float D_801F0DC0;
extern float D_801F0DBC;
extern float D_801F0DC4;
extern s8 D_801F0E13;
extern u16 D_800E8100;
extern u8 D_801F0D90;
extern float D_801F0D94;
extern float D_801E91C8[];
extern float D_8018F578;
extern float D_8018F580;
extern float D_8018F584;
extern float D_8018F588;

int func_801DD244(void);
int func_0005c110(int);
void func_000f6b10(void *, float *, float *, float *);
s32 func_00131984(void);
extern float func_00020bf0(float);
extern float sinf(float);

#define HELD(i) (*D_800E8108 & D_801F0CA0[i])
#define READ_AXIS(stick, axis, pos, neg) { \
    if ((u8)((stick) + 4) >= 9) { \
        D_801AB850->axis = stick; \
        D_801E91C4 = 0; \
        D_801F0D88 = 1; \
    } else if (HELD(pos)) { \
        digital = 1; \
        D_801AB850->axis = 26; \
        D_801F0D88 = 1; \
    } else if (HELD(neg)) { \
        digital = 1; \
        D_801AB850->axis = -26; \
        D_801F0D88 = 1; \
    } \
}

void func_00112C00(float speed)
{
    float point[3], projected_x, projected_y;
    float old_x, old_y, next_x, next_y;
    u8 changed;
    int digital;
    u8 use_map = func_801DD244() != 0;
    D_801F3610 = 0;
    {
        Cursor *cursor = D_801AB850;
        cursor->dx = cursor->dy = 0;
        old_x = cursor->x;
        old_y = cursor->y;
    }
    digital = 0;
    D_801F0D88 = 0;
    READ_AXIS(D_80196AEE[0], dx, 7, 6);
    READ_AXIS(D_801971E4[0], dy, 4, 5);
    if (digital) {
        if (D_801E91C4 < 10) D_801E91C4++;
    } else if (D_801E91C4 != 0) {
        D_801E91C4--;
    }
    if (HELD(7)) D_801AB850->dx = D_801E91C4 * 80 / 15;
    else if (HELD(6)) D_801AB850->dx = -(D_801E91C4 * 80 / 15);
    if (HELD(4)) D_801AB850->dy = D_801E91C4 * 80 / 15;
    else if (HELD(5)) D_801AB850->dy = -(D_801E91C4 * 80 / 15);
    if (HELD(14)) {
        if (!func_0005c110(0x24) && ((unsigned)D_801F0DE0 < 2 || D_801F0DE0 == 42)) {
            D_801F3610 = 1;
            D_801AB850->flags |= 1;
            D_801AB850->x = (D_801AB850->x * 2 + 160) / 3;
            D_801AB850->y = (D_801AB850->y * 2 + 120) / 3;
            return;
        }
    } else if (D_801E91C0 != -2) {
        D_801F0DE8 = D_801E91C0;
        D_801E91C0 = -2;
    }
    changed = 0;
    D_801AB850->flags &= ~1;
    D_801AB850->x += (float)D_801AB850->dx / 128.0f * speed;
    D_801AB850->y += (float)-D_801AB850->dy / 128.0f * speed;
    next_x = D_801AB850->x;
    next_y = D_801AB850->y;
    if (!use_map) {
        func_000f7b70(D_8018F58C, next_x, next_y, point);
    } else if (!D_801AA8A4(g_scenario_resource_containers[0x29], D_8018F58C, D_801AB850->x, D_801AB850->y, point)
            && (D_8018F481 != 0x27 || point[2] < 8.68f)) {
        D_801AB850->x = old_x;
        D_801AB850->y = old_y;
        D_801AA8A4(g_scenario_resource_containers[0x29], D_8018F58C, D_801AB850->x, D_801AB850->y, point);
    }
    if (point[0] < D_801F0DB8 || point[0] > D_801F0DC0
            || point[2] < D_801F0DBC || point[2] > D_801F0DC4) {
        int clipped_y = 0, clipped_x = 0;
        if (point[0] < D_801F0DB8) {
            point[0] = D_801F0DB8;
            clipped_x = 1;
        } else if (point[0] > D_801F0DC0) {
            point[0] = D_801F0DC0;
            clipped_x = 1;
        }
        if (point[2] < D_801F0DBC) {
            point[2] = D_801F0DBC;
            clipped_y = 1;
        } else if (point[2] > D_801F0DC4) {
            point[2] = D_801F0DC4;
            clipped_y = 1;
        }
        func_000f6b10(D_8018F58C, point, &projected_x, &projected_y);
        if (clipped_x) D_801AB850->x = projected_x;
        if (clipped_y) D_801AB850->y = projected_y;
    }
    if (D_801AB850->x < 40.0f) D_801AB850->x = 40.0f;
    else if (D_801AB850->x > 280.0f) D_801AB850->x = 280.0f;
    if (D_801AB850->y < 30.0f) D_801AB850->y = 30.0f;
    else if (D_801AB850->y > 210.0f) D_801AB850->y = 210.0f;
    if (D_801AB850->x != next_x) changed |= 1;
    if (D_801AB850->y != next_y) changed |= 2;
    if (!changed) {
        D_801AB850->dx = 0;
        D_801AB850->dy = 0;
    } else if (D_801F0D88) {
        D_801F3610 = 1;
    }
    if (D_801F0DE8 == -1 || (D_801F365D & 1)) {
        D_801AB850->x = old_x;
        D_801AB850->y = old_y;
        D_801AB850->dx = D_801AB850->dy = 0;
    }
    D_801AB850->flags |= 2;
}

#undef HELD
#undef READ_AXIS

void func_00113410(f32 speed) {
    f32 p[3];
    f32 dx;
    f32 dz;
    f32 x;
    f32 z;
    u8 h = func_00131984() != 0;
    if (D_801F0DE0 != 2 && D_801F3610 != 0) {
        dx = (f32)D_801AB850->dx / 128.0f * speed;
        dz = (f32)-D_801AB850->dy / 128.0f * speed;
        if (!h) {
            D_801AAE10(D_8018F58C, D_801AB850->x, D_801AB850->y, p);
        } else {
            D_801AA8A4(g_scenario_resource_containers[0x29], D_8018F58C, D_801AB850->x, D_801AB850->y, p);
        }
        x = p[0] + dx;
        z = p[2] + dz;
        if (D_801F0DB8 <= x && x <= D_801F0DC0) {
            D_8018F58C->at[0] += dx;
            D_8018F58C->eye[0] += dx;
        } else {
            if (x < D_801F0DB8) {
                x = D_801F0DB8;
            } else if (D_801F0DC0 < x) {
                x = D_801F0DC0;
            }
            D_8018F58C->at[0] += x - p[0];
            D_8018F58C->eye[0] += x - p[0];
            D_801AB850->dx = 0;
        }
        if (D_801F0DBC <= z && z <= D_801F0DC4) {
            D_8018F58C->at[2] += dz;
            D_8018F58C->eye[2] += dz;
        } else {
            if (z < D_801F0DBC) {
                z = D_801F0DBC;
            } else if (D_801F0DC4 < z) {
                z = D_801F0DC4;
            }
            D_8018F58C->at[2] += z - p[2];
            D_8018F58C->eye[2] += z - p[2];
            D_801AB850->dy = 0;
        }
    }
}

void func_00113694(void)
{
    s32 state = D_801F0DE0;
    float target, radians, radius, horizontal_radius;
    CamF63 *camera;

    if (((state != 42) & (state != 0)) && ((state != 1) & (state != 31)))
        return;
    if (state == 1 && D_801F0E13 == 1)
        return;
    if (state != 31) {
        if ((D_800E8100 & D_801F0CA0[12]) && D_801AB850->level < 2)
            ++D_801AB850->level;
        if ((D_800E8100 & D_801F0CA0[13]) && D_801AB850->level != 0)
            --D_801AB850->level;
    }
    D_801F0D90 = D_801AB850->level;
    /* This KMC barrier preserves level store scheduling ahead of angle load. */
    do {} while (0);
    D_801F0D94 = D_801AB850->angle;
    switch (D_801AB850->level) {
    case 1:
        target = (D_801E91C8[0] + D_801E91C8[1]) * 0.6f;
        break;
    case 2:
        target = D_801E91C8[1];
        break;
    case 0:
    default:
        target = D_801E91C8[0];
        break;
    }
    if (D_801AB850->angle < target) {
        D_801F3610 = 1;
        D_801AB850->speed += 0.18f;
        if (D_801AB850->speed > 2.5f) D_801AB850->speed = 2.5f;
        D_801AB850->angle += D_801AB850->speed;
        if (D_801AB850->angle > target) {
            D_801AB850->angle = target;
            D_801AB850->speed = 0;
        }
    } else if (D_801AB850->angle > target) {
        D_801F3610 = 1;
        D_801AB850->speed -= 0.18f;
        if (D_801AB850->speed < -2.5f) D_801AB850->speed = -2.5f;
        D_801AB850->angle += D_801AB850->speed;
        if (D_801AB850->angle < target) {
            D_801AB850->angle = target;
            D_801AB850->speed = 0;
        }
    }
    if (D_801AB850->angle < D_801E91C8[0]) {
        D_801AB850->angle = D_801E91C8[0];
        D_801AB850->speed = 0;
    }
    if (D_801AB850->angle > D_801E91C8[1]) {
        D_801AB850->angle = D_801E91C8[1];
        D_801AB850->speed = 0;
    }
    D_801F0D94 = D_801AB850->angle;
    camera = D_8018F58C;
    {
        /* KMC retains the separate angle and lower-bound reads in this order. */
        float angle = *(volatile float *)&D_801AB850->angle;
        float lower = *(volatile float *)&D_801E91C8[0];
        camera->fov = D_8018F584 + (D_8018F588 - D_8018F584) *
            (angle - lower) / (D_801E91C8[1] - lower);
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
}

void func_00113A30(void) {
    Cursor *cursor = D_801AB850;
    if (cursor->flags & 1) {
        if (cursor->counter < 4) {
            if (++cursor->counter == 4) {
                cursor->field20 = 0;
            }
        }
    } else if (cursor->counter > 0) {
        cursor->counter--;
    }
}
