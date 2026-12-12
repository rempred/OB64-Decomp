#include "game/scenario_1a9290.h"
#include "game/stage_map_camera.h"
#include "game/panel_constructor.h"
#include "game/indexed_record_lookup.h"
/* Keep the alternate header declarations separate. The code uses the shared character records. */
#define D_801971F2 scenario_item_groups
#define g_player_character_records scenario_item_characters
#include "game/scenario_item_views.h"
#undef g_player_character_records
#undef D_801971F2
#include "game/map_unit.h"
#include "common/bcopy.h"
#include "game/cutscene_panels.h"
#include "game/ovl09_draw.h"
#include "game/scenario_loader_draw.h"
#include "game/rect_0015f964.h"
#include "game/unit_record_lookup.h"
#include "game/combat_draw_commands.h"
#include "game/character_display_records.h"
#include "game/boot_command_stream.h"
#include "game/character_record.h"
#include "game/army_records.h"
#include "game/stage_map_draw.h"
#include "common/types.h"
#include "game/unit_cleanup.h"
#include "game/runtime_unit_source.h"
#include "game/route_record.h"

typedef float f32;

typedef double f64;

typedef struct {
    f32 field00;
    u8 pad04[0x10];
    f32 eye_x, field18, eye_z, target_x, field24, target_z;
} ScenarioCamera;

typedef struct { f32 x, y, z; } ScenarioPoint;

typedef struct { u16 field00, field02; } ScenarioInput;

typedef struct {
    u16 next;
    u8 unk02[2];
    s32 w4;
    s32 w8;
    s32 wC;
    s16 h10;
    u8 unk12[0x66];
} Blk78;

typedef struct {
    s16 x;
    s16 y;
    s16 z;
    u16 flag;
    s16 s;
    s16 t;
    u8 rgba[4];
} Vtx514;

typedef struct {
    u8 count;
    u8 pad01;
    u16 flags[32];
} ScenarioChoices;

typedef struct RuntimeUnit RuntimeUnit;

static u32 D_8021E194 = 0;
static u8 D_8021E198[20] = { 0 };
static u8 D_8021E1AC[21] = { 2, 2, 3, 4, 1, 2, 2, 10, 4, 3, 4, 3, 4, 3, 4, 3, 4, 3, 4, 3, 4 };
static u8 D_8021E1C4[21] = { 6, 5, 4, 4, 4, 4, 5, 4, 4, 5, 6, 5, 4, 5, 6, 5, 4, 5, 6, 5, 4 };
static u8 D_8021E1D9 = 0;
static u8 D_8021E1DA = 255;
static u8 D_8021E1DB = 0;
static u8 D_8021E1DC = 0;
static u8 D_8021E1DD = 0;
static u8 D_8021E1DE = 0;
static u8 D_8021E1DF = 0;
static u8 D_8021E1E0 = 1;
static u8 D_8021E1E1 = 0;
static u8 D_8021E1E2 = 0;
static u8 D_8021E1E3 = 0;
static u8 D_8021E1E4 = 0;
static u8 D_8021E1E5 = 0;
static u8 D_8021E1E6 = 255;
static u8 D_8021E1E7 = 0;
static u8 D_8021E1E8 = 0;
static u8 D_8021E1E9 = 0;
static u8 D_8021E1EA = 0;
static u8 dataPadding[4] = { 0 };

extern ScenarioCamera *D_8018F58C;
extern ScenarioInput *D_801F0CA0;
extern u16 *D_800C4BDC;
extern u16 *D_800C4C4C;
/* Adjacent window slots retain indexed aliasing during list updates. */
Panel *D_8021E388[6];
extern u8 D_8021E3C0[];
extern u8 D_8021E3AB[];
u8 D_8021E3C3;
u8 D_8021E3C8;
u8 D_8021E3BF;
u8 D_8021E3BE;
u8 D_8021E369;
u8 D_8021E368;
u8 D_8021E3BC;
u8 D_8021E3BD;
s32 D_8021E3B4;
s32 D_8021E3B8;
s32 D_8021E3C4;
s32 D_8021E364;
void *D_8021E36C;
extern s16 D_8021E360;
extern s32 D_801F3618;
extern s32 D_801ED5B0;
extern s32 D_801F0B94;
extern s32 D_801F0B98;
extern s32 D_801F3658;
extern s32 D_80214F4C;
extern u8 D_80214F50;
extern u8 D_8018F481;
extern u8 D_8019EE40;
extern u8 D_80214F68;
extern u8 D_80214ED9[1];
extern u8 D_80214ECB[1];
extern u16 D_80214EC0;
extern u16 g_player_soldier_hp_table[];
static const f64 D_8021E1F0;
static const f64 D_8021E1F8;
static const f64 D_8021E200;
Blk78 *D_8021E3CC;
u8 *D_8021E3D0;
extern u8 D_8021DF60[];
extern s16 D_8021E3A6;
extern u8 D_801969BA[][11];
extern u8 D_80213648[];
extern u8 D_80210AA8[];
extern u8 D_80210A20[];
extern u8 D_80210258[];
extern u8 D_80211530[];
extern u8 D_80211558[];
extern u8 D_80211578[];
extern u8 D_802115A0[];
extern u8 D_80211BC8[];
extern u8 D_80212318[];
extern u8 D_80211DD0[];
extern u8 D_8021DF68[];
extern u8 D_8021DF78[];
extern void *D_80213108[];
extern void *D_8021311C[];
extern void *D_80213130[];
u16 D_8021E370[1];
u16 D_8021E372[1];
extern void *D_801ED41C;
extern void *D_801ED420;
extern u8 D_8021E248[];
extern s16 D_8021E3B0;
extern s32 D_801F0DE0;
extern u8 D_80210298[];
extern u8 D_80210DA8[];
extern u8 D_8021DF80[];
extern u8 D_8021DF94[];
extern u8 D_8021DFA0[];
extern u8 D_8021DFBC[];
extern u8 D_8021DFCC[];
extern u8 D_8021DFD8[];
extern u8 D_8021DFE8[];
extern u8 D_8021DFF0[];
extern u8 D_8021DFF8[];
extern u8 D_8021E000[];
extern u8 D_8021E008[];
extern u8 D_8021E010[];
extern u8 D_8021E018[];
extern u8 D_8021E024[];
extern u8 D_8021E030[];
extern u16 D_8019532C[];
extern u8 D_80195480[];
u8 D_8021E383;
u8 D_8021E384;
u8 D_8021E385;
u8 D_8021E386;
u8 D_8021E3E0;
extern void *D_801EB294;
extern void *D_801EB298;
extern void *D_801EB29C;
extern void *D_801EB2A0;
extern void *D_801EB2A4;
extern void *D_801EB2A8;
extern u8 D_80195560_copy[][0x34];
extern s8 *D_801ED430;
extern signed char *D_801ED434;
extern signed char *D_801ED438;
s32 D_8021E374;
s32 D_8021E378;
extern Panel *D_801EB280;
extern s8 D_8021E31C[];
extern void *D_801F3614;
extern u16 D_801F0B50;
extern char *D_801ED428;
extern signed char *D_801ED42C;
extern Panel *D_801EB284;
extern ScenarioChoices D_801F0FE2;
extern u16 D_801F0FE4[];
extern u8 D_801F1024[];
extern u8 D_80196A38[];
extern ScenarioInventory g_equipment_inventory[];
extern u16 D_801F4020;
extern s8 D_801F0BC0;
extern u8 D_801F0BD1;
extern u8 D_801F1004[];
extern u8 D_801F1014[];
extern s32 D_801F0DE8[];
extern void *D_801EB2AC[];
extern void *D_801EB2B0;
extern void *D_801EB2B4;
extern void *D_801EB2B8;
extern void *D_801EB2BC;
extern void *D_801EB2C0[];
extern float D_801F4014[];
extern float D_801F4018[];
extern float D_801F3628[];
extern float D_801F3688[];
extern float D_801F362C[];
extern float D_801F368C[];
extern float D_801F0DB8[];
extern float D_801F0DBC;
extern float D_801F0DC0;
extern float D_801F0DC4;
extern float D_801F3640[];
extern float D_801F36A8[];
extern float D_801F3A50[];
extern u8 D_8021E03C[][3];
extern u8 D_8021E03D[][3];
extern u8 D_8021E03E[][3];
extern u8 D_8021E108[][20];
extern u8 D_801F365D;
extern u8 D_801969B9[][11];
u8 D_8021E37E;
u16 D_8021E37C;
extern u8 D_801F0FE1;
extern u8 D_801F0FDF;
extern u8 D_801F0FE0;
extern u8 D_80210219;
u8 D_8021E382;
extern u8 D_801F105A[];
u16 D_8021E380;
extern const double D_8021E320;
extern const double D_8021E328;

void D_802187A0(Panel *panel, s32 slot);
void func_8021741C(void);
void func_80217458(void);
void func_80217488(Panel *, s32);
void func_8020CDA0(s32);
void func_8020DDD0(ScenarioCursor *);
void *func_800712C4(void *);
void func_8017C384(struct Panel *);
void func_8021997C(Panel *, s16, s16, s16, s32);
s32 func_8016B738(s32);
u8 func_00045440(s32 item);
s32 func_801FE190(u8);
s32 func_801DA228(void *);
s32 func_8009C7CC(void);
u8 func_801E027C(s32, void *, s32, s32, s32, s32, s32);
s32 func_801E00F0(u8, s32, s32, s32, s32, s32);
f32 func_80092DB0(f32);
f32 func_800907F0(f32);
void func_801B2D2C(void *);
void *D_8009DD38(u32 handle);
void *func_000016C4(void *ptr);
void * func_00001330(unsigned int);
void *resource_alloc(unsigned int size);
void memset_00023780(void *buffer, s32 size);
void func_000564b4(u8 *buffer, s32 mode, s32 item);
void func_001551C0(s32 alpha);
void func_00050604(void);
void func_00050614(void);
void func_0015239C(u32);
void func_000577a0(s32 x, s32 y);
s32 inventory_find_item_index(s32);
u8 func_00045400(s32 item);
s32 func_0005148c(void *text);
void D_8017C4B4(int);
void D_80179034(void *, int, int);
void func_0015F694(s32 x, s32 y);
void func_0004cb6c(s32 x0, s32 y0, s32 x1, s32 y1, s32 s, s32 t, s32 tile);
void func_802027DC(void);
void func_802028A4(s32, s32, u16, u16);
void func_802012D8(void *);
void func_80200DD0(s32, s32, s32);
void func_802001A8(s32, s32, s32, s32);
void func_80200F70(void *, void *, s32, s32, s32);
void func_80179034(void *, s32, s32);
u16 func_80201A44(u8, s32, u8);
void D_80200DD0(void *a, s32 b, s32 c);
u32 func_00022E60(void);
int func_000238B0(char *, const char *, ...);
void bzero(void *p, s32 n);
void func_0015DF10(u32 id);
u8 class_get_item_capacity(int primary_class_id, int secondary_class_id);
u16 D_801794C8(signed char *s);
void func_00052284(Panel *panel);
void func_00128E80(void);
int stage_squad_get_movement_type(u8 *source_record);
u8 stage_legion_get_movement_type(u8 *record);
void inventory_add_and_equip_equipment(u16 item_id);
u32 func_0014F300(s32 source_word);
u8 func_8016C048(void);
signed char *D_8016F5B0(int);
signed char *D_8016F4E0(int);
void D_801DE440(u16 k);
void D_8020CDA0(s32 k);
u32 func_00022e60(void);
s32 inventory_find_equipment_index(s32);
void func_00132CBC(void);
void func_001466E4(u32);
void func_0011A850(float *, float *, float *, float *, float *, s32);
void func_00132B80(s32);
u16 func_0004f3c8(s8 *);
void func_001324E8(void);
void func_00118D0C(RuntimeUnit *);
void func_00129918(void *);
void func_00147BDC(void *);
s32 func_00147DA0(s32 id);
void stage_squad_compact_items(void *record);
void func_00147FA8(void);
float sinf(float);
float func_00020bf0(float);

static void func_001AD0E4(u16 item, s32 x, s32 y);
static void func_001ADB8C(void *a, s32 b, s32 n);

#define POOL_FLAG(n) (*(u8 *)(0x80191010U + (n)))
#define LOCATION_BYTE(n) (*(u8 *)(0x801969BAU + (n) * 11))
#define WINDOW_HALF(p, n) (*(s16 *)((u8 *)(p) + (n)))

