#include "game/dispatch_edges.h"
#include "game/boot_memory_copy.h"
#include "game/cutscene_scene.h"
#include "game/resource_dispatcher.h"
#include "common/types.h"
#include "game/launch_config.h"

typedef float FloatMatrix[4][4];

typedef struct {
    u32 matrix[16];
    void *history[3];
    u8 fields4C[0x798 - 0x4C];
    FloatMatrix target, start;
    float scale_x, scale_y;
    u8 opacity[3], field823;
    s32 next, elapsed, duration, end;
    u8 fields834[6], steps, reversed, mode, alpha;
} MatrixTransition;

typedef float f32;

typedef struct {
    u8 pad[0x40];
    s32 x40;
    s32 x44;
    s32 x48;
    s32 x4C;
    s32 x50;
    f32 scale;
} Obj2AE;

typedef struct {
    u8 fields00[0x828];
    s32 elapsed;
    s32 field82C;
    s32 duration;
    u8 fields834[8];
    u8 mode;
} DispatchTransition;

typedef struct { u8 fields00[0x54]; float scale; } ScaledRecord;

typedef struct {
    u8 prefix[0x40];
    float x, y;
} DispatchPosition;

typedef struct { s32 value[4]; } DispatchFlags;

/* Linear camera motion: per-tick step in X and Y, the tick count, and the
   ticks elapsed so far. Allocated once and cached at +0x1A4C of the
   Director scene block. */
typedef struct {
    f32 stepX;
    f32 stepY;
    s32 duration;
    s32 elapsed;
} CameraMotion;

typedef struct {
    f32 dx;
    f32 dy;
    s32 n;
    s32 i;
} Move2AE;

typedef struct {
    u8 tag, field1, format, size;
    u16 width, height;
} DispatchImage;

typedef struct { s16 words[3]; } LaunchPrefix;

extern const double D_80243CC0;
extern void *D_800E8210;
extern u8 D_8022A997;
extern const double D_80243CC8;
extern const double D_80243CD0;
extern const double D_80243CD8;
extern const double D_80243CE0;
extern u8 *D_800C47F0;
extern u16 D_800E79B0;
extern DispatchFlags D_80243CE8;
extern LaunchPrefix D_80243CF8;
extern s8 D_8018F5A3[];
extern u16 D_8018F1A0;
extern u8 D_801936A7;
extern void *D_801977CC;

void guScaleF(FloatMatrix matrix, float x, float y, float z);
void guMtxF2L(FloatMatrix matrix, void *output);
void *resource_alloc(u32 bytes);
void *resource_free(void *block);
void * func_00001330(unsigned int);
void guTranslate(void *, f32, f32, f32);
void D_8022B414(s32 i);
void D_80230DBC(s32 k);
void *func_000016C4(void *ptr);
void memset_00023780(void *destination, s32 bytes);
s32 func_0029A7C4(u8 slot, s32 kind, s32 sub, s32 mode, s32 x, s32 y,
                         s32 layer, s32 time, s32 flags);
void *cutscene_load_archive_entry(s32 id, s32 entry);
u32 func_00201E38(s32 format, u32 width);
void func_002836B0(s8 value);
void func_00202E44(u8 *output, u16 *palette, u32 format, u32 size,
                          u8 *input, u8 *source_palette, u32 source_format, u32 source_size,
                          u32 width, u32 height);

void func_002B5044(void *arg0, signed char arg1, signed char arg2, signed short arg3, unsigned short arg4);

#define TRANSITION ((MatrixTransition *)g_cutscene_dispatch_state)

static inline void release_history_slot(u8 index)
{
    MatrixTransition *state;

    resource_free(TRANSITION->history[index]);
    state = TRANSITION;
    state->history[index] = 0;
    state->next = 0;
    state->mode = 4;
}

static inline void finish_cleanup(MatrixTransition *state)
{
    if (state->end <= state->elapsed) {
        u8 slot;

        state->duration = 0;
        for (slot = 0; slot < 3; slot++) {
            release_history_slot(slot);
        }
    }
}

