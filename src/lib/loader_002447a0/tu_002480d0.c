#include "common/types.h"
#include "game/loader_2447a0.h"
#include "game/loader_2447a0_entries.h"
#include "game/loader_2447a0_vertex.h"

extern const double D_801D7B70;
extern const double D_801D7B78;
extern const double D_801D7B80;
extern u8 D_801D7540[];

void bzero(void *p, s32 n);
float func_00020bf0(float radians);
float sinf(float radians);

inline void func_002480D0(u16 *p, s16 a, s16 b, s32 c) {
    bzero(p, 0x10);
    p[0] = a;
    p[1] = b;
    ((u8 *)p)[0xC] = 0;
    ((u8 *)p)[0xD] = 0;
    ((u8 *)p)[0xE] = 0;
    ((u8 *)p)[0xF] = c;
}

void func_00248134(s32 radiusX, s32 radiusY, s32 centerX, s32 centerY, s32 alpha)
{
    s16 x[4], y[4];
    s32 degrees;
    Loader244Vertex *first = D_80197178;
    for (degrees = 0; degrees <= 360; degrees += 2) {
        float angle = degrees * D_801D7B78 / D_801D7B80;
        float cosine = func_00020bf0(angle);
        float sine = sinf(angle);
        x[0] = (s16)radiusX * cosine;
        y[0] = (s16)radiusY * sine;
        x[1] = ((s16)radiusX * cosine) * D_801D7B70;
        y[1] = ((s16)radiusY * sine) * D_801D7B70;
        x[2] = (320.0f * cosine) * 2.0f;
        y[2] = (240.0f * sine) * 2.0f;
        set_vertex(D_80197178++, x[0] + centerX, y[0] + centerY, 0);
        set_vertex(D_80197178++, x[1] + centerX, y[1] + centerY, alpha);
        set_vertex(D_80197178++, x[2] + centerX, y[2] + centerY, alpha);
    }
    for (degrees = 0; degrees < 360; degrees += 2) {
        COMBAT_DRAW_PAIR(0x0100600C, (u32)first);
        COMBAT_DRAW_PAIR(0x06000208, 0x00080600);
        COMBAT_DRAW_PAIR(0x06020408, 0x00040A08);
        first += 3;
    }
}

void func_00248410(Loader244Counter *counter)
{
    if (counter) {
        s32 current, end;
        COMBAT_DRAW_PAIR(0xDE000000, (u32)D_801D7540);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        current = counter->current;
        end = counter->end;
        if (current < end) {
            func_00248134(counter->radiusX * (end - current) / end,
                          counter->radiusY * (end - current) / end,
                          counter->centerX, counter->centerY, counter->alpha);
        } else {
            Loader244Vertex *first = D_80197178;
            set_vertex(D_80197178++, counter->centerX - counter->radiusX, counter->centerY - counter->radiusY, counter->alpha);
            set_vertex(D_80197178++, counter->centerX - counter->radiusX, counter->centerY + counter->radiusY, counter->alpha);
            set_vertex(D_80197178++, counter->centerX + counter->radiusX, counter->centerY + counter->radiusY, counter->alpha);
            set_vertex(D_80197178++, counter->centerX + counter->radiusX, counter->centerY - counter->radiusY, counter->alpha);
            COMBAT_DRAW_PAIR(0x01004008, (u32)first);
            COMBAT_DRAW_PAIR(0x06000602, 0x00060402);
        }
        COMBAT_DRAW_PAIR(0xE7000000, 0);
    }
}

void func_00248708(Loader244Counter *counter, u16 radiusX, u16 radiusY,
                   u16 centerX, u16 centerY, u16 field10, u16 alpha, u16 end, u8 direction)
{
    counter->radiusX = radiusX;
    counter->radiusY = radiusY;
    counter->centerX = centerX;
    counter->centerY = centerY;
    if (!direction) {
        counter->current = 0;
        counter->end = end;
    } else {
        counter->current = end;
        counter->end = counter->current;
    }
    counter->field10 = field10;
    counter->alpha = alpha;
    counter->direction = direction;
}

void func_00248754(Loader244Counter *c) {
    if (c != ((void *)0)) {
        if (c->direction == 0) {
            if (!(c->current > c->end)) {
                c->current++;
            }
        } else if (c->current != 0) {
            c->current--;
        }
    }
}

u16 func_0024879C(Loader244Counter *c) {
    if (c == ((void *)0)) {
        return 0;
    }
    if (c->direction == 0) {
        if (c->current > c->end) {
            return 0;
        }
        return c->end - c->current;
    }
    return c->current;
}