u32 func_001A9290(s32 mode, s32 group, u16 *item, u8 *target)
{
    u32 state = D_8021E194;
    s32 i;
    u16 selected;
    MapUnit *unit;
    switch (state) {
    case 0:
        func_8021741C();
        D_8021E3C3 = mode;
        D_8021E3B4 = group;
        *item = 0;
        *target = 0;
        D_8021E3A0.field00 = 0;
        D_8021E3A0.field02 = 0;
        D_8021E3A0.field08 = 0xFF;
        D_8021E3AA.field06 = -1;
        if (D_8021E3C3 != 0) {
            D_8021E3A0.field04 = 3;
            D_8021E3A0.field06 = -1;
            for (i = 21; i < 24; i++) {
                u8 inventory;
                D_8021E3AB[i] = 0;
                /* This menu tests the low byte of the 0x1FF miss result. */
                inventory = func_8016B738((u16)i);
                if (inventory != 0xFF && g_item_inventory[inventory].field03 != 0) {
                    D_8021E3A0.field06++;
                    D_8021E3C0[D_8021E3A0.field06] = i;
                }
            }
            if (D_8021E3A0.field06 == -1) {
                D_8021E194 = 0x400;
                D_8021E368 = 0x50;
                func_8020CDA0(9);
                break;
            }
            D_8021E388[0] = func_8017BFB0(0x400, 0, D_80217648, 24, 22, 32, 30, 24, 22, 178,
                (s16)(D_8021E3A0.field06 * 16 + 64));
            selected = D_8021E3C0[D_8021E3A0.field00];
        } else {
            D_8021E3A0.field04 = 8;
            D_8021E3A0.field06 = func_801FE190(*(u8 *)0x8021E3B7) - 1;
            D_8021E388[0] = func_8017BFB0(0x400, 0, D_80217648, 24, 22, 32, 30, 24, 22, 178, 176);
            selected = D_801971F2[D_8021E3B4].items[D_8021E3A0.field00];
        }
        D_8021E388[1] = func_8017BFB0(0, 0, D_80218400, 288, 24, 296, 32, 188, 24, 296, 174);
        D_8021E388[2] = func_8017BFB0(0x100, 0, D_802187A0, 156, 214, 164, 222, 24, 182, 296, 222);
        D_8021E388[3] = 0;
        D_8021E388[4] = 0;
        func_80217488(D_8021E388[0], D_8021E3B4);
        func_80217488(D_8021E388[1], (u16)selected);
        func_802174CC(D_8021E388[2], (u16)selected);
        D_8021E194 = 0x10000;
        D_8021E369 = 0;
        D_80214F50 = 0;
        D_8021E3BF = 0;
        D_8021E3BC = 0;
        D_80214F4C = 0;
        D_8021E3BD = 0x90;
        break;
    case 0x10000:
        if (++D_8021E369 >= 3) {
            D_8021E194 = 1;
            D_8021E369 = 0;
        }
        break;
    case 1:
        if (*D_800C4BDC & D_801F0CA0->field00) {
            D_8021E3A0.field08 = D_8021E3A0.field00;
            if (D_8021E3C3 != 0)
                *item = D_8021E3C0[D_8021E3A0.field00];
            else
                *item = D_801971F2[D_8021E3B4].items[D_8021E3A0.field00];
            D_8021E3C4 = g_player_character_records[D_801971F2[D_8021E3B4].members[0]].record.hp;
            D_8021E3C8 = g_player_character_records[D_801971F2[D_8021E3B4].members[0]].record.status_flags;
            if (*item != 0) {
                if (*item >= 24) {
                    D_8021E194 = 0x400;
                    D_8021E368 = 0x6B;
                    func_8020CDA0(9);
                } else if (func_00045440(*item) & 1) {
                    D_8021E194 = 2;
                    D_8021E3BE = 0;
                    if (D_8021E3C3 != 0) {
                        s32 found;
                        u8 count;
                        i = 30;
                        found = 0;
                        for (; i < 50; i++) {
                            unit = g_map_unit_ptrs[i];
                            if (unit->flags & 8) continue;
                    if ((unit->flags & 0x01000031) == 0x01000031) {
                                found++;
                                break;
                            }
                        }
                        if (found == 0) {
                            D_8021E194 = 0x400;
                            D_8021E368 = 0x51;
                            func_8020CDA0(9);
                            goto refresh_item;
                        }
                        i = 1;
                        count = 0;
                        for (; i < 100; i++)
                            if (g_player_character_records[i].record.primary_class_id != 0) count++;
                        if (count >= 94) {
                            D_8021E194 = 0x400;
                            D_8021E368 = 0x52;
                            func_8020CDA0(9);
                            goto refresh_item;
                        }
                    }
                    func_8020CDA0(6);
                } else if (D_8021E3C3 != 0 || *item == 8) {
                    if (*item == 8) {
                        s32 location;
                        unit = g_map_unit_ptrs[group];
                        location = func_801DA228(unit);
                        if (group == 0 || ((unit->flags & 0x40) && LOCATION_BYTE(location) == 0)) {
                            D_8021E194 = 0x400;
                            if (unit->flags & 0x40) D_8021E368 = 0x7F;
                            else D_8021E368 = 0x7A;
                            func_8020CDA0(9);
                            goto refresh_item;
                        }
                    } else if (*item == 22) {
                        u32 value = D_8018F481;
                        u32 masked_value = value & 0xFF;
                        if ((masked_value == 0x27) | (masked_value == 0x2F) ||
                            (masked_value == 0x30) | (masked_value == 0x33) || (u32)(value - 0x3C) < 2) {
                            D_8021E194 = 0x400;
                            D_8021E368 = 0x54;
                            func_8020CDA0(9);
                            goto refresh_item;
                        }
                    }
                    D_8021E194 = 0x80;
                    func_8020CDA0(6);
                } else if (func_001AD8CC(*item, 0, D_8021E3B4)) {
                    D_801ED5B0 = -1;
                    D_801F0B94 = 56;
                    D_801F0B98 = 96;
                    D_80214F50 = 0x11;
                    D_8021E194 = 4;
                    D_8021E3BE = 1;
                    D_801F3618 = D_8021E3B4;
                    D_8021E360 = D_8021E3A0.field02;
                    func_8020CDA0(6);
                } else {
                    D_8021E3A0.field08 = 0xFF;
                    func_8020CDA0(9);
                }
            } else {
                D_8021E3A0.field08 = 0xFF;
                func_8020CDA0(9);
            }
        } else if (*D_800C4BDC & D_801F0CA0->field02) {
            D_8021E194 = 0x40;
            D_80214F50 = 0;
            *item = 0;
            *target = 0;
            func_8020CDA0(1);
        } else {
            func_8020DDD0(&D_8021E3A0);
        }
refresh_item:
        if (D_8021E3C3 != 0) selected = D_8021E3C0[D_8021E3A0.field00];
        else selected = D_801971F2[D_8021E3B4].items[D_8021E3A0.field00];
        if (*D_800C4C4C & 0xC0F) {
            func_800712C4(D_8021E388[1]->content);
            func_80217488(D_8021E388[1], (u16)selected);
            func_800712C4(D_8021E388[2]->content);
            func_802174CC(D_8021E388[2], (u16)selected);
        }
        break;
    case 2:
        if (D_8021E3BE >= 4) {
            if (D_8021E3C3 != 0) {
                Panel *a, *b, *c, *d;
                i = 30;
                D_8021E3AA.field06 = -1;
                for (; i < 50; i++) {
                    unit = g_map_unit_ptrs[i];
                    if (unit->flags & 8) continue;
                    if ((unit->flags & 0x01000031) == 0x01000031) {
                        D_8021E3AA.field06++;
                        D_8021E198[D_8021E3AA.field06] = i;
                    }
                }
                if (D_8021E3AA.field06 < 5) D_8021E3AA.field04 = D_8021E3AA.field06 + 1;
                else D_8021E3AA.field04 = 5;
                D_8021E388[3] = func_8017BFB0(0x400, 0, D_80218888, 24, 168, 178, 176, 24, 60, 178,
                    (s16)(D_8021E3AA.field04 * 15 + 102));
                func_80217488(D_8021E388[3], D_8021E3B4);
                a = D_8021E388[1]->link00;
                b = D_8021E388[3]->link00;
                c = D_8021E388[1]->link04;
                d = D_8021E388[3]->link04;
                /* Branch-local stores preserve the four link reads before mutation. */
                if (b == D_8021E388[1]) {
                    D_8021E388[3]->link00 = a;
                    D_8021E388[3]->link04 = D_8021E388[1];
                    D_8021E388[1]->link04 = d;
                    D_8021E388[1]->link00 = D_8021E388[3];
                } else {
                    D_8021E388[3]->link00 = a;
                    D_8021E388[3]->link04 = c;
                    D_8021E388[1]->link04 = d;
                    D_8021E388[1]->link00 = b;
                    c->link00 = D_8021E388[3];
                    b->link04 = D_8021E388[1];
                }
                if (a != 0) a->link04 = D_8021E388[3];
                if (d != 0) d->link00 = D_8021E388[1];
            } else {
                D_8021E3AA.field06 = 4;
                D_8021E3AA.field04 = 5;
                D_801F3618 = D_8021E3B4;
                D_801ED5B0 = D_801971F2[D_8021E3B4].positions[0];
                D_801F0B94 = 56;
                D_801F0B98 = 85;
                D_8021E3B8 = D_801ED5B0;
            }
            D_8021E3AA.field08 = 0xFF;
            D_80214F50 = 0x11;
            D_8021E194 = 4;
            D_8021E3AA.field00 = 0;
            D_8021E3AA.field02 = 0;
            D_8021E3BE = 1;
            D_8021E360 = D_8021E3A0.field02;
        } else D_8021E3BE++;
        break;
    case 4:
        if (D_8021E3A0.field00 != D_8021E3A0.field02) D_8021E3A0.field02++;
        if (D_8021E3C3 != 0) {
            if (D_8021E3BE > D_8021E3A0.field06) {
                if (D_8021E3BE >= 13) {
                    if (func_00045440(*item) & 1) D_8021E194 = 8;
                    else D_8021E194 = 0x80;
                }
            } else {
                /* Keep the two height calculations separate before subtraction. */
                Panel *window = D_8021E388[0];
                s32 full_height = (D_8021E3A0.field06 + 1) * 15;
                s32 frame_height = D_8021E3BE * 16 - 48;
                window->field38 = full_height - frame_height;
                goto resize_item;
            }
        } else if (D_8021E3BE >= 8) {
            if (D_8021E3BE >= 17) {
                if (func_00045440(*item) & 1) {
                    D_8021E388[3] = func_8017BFB0(0x400, 0, D_80218888, 24, 168, 178, 176, 24, 152, 178, 176);
                    func_80217488(D_8021E388[3], D_8021E3B4);
                    D_8021E194 = 8;
                } else D_8021E194 = 0x80;
            }
        } else {
            D_8021E388[0]->field38 = 173 - D_8021E3BE * 16;
            goto resize_item;
        }
        goto advance_frame;
    case 8: {
        u8 selected;
        if (D_8021E3C3 != 0) selected = D_8021E198[D_8021E3AA.field00];
        else selected = D_801971F2[D_8021E3B4].members[D_8021E3AA.field00];
        if (*D_800C4BDC & D_801F0CA0->field00) {
            if (func_001AD8CC(*item, selected, 0)) {
                if (D_8021E3C3 != 0) {
                    ScenarioPoint point;
                    f32 dx, dz, distance, reference, scaled_distance;
                    f64 origin_x;
                    D_8021E194 = 0x80;
                    D_8021E3AA.field08 = D_8021E3AA.field00;
                    *target = selected;
                    if (D_8021E3BF == 0) {
                        D_8021E388[1]->field4C = 238;
                        D_8021E388[1]->field50 = 95;
                        D_8021E388[1]->field54 = 246;
                        D_8021E388[1]->field58 = 103;
                        func_8017C384(D_8021E388[1]);
                        D_8021E3BF = 1;
                        D_80214F50 = 0;
                    }
                    dz = D_8018F58C->eye_z - D_8018F58C->target_z;
                    dx = D_8018F58C->field18 - D_8018F58C->field24;
                    unit = g_map_unit_ptrs[D_8021E198[D_8021E3AA.field00]];
                    distance = __builtin_sqrtf(dz * dz + dx * dx);
                    reference = __builtin_sqrtf(108.32835f);
                    origin_x = unit->pos[0];
                    scaled_distance = distance * func_80092DB0((f32)((f64)(D_8018F58C->field00 / 2.0f) * D_8021E1F0));
                    scaled_distance /= func_800907F0((f32)((f64)(D_8018F58C->field00 / 2.0f) * D_8021E1F8));
                    reference *= func_80092DB0(0.61075f);
                    reference /= func_800907F0(0.6125f);
                    scaled_distance /= reference;
                    point.x = origin_x - (f64)scaled_distance * D_8021E200;
                    point.y = unit->pos[1];
                    point.z = unit->pos[2];
                    D_801F3658 = D_8021E198[D_8021E3AA.field00];
                    func_801B8D44(point.x, point.y, point.z, D_8018F58C, 32);
                    D_8021E194 = 0x2000;
                    func_8020CDA0(6);
                } else if (D_801ED5B0 == D_801971F2[D_8021E3B4].positions[D_8021E3AA.field00]) {
                    D_8021E3B8 = D_801ED5B0;
                    D_8021E194 = 0x80;
                    D_8021E3AA.field08 = D_8021E3AA.field00;
                    *target = selected;
                    func_8020CDA0(6);
                } else func_8020CDA0(9);
            } else func_8020CDA0(9);
        } else if (*D_800C4BDC & D_801F0CA0->field02) {
            D_8021E194 = 0x10;
            D_8021E3A0.field08 = 0xFF;
            *item = 0;
            *target = 0;
            func_8020CDA0(1);
        } else if (D_8021E3C3 != 0) {
            func_8020DDD0(&D_8021E3AA);
        } else {
            u8 position = D_801ED5B0;
            u16 buttons = *D_800C4C4C;
            if (buttons & 0x800) {
                if (position >= 3) position = D_801ED5B0 - 3;
            } else if (buttons & 0x400) {
                if (position < 6) position = D_801ED5B0 + 3;
            } else if (buttons & 0x100) {
                if ((u8)(position % 3) != 0) position = D_801ED5B0 - 1;
            } else if (buttons & 0x200) {
                if ((u8)(position % 3) != 2) position = D_801ED5B0 + 1;
            }
            if (position != D_801ED5B0) func_8020CDA0(2);
            for (i = 0; i <= D_8021E3AA.field06; i++) {
                if (D_801971F2[D_8021E3B4].members[i] != 0 &&
                    position == D_801971F2[D_8021E3B4].positions[i]) D_8021E3AA.field00 = i;
            }
            D_801ED5B0 = position;
            D_8021E3B8 = position;
            selected = D_801971F2[D_8021E3B4].members[D_8021E3AA.field00];
            if (selected < 100) {
                D_8021E3C4 = g_player_character_records[selected].record.hp;
                D_8021E3C8 = g_player_character_records[selected].record.status_flags;
            } else {
                D_8021E3C4 = g_player_soldier_hp_table[selected];
                D_8021E3C8 = POOL_FLAG(selected);
            }
        }
        break;
    }
    case 0x10:
        if (D_8021E3C3 != 0) {
            if (D_8021E3BF != 0) {
                D_8021E388[1] = func_8017BFB0(0, 0, D_80218400, 238, 95, 246, 103, 188, 24, 296, 174);
                func_80217488(D_8021E388[1], D_8021E3C0[D_8021E3A0.field00]);
                D_8021E3BF = 0;
                D_801F3658 = -1;
                D_80214F50 = 0;
            }
        } else {
            D_801F3618 = -1;
            D_80214F50 = 0x12;
        }
        func_8017C384(D_8021E388[3]);
        D_8021E194 = 0x20;
        D_8021E3BE = 1;
        D_8021E388[3] = 0;
        D_8021E3AA.field06 = -1;
        break;
    case 0x20:
        if (D_8021E3C3 != 0) {
            if (D_8021E3BE >= 9) {
                if (D_8021E3A0.field02 != D_8021E360) D_8021E3A0.field02--;
                if (D_8021E3A0.field06 + 8 >= D_8021E3BE) {
                    D_8021E388[0]->field38 = D_8021E3BE * 16 - 64;
                    goto resize_item;
                }
                D_8021E194 = 1;
            }
        } else {
            if (D_8021E3A0.field02 != D_8021E360) D_8021E3A0.field02--;
            if (D_8021E3BE >= 8) D_8021E194 = 1;
            else {
                D_8021E388[0]->field38 = D_8021E3BE * 16 + 64;
resize_item:
                func_8021997C(D_8021E388[0], WINDOW_HALF(D_8021E388[0], 0x2E),
                    WINDOW_HALF(D_8021E388[0], 0x32), WINDOW_HALF(D_8021E388[0], 0x36),
                    WINDOW_HALF(D_8021E388[0], 0x3A));
            }
        }
        goto advance_frame;
    case 0x40:
        func_8017C384(D_8021E388[0]);
        if (D_8021E3BF == 0) func_8017C384(D_8021E388[1]);
        func_8017C384(D_8021E388[2]);
        if (D_8021E388[3] != 0) func_8017C384(D_8021E388[3]);
        if (D_8021E388[4] != 0) {
            func_8017C384(D_8021E388[4]);
            func_8017C384(D_8021E388[5]);
        }
        if (D_8021E3BF != 0) D_801F3658 = -1;
        D_8021E194 = 0x4000;
        D_8021E3BE = 0;
        break;
    case 0x80:
        if (D_8021E3C3 != 0) selected = D_8021E3C0[D_8021E3A0.field00];
        else selected = D_801971F2[D_8021E3B4].items[D_8021E3A0.field00];
        if (*item == 8) {
            unit = g_map_unit_ptrs[group];
            if (unit->flags & 0x40)
                D_8021E36C = &g_player_character_records[D_801971F2[LOCATION_BYTE(func_801DA228(unit))].members[0]];
            else D_8021E36C = &g_player_character_records[D_801971F2[D_8021E3B4].members[0]];
        } else D_8021E36C = func_8016F4E0((u8)selected);
        D_8021E194 = 0x100;
        break;
    case 0x100:
        {
            s32 message;
            u8 result;
            if (*item == 8) {
                message = 30;
                unit = g_map_unit_ptrs[group];
                if (unit->flags & 0x40) message = 125;
            } else message = 101;
            result = func_801E027C(message, D_8021E36C, 0, 0, 0, 2, 100);
            if (result == 1) {
                if (D_8019EE40 == 0) {
                    if (D_8021E3C3 == 0 && ((*item != 0) & (*item != 8))) {
                        u16 item_value = *item;
                        u8 member = *target;
                        u16 current, cap;
                        D_8021E364 = func_00041098(0, 0, item_value, member);
                        if (item_value < 4) {
                            if (item_value == 3) {
                                s32 maximum_gain;
                                i = 0;
                                maximum_gain = 0;
                                for (; i < 5; i++) {
                                    s32 blocked, gain;
                                    member = D_801971F2[D_8021E3B4].members[i];
                                    if (member != 0) {
                                        if (member < 100) {
                                            current = g_player_character_records[member].record.hp;
                                            cap = g_player_character_records[member].record.max_hp;
                                            blocked = g_player_character_records[member].record.status_flags & 4;
                                        } else {
                                            u32 segments, total;
                                            u16 third;
                                            current = g_player_soldier_hp_table[member];
                                            segments = func_00040FF4(0, member) & 0xFF;
                                            total = g_player_soldier_hp_table[99];
                                            third = total / 3;
                                            cap = third * segments;
                                            if (segments == 3) cap += total % 3;
                                            blocked = POOL_FLAG(member) & 4;
                                        }
                                        if ((current == 0) | (blocked != 0)) {
                                            func_8021DC08(item_value, 0, 0, i, 0xFF);
                                        } else {
                                            gain = (u16)cap < (u16)current + D_8021E364 ? (u16)cap - (u16)current : D_8021E364;
                                            if (maximum_gain < gain) maximum_gain = gain;
                                            func_8021DC08(item_value, D_8021E3B4, gain, i, i);
                                        }
                                    } else func_8021DC08(item_value, 0, 0, i, 0xFF);
                                }
                                D_8021E364 = maximum_gain;
                            } else {
                                s32 gain;
                                if (member < 100) {
                                    current = g_player_character_records[member].record.hp;
                                    cap = g_player_character_records[member].record.max_hp;
                                } else {
                                    u32 segments, total;
                                    u16 third;
                                    current = g_player_soldier_hp_table[member];
                                    segments = func_00040FF4(0, member) & 0xFF;
                                    total = D_80190F82.entries[0];
                                    third = total / 3;
                                    cap = third * segments;
                                    if (segments == 3) cap += total % 3;
                                }
                                gain = (u16)current + D_8021E364 > (u16)cap ? (u16)cap - (u16)current : D_8021E364;
                                D_8021E364 = gain;
                                func_8021DC08(item_value, D_8021E3B4, gain, 0, *(u8 *)0x8021E3AB);
                            }
                        } else if (func_00045440(item_value) & 1) {
                            func_8021DC08(item_value, D_8021E3B4, D_8021E364, 0, *(u8 *)0x8021E3AB);
                        } else {
                            for (i = 0; i < 5; i++) {
                                s32 blocked;
                                member = D_801971F2[D_8021E3B4].members[i];
                                if (member != 0) {
                                    if (member < 100) {
                                        current = g_player_character_records[member].record.hp;
                                        blocked = g_player_character_records[member].record.status_flags & 4;
                                    } else {
                                        current = g_player_soldier_hp_table[member];
                                        blocked = POOL_FLAG(member) & 4;
                                    }
                                    if ((current == 0) | (blocked != 0)) {
                                        func_8021DC08(item_value, 0, 0, i, 0xFF);
                                    } else {
                                        func_8021DC08(item_value, D_8021E3B4, D_8021E364, i, i);
                                    }
                                } else func_8021DC08(item_value, 0, 0, i, 0xFF);
                            }
                        }
                        D_801ED5B0 = -1;
                        D_8021E194 = 0x8000;
                        D_8021E3BE = 0;
                    } else D_8021E194 = 0x40;
                    D_80214F50 = 0xF;
                    if (D_8021E3C3 != 0 || *item == 8) {
                        u8 inventory = func_8016B738(*item);
                        if (D_8021E3C3 == 0) {
                            D_801971F2[D_8021E3B4].items[D_8021E3A0.field00] = 0;
                            g_item_inventory[inventory].field02--;
                        }
                        g_item_inventory[inventory].field03--;
                    }
                } else {
                    D_8021E369 = 0;
                    D_8021E194 = 0x200;
                }
                func_8020CDA0(6);
            } else if (result == 3) {
                D_8021E369 = 0;
                D_8021E194 = 0x200;
                func_8020CDA0(1);
            }
        }
        break;
    case 0x200:
        if (D_8021E3AA.field06 >= 0) {
            D_8021E194 = 8;
            D_8021E3AA.field08 = 0xFF;
        } else {
            if (D_8021E3C3 != 0 || *item == 8) D_8021E194 = 1;
            else {
                D_801F3618 = -1;
                D_80214F50 = 0x12;
                D_8021E194 = 0x20;
                D_8021E3BE = 1;
                D_8021E3AA.field06 = -1;
            }
            D_8021E3A0.field08 = 0xFF;
        }
        break;
    case 0x400:
        D_8021E194 = 0x800;
        break;
    case 0x800:
        if (func_801E00F0(D_8021E368, 0, 0, 0, 1, 0x70) != 2) {
            D_8021E194 = 0x1000;
            func_8020CDA0(6);
        }
        break;
    case 0x1000:
        if (*item != 0) {
            D_8021E194 = 1;
            D_8021E388[3] = 0;
            D_8021E3A0.field08 = 0xFF;
        } else {
            func_80217458();
            D_8021E194 = 0;
        }
        break;
    case 0x2000:
        if (*D_800C4BDC & D_801F0CA0->field00) {
            D_8021E194 = 0x80;
            func_8020CDA0(6);
        } else if (*D_800C4BDC & D_801F0CA0->field02) {
            D_8021E194 = 8;
            D_8021E3AA.field08 = 0xFF;
            func_8020CDA0(1);
        }
        break;
    case 0x4000:
        if (D_8021E3BE >= 11) {
            func_80217458();
            D_8021E194 = 0;
        }
advance_frame:
        D_8021E3BE++;
        break;
    case 0x8000:
        if (D_8021E3BE < 12) {
            D_8021E3BE++;
            if (D_8021E3BE == 12 && (u32)(*item - 6) < 2) {
                func_00041098(1, D_8021E364, *item, *target);
            }
        } else {
            if (D_80214F68 == 0) {
                u8 inventory;
                if (D_80214ED9[0] == 0) break;
                D_80214ECB[0] = 0;
                D_80214ED9[0] = 0;
                D_8021E194 = 0x20;
                D_8021E3BE = 1;
                D_801F3618 = -1;
                D_8021E3A0.field08 = 0xFF;
                D_8021E3B8 = -1;
                D_8021E3AA.field06 = -1;
                inventory = func_8016B738(*item);
                if (D_8021E3C3 == 0) {
                    D_801971F2[D_8021E3B4].items[D_8021E3A0.field00] = 0;
                    g_item_inventory[inventory].field02--;
                }
                g_item_inventory[inventory].field03--;
                func_800712C4(D_8021E388[2]->content);
                func_802174CC(D_8021E388[2], 0);
                if (func_00045440(*item) == 2) {
                    if (*item == 20) {
                        D_801971F2[D_8021E3B4].field_0A += func_8009C7CC() % 5 + 1;
                        if (D_801971F2[D_8021E3B4].field_0A >= 101)
                            D_801971F2[D_8021E3B4].field_0A = 100;
                    } else {
                        for (i = 0; i < 5; i++) {
                            u8 member = D_801971F2[D_8021E3B4].members[i];
                            u16 current;
                            s32 blocked;
                            if (member < 100) {
                                current = g_player_character_records[member].record.hp;
                                blocked = g_player_character_records[member].record.status_flags & 4;
                            } else {
                                current = g_player_soldier_hp_table[member];
                                blocked = POOL_FLAG(member) & 4;
                            }
                            if (((member != 0) & (current != 0)) && blocked == 0) {
                                if (member < 100) func_00041098(1, D_8021E364, *item, member);
                                else {
                                    u16 previous = g_player_soldier_hp_table[member];
                                    u8 segments = func_00040FF4(0, member) & 0xFF;
                                    u16 third = g_player_soldier_hp_table[99] / 3;
                                    s32 cap = third * segments;
                                    if (segments == 3) cap += (u16)(g_player_soldier_hp_table[99] % 3);
                                    func_00041098(1, cap - previous, *item, member);
                                }
                            }
                        }
                    }
                } else {
                    func_00041098(1, D_8021E364, *item, *target);
                    if ((u32)(*item - 6) < 2 && *target == D_801971F2[D_8021E3B4].members[0]) {
                        unit = g_map_unit_ptrs[D_801F3658];
                        func_801B2D2C(unit);
                        unit->words_7c[2] = -1;
                        unit->words_7c[1] = -1;
                        unit->bytes_90[2] = 0;
                        unit->bytes_90[1] = 0;
                        unit->bytes_b8[0] = 0;
                        unit->flags &= 0xFF7FFFFF;
                        unit->dest_pos[0] = unit->pos[0];
                        unit->dest_pos[1] = unit->pos[1];
                        unit->dest_pos[2] = unit->pos[2];
                        unit->home_tile = unit->map_cell;
                        unit->flags &= 0xFDFFFFFF;
                    }
                }
                if (D_8021E388[3] != 0) {
                    func_8017C384(D_8021E388[3]);
                    D_8021E388[3] = 0;
                }
            }
            if (D_80214F68 != 0 && D_80214ECB[0] == 0) {
                D_80214ECB[0] = 1;
                if (D_80214EC0 < 6) func_8020CDA0(19);
                else if (D_80214EC0 >= 8) func_8020CDA0(21);
                else func_8020CDA0(20);
            }
            func_8021D97C();
        }
        break;
    }
    return D_8021E194;
}

