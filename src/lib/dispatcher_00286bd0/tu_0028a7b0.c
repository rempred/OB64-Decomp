#include "game/boot_memory_copy.h"
#include "common/types.h"
#include "game/chapter_card.h"
#include "game/sound_channel_table.h"
#include "game/class_sprite.h"
#include "game/cutscene_panel_resource.h"
#include "game/cutscene_panels.h"
#include "game/story_event_entry.h"
#include "game/combat_draw.h"
#include "game/framebuffer_list.h"
#include "game/boot_command_stream.h"
#include "game/cutscene_path_points.h"
#include "game/title_image_header.h"
#include "game/cutscene_sprite_rect.h"
#include "game/cutscene_sprite_subject.h"
#include "game/character_record.h"

typedef struct {
    u16 year;
    u8 month;
    u8 day;
} Date28;

typedef struct {
    u8 unk00[2];
    u16 hi;
    u8 mid;
    u8 lo;
} TimeStamp;

typedef struct CardMatrix {
    u32 words[16];
} CardMatrix;

typedef struct CardGraphics {
    u8 pad00[8];
    CardMatrix *matrices;
    u8 pad0C[4];
    CombatDrawVertex *vertices;
} CardGraphics;

typedef float f32;

typedef struct {
    s16 x0;
    s16 y0;
    s16 x1;
    s16 y1;
    u8 unk08[0x58];
    u8 col;
    u8 unk61[0xF];
    u8 row;
} Box28;

/* The loader in func_0028CA1C allocates two extra bytes after the path. */
typedef struct {
    union {
        CutscenePathPoints data;
        /* The final lookahead can reach the first direction bytes. */
        CutscenePathPoint points[17];
    } view;
    u8 alpha;
    u8 style;
} PathRecord;

static struct {
    CutscenePointOffsets values;
    u8 pad[5];
} point_offsets = { {{ 0x16, 0x1C, 0x22 }}, { 0 } };

/* Use the same private table in the shared inline turn helper. */
#define D_8023E178 (point_offsets.values)
#include "game/cutscene_path_turn.h"
#undef D_8023E178

extern u8 D_8023E5FF[];
extern u8 D_8023DF18[];

u8 D_8023E5D0[47];

extern u8 D_80196A32;
extern u8 D_80196A33;
extern Date28 D_80196A72;
extern Date28 D_8023DC9C[];
extern Date28 D_8023DCF8[];
extern Date28 D_8023DE84;
extern Date28 D_8023DEAC;
extern Date28 D_8023DEF4;
extern Date28 D_8023DF00;
extern Date28 D_8023DF08;
extern u16 g_calendar_date;
extern TimeStamp D_8023DF10;
extern TimeStamp D_80197810[];
extern u8 D_80193678[];
extern s16 D_8023DF16;

static u8 D_8023E5A0[47];

extern SoundChannel g_bgm_sound_channel;
extern struct {
    u8 field00;
    u8 pad01[5];
    s16 field06;
} data_00299e50;
extern void *D_8023DE38;
extern void *D_8018F1A4;
extern s16 D_8022A994;
extern s32 D_8022A990;
extern volatile u8 D_800A81F0;
extern CardGraphics *g_active_frame_buffers;
extern volatile u16 D_800C4BE4;
extern u16 D_800E79E0;
extern u8 D_8022A996;
extern CardMatrix *D_801969B0;
extern CombatDrawVertex *D_80197178;
extern void *D_800A8204[3];
extern void *D_800C4BB8;
extern u8 D_800E7A0C;
extern void *D_8018FC08;
extern void *D_8018FC0C;
extern u8 D_8023DE3C;
extern void *D_8018FC00[2];
extern u8 D_8023DF0C;
extern s32 D_8023DE40;
extern s32 D_8023DE44;
extern void *g_resource_state_word;
extern void *D_800E8210;
extern u8 D_80186380[];
extern CombatDrawCommand D_8023DF48[];

void *func_00001330(u32 size);
void *func_000016C4(void *p);
void bzero(void *p, s32 n);
void *D_8009DBB8(void *dst, u32 handle);
void *D_8009DD38(u32 handle);
void *func_00070F30(u32 size);
void *resource_dma_read(void *buffer, u32 key);
void *resource_load_decompressed(u32 key);
void *resource_free(void *buffer);
void cutscene_script_load(s32 scenario, s32 mode);
void func_00286620(void);
s32 func_00284288(void);
u8 func_00042c30(void);
void func_002908CC(TitleImageHeader *image);
void cutscene_panel_draw_active(void);
void func_00019e10(void);
void D_8016CD5C(s32 a);
void cutscene_script_free_all(void);
void func_0004ef58(void);
void func_0004ef18(void);
void func_00291104(void);
void func_0028364C(void);
void func_0028DC98(signed short, signed short);
void func_0001a050(void);
u32 osVirtualToPhysical(void *p);
void func_00290410(void);
void guTranslate(CardMatrix *m, f32 x, f32 y, f32 z);
void func_000225d0(void *, float, float, float, float, float, float, float);
void func_0028ED60(void);
void func_0028D0F0(void);
void func_0028F18C(void);
void *func_0002CD70(void *dst, int value, unsigned int size);
u32 func_8007A7E0(const u8 *source);
u32 boot_lzss_decompress(u8 *dst, const u8 *source);
void *resource_alloc(u32 bytes);
s32 event_flag_test(s16 flag);