static inline void advance_cleanup(MatrixTransition *state)
{
    s32 phase, elapsed;

    phase = state->elapsed;
    elapsed = ++state->elapsed;
    if (elapsed % 5 == 0 && TRANSITION->steps) {
        state->elapsed = phase + 2;
        if (TRANSITION->history[TRANSITION->next % 3]) {
            resource_free(state->history[state->next % 3]);
            TRANSITION->history[TRANSITION->next % 3] = 0;
        }
        TRANSITION->next++;
    }
    finish_cleanup(TRANSITION);
}

static inline void retain_history(MatrixTransition *state, s32 index)
{
    void **entry;
    void *destination;

    if (state->elapsed % 5 != 0 || !state->steps) {
        return;
    }
    entry = &state->history[(u8)index];
    if (*entry == 0) {
        destination = resource_alloc(sizeof(state->matrix));
        TRANSITION->history[(u8)index] = destination;
    }
    destination = TRANSITION->history[(u8)index];
    memcpy_aligned(destination, TRANSITION->matrix, sizeof(state->matrix));
    {
        s32 elapsed;
        MatrixTransition *transition = TRANSITION;

        if (transition->reversed == 0) {
            elapsed = transition->elapsed;
        } else {
            elapsed = transition->duration - transition->elapsed;
        }
        {
            MatrixTransition *current = TRANSITION;
            s32 alpha = current->alpha;

            current->opacity[(u8)index] = alpha + (255 - alpha) * elapsed / current->duration;
        }
    }
    TRANSITION->next++;
}

void func_002B38D0(void)
{
    FloatMatrix target, result, start;
    MatrixTransition *state = TRANSITION;
    s32 elapsed;
    float weight;
    u8 row, column;

    if (state == 0) {
        return;
    }
    elapsed = state->duration;
    if (!elapsed) {
        return;
    }
    if (elapsed == -1) {
        advance_cleanup(state);
        return;
    }
    state->elapsed++;
    if (state->elapsed == state->duration) {
        state->duration = -1;
        state->end = state->elapsed + state->steps * 5;
        if (state->reversed == 0) {
            guScaleF(result, D_80243CC0 / state->scale_x, D_80243CC0 / state->scale_y, 1.0f);
        } else {
            memcpy_aligned(result, state->target, 64);
        }
    } else {
        float duration = state->duration;
        weight = state->elapsed;
        if (!state->reversed) {
            weight = (duration - weight) / duration;
        } else {
            weight /= duration;
        }
        memcpy_aligned(target, TRANSITION->target, 64);
        memcpy_aligned(start, TRANSITION->start, 64);
        for (row = 0; row < 4; row++) {
            for (column = 0; column < 4; column++) {
                result[row][column] = (target[row][column] - start[row][column]) * weight;
                result[row][column] += start[row][column];
            }
        }
    }
    {
        MatrixTransition *current = TRANSITION;
        s32 slot;
        s32 cycle = current->next;
        u32 remainder = cycle % 3;

        slot = (s32)remainder;
        guMtxF2L(result, TRANSITION);
        retain_history(TRANSITION, slot);
    }
}

void func_002B3D30(void) {
    u8 *b = func_00001330(0x25808);
    (*(u8 * *)((u8 *)(g_cutscene_dispatch_state) + (0x54))) = b;
    func_002B5044((*(u8 * *)((u8 *)(g_cutscene_dispatch_state) + (0x54))), 0, 2, 0x140, 0xF0);
    memcpy_aligned(b + 8, D_800E8210, 0x25800);
}