#undef POOL_FLAG
#undef LOCATION_BYTE
#undef WINDOW_HALF

static void func_001AB72C(void) {
    D_8021E3CC = D_8009DD38(0x1DF7BF8);
    D_8021E3D0 = D_8009DD38(0x1DC2EE8);
}

static void func_001AB768(void) {
    func_000016C4(D_8021E3CC);
    func_000016C4(D_8021E3D0);
}

static void func_001AB798(u8 *o, s32 a) {
    u8 *w = func_00001330(0x604);
    (*(u8 * *)((u8 *)(o) + (0xD0))) = w;
    (*(s32 *)((u8 *)(w) + (0x600))) = a;
    w[0x5F0] = 0xFF;
}

void func_001AB7DC(Panel *window, s32 item)
{
    u8 buffer[0x500];
    PanelContent *data;
    u8 *cursor;
    s32 count;
    s32 consumed;
    s32 item_half = item & 0xFFFF;

    window->content = resource_alloc(0x604);
    memset_00023780(buffer, 0x500);
    if (item_half != 0) {
        func_000564b4(buffer, 3, item_half);
    } else {
        bcopy(D_8021DF60, buffer, 0x500);
    }
    data = window->content;
    data->key = item;
    bcopy(buffer, data, 0x500);
    cursor = data->text;
    count = 1;
    consumed = 0;
    data->rows[0] = cursor;
    data->field5F7 = 0;
    do {
        u16 first = cursor[0];
        u8 second = cursor[1];
        if ((first < 0x81U) ||
            (((first >= 0xA0U) && (first < 0xE0U)) | (first >= 0xFDU))) {
            if ((first == 0x40) & (second == 0x6E)) {
                cursor[0] = 0;
                cursor += 2;
                data->rows[count] = cursor;
                count++;
                consumed += 2;
                if (count >= 48) {
                    consumed = 0x500;
                }
            } else {
                cursor++;
                consumed++;
            }
        } else if ((first == 0x81) & (second == 0x97)) {
            cursor[0] = 0;
            cursor += 2;
            data->rows[count] = cursor;
            count++;
            consumed += 2;
            if (count >= 48) {
                consumed = 0x500;
            }
        } else {
            cursor += 2;
            consumed += 2;
        }
    } while (consumed < 0x500);
    data->field5F0 = 0xFF;
    data->field5F4 = 2;
    data->field5F5 = count;
    data->field5F1 = 0;
    data->field5F2 = 0;
    data->field5F6 = 0xF;
}

