#include "common/types.h"
#include "game/army_org_inventory_menu.h"
#include "game/army_records.h"
#include "game/boot_memory_copy.h"
#include "game/character_equipment_preview.h"
#include "game/class_comparison.h"
#include "game/loader_scene.h"
#include "game/resource_arena.h"
#include "game/story_event_entry.h"

typedef struct {
    u8 row, index, field02, phase;
    u16 cursor;
    s16 field06;
    s16 field08;
    u8 pad_0A[2];
    s32 request;
    s32 field10;
    s32 result;
    u8 pad_18[8];
    u32 data20[0x10];
    u16 field60;
    u16 field62;
} EventContext;

#define EVENT_CONTEXT ((EventContext *)0x80197B00U)

typedef struct {
    u16 year;
    u8 month;
    u8 day;
} Date420;

extern EventContext D_80197B00;
extern u8 D_80197B01;
extern u8 D_80197B02;
extern u8 D_80197B03;
extern volatile u16 D_80197B04;
extern s32 D_80197B14;
extern u16 D_80196F60[];
extern s16 D_80197B06;
extern volatile s32 D_80197B0C;
extern int D_80197B10;
extern u8 D_801936A8;
extern s16 D_80197B08;
extern u16 D_8018F1A0;
extern s32 D_80197B18;
extern volatile s32 D_80197B1C;
extern u16 D_80197B60;
extern struct { u8 total_count; u8 pad[3]; } D_80196B03[];
extern u8 D_801936A6;
extern struct { u8 primary_class_id; u8 pad[55]; } D_80193BD1[];
extern u8 D_8018F320;
extern u8 D_8018F321;
extern s16 D_8018F322;
extern u8 D_80196A86[];
extern u8 D_80196A81[];
extern u8 D_80196A93[];
extern CharacterClassRecord D_80187BCC[];
extern struct { u8 secondary_class_id; u8 pad[55]; } D_80193BD2[];
extern Date420 g_calendar_date;
extern u8 D_8019367C[];

void *resource_free(void *resource);
void *func_8009DBB8(void *destination, u32 key);
void *resource_load_decompressed(u32 key);
s32 func_00046854(s32 entry);
void func_00023780(void *destination, u32 size);
s32 func_00047a94(void);
s32 func_00047dd8(void);
int func_80171B94(void);
void bzero(void *p, s32 n);
void func_80093380(void *destination, u32 bytes);
void inventory_recount_equipped(void);
s32 D_8016B738(s32 a);
s32 D_8016B6FC(s32 a);
void character_delete_record(u8 a, u8 b);
s32 calendar_increment_day(Date420 *date);
s32 calendar_decrement_day(Date420 *date);
void *func_000016C4(void *p);
u32 D_8009DAF4(u32 id);
void *D_8009DBB8(void *dst, unsigned int id);
u32 func_0000ABE0(const u8 *p);
u32 func_0000A510(u8 *dst, const u8 *src);
void *resource_dma_read(void *, unsigned int);

s32 func_00047ee0(s32 row, s32 index)
{
    EventContext saved;
    volatile u8 *status;
    volatile u8 *selection;
    u32 *directory;
    u32 key;
    u8 *program;
    s32 result;

    saved = D_80197B00;
    status = &D_80197B02;
    *status = 0;
    D_80197B03 = 2;
    D_80197B04 = 0;
    /* Keep the row-byte address separate until the context restore. */
    selection = status - 2;
    *selection = row;
    D_80197B01 = index;
    status = selection;

    directory = func_8009DBB8(0, 0x3A5668);
    key = directory[D_80197B00.row];
    resource_free((u8 *)directory);
    program = resource_load_decompressed(key);
    func_00046854((s32)(program + ((u16 *)program)[D_80197B01]));
    resource_free(program);

    result = D_80197B14;
    *(EventContext *)status = saved;
    return result;
}

