#include "common/bcopy.h"
#include "game/army_org.h"
#include "game/army_org_window.h"
#include "game/army_org_window_calls.h"


typedef struct {
    u8 order[16];
    s32 indices[10];
} WindowSort;

extern void *resource_free(void *pointer);

static void func_000b92ac(s16 index);
static void func_000b9768(ArmyOrgWindowVertex *v, s16 x0, s16 y0, s16 x1, s16 y1);

void func_000B8DE0(void)
{
    s32 index;
    for (index = 0; index < 10; index++) {
        ARMY_ORG_WINDOWS->windows[index].flags = 0;
    }
    ARMY_ORG_WINDOWS->count = 0;
}

s32 func_000b8e18(s32 id)
{
    s32 index;
    for (index = 0; index < 10; index++) {
        ArmyOrgWindow *window = &ARMY_ORG_WINDOWS->windows[index];
        if ((window->flags & 1) && window->id == (u16)id) {
            return (s16)index;
        }
    }
    return -1;
}

u8 *func_000b8e70(s32 id)
{
    s32 index;
    for (index = 0; index < 10; index++) {
        ArmyOrgWindow *window = &ARMY_ORG_WINDOWS->windows[index];
        if ((window->flags & 1) && window->id == (u16)id) {
            return (u8 *)window;
        }
    }
    return 0;
}

u8 *func_000b8ec4(void)
{
    s32 index;
    ArmyOrgWindow *active = 0;
    for (index = 9; index >= 0; index--) {
        ArmyOrgWindow *window = &ARMY_ORG_WINDOWS->windows[index];
        if (window->flags) {
            active = window;
            break;
        }
    }
    return (u8 *)active;
}

void func_000b8f00(u8 *slot)
{
    ArmyOrgWindowList *windows;
    u16 id = ((ArmyOrgWindow *)slot)->id;
    if ((id == 0x100) | (id == 5)) {
        resource_free(((ArmyOrgWindow *)slot)->data);
    }
    ((ArmyOrgWindow *)slot)->flags = 0;
    windows = ARMY_ORG_WINDOWS;
    ((ArmyOrgWindow *)slot)->pending = 0;
    ((ArmyOrgWindow *)slot)->callback = 0;
    windows->count--;
}

static inline s32 find_unused_window(void)
{
    s32 index;
    for (index = 0; index < 10; index++) {
        ArmyOrgWindow *window = &ARMY_ORG_WINDOWS->windows[index];
        if (!window->flags) {
            return index;
        }
    }
    return -1;
}

void func_000b8f6c(const void *source)
{
    s16 index = find_unused_window();
    if (index >= 0) {
        memcpy(source, &ARMY_ORG_WINDOWS->windows[index], sizeof(ArmyOrgWindow));
        ARMY_ORG_WINDOWS->windows[index].id = 1;
        func_000b92ac(index);
    }
}

void func_000b9014(u8 *slot, s32 left, s32 top, s32 right, volatile s32 bottom)
{
    ArmyOrgWindow *window = (ArmyOrgWindow *)slot;
    window->start[0] = (s16)left;
    window->start[1] = (s16)top;
    window->start[2] = (s16)right;
    window->start[3] = (s16)bottom;
}

void func_000b904c(u8 *slot, s16 left, s16 top, s16 right, s16 bottom,
                   s16 end_left, s16 end_top, s16 end_right, s16 end_bottom)
{
    ArmyOrgWindow *window = (ArmyOrgWindow *)slot;
    window->current[0] = window->start[0] = left;
    window->current[1] = window->start[1] = top;
    window->current[2] = window->start[2] = right;
    window->current[3] = window->start[3] = bottom;
    window->target[0] = end_left;
    window->target[1] = end_top;
    window->target[2] = end_right;
    window->target[3] = end_bottom;
    window->type = 1;
    window->mode = 0x8000;
}