static void func_0028B504(void);
static void func_0028B7A4(void);
static void func_0028BCB8(u8 first, u8 second);
void func_0028C2A0(u8 mode);
static void func_0028CA1C(s16 scene_id);
static void func_0028CFD8(u8 first, u8 second);

void func_0028a7b0(s32 unused, s32 n, u8 set) {
    u8 i;
    i = n - 1;
    if (set == 1) {
        D_8023E5FF[i / 8] |= 1 << (i % 8);
    } else {
        D_8023E5FF[i / 8] &= ~(1 << (i % 8));
    }
}

s32 func_0028a814(s16 n) {
    return (D_8023E5FF[n / 8] >> (n % 8)) & 1;
}

void func_0028a84c(u8 id, u8 val) {
    s16 i;
    for (i = 0; D_8023DF18[i] != 0xFF; i++) {
        if (D_8023DF18[i] == id) {
            D_8023E5D0[i] = val;
            return;
        }
    }
}

void func_0028a8b8(unsigned char value)
{
    *(unsigned char *)0x8023DF0C = value;
}

s16 func_0028a8c4(s16 id) {
    Date28 *d;
    s16 age;
    if (id == 0xDC) {
        d = &D_8023DEAC;
    } else if (id == 0xDD) {
        d = &D_8023DE84;
    } else if (id < 0x54) {
        d = &D_80196A72;
    } else if (id == 0xB7) {
        d = &D_8023DEF4;
    } else if ((u16)(id - 0x99) < 3) {
        d = &D_8023DC9C[id];
    } else if (id == 0x96) {
        d = &D_8023DF08;
    } else if (id < 0xC8) {
        d = &D_8023DCF8[id];
    } else {
        d = &D_8023DF00;
    }
    age = g_calendar_date - d->year;
    if (d->month * 30 + d->day <= D_80196A32 * 30 + D_80196A33) {
        age++;
    }
    return age;
}

s32 func_0028a9dc(TimeStamp *a, TimeStamp *b) {
    s32 va = a->lo + a->mid * 30 + a->hi * 600;
    s32 vb = b->lo + b->mid * 30 + b->hi * 600;
    return vb < va;
}

/* This local short result preserves KMC's branch form when inlined.
 * The externally defined func_0028a9dc has an int result. */
static inline s16 timestamp_precedes_short(TimeStamp *a, TimeStamp *b) {
    s32 va = a->lo + a->mid * 30 + a->hi * 600;
    s32 vb = b->lo + b->mid * 30 + b->hi * 600;
    if (vb >= va) {
        return 0;
    }
    return 1;
}

static void func_0028aa4c(void) {
    s16 i;
    memcpy_aligned((u8 *)&D_8023DF10 + 2, D_80193678, 4);
    if (*(u8 *)&D_8023DF10 != 0 && D_8023DF10.hi != 0) {
        for (i = 0; i < 0x79; i++) {
            if (timestamp_precedes_short(&D_80197810[i], &D_8023DF10) == 1) {
                D_8023DF16 = i;
                return;
            }
        }
    }
}

TimeStamp *func_0028ab74(u8 index) {
    if (D_8023DF10.hi == 0) {
        D_8023DF16 = -1;
    }
    if (D_8023DF16 == index) {
        return &D_8023DF10;
    }
    if (D_8023DF16 != -1 && D_8023DF16 < index) {
        index--;
    }
    if (D_80197810[index].unk00[0] != 0xFF) {
        return &D_80197810[index];
    }
    return 0;
}

s32 func_0028abfc(s32 id) {
    s16 slot;
    u8 start;

    for (slot = 0; D_8023DF18[slot] != 0xFF; slot++) {
        if (D_8023DF18[slot] == (u8)id) {
            u8 count = D_8023E5D0[slot];
            if (count == 0) {
                return 0;
            }
            count += (u8)-1;
            start = D_8023E5A0[slot];
            count += start;
            return count;
        }
    }
    return 0;
}

s32 func_0028ac88(s32 format, u32 width)
{
    u32 rowBytes;

    if (format == 3) {
        rowBytes = ((width + 3) >> 2) << 4;
    } else if (format == 2) {
        rowBytes = ((width + 3) >> 2) << 3;
    } else if (format != 1) {
        rowBytes = ((width + 15) >> 4) << 3;
    } else {
        rowBytes = ((width + 7) >> 3) << 3;
    }
    return rowBytes;
}

u32 func_0028acdc(s32 format, u32 width)
{
    u32 tileWidth;

    /* Keep the format 3 and 2 tests separate to preserve the shared tail. */
    if (format == 3) {
        tileWidth = ((width + 3) >> 2) << 2;
    } else if (format == 2) {
        tileWidth = ((width + 3) >> 2) << 2;
    } else if (format != 1) {
        tileWidth = ((width + 15) >> 4) << 4;
    } else {
        tileWidth = ((width + 7) >> 3) << 3;
    }
    return tileWidth;
}

