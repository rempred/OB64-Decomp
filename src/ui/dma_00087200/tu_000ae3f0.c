#include "game/army_org.h"
#include "game/ovl01_sprite.h"
#include "game/army_org_selection_list.h"
#include "game/army_org_window.h"
#include "game/army_org_inventory_menu.h"
#include "game/army_org_selection_message.h"

typedef struct BootSlot {
    struct BootSlot *parent;
    u16 state;
    u16 field06;
} BootSlot;

typedef struct {
    u8 reserved[0x5C0];
    u8 state, position, furthest, advance, limit, field_5C5, choiceMode;
} DialogData;

typedef struct {
    s16 field_00, field_02, action, submenu, field_08;
} MenuEntry;

typedef struct {
    MenuEntry entries[8];
    s32 selected, count;
    u8 tail[4];
} ArmyMenu;

typedef struct {
    u8 reserved[0x1AB8];
    ArmyMenu menus[3];
    s16 field_1BCC, field_1BCE;
    s32 index, action;
} ArmyMenuWork;

typedef struct {
    u16 mode, phase, step;
} MenuState;

typedef struct {
    u8 pad[0xA6];
    u16 depth;
    MenuState saved[20];
    MenuState current;
} MenuStack;

typedef struct {
    s16 x, y, field_04;
} MenuPoint;

typedef struct {
    MenuPoint *points;
    s16 x, y;
    u8 disabled[48];
    s32 count, selected;
} MenuPointList;

extern u8 D_801939D0;
extern u8 D_801939D3;
extern u8 D_801939D8;
extern u8 D_801936E0;
extern u8 cold_087200_rom_end[];
/* The last archive block ends at the ROM start of overlay 02. */
extern const u8 data_000e44bc[0x434];
extern u8 D_801939D4;
extern u8 D_801939D5;
extern u8 D_801939D6;
extern u16 D_800C4B28;
extern BootSlot *D_800C4BBC;

extern void *resource_alloc(u32 bytes);
extern void memset_00023780(void *destination, s32 count);
extern void func_0006e810(void);
extern void func_000b3438(void);
extern void func_000b34a0(s8 first, s8 second, s8 third, s8 fourth, u8 fifth);
extern void func_000b3210(s32 squad);
extern void func_000bae38(void);
extern void army_org_compact_squad_order(void);
extern void army_org_compact_legion_order(void);
extern u16 func_000baad4(void);
extern u16 func_000bacec(void);
extern void func_000badd4(void);
extern void func_000c132c(void);
extern void func_000B8DE0(void);
extern void func_000ad6a0(void);
extern void func_001BAE48(void);
extern void func_001C9074(void);
void *func_000016C4(void *ptr);
void func_00019e10(void);
void D_80197DB8(void);
void func_000c1d68(void);
void D_80221CB8(void);
void func_001BAC6C(void);
void func_0002de50(u32 rom_address, u8 *destination, u32 bytes);
void *resource_load_decompressed(u32);
u32 resource_read_header_size(u32);
void *resource_dma_read(void *, u32);
void *resource_free(void *);
void func_000c5630(void);
void func_000c3dac(void);
s32 func_00046694(s32);
s32 func_0005c110(s32);
s32 func_000bbadc(u8 *a, u8 *b);
void func_000ada30(s32, s32);
void func_000b8d70(void);
void func_000b8c4c(void);
s32 func_000c55b8(void);
void func_000b9234(s32);
void func_000c4a40(void *, s32);
void func_000b8a94(void);
u8 *func_000b8e70(s32 id);
void func_000b9014(u8 *slot, s32 left, s32 top, s32 right, volatile s32 bottom);
void func_000b1f24(u8, u8);
unsigned char func_000bbad0(void);
void func_000b4a50(s32, u8);
void func_000b6d88(void);
void func_000b6b70(void);
s32 func_000b246c(void);
void func_000b69a4(void);
void func_000b4ab0(s32, s32);
u8 *func_000b8ec4(void);
void func_000c8858(u16 squad);
s32 func_000b8e18(s32);
void func_000b8868(u8 *o);
void func_000b8794(u8 *o);
void func_001BA140(void);
void func_000b982c(void);
s32 func_000c4eb4(MenuPointList *list);
u16 func_000c53a8(ArmyOrgSelectionCursor *menu);
void func_000c71e0(void);

#define ARMY_ORG_ARCHIVE_END (data_000e44bc + sizeof(data_000e44bc))
#define ARMY_ORG_ARCHIVE_SIZE ((u32)ARMY_ORG_ARCHIVE_END - (u32)cold_087200_rom_end)

#define BYTE_AT(offset) (g_army_org_workspace[(offset)])
#define HALF_AT(offset) (*(u16 *)(g_army_org_workspace + (offset)))
#define WORD_AT(offset) (*(s32 *)(g_army_org_workspace + (offset)))

