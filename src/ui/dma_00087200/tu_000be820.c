#include "game/army_org.h"
#include "game/army_org_formation_rows.h"
#include "game/army_org_list_checks.h"
#include "game/army_org_motion.h"
#include "game/army_org_selection_list.h"
#include "game/character_equipment.h"
#include "game/character_equipment_preview.h"
#include "game/character_record.h"
#include "game/class_field_lookups.h"
#include "game/equipment_data.h"

typedef struct {
    u8 reserved_000[0x130];
    u16 flags;
    u8 reserved_132[0x18B - 0x132];
    u8 member;
    u8 reserved_18C[0x5E8 - 0x18C];
    u16 selected_class;
    u16 position;
    u8 reserved_5EC[0x1BFC - 0x5EC];
    u16 count;
    u8 reserved_1BFE[0x1C0E - 0x1BFE];
    u16 classes[0];
} PromotionMenu;

enum { PROMOTION_CLASSES_OFFSET = 0x1C0E };

struct PreviewStatMultipliers {
    float values[3];
};

extern CharacterRecord56 D_80193BC0_copy[];
extern u8 D_80193BD1[][0x38];
extern const u8 D_801EF3B8[];
extern u32 g_player_goth;
extern struct {
    u8 pad[4];
    u16 state;
} *D_800C4BBC;
extern u16 g_class_change_table[];
extern u8 g_unlocked_class_flags[];
extern u8 D_801EF370[];
extern u16 D_8018C414[][16];
extern const double D_801EFBB8;
extern const double D_801EFBC0;
extern struct PreviewStatMultipliers data_000dc600[];
extern u8 D_80191010[];
extern u8 D_80190F81;
extern u8 D_80187C59[][72];

unsigned char D_8016DEC4(int, int);
s32 func_000c37ec(s32 current_class, s32 new_class);
s32 event_flag_test(s16 flag);
unsigned int func_0016F9D4(int arg0);
int D_8016B6FC(int);
void func_00023780(void *destination, u32 bytes);
float func_00020bf0(float angle);
float sinf(float angle);
extern float __builtin_sqrtf(float value);
u8 class_get_leadership(s32, s32);
u8 func_000431a8(int, int);
u8 attack_resolve_effective_category(u8 *attack, s32 primary, s32 secondary,
        s32 attack_id, u8 element, u16 first, u16 second, u16 third, u16 fourth);
u16 func_000bdb74(u8 table, u8 member, u8 row);
u16 func_000bddcc(u8 table, u8 member, u8 row);
u16 func_000be024(u8 table, u8 member, u8 row);

int func_000bf228(int arg0);
static s32 func_000bf88c(u8 x);
s32 army_org_get_class_equipment_set_price(u8 x);
s32 army_org_calc_class_change_equipment_cost(s32 character_index, s32 class_index);

#define CLASS_CHANGE_ERROR(menu) ((menu)[0x5ED])
#define RESET_CLASS_CHANGE_ERROR(menu) do { CLASS_CHANGE_ERROR(menu) = 0; } while (0)
#define CHECK_CLASS_STAT(number, field, compare) {                          \
    if (!(u8)valid) {                                                       \
        goto finish;                                                        \
    }                                                                       \
    limit = requirements[number];                                           \
    if (limit != 0xFF) {                                                    \
        valid = (u32)entry->record.field compare (u32)limit ? valid : 0;    \
    }                                                                       \
}
#define PROMOTION_MENU ((PromotionMenu *)g_army_org_workspace)
/* These accesses embed retail addresses. The outer selector loop relocates its table. */
#define ITEM_VALUES ((const u16 (*)[16])0x8018C414)
#define INVENTORY_RECORDS ((InventoryEntry *)0x80196B00)
#define CLASS_EQUIPMENT_SELECTORS ((EquipmentSelector *)0x801EF288)

s32 func_000be820(u8 l) {
    ArmyOrgSquad *g = &ARMY_ORG_WORKSPACE->squads[l];
    u8 m = g->members[g->leader];
    CharacterRecord *c = &D_80193BC0_copy[m].record;
    return D_8016DEC4(c->primary_class_id, c->secondary_class_id) == 2;
}

static inline u8 find_legion(u8 squad)
{
    int index;
    int slot;

    for (index = 0; index < ARMY_ORG_ACTIVE_LEGION_LIMIT; index++) {
        ArmyOrgLegion *legion = &army_org_get_workspace()->legions[index];
        if (legion->count != 0) {
            for (slot = 0; slot < ARMY_ORG_LEGION_SQUAD_SLOTS; slot++) {
                if (legion->squads[slot] == squad) {
                    return index;
                }
            }
        }
    }
    return ARMY_ORG_EMPTY_SLOT;
}

