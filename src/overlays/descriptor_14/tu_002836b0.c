#include "common/ob64_runtime_strings.h"
#include "game/actor_queries.h"
#include "game/battle_clash.h"
#include "game/battle_roster_types.h"
#include "game/battle_scene.h"
#include "game/boot_archive_record.h"
#include "game/character_display_records.h"
#include "game/character_record.h"
#include "game/cutscene_panels.h"
#include "game/cutscene_scene.h"

extern u8 D_8022A921[][2];
void memset_00023780(void *buffer, int bytes);

typedef struct {
    s16 remaining;
    s16 duration;
    u8 field_04;
    u8 field_05;
    u8 field_06;
    u8 state;
    u8 field_08;
    u8 field_09;
    u8 field_0A;
    u8 field_0B;
} CutsceneFadeState;

extern CharacterRecord D_80195560_copy[];
extern CharacterRecord56 D_80193BC0_copy[];
extern char *g_unique_character_names[];
extern CutsceneFadeState *g_cutscene_fade_state;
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

static s8 D_8022AC40[0x40];

void *resource_free(void *);
void *func_00001330(unsigned int size);
void bzero(void *p, s32 n);
void func_002827EC(s32 a, s32 b);
u32 D_8009DAF4(u32 handle);
void *D_8009DBB8(void *dst, u32 handle);
u32 func_0000ABE0(const u8 *p);
void *resource_alloc_tree_scan(u32);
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
        if (D_80195560_copy[character_index].primary_class_id == primary_class_id) {
            return &D_80195560_copy[character_index];
        }
    }
    for (character_index = 0; character_index < 100; character_index++) {
        if (D_80193BC0_copy[character_index].record.primary_class_id == primary_class_id) {
            return &D_80193BC0_copy[character_index];
        }
    }
    if (primary_class_id >= 0x54) {
        return g_unique_character_names[primary_class_id];
    }
    return 0;
}

void cutscene_fade_start(s32 duration, s32 field_04, s32 field_05, s32 field_06, s32 field_0A, s32 field_09) {
    CutsceneFadeState *fade;
    if (g_cutscene_fade_state == 0) {
        g_cutscene_fade_state = func_00001330(sizeof(*fade));
        bzero(g_cutscene_fade_state, sizeof(*fade));
        func_002827EC(-2, -1);
    } else if (g_cutscene_fade_state->state == 1) {
        g_cutscene_fade_state->state = 0;
        func_002827EC(-2, -1);
    } else {
        g_cutscene_fade_state->state = 2;
    }
    fade = g_cutscene_fade_state;
    fade->duration = duration;
    fade->field_04 = field_04;
    fade->field_05 = field_05;
    fade->field_06 = field_06;
    fade->field_09 = field_09;
    fade->remaining = fade->duration;
    if (field_0A != -1) {
        fade->field_0A = field_0A;
        fade->field_08 = field_0A;
    } else {
        fade->field_0A = fade->field_08;
    }
}

void cutscene_fade_stop(void) {
    if (g_cutscene_fade_state != 0) {
        g_cutscene_fade_state->state = 1;
    }
}

int cutscene_fade_get_remaining(void) {
    if (g_cutscene_fade_state != 0) {
        return g_cutscene_fade_state->remaining;
    }
    return 0;
}

void *cutscene_load_archive_entry(s32 archive_id, s32 index) {
    void *out = resource_alloc_tree_scan(D_8009DAF4(archive_id));
    s32 entry_id;
    s32 size;
    u8 *raw;
    D_8009DBB8(out, archive_id);
    entry_id = ((s32 *)out)[index];
    size = D_8009DAF4(entry_id);
    func_000016C4(out);
    raw = resource_alloc_tree_scan(size);
    D_8009DBB8(raw, entry_id);
    if (raw[2] == '-' && raw[3] == 'l' && raw[4] == 'h') {
        ResourceArchiveInput input = D_8022ABA8.input;
        ResourceArchiveRequest request = D_8022ABA8.request;
        input.buffer = raw;
        input.size = size;
        boot_resource_archive_load_many(&input, &request, 1);
        out = request.buffer;
    } else {
        out = func_00001330(func_0000ABE0(raw));
        func_0000A510(out, raw);
    }
    func_000016C4(raw);
    return out;
}

void func_00283B30(void) {
    CutsceneSceneManager *state = *(CutsceneSceneManager **)0x8022A974;

    if (state->field_1CB1 == 0) {
        state->field_1CB1 = 1U;
    }
}

void func_00283B50(void) {
    CutsceneSceneManager *state = *(CutsceneSceneManager **)0x8022A974;

    if (state->field_1CB1 != 0) {
        state->field_1CB1 = 0U;
    }
}

s8 *cutscene_actor_format_name(int slot)
{
    QueryActor *actor = g_cutscene_scene_manager->actors[slot];
    BattleRosterRecord *record;
    int index;

    if (actor == 0) {
        return 0;
    }
    if (actor->battle_roster_index >= 20) {
        return 0;
    }
    record = &g_battle_scene_context->roster[actor->battle_roster_index];
    if (record->primary_class_id.word == 0) {
        return 0;
    }
    memset_00023780(D_8022AC00, 0x40);
    strcpy_0002c950((unsigned char *)D_8022AC00, g_player_character_records[record->member_index].record.name);
    for (index = 0; D_8022A921[index][0] != 0xFF; index++) {
        if (D_8022A921[index][0] == record->primary_class_id.word) {
            strcat_0002ca20((unsigned char *)D_8022AC00, (const unsigned char *)name_suffixes[index]);
        }
    }
    return D_8022AC00;
}

s8 *cutscene_format_leader_name(void)
{
    int memberIndex = D_801971F2[g_battle_side0_source.squad_index].members[0];
    u8 classId = g_player_character_records[memberIndex].record.primary_class_id;
    int index;

    if (classId == 0) {
        return 0;
    }
    memset_00023780(D_8022AC40, 0x40);
    strcpy_0002c950((unsigned char *)D_8022AC40, g_player_character_records[memberIndex].record.name);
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