#define PAIR COMBAT_DRAW_PAIR
#define STAGE_PAIR(id, a, b) ((((id) & 255) == (a)) | (((id) & 255) == (b)))
#define SYNC() PAIR(0xE7000000, 0)
#define PANEL_LIST() PAIR(0xDE000000, (u32)D_80213648)
#define PIXEL(v) (((u32)(v) * 4) & (u32)(~(s32)(s16)((u32)(v) * 4) >> 31) & 0xFFC)

void func_001AB958(Panel *panel, s32 page)
{
    u8 visible;
    s32 y, x;
    s32 i;
    s32 arrow_y;
    s32 row;
    s32 pulse;
    PanelContent *content;
    u32 sync_opcode;
    s32 negative_origin_y;
    s32 row_height;
    if (!PANEL_ALPHA(panel, page)) return;
    if (D_8021E194 & 0x2109) {
        D_80214F4C++;
        D_80214F4C %= 8;
        pulse = D_8021E3BC;
        if ((pulse & 0x7F) >= 31) D_8021E3BC = (D_8021E3BC & 0x80) ^ 0x80;
        D_8021E3BC++;
        if (D_8021E3BC & 0x80) D_8021E3BD += 2;
        else D_8021E3BD -= 2;
    } else D_80214F4C = 0;
    y = panel->field30;
    content = panel->content;
    SYNC();
    if ((u16)panel->field28 != 3) func_000523b4(PANEL_ALPHA(panel, page));
    else func_001524F4(PANEL_RECT(panel, 0), PANEL_RECT(panel, 1), PANEL_RECT(panel, 2), PANEL_RECT(panel, 3));
    {
        s16 limit = D_8021E3A6;
        if (limit + 1 >= 9) visible = 8;
        else visible = limit + 1;
    }

    {
        Panel *alpha_panel;
        row_height = 16;
        i = 0;
        if (i < visible) {
            sync_opcode = 0xE7000000;
            for (; i < visible; i++) {
                s32 row_y = y + i * 16;
                arrow_y = i * row_height;
                alpha_panel = (Panel *)((u32)(page * 2) + (u32)panel);
                row = i + D_8021E3A0.field02;

                x = panel->field2C;
                if ((s16)D_8021E3A0.field08 == row) x += 4;
                if (row <= D_8021E3A0.field06) {
                    MapUnit *unit;
                    s32 record;
                    u16 item;
                    u8 entry;
                    u8 stage;
                    s32 stage_id;
                    PANEL_LIST();
                    func_001520E0(D_80210AA8, D_80210A20, 16, 16, 2);
                    func_00151F40(x + 4, row_y + 21, 19);
                    PAIR(sync_opcode, 0);
                    unit = g_map_unit_ptrs[content->key];
                    record = func_0012E968(unit);
                    if (!D_8021E3C3) entry = D_801971F2[content->key].items[row];
                    else entry = D_8021E3C0[row];
                    if (((u8)entry == 8 && (!content->key || ((unit->flags & MAP_UNIT_FLAG_LEGION_FOLLOWER) && !D_801969BA[record][0]))) ||
                        (u8)entry >= 24 ||
                        ((u8)entry == 22 && ((stage = D_8018F481, stage_id = (u8)stage),
                            (STAGE_PAIR(stage_id, 39, 47) || STAGE_PAIR(stage_id, 48, 51) ||
                             (u32)(stage - 60) < 2U)))) {
                        s32 alpha;
                        u32 shade;
                        CombatDrawCommand *color;
                        PAIR(sync_opcode, 0);
                        PAIR(0xE200001C, 0x00504240);
                        PAIR(0xE3001001, 0x8000);
                        color = g_display_list_cursor++;
                        color->first = 0xFA000000;
                        alpha = alpha_panel->field18;
                        if (alpha <= 128) shade = alpha | ~255; else shade = -128;
                        color->second = shade;
                        PAIR(0xFD500000, (u32)(D_801F0B90 + 0x5B48));
                        PAIR(0xF5500000, 0x07000240);
                        PAIR(0xE6000000, 0);
                        PAIR(0xF3000000, 0x0703F800);
                        PAIR(sync_opcode, 0);
                        PAIR(0xF5400200, 0x240);
                        PAIR(0xF2000000, 0x3C03C);
                        func_00152448((u32)(D_801F36C0 + 0x8E0));
                        {
                            CombatDrawCommand *commands = g_display_list_cursor;
                            CombatDrawCommand *texture;
                            s32 wrapped_x, scaled;
                            u32 origin;
                            s32 top;
                            g_display_list_cursor = commands + 1;
                            commands[0].first = sync_opcode;
                            commands[0].second = 0;
                            g_display_list_cursor = commands + 2;
                            commands[1].first = (PIXEL(x + 148) << 12) | ((PIXEL(row_y + 32) | 0xE4000000) & 0xFF000FFFU);
                            wrapped_x = (s16)((u32)(x + 20) << 2);
                            commands[1].second = (PIXEL(x + 20) << 12) | PIXEL(row_y + 24);
                            texture = commands + 2;
                            g_display_list_cursor = commands + 3;
                            texture->first = 0xE1000000;
                            if (wrapped_x < 0) {
                                scaled = wrapped_x;
                                if (scaled > 0) scaled = 0;
                                scaled = -scaled;
                                origin = (u32)scaled << 16;
                            } else {
                                origin = 0;
                            }
                            top = row_y + 24;
                            if ((s32)((u32)top << 2) < 0) {
                                s32 clipped, nonpositive;
                                top = (u32)top << 18;
                                scaled = (s32)top >> 13;
                                nonpositive = (s32)scaled <= 0;
                                nonpositive = -nonpositive;
                                scaled &= nonpositive;
                                clipped = 32 - scaled;
                                texture->second = origin | (u16)clipped;
                            } else {
                                texture->second = origin | 32;
                            }
                            PAIR(0xF1000000, 0x00800400);
                            PAIR(sync_opcode, 0);
                        }
                        PAIR(sync_opcode, 0);
                        PAIR(0xE200001C, 0x0F0A7008);
                        func_000523b4(alpha_panel->field18);
                        PAIR(sync_opcode, 0);
                    }
                    PANEL_LIST();
                    func_00152448((u32)D_80210258);
                    PAIR(sync_opcode, 0);
                    if (D_8021E3A0.field00 == row) {
                        func_0015F964(panel->field2C, panel->field34, row_y + 20, row_y + 36, D_8021E3BD);
                        if ((u16)panel->field28 != 3) func_001551C0(alpha_panel->field18);
                        func_00050604();
                        func_00152448((u32)D_80211530);
                    }
                    item = D_8021E3C3 ? D_8021E3C0[row] : D_801971F2[content->key].items[row];
                    func_0004ef34(item_get_name(item), x + 20, row_y + 21);
                    func_00050614();
                    if (item) {
                        PAIR(0xE3001001, 0x8000);
                        func_0015239C((u32)D_8021E3CC);
                        func_001ADB8C((void *)(x + 4), row_y + 20, item);
                    }
                    if (D_8021E3A0.field00 == row && D_8021E3AA.field06 == -1) {
                        s32 offset = D_8021E194 == 1 ? (D_80214F4C >= 4 ? 7 - D_80214F4C : D_80214F4C) : 0;
                        func_001524F4(panel->field2C - 16, PANEL_RECT(panel, 1), panel->field34 - 1, PANEL_RECT(panel, 3));
                        negative_origin_y = -(u32)y;
                        func_000577a0(x + offset - 12, (arrow_y - negative_origin_y) + 23);
                    }
                }
            }
        }
    }
    if (D_8021E3C3) {
        PANEL_LIST();
        func_001520E0(D_80211558, D_8021E3D0, 80, 17, 2);
        for (i = 0; i < visible; i++) {
            row = i + D_8021E3A0.field02;
            x = panel->field2C;
            if ((s16)D_8021E3A0.field08 == row) x += 4;
            if (row <= D_8021E3A0.field06) {
                func_00152448((u32)(D_8021E3A0.field00 == row || (s16)D_8021E3A0.field08 == row ? D_80211578 : D_80211558));
                func_0015F260(x + 128, y + i * 16 + 23, g_item_inventory[(u16)inventory_find_item_index(D_8021E3C0[row])].field03, 2);
            }
        }
    }
    x = panel->field2C;
    PANEL_LIST();
    func_0015239C((u32)D_80211BC8);
    PAIR(0xFD500000, (u32)D_802115A0);
    PAIR(0xF5500000, 0x07000000);
    PAIR(0xE6000000, 0);
    PAIR(0xF3000000, 0x0730F093);
    SYNC();
    PAIR(0xF5481C00, 0);
    PAIR(0xF2000000, 0x1BC034);
    {
        CombatDrawCommand *commands = g_display_list_cursor;
        CombatDrawCommand *texture;
        s32 wrapped_x, scaled;
        u32 origin, vertical;
        g_display_list_cursor = commands + 1;
        commands[0].first = 0xE7000000;
        commands[0].second = 0;
        g_display_list_cursor = commands + 2;
        commands[1].first = (PIXEL(x + 18) << 12) | ((PIXEL(y + 19) | 0xE4000000) & 0xFF000FFFU);
        wrapped_x = (s16)((u32)(x + 4) << 2);
        commands[1].second = (PIXEL(x + 4) << 12) | PIXEL(y + 5);
        texture = commands + 2;
        g_display_list_cursor = commands + 3;
        texture->first = 0xE1000000;
        if (wrapped_x < 0) {
            scaled = wrapped_x * 8;
            if (scaled > 0) scaled = 0;
            scaled = 0xC00 - scaled;
            origin = (u32)scaled << 16;
        } else {
            origin = 0x0C000000;
        }
        texture->second = origin;
        if ((s32)((u32)(y + 5) << 2) < 0) {
            s32 clipped, nonpositive;
            clipped = (s32)((u32)(y + 5) << 18) >> 13;
            nonpositive = (s32)clipped <= 0;
            nonpositive = -nonpositive;
            clipped &= nonpositive;
            clipped = 0 - clipped;
            vertical = (u16)clipped;
            texture->second = origin | vertical;
        }
        PAIR(0xF1000000, 0x04000400);
        SYNC();
    }
    func_001524F4(panel->field2C, panel->field30 - 8, panel->field34 + 8, panel->field38);
    PANEL_LIST();
    PAIR(0xE3001201, 0);
    func_001520E0(D_80212318, D_80211DD0, 48, 56, 2);
    func_00151F40(x + 32, y - 3, 42);
    if (D_8021E3C3) func_00151F40(x + 128, y - 3, 88);
    if ((D_8021E194 & 1) && D_8021E3A0.field04 <= D_8021E3A0.field06) {
        func_000535d0(panel, (u8)D_8021E3A0.field02, (u8)D_8021E3A0.field04, (u8)D_8021E3A0.field06,
            panel->field34 - 4, panel->field30 + 24, panel->field38 - 12);
    }
}

#undef PAIR
#undef STAGE_PAIR
#undef SYNC
#undef PANEL_LIST
#undef PIXEL

#define PANEL_LEVEL(p) (*(s16 *)((u8 *)(p) + 0x1A))
#define PANEL_STEP(p) (*(s16 *)((u8 *)(p) + 0x1C))
#define SLOT_ALPHA(panel, slot) (((s16 *)&(panel)->field18)[slot])

void func_001AC710(Panel *panel, s32 slot)
{
    s32 x = panel->field2C;
    s32 y = panel->field30;
    PanelContent *content = panel->content;
    u16 item;
    u8 state;

    COMBAT_DRAW_PAIR(0xE7000000, 0);
    if (!(D_80214F50 & 0xF0)) func_000523b4(SLOT_ALPHA(panel, slot));
    item = (u16)content->key;
    if (item) {
        func_0004ef34(D_80213108[func_00045400(item)], x + 4, y + 4);
        func_0004ef34(D_8021311C[func_00045400(item)], x + 32, y + 17);
        func_0004ef34(D_80213130[func_00045440(item)], x + 32, y + 47);
    } else {
        s32 center = func_0005148c(D_8021DF68) / 2 - 52;
        func_0004ef34(D_8021DF68, x - center, y + 4);
        func_0004ef34(D_80213130[0], x + 32, y + 17);
    }
    func_0004ef34(D_8021DF78, x + 4, y + 34);

    state = D_80214F50;
    if (state) {
        switch (state & 15) {
        case 1:
            D_8021E372[0] = 8;
            PANEL_LEVEL(panel) = 0;
            PANEL_STEP(panel) = 32;
            D_8021E370[0] = 8;
            D_80214F50 = 0x13;
            break;
        case 2:
            D_8021E372[0] = 14;
            PANEL_LEVEL(panel) = 255;
            PANEL_STEP(panel) = 32;
            D_8021E370[0] = 8;
            D_80214F50 = 0x14;
            break;
        case 3:
            if (D_8021E370[0] < 4U) {
                if (D_8021E372[0])
                    PANEL_LEVEL(panel) = PANEL_LEVEL(panel) + PANEL_STEP(panel) < 256
                        ? (u16)PANEL_LEVEL(panel) + (u16)PANEL_STEP(panel) : 255;
                else D_80214F50 = 0xFF;
                D_8021E372[0]--;
            }
            if (D_8021E370[0]) D_8021E370[0]--;
            break;
        case 4:
            if (D_8021E370[0] < 4U) {
                if (D_8021E372[0])
                    PANEL_LEVEL(panel) = PANEL_LEVEL(panel) - PANEL_STEP(panel) >= 0
                        ? (u16)PANEL_LEVEL(panel) - (u16)PANEL_STEP(panel) : 0;
                else D_80214F50 = 0;
                D_8021E372[0]--;
            }
            if (D_8021E370[0]) D_8021E370[0]--;
            break;
        case 0: PANEL_LEVEL(panel) = 0; break;
        case 15: PANEL_LEVEL(panel) = 255; break;
        }
        func_001551C0(D_80214F50 == 15 ? SLOT_ALPHA(panel, slot) : PANEL_LEVEL(panel));
        if (D_8021E3C3 == 0 && D_8021E3B8 == D_801971F2[D_8021E3B4].positions[D_8021E3AA.field00]) {
            func_001AD0E4(item, x, y);
        }
    }
}

