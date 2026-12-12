#include "common/bcopy.h"
#include "common/types.h"
#include "game/army_records.h"
#include "game/character_record.h"
#include "game/cold_boot_loader_79730.h"
#include "game/cold_boot_loader_panels.h"
#include "game/member_sprite_count.h"
#include "game/panel_constructor.h"
#include "game/sound_channel_services.h"

typedef struct {
    s32 distance[64];
    s32 previous[64];
    s32 path[64];
    u8 cost[40][40];
    u8 visited[64];
} LoaderRouteSearch;

extern SoundChannel D_800EB240;
extern u8 D_801A6890[][5];
extern u8 D_80196A81[];
extern u8 D_80196A86[];
extern u8 D_80196A93[];
extern u8 D_801A6954[][2];
extern void *D_800C4BB8;
extern const double D_801A8190;
extern const double D_801A8198;
extern u8 D_80196A9A;
extern u16 D_801A7AE0[][12];
extern u16 g_player_soldier_hp_table[];
extern u8 D_80191010[];

void D_8017C584(Panel *panel, s32 index);
void *resource_free(void *buffer);
void panel_init_text_content(Panel *panel, u32 key);
int __builtin_abs(int);
void memset_00023780(void *dest, s32 size);
void *resource_alloc(u32 bytes);
s32 func_0004813c(s32 mask);
s32 event_flag_test(s16 flag);
void inventory_recount_equipped(void);

static int func_0007d960(int index);
int func_0007d994(int index);

#define BLEND_FOUR(dx, dy, sourceX, sourceY) { \
    s32 row = (dy) * 320; \
    s32 col = (dx); \
    s32 srcCol = (sourceX); \
    s32 srcRow = (sourceY) * 320; \
    func_0007dce8(center + col + row, center + srcCol + srcRow); \
    func_0007dce8(center + col - row, center + srcCol - srcRow); \
    func_0007dce8(center - col + row, center - srcCol + srcRow); \
    func_0007dce8(center - col - row, center - srcCol - srcRow); \
}

void func_0007d1d0(s32 key, u16 kind)
{
    func_00054e24(key, kind, 0x98, 0xAC, 0xA8, 0xBC, 0x24, 0xA0, 0x11C, 0xC8);
}

void func_0007d224(s32 key, u16 kind)
{
    func_0003fb94(&D_800EB240, 0x10);
    func_00054e24(key, kind, 0x98, 0xAC, 0xA8, 0xBC, 0x1C, 0xA0, 0x124, 0xC8);
}

void func_0007d2a4(s32 key, u16 kind)
{
    func_00054e24(key, kind, 0x98, 0xAC, 0xA8, 0xBC, 0x1C, 0xA0, 0x124, 0xC8);
}

void func_0007d2f8(s32 key, u16 kind)
{
    if ((key & 0xF000) == 0x6000) {
        func_0003fb94(&D_800EB240, 9);
    } else if ((key & 0xF000) == 0x7000) {
        func_0003fb94(&D_800EB240, 6);
    }
    func_00054e24(key, kind, 0x98, 0xAC, 0xA8, 0xBC, 0x1C, 0xA0, 0x124, 0xC8);
}

void func_0007d3a4(u32 key)
{
    Panel *panel;

    if (func_0005526c(5) == 0) {
        panel = func_00051eb0(5, 0, D_8017C584, 0x98, 0xAA, 0xA8, 0xBA,
                              0x1C, 0x9E, 0x124, 0xC6);
    } else {
        panel = panel_find_by_id(5);
        resource_free(panel->content);
    }
    panel_init_text_content(panel, key);
}

void func_0007d450(u8 start, u8 end, u8 *route)
{
    LoaderRouteSearch search;
    u8 *out;
    s32 i, j, best_distance;
    u8 from, to;
    s32 current;

    for (i = 0; i < 40; i++) {
        search.visited[i] = 0;
        search.distance[i] = 255;
        search.previous[i] = 255;
        for (j = 39; j >= 0; j--) {
            search.cost[i][j] = 255;
        }
    }
    for (i = 0; i < 31; i++) {
        u8 *row = D_801A6890[i];
        from = *row++;
        if ((u8)func_0007d994(from)) {
            for (j = 0; j < 4; j++) {
                to = *row++;
                if (to == 255) break;
                if ((u8)func_0007d994(to) &&
                    (u8)func_0007d960((u8)(func_0007dc08(from, to) > 0 ?
                        func_0007dc08(from, to) : -func_0007dc08(from, to)))) {
                    if (((u8)func_0007d994(to) == 2 && ((to != start) & (to != end))) ||
                        ((u8)func_0007d994(from) == 2 && ((from != start) & (from != end)))) {
                        search.cost[from][to] = 40;
                        search.cost[to][from] = 40;
                    } else {
                        search.cost[from][to] = 1;
                        search.cost[to][from] = 1;
                    }
                }
            }
        }
    }
    search.distance[start] = 1;
    current = start;
    do {
        i = current;
        search.visited[i] = 1;
        best_distance = 255;
        for (j = 1; j < 40; j++) {
            if (!search.visited[j]) {
                if (search.cost[i][j] < 255 &&
                    search.distance[i] + search.cost[i][j] < search.distance[j]) {
                    search.distance[j] = search.distance[i] + search.cost[i][j];
                    search.previous[j] = i;
                }
                if (search.distance[j] < best_distance) {
                    best_distance = search.distance[j];
                    current = j;
                }
            }
        }
    } while (best_distance < 255);
    out = route;
    i = 0;
    search.path[0] = end;
    if (search.distance[end] != 255) {
        do {
            i++;
            search.path[i] = search.previous[search.path[i - 1]];
        } while (search.path[i] != start);
        while (i >= 0) {
            *out++ = search.path[i--];
        }
    }
    *out = 0;
}