void func_000ae3f0(void)
{
    s32 index;
    s32 slot;
    void *archive;

    g_army_org_workspace = resource_alloc(0x2528);
    memset_00023780(g_army_org_workspace, 0x2528);
    archive = resource_alloc(ARMY_ORG_ARCHIVE_SIZE);
    {
        u8 *workspace = g_army_org_workspace;
        u8 *next_workspace;
        workspace[0x60B] = 0;
        next_workspace = g_army_org_workspace;
        *(void **)workspace = archive;
        *(u16 *)(workspace + 0x12E) = 0;
        next_workspace[0x88] = 1;
    }
    BYTE_AT(0x1BD8) = 0;
    WORD_AT(0x34) = WORD_AT(0x38) = 0;
    HALF_AT(0x24EC) = 0;
    WORD_AT(0x24F0) = WORD_AT(0x24F4) = 0;
    WORD_AT(0x68) = WORD_AT(0x6C) = 0;
    func_0006e810();
    {
        u8 *motion, *selection, *flags, *cursor;
        motion = g_army_org_workspace;
        motion[0x609] = 3;
        selection = g_army_org_workspace;
        *(u16 *)(motion + 0xA6) = 0;
        *(u16 *)(motion + 0x120) = 0;
        *(u16 *)(motion + 0x122) = 0;
        *(u16 *)(motion + 0x124) = 0;
        *(float *)(motion + 0x5F0) = *(float *)(motion + 0x5F4) = 0.0f;
        *(float *)(motion + 0x5F8) = *(float *)(motion + 0x5FC) = *(float *)(motion + 0x600) = *(float *)(motion + 0x604) = 0.0f;
        selection[0x9E] = 1;
        flags = g_army_org_workspace;
        *(s32 *)(selection + 0x5E0) = 0;
        *(s32 *)(selection + 0x2B0) = *(s32 *)(selection + 0x2B4) = 0;
        flags[0x9C] = 0;
        cursor = g_army_org_workspace;
        *(u16 *)(flags + 0xA4) = 0;
        cursor[0x60D] = 0;
    }
    D_801939D3 = 0;
    D_801939D8 = 0;
    BYTE_AT(0x99) = 0;
    {
        u8 *lists, *slots, *indices;
        s32 offset;

        for (index = 0; index < 2; index++) {
            memset_00023780(g_army_org_workspace + 0x134 + index * 0x20, 0x20);
            offset = index * 0x20;
            lists = g_army_org_workspace;
            *(s32 *)(lists + offset + 0x144) = ARMY_ORG_EMPTY_SLOT;
        }
        lists[0x14D] = 0;
        slots = g_army_org_workspace;
        *(u16 *)(lists + 0x182) = 2;
        *(u16 *)(lists + 0x136) = 14;
        *(u16 *)(lists + 0x134) = 2;
        *(u16 *)(lists + 0x138) = 2;
        slots[0x97] = 0;
        indices = g_army_org_workspace;
        *(u16 *)(slots + 0x198) = 0;
        *(u16 *)(indices + 0x13A) = 0;
        *(u16 *)(indices + 0x184) = 0;
        *(u16 *)(indices + 0x186) = 0;
        *(u16 *)(indices + 0x18A) = indices[0x1A2E];
        *(u16 *)(indices + 0x18C) = (indices + (*(u16 *)(indices + 0x13A)))[0x1A92];
        *(u16 *)(indices + 0x18E) = (indices + (*(u16 *)(indices + 0x13A)))[0x1AB0];
        *(u16 *)(indices + 0x1A4) = (*(u16 *)(indices + 0x18A));
        indices[0x98] = 0;
    }
    func_000b3438();
    BYTE_AT(0x9A) = 0;
    HALF_AT(0x190) = 30;
    HALF_AT(0x1A8) = 0;
    func_000b34a0(1, 2, 3, 0, 4);
    WORD_AT(0x2B8) = 0;
    WORD_AT(0x2BC) = 0;
    ARMY_ORG_WORKSPACE->independent_squads = 0;
    ARMY_ORG_WORKSPACE->legion_count = 0;
    for (index = 0; index < ARMY_ORG_PLAYER_SQUAD_LIMIT; index++) {
        ArmyOrgSquad *squad = &ARMY_ORG_WORKSPACE->squads[index];
        u8 *member = g_army_org_workspace + ARMY_ORG_OFFSETOF(ArmyOrgWorkspace, squads) +
                     index * sizeof(ArmyOrgSquad) + ARMY_ORG_SQUAD_FORMATION_SLOTS - 1;
        squad->flags = 0;
        squad->legion = ARMY_ORG_EMPTY_SLOT;
        squad->leader = ARMY_ORG_EMPTY_SLOT;
        squad->source = ARMY_ORG_EMPTY_SLOT;
        for (slot = ARMY_ORG_SQUAD_FORMATION_SLOTS - 1; slot >= 0; slot--) {
            member[ARMY_ORG_OFFSETOF(ArmyOrgSquad, members)] = ARMY_ORG_EMPTY_SLOT;
            member--;
        }
        for (slot = 9; slot >= 0; slot--) {
            squad->items[slot] = 0;
        }
    }
    ARMY_ORG_WORKSPACE->independent_squads = 0;
    for (index = 0; index < ARMY_ORG_LEGION_CAPACITY; index++) {
        ArmyOrgLegion *legion = &ARMY_ORG_WORKSPACE->legions[index];
        u8 *squad_slot = g_army_org_workspace + ARMY_ORG_OFFSETOF(ArmyOrgWorkspace, legions) +
                         index * sizeof(ArmyOrgLegion) + ARMY_ORG_LEGION_SQUAD_SLOTS - 1;
        legion->count = legion->capacity = 0;
        legion->source = ARMY_ORG_EMPTY_SLOT;
        for (slot = ARMY_ORG_LEGION_SQUAD_SLOTS - 1; slot >= 0; slot--) {
            squad_slot[ARMY_ORG_OFFSETOF(ArmyOrgLegion, squads)] = ARMY_ORG_EMPTY_SLOT;
            squad_slot--;
        }
    }
    ARMY_ORG_WORKSPACE->legion_count = 0;
    army_org_unpack_workspace();
    for (index = 0; index < ARMY_ORG_PLAYER_SQUAD_LIMIT; index++) {
        func_000b3210(index);
    }
    func_000bae38();
    army_org_compact_squad_order();
    army_org_compact_legion_order();
    for (index = 0; index < 65; index++) {
        (g_army_org_workspace + index)[0x2C8] = ARMY_ORG_EMPTY_SLOT;
    }
    func_000baad4();
    func_000bacec();
    func_000badd4();
    HALF_AT(0x13A) = 0;
    HALF_AT(0x18A) = BYTE_AT(0x1A2E);
    HALF_AT(0x18C) = (g_army_org_workspace + HALF_AT(0x13A))[0x1A92];
    HALF_AT(0x18E) = (g_army_org_workspace + HALF_AT(0x13A))[0x1AB0];
    HALF_AT(0x1A4) = HALF_AT(0x18A);
    if (D_801939D0 == 1) {
        func_000c132c();
    } else {
        if (ARMY_ORG_WORKSPACE->independent_squads) {
            HALF_AT(0x182) = 3;
            HALF_AT(0x134) = 3;
            HALF_AT(0x138) = 3;
        }
        HALF_AT(0x19A) = ARMY_ORG_WORKSPACE->squads[HALF_AT(0x18C)].leader;
    }
    BYTE_AT(0x9F) = 0;
    {
        u8 *first, *second;

        first = g_army_org_workspace;
        first[0x10A8] = first[0x10B8] = 0;
        second = g_army_org_workspace;
        *(s32 *)(first + 0x10A4) = *(s32 *)(first + 0x10B4) = 0;
        second[0x10A9] = second[0x10B9] = 0;
    }
    BYTE_AT(0x1E2C) = 0;
    HALF_AT(0x130) = 1;
    func_000B8DE0();
    BYTE_AT(0x1E2D) = 0;
    for (index = 0; index < 10; index++) {
        u8 *entry = g_army_org_workspace + index * 16;
        entry[0x1E3F] = 0;
    }
    BYTE_AT(0x608) = BYTE_AT(0x60A) = 0;
    BYTE_AT(0xA2) = 0;
    HALF_AT(0x10C4) = 0;
    HALF_AT(0x10C6) = 0;
    func_000ad6a0();
    {
        u8 mode = D_801936E0;

        WORD_AT(0x128) = 0;
        if (mode) {
            func_001BAE48();
            func_001C9074();
        }
    }
}

