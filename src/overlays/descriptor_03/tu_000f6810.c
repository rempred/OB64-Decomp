#include "common/types.h"
#include "game/camera_f63_view.h"
#include "game/ovl03_map_draw.h"
#include "game/ovl03_terrain_height.h"
#include "game/ovl04_window_records.h"
#include "game/stage_map_draw.h"

typedef float f32;

typedef struct {
    u16 width, depth;
    float minX, maxX, minY, maxY, minZ, maxZ;
} HeightGrid;

typedef struct { HeightGrid *grids[10]; u8 pad28[0x80]; } MapSlot;

extern MapSlot D_800E8328[];
extern u8 D_800E8354[][0xA8];

void D_8007FFD0(f32 *v);
f32 *D_8007FEE0(f32 *out, f32 *a, f32 *b);
void D_80080040(f32 *out, f32 *a, f32 *b);
void D_80080190(f32 *v, f32 s);
f32 *D_8007FF70(f32 *out, f32 *v);
f32 D_8009CE20(f32 x);
void D_800800C0(f32 *out, f32 *a, f32 *b);
void D_800801D0(f32 *a, f32 *b);
void D_80080150(f32 *a, f32 *b);
void D_8007FE50(f32 *dst, f32 *src);
f32 *D_80080080(f32 *out, f32 *a, f32 s);
f32 sinf(f32 x);
f32 func_00020bf0(f32 x);
void mtx_apply_vec3(f32 mf[4][4], f32 x, f32 y, f32 z, f32 *ox, f32 *oy, f32 *oz);
extern float hypotf(float x, float y);
extern float __builtin_sqrtf(float x);
extern void func_000F3E90(int map, int width);
f32 *D_80080020(f32 *v, f32 x, f32 y, f32 z);

void func_000f6810(f32 fov, f32 aspect, f32 *eye, f32 *at, f32 *up, f32 far, FrustumF63 *f) {
    f32 h[3];
    f32 v[3];
    s32 i;
    s32 j;
    D_80080040(f->dir, at, eye);
    D_8007FFD0(f->dir);
    D_80080190(f->dir, far);
    D_8007FEE0(h, up, f->dir);
    D_8007FFD0(h);
    fov /= 360.0f;
    fov *= 3.1415927f;
    D_80080190(h, far * D_8009CE20(fov) * aspect);
    D_8007FF70(v, up);
    D_80080190(v, far * D_8009CE20(fov));
    D_800800C0(f->corner[0], f->dir, h);
    D_800801D0(f->corner[0], v);
    D_80080040(f->corner[1], f->dir, h);
    D_800801D0(f->corner[1], v);
    D_80080040(f->corner[2], f->dir, h);
    D_80080150(f->corner[2], v);
    D_800800C0(f->corner[3], f->dir, h);
    D_80080150(f->corner[3], v);
    D_8007FFD0(D_8007FEE0(f->plane[0], f->corner[0], f->corner[1]));
    D_8007FFD0(D_8007FEE0(f->plane[1], f->corner[1], f->corner[2]));
    D_8007FFD0(D_8007FEE0(f->plane[2], f->corner[2], f->corner[3]));
    D_8007FFD0(D_8007FEE0(f->plane[3], f->corner[3], f->corner[0]));
    D_8007FE50(f->eye, eye);
    D_800801D0(f->corner[0], f->eye);
    D_800801D0(f->corner[1], f->eye);
    D_800801D0(f->corner[2], f->eye);
    D_800801D0(f->corner[3], f->eye);
    D_800801D0(f->dir, f->eye);
    for (i = 0; i < 3; i++) {
        f->min[i] = f->max[i] = eye[i];
    }
    for (j = 0; j < 4; j++) {
        for (i = 0; i < 3; i++) {
            if (f->min[i] > f->corner[j][i]) {
                f->min[i] = f->corner[j][i];
            }
            if (f->max[i] < f->corner[j][i]) {
                f->max[i] = f->corner[j][i];
            }
        }
    }
}

static inline f32 AbsF63(f32 v) {
    return v < 0.0f ? -v : v;
}