void func_0028ad2c(void) {
    u8 *raw;
    g_cutscene_panel_params = func_00001330(sizeof(PanelParameters));
    bzero(g_cutscene_panel_params, sizeof(PanelParameters));
    raw = D_8009DBB8(((void *)0), 0x1890C90);
    g_cutscene_panel_params->field14 = D_8009DD38(*(u32 *)(raw + 0x4C));
    func_000016C4(raw);
    g_cutscene_panel_params->field10 = D_8016FBE0(0x7D, 0, &g_cutscene_panel_params->field00);
    g_cutscene_panel_params->field08 = cutscene_panel_load_resource(&g_cutscene_panel_params->field04);
    g_cutscene_panel_params->field0C = D_8009DD38(0x1885534);
    D_800EA6B0(&g_bgm_sound_channel, 7, 5);
}

void cutscene_panel_scene_init(void)
{
    u32 *keys;

    bzero(D_8023E5D0, 0x2F);
    data_00299e50.field06 = -1;
    data_00299e50.field00 = 0;
    func_00047ee0(0x43, 0);
    func_00047ee0(0x43, 1);
    func_00047ee0(0x43, 2);
    func_0028aa4c();

    g_cutscene_panel_params = func_00070F30(sizeof(PanelParameters));
    bzero(g_cutscene_panel_params, sizeof(PanelParameters));
    keys = resource_dma_read(0, 0x01890C90);
    g_cutscene_panel_params->field14 = resource_load_decompressed(keys[19]);
    resource_free((u8 *)keys);

    g_cutscene_panel_params->field10 = func_8016FBE0(0x7D, 0, &g_cutscene_panel_params->field00);
    g_cutscene_panel_params->field08 = cutscene_panel_load_resource(&g_cutscene_panel_params->field04);
    g_cutscene_panel_params->field0C = resource_load_decompressed(0x01885534);
    func_800EA6B0(&g_bgm_sound_channel, 7, 5);
    D_8023DE38 = 0;

    g_cutscene_scene_manager = func_00070F30(0x1CB8);
    bzero(g_cutscene_scene_manager, 0x1CB8);
    cutscene_script_load(D_8022A994, 0);
    if (D_8018F1A4 != 0) {
        func_00286620();
    }
    D_8022A990 = 0;
    func_00284288();
}

void cutscene_panel_scene_draw(void)
{
    {
        /* The indexed pool expressions preserve the folded load registers. */
        volatile CardGraphics *graphics = g_active_frame_buffers;

        D_8022A996 = D_800A81F0;
        D_801969B0 = &graphics->matrices[D_800C4BE4];
        D_80197178 = &graphics->vertices[D_800E79E0];
    }

    if (func_00042c30() != 0) {
        func_0028B504();
        func_0028B7A4();
    } else {
        PanelParameters *parameters = g_cutscene_panel_params;

        if (parameters->field66 != 2 && parameters->field14 != 0) {
            func_002908CC(parameters->field14);
        }
    }
    cutscene_panel_draw_active();

    {
        CardGraphics *graphics = g_active_frame_buffers;
        u16 matrixCount = D_800C4BE4;
        u16 vertexCount;

        D_800C4BE4 = matrixCount + (D_801969B0 - (graphics->matrices + matrixCount));
        vertexCount = D_800E79E0;
        D_800E79E0 = vertexCount + (D_80197178 - (graphics->vertices + vertexCount));
    }
}

inline void func_0028b088(void) {
    func_00019e10();
    func_00019eb0(D_800A8204, 3);
    D_800C4BB8 = D_800A8204[0];
    func_00019e10();
    D_8016CD5C(0);
    D_800E7A0C = 1;
}

void cutscene_panel_scene_cleanup(void)
{
    cutscene_panel_free_slot(-1);
    cutscene_script_free_all();
    func_0004ef58();
    func_0004ef18();

    resource_free((u8 *)g_cutscene_scene_manager);
    g_cutscene_scene_manager = 0;

    resource_free(g_cutscene_panel_params->field14);
    resource_free(g_cutscene_panel_params->field10);
    resource_free(g_cutscene_panel_params->field08);
    resource_free(g_cutscene_panel_params->field0C);
    resource_free((u8 *)g_cutscene_panel_params);

    func_80079618(-0x11);
    func_00291104();
    func_0028364C();
    resource_free(D_8018FC08);
    resource_free(D_8018FC0C);
}

void panel_list_clear(void) {
    Panel *n;
    Panel *cur;
    if (g_panel_list != ((void *)0)) {
        n = g_panel_list->link04;
        while (n != ((void *)0)) {
            cur = n;
            if (cur->content != ((void *)0)) {
                func_000016C4(cur->content);
            }
            n = cur->link04;
            func_000016C4(cur);
        }
        g_panel_list->count = 0;
        g_panel_list->link04 = ((void *)0);
    }
}

void func_0028B218(void) {
    func_00019e10();
    func_00019eb0(D_8018FC00, 2);
    func_00019e10();
    D_8016CD5C(1);
    D_800E7A0C = 0;
    D_8023DE3C = 0;
}