s32 func_00048024(void)
{
    u32 *resources;
    u32 resource;
    u8 *programs;
    s32 phase;
    volatile u8 *request;

    func_00023780(D_80196F60, 0x200);
    request = &D_80197B02;
    if (*request != 0) {
        u16 cursor = D_80197B04;
        *request = 0;
        D_80197B04 = cursor + 1;
    }

    phase = D_80197B03;
    switch (phase) {
    case 0:
    case 1:
        if (D_80197B06 != 0) {
            return func_00047a94();
        }
        return func_00047dd8();

    case 2:
        resources = func_8009DBB8(0, 0x3A5668);
        resource = resources[D_80197B00.row];
        resource_free((u8 *)resources);
        programs = resource_load_decompressed(resource);
        func_00046854((s32)(programs + ((u16 *)programs)[D_80197B01]));
        resource_free(programs);
        return EVENT_CONTEXT->result;

    default:
        return 0;
    }
}

s32 func_0004813C(s32 request_mask)
{
    s32 request;
    s32 active;

    active = D_80197B06;
    request_mask = (s16)request_mask;
    /* Individual addresses prevent KMC from hoisting the context base. */
    *(s32 *)0x80197B10 = request_mask;
    *(s32 *)0x80197B0C = request_mask;
    *(s8 *)0x80197B03 = 0;
    if (active != 0) {
        request = D_80197B0C;
        *(s8 *)0x80197B02 = 0;
        if (request & 1) {
            *(s8 *)0x80197B00 = 0;
        } else if (request & 2) {
            *(s8 *)0x80197B00 = 1;
        } else if (request & 4) {
            *(s8 *)0x80197B00 = 2;
        } else if (request & 8) {
            *(s8 *)0x80197B00 = 3;
        } else if (request & 0x10) {
            *(s8 *)0x80197B00 = 4;
        } else if (request & 0x20) {
            *(s8 *)0x80197B00 = 5;
        }
        *(s8 *)0x80197B01 = 0;
        *(s16 *)0x80197B04 = 0;
        return func_00047a94();
    } else {
        *(s16 *)0x80197B04 = 0;
        return func_00047dd8();
    }
}

void func_0004820c(short state, int slot0, int slot1)
{
    D_80197B10 = state;
    D_80197B0C = state;
    D_80197B03 = 1;
    D_80197B00.row = slot0;
    D_80197B01 = slot1;
    D_80197B02 = 0;
    D_80197B04 = 0;
    func_80171B94();
}

void func_00048268(void)
{
    bzero(&D_80197B00, sizeof(EventContext));
    D_801936A8 = 0;
}

void func_00048294(void)
{
    volatile s32 *primary = &D_80197B18;
    u8 *old_primary = (u8 *)*primary;
    EventContext saved;
    EventContext *context;
    s32 field08;
    /* Ordered directory reads keep each branch complete before its free_slot. */
    volatile u32 *directory;
    u32 primary_key;
    u32 secondary_key;

    D_8018F1A0 = 0;
    resource_free(old_primary);
    resource_free((u8 *)D_80197B1C);
    field08 = D_80197B08;
    if ((field08 != 1) & (~field08 != 0)) {
        D_80197B08 = -1;
    }

    if (D_801936A8 != 0) {
        if (D_80197B02 == 0) {
            s16 saved_field08;
            u16 saved_field60;

            saved = *(EventContext *)((u8 *)primary - 0x18);
            context = &D_80197B00;
            func_80093380(context, sizeof(*context));
            saved_field08 = saved.field08;
            saved_field60 = saved.field60;
            D_80197B08 = saved_field08;
            D_80197B60 = saved_field60;
            func_80080998(context->data20, saved.data20, sizeof(saved.data20));
            D_80197B06 = D_801936A8;
        }
        directory = func_8009DBB8(0, 0x3A5668);
        primary_key = directory[D_80197B06];
        secondary_key = directory[65];
        resource_free((u8 *)directory);
    } else {
        saved = *(EventContext *)((u8 *)primary - 0x18);
        context = &D_80197B00;
        func_80093380(context, sizeof(*context));
        D_80197B08 = saved.field08;
        func_80080998(context->data20, saved.data20, sizeof(saved.data20));
        D_80197B06 = D_801936A8;
        directory = func_8009DBB8(0, 0x3A5668);
        primary_key = directory[D_80197B06];
        secondary_key = directory[70];
        resource_free((u8 *)directory);
    }

    D_80197B18 = (s32)resource_load_decompressed(primary_key);
    D_80197B1C = (s32)resource_load_decompressed(secondary_key);
}