s32 army_org_is_legion_commander_squad(u8 squad)
{
    int result = 0;

    if (squad < 0x80 && (army_org_get_workspace()->squads[squad].flags & ARMY_ORG_FLAG_ASSIGNED)) {
        int legion = find_legion(squad);
        if (army_org_get_workspace()->legions[legion].squads[0] == squad) {
            result = 1;
        }
    }
    return result;
}

static inline u8 find_squad(u8 character)
{
    int index;
    int slot;

    for (index = 0; index < ARMY_ORG_PLAYER_SQUAD_LIMIT; index++) {
        ArmyOrgSquad *squad = &ARMY_ORG_WORKSPACE->squads[index];
        if (squad->leader != ARMY_ORG_EMPTY_SLOT) {
            for (slot = 0; slot < ARMY_ORG_SQUAD_FORMATION_SLOTS; slot++) {
                if (squad->members[slot] == character) {
                    return index;
                }
            }
        }
    }
    return ARMY_ORG_EMPTY_SLOT;
}

s32 army_org_is_squad_leader(u8 character)
{
    int result = 0;

    if ((ARMY_ORG_WORKSPACE->members + character)->flags & ARMY_ORG_FLAG_ASSIGNED) {
        u8 squad_index = find_squad(character);
        ArmyOrgSquad *squad = &ARMY_ORG_WORKSPACE->squads[squad_index];
        if (squad->members[squad->leader] == character) {
            result = 1;
        }
    }
    return result;
}

s32 func_000bea34(u8 id) {
    s32 r = 0;
    if (id >= 100 || id == 0) {
    } else {
        u8 c = D_80193BD1[id][0];
        if ((u8)(c - 0x51) < 3) {
            r = 1;
        } else if (c == 0xA3) {
            r = 1;
        }
    }
    return r;
}

u8 func_000bea90(u8 l) {
    u8 *b = g_army_org_workspace;
    u8 *g = b + l * (s32)sizeof(ArmyOrgSquad);
    u8 id = ((ArmyOrgWorkspace *)(g + ((ArmyOrgWorkspace *)g)->squads[0].leader))->squads[0].members[0];
    u8 r = 0;
    if (id >= 100 || id == 0) {
    } else {
        u8 c = D_80193BD1[id][0];
        if ((u8)(c - 0x51) < 3) {
            r = 1;
        } else if (c == 0xA3) {
            r = 1;
        }
    }
    return r;
}

static inline int is_commander_squad(u8 squad)
{
    int result = 0;
    if (squad < 0x80 && (ARMY_ORG_WORKSPACE->squads[squad].flags & 8)) {
        int legion = find_legion(squad);
        if (ARMY_ORG_WORKSPACE->legions[legion].squads[0] == squad) {
            result = 1;
        }
    }
    return result;
}

s32 func_000beb18(u8 character)
{
    int result = 0;
    if ((character != 0xFF) & (character >= 100)) {
        if (((ArmyOrgWorkspace *)(g_army_org_workspace + character * sizeof(ArmyOrgMember)))->members[0].flags & 0x20) {
            if ((u8)is_commander_squad(find_squad(character))) {
                result = 1;
            }
        }
    }
    return result;
}

/* Check a character's stored and class-default equipment slots for a requested item. */
static s32 func_000bec90(s32 character_index_word, s32 target_equipment_word)
{
    s32 slot;
    EquipmentSelector *check;
    s32 character_index;
    s32 target_equipment;
    s32 switch_value;
    s32 result_value;
    u8 result;
    u16 equipment_id;
    CharacterRecord *slot_character;
    CharacterRecord *character;

    result = 0;
    target_equipment_word &= 0xFFFF;
    if (target_equipment_word != 0) {
        slot = 0;
        character_index = character_index_word & 0xFF;
        character = &g_player_character_records[character_index].record;
        slot_character = character;
        target_equipment = target_equipment_word;
        check = g_army_org_default_equipment_getters;
loop:
        switch_value = (slot + 1) & 0xFF;
        switch (switch_value) {
        case 1:
            equipment_id = slot_character->equipment_slot_0;
            break;
        case 2:
            equipment_id = slot_character->equipment_slot_1;
            break;
        case 3:
            equipment_id = slot_character->equipment_slot_2;
            break;
        default:
            equipment_id = slot_character->equipment_slot_3;
            break;
        }
        if (target_equipment == equipment_id) {
            result++;
        }
        result_value = result & 0xFF;
        if (result_value == 0) {
            if (target_equipment == ((*check)(character->primary_class_id,
                                      character->secondary_class_id) & 0xFFFF)) {
                result++;
            }
            result_value = result & 0xFF;
            slot += 1;
            if (result_value == 0) {
                check += 1;
                if (slot >= 4) {
                    goto done;
                }
                goto loop;
            }
        }
    } else {
done:
        result_value = result & 0xFF;
    }
    return result_value;
}