void func_000b90e4(u8 *slot, ArmyOrgWindowCallback pending, s32 left, s32 top, volatile s32 right, volatile s32 bottom)
{
    ArmyOrgWindow *window = (ArmyOrgWindow *)slot;
    window->pending = pending;
    window->target[0] = (s16)left;
    window->target[1] = (s16)top;
    window->target[2] = (s16)right;
    window->target[3] = (s16)bottom;
    window->type = 3;
    window->mode = 0x8000;
}

void func_000b9134(u8 *slot, ArmyOrgWindowCallback alternate, ArmyOrgWindowCallback pending, s32 left, volatile s32 top, volatile s32 right, volatile s32 bottom)
{
    ArmyOrgWindow *window = (ArmyOrgWindow *)slot;
    window->alternate = alternate;
    window->pending = pending;
    window->target[0] = (s16)left;
    window->target[1] = (s16)top;
    window->target[2] = (s16)right;
    window->target[3] = (s16)bottom;
    window->type = 4;
    window->mode = 0x8000;
}

void func_000b918c(u8 *slot, ArmyOrgWindowCallback callback, ArmyOrgWindowCallback pending, s32 left, volatile s32 top, volatile s32 right, volatile s32 bottom)
{
    ArmyOrgWindow *window = (ArmyOrgWindow *)slot;
    window->callback = callback;
    window->pending = pending;
    window->target[0] = (s16)left;
    window->target[1] = (s16)top;
    window->target[2] = (s16)right;
    window->target[3] = (s16)bottom;
    window->type = 5;
    window->mode = 0x8000;
}

void func_000b91e4(u8 *slot, s32 left, s32 top, s32 right, volatile s32 bottom)
{
    ArmyOrgWindow *window = (ArmyOrgWindow *)slot;
    s32 bottom_word;

    bottom_word = bottom;
    window->pending = window->callback;
    window->target[0] = (s16)left;
    window->target[1] = (s16)top;
    window->target[2] = (s16)right;
    window->target[3] = (s16)bottom_word;
    window->type = 6;
    window->mode = 0x8002;
}

static inline s32 find_window_index(s32 id)
{
    s32 index;
    for (index = 0; index < 10; index++) {
        ArmyOrgWindow *window = &ARMY_ORG_WINDOWS->windows[index];
        if ((window->flags & 1) && window->id == (u16)id) {
            return index;
        }
    }
    return -1;
}

void func_000b9234(s32 id)
{
    s16 index = find_window_index(id);
    if (index >= 0) {
        func_000b92ac(index);
    }
}

static void func_000b92ac(s16 index) {
    ArmyOrgWindow *window = &ARMY_ORG_WINDOWS->windows[index];
    if (window->current[0] == window->start[0] &&
        window->current[1] == window->start[1] &&
        window->current[2] == window->start[2] &&
        window->current[3] == window->start[3]) {
        s32 first_distance;
        s32 second_distance;
        s32 top;
        s32 bottom;
        first_distance = window->current[0] - 160;
        if (first_distance < 0) {
            first_distance = -first_distance;
        }
        second_distance = window->current[2] - 160;
        if (second_distance < 0) {
            second_distance = -second_distance;
        }
        if (second_distance < first_distance) {
            window->target[0] = window->current[0];
            window->target[2] = window->current[0] + 8;
        } else {
            window->target[0] = window->current[2] - 8;
            window->target[2] = window->current[2];
        }
        top = window->current[1];
        bottom = window->current[3];
        first_distance = top - 120;
        if (first_distance < 0) {
            first_distance = -first_distance;
        }
        second_distance = bottom - 120;
        if (second_distance < 0) {
            second_distance = -second_distance;
        }
        if (second_distance < first_distance) {
            window->target[1] = window->current[1];
            window->target[3] = window->current[1] + 8;
        } else {
            window->target[1] = window->current[3] - 8;
            window->target[3] = window->current[3];
        }
    } else {
        window->target[0] = window->start[0];
        window->target[1] = window->start[1];
        window->target[2] = window->start[2];
        window->target[3] = window->start[3];
    }
    window->type = 2;
    window->mode = 0x8000;
}