void func_0028B264(void) {
    func_00019e10();
    func_00019eb0(D_8018FC00, 2);
    func_00019e10();
    D_8016CD5C(1);
    D_800E7A0C = 0;
    D_8023DE3C = 0;
    func_000016C4(g_cutscene_panel_params->field14);
    g_cutscene_panel_params->field14 = ((void *)0);
    g_cutscene_panel_position_state = func_00001330(0x248);
    bzero(g_cutscene_panel_position_state, 0x248);
    D_8023DE40 = 0x34;
    D_8023DE44 = 0x36;
    func_0028CA1C(D_8023DF0C);
    func_0028BCB8(((u8 *)g_cutscene_panel_position_state)[0x244], ((u8 *)g_cutscene_panel_position_state)[0x245]);
    func_0028CFD8(((u8 *)g_cutscene_panel_position_state)[0x244], ((u8 *)g_cutscene_panel_position_state)[0x245]);
    func_0028DC98(((u8 *)g_cutscene_panel_position_state)[0x244], ((u8 *)g_cutscene_panel_position_state)[0x245]);
}

void func_0028B348(void) {
    void **t;
    s32 i;
    u8 *raw;
    func_0028b088();
    func_0001a050();
    for (i = 0; i < 50; i++) {
        if (((void **)g_cutscene_panel_position_state)[i] != ((void *)0)) {
            func_000016C4((*(void * *)((u8 *)(((void **)g_cutscene_panel_position_state)[i]) + (0x30))));
            func_000016C4(((void **)g_cutscene_panel_position_state)[i]);
        }
    }
    for (i = 0; i < 10; i++) {
        func_000016C4((*(void * *)((u8 *)g_cutscene_panel_position_state + i * 4 + (0x208))));
    }
    for (i = 0; i < 10; i++) {
        if ((*(void * *)((u8 *)g_cutscene_panel_position_state + i * 4 + (0x168))) != ((void *)0)) {
            func_000016C4((*(void * *)((u8 *)g_cutscene_panel_position_state + i * 4 + (0x168))));
        }
    }
    for (i = 0; i < 40; i++) {
        if ((*(void * *)((u8 *)g_cutscene_panel_position_state + i * 4 + (0xC8))) != ((void *)0)) {
            func_000016C4((*(void * *)((u8 *)g_cutscene_panel_position_state + i * 4 + (0xC8))));
        }
    }
    for (i = 0; i < 10; i++) {
        if ((*(void * *)((u8 *)g_cutscene_panel_position_state + i * 4 + (0x190))) != ((void *)0)) {
            func_000016C4((*(void * *)((u8 *)g_cutscene_panel_position_state + i * 4 + (0x190))));
        }
    }
    func_000016C4(g_cutscene_panel_position_state);
    g_cutscene_panel_position_state = ((void *)0);
    raw = D_8009DBB8(((void *)0), 0x1890C90);
    g_cutscene_panel_params->field14 = D_8009DD38(*(u32 *)(raw + 0x4C));
    func_000016C4(raw);
}

static void func_0028B504(void) {
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (u32)(0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (u32)(0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE3000A01); _g->second = (u32)(0x300000); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (u32)(0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE200001C); _g->second = (u32)(0); };
    if (g_resource_state_word != ((void *)0)) {
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xFE000000); _g->second = (u32)((u32)g_resource_state_word - 0x80000000); };
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xFF10027F); _g->second = (u32)((u32)g_resource_state_word - 0x80000000); };
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xF7000000); _g->second = (u32)(0xFFFCFFFC); };
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (u32)(0); };
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xDE000000); _g->second = (u32)(D_80186380); };
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (u32)(0); };
    }
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xFF10027F); _g->second = (u32)(osVirtualToPhysical(D_800E8210)); };
    if (D_8023DE3C < 2) {
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xF7000000); _g->second = (u32)(0x10001); };
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (u32)(0); };
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xDE000000); _g->second = (u32)(D_80186380); };
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (u32)(0); };
    }
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (u32)(0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (u32)(0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE3000A01); _g->second = (u32)(0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (u32)(0); };
    if (D_8023DE3C < 5) {
        D_8023DE3C++;
    }
}

void func_0028B788(void) {
    func_00290410();
}

static void func_0028B7A4(void) {
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; };
    func_000225d0(D_801969B0, -160.0f, 160.0f, -120.0f, 120.0f, -1000.0f, 2000.0f, 1.0f);
    {
        CombatDrawCommand *_g = g_display_list_cursor++;
        _g->first = 0xDA380007;
        _g->second = (u32)D_801969B0++;
    }
    guTranslate(D_801969B0, 0.0f, 0.0f, 0.0f);
    {
        CombatDrawCommand *_g = g_display_list_cursor++;
        _g->first = 0xDA380003;
        _g->second = (u32)D_801969B0++;
    }
    if (((u8 *)g_cutscene_panel_position_state)[0x238] == 0) {
        func_0028ED60();
        func_0028C2A0(0);
        func_0028D0F0();
        func_0028F18C();
    }
}