s32 func_000bedb8(s32 member, s32 class_id)
{
    u8 new_class, mapped, current, primary, limit;
    u32 valid;
    s32 purchases, slot;
    u8 *requirements, *menu;
    CharacterRecord56 *entry;
    u32 member_index;

    valid = 1;
    member_index = (u8)member;
    menu = g_army_org_workspace;
    new_class = (u8)class_id;
    RESET_CLASS_CHANGE_ERROR(menu);
    entry = &g_player_character_records[member_index];
    current = entry->record.secondary_class_id;
    requirements = *(u8 **)(g_army_org_workspace + 0x80) + new_class * 8;
    primary = entry->record.primary_class_id;
    mapped = D_801EF3B8[primary];
    if (mapped && g_class_records[primary].related_class_id == current) {
        current = mapped;
    }
    if ((u8)valid && !(u8)func_000c37ec(current, new_class)) {
        CLASS_CHANGE_ERROR(g_army_org_workspace) = 1;
        valid = 0;
    }

    CHECK_CLASS_STAT(0, strength, >=);
    CHECK_CLASS_STAT(1, vitality, >=);
    CHECK_CLASS_STAT(2, intelligence, >=);
    CHECK_CLASS_STAT(3, mentality, >=);
    CHECK_CLASS_STAT(4, agility, >=);
    CHECK_CLASS_STAT(5, dexterity, >=);
    CHECK_CLASS_STAT(6, alignment, >=);
    CHECK_CLASS_STAT(7, alignment, <=);
    if (!(u8)valid) {
        goto finish;
    }

    purchases = 0;
    for (slot = 0; slot < 4; slot++) {
        if (current != new_class) {
            u16 equipment = g_army_org_default_equipment_getters[slot](new_class, new_class);
            if (equipment && !(u8)func_000bec90((u8)member, equipment)) {
                u16 stock = inventory_find_equipment_index(equipment);
                InventoryEntry *inventory;
                if (stock == EQUIPMENT_INVENTORY_NOT_FOUND) {
                    valid = 0;
                    continue;
                }
                inventory = &g_equipment_inventory[stock];
                if (inventory->equipped_count >= inventory->total_count) {
                    if ((u8)func_000bf228(equipment)) {
                        valid = 0;
                    } else {
                        purchases++;
                    }
                }
                if (!(u8)valid) {
                    CLASS_CHANGE_ERROR(g_army_org_workspace) = 3;
                }
            }
        }
    }

    if (((u8)valid != 0) & ((u8)purchases != 0)) {
        u8 *state = *(u8 **)D_800C4BBC->pad;
        if (state && *(u16 *)(state + 4) == 3) {
            CLASS_CHANGE_ERROR(g_army_org_workspace) = 5;
            valid = 0;
        }
    }
    if (((u8)valid != 0) & ((u8)purchases != 0)) {
        if ((u32)g_player_goth < (u32)army_org_calc_class_change_equipment_cost((u8)member, new_class)) {
            CLASS_CHANGE_ERROR(g_army_org_workspace) = 4;
            valid = 0;
        }
    }
    if ((u8)valid && (u8)(new_class - 0x22) < 2) {
        u32 allowed = valid & -(event_flag_test(3) != 0);
        u32 qualifies = entry->field_36 == 99;
        valid = allowed & -qualifies;
        if (!(u8)valid) {
            CLASS_CHANGE_ERROR(g_army_org_workspace) = 2;
        }
    }
finish:
    return (u8)valid;
}

int func_000bf228(int arg0)
{
    return func_0016F9D4(arg0 & 0xFFFF) & 0xFF;
}

static inline u16 class_family(u8 selected)
{
    if (selected >= 0x51) return 0;
    return ((u8 *)g_class_change_table)[selected * 2] & 15;
}

void army_org_build_class_change_list(void)
{
    s32 count = 0;
    s32 index = 0;
    u8 selected = ((u8 *)&PROMOTION_MENU->selected_class)[1];
    s32 selected_family = class_family(selected);
    s32 family;
    u16 *cursor;
    u16 entry;

    family = (s16)selected_family;
    if (selected_family == 0) {
        PromotionMenu *menu = PROMOTION_MENU;
        u16 disabled = menu->selected_class | 0x80;
        s32 offset = count * 2;
        *(u16 *)((u32)menu + offset + PROMOTION_CLASSES_OFFSET) = disabled;
        count++;
    } else {
        cursor = &g_class_change_table[index];
        while ((entry = *cursor++) != 0xFFFF) {
            if (((entry >> 8) & 15) == (u16)family ||
                /* The retail family-1 path tests class 0x2B twice. */
                ((u16)family == 1 && (((index == 0x26) | (index == 0x2B)) || index == 0x2B)) ||
                (((u16)family == 2) & (index == 0x26))) {
                if (g_unlocked_class_flags[index / 8] & D_801EF370[index % 8]) {
                    PromotionMenu *menu = PROMOTION_MENU;
                    s32 choice = (u8)index;
                    *(u16 *)((u32)menu + (u32)(count << 1) + PROMOTION_CLASSES_OFFSET) = choice;
                    if (menu->selected_class == choice ||
                        (((u32)(family - 1) >= 2) & ((u16)family != 5)) ||
                        !(u8)func_000bedb8(PROMOTION_MENU->member, choice)) {
                        *(u16 *)((u32)g_army_org_workspace + (u32)(count << 1) + PROMOTION_CLASSES_OFFSET) |= 0x80;
                    }
                    count++;
                }
            }
            index++;
        }
    }
    {
        PromotionMenu *menu = PROMOTION_MENU;
        s32 offset = count * 2;
        menu->count = count;
        *(u16 *)((u32)menu + offset + PROMOTION_CLASSES_OFFSET) = 0;
    }
}