void func_000484b4(short value)
{
    EVENT_CONTEXT->field08 = value;
}

inline s32 func_000484c0(u8 class_id)
{
    s32 result = 0;
    if ((u8)(class_id - 0x2D) < 2 || class_id == 0x2F || (u8)(class_id - 0x24) < 2 || class_id == 0x30) {
        result = 1;
    }
    return result;
}

static void army_remove_character_from_squads(u8 character_index)
{
    s16 unit_index, slot;
    s16 selected_unit = 0;
    for (unit_index = 0; unit_index < 30; ++unit_index) {
        for (slot = 0; slot < 5; ++slot) {
            if (g_squad_records[unit_index].members[slot] == character_index) {
                g_squad_records[unit_index].flags &= ~4;
                if (slot != 0) {
                    g_squad_records[unit_index].members[slot] = 0;
                    g_squad_records[unit_index].positions[slot] = 0;
                    return;
                }
                g_squad_records[unit_index].flags &= ~1;
                if (g_squad_records[unit_index].flags & 2) {
                    selected_unit = unit_index;
                    break;
                }
                return;
            }
        }
    }
    for (unit_index = 0; unit_index < 6; ++unit_index) {
        for (slot = 0; slot < 5; ++slot) {
            if (g_legion_records[unit_index].squads[slot] == selected_unit) {
                g_legion_records[unit_index].flags &= ~4;
                if (slot == 0) {
                    g_legion_records[unit_index].flags &= ~1;
                    return;
                }
                for (; slot < 4; ++slot) {
                    g_legion_records[unit_index].squads[slot] = g_legion_records[unit_index].squads[slot + 1];
                }
                g_legion_records[unit_index].squads[slot] = 0xFF;
                break;
            }
        }
    }
}

void inventory_add_equipment(u16 id, s32 amount, s32 unused)
{
    u16 i;
    u16 free_slot = 0xFFFF;
    if (id == 0) {
        return;
    }
    for (i = 0; i < EQUIPMENT_INVENTORY_CAPACITY; i++) {
        if (g_equipment_inventory[i].equipment_id == id) {
            u8 total = D_80196B03[i].total_count + amount;
            D_80196B03[i].total_count = total;
            if (total >= EQUIPMENT_INVENTORY_STACK_LIMIT) {
                D_80196B03[i].total_count = EQUIPMENT_INVENTORY_MAX_STACK;
            }
            break;
        }
        if (g_equipment_inventory[i].equipment_id == 0 && free_slot == 0xFFFF) {
            free_slot = i;
        }
    }
    if (i >= EQUIPMENT_INVENTORY_CAPACITY) {
        if (free_slot != 0xFFFF) {
            g_equipment_inventory[free_slot].equipment_id = id;
            D_80196B03[free_slot].total_count = amount;
        }
    }
    inventory_recount_equipped();
}

s32 func_000487ec(u8 id)
{
    u16 slot = D_8016B738(id);
    if (slot < 40) {
        return g_item_inventory[slot].field03 - g_item_inventory[slot].field02;
    }
    return 0;
}

s32 func_0004883c(u16 id)
{
    u16 slot = D_8016B6FC(id);
    if (slot < EQUIPMENT_INVENTORY_CAPACITY) {
        return g_equipment_inventory[slot].total_count - g_equipment_inventory[slot].equipped_count;
    }
    return 0;
}

u8 func_0004888c(u16 id)
{
    u16 slot = D_8016B738(id);
    if (slot < 40) {
        return g_item_inventory[slot].field03;
    }
    return 0;
}

u8 func_000488cc(u16 id)
{
    u16 slot = D_8016B6FC(id);
    if (slot < EQUIPMENT_INVENTORY_CAPACITY) {
        return g_item_inventory[slot].field03;
    }
    return 0;
}