#undef PANEL_LEVEL
#undef PANEL_STEP
#undef SLOT_ALPHA

void func_001ACAB0(u8 *o, s32 k) {
    s16 *e = (s16 *)(k * 2 + (s32)o);
    s32 i;
    if (e[0xC] != 0) {
        s32 x = (*(s32 *)((u8 *)(o) + (0x2C)));
        s32 y = (*(s32 *)((u8 *)(o) + (0x30)));
        u8 *w = (*(u8 * *)((u8 *)(o) + (0xD0)));
        CombatDrawCommand *g = g_display_list_cursor;
        g->first = 0xE7000000;
        g->second = 0;
        g_display_list_cursor = g + 1;
        D_8017C4B4(e[0xC]);
        for (i = 0; i < w[0x5F4]; i++) {
            s32 j = w[0x5F1] + i;
            if (j < w[0x5F5]) {
                s32 dy = i * w[0x5F6];
                dy += 5;
                D_80179034(((signed char **)((*(u8 * *)((u8 *)(o) + (0xD0))) + 0x530))[j], x + 6, y + dy);
            }
        }
    }
}

#define CURSOR_FROM_SCROLL(p) ((ScenarioCursor *)((u8 *)(p) - 2))

void func_001ACB98(Panel *panel, s32 page)
{
    const s16 *scroll;
    s32 x, y, i, row, step;
    u8 visible;
    s32 row_y, arrow_y, right;
    MapUnit *unit;
    if (!PANEL_ALPHA(panel, page)) return;
    x = panel->field2C;
    y = panel->field30;
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    func_000523b4(PANEL_ALPHA(panel, page));
    if (D_8021E3C3) {
        func_0004ef34(D_801ED41C, x + 8, y + 6);
        func_0004ef34(D_801ED420, x + 8, y + 21);
        visible = D_8021E3B0 + 1 >= 6 ? 5 : D_8021E3B0 + 1;
        {
            Panel *active_panel;
            i = 0;
            if (i < visible) {
                scroll = &D_8021E3AA.field02;
                active_panel = (Panel *)((u32)(page * 2) + (u32)panel);
                for (; i < visible; i++) {
                    row_y = i * 15 + 34;
                    arrow_y = i * 15 + 37;
                    row = i + CURSOR_FROM_SCROLL(scroll)->field02;
                    x = panel->field2C;
                    if ((s16)CURSOR_FROM_SCROLL(scroll)->field08 == row) x += 4;
                    if (CURSOR_FROM_SCROLL(scroll)->field00 == row) {
                        func_0015F964(panel->field2C, panel->field34,
                            (s32)((u32)y + row_y) + 4, (s32)((u32)y + row_y) + 19, D_8021E3BD);
                        func_001551C0(active_panel->field18);
                        func_00050604();
                        func_00152448((u32)D_80211530);
                    }
                    func_0004ef34(&g_scenario_character_records[D_801971F2[D_8021E198[row]].members[0]],
                        x + 14, (s32)((u32)y + row_y) + 4);
                    func_00050614();
                    if (CURSOR_FROM_SCROLL(scroll)->field00 == row) {
                        if (D_8021E194 == 8) {
                            s32 blink = D_80214F4C;
                            step = blink < 4 ? blink : 7 - blink;
                        } else step = 0;
                        func_001524F4(panel->field2C - 16, PANEL_RECT(panel, 1), panel->field34, PANEL_RECT(panel, 3));
                        func_000577a0(x + step - 12, (s32)((u32)y + arrow_y) + 4);
                    }
                }
            }
        }
        func_001524F4(0, 0, 320, 240);
        {
            s16 page_end, last;
            page_end = D_8021E3AA.field04;
            last = D_8021E3AA.field06;
            if (page_end <= last) {
                func_000535d0(panel, (u8)D_8021E3AA.field02, (u8)page_end, (u8)last,
                                      panel->field34 - 4, panel->field30 + 24, panel->field38 - 12);
            }
        }
        if (D_8021E194 == 0x2000 && D_801F0DE0 != 2) {
            y = panel->field30;
            func_0015F694(panel->field2C + 210, y);
        }
    } else {
        s16 slot = D_8021E3AA.field00;
        u32 member;
        s32 position;
        member = D_801971F2[D_801F3658].members[slot];
        position = D_801971F2[D_8021E3B4].positions[slot];
        if (D_8021E3B8 != position) goto empty_member;
        member = (u8)member;
        if ((u8)member < 100U) {
            func_0004ef34(&g_player_character_records[member], x + 22, y + 4);
            if (D_8021E3AA.field00 == 0) {
                s32 left, top, bottom;
                s32 flag;
                unit = g_map_unit_ptrs[D_801F3658];
                left = x + 5;
                D_8018F480 = 1;
                COMBAT_DRAW_PAIR(0xE3001001, 0);
                COMBAT_DRAW_PAIR(0xFD100000, (u32)D_801F0BCC);
                COMBAT_DRAW_PAIR(0xF5100000, 0x07080200);
                COMBAT_DRAW_PAIR(0xE6000000, 0);
                COMBAT_DRAW_PAIR(0xF3000000, 0x070D7156);
                COMBAT_DRAW_PAIR(0xE7000000, 0);
                COMBAT_DRAW_PAIR(0xF5100C00, 0x00080200);
                top = y + 8;
                COMBAT_DRAW_PAIR(0xF2000000, 0x0005C020);
                flag = unit->flags & MAP_UNIT_FLAG_LEGION_ANCHOR;
                right = x + 12;
                if (flag) right = x + 14;
                bottom = y + 16;
                func_0004cb6c(left, top, right, bottom, flag ? 8 : 0, 0, 0);
                COMBAT_DRAW_PAIR(0xE7000000, 0);
            }
        } else {
        empty_member:
            func_0004ef34(D_8021E248, x + 22, y + 7);
        }
    }
}

#undef CURSOR_FROM_SCROLL

#define CLIP4(v) (((u32)(v) << 2) & (u32)(~(s32)(s16)((u32)(v) << 2) >> 31) & 0xFFC)
#define COMMAND(a,b) { CombatDrawCommand *g = g_display_list_cursor; g_display_list_cursor = g + 1; g->first=(u32)(a); g->second=(u32)(b); }

static void func_001AD0E4(u16 item, s32 x, s32 y)
{
    u32 member = D_801971F2[D_801F3658].members[D_8021E3AA.field00];
    u16 maximum, current, cap, next;
    s32 eligible, invalid;
    u32 displayed_next;
    s32 i, row_y, heal_y;
    u32 stat_member, masked_member;
    switch (item) {
    case 1: case 2:
        eligible = 1;
        func_802027DC();
        if ((u8)member < 100) {
            maximum = g_player_character_records[(u8)member].record.max_hp;
            current = g_player_character_records[(u8)member].record.hp;
            cap = maximum;
            {
                s32 usable = current != 0;
                if (g_player_character_records[(u8)member].record.status_flags & 4)
                    usable = 0;
                eligible = usable;
            }
        } else {
            u8 segments;
            u16 total, third;
            current = *(u16 *)(0x80190EBCU + (u8)member * 2);
            segments = func_00040FF4(0, member);
            total = *(u16 *)0x80190F82;
            third = total / 3;
            cap = third * segments;
            if (segments == 3)
                cap += total % 3;
            maximum = total;
        }
        invalid = eligible ^ 1;
        invalid |= ((u16)current == 0);
        if (invalid) {
            func_80179034(D_8021DF80, x + 0x10, y + 0x46);
        } else {
            func_802028A4(x + 6, y + 0x50, (u16)current, maximum);
            func_802012D8(D_80210258);
            func_80200DD0(x + 0x30, y + 0x5A, 0x3E);
            if (item == 1) {
                if ((u16)current + 100 > (u16)cap)
                    next = cap;
                else
                    next = current + 100;
            } else {
                if ((u16)current + 300 > (u16)cap)
                    next = cap;
                else
                    next = current + 300;
            }
            heal_y = y + 0x64;
            func_80200DD0(x + 0x20, heal_y, 2);
            displayed_next = next;
            if ((u16)current < displayed_next)
                func_802012D8(D_80210298);
            func_802001A8(x + 0x34, heal_y, displayed_next, -3);
            func_80200DD0(x + 0x4A, heal_y, 7);
            func_802012D8(D_80210258);
            func_802001A8(x + 0x52, heal_y, maximum, -3);
            func_80179034(D_8021DF94, x + 0x1C, y + 0x3C);
        }
        break;
    case 6:
        if (func_001AD8CC(item, member, 0))
            func_80179034(D_8021DFA0, x + 0x1C, y + 0x46);
        else
            func_80179034(D_8021DF80, x + 0x10, y + 0x46);
        break;
    case 7:
        if (func_001AD8CC(item, member, 0))
            func_80179034(D_8021DFBC, x + 0x1C, y + 0x46);
        else
            func_80179034(D_8021DF80, x + 0x10, y + 0x46);
        break;
    case 9: case 10: case 11: case 12:
    case 13: case 14: case 15: case 16:
        if (member >= 100) {
            func_80179034(D_8021DF80, x + 0x10, y + 0x46);
            break;
        }
        COMMAND(0xDE000000, D_80213648);
        func_80200F70(D_80210258, D_80210DA8, 0x20, 0x30, 0);
        i = 0;

        do {
            s32 row = 0x56 + i * 10;
            CombatDrawCommand *g = g_display_list_cursor;
            CombatDrawCommand *texture;
            u32 texture_word, texture_y, texture_y_field;
            s32 wrapped_x, scaled_x;
            g_display_list_cursor = g + 1;
            g[0].first = 0xE7000000;
            g[0].second = 0;
            g_display_list_cursor = g + 2;
            /* Keep the command-byte and lower-coordinate field mask: this
             * compiler otherwise reassociates the ORs and hoists the opcode. */
            g[1].first = (CLIP4(x + 0x1B) << 12) | ((CLIP4(y + row + 8) | 0xE4000000) & 0xFF000FFFU);
            wrapped_x = (s16)((u32)(x + 6) << 2);
            g[1].second = (CLIP4(x + 6) << 12) | CLIP4(y + row);
            scaled_x = (s32)((u32)wrapped_x << 10);
            texture = g + 2;
            g_display_list_cursor = g + 3;
            texture->first = 0xE1000000;
            texture_y = (u32)i << 8;
            if (wrapped_x < 0) {
                s32 scaled = scaled_x >> 7;
                if (scaled > 0) scaled = 0;
                texture_word = (u32)(0 - scaled) << 16;
            } else {
                texture_word = 0;
            }
            /* Separate branch stores preserve the cursor reload after clipping. */
            if ((s32)((u32)(y + row) << 2) < 0) {
                s32 scaled = (s32)((u32)(y + row) << 18) >> 13;
                if (scaled > 0) scaled = 0;
                texture_y_field = (u16)(texture_y - scaled);
                texture->second = texture_word | texture_y_field;
            } else {
                texture_y_field = (u16)texture_y;
                texture->second = texture_word | texture_y_field;
            }

            COMMAND(0xF1000000, 0x04000400);
            COMMAND(0xE7000000, 0);

            i++;
        } while (i < 6);
        func_802027DC();
        func_80200DD0(x + 6, y + 0x42, 1);
        {
            s32 number_x = g_player_character_records[member].record.level < 10 ? x + 0x30 : x + 0x2D;
            u32 shown_level;
            masked_member = member & 0xFF;
            shown_level = g_player_character_records[masked_member].record.level;

            func_802001A8(number_x, y + 0x42, shown_level, 0);

        }
        {
            u16 shown_current = g_player_character_records[masked_member].record.hp;
            u16 shown_maximum = g_player_character_records[masked_member].record.max_hp;
            func_802028A4(x + 6, y + 0x4C, shown_current, shown_maximum);
        }
        i = 0;
        stat_member = masked_member;
        row_y = 0x56;
        do {
            current = func_00153898(0, stat_member, i);
            current += func_80201A44(0, stat_member, i);
            if (current >= 1000)
                current = 999;
            func_802001A8(x + 0x26, y + row_y, current, -3);
            i++;
            row_y += 10;
        } while (i < 6);
        if (item == 9) {
            s32 arrow_y, second_arrow_y;
            i = 0;
            second_arrow_y = 0x42;
            arrow_y = 0x41;
            do {
                func_80200DD0(x + 0x52, y + arrow_y, 0x3C);
                func_80200DD0(x + 0x5B, y + second_arrow_y, 0x3A);
                second_arrow_y += 10;
                i++;
                arrow_y += 10;
            } while (i < 8);
        } else {
            s32 offset = (item - 9) * 10;
            s32 first_y = offset + 0x41;
            func_80200DD0(x + 0x52, y + first_y, 0x3C);
            offset += 0x42;
            func_80200DD0(x + 0x5B, y + offset, 0x3A);
        }
        switch (item) {
        case 9: func_80179034(D_8021DFCC, x + 10, y + 0x2E); break;
        case 10: func_80179034(D_8021DFD8, x + 10, y + 0x2E); break;
        case 11: func_80179034(D_8021DFE8, x + 20, y + 0x2E); break;
        case 12: func_80179034(D_8021DFF0, x + 20, y + 0x2E); break;
        case 13: func_80179034(D_8021DFF8, x + 20, y + 0x2E); break;
        case 14: func_80179034(D_8021E000, x + 20, y + 0x2E); break;
        case 15: func_80179034(D_8021E008, x + 20, y + 0x2E); break;
        case 16: func_80179034(D_8021E010, x + 20, y + 0x2E); break;
        }
        break;
    case 17:
        if (member >= 100)
            func_80179034(D_8021DF80, x + 0x10, y + 0x46);
        else
            func_80179034(D_8021E018, x + 10, y + 0x46);
        break;
    case 18:
        if (member >= 100)
            func_80179034(D_8021DF80, x + 0x10, y + 0x46);
        else
            func_80179034(D_8021E024, x + 10, y + 0x46);
        break;
    case 19:
        if (member >= 100)
            func_80179034(D_8021DF80, x + 0x10, y + 0x46);
        else
            func_80179034(D_8021E030, x + 0x22, y + 0x46);
        break;
    }
}