void army_org_count_class_change_availability(void)
{
    s32 index;
    u32 eligible = 0;
    u32 available = 0;
    u32 selected = 0;
    u8 class_id;
    u8 *state;

    for (index = 1; index < CHARACTER_TABLE_CAPACITY; index++) {
        CharacterRecord *character = &g_player_character_records[index].record;
        u8 primary = character->primary_class_id;
        u8 mapped = D_801EF3B8[(u8)primary];
        u8 effective = character->secondary_class_id;

        if (mapped && g_class_records[primary].related_class_id == effective) {
            effective = mapped;
        }
        if (primary) {
            u16 current = *(u16 *)(g_army_org_workspace + 0x5E8);
            if (effective == current) {
                selected++;
                eligible++;
            } else if ((u8)func_000bedb8((u8)index, (u8)current)) {
                available++;
                eligible++;
            }
        }
    }
    class_id = g_army_org_workspace[0x5E9];
    for (index = 0; index < 4; index++) {
        u16 item = g_army_org_default_equipment_getters[index](class_id, class_id);
        if (item) {
            u8 inventory_index = inventory_find_equipment_index(item);
            u32 count = g_equipment_inventory[inventory_index].total_count
                      - g_equipment_inventory[inventory_index].equipped_count;
            if (count >= available) {
                count = available;
            }
            available = count;
        }
    }
    state = g_army_org_workspace;
    *(u16 *)(state + 0x1BF6) = selected;
    *(u16 *)(state + 0x1BF8) = selected + available;
    *(u16 *)(state + 0x1BFA) = eligible;
}

void army_org_build_purchasable_class_list(void) {
    s32 i;
    u16 *p;
    s32 n;
    u16 e;
    army_org_count_class_change_availability();
    i = 0;
    p = g_class_change_table;
    n = 0x10;
    while ((e = *p++) != 0xFFFF) {
        if ((e & 0x8000) && (g_unlocked_class_flags[i / 8] & D_801EF370[i % 8])) {
            u8 id = i;
            *(u16 *)&ARMY_ORG_WORKSPACE->list_entries[n] = id;
            if ((u32)g_player_goth < (u32)army_org_get_class_equipment_set_price(id) || (u8)func_000bf88c(id) != 0) {
                *(u16 *)&ARMY_ORG_WORKSPACE->list_entries[n] |= 0x80;
            }
            n++;
        }
        i++;
    }
    *(u16 *)&ARMY_ORG_WORKSPACE->list_entries[n] = 0;
    (*(u16 *)((u8 *)(g_army_org_workspace) + (0x1BFC))) = n - 0x10;
}

u8 func_000bf728(u8 l, u8 m, u8 slot) {
    u8 r = 0;
    s32 i;
    ArmyOrgSquad *g = &ARMY_ORG_WORKSPACE->squads[l];
    for (i = 0; i < 9; i++) {
        if (g->members[i] == m) {
            r++;
            break;
        }
    }
    return r;
}

s32 func_000bf788(u8 class_id)
{
    s32 slot;
    s32 limit;
    u32 price;
    s32 affordable;
    InventoryEntry *stock;
    s32 class_word;

    slot = 0;
    limit = EQUIPMENT_INVENTORY_MAX_STACK;
    price = 0;
    class_word = class_id;
    stock = g_equipment_inventory;

    for (; slot < 4; slot++) {
        u16 equipment = g_army_org_default_equipment_getters[slot](class_word, class_word);
        if (equipment != 0) {
            s32 room;
            price += g_equipment_table[equipment].price;
            room = EQUIPMENT_INVENTORY_MAX_STACK -
                stock[(u16)inventory_find_equipment_index(equipment)].total_count;
            if (room < limit) {
                limit = room;
            }
        }
    }
    affordable = (u32)g_player_goth / price;
    if (affordable < limit) {
        limit = affordable;
    }
    return limit;
}

static s32 func_000bf88c(u8 x) {
    s32 i;
    s32 r;
    for (i = 0, r = 0; i < 4; i++) {
        u16 k = g_army_org_default_equipment_getters[i](x, x);
        if (k != 0) {
            u16 slot = D_8016B6FC(k);
            if (slot != 0x1FF && g_equipment_inventory[slot].total_count >= 99) {
                r = 1;
            }
        }
    }
    return r;
}