void func_0028B8D8(u8 direction, u8 flags, u8 point, u8 cell, CutscenePathPoints *path) {
    CutscenePointOffsets offsets = point_offsets.values;
    s32 index = flags & 7;

    path->points[point].x = path->columns[cell] * 60;
    path->points[point].y = path->rows[cell] * 72;
    if (flags & 8) {
        switch (direction) {
        case 0xA0: path->points[point].y += 18; break;
        case 0xB0: path->points[point].x += 18; break;
        case 0xC0: path->points[point].x -= 18; break;
        case 0xD0: path->points[point].y -= 18; break;
        }
    }
    switch (direction) {
    case 0xA0:
        path->points[point].x += *(u8 *)((u32)index + (u32)offsets.offsets);
        break;
    case 0xB0:
        path->points[point].y += 8 + *(u8 *)((u32)index + (u32)offsets.offsets);
        break;
    case 0xC0:
        path->points[point].x += 60;
        path->points[point].y += 8 + *(u8 *)((u32)index + (u32)offsets.offsets);
        break;
    case 0xD0:
        path->points[point].x += *(u8 *)((u32)index + (u32)offsets.offsets);
        path->points[point].y += 72;
        break;
    }
}

void func_0028BAA0(u8 first, u8 second, u8 point, u8 cell, CutscenePathPoints *path) {
    add_turn_point(first, second, point, cell, path);
}

s32 func_0028BB94(s32 a, s32 b) {
    switch (b & 0xF0) {
        case 0xA0:
            return (a & 0xF0) != 0xD0;
        case 0xB0:
            return (a & 0xF0) != 0xC0;
        case 0xC0:
            return (a & 0xF0) != 0xB0;
        case 0xD0:
            return (a & 0xF0) != 0xA0;
    }
    return 1;
}

void func_0028BC14(u8 kind, Box28 *p) {
    p->x0 = p->col * 60 + 12;
    p->y0 = p->row * 72 + 10;
    if (kind == 0xA0) {
        p->x1 = p->col * 60 + 0x30;
        p->y1 = p->row * 72 + 0x3A;
    } else {
        p->x1 = p->col * 60 + 0x2C;
        p->y1 = p->row * 72 + 0x3E;
    }
}

static inline u8 is_turn(u8 first, u8 second) {
    switch (second & 0xF0) {
    case 0xA0:
        if ((first & 0xF0) == 0xD0) {
            return 0;
        }
        return 1;
    case 0xB0:
        if ((first & 0xF0) == 0xC0) {
            return 0;
        }
        return 1;
    case 0xC0:
        if ((first & 0xF0) == 0xB0) {
            return 0;
        }
        return 1;
    case 0xD0:
        if ((first & 0xF0) == 0xA0) {
            return 0;
        }
        return 1;
    default:
        return 1;
    }
}

static void func_0028BCB8(u8 first, u8 second) {
    u16 slot;

    for (slot = 0; slot < 40; slot++) {
        CutscenePathPoints *path = (CutscenePathPoints *)g_cutscene_panel_position_state->subjects[slot + 50];
        u16 cell;
        u8 point;
        u8 from, to;

        if (!path) {
            continue;
        }
        func_0002CD70(path, 0xFF, 0x40);
        from = path->first_directions[0];
        if ((from & 0xF) == 0xF) {
            path->points[0].x = path->columns[0] * 60 + 12;
            path->points[0].y = path->rows[0] * 72 + 10;
            if ((from & 0xF0) == 0xA0) {
                path->points[1].x = path->columns[0] * 60 + 48;
                path->points[1].y = path->rows[0] * 72 + 58;
            } else {
                path->points[1].x = path->columns[0] * 60 + 44;
                path->points[1].y = path->rows[0] * 72 + 62;
            }
            continue;
        }
        func_0028B8D8(from & 0xF0, from & 0xF, 0, 0, path);
        point = 1;
        for (cell = 0; cell < 16; cell++) {
            from = path->first_directions[cell];
            to = path->second_directions[cell];
            if (is_turn(from, to) == 1) {
                add_turn_point(from, to, point, cell, path);
                point++;
            }
            if (*(u8 *)((u32)path + (u32)cell + 0x41) == 0) {
                break;
            }
        }
        func_0028B8D8(to & 0xF0, to & 0xF, point, cell, path);
    }
}

void func_0028BFE8(void) {
    CombatDrawCommand *g = g_display_list_cursor++;
    g->first = 0xDE000000;
    g->second = (u32)D_8023DF48;
}

static inline u8 Lookup28(u8 id) {
    s16 i;
    u8 v;
    for (i = 0; D_8023DF18[i] != 0xFF; i++) {
        if (D_8023DF18[i] == id) {
            v = D_8023E5D0[i];
            if (v == 0) {
                return 0;
            }
            return D_8023E5A0[i] + (u8)(v - 1);
        }
    }
    return 0;
}

static void func_0028C014(void) {
    u8 gone[50];
    u8 *m;
    s32 i;
    s32 j;
    s32 k;
    u16 r;
    bzero(gone, 50);
    for (i = 0; i < 50; i++) {
        m = ((u8 **)g_cutscene_panel_position_state)[i];
        if (m != ((void *)0) && Lookup28(m[0x2D]) == 0) {
            gone[i] = (*(u16 *)((u8 *)(m) + (0x2C)));
        }
    }
    for (i = 0; i < 50; i++) {
        m = ((u8 **)g_cutscene_panel_position_state)[i];
        if (m == ((void *)0)) {
            continue;
        }
        for (j = 0; j < m[7]; j++) {
            if (gone[i]) {
                func_000016C4(((void **)g_cutscene_panel_position_state)[m[8 + j] + 50]);
                ((void **)g_cutscene_panel_position_state)[m[8 + j] + 50] = ((void *)0);
            }
            r = (*(u16 *)((u8 *)(m) + (0x14 + j * 2)));
            if (r & 0xFF) {
                u8 t = r;
                for (k = 0; k < 50; k++) {
                    if (gone[k] == t) {
                        func_000016C4(((void **)g_cutscene_panel_position_state)[m[8 + j] + 50]);
                        ((void **)g_cutscene_panel_position_state)[m[8 + j] + 50] = ((void *)0);
                    }
                }
            }
        }
        if (gone[i]) {
            func_000016C4(((void **)g_cutscene_panel_position_state)[i]);
            ((void **)g_cutscene_panel_position_state)[i] = ((void *)0);
        }
    }
}