s32 func_000b93d4(u16 kind, u8 flags, ArmyOrgWindowCallback callback,
                  s16 x, s16 y, s16 w, s16 h, s16 x2, s16 y2, s16 w2, s16 h2)
{
    s32 index = func_000b94b0(kind, flags, callback, x, y, w, h);
    ArmyOrgWindow *window = &ARMY_ORG_WINDOWS->windows[index];
    window->type = 1;
    window->target[0] = x2;
    window->target[1] = y2;
    window->target[2] = w2;
    window->target[3] = h2;
    window->mode = 0x8000;
    return index;
}

static inline void initialize_window(u8 flags, u16 id, ArmyOrgWindowCallback callback,
                                     ArmyOrgWindow *window, u16 order, s16 left, s16 right, s16 top,
                                     s16 bottom)
{
    u8 opaque = 255;
    window->field_F0 = 15;
    window->id = id;
    window->callback = callback;
    window->alternate = 0;
    window->pending = 0;
    window->type = 0;
    window->mode = 0;
    window->alpha = opaque;
    window->alternate_alpha = 0;

    window->current[0] = window->start[0] = left;
    window->current[1] = window->start[1] = top;
    window->current[2] = window->start[2] = right;
    window->current[3] = window->start[3] = bottom;

    window->flags = flags | 1;
    window->vertices[0].flag = window->vertices[0].z = 0;
    window->vertices[0].rgba[3] = window->vertices[0].rgba[2] = window->vertices[0].rgba[1] =
        window->vertices[0].rgba[0] = opaque;
    window->vertices[1].flag = window->vertices[1].z = 0;
    window->vertices[1].rgba[3] = window->vertices[1].rgba[2] = window->vertices[1].rgba[1] =
        window->vertices[1].rgba[0] = opaque;
    window->order = order;
    window->vertices[2].flag = window->vertices[2].z = 0;
    window->vertices[2].rgba[3] = window->vertices[2].rgba[2] = window->vertices[2].rgba[1] =
        window->vertices[2].rgba[0] = opaque;
    window->vertices[3].flag = window->vertices[3].z = 0;
    window->vertices[3].rgba[3] = window->vertices[3].rgba[2] = window->vertices[3].rgba[1] =
        window->vertices[3].rgba[0] = opaque;
    func_000b9768((ArmyOrgWindowVertex *)window, left, top, right, bottom);
}

static inline void append_window(u8 value, WindowSort *entries, s32 count, s32 window_slot)
{
    entries->order[count] = value;
    entries->indices[count] = window_slot;
}

s32 func_000b94b0(u16 id, u8 flags, ArmyOrgWindowCallback callback, s16 left, s16 top, s16 right,
                  s16 bottom)
{
    WindowSort entries;
    s32 index, other;
    s32 count = 0;
    ArmyOrgWindow *scan_window;

    for (index = 0; index < 10; index++) {
        scan_window = &ARMY_ORG_WINDOWS->windows[index];
        if (scan_window->flags & 1) {
            append_window(scan_window->order, &entries, count, index);
            count++;
        }
    }
    {
        u8 *left_order = entries.order;
        for (index = 0; index < count - 1; left_order++, index++) {
            s32 next = index + 1;
            u8 *right_order = entries.order + next;
            for (other = next; other < count; other++) {
                u8 left = *left_order, right = *right_order;
                if (right < left) {
                    s32 saved_slot;
                    *left_order = right;
                    *right_order = left;
                    saved_slot = entries.indices[index];
                    entries.indices[index] = entries.indices[other];
                    entries.indices[other] = saved_slot;
                }
            }
        }
    }
    for (index = 0, other = 0; index < count; other++, index++) {
        scan_window = &ARMY_ORG_WINDOWS->windows[entries.indices[index]];
        scan_window->order = other;
    }
    for (index = 0; index < 10; index++) {
        scan_window = &ARMY_ORG_WINDOWS->windows[index];
        if (!(scan_window->flags & 1)) {
            initialize_window(flags, id, callback, scan_window, ARMY_ORG_WINDOWS->count, left,
                              right, top, bottom);
            ARMY_ORG_WINDOWS->count++;
            return index;
        }
    }
    return 0;
}