s32 army_org_get_class_equipment_set_price(u8 x) {
    s32 i;
    s32 sum;
    for (i = 0, sum = 0; i < 4; i++) {
        u16 r = g_army_org_default_equipment_getters[i](x, x);
        if (r != 0) {
            sum += D_8018C414[r][0];
        }
    }
    return sum;
}

static inline u32 stored_equipment(const CharacterRecord *character, u8 slot)
{
    switch (slot) {
    case 1: return character->equipment_slot_0;
    case 2: return character->equipment_slot_1;
    case 3: return character->equipment_slot_2;
    default: return character->equipment_slot_3;
    }
}

static inline u32 equipment_with_class_default(s32 slot, u32 offset, u32 base)
{
    u32 callback_slot, primary, secondary, item;
    const CharacterRecord *character;
    u8 slot_word = slot;
    character = (const CharacterRecord *)(offset + base);
    primary = character->primary_class_id;
    secondary = character->secondary_class_id;
    item = stored_equipment(character, (u8)slot_word);
    callback_slot = (u8)slot_word;
    if ((u16)item == 0 && ((callback_slot != 0) & (callback_slot < 5))) {
        item = CLASS_EQUIPMENT_SELECTORS[callback_slot - 1](primary, secondary);
    }
    return (u16)item;
}

static inline int equipment_buffer_present(const u16 *buffer, unsigned count)
{
    return buffer && count;
}

static inline void collect_equipment(s32 character_index, u16 *equipment)
{
    int slot, index;
    int written;
    character_index = (u8)character_index;

    index = 0;
    written = 0;
    do {
        u32 actual, alternative;

        slot = index + 1;
        actual = stored_equipment(&g_player_character_records[(u8)character_index].record, slot);
        equipment[written] = actual;
        alternative = equipment_with_class_default(slot, (u8)character_index * sizeof(*g_player_character_records), (u32)g_player_character_records);
        equipment[4 + written] = alternative;
        if (equipment[written] == (u16)alternative) {
            equipment[4 + written] = 0;
        }
        index++;
        written++;
    } while (index + 1 < 5);
}

s32 army_org_calc_class_change_equipment_cost(s32 character_index, s32 class_index)
{
    u16 equipment[8];
    int slot, total;

    func_00023780(equipment, 4 * sizeof(*equipment));
    character_index &= 0xFF;
    if (equipment_buffer_present(equipment + 4, 4)) {
        collect_equipment(character_index, equipment);
    }

    for (slot = 0, total = 0; slot < 4; slot++) {
        u32 item = g_army_org_default_equipment_getters[slot]((u8)class_index, (u8)class_index);
        u32 item_id = item & 0xFFFF;

        if (item_id != 0) {
            int entry;
            u32 stock = (u16)inventory_find_equipment_index(item_id);
            int available = 0;

            if (stock != 0x1FF) {
                available = INVENTORY_RECORDS[stock].equipped_count < INVENTORY_RECORDS[stock].total_count;
            }
            for (entry = 0; entry < 8; entry++) {
                if ((item & 0xFFFF) == equipment[entry]) {
                    available++;
                    break;
                }
            }
            if ((u8)available == 0) {
                total += ITEM_VALUES[(u16)item][0];
            }
        }
    }
    return total;
}

void func_000bfc68(ArmyOrgMotion *motion, float degrees, float velocity)
{
    float angle = degrees * D_801EFBB8 / D_801EFBC0;
    float drag = 0.0068f;
    float gravity = 9.8f;
    float magnitude;
    float ax, ay;
    float vx;

    motion->vx = velocity * func_00020bf0(angle);
    motion->vy = velocity * sinf(angle);
    magnitude = __builtin_sqrtf(motion->vx * motion->vx + motion->vy * motion->vy);
    vx = motion->vx;
    motion->speed = magnitude;
    ax = magnitude * -drag * vx;
    ay = -gravity - magnitude * drag * motion->vy;
    motion->x = 0;
    motion->y = 0;
    motion->vx = vx + ax * 0.26f;
    motion->vy += ay * 0.26f;
}

/* The final double in the preview data scales the vertical displacement. */
static inline double vertical_motion_scale(void)
{
    return *(const double *)((const u8 *)data_000dc600 + 0x28);
}