void func_000f6b10(void *camera, f32 *point, f32 *x, f32 *y) {
    f32 *c = camera;
    f32 *p = point;
    f32 perp[3];
    f32 up[3];
    f32 right[3];
    f32 fwd[3];
    f32 rel[3];
    f32 proj[3];
    f32 t;
    rel[0] = p[0] - c[5];
    rel[1] = p[1] - c[6];
    rel[2] = p[2] - c[7];
    fwd[0] = c[8] - c[5];
    fwd[1] = c[9] - c[6];
    fwd[2] = c[10] - c[7];
    D_8007FFD0(fwd);
    D_8007FEE0(right, c + 11, fwd);
    D_8007FEE0(up, fwd, right);
    D_8007FFD0(up);
    D_8007FFD0(right);
    D_80080080(proj, fwd, fwd[0] * rel[0] + fwd[1] * rel[1] + fwd[2] * rel[2]);
    perp[0] = rel[0] - proj[0];
    perp[1] = rel[1] - proj[1];
    perp[2] = rel[2] - proj[2];
    t = sinf(c[0] / 2.0f / 360.0f * 6.2831855f) / func_00020bf0(c[0] / 2.0f / 360.0f * 6.2831855f) *
        (fwd[0] * rel[0] + fwd[1] * rel[1] + fwd[2] * rel[2]);
    t = AbsF63(t);
    *x = 160.0f - (perp[0] * right[0] + perp[1] * right[1] + perp[2] * right[2]) * 120.0f / t;
    *y = 120.0f - (perp[0] * up[0] + perp[1] * up[1] + perp[2] * up[2]) * 120.0f / t;
}

void func_000f6dc4(s32 i, void *camera, f32 *point, s32 *x, s32 *y) {
    f32 sx;
    f32 sy;
    func_000f6b10(camera, point, &sx, &sy);
    *x = sx / 320.0f * (g_state_slot_records[i].x2 - g_state_slot_records[i].x + 1);
    *y = sy / 240.0f * (g_state_slot_records[i].y2 - g_state_slot_records[i].y + 1);
}

void func_000f6ebc(s32 i, void *camera, f32 *point, f32 *x, f32 *y) {
    f32 sx;
    f32 sy;
    func_000f6b10(camera, point, &sx, &sy);
    *x = sx / 320.0f * (g_state_slot_records[i].x2 - g_state_slot_records[i].x + 1);
    *y = sy / 240.0f * (g_state_slot_records[i].y2 - g_state_slot_records[i].y + 1);
}

static void func_000f6fa8(s32 cam, s32 m, s32 pt, f32 *x, f32 *y) {
    f32 *c = (f32 *)cam;
    f32 *p = (f32 *)pt;
    f32 perp[3];
    f32 up[3];
    f32 right[3];
    f32 fwd[3];
    f32 rel[3];
    f32 proj[3];
    f32 w[3];
    f32 t;
    mtx_apply_vec3((f32 (*)[4])m, p[0], p[1], p[2], &w[0], &w[1], &w[2]);
    rel[0] = w[0] - c[5];
    rel[1] = w[1] - c[6];
    rel[2] = w[2] - c[7];
    fwd[0] = c[8] - c[5];
    fwd[1] = c[9] - c[6];
    fwd[2] = c[10] - c[7];
    D_8007FFD0(fwd);
    D_8007FEE0(right, c + 11, fwd);
    D_8007FEE0(up, fwd, right);
    D_8007FFD0(up);
    D_8007FFD0(right);
    D_80080080(proj, fwd, fwd[0] * rel[0] + fwd[1] * rel[1] + fwd[2] * rel[2]);
    perp[0] = rel[0] - proj[0];
    perp[1] = rel[1] - proj[1];
    perp[2] = rel[2] - proj[2];
    t = sinf(c[0] / 2.0f / 360.0f * 6.2831855f) / func_00020bf0(c[0] / 2.0f / 360.0f * 6.2831855f) *
        (fwd[0] * rel[0] + fwd[1] * rel[1] + fwd[2] * rel[2]);
    t = AbsF63(t);
    *x = 160.0f - (perp[0] * right[0] + perp[1] * right[1] + perp[2] * right[2]) * 120.0f / t;
    *y = 120.0f - (perp[0] * up[0] + perp[1] * up[1] + perp[2] * up[2]) * 120.0f / t;
}

void func_000f728c(s32 i, s32 a, s32 b, s32 c, s32 *x, s32 *y) {
    f32 sx;
    f32 sy;
    func_000f6fa8(a, b, c, &sx, &sy);
    *x = sx / 320.0f * (g_state_slot_records[i].x2 - g_state_slot_records[i].x + 1);
    *y = sy / 240.0f * (g_state_slot_records[i].y2 - g_state_slot_records[i].y + 1);
}