static void func_000b9768(ArmyOrgWindowVertex *v, s16 x0, s16 y0, s16 x1, s16 y1) {
    s16 sw = (x1 - x0 > 0 ? x1 - x0 : x0 - x1) - 1;
    s16 sh = (y1 - y0 > 0 ? y1 - y0 : y0 - y1) - 1;
    v[6].x = 160 - x1;
    v[6].y = 120 - y1;
    v[6].s = 0;
    v[6].t = sh << 6;
    v[7].x = 160 - x1;
    v[7].y = 120 - y0;
    v[7].s = 0;
    v[7].t = 0;
    v[8].x = 160 - x0;
    v[8].y = 120 - y0;
    v[8].s = sw << 6;
    v[8].t = 0;
    v[9].x = 160 - x0;
    v[9].y = 120 - y1;
    v[9].s = sw << 6;
    v[9].t = sh << 6;
}

static inline void update_vertices(ArmyOrgWindow *window, s16 x0, s16 y0, s16 x1, s16 y1)
{
    s16 texture_width = (x1 - x0 > 0 ? x1 - x0 : x0 - x1) - 1;
    s16 texture_height = (y1 - y0 > 0 ? y1 - y0 : y0 - y1) - 1;

    window->vertices[0].x = 160 - x1;
    window->vertices[0].y = 120 - y1;
    window->vertices[0].s = 0;
    window->vertices[0].t = (u16)texture_height << 6;
    window->vertices[1].x = 160 - x1;
    window->vertices[1].y = 120 - y0;
    window->vertices[1].s = 0;
    window->vertices[1].t = 0;
    window->vertices[2].x = 160 - x0;
    window->vertices[2].y = 120 - y0;
    window->vertices[2].s = (u16)texture_width << 6;
    window->vertices[2].t = 0;
    window->vertices[3].x = 160 - x0;
    window->vertices[3].y = 120 - y1;
    window->vertices[3].s = (u16)texture_width << 6;
    window->vertices[3].t = (u16)texture_height << 6;
}

static inline s16 fade_add(s16 alpha, s16 step)
{
    if (alpha + step < 256) {
        return alpha + step;
    }
    return 255;
}

static inline s16 fade_sub(s16 alpha, s16 step)
{
    if (alpha - step >= 0) {
        return alpha - step;
    }
    return 0;
}