void func_002B3D9C(void) {
    u8 i;
    Obj2AE *o = (Obj2AE *)g_cutscene_scene_manager->field_1C54;
    for (i = 0; i < 20; i++) {
        u8 *rec = (u8 *)g_cutscene_dispatch_state;
        CutsceneSceneManager *sc = g_cutscene_scene_manager;
        (*(void **)((u8 *)(rec + i * 4) + (0x58))) = sc->field_1C04[i];
        memcpy_aligned(rec + (i * 88 + 0xB8), (&sc->field_1C54)[i], 0x58);
    }
    g_cutscene_scene_manager->field_1C04[0] = (*(void **)((u8 *)(g_cutscene_dispatch_state) + (0x54)));
    o->x40 = 0;
    o->x44 = 0;
    o->x48 = 0;
    o->x4C = 0;
    o->x50 = 0;
    o->scale = 1.0f;
    g_cutscene_scene_manager->field_1C04[1] = g_cutscene_scene_manager->field_1C04[((u8 *)g_cutscene_dispatch_state)[0x838]];
    memcpy_aligned(g_cutscene_scene_manager->field_1C58, (&g_cutscene_scene_manager->field_1C54)[((u8 *)g_cutscene_dispatch_state)[0x838]], 0x58);
    {
        CutsceneSceneManager *sc = g_cutscene_scene_manager;
        for (i = 2; i < 20; i++) {
            o = (Obj2AE *)(&sc->field_1C54)[i];
            sc->field_1C04[i] = 0;
            o->x40 = 0;
            o->x44 = 0;
            o->x48 = 0;
            o->x4C = 0;
            o->x50 = 0;
            o->scale = 1.0f;
        }
    }
    ((u8 *)g_cutscene_scene_manager->field_1A44)[0x15] = 0;
    D_80230DBC(-1);
    D_8022B414(-1);
}

void func_002B3F08(void) {
    u8 i;
    g_cutscene_scene_manager->field_1C04[1] = (*(void **)((u8 *)(g_cutscene_dispatch_state) + (0x4C)));
    for (i = 0; i < 20; i++) {
        CutsceneSceneManager *d = g_cutscene_scene_manager;
        d->field_1C04[i] = ((void **)((u8 *)g_cutscene_dispatch_state + 0x58))[i];
        memcpy_aligned((&d->field_1C54)[i], (u8 *)g_cutscene_dispatch_state + 0xB8 + i * 0x58, 0x58);
    }
    if (g_cutscene_scene_manager->field_1A44 != ((void *)0)) {
        ((u8 *)g_cutscene_scene_manager->field_1A44)[0x15] = D_8022A997 - 2;
    }
    func_000016C4((*(void * *)((u8 *)(g_cutscene_dispatch_state) + (0x54))));
    (*(void * *)((u8 *)(g_cutscene_dispatch_state) + (0x54))) = ((void *)0);
}

void func_002B3FE4(void)
{
    DispatchTransition *transition = (DispatchTransition *)g_cutscene_dispatch_state;
    if (transition->mode == 1) {
        s32 elapsed = transition->elapsed;
        s32 duration = transition->duration;
        float scale = D_80243CD0 - (elapsed * D_80243CC8 / duration);
        if (elapsed == duration) transition->mode += 2;
        ((ScaledRecord *)g_cutscene_scene_manager->field_1C58)->scale = scale;
        ((DispatchTransition *)g_cutscene_dispatch_state)->elapsed++;
    }
    transition = (DispatchTransition *)g_cutscene_dispatch_state;
    if (transition->mode == 2) {
        s32 elapsed = transition->elapsed;
        s32 duration = transition->duration;
        float scale = (elapsed * D_80243CD8 / duration) + D_80243CE0;
        if (elapsed == duration) transition->mode += 2;
        ((ScaledRecord *)g_cutscene_scene_manager->field_1C58)->scale = scale;
        ((DispatchTransition *)g_cutscene_dispatch_state)->elapsed++;
    }
}

#define POSITION ((DispatchPosition *)g_cutscene_scene_manager->field_1C58)