#undef CLIP4
#undef COMMAND

/* These aliases address 0x38-byte persistent characters by member index. */
#define CHARACTER_BYTE(id, offset) (*(u8 *)(0x80193BC0U + (id) * 56 + (offset)))
#define CHARACTER_HALF(id, offset) (*(u16 *)(0x80193BC0U + (id) * 56 + (offset)))

u8 func_001AD8CC(u16 item, u8 member, s32 group)
{
    u8 eligible = 1;
    u8 *cursor;
    u8 *end;
    switch (item) {
    case 1:
    case 2:
        if (member < 100) {
            u16 current = CHARACTER_HALF(member, 0x18);
            eligible = 0;
            if (current != 0 && !(CHARACTER_BYTE(member, 0x33) & 4))
                eligible = current < CHARACTER_HALF(member, 0x16);
        } else {
            u8 segments = func_00040FF4(0, member);
            u16 total = D_80190F82.entries[0];
            u16 third = total / 3;
            s32 maximum = third * segments;
            u16 current;
            if (segments == 3)
                maximum += (u16)(total % 3);
            current = D_80190F82.entries[member - 99];
            eligible = 0;
            if (current != 0 && !(*(u8 *)(0x80191010U + member) & 4))
                eligible = current < maximum;
        }
        break;
    case 3:
        cursor = D_801971F2[group].members;
        end = cursor + 5;
        do {
            if (*cursor != 0) {
                eligible = func_001AD8CC(1, *cursor, 0);
                if (eligible != 0)
                    break;
            }
            cursor++;
        } while ((s32)cursor < (s32)end);
        break;
    case 6:
        eligible = (*(u8 *)0x8021E3C8 >> 2) & 1;
        break;
    case 7:
        eligible = *(s32 *)0x8021E3C4 == 0;
        break;
    case 9: case 10: case 11: case 12:
    case 13: case 14: case 15: case 16:
        if (member < 100) {
            if (item == 9)
                eligible = CHARACTER_BYTE(member, 0x13) < 99;
            else if (item == 10)
                eligible = CHARACTER_HALF(member, 0x16) < 999;
            else if (func_00153898(0, member, item - 11) >= 999)
                return 0;
        } else {
            return 0;
        }
        break;
    case 17:
        eligible = 0;
        if (member < 100)
            eligible = CHARACTER_BYTE(member, 0x1B) < 100;
        break;
    case 18:
        eligible = 0;
        if (member < 100)
            eligible = CHARACTER_BYTE(member, 0x1B) != 0;
        break;
    case 19:
        eligible = member < 100;
        break;
    }
    return eligible;
}

#undef CHARACTER_BYTE
#undef CHARACTER_HALF

static void func_001ADB8C(void *a, s32 b, s32 n) {
    u16 k = n - 1;
    { { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xFD) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)((1) - 1) & ((0x01 << (12)) - 1)) << (0))); _g->second = (unsigned int)((u8 *)D_8021E3CC + (k * 0x100 + 0x200)); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (0))); _g->second = ((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE6) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (((unsigned int)(((unsigned int)(0xF3) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (0)))); _g->second = (((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(((((((16) * (16) + 1) >> 1) - 1) < (2047) ? ((((16) * (16) + 1) >> 1) - 1) : (2047)))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((1 << 11) + ((1) > (((16) * (1) / 8)) ? (1) : (((16) * (1) / 8))) - 1) / ((1) > (((16) * (1) / 8)) ? (1) : (((16) * (1) / 8))))) & ((0x01 << (12)) - 1)) << (0)))); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(1) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)((((16) * 1) + 7) >> 3) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (0))); _g->second = ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xF2) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (0))); _g->second = ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(((16) - 1) << 2) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)(((16) - 1) << 2) & ((0x01 << (12)) - 1)) << (0))); } };
    D_80200DD0(a, b, 0x1B);
}

static void func_001ADC8C(Vtx514 *v, s16 x0, s16 y0, s16 x1, s16 y1) {
    s32 cx = 160;
    s32 cy = 120;
    s16 sw = (x1 - x0 > 0 ? x1 - x0 : x0 - x1) - 1;
    s16 sh = (y1 - y0 > 0 ? y1 - y0 : y0 - y1) - 1;
    v[9].x = cx - x1;
    v[9].y = cy - y1;
    v[9].s = 0;
    v[9].t = sh << 6;
    v[10].x = cx - x1;
    v[10].y = cy - y0;
    v[10].s = 0;
    v[10].t = 0;
    v[11].x = cx - x0;
    v[11].y = cy - y0;
    v[11].s = sw << 6;
    v[11].t = 0;
    v[12].x = cx - x0;
    v[12].y = cy - y1;
    v[12].s = sw << 6;
    v[12].t = sh << 6;
}

/* Prepare the group display and select a member slot when the selection is enabled. */
static void func_001ADD4C(u8 group_index)
{
    s32 first_free;
    s32 occupied;
    s32 slot;
    s32 active_members;
    u8 candidate_count;
    u8 candidate_slots[5];
    void **first_resource = D_801EB290;

    if (*first_resource == 0) {
        *first_resource = func_0000978C(0x0218E9B4u, 0x14, -3, 0);
        D_801EB294 = func_0000978C(0x0218E9B4u, 0x14, -3, 1);
        D_801EB298 = func_0000978C(0x0218E9B4u, 0x14, -3, 2);
        D_801EB29C = func_0000978C(0x0218E9B4u, 0x14, -3, 3);
        D_801EB2A0 = func_0000978C(0x0218E9B4u, 0x14, -3, 4);
        D_801EB2A4 = func_0000978C(0x0218E9B4u, 0x14, -3, 5);
        D_801EB2A8 = func_0000978C(0x0218E9B4u, 0x14, -3, 6);
    }

    first_free = 0;
    occupied = 0;
    slot = 1;
    D_8021E3E0 = 0;
    D_8021E384 = group_index;
    do {
        if (g_player_character_records[slot].record.primary_class_id != 0) {
            occupied++;
        } else if (first_free == 0) {
            first_free = slot;
        }
        slot++;
    } while (slot < 100);

    if (occupied < 94) {
        D_8021E383 = 1;
    } else {
        D_8021E383 = 0;
    }
    D_8021E386 = first_free;

    slot = 0;
    active_members = 0;
    candidate_count = 0;
    for (; slot < 5; slot++) {
        u32 member_index = D_801971F2[group_index].members[slot];

        if (member_index != 0) {
            if (member_index >= 100) {
                if (D_8019532C[member_index] != 0) {
                    u32 blocked = D_80195480[member_index] & 4;
                    active_members += blocked == 0;
                }
            } else {
                const CharacterRecord *member = &g_scenario_character_records[member_index];
                if (member->hp != 0 && (member->status_flags & 4) == 0) {
                    u32 class_id = member->primary_class_id;
                    if ((class_id >= 81) | (slot == 0)) {
                        active_members++;
                        continue;
                    }
                    if (class_id != 0x37) {
                        candidate_slots[candidate_count] = slot;
                        candidate_count++;
                    }
                    active_members++;
                }
            }
        }
    }

    if (candidate_count == 0 || ((candidate_count == 1) & (active_members == 1))) {
        D_8021E383 = 0;
    }
    if (D_8021E383 != 0) {
        if ((s32)func_00022E60() % 100 < 75) {
            D_8021E383 = 1;
        } else {
            D_8021E383 = 0;
        }
        if (D_8021E383 != 0) {
            D_8021E385 = candidate_slots[(s32)func_00022E60() % candidate_count];
        }
    }
}

void func_001AE0C8(void) {
    void **p = D_801EB290;
    if (*p != 0) {
        D_80079618(0x218E9B4, 0x14, -0x11);
        *p = 0;
        D_801EB294 = 0;
        D_801EB298 = 0;
        D_801EB29C = 0;
        D_801EB2A0 = 0;
        D_801EB2A4 = 0;
        D_801EB2A8 = 0;
    }
}

void func_001AE13C(struct Panel *panel, s32 k) {
    u8 *o = (u8 *)panel;
    char buf[0x80];
    s16 *e = (s16 *)(k * 2 + (s32)o);
    if (e[0xC] != 0) {
        s32 x = (*(s32 *)((u8 *)(o) + (0x2C)));
        s32 y = (*(s32 *)((u8 *)(o) + (0x30)));
        CombatDrawCommand *g = g_display_list_cursor;
        g->first = 0xE7000000;
        g->second = 0;
        g_display_list_cursor = g + 1;
        D_8017C4B4(e[0xC]);
        bzero(buf, 0x20);
        if (D_8021E383 != 0) {
            u8 *m = g_squad_records[D_8021E384].members;
            func_000238B0(buf, (const char *)D_801ED430, &D_80195560_copy[m[D_8021E385]]);
            D_80179034(buf, x + 4, y + 2);
            D_80179034(D_801ED434, x + 4, y + 0x12);
        } else {
            D_80179034(D_801ED438, x + 5, y + 2);
        }
    }
}

#define DRAW_X(x) COMBAT_DRAW_FIELD((u32)(x) << 2, 12, 12)
#define DRAW_Y(y) COMBAT_DRAW_FIELD((u32)(y) << 2, 0, 12)

static __inline__ void draw_marker_rectangle(CombatDrawCommand *draw, s32 x, s32 y)
{
    u32 packed_right_x = DRAW_X(x + 22);
    u32 packed_left_x = DRAW_X(x + 6);
    g_display_list_cursor = draw + 1;
    draw[0].first = 0xE7000000u;
    draw[0].second = 0;
    g_display_list_cursor = draw + 2;
    y -= D_8021E1E0;
    draw[1].first = packed_right_x | ((0xE4000000u | DRAW_Y(y + 10)) & 0xFF000FFFu);
    draw[1].second = packed_left_x | DRAW_Y(y - 6);
}

static __inline__ void draw_member_sprite(s32 position)
{
    s32 layer, row, column, x, y;
    register u32 sync;
    void *const *resources;

    layer = position / 9;
    row = (position % 9) / 3;
    sync = 0xE7000000u;
    resources = D_801EB290;
    COMBAT_DRAW_PAIR(sync, 0);
    COMBAT_DRAW_PAIR(0xE200001C, 0x00504240);
    COMBAT_DRAW_PAIR(0xFCFF9BFF, 0xFF34FE7F);
    COMBAT_DRAW_PAIR(0xE3001201, 0x00002000);
    COMBAT_DRAW_PAIR(0xE3001001, 0);
    COMBAT_DRAW_PAIR(0xFB000000, D_8021E1D9);
    COMBAT_DRAW_PAIR(0xFD100000, (u32)resources[D_8021E1DB]);
    COMBAT_DRAW_PAIR(0xF5100000, 0x07080200);
    column = position - (position / 3) * 3;
    x = row * 10 + 155;
    x -= column * 19;
    x += layer * 10;
    y = (column * 6 + 64) + row * 15;
    y += layer * 10;
    D_8021E374 = x;
    D_8021E378 = y;
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x0737F125);
    COMBAT_DRAW_PAIR(sync, 0);
    COMBAT_DRAW_PAIR(0xF5100E00, 0x00080200);
    COMBAT_DRAW_PAIR(0xF2000000, 0x0006C07C);
    COMBAT_DRAW_PAIR(sync, 0);
    COMBAT_DRAW_PAIR(DRAW_X(x + 28) | ((0xE4000000u | DRAW_Y(y + 32)) & 0xFF000FFFu),
                     DRAW_X(x) | DRAW_Y(y));
    COMBAT_DRAW_PAIR(0xE1000000, 0);
    COMBAT_DRAW_PAIR(0xF1000000, 0x04000400);
    COMBAT_DRAW_PAIR(sync, 0);
    COMBAT_DRAW_PAIR(sync, 0);
}