void func_000bfd90(ArmyOrgMotion *motion, s32 *x, s32 *y)
{
    float step;
    float speed;
    float x_step;
    float drag;
    float horizontal_drag;
    float velocity_y;
    float y_acceleration;
    float vx_squared;

    step = 0.3f;
    speed = motion->speed;
    x_step = motion->vx * step;
    drag = 0.0068f;
    horizontal_drag = speed * -drag;
    velocity_y = motion->vy;
    motion->y -= (velocity_y * step) * vertical_motion_scale();
    motion->vx = motion->vx + horizontal_drag * motion->vx * step;
    y_acceleration = -9.8f - (drag * speed) * motion->vy;
    motion->x -= x_step;
    vx_squared = motion->vx * motion->vx;
    motion->vy = motion->vy + y_acceleration * step;
    motion->speed = __builtin_sqrtf(vx_squared + motion->vy * motion->vy);
    *x = (s32)motion->x;
    *y = (s32)motion->y;
}

int func_000bfebc(void)
{
    int count;
    InventoryEntry *record;

    count = 0;
    record = g_equipment_inventory;
    do {
        if (record->equipment_id == 0) {
            return (u16)count;
        }
        record++;
        count++;
    } while (count < 0x116);
    return (u16)count;
}

static inline ArmyOrgSquad *squad_row(u8 index)
{
    return &ARMY_ORG_WORKSPACE->squads[index];
}

static inline int special_leader_class(u8 member)
{
    int result = 0;
    if (member >= 100 || member == 0) {
        /* Reserve entries have no character class here. */
    } else {
        u8 cls = D_80193BD1[member][0];
        if ((u8)(cls - 0x51) < 3)
            result = 1;
        else if (cls == 0xA3)
            result = 1;
    }
    if (result) return 1;
    return 0;
}

static inline u8 leader_available(ArmyOrgSquad *row)
{
    CharacterRecord *character = &g_player_character_records[row->members[row->leader]].record;
    u8 available = 1;
    if (!character->primary_class_id || (character->status_flags & 4) || !character->hp)
        available = 0;
    return available;
}

static inline int leader_class(u8 squad)
{
    ArmyOrgSquad *selected = squad_row(squad);
    CharacterRecord *leader = &g_player_character_records[selected->members[selected->leader]].record;
    return class_get_leadership(leader->primary_class_id, leader->secondary_class_id) == 2;
}

static inline int special_squad(u8 squad)
{
    u8 *base = g_army_org_workspace;
    u8 *row = base + squad * (s32)sizeof(ArmyOrgSquad);
    u8 member = ((ArmyOrgWorkspace *)(row + ((ArmyOrgWorkspace *)row)->squads[0].leader))->squads[0].members[0];
    if (special_leader_class(member)) return 1;
    return 0;
}

s32 func_000bfeec(u8 squad, u16 checks, u8 mode)
{
    s32 result = -1;
    ArmyOrgSquad *row = squad_row(squad);

    if (checks & 8)
        result = squad >= 129 ? 4 : -1;
    if (result >= 0) return result;
    if (row->leader == 255) result = 0;
    if (result >= 0) return result;
    if ((checks & 1) && (row->flags & 0x10)) result = 1;
    if (result >= 0) return result;
    if (checks & 2) {
        if (special_squad(squad)) result = 2;
    }
    if (result >= 0) return result;
    if (checks & 4) {
        if (leader_class(squad))
            result = 3;
    }
    if (result >= 0) return result;
    if (checks & 16) {
        switch (mode) {
        case 1:
            if (row->flags & 2) result = 5;
            else if (!leader_available(row)) result = 6;
            break;
        case 2:
            if ((row->flags & 16) && !leader_available(row)) result = 5;
            break;
        }
    }
    return result;
}

static inline u8 available(CharacterRecord *c)
{
    u8 ok = 1;
    if (!c->primary_class_id || (c->status_flags & 4) || !c->hp) ok = 0;
    return ok;
}

static inline u8 special_class(u8 member)
{
    u8 result = 0;
    if (member >= 100 || member == 0) {
        /* Reserve entries have no character class here. */
    } else {
        u8 cls = D_80193BD1[member][0];
        if ((u8)(cls - 81) < 3) result = 1;
        else if (cls == 163) result = 1;
    }
    return result;
}

static inline u8 commander_squad(u8 squad)
{
    u8 result = 0;
    if (squad < 128 && (ARMY_ORG_WORKSPACE->squads[squad].flags & 8)) {
        u8 legion = find_legion(squad);
        if (ARMY_ORG_WORKSPACE->legions[legion].squads[0] == squad) result = 1;
    }
    return result;
}

static inline int is_high_class(CharacterRecord *c)
{
    return c->primary_class_id >= 81;
}

static inline u8 class_byte(u8 value)
{
    return value;
}

static inline u8 effective_secondary(u8 primary, u8 secondary)
{
    u8 override = D_801EF3B8[primary];
    if (override && D_80187C59[primary][0] == secondary) secondary = override;
    return secondary;
}

static inline u8 usable_equipment(CharacterRecord *c)
{
    s32 slot;
    s32 mask = 1;
    u8 count;

    for (slot = 0, count = 0; slot < 4; slot++, mask <<= 1) {
        if ((u16)g_army_org_default_equipment_getters[slot](c->primary_class_id, c->secondary_class_id) &&
            !(func_000431a8(c->primary_class_id, c->secondary_class_id) & mask)) {
            count++;
        }
    }
    return count;
}

