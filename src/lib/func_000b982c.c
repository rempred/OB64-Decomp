#include "game/army_org_window.h"

void *resource_free(void *pointer);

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