static void func_000ae908(void) {
    func_00019e10();
    D_801939D8 = 0;
    *(s16 *)(g_army_org_workspace + 0x120) = -1;
    func_000016C4((*(void * *)((u8 *)(g_army_org_workspace) + (0x58))));
    func_000016C4((*(void * *)((u8 *)(g_army_org_workspace) + (0x4C))));
    func_000016C4((*(void * *)((u8 *)(g_army_org_workspace) + (0x48))));
    func_000016C4((*(void * *)((u8 *)(g_army_org_workspace) + (0x28))));
    func_000016C4((*(void * *)((u8 *)(g_army_org_workspace) + (0x24))));
    func_000016C4((*(void * *)((u8 *)(g_army_org_workspace) + (0x20))));
    func_000016C4((*(void * *)((u8 *)(g_army_org_workspace) + (0x60))));
    func_000016C4((*(void * *)((u8 *)(g_army_org_workspace) + (0x5C))));
    func_000016C4((*(void * *)((u8 *)(g_army_org_workspace) + (0x1C))));
    func_000016C4((*(void * *)((u8 *)(g_army_org_workspace) + (0x18))));
    func_000016C4((*(void * *)((u8 *)(g_army_org_workspace) + (0x14))));
    func_000016C4((*(void * *)((u8 *)(g_army_org_workspace) + (0x10))));
    func_000016C4((*(void * *)((u8 *)(g_army_org_workspace) + (0x2C))));
    func_000016C4((*(void * *)((u8 *)(g_army_org_workspace) + (0xC))));
    func_000016C4((*(void * *)((u8 *)(g_army_org_workspace) + (0x30))));
    if ((*(void * *)((u8 *)(g_army_org_workspace) + (0x34))) != ((void *)0)) {
        func_000016C4((*(void * *)((u8 *)(g_army_org_workspace) + (0x34))));
    }
    if ((*(void * *)((u8 *)(g_army_org_workspace) + (0x38))) != ((void *)0)) {
        func_000016C4((*(void * *)((u8 *)(g_army_org_workspace) + (0x38))));
    }
    func_000016C4((*(void * *)((u8 *)(g_army_org_workspace) + (0x3C))));
    if ((*(void * *)((u8 *)(g_army_org_workspace) + (0x40))) != ((void *)0)) {
        func_000016C4((*(void * *)((u8 *)(g_army_org_workspace) + (0x40))));
    }
    if ((*(void * *)((u8 *)(g_army_org_workspace) + (0x44))) != ((void *)0)) {
        func_000016C4((*(void * *)((u8 *)(g_army_org_workspace) + (0x44))));
    }
    if ((*(void * *)((u8 *)(g_army_org_workspace) + (0x50))) != ((void *)0)) {
        func_000016C4((*(void * *)((u8 *)(g_army_org_workspace) + (0x50))));
    }
    if ((*(void * *)((u8 *)(g_army_org_workspace) + (0x54))) != ((void *)0)) {
        func_000016C4((*(void * *)((u8 *)(g_army_org_workspace) + (0x54))));
    }
    func_000016C4((*(void * *)((u8 *)(g_army_org_workspace) + (0x8))));
    func_000016C4((*(void * *)((u8 *)(g_army_org_workspace) + (0x4))));
    func_000016C4((*(void * *)((u8 *)(g_army_org_workspace) + (0x68))));
    func_000016C4((*(void * *)((u8 *)(g_army_org_workspace) + (0x6C))));
    D_80199E00((*(void * *)((u8 *)(g_army_org_workspace) + (0x24F0))));
    D_80199E00((*(void * *)((u8 *)(g_army_org_workspace) + (0x24F4))));
    D_80197DB8();
    func_000c1d68();
    func_000016C4((*(void * *)((u8 *)(g_army_org_workspace) + (0x0))));
    func_000016C4(g_army_org_workspace);
    g_army_org_workspace = ((void *)0);
    D_801939D0 = 0;
    if (D_801936E0 != 0) {
        D_80221CB8();
    }
}