void func_000b982c(void)
{
    u16 frames_remaining;
    s16 window_index;
    u16 type;
    u16 mode;
    u16 frames;
    u16 window_id;
    u16 mode_after_update;
    ArmyOrgWindow *window;
    ArmyOrgWindowList *list;

    for (window_index = 0; window_index < 10; window_index++) {
        window = &ARMY_ORG_WINDOWS->windows[window_index];
        if (window->flags != 0) {
            type = window->type;
            switch (type) {
            case 1:
                if (window->mode & 0x8000) {
                    s16 opening_frames = 8;
                    window->delta[0] = (float)(window->target[0] - window->current[0]) / (float)opening_frames;
                    window->delta[1] = (float)(window->target[1] - window->current[1]) / (float)opening_frames;
                    window->delta[2] = (float)(window->target[2] - window->current[2]) / (float)opening_frames;
                    window->delta[3] = (float)(window->target[3] - window->current[3]) / (float)opening_frames;
                    window->position[0] = (float)window->current[0];
                    window->position[1] = (float)window->current[1];
                    window->position[2] = (float)window->current[2];
                    window->move_frames = opening_frames;
                    window->position[3] = (float)window->current[3];
                    window->alpha = 0;
                    window->fade_step = 32;
                    window->fade_frames = opening_frames;
                    window->mode = (u16) (window->mode | 1);
                }
                if (window->move_frames < 4) {
                    if (window->fade_frames) {
                        window->alpha = fade_add(window->alpha, window->fade_step);
                    } else {
                        window->alpha = 255;
                        window->type = 0;
                    }
                    window->fade_frames--;
                }
                break;
            case 2:
                if (window->mode & 0x8000) {
                    s16 duration = 8;
                    window->position[0] = (float)window->current[0];
                    window->position[1] = (float)window->current[1];
                    window->position[2] = (float)window->current[2];
                    window->position[3] = (float)window->current[3];
                    window->alpha = 255;
                    window->fade_step = 32;
                    window->move_frames = duration;
                    window->fade_frames = duration;
                    window->delta[0] = (float)(window->target[0] - window->current[0]) / (float)duration;
                    window->delta[1] = (float)(window->target[1] - window->current[1]) / (float)duration;
                    window->delta[2] = (float)(window->target[2] - window->current[2]) / (float)duration;
                    window->delta[3] = (float)(window->target[3] - window->current[3]) / (float)duration;
                }
                frames_remaining = window->fade_frames;
                if (frames_remaining) {
                    if (frames_remaining == 4) {
                        window->mode |= 0x4001;
                    }
                    window->alpha = fade_sub(window->alpha, window->fade_step);
                } else {
                    window->alpha = 0;
                }
                window->fade_frames--;
                break;
            case 3:
                if (window->mode & 0x8000) {
                    s16 duration = 8;
                    window->delta[0] = (float)(window->target[0] - window->current[0]) / (float)duration;
                    window->delta[1] = (float)(window->target[1] - window->current[1]) / (float)duration;
                    window->delta[2] = (float)(window->target[2] - window->current[2]) / (float)duration;
                    window->delta[3] = (float)(window->target[3] - window->current[3]) / (float)duration;
                    window->position[0] = (float)window->current[0];
                    window->position[1] = (float)window->current[1];
                    window->position[2] = (float)window->current[2];
                    window->position[3] = (float)window->current[3];
                    window->alpha = 255;
                    window->alternate_alpha = 0;
                    window->fade_step = 32;
                    window->move_frames = duration;
                    window->fade_frames = duration + 6;
                }
                if (window->fade_frames) {
                    if (window->fade_frames == 10) {
                        window->move_frames = 8;
                        window->mode |= 1;
                    }
                    window->alpha = fade_sub(window->alpha, window->fade_step);
                    if (window->fade_frames < 11) {
                        window->alternate_alpha = fade_add(window->alternate_alpha, window->fade_step);
                    }
                } else {
                    ArmyOrgWindowCallback next = window->pending;
                    window->pending = 0;
                    window->alpha = 255;
                    window->type = 0;
                    window->callback = next;
                }
                window->fade_frames--;
                break;
            case 4:
                if (window->mode & 0x8000) {
                    frames_remaining = 8;
                    window->delta[0] = (float)(window->target[0] - window->current[0]) / (float)frames_remaining;
                    window->delta[1] = (float)(window->target[1] - window->current[1]) / (float)frames_remaining;
                    window->delta[2] = (float)(window->target[2] - window->current[2]) / (float)frames_remaining;
                    window->delta[3] = (float)(window->target[3] - window->current[3]) / (float)frames_remaining;
                    window->position[0] = (float)window->current[0];
                    window->position[1] = (float)window->current[1];
                    window->position[2] = (float)window->current[2];
                    window->position[3] = (float)window->current[3];
                    window->alpha = 255;
                    window->alternate_alpha = 0;
                    window->fade_step = 32;
                    window->mode = (u16) (window->mode | 1);
                    window->move_frames = frames_remaining;
                    window->fade_frames = frames_remaining;
                }
                if (window->move_frames < 4) {
                    if (window->fade_frames) {
                        window->alternate_alpha = fade_add(window->alternate_alpha, window->fade_step);
                    } else {
                        ArmyOrgWindowCallback next = window->alternate;
                        window->pending = 0;
                        window->alternate = 0;
                        window->callback = next;
                        window->type = 0;
                    }
                    window->fade_frames--;
                }
                break;
            case 5:
                if (window->mode & 0x8000) {
                    s16 duration = 8;
                    window->delta[0] = (float)(window->target[0] - window->current[0]) / (float)duration;
                    window->delta[1] = (float)(window->target[1] - window->current[1]) / (float)duration;
                    window->delta[2] = (float)(window->target[2] - window->current[2]) / (float)duration;
                    window->delta[3] = (float)(window->target[3] - window->current[3]) / (float)duration;
                    window->position[0] = (float)window->current[0];
                    window->position[1] = (float)window->current[1];
                    window->position[2] = (float)window->current[2];
                    window->position[3] = (float)window->current[3];
                    window->alpha = 255;
                    window->alternate_alpha = 255;
                    window->fade_step = 32;
                    window->move_frames = duration;
                    window->fade_frames = duration + 6;
                }
                if (window->fade_frames) {
                    if (window->fade_frames == 10) {
                        window->move_frames = 8;
                        window->mode |= 1;
                    }
                    window->alternate_alpha = fade_sub(window->alternate_alpha, window->fade_step);
                } else {
                    window->pending = 0;
                    window->type = 0;
                }
                window->fade_frames--;
                break;
            case 6:
                if (window->mode & 0x8000) {
                    s16 duration = 8;
                    window->delta[0] = (float)(window->target[0] - window->current[0]) / (float)duration;
                    window->delta[1] = (float)(window->target[1] - window->current[1]) / (float)duration;
                    window->delta[2] = (float)(window->target[2] - window->current[2]) / (float)duration;
                    window->delta[3] = (float)(window->target[3] - window->current[3]) / (float)duration;
                    window->position[0] = (float)window->current[0];
                    window->position[1] = (float)window->current[1];
                    window->position[2] = (float)window->current[2];
                    window->position[3] = (float)window->current[3];
                    window->alpha = 0;
                    window->alternate_alpha = 255;
                    window->fade_step = 32;
                    window->move_frames = duration;
                    window->fade_frames = duration + 6;
                }
                if (window->fade_frames) {
                    if (window->fade_frames == 10) {
                        window->move_frames = 8;
                        window->mode |= 1;
                    }
                    window->alternate_alpha = fade_sub(window->alternate_alpha, window->fade_step);
                    if (window->fade_frames < 8) {
                        window->alpha = fade_add(window->alpha, window->fade_step);
                    }
                } else {
                    window->pending = 0;
                    window->type = 0;
                    window->mode &= ~2;
                }
                window->fade_frames--;
                break;
            }
            mode = window->mode;
            if (mode != 0) {
                if (mode & 1) {
                    if (window->move_frames != 0) {
                        window->position[0] += window->delta[0];
                        window->position[1] += window->delta[1];
                        window->position[2] += window->delta[2];
                        window->position[3] += window->delta[3];
                        window->current[0] = (s32) window->position[0];
                        window->current[1] = (s32) window->position[1];
                        window->current[2] = (s32) window->position[2];
                        window->current[3] = (s32) window->position[3];
                    } else {
                        window->current[0] = (s32) window->target[0];
                        window->current[1] = (s32) window->target[1];
                        window->current[2] = (s32) window->target[2];
                        window->current[3] = (s32) window->target[3];
                        window->mode = (u16) (window->mode & 0xFFFE);
                    }
                    update_vertices(window, window->current[0], window->current[1], window->current[2], window->current[3]);
                }
                mode_after_update = window->mode;
                if (mode_after_update & 0x8000) {
                    window->mode = (u16) (mode_after_update & 0x7FFF);
                }
                frames = window->move_frames;
                if (frames != 0) {
                    window->move_frames = (u16) (frames - 1);
                }
                if (window->mode == 0x4000) {
                    window_id = window->id;
                    if (((window_id == 0x100) | (window_id == 5)) != 0) {
                        resource_free(window->data);
                    }
                    window->flags = 0U;
                    list = ARMY_ORG_WINDOWS;
                    window->pending = 0;
                    window->callback = 0;
                    list->count--;
                }
            }
        }
    }
}