static u8 func_0004890C(u8 i)
{
    return (D_801936A6 >> (i * 2)) & 3;
}

void func_00048928(s32 mode, s32 kind, s32 val, u8 extra)
{
    u8 *state_mode = &D_8018F320;
    u16 character_index;
    *state_mode = 0;
    if (mode == 1) {
        for (character_index = 0; character_index < 100; character_index++) {
            if (class_ids_are_equivalent(D_80193BD1[character_index].primary_class_id, val) == 1) {
                army_remove_character_from_squads(character_index);
                character_delete_record(0, character_index);
            }
        }
    } else {
        if (kind == 0) {
            *state_mode = 1;
        } else if (kind == 2) {
            *state_mode = 4;
        } else {
            *state_mode = 3;
        }
        D_8018F322 = val;
        D_8018F321 = extra;
    }
}

void func_00048a10(u8 number, u8 value)
{
    s32 index = number - 1;
    s32 shift;
    u8 current = D_80196A86[index / 4];
    shift = (index & 3) * 2;
    current &= ~(3 << shift);
    D_80196A86[index / 4] = current | (value << shift);
}

void func_00048a68(u8 number, u8 value)
{
    s32 index = number - 1;
    u32 current = D_80196A81[index / 8];
    s32 shift = index & 7;
    s32 cleared = current & ~(1 << shift);

    D_80196A81[index / 8] = cleared | (value << shift);
}

#define NUMBERED_FLAGS ((u8 *)0x80196A81)

s32 func_00048abc(s32 number)
{
    s32 bit = (u8)number - 1;

    return (NUMBERED_FLAGS[bit / 8] >> (bit & 7)) & 1;
}

void func_00048af0(u8 number, u8 value)
{
    s32 index = number - 1;
    s32 cleared = D_80196A93[index / 8] & ~(1 << (index & 7));

    D_80196A93[index / 8] = cleared | (value << ((number - 1) & 7));
}

static inline void remove_equipped(u16 item)
{
    g_equipment_inventory[(u16)inventory_find_equipment_index(item)].equipped_count--;
}

static inline void change_default(u16 old_item, u16 new_item)
{
    InventoryEntry *entry;
    u16 index;
    s32 i;
    if (old_item == new_item) return;
    remove_equipped(old_item);
    index = inventory_find_equipment_index(new_item);
    if (index == EQUIPMENT_INVENTORY_NOT_FOUND) {
        for (i = 0; i < EQUIPMENT_INVENTORY_CAPACITY; ++i) {
            entry = &g_equipment_inventory[i];
            if (!entry->equipment_id) {
                index = i;
                entry->equipment_id = new_item;
                entry->total_count = 0;
                entry->equipped_count = 0;
                break;
            }
        }
    }
    entry = &g_equipment_inventory[index];
    if (entry->total_count < 99) ++entry->total_count;
    ++entry->equipped_count;
}

static inline void replace_default_equipment(CharacterRecord *character)
{
    CharacterClassRecord *old_class = &D_80187BCC[character->primary_class_id];
    CharacterClassRecord *new_class = (D_80187BCC + 1) + character->primary_class_id;
    if (character->equipment_slot_0) remove_equipped(character->equipment_slot_0);
    if (character->equipment_slot_1) remove_equipped(character->equipment_slot_1);
    if (character->equipment_slot_2) remove_equipped(character->equipment_slot_2);
    if (character->equipment_slot_3) remove_equipped(character->equipment_slot_3);
    character->equipment_slot_0 = 0;
    character->equipment_slot_1 = 0;
    character->equipment_slot_2 = 0;
    character->equipment_slot_3 = 0;
    change_default(old_class->default_equipment_slot_0, new_class->default_equipment_slot_0);
    change_default(old_class->default_equipment_slot_1, new_class->default_equipment_slot_1);
    change_default(old_class->default_equipment_slot_2, new_class->default_equipment_slot_2);
    change_default(old_class->default_equipment_slot_3, new_class->default_equipment_slot_3);
}