/* Advance the group display, its selection marker and the selected member transfer. */
void func_001AE25C(void)
{
    s32 slot;
    const u16 *extended_hp;
    s32 position;

    slot = -1;
    while (++slot < 5) {
        u32 member_id;
        u32 status;
        extended_hp = D_8019532C;
        member_id = D_801971F2[D_8021E384].members[slot];
        if (member_id == 0) {
            continue;
        }
        if (member_id >= 100) {
            if (extended_hp[member_id] == 0) {
                continue;
            }
            status = D_80195480[member_id] & 4;
        } else {
            if (g_scenario_character_records[member_id].hp == 0) {
                continue;
            }
            status = g_scenario_character_records[member_id].status_flags & 4;
        }
        if (status == 0) {
            position = D_801971F2[D_8021E384].positions[slot];
            draw_member_sprite(position);
        }
    }

    if (D_8021E1DF == 1 && D_8021E1D9 == 32) {
        func_0015DF10(19);
    }
    if (++D_8021E1DC >= 4) {
        D_8021E1DC = 0;
        if (++D_8021E1DB >= 4) {
            D_8021E1DB = 0;
            if (++D_8021E1DF > 64) {
                D_8021E1DF = 64;
            }
        }
    }
    if ((D_8021E1DF >= 3 && D_8021E1DB >= 2) || D_8021E1DF >= 4) {
        if (D_8021E1D9 >= 16) {
            D_8021E1D9 -= 16;
        } else {
            D_8021E1D9 = 0;
        }
    } else if (D_8021E1DF != 0) {
        D_8021E1D9 = D_8021E1D9 < 240 ? D_8021E1D9 + 16 : 255;
    }

    if (D_8021E383 != 0) {
        if (D_8021E1DF >= 4) {
            s32 layer;
            s32 row;
            s32 column;
            s32 row_x;

            if (++D_8021E1DE >= D_8021E1AC[D_8021E1DD]) {
                ++D_8021E1DD;
                D_8021E1DE = 0;
                if (D_8021E1DD >= 20) {
                    D_8021E1DD = 20;
                }
            }
            position = D_801971F2[D_8021E384].positions[D_8021E385];
            layer = position / 9;
            row = (position % 9) / 3;
            row_x = row * 10 + 155;
            column = position - (position / 3) * 3;
            D_8021E374 = row_x - column * 19 + layer * 10;
            D_8021E378 = (column * 6 + 64) + row * 15 + layer * 10;

            COMBAT_DRAW_PAIR(0xFB000000, D_8021E1DA);
            COMBAT_DRAW_PAIR(0xFD180000, (u32)D_801EB290[D_8021E1C4[D_8021E1DD]]);
            COMBAT_DRAW_PAIR(0xF5180000, 0x07080200);
            COMBAT_DRAW_PAIR(0xE6000000, 0);
            COMBAT_DRAW_PAIR(0xF3000000, 0x070FF100);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            COMBAT_DRAW_PAIR(0xF5180800, 0x00080200);
            COMBAT_DRAW_PAIR(0xF2000000, 0x0003C03C);

            if (D_8021E1DD == 0) {
                D_8021E1E0 = 0;
            } else if (D_8021E1DD == 1) {
                D_8021E1E0 = 6;
            } else if (D_8021E1DD != 2) {
                if (D_8021E1DD == 3) {
                    D_8021E1E0 = 9;
                } else {
                    D_8021E1E0 = 8;
                }
            } else {
                D_8021E1E0 = 8;
            }
            draw_marker_rectangle(g_display_list_cursor, D_8021E374, D_8021E378);
            COMBAT_DRAW_PAIR(0xE1000000, 0);
            COMBAT_DRAW_PAIR(0xF1000000, 0x04000400);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
        }
    } else if (D_8021E1DF >= 4) {
        D_8021E1DD = 20;
    }

    if (D_8021E1DD < 20) {
        return;
    }
    if (D_8021E1DA >= 24) {
        D_8021E1DA -= 24;
        return;
    }

    if (D_8021E3E0 == 0) {
        if (D_8021E1E1 >= 9) {
            D_8021E3E0 = 1;
            D_8021E1E1 = 0;
        } else {
            ++D_8021E1E1;
        }
        if (D_801EB280 == 0) {
            s32 width;
            s32 offset;
            if (D_8021E383 != 0) {
                u32 member_id = D_801971F2[D_8021E384].members[D_8021E385];
                s32 name_width = func_0005148c(&g_scenario_character_records[member_id]);
                u16 template_width = D_801794C8(D_801ED434);
                width = name_width + (template_width - D_801794C8(D_8021E31C));
                if (width < D_801794C8(D_801ED430)) {
                    width = D_801794C8(D_801ED430);
                }
                offset = 8;
            } else {
                width = D_801794C8(D_801ED438);
                offset = 0;
            }
            D_801EB280 = func_00051eb0(0, 0, func_001AE13C, 158,
                                      170 - offset, 162, 174 - offset,
                                      156 - width / 2, 162 - offset,
                                      164 + width / 2, (s16)((u32)offset * 2 + 182u) - offset);
        }
    } else if (D_8021E3E0 == 2) {
        if (D_8021E1E1 >= 7) {
            if (D_8021E383 != 0) {
                u32 group_index = D_8021E384;
                u8 member_id = D_801971F2[group_index].members[D_8021E385];
                s32 item_slot = func_0014F300(group_index);
                u8 equipped_items = class_get_item_capacity(g_scenario_character_records[member_id].primary_class_id,
                                                  g_scenario_character_records[member_id].secondary_class_id);
                u8 destination_status;
                CharacterRecord56 *destination;
                CharacterRecord *record;
                u32 class_id;
                MapUnit *unit;

                for (slot = 0; slot < equipped_items;) {
                    ++slot;
                    ((u8 *)&D_801971F2[D_8021E384])[(u8)item_slot + 0xA] = 0;
                    --item_slot;
                }
                {
                    u32 offset = sizeof(DisplayGroupRecord) * D_8021E384;
                    u8 *selected_members = (u8 *)D_801971F2 + offset;
                    u32 member_base = (u32)D_801971F2;
                    selected_members[D_8021E385] = 0;
                    g_scenario_character_records[member_id].status_flags &= 0x7F;
                    member_base -= 2;
                    D_801971F2[D_8021E384].movement_type =
                        stage_squad_get_movement_type((u8 *)(sizeof(DisplayGroupRecord) * D_8021E384 + member_base));
                }
                {
                    u8 unit_group_index = D_8021E384;
                    unit = g_map_unit_ptrs[unit_group_index];
                    unit->unit_kind = D_801971F2[unit_group_index].movement_type;
                }
                if (unit->flags & 0x40) {
                    LegionRecord *record = &g_legion_records[func_0012E968(unit)];
                    record->move_type = stage_legion_get_movement_type((u8 *)record);
                    record->field_0A = 11 - func_0012E8EC(g_map_unit_ptrs[record->squads[0]]);
                }
                class_id = g_scenario_character_records[member_id].primary_class_id;
                inventory_add_and_equip_equipment(g_class_records[class_id].default_equipment_slot_0);
                inventory_add_and_equip_equipment(g_class_records[class_id].default_equipment_slot_1);
                inventory_add_and_equip_equipment(g_class_records[class_id].default_equipment_slot_2);
                inventory_add_and_equip_equipment(g_class_records[class_id].default_equipment_slot_3);
                inventory_add_and_equip_equipment(g_scenario_character_records[member_id].equipment_slot_0);
                inventory_add_and_equip_equipment(g_scenario_character_records[member_id].equipment_slot_1);
                inventory_add_and_equip_equipment(g_scenario_character_records[member_id].equipment_slot_2);
                inventory_add_and_equip_equipment(g_scenario_character_records[member_id].equipment_slot_3);
                destination_status = func_8016C048();
                record = &g_scenario_character_records[member_id];
                destination = &g_player_character_records[D_8021E386];
                func_00023460(record, &destination->record, sizeof(CharacterRecord));
                destination->record.status_flags = 0;
                destination->experience = 0;
                destination->field_36 = 0;
                destination->field_37 = 0;
                destination->field_34 = destination_status;
                func_00128E80();
            }
            D_8021E1DA = 255;
            D_8021E1E0 = 1;
            D_8021E1D9 = 0;
            D_8021E1DB = 0;
            D_8021E1DC = 0;
            D_8021E1DD = 0;
            D_8021E1DE = 0;
            D_8021E1DF = 0;
            D_8021E1E1 = 0;
            D_8021E3E0 = 3;
        } else {
            ++D_8021E1E1;
        }
        {
            Panel **dialog = &D_801EB280;
            if (*dialog == 0) {
                return;
            }
            func_00052284(*dialog);
            *dialog = 0;
            D_801F3618 = -1;
            D_801ED5B0 = -1;
        }
    }
}

#undef DRAW_X
#undef DRAW_Y

#define PAIR COMBAT_DRAW_PAIR
#define COORD(n) (((u32)(n) * 4) & 0xFFF)
#define RECT(x, y) { \
    PAIR(0xE4000000 | (COORD((x) + 16) << 12) | COORD((y) + 16), (COORD(x) << 12) | COORD(y)); \
    PAIR(0xE1000000, 0); \
    PAIR(0xF1000000, 0x04000400); \
}
#define LOAD_ICON(tex, pal) { \
    PAIR(0xFD500000, (u32)(tex)); \
    PAIR(0xF5500000, 0x07000000); \
    PAIR(0xE6000000, 0); \
    PAIR(0xF3000000, 0x0707F400); \
    PAIR(0xE7000000, 0); \
    PAIR(0xF5480400, 0); \
    PAIR(0xF2000000, 0x0003C03C); \
    PAIR(0xFD100000, (u32)(pal)); \
    PAIR(0xE8000000, 0); \
    PAIR(0xF5000100, 0x07000000); \
    PAIR(0xE6000000, 0); \
    PAIR(0xF0000000, 0x073FC000); \
    PAIR(0xE7000000, 0); \
}

void func_001AF188(Panel *panel, s32 slot) {
    s32 x, y, panel_x, panel_y;
    u16 selector;

    if (!((Panel *)((u32)panel + slot * 2))->field18)
        return;
    panel_x = panel->field2C;
    panel_y = panel->field30;
    g_display_list_cursor->first = 0xE7000000;
    g_display_list_cursor->second = 0;
    g_display_list_cursor++;
    y = panel_y + 16;
    func_000523b4(((Panel *)((u32)panel + slot * 2))->field18);
    x = panel_x + 12;
    PAIR(0xE3001001, 0);
    PAIR(0xFD180000, (u32)((PanelImages *)&D_801EB288)->frame);
    PAIR(0xF5180000, 0x07094150);
    PAIR(0xE6000000, 0);
    PAIR(0xF3000000, 0x070FF100);
    PAIR(0xE7000000, 0);
    PAIR(0xF5180800, 0x00094150);
    PAIR(0xF2000000, 0x0003C03C);
    PAIR(0xE7000000, 0);
    RECT(x, y);
    PAIR(0xE7000000, 0);

    y = panel_y + 12;
    PAIR(0xE7000000, 0);
    PAIR(0xE3001001, 0x8000);
    selector = D_801F0B50;
    if (selector & 0x8000) {
        LOAD_ICON((u8 *)((PaletteSlot *)&D_801EB28C)->palette + 0x200, ((PanelImages *)&D_801EB288)->palette);
    } else {
        LOAD_ICON((u8 *)D_801F3614 + ((selector << 8) + 0x100), D_801F3614);
    }
    PAIR(0xE7000000, 0);
    RECT(x, y);
    PAIR(0xE7000000, 0);
    PAIR(0xE7000000, 0);
}

#undef PAIR
#undef COORD
#undef RECT
#undef LOAD_ICON

void func_001AF754(struct Panel *o, s32 k) {
    char buf[0x80];
    s16 *e = (s16 *)(k * 2 + (s32)o);
    if (e[0xC] != 0) {
        s32 x = (*(s32 *)((u8 *)(o) + (0x2C)));
        s32 y = (*(s32 *)((u8 *)(o) + (0x30)));
        CombatDrawCommand *g = g_display_list_cursor;
        u16 id;
        void *s;
        g->first = 0xE7000000;
        g->second = 0;
        g_display_list_cursor = g + 1;
        D_8017C4B4(e[0xC]);
        bzero(buf, 0x20);
        id = D_801F0B50;
        if (id != 0) {
            signed char *name;
            if (id & 0x8000) {
                name = D_8016F5B0(id & 0x7FFF);
            } else {
                name = D_8016F4E0(id);
            }
            func_000238B0(buf, D_801ED428, name);
            s = buf;
        } else {
            s = D_801ED42C;
        }
        D_80179034(s, x + 5, y + 2);
    }
}

void func_001AF828(s32 k) {
    if ((u16)k != 0) {
        D_801DE440(k);
    } else {
        s32 w = (u16)D_801794C8(D_801ED42C);
        D_801EB284 = D_8017BFB0(4, 0, func_001AF754, 0x9E, 0x7E, 0xA2, 0x82, (s16)(0x9C - (w >> 1)), 0x76,
                                   (s16)((w >> 1) + 0xA4), 0x8A);
        D_8020CDA0(0x2D3);
        D_801F0B50 = k;
    }
}

s32 func_001AF8F0(void)
{
    s32 candidates[17];
    s32 selected = -1;
    s32 count, marked, slot, ordinal;
    s32 bit, entry;

    memset_00023780(candidates, sizeof(candidates));
    marked = 0;
    count = 0;
    for (slot = 0; slot < D_801F0FE2.count; slot++) {
        bit = D_801F1024[slot];
        if (((D_80196A38[bit / 8] >> (bit % 8)) & 1) == 0) {
            candidates[count++] = slot;
            marked += D_801F0FE2.flags[slot] >> 15;
        }
    }
    candidates[count] = -1;
    if (count != 0) {
        if (marked != 0) {
            if (count == marked || (s32)func_00022e60() % 100 < 76) {
                ordinal = (s32)func_00022e60() % marked;
                for (slot = 0; candidates[slot] != -1; slot++) {
                    entry = candidates[slot];
                    if (D_801F0FE4[entry] & 0x8000) {
                        if (ordinal == 0) {
                            selected = entry;
                            break;
                        }
                        ordinal--;
                    }
                }
            } else {
                for (slot = 0; candidates[slot] != -1; slot++) {
                    entry = candidates[slot];
                    if (!(D_801F0FE4[entry] & 0x8000)) {
                        selected = entry;
                        break;
                    }
                }
            }
        } else {
            selected = candidates[0];
        }
    }
    if (selected != -1) {
        bit = D_801F1024[selected];
        D_80196A38[bit / 8] |= 1 << (bit % 8);
    }
    return selected;
}

#define LOAD_FRAME(i) boot_command_stream_dispatch(0x0218E9B4, 21, -3, i)
#define RANDOM_MOD(n) ((s32)func_00022e60() % (n))