#define PATH_COLOR(rgb, alpha) { \
    u32 color = (rgb); \
    CombatDrawCommand *command = g_display_list_cursor++; \
    command->first = prim_cmd; \
    command->second = color | (alpha); \
}
#define TILE_WORD(hi, lo) \
    { \
        u32 high = (hi); \
        u32 low = (lo); \
        CombatDrawCommand *out = g_display_list_cursor++; \
        out->first = high; \
        out->second = low; \
    }
#define EMIT COMBAT_DRAW_PAIR
#define SYNC() EMIT(0xE7000000, 0)
#define PALETTE(address) \
    { \
        display_list->second = (u32)D_8023DF48; \
        TILE_WORD(0xFD100000, (u32)(address)); \
        TILE_WORD(0xE8000000, 0); \
        TILE_WORD(0xF5000100, 0x07000000); \
        TILE_WORD(0xE6000000, 0); \
        EMIT(0xF0000000, 0x0703C000); \
        SYNC(); \
    }
#define PATH_LOAD_BLOCK(pitch, width) \
    { \
        CombatDrawCommand *packet = g_display_list_cursor++; \
        s32 columns; \
        s32 last_texel, numerator, words, denominator; \
        u32 packed; \
        packet->first = 0xF3000000; \
        words = (pitch) / 16; \
        numerator = words > 0 ? (pitch) / 16 + 2047 : 2048; \
        columns = (s16)(width); \
        last_texel = columns - 1; \
        packed = COMBAT_DRAW_FIELD(last_texel < 2047 ? last_texel : 2047, 12, 12) | 0x07000000U; \
        denominator = columns / 16; \
        if (denominator > 0) \
            packet->second = packed | COMBAT_DRAW_FIELD(numerator / (columns / 16), 0, 12); \
        else \
            packet->second = packed | COMBAT_DRAW_FIELD(numerator, 0, 12); \
    }
#define TILE(p, w, h, flags) \
    { \
        TILE_WORD(0xFD500000, (u32)(p)); \
        EMIT(0xF5500000, 0x07000000 | (flags)); \
        EMIT(0xE6000000, 0); \
        PATH_LOAD_BLOCK((s16)(w), (w)); \
        SYNC(); \
        TILE_WORD(0xF5400000 | COMBAT_DRAW_FIELD(((((s16)(w)) >> 1) + 7) >> 3, 9, 9), (flags)); \
        TILE_WORD(0xF2000000, COMBAT_DRAW_FIELD((((s16)(w)) - 1) * 4, 12, 12) | \
                                  COMBAT_DRAW_FIELD(((h) - 1) * 4, 0, 12)); \
    }
#define DRAW_SEGMENT(x0, y0, x1, y1, step) \
    { \
        COMBAT_DRAW_PAIR(pipe_sync, 0); \
        COMBAT_DRAW_PAIR((CUTSCENE_RECT_FIELD(x1, 12) | 0xE4000000) | CUTSCENE_RECT_FIELD(y1, 0), \
                         CUTSCENE_RECT_FIELD(x0, 12) | CUTSCENE_RECT_FIELD(y0, 0)); \
        COMBAT_DRAW_PAIR(0xE1000000, \
                         COMBAT_DRAW_FIELD(-CUTSCENE_RECT_ORIGIN(x0, (s16)(x0), step), 16, 16) | \
                             COMBAT_DRAW_FIELD(-CUTSCENE_RECT_ORIGIN(y0, y0, step), 0, 16)); \
        COMBAT_DRAW_PAIR(0xF1000000, 0x04000400); \
        COMBAT_DRAW_PAIR(pipe_sync, 0); \
    }