s32 func_000c01dc(u8 member, u16 checks, u8 mode)
{
    u8 character = member < 100 ? member : 0;
    s32 result = -1;
    u8 *state = &ARMY_ORG_WORKSPACE->members[member].flags;
    CharacterRecord *c = &g_player_character_records[character].record;
    if (checks & 128) {
        if (member == 255) result = 8;
    }
    if (result >= 0) return result;
    {
        u8 loaded = c->primary_class_id;
        if ((u8)loaded == 0) result = 0;
        if (result >= 0) return result;
        if ((checks & 256) && mode == 9) {
            u8 primary = loaded;
            u32 secondary = c->secondary_class_id;
            u8 mapped, override;
            override = D_801EF3B8[(u8)primary];
            mapped = primary;
            if (!override) mapped = D_80187C59[mapped][0];
            else mapped = override;
            if (primary >= 81U && (!mapped || (mapped != 0 && mapped >= 42))) result = 9;
            else if ((unsigned)(secondary - 36) < 3 || (unsigned)(secondary - 42) < 7 ||
                    (secondary >= 42U && (!mapped || (mapped != 0 && mapped >= 42)))) result = 10;
        }
        if (result >= 0) return result;
    }
    if (checks & 4) {
        u8 primary = c->primary_class_id;
        u32 secondary = c->secondary_class_id;
        u8 mapped, override;
        override = D_801EF3B8[(u8)primary];
        mapped = primary;
        if (!override) mapped = D_80187C59[mapped][0];
        else mapped = override;
        if (primary >= 81U && ((u32)(secondary - 36) < 3 || !mapped || (mapped != 0 && mapped >= 42)))
            result = 3;
    }
    if (result >= 0) return result;
    if ((checks & 1) && (*state & 16)) result = 1;
    if (result >= 0) return result;
    if (checks & 2) {
        if (member >= 100) {
            if (D_80191010[member] & 4) result = 2;
        } else if (!available(c)) result = 2;
    }
    if (result >= 0) return result;
    if ((checks & 8) && special_class(member)) result = 4;
    if (result >= 0) return result;
    if ((checks & 16) && (u8)army_org_is_squad_leader(member)) result = 5;
    if (result >= 0) return result;
    if (checks & 32) {
        if (!member) result = 6;
    }
    if (result >= 0) return result;
    if (checks & 64) {
        if (member != 255 && member >= 100) result = 7;
    }
    if (result >= 0) return result;
    if (checks & 256) {
        u32 secondary = c->secondary_class_id;
        u8 primary = c->primary_class_id;
        switch (mode) {
        case 1:
            if (!usable_equipment(c)) result = 9;
            break;
        case 2:
            if (is_high_class(c)) result = 9;
            break;
        case 3:
            if (!class_get_leadership(primary, secondary) || (*state & 10)) result = 9;
            else if (member < 100 && !available(c)) result = 10;
            break;
        case 4:
            if (*state & 10) result = 9;
            break;
        case 5: {
            u8 leadership = class_get_leadership(primary, secondary);
            if (!leadership) result = 9;
            else if ((*state & 48) == 48 && commander_squad(find_squad(member)) && leadership != 2)
                result = 10;
            else if (member < 100 && !available(c)) result = 11;
            break;
        }
        case 6: {
            u8 mapped = D_801EF3B8[(u8)primary];
            if (!mapped) mapped = D_80187C59[(u8)primary][0];
            if ((unsigned)(secondary - 36) < 3 || (unsigned)(secondary - 42) < 7 ||
                (secondary >= 42U && (!mapped || (mapped != 0 && mapped >= 42)))) result = 9;
            break;
        }
        case 7:
            if (!(c->equipment_slot_0 | c->equipment_slot_1 | c->equipment_slot_2 | c->equipment_slot_3))
                result = 9;
            break;
        case 8:
            if (!member && !D_80190F81) result = 9;
            else if (*state & 10) result = 10;
            break;
        case 9: {
            u16 choice;
            /* KMC barrier: preserves register allocation and zero-extension elision for secondary. */
            do { secondary = effective_secondary(primary, secondary); } while (0);

            choice = *(u16 *)(g_army_org_workspace + 0x5E8);
            if (class_byte(secondary) == choice) result = 12;
            else if (!(u8)func_000bedb8(character, (u8)choice)) result = 11;
            break;
        }
        case 10: {
            u8 effective;
            u16 choice;
            choice = *(u16 *)(g_army_org_workspace + 0x5E8);
            /* Both paths retain the same class byte across the menu selection comparison. */
            if (secondary != choice) effective = class_byte(secondary);
            else effective = class_byte(secondary);
            if (effective != choice && !(u8)func_000bedb8(character, (u8)choice)) result = 9;
            break;
        }
        }
    }
    return result;
}