void func_002B4104(void)
{
    u8 *state = (u8 *)g_cutscene_dispatch_state;
    DispatchPosition *position = POSITION;
    u8 *controller = D_800C47F0;
    float dx, dy;
    u8 blocked = 0;
    s16 extent;
    dx = dy = 0.0f;
    if (state[0x83F] == 1) {
        state[0x83E] = 0xFF;
        state = (u8 *)g_cutscene_dispatch_state;
        extent = *(s16 *)(state + 0x834);
        if (extent > 280) {
            if (position->x > (extent - 280) / 2) {
                blocked = 1;
                state[0x83E] &= 0xD6;
            } else if (position->x < (-extent + 280) / 2) {
                blocked = 2;
                state[0x83E] &= 0x6B;
            }
        } else {
            blocked = 3;
            state[0x83E] &= 0x42;
        }
        state = (u8 *)g_cutscene_dispatch_state;
        extent = *(s16 *)(state + 0x836);
        if (extent > 190) {
            if (position->y > (extent - 190) / 2) {
                blocked |= 4;
                state[0x83E] &= 0xF8;
            } else if (position->y < (-extent + 190) / 2) {
                blocked |= 8;
                state[0x83E] &= 0x1F;
            }
        } else {
            blocked |= 12;
            state[0x83E] &= 0x18;
        }
        if (controller) {
            if ((u8)(controller[2] + 4) >= 9) dx = (s8)controller[2] / 16.0f;
            if ((u8)(controller[3] + 4) >= 9) dy = (s8)controller[3] / 16.0f;
            if (((((u8)blocked >> 0) & 1) == 0) & (dx > 0.0f)) POSITION->x += (s16)dx;
            if (((((u8)blocked >> 1) & 1) == 0) & (dx < 0.0f)) POSITION->x += (s16)dx;
            if (((((u8)blocked >> 2) & 1) == 0) & (dy > 0.0f)) POSITION->y += (s16)dy;
            if (((((u8)blocked >> 3) & 1) == 0) & (dy < 0.0f)) POSITION->y += (s16)dy;
        }
        if ((D_800E79B0 & 0x800) && !(blocked & 4)) POSITION->y += 2.0f;
        if ((D_800E79B0 & 0x400) && !(blocked & 8)) POSITION->y -= 2.0f;
        if ((D_800E79B0 & 0x100) && !(blocked & 1)) POSITION->x += 2.0f;
        if ((D_800E79B0 & 0x200) && !(blocked & 2)) POSITION->x -= 2.0f;
        if ((D_800E79B0 & 8) && ((u8 *)g_cutscene_dispatch_state)[0x83C] == 3) {
            ((u8 *)g_cutscene_dispatch_state)[0x83C] = 2;
            *(s32 *)((u8 *)g_cutscene_dispatch_state + 0x828) = 0;
            *(s32 *)((u8 *)g_cutscene_dispatch_state + 0x830) = 30;
        }
        if ((D_800E79B0 & 4) && ((u8 *)g_cutscene_dispatch_state)[0x83C] == 4) {
            ((u8 *)g_cutscene_dispatch_state)[0x83C] = 1;
            *(s32 *)((u8 *)g_cutscene_dispatch_state + 0x828) = 0;
            *(s32 *)((u8 *)g_cutscene_dispatch_state + 0x830) = 30;
        }
        func_002B3FE4();
    }
}

void func_002B461C(void) {
    u8 tmp[0x58];
    void *save;
    u8 i;
    for (i = 0; i < 28; i++) {
        u8 *o = (u8 *)g_cutscene_scene_manager->actors[i];
        if (o != ((void *)0) && o[0x13E] >= ((u8 *)g_cutscene_dispatch_state)[0x838]) {
            o[0x13E]--;
        }
    }
    for (i = 0; i < 30; i++) {
        u8 *o = (u8 *)g_cutscene_scene_manager->edge_records[i];
        if (o != ((void *)0) && ((u8 *)g_cutscene_dispatch_state)[0x838] < o[0x4A]) {
            o[0x4A]--;
        }
    }
    save = g_cutscene_scene_manager->field_1C04[((u8 *)g_cutscene_dispatch_state)[0x838]];
    memcpy_aligned(tmp, (&g_cutscene_scene_manager->field_1C54)[((u8 *)g_cutscene_dispatch_state)[0x838]], 0x58);
    for (i = ((u8 *)g_cutscene_dispatch_state)[0x838]; i < D_8022A997 - 1; i++) {
        g_cutscene_scene_manager->field_1C04[i] = g_cutscene_scene_manager->field_1C04[i + 1];
        memcpy_aligned((&g_cutscene_scene_manager->field_1C54)[i], (&g_cutscene_scene_manager->field_1C54)[i + 1], 0x58);
    }
    g_cutscene_scene_manager->field_1C04[D_8022A997 - 1] = save;
    memcpy_aligned((&g_cutscene_scene_manager->field_1C54)[D_8022A997 - 1], tmp, 0x58);
    ((u8 *)g_cutscene_dispatch_state)[0x839] = ((u8 *)g_cutscene_dispatch_state)[0x838];
    ((u8 *)g_cutscene_dispatch_state)[0x838] = D_8022A997 - 1;
}

