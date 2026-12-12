#include "game/boot_archive_record.h"
#include "game/descriptor_15_tasks.h"

typedef struct {
    s16 *values;
    u16 key;
} Descriptor15KeyList;

enum {
    TASK_COUNT = 3,
    TASK_LIST_END = 0xFFFF,
    SLOT_ARCHIVE = 0x3745DE
};

extern ResourceArchiveTemplate D_801BA434;

u32 resource_read_header_size(u32 key);
void *resource_dma_read(void *destination, u32 key);

void func_001E0720(void)
{
    Descriptor15Task *task;
    s32 index;

    D_801BA5DA = TASK_COUNT;
    D_801B94BC = resource_alloc(TASK_COUNT * sizeof(Descriptor15Task));
    D_801BA6E4 = D_801B94BC;
    for (index = 0; index < D_801BA5DA; index++) {
        D_801BA6E4[index].callback = 0;
    }
    task = D_801BA6E4;
    for (index = 1; index < D_801BA5DA; index++) {
        task->next = index;
        task++;
    }
    task->next = TASK_LIST_END;
}

void func_001E07C0(void)
{
    if (D_801B94BC != 0) {
        resource_free(D_801B94BC);
        D_801B94BC = 0;
    }
}

void func_001E07F0(void)
{
    Descriptor15Task *task = D_801BA6E4;
    s32 index;

    for (index = 0; index < D_801BA5DA; index++) {
        if (task->callback != 0) {
            if (task->state >= 0x10) {
                task->callback(task->state, task);
            } else if (task->state == 0 && task->delay != -1) {
                if (--task->delay <= 0) {
                    task->state = task->resume_state;
                }
            }
        }
        task++;
    }
}

Descriptor15Task *func_001E08BC(Descriptor15TaskCallback callback)
{
    return start_task(callback);
}

static void func_001E0938(Descriptor15Task *task)
{
    task->callback = 0;
    task->waiting = 0;
    task->next = D_801BA5D8;
    D_801BA5D8 = task - D_801BA6E4;
}

static void func_001E0994(Descriptor15Task *task, u16 resume_state)
{
    task->delay = -1;
    task->resume_state = resume_state;
    task->state = 0;
    task->waiting = 1;
}

static void func_001E09B0(Descriptor15Task *task)
{
    task->delay = 0;
    task->waiting = 0;
}

static s16 func_001E09BC(Descriptor15KeyList *list)
{
    s16 index;

    if (list == 0 || list->values == 0) {
        return 0;
    }
    for (index = 0; list->values[index] != 0; index++) {
        if (list->values[index] == list->key) {
            return list->key;
        }
    }
    return 0;
}

s16 func_001E0A38(void)
{
    s16 *value = D_801B94B8->interpolation.value;
    s16 target = D_801B94B8->interpolation.target;
    s32 frames = D_801B94B8->interpolation.frames;
    s16 difference;
    s16 step;

    if (value == 0) {
        return 0;
    }
    difference = target - *value;
    if (difference == 0) {
        return 1;
    }
    if (difference > 0) {
        step = target / frames;
    } else {
        step = -((255 - target) / frames);
    }
    *value += step;
    if (step < 0) {
        if (*value <= target) {
            *value = target;
            return 1;
        }
    } else if (*value >= target) {
        *value = target;
        return 1;
    }
    return 0;
}

static inline void load_slot(s32 index)
{
    Descriptor15TaskScene *scene = D_801B94B8;
    ResourceArchiveInput input = D_801BA434.input;
    ResourceArchiveRequest request = D_801BA434.request;
    u32 size;
    u8 *source;

    request.record_index = index;
    size = resource_read_header_size(SLOT_ARCHIVE);
    source = resource_alloc(size);
    resource_dma_read(source, SLOT_ARCHIVE);
    input.size = size;
    input.buffer = source;
    boot_resource_archive_load_many(&input, &request, 1);
    resource_free(source);
    scene->slots[index].data = request.buffer;
}

void func_001E0B60(void)
{
    load_slot(0);
    load_slot(1);
    load_slot(2);
    load_slot(3);
}

static void func_001E0E58(u8 *pixels, s16 *width, s16 *offset)
{
    s16 left, right;
    s16 x, y;

    if (pixels != 0) {
        left = 0;
        right = 0;
        for (x = 0; x < 16; x++) {
            for (y = 0; y < 14; y++) {
                u8 value;
                if ((x & 1) == 0) {
                    value = pixels[(y << 3) + (x >> 1)] & 0xF0;
                } else {
                    value = pixels[(y << 3) + (x >> 1)] & 0x0F;
                }
                if (value != 0) {
                    left = x;
                    y = 14;
                    x = 16;
                }
            }
        }
        for (x = 0; x < 16; x++) {
            for (y = 0; y < 14; y++) {
                u8 value;
                if ((x & 1) == 0) {
                    value = pixels[(y << 3) + (7 - (x >> 1))] & 0xF0;
                } else {
                    value = pixels[(y << 3) + (7 - (x >> 1))] & 0x0F;
                }
                if (value != 0) {
                    right = x;
                    y = 14;
                    x = 16;
                }
            }
        }
        *width = 16 - (left + right);
        *offset = -left;
    }
}