void func_0028C2A0(u8 mode)
{
    CombatDrawCommand *display_list;
    s16 inset = 4;
    PanelPositionState *state = g_cutscene_panel_position_state;
    TitleImageHeader *image = (TitleImageHeader *)state->subjects[0x208 / 4];
    /* Reuse the pitch as the point index to keep the KMC register allocation. */
    s16 pitch_or_point;
    u32 groups;
    u16 cols;
    u32 rows;
    u8 *pixels, *lookup;
    u16 pass;
    s16 slot;
    s32 origin_x, origin_y;
    u32 sentinel;
    u32 pipe_sync;
    u32 prim_cmd;

    cols = image->width;
    rows = image->height;
    pixels = image->pixels;
    display_list = g_display_list_cursor++;
    display_list->first = 0xDE000000;

    groups = (cols + 15U) >> 4;
    pitch_or_point = groups << 3;
    lookup = pixels + ((s16)pitch_or_point) * rows;
    PALETTE(lookup);
    TILE(pixels, pitch_or_point, 4, 0x4010);
    SYNC();
    origin_x = ((u8 *)g_cutscene_panel_position_state)[0x244] * 60 - D_8023DE40;
    origin_y = ((u8 *)g_cutscene_panel_position_state)[0x245] * 72 - D_8023DE44;
    pass = 0;
    sentinel = 0xFFFF;
    pipe_sync = 0xE7000000;
    prim_cmd = 0xFA000000;
    while ((s16)pass < 2) {
        s32 seg_inset, end_inset;
        if ((s16)pass == 1)
            inset = 0;
        seg_inset = inset;
        end_inset = seg_inset + 4;
        for (slot = 0; slot < 40; ++slot) {
            PathRecord *path = (PathRecord *)g_cutscene_panel_position_state->subjects[50 + slot];
            if (path == 0)
                continue;
            if (mode == 1) {
                if ((path->view.data.first_directions[0] & 15) != 15)
                    continue;
            } else {
                if ((path->view.data.first_directions[0] & 15) == 15)
                    continue;
            }
            for (pitch_or_point = 0; pitch_or_point < 16; pitch_or_point++) {
                u32 ax, ay, bx, by;
                s32 left, right, top, bottom;
                s32 pass_num = (s16)pass;
                ax = path->view.points[pitch_or_point].x;
                if (ax == sentinel)
                    break;
                bx = path->view.points[pitch_or_point + 1].x;
                if (bx == sentinel)
                    break;
                if (bx < ax) {
                    right = ax;
                    bottom = path->view.points[pitch_or_point].y;
                    left = bx;
                    top = path->view.points[pitch_or_point + 1].y;
                } else {
                    ay = path->view.points[pitch_or_point].y;
                    by = path->view.points[pitch_or_point + 1].y;
                    if (by < ay) {
                        right = ax;
                        bottom = ay;
                        left = bx;
                        top = by;
                    } else {
                        left = ax;
                        top = ay;
                        right = bx;
                        bottom = by;
                    }
                }
                left = left - origin_x + seg_inset;
                top = top - origin_y + seg_inset;
                right = right - origin_x + end_inset;
                bottom = bottom - origin_y + end_inset;
                if (left > 640) continue;
                if (top > 480) continue;
                if (right < 0) continue;
                if (bottom < 0) continue;
                if (left < 0)
                    left = -1;
                if (top < 0)
                    top = -1;
                if (right > 640)
                    right = 641;
                if (bottom > 480)
                    bottom = 481;
                EMIT(pipe_sync, 0);
                if (pass_num == 0) {
                    EMIT(prim_cmd, path->alpha);
                } else {
                    switch (path->style) {
                    case 2:
                        PATH_COLOR(0xB4000000, path->alpha);
                        break;
                    case 3:
                        PATH_COLOR(0x0062C800, path->alpha);
                        break;
                    default:
                        PATH_COLOR(0xB4B4B400, path->alpha);
                        break;
                    }
                }
                if ((left + 4 == right) & (pass_num == 0))
                    bottom -= 4;
                DRAW_SEGMENT(left * 4 + 2, top * 4, right * 4 + 2, bottom * 4, 1024);
            }
        }
        ++pass;
    }
    SYNC();
}