void func_0007d834(s32 x, s32 y)
{
    Loader79730State *state = D_80197AF8;
    s32 dx = x - state->referenceX;
    s32 dy = y - state->referenceY;
    s32 width = __builtin_abs(dx);
    s32 height = __builtin_abs(dy);

    if ((dx == 0) & (dy != 0)) {
        state->direction = dy > 0 ? 0 : 4;
    } else if ((dy == 0) & (dx != 0)) {
        state->direction = dx > 0 ? 2 : 6;
    } else if (dy > 0) {
        if (width < height / 2) {
            state->direction = 0;
        } else {
            state->direction = dx > 0 ? 1 : 7;
        }
    } else if (dy < 0) {
        if (width < height / 2) {
            state->direction = 4;
        } else {
            state->direction = dx > 0 ? 3 : 5;
        }
    }
}

void func_0007d90c(u8 number, u8 value)
{
    s32 index = number - 1;
    s32 bits = D_80196A81[index / 8];
    s32 shift = index & 7;
    s32 cleared = bits & ~(1 << shift);

    D_80196A81[index / 8] = cleared | (value << shift);
}

static int func_0007d960(int index)
{
    int bitIndex = (index & 0xFF) - 1;

    return (((unsigned char *)0x80196A81)[bitIndex / 8] >> (bitIndex & 7)) & 1;
}

int func_0007d994(int index)
{
    int slot = (index & 0xFF) - 1;

    return (((unsigned char *)0x80196A86)[slot / 4] >> ((slot & 3) * 2)) & 3;
}

static inline void store_pair(u8 number, u8 value)
{
    s32 index = number - 1;
    s32 shift;
    u8 bits = D_80196A86[index / 4];
    shift = (index & 3) * 2;
    bits &= ~(3 << shift);
    D_80196A86[index / 4] = bits | (value << shift);
}

static inline void store_bit(u8 number, u8 value)
{
    s32 cleared;
    s32 index = number - 1;
    cleared = D_80196A93[index / 8] & (~(1 << (index & 7)));
    D_80196A93[index / 8] = cleared | (value << ((number - 1) & 7));
}

s8 func_0007d9cc(void)
{
    u8 **stream = &D_80193A8C;
    u8 *cursor = *stream;
    Loader79730Path *path = &D_80197AF8->path;
    s8 first = *cursor;
    s8 result;
    result = 0;
    if ((u8)first == 0xFF) {
        *stream = 0;
        memset_00023780(path, 4);
        result = -1;
    } else {
        s8 mode;
        s8 endpoint;
        cursor++;
        mode = *cursor++;
        endpoint = (s8)first;
        if (mode < 3) {
            func_0003fb94(&D_800EB240, 0x2DB);
            store_pair(endpoint, mode);
        }
        if (mode == 5 || mode == 6) {
            if (mode == 6) func_0003fb94(&D_800EB240, 0x2E3);
            store_bit(endpoint, mode != 5);
        }
        if (*cursor == 0xFF) {
            cursor++;
        } else if ((path->pair = func_0007dc08(endpoint, *cursor)) != 0) {
            path->reverse = path->pair < 0;
            path->active = 0;
            path->step = path->reverse ? 6 : 0;
            path->pair = __builtin_abs(path->pair);
            path->visible = mode != 0 && mode != 4 && cursor[1] != 0;
            result++;
        }
        D_80193A8C = cursor;
    }
    return result;
}

void func_0007dc00(u32 highBit)
{
    (void)highBit;
}

s8 func_0007dc08(u8 first, u8 second)
{
    s32 index;
    /* Keeping the first endpoint on a local base reproduces the two table cursors. */
    u8 (*pairs)[2] = D_801A6954;

    for (index = 0; index < 40; index++) {
        if (first == pairs[index][0] && second == D_801A6954[index][1]) {
            return index + 1;
        }
        if (first == D_801A6954[index][1] && second == pairs[index][0]) {
            return -(index + 1);
        }
    }
    return 0;
}

void *func_0007dca0(void)
{
    void *copy = resource_alloc(0x25800);

    bcopy(D_800C4BB8, copy, 0x25800);
    return copy;
}