void func_002B47D0(void) {
    u8 tmp[0x58];
    void *save;
    u8 i;
    ((u8 *)g_cutscene_dispatch_state)[0x838] = ((u8 *)g_cutscene_dispatch_state)[0x839];
    save = g_cutscene_scene_manager->field_1C04[D_8022A997 - 1];
    memcpy_aligned(tmp, (&g_cutscene_scene_manager->field_1C54)[D_8022A997 - 1], 0x58);
    for (i = D_8022A997 - 2; i >= ((u8 *)g_cutscene_dispatch_state)[0x838]; i--) {
        g_cutscene_scene_manager->field_1C04[i + 1] = g_cutscene_scene_manager->field_1C04[i];
        memcpy_aligned((&g_cutscene_scene_manager->field_1C54)[i + 1], (&g_cutscene_scene_manager->field_1C54)[i], 0x58);
    }
    memcpy_aligned((&g_cutscene_scene_manager->field_1C54)[((u8 *)g_cutscene_dispatch_state)[0x838]], tmp, 0x58);
    g_cutscene_scene_manager->field_1C04[((u8 *)g_cutscene_dispatch_state)[0x838]] = save;
}

void func_002B48DC(s16 *pixels, s16 width, s16 height)
{
    s16 *edge;
    s32 row;

    edge = pixels;
    memset_00023780(edge, height * 2);
    edge = pixels + (height - 1) * width;
    memset_00023780(edge, height * 2);

    edge = pixels;
    for (row = 0; row < height; row++) {
        *edge = 0;
        edge += width - 1;
        *edge++ = 0;
    }
}

void cutscene_edges_init(s32 kind)
{
    s32 index;
    s32 slot;
    s32 layer;
    DispatchEdges *state = g_cutscene_dispatch_state;
    if (state->active == 1) return;
    index = 0;
    layer = 2;
    slot = 29;
    while (index < 4) {
        s32 x, y;
        x = y = 0;
        if (index == 1) goto left;
        if (index < 2) {
            if (index == 0) goto top;
        } else {
            if (index == layer) goto right;
            if (index == 3) goto bottom;
        }
        goto positioned;
    top:
        if (g_cutscene_dispatch_state->height >= 191) {
            x = 0;
            y = -84;
        }
        goto positioned;
    left:
        if (g_cutscene_dispatch_state->width >= 281) {
            y = 0;
            x = -124;
        }
        goto positioned;
    right:
        if (g_cutscene_dispatch_state->width >= 281) {
            y = 0;
            x = 124;
        }
        goto positioned;
    bottom:
        if (g_cutscene_dispatch_state->height >= 191) {
            x = 0;
            y = 84;
        }
    positioned:
        if ((x != 0) | (y != 0)) {
            func_0029A7C4(slot, kind, 700, index, x, y, layer, 100, 0);
        }
        g_cutscene_dispatch_state->entries[index++] = (DispatchEdgePosition *)g_cutscene_scene_manager->edge_records[slot--];
    }
    g_cutscene_dispatch_state->active = 1;
    D_8022A997++;
    if (g_cutscene_dispatch_state->width < 281) g_cutscene_dispatch_state->mask &= 0x42;
    if (g_cutscene_dispatch_state->height < 191) g_cutscene_dispatch_state->mask &= 0x18;
}

void func_002B4B88(void) {
    s32 i;
    D_8022A997--;
    (*(u8 *)((u8 *)(g_cutscene_dispatch_state) + (0x83F))) = 0;
    for (i = 0; i < 4; i++) {
        g_cutscene_scene_manager->edge_records[29 - i] = ((void **)((u8 *)g_cutscene_dispatch_state + 0xA8))[i];
        D_8022B414(29 - i);
    }
}