static void func_0028CA1C(s16 scene_id) {
    u32 *archive;
    u8 *buffer;
    u16 *cursor;
    s32 slot, entry;
    s32 point_count;
    u8 id;
    u16 flags = 0;

    archive = resource_dma_read(0, 0x01A8E8FE);
    for (entry = 0; entry < 10; entry++) {
        u8 *image;
        buffer = resource_dma_read(0, archive[entry + 1]);
        image = resource_alloc(func_8007A7E0(buffer));
        g_cutscene_panel_position_state->subjects[0x208 / 4 + entry] = (PanelSubject *)image;
        boot_lzss_decompress(image, buffer);
        resource_free(buffer);
    }

    buffer = resource_dma_read(0, archive[0]);
    resource_free(archive);
    archive = (u32 *)buffer;
    buffer = resource_alloc(func_8007A7E0((u8 *)archive));
    boot_lzss_decompress(buffer, (u8 *)archive);
    resource_free(archive);
    cursor = (u16 *)(buffer + (((u16 *)buffer)[0] & 0xFFFE));
    for (id = 0; id < 47; id++) {
        D_8023E5A0[id] = *cursor++;
    }
    cursor = (u16 *)(buffer + (((u16 *)buffer)[scene_id + 1] & 0xFFFE));
    ((u8 *)g_cutscene_panel_position_state)[0x240] = *cursor++;
    ((u8 *)g_cutscene_panel_position_state)[0x241] = *cursor++;
    ((u8 *)g_cutscene_panel_position_state)[0x242] = *cursor++;
    ((u8 *)g_cutscene_panel_position_state)[0x243] = *cursor++;
    ((u8 *)g_cutscene_panel_position_state)[0x244] = *cursor++;
    ((u8 *)g_cutscene_panel_position_state)[0x245] = *cursor++;
    *(s32 *)((u8 *)g_cutscene_panel_position_state + 0x230) = (((u8 *)g_cutscene_panel_position_state)[0x244] + 5) * 60;
    *(s32 *)((u8 *)g_cutscene_panel_position_state + 0x234) = (((u8 *)g_cutscene_panel_position_state)[0x245] + 3) * 72;
    cursor++;

    slot = 0;
    do {
        PanelSpriteSubject *sprite = resource_alloc(sizeof(PanelSpriteSubject));
        PanelSubject *subject;
        g_cutscene_panel_position_state->subjects[slot] = (PanelSubject *)sprite;
        subject = &sprite->subject;
        subject->pad00[1] = 255;
        subject->pad00[4] = *cursor++;
        subject->pad00[5] = *cursor++;
        subject->field2C = *cursor++;
        subject->pad00[6] = *cursor++;
        subject->pad00[0] = (*cursor++ >> 12) & 7;
        subject->pad00[2] = *cursor++;
        subject->pad00[3] = *cursor++;
        subject->pad00[7] = *cursor++;
        func_0002CD70(subject->pad00 + 8, 255, 12);
        func_0002CD70(subject->pad00 + 20, 255, 24);
        sprite->sprite = 0;
        sprite->pixels = 0;
        for (entry = 0; entry < subject->pad00[7]; entry++) {
            subject->pad00[8 + entry] = *cursor++;
            ((u16 *)(subject->pad00 + 20))[entry] = *cursor++;
        }
        if (*cursor == 0xFFFE) {
            break;
        }
        slot++;
    } while (slot < 50);
    cursor++;

    slot = 0;
    do {
        u8 *path;
        g_cutscene_panel_position_state->subjects[50 + slot] = (PanelSubject *)(path = resource_alloc(0x82));
        path[0x80] = 255;
        entry = *cursor++;
        path[0x81] = entry >> 8;
        point_count = (u8)*cursor++;
        entry = 0;
        func_0002CD70(((CutscenePathPoints *)path)->columns, 255, 16);
        func_0002CD70(((CutscenePathPoints *)path)->rows, 255, 16);
        func_0002CD70(((CutscenePathPoints *)path)->first_directions, 0, 16);
        func_0002CD70(((CutscenePathPoints *)path)->second_directions, 0, 16);
        for (; entry < point_count; entry++) {
            u8 *point = entry + path;
            point[0x60] = *cursor++;
            point[0x70] = *cursor++;
            point[0x40] = *cursor;
            if (entry == 0) {
                flags = *cursor;
            }
            cursor++;
            point[0x50] = *cursor++;
        }
        if ((flags & 0x100) && !event_flag_test(12)) {
            resource_free(g_cutscene_panel_position_state->subjects[50 + slot]);
            g_cutscene_panel_position_state->subjects[50 + slot] = 0;
        }
        if (*cursor == 0xFFFD) {
            break;
        }
        slot++;
    } while (slot < 40);
    cursor++;

    slot = 0;
    do {
        u8 *area = resource_alloc(10);
        g_cutscene_panel_position_state->subjects[90 + slot] = (PanelSubject *)area;
        area[9] = 255;
        area[0] = *cursor++;
        area[1] = *cursor++;
        area[2] = *cursor++;
        area[3] = *cursor++;
        area[8] = (*cursor++ >> 12) & 7;
        if (*cursor == 0xFFFA) {
            break;
        }
        slot++;
    } while (slot < 10);
    cursor++;

    entry = 0;
    do {
        u8 *marker;
        g_cutscene_panel_position_state->subjects[100 + entry] = resource_alloc(0x65);
        marker = (u8 *)g_cutscene_panel_position_state->subjects[100 + entry];
        bzero(marker, 0x65);
        marker[0x64] = 255;
        for (slot = 0; slot < 20; slot++) {
            marker[slot] = *cursor++;
            marker[20 + slot] = *cursor++;
            marker[80 + slot] = *cursor++;
            if (marker[80 + slot] == 0) {
                if (!slot) {
                    resource_free(g_cutscene_panel_position_state->subjects[100 + entry]);
                    g_cutscene_panel_position_state->subjects[100 + entry] = 0;
                }
                break;
            }
        }
        if (*cursor == 0xFFFC) {
            break;
        }
        entry++;
    } while (entry < 10);

    resource_free(buffer);
    func_0028C014();
}

static void func_0028CFD8(u8 first, u8 second) {
    s32 slot;

    for (slot = 0; slot < 50; slot++) {
        PanelSpriteSubject *record = (PanelSpriteSubject *)g_cutscene_panel_position_state->subjects[slot];
        if (record && !record->sprite) {
            u16 original = record->subject.field2C;
            s32 classId = original;
            u8 variant;
            if (classId == 0xDC) {
                classId = 0x6D;
            }
            if (classId == 0xDD) {
                classId = 0x63;
            }
            if (original == 0x51 && g_player_character_records[1].record.primary_class_id == 0x53) {
                classId = 0x53;
            }
            variant = record->subject.pad00[6];
            if (classId == 0x86) {
                variant = event_flag_test(13);
            }
            if (classId == 0x71) {
                variant = event_flag_test(14);
            }
            record->sprite = class_load_sprite(classId, variant, &record->pixels);
        }
    }
}