void func_001AFB74(s8 slot)
{
    u8 cells[3], sum;
    s32 i;

    if (slot >= 0) {
        D_801F0B50 = D_801F0FE4[slot];
        if (D_801F0B50 & 0x8000) {
            u16 key = D_801F0B50 & 0x7FFF;
            i = (u16)inventory_find_equipment_index(key);
            if (i == 0x1FF) {
                for (i = 0; i < 278; i++) {
                    if (g_equipment_inventory[i].field00 == 0) {
                        g_equipment_inventory[i].field00 = key;
                        g_equipment_inventory[i].field03 = 1;
                        break;
                    }
                }
            } else g_equipment_inventory[i].field03++;
            if (g_equipment_inventory[i].field03 >= 100) g_equipment_inventory[i].field03 = 99;
        } else {
            i = (u16)inventory_find_item_index(D_801F0B50);
            if (i == 0x1FF) {
                for (i = 0; i < 40; i++) {
                    if (g_item_inventory[i].field00 == 0) {
                        g_item_inventory[i].field00 = D_801F0B50;
                        g_item_inventory[i].field03 = 1;
                        break;
                    }
                }
            } else g_item_inventory[i].field03++;
            if (g_item_inventory[i].field03 >= 100) g_item_inventory[i].field03 = 99;
        }
    } else D_801F0B50 = 0;

    func_00132CBC();
    D_801F0BC0 = slot;
    D_801EB2AC[0] = LOAD_FRAME(0);
    D_801EB2B0 = LOAD_FRAME(1);
    D_801EB2B4 = LOAD_FRAME(2);
    D_801EB2B8 = LOAD_FRAME(3);
    D_801EB2BC = LOAD_FRAME(4);
    D_801EB2C0[0] = LOAD_FRAME(5);
    D_801F0DE8[0] = -1;
    D_801F4014[0] = D_8018F58C->target_x - D_8018F58C->eye_x;
    D_801F4018[0] = D_8018F58C->target_z - D_8018F58C->eye_z;
    D_801F3628[0] = D_8018F58C->target_x;
    D_801F3688[0] = D_8018F58C->target_z;
    D_801F4020 = 1;
    D_801F0BD1 = 0;
    if (D_801F3628[0] < -5.0f) cells[0] = 0;
    else if (D_801F3628[0] < 5.0f) cells[0] = 1;
    else cells[0] = 2;
    if (D_801F3688[0] > 0.0f) cells[0] += 3;

    {
        s32 column_step = 1;
        s32 selected_cell;
        selected_cell = ((cells[0] + 3) % 6 + RANDOM_MOD(3)) % 3;
        cells[0] = selected_cell + ((u8)((u32)cells[0] / 3) == 0 ? 3 : 0);
        selected_cell = (((cells[0] + 3) % 6 + column_step) + RANDOM_MOD(2)) % 3;
        cells[1] = selected_cell + ((u8)((u32)cells[0] / 3) == 0 ? 3 : 0);
    }
    sum = (u32)cells[0] % 3 + (u32)cells[1] % 3;
    if (sum == 1) cells[2] = !(u8)((u32)cells[1] / 3) ? 5 : 2;
    else if (sum == 2) cells[2] = !(u8)((u32)cells[1] / 3) ? 4 : 1;
    else cells[2] = (u8)((u32)cells[1] / 3) ? 0 : 3;

    for (i = 0; i < 3; i++) {
        D_801F362C[i] = D_801F0DB8[0] + 1.0f + (u8)((u32)cells[i] % 3) *
            (D_801F0DB8[2] - D_801F0DB8[0] - 2.0f - 4.0f) / 2.0f + RANDOM_MOD(5);
        D_801F368C[i] = D_801F0DB8[1] + 1.0f + (u8)((u32)cells[i] / 3) *
            (D_801F0DB8[3] - D_801F0DB8[1] - 2.0f - 4.0f) + RANDOM_MOD(5);
    }
    if (D_801F0B50) {
        D_801F3628[4] = D_801F0DB8[0] + (D_801F0DC0 - D_801F0DB8[0]) * D_801F1004[slot] / 255.0f;
        D_801F368C[3] = D_801F0DBC + (D_801F0DC4 - D_801F0DBC) * D_801F1014[slot] / 255.0f;
    } else {
        D_801F3628[4] = D_801F0DB8[0] + 1.0f + RANDOM_MOD((s32)(D_801F0DC0 - D_801F0DB8[0] - 2.0f));
        D_801F368C[3] = D_801F0DBC + 1.0f + RANDOM_MOD((s32)(D_801F0DC4 - D_801F0DBC - 2.0f));
    }
    func_0011A850(D_801F3640, D_801F3628, D_801F3688, D_801F36A8, D_801F3A50, 5);
    func_001466E4(2);
}

#undef LOAD_FRAME
#undef RANDOM_MOD

#define PAIR COMBAT_DRAW_PAIR
#define Y_COORD(y) (((u32)(y) * 4) & 0xFFF)
#define RELEASE(frame) boot_command_stream_resource_node_dispatch(0x0218E9B4, 21, -20, frame)

void func_001B044C(void)
{
    s32 center = 160;
    s32 y = (255 - D_8021E03D[D_8021E1E2][0]) / 12 + 92;
    PAIR(0xE7000000, 0);
    PAIR(0xE200001C, 0x005041C8);
    PAIR(0xFCFF9BFF, 0xFF34FE7F);
    PAIR(0xE3001201, 0x2000);
    PAIR(0xE3001001, 0);
    PAIR(0xFB000000, D_8021E03D[D_8021E1E2][0]);
    PAIR(0xFD180000, (u32)D_801EB2AC[D_8021E03E[D_8021E1E2][0] >= 10 ? D_8021E03E[D_8021E1E2][0] - 10 : D_8021E03E[D_8021E1E2][0]]);
    PAIR(0xF5180000, 0x07094150);
    PAIR(0xE6000000, 0);
    PAIR(0xF3000000, 0x073FF080);
    PAIR(0xE7000000, 0);
    PAIR(0xF5181000, 0x94150);
    PAIR(0xF2000000, 0x7C07C);
    PAIR(0xE7000000, 0);
    PAIR(0xE4000000 | (Y_COORD(center + 16) << 12) | Y_COORD(y + 32), (Y_COORD(center - 16) << 12) | Y_COORD(y));
    PAIR(0xE1000000, (D_8021E03E[D_8021E1E2][0] >= 10) << 26);
    PAIR(0xF1000000, 0x04000400);
    PAIR(0xE7000000, 0);
    PAIR(0xE7000000, 0);

    if (++D_8021E1E3 >= (u32)(D_8021E03C[D_8021E1E2][0] >> 1)) {
        D_8021E1E3 = 0;
        if (++D_8021E1E2 >= 36U && D_801F4020) D_8021E1E2 = 27;
    }
    if (!D_8021E03D[D_8021E1E2][0]) {
        if (D_801EB284 == 0) {
            u16 item;
            func_001466E4(0);
            item = D_801F0B50;
            if (item) func_00132B80(item);
            else {
                s32 width = func_0004f3c8(D_801ED42C);
                s32 half_width = width >> 1;
                D_801EB284 = func_00051eb0(4, 0, func_001AF754, 158, 126, 162, 130, 156 - half_width, 118, 164 + half_width, 138);
                func_0015DF10(0x2D3);
                D_801F0B50 = item;
            }
        }
        D_8021E1E5 += 32;
        if (D_8021E1E5 >= (u32)(D_8021E108[D_8021E1E4][0] >> 1)) {
            D_8021E1E4++;
            D_8021E1E5 = 0;
        }
        if (D_8021E108[D_8021E1E4][0] == 255) {
            D_8021E1E4 = 6;
            D_8021E1E5 = 0;
            if (D_8021E1E6 >= 64) D_8021E1E6 -= 64; else D_8021E1E6 = 0;
            if (D_8021E1E7 >= 16) D_8021E1E7 -= 16; else D_8021E1E7 = 0;
        } else {
            D_8021E1E7 = D_8021E1E7 >= 224 ? 255 : D_8021E1E7 + 32;
        }
    }
    if (D_8021E03C[D_8021E1E2][0] == 255) {
        D_8021E1E3 = 0;
        if (D_8021E1E6 == 0 && D_801F0BD1 == 0) {
            func_001324E8();
            D_8021E1E2 = 0;
            D_8021E1E3 = 0;
            D_8021E1E4 = 0;
            D_8021E1E5 = 0;
            D_8021E1E6 = 255;
            D_8021E1E7 = 0;
            RELEASE(0);
            RELEASE(1);
            RELEASE(2);
            RELEASE(3);
            RELEASE(4);
            RELEASE(5);
            D_801EB2AC[0] = 0;
            D_801EB2B0 = 0;
            D_801EB2B4 = 0;
            D_801EB2B8 = 0;
            D_801EB2BC = 0;
            D_801EB2C0[0] = 0;
        }
    }
}

#undef PAIR
#undef Y_COORD
#undef RELEASE

static __inline__ void unlink_unit(MapUnit *unit, s32 single)
{
    func_0010746C(unit);
    if (unit->flags & 0x20000) {
        unit->flags &= ~0x20000;
        D_8021E1E8 = 30;
    } else if (single) {
        unit->flags &= ~0x20;
    }
    if (unit->word_78 & 0x10) {
        g_map_unit_ptrs[unit->words_7c[0]]->word_78 &= ~0x10;
    }
    unit->words_7c[0] = -1;
    unit->word_78 &= ~0x10;
    unit->flags &= ~0x02000000;
}

static __inline__ void finish_unit(MapUnit *unit)
{
    func_00118D0C((RuntimeUnit *)unit);
    unit->flags = (unit->flags & ~1) | 0x20;
    func_00129918(unit);
    func_00147BDC(unit);
}

s32 func_001B0B0C(s32 group)
{
    MapUnit *unit, *leader;
    s32 row, all_ready;
    s32 i;
    s32 finished = 0;
    if (group < 0) return 0;
    leader = g_map_unit_ptrs[group];
    switch (D_8021E1E8) {
    case 0:
        D_8021E1E8++;
        if (!(leader->flags & 0x40)) {
            unlink_unit(leader, 1);
        } else {
            u32 member_row = func_0012E968(leader);
            u8 *members;
            D_8021E1E8 = 2;
            for (i = 0; i < 5; i++) {
                members = D_801969BA[member_row];
                if (members[i] != 0xFF) {
                    unit = g_map_unit_ptrs[members[i]];
                    unlink_unit(unit, 0);
                }
            }
        }
        func_0015DF10(0x17C);
        break;
    case 1:
        unit = leader;
        if (!(unit->flags & 0x40)) {
            if (!func_00147DA0((s32)unit)) break;
            finish_unit(unit);
        } else {
            u8 *members;
            row = func_0012E968(unit);
            all_ready = 1;
            members = D_801969BA[row];
            for (i = 0; i < 5; i++) {
                if (members[i] != 0xFF) {
                    unit = g_map_unit_ptrs[members[i]];
                    if (func_00147DA0((s32)unit)) finish_unit(unit);
                    else all_ready = 0;
                }
            }
            if (!all_ready) break;
            D_801969B9[row][0] &= ~4;
        }
        D_8021E1E8 = 0;
        D_801F3658 = -1;
        D_801F0DE0 = 0;
        D_801F0DE8[0] = 0;
        D_801F365D &= ~1;
        finished = 1;
        break;
    default:
        unit = leader;
        if (--D_8021E1E8 == 1) {
            if (!(unit->flags & 0x40)) {
                unit->flags &= ~0x20;
            } else {
                u8 *members = D_801969BA[func_0012E968(unit)];
                for (i = 0; i < 5; i++) {
                    if (members[i] != 0xFF) g_map_unit_ptrs[members[i]]->flags &= ~0x20;
                }
            }
        }
        break;
    }
    return finished;
}

void func_001B0F78(void)
{
    if (D_8021E1E9 == 0) {
        if (func_001A9290(0, D_801F3658, &D_8021E37C, &D_8021E37E) == 0) {
            stage_squad_compact_items(&g_squad_records[D_801F3658]);
            if (D_8021E37C == 0) {
                MapUnit **unit_slot;
                D_801F0DE0 = 4;
                unit_slot = &g_map_unit_ptrs[D_801F3658];
                D_801F0FE1 = func_0012F530(*unit_slot);
                D_801F0FDF = 2;
                D_801F0FE0 = 2;
            } else {
                D_8021E1E9++;
            }
        }
    } else if (func_001B0B0C(D_801F3658)) {
        D_8021E1E9 = 0;
    }
}

/* Inlining this read keeps KMC from holding the array base across the release call. */
static inline void *first_group_resource(void)
{
    return D_801EB290[0];
}

void func_001B1070(void)
{
    float outputs[9];
    D_80210219 = 0x22;
    if (D_8021E1EA == 0) {
        if (func_001A9290(1, -1, &D_8021E380, &D_8021E382)) return;
        switch (D_8021E380) {
        case 21:
            if (D_801F105A[0] < 196) D_801F105A[0] += 60;
            else D_801F105A[0] = 255;
            break;
        case 22:
            func_001AFB74(func_001AF8F0());
            break;
        case 23:
            D_801F0B94 = 116;
            D_801F0B98 = 82;
            D_801ED5B0 = -1;
            D_801F3618 = D_8021E382;
            func_001ADD4C(D_8021E382);
            break;
        default: goto finish;
        }
        D_8021E1EA = 1;
        return;
    }
    switch (D_8021E380) {
    case 21:
        break;
    case 23:
        if ((*D_800C4BDC & (D_801F0CA0->field00 | D_801F0CA0->field02)) && D_8021E3E0 == 1) {
            D_8021E3E0 = 2;
            return;
        }
        if (D_8021E3E0 != 3) return;
        break;
    case 22:
        func_00147FA8();
        if (D_801F4020 < 176U && D_801F0BD1 == 0) {
            float dx, dz, sample_x, sample_z;
            ScenarioCamera *camera;
            func_0011A9B8(D_801F4020 / 175.0f, outputs, outputs + 1, D_801F3640,
                          D_801F3628, D_801F3688, D_801F36A8, D_801F3A50, 5);
            camera = D_8018F58C;
            sample_z = outputs[1];
            sample_x = outputs[0];
            dx = camera->target_x - camera->eye_x;
            dz = camera->target_z - camera->eye_z;
            camera->target_x = (camera->target_x + sample_x) / 2.0f;
            camera->target_z = (camera->target_z + sample_z) / 2.0f;
            camera->eye_x = camera->target_x - dx;
            camera->eye_z = camera->target_z - dz;
            camera->eye_x = camera->target_x - sinf(D_801F4020 * D_8021E320 / D_8021E328) * D_801F4018[0];
            {
                ScenarioCamera *next_camera = D_8018F58C;
                next_camera->eye_z = next_camera->target_z - func_00020bf0(D_801F4020 * D_8021E320 / D_8021E328) * D_801F4018[0];
            }
            D_801F4020++;
            return;
        }
        if (D_801F0BD1 < 64) {
            D_801F4020 = 0;
            D_801F0BD1++;
            return;
        }
        if (!(*D_800C4BDC & (D_801F0CA0->field00 | D_801F0CA0->field02))) return;
        D_801F0BD1 = 0;
        D_801F0DE8[0] = 0;
        break;
    default:
        return;
    }
finish:
    if (first_group_resource()) {
        boot_command_stream_resource_node_dispatch(0x0218E9B4, 20, -17);
        D_801EB290[0] = 0;
        D_801EB294 = 0;
        D_801EB298 = 0;
        D_801EB29C = 0;
        D_801EB2A0 = 0;
        D_801EB2A4 = 0;
        D_801EB2A8 = 0;
    }
    D_801F0DE0 = 3;
    D_801F3658 = -1;
    D_801F0FE0 = 2;
    D_8021E382 = 0;
    D_8021E380 = 0;
    D_8021E1EA = 0;
    D_801F0DE8[0] = 0;
    D_80210219 = 0x11;
    D_801F365D |= 1;
}

/* Define these after use so KMC loads the named constants directly. */
static const f64 D_8021E1F0 = 0.01745;
static const f64 D_8021E1F8 = 0.0175;
static const f64 D_8021E200 = 4.8;