void func_0007dce8(u16 *dst, const u16 *src)
{
    float red, green, blue;
    u16 r, g, b;

    red = (float)((*dst >> 11) & 31);
    green = (float)((*dst >> 6) & 31);
    blue = (float)((*dst >> 1) & 31);

    red = red * D_801A8190 + (float)((*src >> 11) & 31) * D_801A8198;
    green = green * D_801A8190 + (float)((*src >> 6) & 31) * D_801A8198;
    blue = blue * D_801A8190 + (float)((*src >> 1) & 31) * D_801A8198;

    r = (u32)red;
    g = (u32)green;
    b = (u32)blue;
    *dst = ((r & 31) << 11) | ((g & 31) << 6) | ((b & 31) << 1) | 1;
}

void func_0007dea8(s16 center_x, s16 center_y)
{
    u16 *center;
    s16 source_x, source_y, x, y, error;
    s32 radius, limit;
    s16 scale = D_80197AF8->radiusScale;
    center = (u16 *)D_80197AF8->buffer3C + center_x + center_y * 320;
    for (radius = scale * 2 + 1, limit = scale * 8 + 3; radius < limit; radius++) {
        x = radius;
        y = 0;
        error = x;
        while (x >= y) {
            s32 wide_x = (s16)x;
            s16 wide_y = y;
            source_x = x + 1;
            if (wide_y == 0 || wide_y * 2 < wide_x) source_y = y;
            else source_y = y + 1;
            if ((source_x < 160) & (source_y < 120)) {
                BLEND_FOUR(x, y, source_x, source_y);
            }
            if ((source_y < 160) & (source_x < 120)) {
                BLEND_FOUR(y, x, source_y, source_x);
            }
            error = (error + 1) - ((u32)y++ << 1);
            if (error < 0) {
                error += ((u32)(x-- - 1) << 1);
            }
        }
    }
}

void func_0007e148(void)
{
    s32 i;
    u8 selected = D_80197AF8->choices[D_80197AF8->selection];
    /* Retail keeps this disabled choice in a saved register. */
    s32 include_seven = 0;

    for (i = 0; i < 7; i++) D_80197AF8->choices[i] = 0xFF;
    i = 0;
    D_80197AF8->choices[i++] = 0;
    D_80197AF8->choices[i++] = 3;
    if (func_0004813c(0x80)) D_80197AF8->choices[i++] = 6;
    if (event_flag_test(1) && D_801A7AE0[(D_80196A9A & 63) - 1][0])
        D_80197AF8->choices[i++] = 2;
    if (include_seven) D_80197AF8->choices[i++] = 7;
    D_80197AF8->choices[i++] = 1;
    D_80197AF8->choices[i++] = 4;
    D_80197AF8->count = i;

    if (selected != D_80197AF8->choices[D_80197AF8->selection]) {
        for (i = 0; i < 7; i++) {
            if (D_80197AF8->choices[i] == selected) {
                D_80197AF8->selection = i;
                break;
            }
        }
    }
}

static inline s16 scaled_hp(s32 rank, s16 third, CharacterRecord *base)
{
    if (rank < 3) {
        /* The retail zero path tests the low byte before the widened value. */
        if ((u8)rank == 0) {
            if (rank) return base->max_hp;
            return (u16)rank;
        }
        return third * rank;
    }
    return base->max_hp;
}

void func_0007e2e4(void)
{
    s32 i, level_sum, character_count;
    s16 third;
    CharacterRecord *base;
    s32 slot;
    u16 *hp;
    LegionRecord *legion;
    SquadRecord *squad;
    for (i = 0, legion = g_legion_records; i < 10; i++, legion++) {
        ((volatile LegionRecord *)legion)->flags &= 1;
    }
    for (i = 0, squad = g_squad_records; i < SQUAD_RECORD_COUNT; i++, squad++) {
        ((volatile SquadRecord *)squad)->flags &= 3;
    }
    level_sum = 0;
    i = 1;
    character_count = 0;
    for (; i < PLAYER_CHARACTER_TABLE_COUNT; i++) {
        CharacterRecord *row = &g_player_character_records[i].record;
        if (row->primary_class_id) {
            if (row->primary_class_id == 44)
                row->secondary_class_id = row->primary_class_id = 43;
            if (row->hp) row->hp = row->max_hp;
            row->fatigue = 0;
            row->status_flags &= CHARACTER_STATUS_SQUAD_LEADER;
            level_sum += row->level;
            character_count++;
        }
    }
    if (character_count) level_sum /= character_count;
    base = &g_player_character_records[0].record;
    func_8016F11C(base, (u8)level_sum);
    third = (u32)g_player_character_records[0].record.hp / 3;
    i = 0;
    hp = &g_player_soldier_hp_table[PLAYER_CHARACTER_TABLE_COUNT];
    slot = PLAYER_CHARACTER_TABLE_COUNT;
    do {
        s32 rank = (u8)func_00040FF4(0, slot);
        *hp = scaled_hp(rank, third, base);
        hp++;
        D_80191010[slot] = 0;
        slot++;
        i++;
    } while (i < 120);
    g_player_soldier_hp_table[99] = base->max_hp;
    inventory_recount_equipped();
}