#define WORK g_army_org_workspace
#define FIELD(type, base, offset) (*(type *)((u8 *)(base) + (offset)))
#define MODE(base) FIELD(s16, (base), 0x120)
#define PHASE(base) FIELD(s16, (base), 0x122)
#define STEP(base) FIELD(s16, (base), 0x124)
#define SLOTS(x) (((ArmyOrgWindowList *)(x))->windows)
#define MENUS(x) ((ArmyMenuWork *)(x))
#define STACK(base) ((MenuStack *)(base))

#define SAVE_STATE(base) { \
    STACK(base)->saved[STACK(base)->depth].mode = STACK(base)->current.mode; \
    STACK(base)->saved[STACK(base)->depth].phase = STACK(base)->current.phase; \
    STACK(base)->saved[STACK(base)->depth].step = STACK(base)->current.step; \
}

#define PUSH_STATE(base, nextMode, nextPhase) { \
    SAVE_STATE(base); \
    STACK(base)->depth++; \
    MODE(base) = (nextMode); \
    PHASE(base) = (nextPhase); \
    STEP(base) = 0; \
}

#define RESTORE_STATE(base) { \
    STACK(base)->depth--; \
    STACK(base)->current.mode = STACK(base)->saved[STACK(base)->depth].mode; \
    STACK(base)->current.phase = STACK(base)->saved[STACK(base)->depth].phase; \
    STACK(base)->current.step = STACK(base)->saved[STACK(base)->depth].step; \
}