void cutscene_edges_update(void)
{
    DispatchFlags enabled = D_80243CE8;
    DispatchEdgePosition *previous = 0;
    s32 index;
    s32 slot;
    if (g_cutscene_dispatch_state) {
        s32 mask = g_cutscene_dispatch_state->mask;
        if (g_cutscene_dispatch_state->active != 1) return;
        if (mask & 2) enabled.value[0] = 0;
        if (mask & 16) enabled.value[1] = 0;
        if (mask & 8) enabled.value[2] = 0;
        if (mask & 64) enabled.value[3] = 0;
        {
            CutsceneSceneManager *initial_scene;
            index = 0;
            initial_scene = g_cutscene_scene_manager;
            mask = 29;
            for (; index < 4; index++) {
                DispatchEdgePosition *record = (DispatchEdgePosition *)initial_scene->edge_records[mask - index];
                if (record) previous = record;
            }
        }
        {
            CutsceneSceneManager *scene;
            u8 *state;
            s32 *flag;
            index = 0;
            scene = g_cutscene_scene_manager;
            slot = 29;
            state = (u8 *)g_cutscene_dispatch_state;
            flag = enabled.value;
        next_slot:
            if (*flag == 0) {
                if (scene->edge_records[slot] == 0) {
                    scene->edge_records[slot] = *(DispatchEdgePosition **)(state + 0xA8);
                    if (previous) {
                        ((DispatchEdgePosition *)scene->edge_records[slot])->x = previous->x;
                        ((DispatchEdgePosition *)scene->edge_records[slot])->y = previous->y;
                    }
                }
            } else if (scene->edge_records[slot]) {
                scene->edge_records[slot] = 0;
            }
            slot--;
            state += 4;
            index++;
            flag++;
            if (index < 4) goto next_slot;
        }
    }
}

/*
 * Director camera pan setup. Starts from the explicit start point, or from the
 * current camera position (+0x40/+0x44 of the camera record at +0x1C58) when
 * both start coordinates are -1. Components that move by one unit or less are
 * held at zero. The trailing phase update mirrors the playback block's
 * pan/return states; its exact meaning is a structural observation.
 */
void func_002B4D58(s32 startX, s32 startY, s32 unused, s32 targetX, s32 targetY, s32 reverse, s32 duration)
{
    CameraMotion *motion;
    u8 *camera;
    f32 x;
    f32 y;
    u8 phase;

    motion = (CameraMotion *)g_cutscene_scene_manager->field_1A4C;
    if (motion == 0) {
        motion = resource_alloc(0x10);
        g_cutscene_scene_manager->field_1A4C = motion;
    }

    if ((startX == -1) & (startY == -1)) {
        camera = (u8 *)g_cutscene_scene_manager->field_1C58;
        x = *(f32 *)(camera + 0x40);
        y = *(f32 *)(camera + 0x44);
    } else {
        x = (f32)startX;
        y = (f32)startY;
    }

    /* The start point is reused as the delta; this variable reuse is what
       keeps the retail float register assignment. */
    x = -x + (f32)targetX;
    y = -y + (f32)targetY;

    if ((x > 1.0f) | (x < -1.0f)) {
        motion->stepX = x / (f32)duration;
    } else {
        motion->stepX = 0.0f;
    }
    if ((y > 1.0f) | (y < -1.0f)) {
        motion->stepY = y / (f32)duration;
    } else {
        motion->stepY = 0.0f;
    }
    motion->elapsed = 0;
    motion->duration = duration;

    if (reverse == 0) {
        phase = *(u8 *)((u8 *)g_cutscene_dispatch_state + 0x83C);
        if (phase == 3) {
            *(u8 *)((u8 *)g_cutscene_dispatch_state + 0x83C) = 2;
            *(s32 *)((u8 *)g_cutscene_dispatch_state + 0x828) = 0;
            *(s32 *)((u8 *)g_cutscene_dispatch_state + 0x830) = duration;
        } else if (phase == 1) {
            *(u8 *)((u8 *)g_cutscene_dispatch_state + 0x83C) = 2;
            *(s32 *)((u8 *)g_cutscene_dispatch_state + 0x828) = *(s32 *)((u8 *)g_cutscene_dispatch_state + 0x830) - *(s32 *)((u8 *)g_cutscene_dispatch_state + 0x828);
        }
    } else {
        phase = *(u8 *)((u8 *)g_cutscene_dispatch_state + 0x83C);
        if (phase == 4) {
            *(u8 *)((u8 *)g_cutscene_dispatch_state + 0x83C) = 1;
            *(s32 *)((u8 *)g_cutscene_dispatch_state + 0x828) = 0;
            *(s32 *)((u8 *)g_cutscene_dispatch_state + 0x830) = duration;
        } else if (phase == 2) {
            *(u8 *)((u8 *)g_cutscene_dispatch_state + 0x83C) = 1;
            *(s32 *)((u8 *)g_cutscene_dispatch_state + 0x828) = *(s32 *)((u8 *)g_cutscene_dispatch_state + 0x830) - *(s32 *)((u8 *)g_cutscene_dispatch_state + 0x828);
        }
    }
}

