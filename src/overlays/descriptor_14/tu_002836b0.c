#include "game/battle_clash.h"
#include "game/battle_roster_types.h"
#include "game/battle_scene.h"
#include "game/boot_archive_record.h"
#include "game/cutscene_panels.h"
#include "game/cutscene_scene.h"
#include "game/ovl14_names.h"

typedef struct {
    u8 record_bytes[0x34];
} ScenarioRosterRow;

typedef struct {
    u8 record_bytes[0x38];
} ArmyRosterRow;

typedef struct {
    s16 h0;
    s16 h2;
    u8 b4;
    u8 b5;
    u8 b6;
    u8 b7;
    u8 b8;
    u8 b9;
    u8 bA;
    u8 bB;
} StFC10;

extern ScenarioRosterRow D_80195560_copy[];
extern ArmyRosterRow D_80193BC0_copy[];
extern char *g_unique_character_names[];
extern StFC10 *g_cutscene_fade_state;
extern ResourceArchiveTemplate D_8022ABA8;
extern s8 D_8022AC00[];

static s8 *name_suffixes[] = {
    (s8 *)0x8022ABB8, (s8 *)0x8022ABB8, (s8 *)0x8022ABB8, (s8 *)0x8022ABB8,
    (s8 *)0x8022A800, (s8 *)0x8022A814, (s8 *)0x8022A820, (s8 *)0x8022A82C,
    (s8 *)0x8022A83C, (s8 *)0x8022A84C, (s8 *)0x8022A85C, (s8 *)0x8022A860,
    (s8 *)0x8022A864, (s8 *)0x8022A874, (s8 *)0x8022ABB8, (s8 *)0x8022A878,
    (s8 *)0x8022ABB8, (s8 *)0x8022A88C, (s8 *)0x8022A890, (s8 *)0x8022ABB8,
    (s8 *)0x8022ABB8, (s8 *)0x8022A894,
};

extern u8 D_801971F2[][0x19];

static s8 D_8022AC40[0x40];

void *resource_free(void *);
void *func_00001330(unsigned int size);
void bzero(void *p, s32 n);
void func_002827EC(s32 a, s32 b);
u32 D_8009DAF4(u32 handle);
void *D_8009DBB8(void *dst, u32 handle);
u32 func_0000ABE0(const u8 *p);
void * resource_alloc_tree_scan(u32);
void *func_000016C4(void *ptr);
u32 func_0000A510(u8 *dst, const u8 *src);

void func_002836B0(signed char value)
{
    *(signed char *)0x8018FC19 = value;
}

unsigned char func_002836BC(void)
{
    return *(unsigned char *)0x8022A980;
}

s32 cutscene_panel_get_status(s32 slot)
{
    PanelSlot *record = g_cutscene_scene_manager->panel_slots[slot];
    Panel *panel;
    u8 found = 0;

    if (record == 0) {
        return -5;
    }
    panel = g_panel_list->link04;
    while (panel != 0) {
        PanelContent *content = panel->content;
        if (content != 0 && content->key == record->key) {
            found = 1;
            break;
        }
        panel = panel->link04;
    }
    if (found != 0) {
        return record->status;
    }
    return -6;
}

void func_00283740(void)
{
}

void cutscene_panel_free_slot(s32 slot)
{
    u8 index = 0;
    u8 end = 14;
    u32 current;

    if (slot != -1) {
        index = slot;
        end = slot + 1;
    }

    current = (u8)index;
    if (current < end) {
        /* Preserve the narrow comparison, then carry the word bound through the loop. */
        u32 last = end;
        do {
            PanelSlot *record = g_cutscene_scene_manager->panel_slots[current];
            ++index;
            if (record != 0) {
                resource_free(record->field10);
                resource_free(record->field08);
                resource_free(record->field04);
                resource_free((u8 *)record);
                g_cutscene_scene_manager->panel_slots[current] = 0;
            }
            current = (u8)index;
        } while (current < last);
    }
}

/* Find a persistent character by primary class ID, with the fixed name table as fallback. */
void *cutscene_find_character_by_class(s32 primary_class_id) {
    s32 character_index;
    for (character_index = 0; character_index < 100; character_index++) {
        if (D_80195560_copy[character_index].record_bytes[0x11] == primary_class_id) {
            return &D_80195560_copy[character_index];
        }
    }
    for (character_index = 0; character_index < 100; character_index++) {
        if (D_80193BC0_copy[character_index].record_bytes[0x11] == primary_class_id) {
            return &D_80193BC0_copy[character_index];
        }
    }
    if (primary_class_id >= 0x54) {
        return g_unique_character_names[primary_class_id];
    }
    return ((void *)0);
}