static void character_replace_default_equipment(CharacterRecord *character)
{
    replace_default_equipment(character);
}

void character_promote_matching_class(u8 matching_class, u8 secondary_class, u8 primary_class)
{
    u8 character_index;
    for (character_index = 1; character_index < 100; character_index++) {
        if (func_000484c0(D_80193BD2[character_index].secondary_class_id) == 0) {
            if (class_ids_are_equivalent(D_80193BD1[character_index].primary_class_id, matching_class) == 1) {
                D_80193BD2[character_index].secondary_class_id = secondary_class;
                D_80193BD1[character_index].primary_class_id = primary_class;
                character_replace_default_equipment(&g_player_character_records[character_index].record);
            }
        }
    }
}

void func_000490ec(void)
{
    u8 *descriptor;
    SquadRecord *record;
    u8 unit_index;
    u8 member_index;
    u8 pad_index;

    descriptor = (u8 *)g_squad_records - 0x838;
    func_00023780(descriptor, 11);
    for (unit_index = 0; unit_index < 30; unit_index++) {
        for (member_index = 0; member_index < 5; member_index++) {
            if (g_squad_records[0].members[member_index] == 1) {
                break;
            }
        }
        if (member_index < 5) {
            break;
        }
    }
    record = &g_squad_records[unit_index];
    /* KMC emits the empty five-iteration loop before writing the descriptor. */
    for (pad_index = 0; pad_index < 5; pad_index++) {
    }
    descriptor[0] = 1;
    descriptor[1] = 1;
    descriptor[3] = 0xFF;
    descriptor[4] = 0xFF;
    descriptor[5] = 0xFF;
    descriptor[6] = 0xFF;
    descriptor[8] = 1;
    descriptor[9] = record->field_18;
    descriptor[10] = 0xA;
}

void func_000491e0(s16 days)
{
    s16 i;
    if (days >= 0) {
        func_00047ee0(0x43, 3);
        for (i = 0; i < days; i++) {
            calendar_increment_day(&g_calendar_date);
            func_00047ee0(0x43, 3);
        }
    } else {
        for (days++; days != 1; days++) {
            calendar_decrement_day(&g_calendar_date);
        }
    }
}

s32 func_000492a0(s32 resource)
{
    s32 *data;
    s32 *decoded;
    data = resource_alloc_tree_scan(D_8009DAF4(0x19A8804));
    D_8009DBB8(data, 0x19A8804);
    resource *= (s32)sizeof(*data);
    resource += (s32)data;
    resource = *(s32 *)resource;
    func_000016C4(data);
    data = resource_alloc_tree_scan(D_8009DAF4(resource));
    D_8009DBB8(data, resource);
    resource = (s32)func_0000ABE0((const u8 *)data);
    decoded = resource_alloc_tree_scan(resource);
    func_0000A510((u8 *)decoded, (const u8 *)data);
    resource = decoded[resource / 4 - 1];
    func_000016C4(data);
    func_000016C4(decoded);
    if ((resource & 0xFF000000) == 0xFF000000) {
        return resource & 0xFF;
    }
    return 0;
}

s32 func_00049390(u8 value)
{
    u8 i;
    for (i = 0; i < 5; i++) {
        if (D_8019367C[i] == value) {
            return 1;
        }
    }
    return 0;
}

void func_000493d4(u16 *out_group, u16 *out_offset, u8 key)
{
    u16 *offsets = resource_dma_read(0, 0x01A8E7AE);
    u16 group = 0;
    u16 offset = 0;
    u16 *entries = offsets + offsets[0];
    u16 i, j;

    for (i = 0; entries[i] != 0xFFFF; ++i) {
        if (key == entries[i]) {
            for (j = 0; offsets[j] != 0xFFFF; ++j) {
                if (i < offsets[j] - offsets[0]) {
                    break;
                }
            }
            group = j - 1;
            offset = i - offsets[j];
            break;
        }
    }
    resource_free(offsets);
    *out_group = group;
    *out_offset = offset;
}