s32 func_000aeb8c(void)
{
    ArmyOrgWindow *window;
    s16 mode;
    s32 flaggedCount;
    u16 countdown;
    u32 increment;
    u32 sum;
    u32 clamped;
    u32 nextIncrement;
    u8 *record;
    u8 *initial;
    u8 *work;

    if (D_801936E0 != 0) {
        func_001BAC6C();
    }
    initial = WORK;
    FIELD(u16, initial, 0x1AA) = (u16) D_800E79B0;
    FIELD(u16, initial, 0xA4) &= 0xF7FF;
    FIELD(u16, initial, 0x12C)++;
    countdown = FIELD(u16, initial, 0x12E);
    if (countdown != 0) {
        FIELD(u16, initial, 0x12E) = (u16) (countdown - 1);
    }

/* Modes that restore a waiting caller can dispatch it again in the same call. */
dispatch:
    work = WORK;
    mode = MODE(work);

    switch (mode) {
    case 0: {
        BootSlot *stateSlot;
        u8 *resource;
        s32 inventoryIndex;
        u32 *firstTable;
        u32 *secondTable;

        func_0002de50((u32)cold_087200_rom_end, FIELD(void *, work, 0), ARMY_ORG_ARCHIVE_SIZE);
        FIELD(void *, WORK, 4) = resource_load_decompressed(0x01DC873EU);
        resource = resource_load_decompressed(0x01DCB92CU);
        stateSlot = D_800C4BBC;
        FIELD(u8 *, WORK, 8) = resource;
        record = (u8 *)stateSlot->parent;
        if (record && ((BootSlot *)record)->state != 3) {
            FIELD(void *, WORK, 0xC) = resource_load_decompressed(0x01DB156C);
        } else {
            FIELD(void *, WORK, 0xC) = resource_load_decompressed(0x01DB25F0);
        }
        FIELD(void *, WORK, 0x2C) = resource_load_decompressed(0x01DC2D10U);
        firstTable = resource_alloc(resource_read_header_size(0x01DEA00AU));
        resource_dma_read(firstTable, 0x01DEA00AU);
        FIELD(void *, WORK, 0x30) = resource_load_decompressed(*firstTable);
        resource_free(firstTable);
        secondTable = resource_alloc(resource_read_header_size(0x01DEC07CU));
        resource_dma_read(secondTable, 0x01DEC07CU);
        FIELD(void *, WORK, 0x3C) = resource_load_decompressed(*secondTable);
        resource_free(secondTable);
        FIELD(void *, WORK, 0x10) = resource_load_decompressed(0x01DB3672U);
        FIELD(void *, WORK, 0x14) = resource_load_decompressed(0x01DB399AU);
        FIELD(void *, WORK, 0x18) = resource_load_decompressed(0x01DEE82CU);
        FIELD(void *, WORK, 0x1C) = resource_load_decompressed(0x01DF7BF8U);
        FIELD(void *, WORK, 0x5C) = resource_load_decompressed(0x01DC326EU);
        FIELD(void *, WORK, 0x60) = resource_load_decompressed(0x01DF98EAU);
        FIELD(void *, WORK, 0x20) = resource_load_decompressed(0x01DB47A0U);
        FIELD(void *, WORK, 0x24) = resource_load_decompressed(0x01DBB2ACU);
        FIELD(void *, WORK, 0x28) = resource_load_decompressed(0x01DC3320U);
        FIELD(void *, WORK, 0x48) = resource_alloc(0xC00U);
        FIELD(void *, WORK, 0x4C) = resource_alloc(0xC00U);
        func_000c5630();
        FIELD(void *, WORK, 0x58) = resource_load_decompressed(0x01DC2EE8U);
        FIELD(void *, WORK, 0x80) = resource_load_decompressed(0x01E39C4EU);
        func_000c3dac();
        resource_free(FIELD(void *, WORK, 0x80));
        FIELD(u8, WORK, 0x5E6) = 0x10U;
        if ((func_00046694(0x20) != 0) && (func_0005c110(0x20) != 0)) {
            if (D_800E79B0 & 8) {
                for (inventoryIndex = 0; inventoryIndex < 40; inventoryIndex++) {
                    ScenarioInventory *item = &g_item_inventory[inventoryIndex];
                    if (item->field00 && item->field03 < 99U) {
                        item->field03 = 98;
                    }
                }
                for (inventoryIndex = 0; inventoryIndex < EQUIPMENT_INVENTORY_CAPACITY; inventoryIndex++) {
                    InventoryEntry *equipment = &g_equipment_inventory[inventoryIndex];
                    if (equipment->equipment_id && equipment->total_count < 99U) {
                        equipment->total_count = 98;
                    }
                }
            }
        }
        STEP(WORK) = 0;
        PHASE(WORK) = 0;
        MODE(WORK)++;
        break;
    }

    case 1: {
        u8 excess;
        u8 *resume;

        /* Both excess counts go to the same byte. Only the return value is used. */
        if (func_000bbadc(&excess, &excess) & 0xFF) {
            MENUS(WORK)->index = 0;
            /* Retail writes menus[0].selected twice before calling func_000ada30. */
            FIELD(volatile s32, WORK, 0x1B08) = 0;
            MENUS(WORK)->menus[0].selected = 0;
            func_000ada30(MENUS(WORK)->index, 8);
            MODE(WORK) = 15;
        } else {
            resume = &D_801939D0;
            if (*resume == 1) {
                FIELD(s8, WORK, 0x14D) = 0;
                FIELD(s8, WORK, 0x609) = 0;
                MENUS(WORK)->index = 1;
                MENUS(WORK)->menus[0].selected = 0;
                MENUS(WORK)->menus[1].selected = 4;
                func_000ada30(MENUS(WORK)->index, 4);
                FIELD(s8, WORK, 0x9E) = 0;
                MODE(WORK) = 3;
                SAVE_STATE(WORK);
                STACK(WORK)->depth++;
                STEP(WORK) = 0;
                MODE(WORK) = 4;
                PHASE(WORK) = 2;
                SAVE_STATE(WORK);
                MODE(WORK) = 6;
                MENUS(WORK)->action = 0x17;
                PHASE(WORK) = 0;
                STEP(WORK) = 0;
                STACK(WORK)->depth++;
                *resume = 0;
                PHASE(WORK) = 1;
                func_000b8d70();
                FIELD(u8, WORK, 0x5E6) = 0U;
            } else {
                MODE(WORK)++;
            }
            D_801939D0 = 0U;
        }
        break;
    }

    case 2: {
        s16 transitionPhase;
        u16 transitionButtons;
        u8 level;
        u8 previousLevel;

        transitionPhase = PHASE(work);

        switch (transitionPhase) {
        case 0:
            func_000b8c4c();
            FIELD(s8, WORK, 0x14D) = 0;
            PHASE(WORK)++;
            break;

        case 1:
            level = FIELD(u8, WORK, 0x5E6);
            if ((level + 0x10) < 0xFF) {
                FIELD(u8, WORK, 0x5E6) = (u8) (level + 0x10);
            } else {
                FIELD(u8, WORK, 0x5E6) = 0xFFU;
                PHASE(WORK) = 4;
                PUSH_STATE(WORK, 10, 0);
            }
            break;

        case 2:
            func_000b8c4c();
            FIELD(s8, WORK, 0x14D) = 0;
            FIELD(u8, WORK, 0x5E6) = 0x80U;
            PHASE(WORK)++;
            break;

        case 3:
            if ((FIELD(u8, work, 0x5E6) + 0x10) >= 0xFF) {
                FIELD(u8, work, 0x5E6) = 0xFFU;
                PHASE(WORK)++;
                PUSH_STATE(WORK, 10, 0);
                break;
            }
            FIELD(u8, work, 0x5E6) += 0x10;
            break;

        case 4:
            if (func_000c55b8() & 0xFF) {
                FIELD(u8, WORK, 0xA0) |= 0x82;
                PUSH_STATE(WORK, 8, 0);
                break;
            }
            transitionButtons = D_800E8100;
            if (transitionButtons & 0xC000) {
                army_org_play_sound_effect(6);
                func_000b9234(0x15);
                func_000b9234(6);
                func_000b9234(0x10);
                PHASE(WORK)++;
                PUSH_STATE(WORK, 10, 0);
                PUSH_STATE(WORK, 2, 10);
                break;
            }
            if (transitionButtons & 0x1000) {
                D_801939D4 = (s8) FIELD(u16, WORK, 0x18A);
                FIELD(s8, WORK, 0x98) = 0;
                FIELD(s8, WORK, 0x60D) = 1;
                func_000c4a40(WORK + 0x610, 9);
                PUSH_STATE(WORK, 13, 1);
                break;
            }
            if (transitionButtons & 0x10) {
                army_org_play_sound_effect(6);
                func_000b9234(0x15);
                func_000b9234(6);
                func_000b9234(0x10);
                MODE(WORK)++;
                PHASE(WORK) = 0;
                PUSH_STATE(WORK, 4, 0);
                PUSH_STATE(WORK, 10, 0);
                PUSH_STATE(WORK, 2, 10);
            }
            break;

        case 5:
            func_000b8a94();
            PHASE(WORK) = 99;
            PUSH_STATE(WORK, 10, 0);
            break;

        case 10:
            previousLevel = FIELD(u8, WORK, 0x5E6);
            if (previousLevel - 16 > 128) {
                FIELD(u8, WORK, 0x5E6) = previousLevel - 16;
            } else {
                FIELD(u8, WORK, 0x5E6) = 0;
                RESTORE_STATE(WORK);
            }
            break;

        case 99:
            PHASE(WORK) = 0;
            MODE(WORK)++;
            break;
        }
        break;
    }

    case 3: {
        u16 windowButtons;

        window = (ArmyOrgWindow *)func_000b8e70(0);
        if ((window != 0) && (window->type == 0)) {
            if (func_000c55b8() & 0xFF) {
                FIELD(u8, WORK, 0xA0) |= 0x82;
                PUSH_STATE(WORK, 8, 0);
                goto checkWindowInput;
            }
            windowButtons = D_800E8100;
            if (windowButtons & 0x10) {
                army_org_play_sound_effect(6);
                if (FIELD(u8, WORK, 0x99) != 0) {
                    func_000b9014(func_000b8e70(0), 0x120, 0x14, 0x128, 0x1C);
                    FIELD(u8, WORK, 0x99) = 0U;
                }
                func_000b9234(0);
                PUSH_STATE(WORK, 4, 0);
                PUSH_STATE(WORK, 10, 0);
                goto checkWindowInput;
            }
            if (windowButtons & 0x1000) {
                /* Save all three selection indices before entering the point list. */
                do {
                    D_801939D4 = (s8) FIELD(u16, WORK, 0x18A);
                    D_801939D5 = (s8) FIELD(u16, WORK, 0x18C);
                    D_801939D6 = (s8) FIELD(u16, WORK, 0x18E);
                } while (0);
                PUSH_STATE(WORK, 13, 0);
            }
        }

    checkWindowInput:
        if (!(D_800E8100 & 0x1030)) {
            func_000b1f24(1U, 0U);
        }
        break;
    }

    case 4: {
        s16 menuPhase;
        s16 submenu;
        s32 nextMenu;
        s32 previousIndex;
        s32 parentMenu;
        s32 direction;
        s32 nextIndex;
        s32 previous;
        s32 index;
        u8 selectionChanged;
        s32 menuIndex;
        u16 menuButtons;
        ArmyMenu *menu;
        MenuEntry *entry;
        BootSlot *parentSlot;

        menuPhase = PHASE(work);

        switch (menuPhase) {
        case 0:
            MENUS(work)->index = 0;
            MENUS(work)->menus[0].selected = 0;
            if (func_000bbad0()) {
                func_000ada30(0, 1);
            } else {
                func_000ada30(0, 0);
            }
            /* fall through */
        case 1:
            FIELD(s32, WORK, 0x10BC) = 0x309;
            FIELD(s32, WORK, 0x10AC) = 0x309;
            FIELD(s16, WORK, 0x10C4) = 0;
            PHASE(WORK) = 2;
            /* fall through */
        case 2:
            FIELD(s8, WORK, 0x14D) = 0;
            FIELD(s8, WORK, 0x609) = 0;
            PHASE(WORK)++;
            break;

        case 3:
            MENUS(work)->field_1BCC = 1;
            menu = &MENUS(work)->menus[MENUS(work)->index];
            index = menu->selected;
            entry = &menu->entries[index];
            previousIndex = index;
            if (func_000c55b8() & 0xFF) {
                FIELD(u8, WORK, 0xA0) |= 0x82;
                PUSH_STATE(WORK, 8, 0);
                break;
            }
            menuButtons = D_800E8100;
            if (menuButtons & 0x1000) {
                army_org_play_sound_effect(0x10);
                func_000b4a50(entry->action | 0x110000, 1U);
            } else if (menuButtons & 0x8000) {
                army_org_play_sound_effect(6);
                submenu = entry->submenu;
                if (submenu > 0) {
                    if ((submenu == 7) && (D_801936E0 == 0)) {
                        parentSlot = D_800C4BBC->parent;
                        if ((parentSlot != 0) && (parentSlot->state != 5)) {
                            entry->submenu = 9;
                        }
                    }
                    nextMenu = MENUS(WORK)->index + 1;
                    MENUS(WORK)->index = nextMenu;
                    func_000ada30(nextMenu, (s32) entry->submenu);
                    MENUS(WORK)->menus[MENUS(WORK)->index].selected = 0;
                    if (entry->submenu == 5) {
                        func_000b6d88();
                        PUSH_STATE(WORK, 10, 0);
                        break;
                    }
                } else {
                    MENUS(WORK)->action = (s32) entry->action;
                    MENUS(WORK)->field_1BCC = 0;
                    FIELD(s32, WORK, 0x78) = MENUS(WORK)->menus[MENUS(WORK)->index].selected;
                    if ((FIELD(u8, WORK, 0xA1) != 1) && (MENUS(WORK)->action != 8)) {
                        func_000b8d70();
                    }
                    PHASE(WORK)--;
                    PUSH_STATE(WORK, 6, 0);
                    break;
                }
            } else if (menuButtons & 0x4000) {
                army_org_play_sound_effect(1);
                menuIndex = MENUS(WORK)->index;
                if (menuIndex > 0) {
                    selectionChanged = 0;
                    if (menuIndex == 1) {
                        /* Keep the old byte across the call, then reuse it as the change flag. */
                        selectionChanged = FIELD(u8, WORK, 0xA1);
                        func_000b6b70();
                        selectionChanged = selectionChanged != FIELD(u8, WORK, 0xA1);
                    }
                    parentMenu = MENUS(WORK)->index - 1;
                    MENUS(WORK)->index = parentMenu;
                    if (parentMenu == 0) {
                        if (func_000bbad0()) {
                            func_000ada30(MENUS(WORK)->index, 1);
                        } else {
                            func_000ada30(MENUS(WORK)->index, 0);
                        }
                    }
                    if (selectionChanged != 0) {
                        PUSH_STATE(WORK, 5, 0);
                        break;
                    }
                } else {
                    func_000b3438();
                    func_000b8a94();
                    RESTORE_STATE(WORK);
                    MENUS(WORK)->field_1BCC = 0;
                }
            } else {
                direction = func_000b246c();
                if (direction == 3) {
                    nextIndex = menu->selected + 1;
                    menu->selected = nextIndex;
                    if (nextIndex >= menu->count) {
                        menu->selected = 0;
                    }
                } else if (direction == 2) {
                    previous = menu->selected - 1;
                    menu->selected = previous;
                    if (previous < 0) {
                        menu->selected = (s32) (menu->count - 1);
                    }
                }
                if (previousIndex != menu->selected) {
                    army_org_play_sound_effect(2);
                }
            }
            break;
        }
        break;
    }

    case 5: {
        s32 slotIndex;

        flaggedCount = 0;
        for (slotIndex = 0; slotIndex < 10; slotIndex++) {
            window = &SLOTS(work)[slotIndex];
            flaggedCount += window->flags != 0;
        }
        if (flaggedCount == 0) {
            RESTORE_STATE(WORK);
        }
        break;
    }

    case 1001: {
        s32 typedSlotIndex;

        flaggedCount = 0;
        for (typedSlotIndex = 0; typedSlotIndex < 10; typedSlotIndex++) {
            window = &SLOTS(work)[typedSlotIndex];
            if (window->type) {
                flaggedCount += window->flags != 0;
            }
        }
        if (flaggedCount == 0) {
            goto restoreAndRetry;
        }
        break;
    }

    case 6:
        func_000b69a4();
        break;

    case 7: {
        u8 *resetWork;

        FIELD(s8, work, 0x88) = 1;
        resetWork = WORK;
        FIELD(u8, resetWork, 0xA0) = 0U;
        STACK(resetWork)->depth = 2;
        RESTORE_STATE(WORK);
        break;
    }

    case 8:
        switch (PHASE(work)) {
        case 0:
            PHASE(WORK)++;
            func_000b4ab0(0x40066, 1);
            break;

        case 1:
            if (!FIELD(u8, work, 0x9B)) {
                PHASE(work)++;
            } else {
                FIELD(u8, work, 0xA0) = 0;
                RESTORE_STATE(WORK);
            }
            break;

        case 2:
            MENUS(WORK)->action = 8;
            PHASE(WORK) = 0;
            MODE(WORK) = 6;
            break;
        }
        break;

    case 9:
        switch (PHASE(work)) {
        case 0:
            PHASE(WORK)++;
            func_000b4ab0(0x40066, 1);
            break;

        case 1:
            if (FIELD(u8, work, 0x9B) == 0) {
                PHASE(work)++;
                PUSH_STATE(work, 6, 99);
            } else {
                FIELD(u8, WORK, 0xA0) = 0U;
                RESTORE_STATE(WORK);
            }
            break;

        case 2:
            MENUS(WORK)->action = 8;
            PHASE(WORK) = 0;
            MODE(WORK) = 6;
            break;
        }
        break;

    case 10: {
        s16 step;
        ArmyOrgWindow *activeWindow;
        u8 *stepWork;

        activeWindow = (ArmyOrgWindow *)func_000b8ec4();
        if ((activeWindow != 0) && (activeWindow->type != 0)) {
            activeWindow = (ArmyOrgWindow *)func_000b8e70(0);
            stepWork = WORK;
            step = STEP(stepWork);

            switch (step) {
            case 1:
                if (activeWindow->alternate_alpha != 0) {
                    STEP(stepWork) = 0;
                    FIELD(u16, stepWork, 0x182) = (u16) FIELD(u16, stepWork, 0x134);
                }
                break;

            case 2:
                if (activeWindow->alternate_alpha != 0) {
                    u8 *next;
                    FIELD(s8, stepWork, 0x9C) = 0;
                    next = WORK;
                    FIELD(u16, stepWork, 0x182) = 0;
                    func_000c8858(FIELD(u16, next, 0x18C));
                    STEP(WORK) = 0;
                }
                break;

            case 3:
                if (activeWindow->alternate_alpha != 0) {
                    FIELD(u16, stepWork, 0x182) = 1U;
                    STEP(stepWork) = 0;
                }
                break;
            }
            break;
        }
        goto restoreAndRetry;
    }

    case 17: {
        ArmyOrgWindow *firstWindow;

        firstWindow = (ArmyOrgWindow *)func_000b8e70(0);
        if (firstWindow && firstWindow->type) {
            break;
        }
        /* fall through */
    }

    restoreAndRetry:
        RESTORE_STATE(WORK);
        goto dispatch;

    case 11: {
        ArmyOrgWindow *dialogSlot;
        s32 windowIndex;
        s32 decremented;
        s32 sound;
        u16 scrollButtons;
        u16 choiceButtons;
        u16 moveButtons;
        u8 oldPosition;
        u8 choiceMode;
        u8 dialogState;
        u8 position;
        u8 choice;
        u8 nextPosition;
        DialogData *dialog;

        windowIndex = func_000b8e18(0x100);
        if ((s16)windowIndex >= 0) {
            record = WORK;
            dialog = SLOTS(record)[(s16)windowIndex].data;
            dialogState = dialog->state;
            dialogSlot = &SLOTS(record)[(s16)windowIndex];

            switch (dialogState) {
            case 0:
                if (dialog->position && (D_800E8100 & 0x10)) {
                    dialog->state = 1;
                } else if ((dialog->position + dialog->advance) < (s32) dialog->limit) {
                    if (D_800E8100 & 0x8000) {
                        army_org_play_sound_effect(3);
                        dialog->position = (u8) (dialog->position + dialog->advance);
                    }
                } else {
                    choiceMode = dialog->choiceMode;
                    if (choiceMode) {
                        dialog->state = choiceMode + 4;
                    } else if ((D_800E8100 & 0xC000) && dialogSlot->type == 0) {
                        army_org_play_sound_effect(0x19);
                        dialog->state = 3;
                    }
                }
                position = dialog->position;
                if ((u8) dialog->furthest < position) {
                    dialog->furthest = position;
                }
                break;

            case 1:
                if (D_800E79B0 & 0x10) {
                    scrollButtons = D_800E8700;
                    oldPosition = dialog->position;
                    if (scrollButtons & 0x800) {
                        decremented = oldPosition - 1;
                        /* Clamp the decrement at zero. */
                        dialog->position = (u8)(decremented & (~decremented >> 31));
                    } else if (scrollButtons & 0x400) {
                        if (oldPosition + 1 <= dialog->furthest) {
                            nextPosition = oldPosition + 1;
                        } else {
                            nextPosition = oldPosition;
                        }
                        dialog->position = nextPosition;
                    }
                    if (oldPosition != dialog->position) {
                        army_org_play_sound_effect(2);
                    }
                } else {
                    dialog->state = 2U;
                }
                break;

            case 2:
                if (D_800E8100 & 0x10) {
                    dialog->state = 1;
                } else if (dialog->position < dialog->furthest) {
                    if (FIELD(u16, WORK, 0x12C) & 1) {
                        army_org_play_sound_effect(2);
                        dialog->position++;
                    }
                } else {
                    dialog->state = 0;
                }
                break;

            case 3:
                func_000b9234(0x100);
                dialog->state++;
                break;

            case 5:
                func_000b8868((u8 *)dialogSlot);
                dialog->state = 7U;
                break;

            case 6:
                func_000b8794((u8 *)dialogSlot);
                dialog->state = 7;
                break;

            case 7:
                {
                    s16 choiceWindow = func_000b8e18(4);
                    dialogSlot = &SLOTS(WORK)[choiceWindow];
                }
                if (dialogSlot->alpha == 0xFF) {
                    choiceButtons = D_800C4B28;
                    if (choiceButtons & 0x8000) {
                        sound = 6;
                        if (dialogSlot->field_E7 != 0) {
                            sound = 1;
                        }
                        army_org_play_sound_effect(sound);
                        func_000b9234(4);
                        FIELD(u8, WORK, 0x9B) = dialogSlot->field_E7;
                        dialog->state = 3;
                        break;
                    }
                    if (choiceButtons & 0x4000) {
                        army_org_play_sound_effect(1);
                        dialogSlot->field_E7 = 1U;
                        func_000b9234(4);
                        FIELD(u8, WORK, 0x9B) = dialogSlot->field_E7;
                        dialog->state = 3U;
                    } else {
                        if ((dialog->position != 0) && (choiceButtons & 0x10)) {
                            SLOTS(WORK)[(s16)windowIndex].field_E7 = dialogSlot->field_E7;
                            func_000b9234(4);
                            dialog->state = 1;
                            break;
                        }
                        moveButtons = D_800C4B28;
                        if (moveButtons & 0x800) {
                            if (dialogSlot->field_E7 != 0) {
                                army_org_play_sound_effect(2);
                                dialogSlot->field_E7--;
                            }
                        } else if (moveButtons & 0x400) {
                            choice = dialogSlot->field_E7;
                            if (choice != 0) {
                                if (dialog->choiceMode == 1) {
                                    break;
                                }
                                if (choice != 1) {
                                    break;
                                }
                            }
                            army_org_play_sound_effect(2);
                            dialogSlot->field_E7++;
                        }
                    }
                }
                break;
            }
        } else {
            RESTORE_STATE(WORK);
        }
        break;
    }

    case 12:
        if (D_800E8100 & 0x8000) {
            func_000b9234(0x100);
            RESTORE_STATE(WORK);
        }
        break;

    case 13: {
        s16 pointPhase;
        s32 request;
        MenuPoint *points;
        s32 previousPoint;
        s32 pointResult;
        u16 pointValue;
        u8 messageMode;

        pointPhase = PHASE(work);

        switch (pointPhase) {
        case 0:
            request = func_000c53a8(&((ArmyOrgListWorkspace *)WORK)->selection.lists[0]) & 0xFFFF;
            if (request != 0xFFFF) {
                func_000c4a40(WORK + 0x610, request);
                FIELD(s8, WORK, 0x60D) = 1;
            } else {
                army_org_play_sound_effect(7);
                RESTORE_STATE(WORK);
            }
            PHASE(WORK) += 2;
            break;

        case 1:
            FIELD(s8, work, 0x60D) = 1;
            PHASE(WORK)++;
            break;

        case 2:
            previousPoint = FIELD(s32, WORK, 0x64C);
            pointResult = func_000c4eb4((MenuPointList *)(WORK + 0x610));

            switch (pointResult) {
            case 1:
                army_org_play_sound_effect(0x10);
                points = FIELD(MenuPoint *, WORK, 0x610);
                pointValue = points[FIELD(s32, WORK, 0x64C)].field_04;
                messageMode = 1;
                if (FIELD(u16, WORK, 0x90) == 0xA) {
                    messageMode = 2;
                }
                if (pointValue & 0x4000) {
                    func_000b4a50(func_000c58b0((u8)pointValue), messageMode);
                } else {
                    func_000b4a50((pointValue & 0xFF) | 0x150000, messageMode);
                }
                break;

            case 2:
                FIELD(s8, WORK, 0x60D) = 0;
                RESTORE_STATE(WORK);
                break;

            case 0:
                if (previousPoint != FIELD(s32, WORK, 0x64C)) {
                    army_org_play_sound_effect(2);
                }
                break;
            }
            break;
        }
        break;
    }

    case 14:
        func_000ae908();
        D_801939D0 = 1U;
        return 2;

    case 15:
        if ((FIELD(u8, work, 0x5E6) + 0x10) < 0x80) {
            FIELD(u8, work, 0x5E6) = (u8) (FIELD(u8, work, 0x5E6) + 0x10);
        } else {
            FIELD(u8, work, 0x5E6) = 0U;
            MODE(WORK)++;
        }
        break;

    case 16:
        func_000c71e0();
        break;

    case 999:
        func_000ae908();
        return 1;

    case 1000:
        func_000ae908();
        return 3;
    }

    if (FIELD(u32, WORK, 0x144) < 0xFFU) {
        increment = FIELD(u32, WORK, 0x148);
        nextIncrement = 8;
        if (increment < 0x20U) {
            nextIncrement = increment * 2;
        }
        FIELD(u32, WORK, 0x148) = nextIncrement;
        sum = FIELD(u32, WORK, 0x144) + nextIncrement;
        clamped = 0xFF;
        if (sum < 0x100U) {
            clamped = sum;
        }
        FIELD(u32, WORK, 0x144) = clamped;
    } else {
        FIELD(u32, WORK, 0x144) = 0xFFU;
    }
    func_000b982c();
    if (D_801936E0 != 0) {
        func_001BA140();
    }
    return 0;
}