void cutscene_fade_start(s32 a, s32 b, s32 c, s32 d, s32 e, s32 f) {
    StFC10 *p;
    if (g_cutscene_fade_state == ((void *)0)) {
        g_cutscene_fade_state = func_00001330(0xC);
        bzero(g_cutscene_fade_state, 0xC);
        func_002827EC(-2, -1);
    } else if (g_cutscene_fade_state->b7 == 1) {
        g_cutscene_fade_state->b7 = 0;
        func_002827EC(-2, -1);
    } else {
        g_cutscene_fade_state->b7 = 2;
    }
    p = g_cutscene_fade_state;
    p->h2 = a;
    p->b4 = b;
    p->b5 = c;
    p->b6 = d;
    p->b9 = f;
    p->h0 = (*(u16 *)((u8 *)(p) + (2)));
    if (e != -1) {
        p->bA = e;
        p->b8 = e;
    } else {
        p->bA = p->b8;
    }
}

void cutscene_fade_stop(void) {
    if (g_cutscene_fade_state != ((void *)0)) {
        g_cutscene_fade_state->b7 = 1;
    }
}

int cutscene_fade_get_remaining(void) {
    if (g_cutscene_fade_state != ((void *)0)) {
        return *(s16 *)g_cutscene_fade_state;
    }
    return 0;
}

void *cutscene_load_archive_entry(s32 id, s32 k) {
    void *out = resource_alloc_tree_scan(D_8009DAF4(id));
    s32 e;
    s32 size;
    u8 *raw;
    D_8009DBB8(out, id);
    e = ((s32 *)out)[k];
    size = D_8009DAF4(e);
    func_000016C4(out);
    raw = resource_alloc_tree_scan(size);
    D_8009DBB8(raw, e);
    if (raw[2] == '-' && raw[3] == 'l' && raw[4] == 'h') {
        ResourceArchiveInput arc = D_8022ABA8.input;
        ResourceArchiveRequest req = D_8022ABA8.request;
        arc.buffer = raw;
        arc.size = size;
        boot_resource_archive_load_many(&arc, &req, 1);
        out = req.buffer;
    } else {
        out = func_00001330(func_0000ABE0(raw));
        func_0000A510(out, raw);
    }
    func_000016C4(raw);
    return out;
}

void func_00283B30(void) {
    unsigned char *state = *(unsigned char **)0x8022A974;

    if (*(unsigned char *)(state + 0x1CB1) == 0) {
        *(unsigned char *)(state + 0x1CB1) = 1U;
    }
}

void func_00283B50(void) {
    unsigned char *state = *(unsigned char **)0x8022A974;

    if (*(unsigned char *)(state + 0x1CB1) != 0) {
        *(unsigned char *)(state + 0x1CB1) = 0U;
    }
}

s8 *cutscene_actor_format_name(int slot)
{
    u8 *actor = (u8 *)g_cutscene_scene_manager->actors[slot];
    BattleRosterRecord *record;
    int index;

    if (actor == 0) {
        return 0;
    }
    if (actor[0x147] >= 20) {
        return 0;
    }
    record = &g_battle_scene_context->roster[actor[0x147]];
    if (record->primary_class_id.word == 0) {
        return 0;
    }
    memset_00023780(D_8022AC00, 0x40);
    strcpy_0002c950((unsigned char *)D_8022AC00, (const unsigned char *)g_player_character_records[record->member_index]);
    for (index = 0; D_8022A921[index][0] != 0xFF; index++) {
        if (D_8022A921[index][0] == record->primary_class_id.word) {
            strcat_0002ca20((unsigned char *)D_8022AC00, (const unsigned char *)name_suffixes[index]);
        }
    }
    return D_8022AC00;
}

s8 *cutscene_format_leader_name(void)
{
    int memberIndex = D_801971F2[g_battle_side0_source.squad_index][0];
    u8 classId = g_player_character_records[memberIndex][0x11];
    int index;

    if (classId == 0) {
        return 0;
    }
    memset_00023780(D_8022AC40, 0x40);
    strcpy_0002c950((unsigned char *)D_8022AC40, (const unsigned char *)g_player_character_records[memberIndex]);
    for (index = 0; D_8022A921[index][0] != 0xFF; index++) {
        if (D_8022A921[index][0] == classId) {
            strcat_0002ca20((unsigned char *)D_8022AC40, (const unsigned char *)name_suffixes[index]);
            break;
        }
    }
    return D_8022AC40;
}

int func_00283D94(int end, int start, int step, int duration)
{
    return (end - start) * step / duration + start;
}