void func_000f738c(s32 i, s32 a, s32 b, s32 c, f32 *x, f32 *y) {
    f32 sx;
    f32 sy;
    func_000f6fa8(a, b, c, &sx, &sy);
    *x = sx / 320.0f * (g_state_slot_records[i].x2 - g_state_slot_records[i].x + 1);
    *y = sy / 240.0f * (g_state_slot_records[i].y2 - g_state_slot_records[i].y + 1);
}

inline void func_000f7480(CamF63 *c, f32 x, f32 y, f32 w, f32 h, f32 *dir) {
    f32 fwd[3];
    f32 up[3];
    f32 right[3];
    D_80080040(fwd, c->at, c->eye);
    D_8007FFD0(fwd);
    D_8007FEE0(right, fwd, c->up);
    D_8007FFD0(right);
    D_8007FEE0(up, fwd, right);
    D_8007FFD0(up);
    D_80080190(fwd, 1.0f / D_8009CE20(c->fov * 0.5f / 360.0f * 6.2831855f));
    D_80080190(up, 2.0f * (y / h - 0.5f));
    D_80080190(right, 2.0f * ((x / w - 0.5f) * w / h));
    D_800801D0(fwd, up);
    D_800800C0(dir, fwd, right);
    D_8007FFD0(dir);
}

int func_000f7604(int map, void *view, float x, float y, float *point)
{
    float dir[3], start[3], end[3];
    HeightGrid *grid = D_800E8328[map].grids[D_800E8354[map][0]];
    float sizeX = grid->maxX - grid->minX;
    float sizeY = grid->maxY - grid->minY;
    float sizeZ = grid->maxZ - grid->minZ;
    float length;
    func_000f7480(view, x, y, 320.0f, 240.0f, dir);
    if (dir[0] == 0.0f && dir[2] == 0.0f) {
        float vertical;
        if (dir[1] == 0.0f) return 0;
        if (point[0] < grid->minX || point[0] > grid->maxX ||
            point[2] < grid->minZ || point[2] > grid->maxZ) return 0;
        point[0] = ((CamF63 *)view)->eye[0];
        point[2] = ((CamF63 *)view)->eye[2];
        point[1] = func_000F315C(map, point[0], point[2]);
        vertical = dir[1];
        if ((vertical < 0.0f && point[1] < ((CamF63 *)view)->eye[1]) || (vertical > 0.0f && point[1] > ((CamF63 *)view)->eye[1])) return 1;
        return 0;
    }
    length = hypotf(dir[0], dir[2]);
    D_80080190(dir, __builtin_sqrtf(sizeX * sizeX + sizeZ * sizeZ) / length);
    start[0] = ((((CamF63 *)view)->eye[0] - grid->minX) / sizeX) * (grid->width - 1);
    start[1] = ((((CamF63 *)view)->eye[1] - grid->minY) / sizeY) * 65279.0f;
    start[2] = ((((CamF63 *)view)->eye[2] - grid->minZ) / sizeZ) * (grid->depth - 1);
    end[0] = ((((CamF63 *)view)->eye[0] + dir[0] - grid->minX) / sizeX) * (grid->width - 1);
    end[1] = ((((CamF63 *)view)->eye[1] + dir[1] - grid->minY) / sizeY) * 65279.0f;
    end[2] = ((((CamF63 *)view)->eye[2] + dir[2] - grid->minZ) / sizeZ) * (grid->depth - 1);
    func_000F3E90(map, grid->width - 1);
    if (!func_000F3EB0(start[0], start[1], start[2], end[0], end[1], end[2], point)) {
        func_000f7b70(view, x, y, point);
        return 0;
    }
    point[0] = (point[0] / (grid->width - 1)) * sizeX + grid->minX;
    point[1] = (point[1] / 65279.0f) * sizeY + grid->minY;
    point[2] = (point[2] / (grid->depth - 1)) * sizeZ + grid->minZ;
    return 1;
}

s32 func_000f7b70(CamF63 *c, f32 x, f32 y, f32 *out) {
    f32 dir[3];
    f32 t;
    if (c->eye[1] == 0.0f) {
        D_8007FE50(out, c->eye);
        return 1;
    }
    func_000f7480(c, x, y, 320.0f, 240.0f, dir);
    if (!(c->eye[1] * dir[1] >= 0.0f)) {
        t = -c->eye[1] / dir[1];
        D_80080020(out, c->eye[0] + t * dir[0], 0.0f, c->eye[2] + t * dir[2]);
        return 1;
    }
    return 0;
}