u16 func_000c0a30(u8 list, u16 checks, u8 mode)
{
    s32 index;
    s32 available = 0;
    s32 squad_offset;
    ArmyOrgSquad *squad;
    s32 result;
    u8 *flags;

    switch (list) {
    case 0:
        for (index = 0; index < ARMY_ORG_MEMBER_INIT_COUNT; index++) {
            u8 *member_flags = &ARMY_ORG_WORKSPACE->members[index].flags;
            s32 check_result = func_000c01dc(index, checks, mode);
            if (check_result < 0) {
                *member_flags &= 0x7F;
                available++;
            } else if ((check_result != 0) & (check_result != 8)) {
                *member_flags |= 0x80;
            }
        }
        break;
    case 1:
        for (index = 0, squad_offset = ARMY_ORG_OFFSETOF(ArmyOrgWorkspace, squads);
             index < ARMY_ORG_PLAYER_SQUAD_LIMIT; index++, squad_offset += sizeof(ArmyOrgSquad)) {
            squad = (ArmyOrgSquad *)(g_army_org_workspace + squad_offset);
            flags = &squad->flags;
            result = func_000bfeec(index, checks, mode);
            if (result < 0) {
                *flags &= 0x7F;
                available++;
            } else if ((result != 0) & (result != 4)) {
                *flags |= 0x80;
            }
        }
        break;
    case 3: {
        s32 selected_squad = ((ArmyOrgSelection *)g_army_org_workspace)->squad;
        squad = &ARMY_ORG_WORKSPACE->squads[selected_squad];
        for (index = 0; index < ARMY_ORG_SQUAD_FORMATION_SLOTS; index++) {
            u8 member = squad->members[index];
            if (member != ARMY_ORG_EMPTY_SLOT) {
                u8 *member_flags;
                s32 check_result;
                if (member >= ARMY_ORG_SOLDIER_MEMBER_START) {
                    member_flags = &ARMY_ORG_WORKSPACE->members[0].flags;
                } else {
                    member_flags = &ARMY_ORG_WORKSPACE->members[member].flags;
                }
                check_result = func_000c01dc(member, checks, mode);
                if (check_result < 0) {
                    *member_flags &= 0x7F;
                    available++;
                } else if ((check_result != 0) & (check_result != 8)) {
                    *member_flags |= 0x80;
                }
            }
        }
        break;
    }
    }
    return available;
}

s32 func_000c0c68(ArmyOrgSquad *squad, u8 member, u8 row)
{
    CharacterRecord *character;
    u8 primary, secondary, attack, category;
    s32 power;
    u8 selected_member = member;
    s32 count;

    if (selected_member >= PLAYER_CHARACTER_TABLE_COUNT) {
        character = &g_player_character_records[0].record;
        primary = secondary = 1;
    } else {
        character = &g_player_character_records[(u8)selected_member].record;
        primary = character->primary_class_id;
        secondary = character->secondary_class_id;
    }
    attack = data_000dbdd8.attack_for_row[row](primary, secondary);
    category = attack_resolve_effective_category(&attack, primary, secondary, attack,
                character->element, character->equipment_slot_0, character->equipment_slot_1,
                character->equipment_slot_2, character->equipment_slot_3);
    if ((u32)(g_attack_table[attack].field_06[1] - 1) < 2) {
        switch (category) {
        case 3:
            power = func_000be024(0, member, row);
            break;
        case 4:
        case 5:
            power = func_000bdb74(0, member, row);
            break;
        default:
            power = func_000bddcc(0, member, row);
            break;
        }
    } else {
        power = 0;
    }

    count = (u8)class_get_row_attack_count(primary, secondary, row);
    {
        u8 *menu = g_army_org_workspace;
        u16 leader;
        u8 slot;
        u16 flags = *(u16 *)(menu + 0xA4);
        CharacterRecord *leader_record;

        if (flags & 0x100) {
            slot = ((ArmyOrgSelection *)menu)->formation_slot;
            if (squad->members[slot] == ARMY_ORG_EMPTY_SLOT) {
                slot = squad->leader;
            }
            leader = squad->members[(u8)slot];
        } else if (flags & 0x400) {
            slot = menu[0x19B];
            leader = menu[0x18B];
            if (squad->members[slot] == ARMY_ORG_EMPTY_SLOT) {
                leader = squad->members[squad->leader];
            }
        } else {
            leader = squad->members[squad->leader];
        }
        leader_record = &g_player_character_records[(u8)leader].record;
        if (selected_member != (u8)leader && leader_record->secondary_class_id == 0x21 &&
                leader_record->hp) {
            if (!(leader_record->status_flags & CHARACTER_STATUS_PETRIFIED)) {
                count++;
            }
        }
    }
    return power * count;
}