int func_002B4FA0(void) {
    return (*(int *)((signed char *)(*(void **)0x8022A974) + (0x1A4C))) != 0;
}

void func_002B4FB4(void) {
    Move2AE *m;
    u8 *o;
    if (g_cutscene_scene_manager->field_1A4C != ((void *)0)) {
        func_002B3FE4();
        m = (Move2AE *)g_cutscene_scene_manager->field_1A4C;
        if (m->i == m->n) {
            func_000016C4(m);
            g_cutscene_scene_manager->field_1A4C = ((void *)0);
        } else {
            m->i++;
            (*(f32 *)((u8 *)(g_cutscene_scene_manager->field_1C58) + (0x40))) += m->dx;
            (*(f32 *)((u8 *)(g_cutscene_scene_manager->field_1C58) + (0x44))) += m->dy;
        }
    }
}

void func_002B5044(void *arg0, signed char arg1, signed char arg2, signed short arg3, unsigned short arg4) {
    (*(signed char *)((signed char *)(arg0) + (0))) = 0x36;
    (*(signed char *)((signed char *)(arg0) + (1))) = 0x34;
    (*(signed char *)((signed char *)(arg0) + (2))) = arg1;
    (*(signed char *)((signed char *)(arg0) + (3))) = arg2;
    (*(signed short *)((signed char *)(arg0) + (4))) = arg3;
    (*(unsigned short *)((signed char *)(arg0) + (6))) = arg4;
}

void func_002B506C(void)
{
    union {
        Func0004ED60Launch launch;
        LaunchPrefix prefix;
        u8 frame[16];
    } state;
    DispatchImage *original, *copy;
    s16 entry;
    s16 field_value;
    s32 value;
    u16 width, height;
    u8 *input;
    state.prefix = D_80243CF8;
    func_0004ed60(D_8018F1A0 & 0x3FFF, &state.launch);
    field_value = state.launch.field_4;
    value = field_value;
    entry = value;
    if (entry < 0) entry = D_801936A7;
    original = cutscene_load_archive_entry(0x018BD022, D_8018F5A3[entry * 9] - 4);
    copy = resource_alloc((s16)func_00201E38(2, original->width) * (s16)original->height + 8);
    memcpy_aligned(copy, original, 8);
    copy->size = 2;
    copy->format = 0;
    input = (u8 *)(original + 1);
    func_00202E44((u8 *)(copy + 1), 0, 0, 2, input,
                  input + func_00201E38(original->size, original->width) * original->height,
                  original->format, original->size, original->width, original->height);
    resource_free(original);
    field_value = copy->width;
    width = field_value;
    height = copy->height;
    g_cutscene_dispatch_state = resource_alloc(0x848);
    memset_00023780(g_cutscene_dispatch_state, 0x848);
    *(float *)((u8 *)g_cutscene_dispatch_state + 0x818) = 1.0f;
    *(float *)((u8 *)g_cutscene_dispatch_state + 0x81C) = 1.0f;
    *(u16 *)((u8 *)g_cutscene_dispatch_state + 0x834) = width;
    *(u16 *)((u8 *)g_cutscene_dispatch_state + 0x836) = height;
    *(DispatchImage **)((u8 *)g_cutscene_dispatch_state + 0x4C) = copy;
    copy->tag = '7';
    func_002836B0(0);
    resource_free(D_801977CC);
}
