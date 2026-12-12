#include "common/types.h"
#include "common/bcopy.h"
#include "game/battle_art_lookup.h"
#include "game/character_record.h"
#include "game/combat_pose_lookup.h"
#include "game/equipment_data.h"
#include "game/resource_arena.h"
#include "game/scene_projection.h"

typedef struct { s16 x, y, z; } PosePoint;

u8 *D_801D0684;
u8 *D_801D0688;
u8 (*D_801D068C)[2];
u8 *D_801D0690;
u8 *D_801D0694;
u8 *D_801D0698;
s16 *D_801D069C;
s16 *D_801D06A0;
u8 *D_801D06A4;
PosePoint *D_801D06A8;
u8 *D_801D06AC;

/* The lookup uses 0xA0 entries followed by 12 zero bytes. */
static u8 D_801CEE14[0xAC] = {
      0,   0,   1,   2,   3,   4,   5,   6,   7,   8,
      9,  10,  11,  12,  13,  14,  15,  16,  17,  18,
     19,  20,  21,  22,  22,  23,  24,  25,  26,  27,
     28,  29,  30,  31,  32,  33,  34,  35,  36,  37,
     38,  39,  40,  41,  42,   0,   0,   0,   0,  43,
     44,   0,   0,   0,   0,  45,  45,  46,  46,  47,
     48,  48,  48,  49,  49,  50,  50,  51,  52,  52,
     52,  53,  53,  54,  54,  55,  56,  56,  56,  57,
     57,  58,  58,  59,  60,  60,  60,  61,  61,  62,
     62,  63,  63,  64,  64,  65,  66,  66,  66,  67,
     68,  69,  70,  71,  71,  72,  72,  73,  73,  73,
     74,  74,  75,  75,  76,  76,  76,  77,  77,  78,
     78,  79,  79,  79,  80,  80,  81,  81,  82,  82,
     82,  83,  83,  84,  84,  85,  85,  85,  86,  86,
     87,  87,  88,  88,  88,   0,  89,  90,  91,  92,
     93,  94,  95,  96,  97,  97,  97,  98,  99, 100,
};

extern u8 *D_801D0680;
extern u8 *D_801D0738;
extern u8 *D_801D06F4;
extern u8 *D_801D073C;
extern u8 *D_801D0830;

extern u32 resource_read_header_size(u32 key);
extern void *resource_dma_read(void *data, u32 key);
extern void *resource_alloc(u32 size);
extern void *resource_free(void *resource);

signed char *func_00201430(u8 i) {
    return (s8 *)g_attack_table[i + 0x37].name;
}

s32 func_0020144C(u8 code)
{
    if ((u8)(code - 0x11) < 0x1C) {
        return (u8)(code + 0x50);
    }
    if ((u8)(code + 0x6E) < 8) {
        return (u8)(code + 0xEB);
    }
    if ((u8)(code - 0x37) < 0x24) {
        return (u8)(code + 0xC9);
    }
    if ((u8)(code - 0x5B) < 0x36) {
        return (u8)(code + 0xCC);
    }
    if ((u8)(code + 0x66) < 3) {
        return (u8)(code + 0x8A);
    }
    return 1;
}

u8 func_002014C4(unsigned int a) {
    if ((u8)a < 36) {
        return a + 55;
    }
    if ((u8)(a - 36) < 3) {
        return a + 118;
    }
    if ((u8)(a - 39) < 54) {
        return a + 52;
    }
    if ((u8)(a - 97) < 28) {
        return a + 176;
    }
    if ((u8)(a - 125) < 8) {
        return a + 21;
    }
    return 1;
}

unsigned char func_00201538(int arg0) {
    return (*(unsigned char *)((signed char *)((((arg0 & 0xFF) * 2) + 0x801D0000)) + (-0x1310)));
}

int func_00201550(int arg0) {
    return (*(unsigned char *)((signed char *)((((arg0 & 0xFF) * 2) + 0x801D0000)) + (-0x130F))) & 0xF;
}

unsigned char func_0020156C(unsigned short itemId)
{
    return (*(unsigned char **)0x801D0680)[itemId];
}

unsigned char func_00201584(int sourceArt, int ownerContext)
{
    unsigned char *entry;

    if (*(unsigned char *)(sourceArt * 0x48 + 0x80187C59) != ownerContext) {
        entry = *(unsigned char **)0x801D0684 + ownerContext;
    } else {
        entry = *(unsigned char **)0x801D0684 + sourceArt;
    }
    return *entry;
}

int func_002015C8(int sourceArt, int ownerContext, int flagA, int flagB)
{
    int classBlock = ownerContext * 4;
    int flagOffset;

    if (*(unsigned char *)(sourceArt * 0x48 + 0x80187C59) != ownerContext) {
        flagOffset = flagA * 2;
    } else {
        flagOffset = flagA * 2;
        classBlock = sourceArt * 4;
    }
    return *(unsigned short *)((flagOffset + classBlock + flagB) * 2 + *(unsigned int *)0x801D0690) & 0xFFF;
}

int func_0020161C(int sourceArt, int ownerContext, int flagA, int flagB)
{
    int classBlock = ownerContext * 4;
    int flagOffset;

    if (*(unsigned char *)(sourceArt * 0x48 + 0x80187C59) != ownerContext) {
        flagOffset = flagA * 2;
    } else {
        flagOffset = flagA * 2;
        classBlock = sourceArt * 4;
    }
    return (unsigned int)*(unsigned short *)((flagOffset + classBlock + flagB) * 2 + *(unsigned int *)0x801D0690) >> 12;
}

float func_00201670(int sourceArt, int ownerContext)
{
    float value;
    unsigned char entry;

    if (*(unsigned char *)(sourceArt * 0x48 + 0x80187C59) == ownerContext &&
        (entry = (*(unsigned char **)0x801D0698)[sourceArt * 2]) != 0xFF) {
        value = (float)entry / 16.0f;
    } else {
        value = (float)(*(unsigned char **)0x801D0698)[ownerContext * 2] / 16.0f;
    }
    return value;
}

float func_002016F4(int sourceArt, int ownerContext)
{
    float value;
    unsigned char entry;

    if (*(unsigned char *)(sourceArt * 0x48 + 0x80187C59) == ownerContext &&
        (entry = (*(unsigned char **)0x801D0698)[sourceArt * 2 + 1]) != 0xFF) {
        value = (float)entry / 16.0f;
    } else {
        value = (float)(*(unsigned char **)0x801D0698)[ownerContext * 2 + 1] / 16.0f;
    }
    return value;
}

unsigned char func_00201778(int rowIndex, int entryIndex)
{
    return (*(unsigned char **)0x801D0688)[rowIndex * 3 + entryIndex];
}

int func_00201798(int sourceArt, int ownerContext, int actionId, int rawMode)
{
    unsigned char *table = *(unsigned char **)0x801D0694;
    unsigned char *entry;
    unsigned short offset;
    unsigned char key;

    if (*(unsigned char *)(sourceArt * 0x48 + 0x80187C59) == ownerContext) {
        offset = ((unsigned short *)table)[sourceArt];
        entry = table + offset;
        if (offset == 0xFFFF) {
            entry = table + ((unsigned short *)table)[ownerContext];
        }
    } else {
        entry = table + ((unsigned short *)table)[ownerContext];
    }
    while ((key = *entry) != 0xFF) {
        if (key == actionId) {
            return entry[rawMode + 1];
        }
        entry += 4;
    }
    return 0x28;
}

unsigned char func_00201838(int sourceArt, int ownerContext)
{
    unsigned char *table;
    unsigned char entry;

    if (*(unsigned char *)(sourceArt * 0x48 + 0x80187C59) == ownerContext) {
        table = *(unsigned char **)0x801D068C;
        entry = table[sourceArt * 2];
        if (entry == 0xFF && table[ownerContext * 2] == entry) {
            return 0;
        }
    }
    return (*(unsigned char **)0x801D068C)[ownerContext * 2];
}

u8 func_002018A0(s32 primary_class_id, s32 secondary_class_id) {
    if (g_class_records[primary_class_id].related_class_id == secondary_class_id && D_801D068C[primary_class_id][1] == 0xFF &&
        D_801D068C[secondary_class_id][1] == 0xFF) {
        return 0;
    }
    return D_801D068C[secondary_class_id][1];
}

s16 func_00201908(s32 a, s32 b, s16 *out) {
    s16 pad[1];
    s16 *row;
    s16 v;
    row = (s16 *)((u8 *)D_801D069C + D_801D069C[a]);
    row += b * 11;
    v = row[0];
    if (v != -1) {
        if (out == ((void *)0)) {
            return v;
        }
        if (v == -2) {
            out[0] = row[1];
            out[1] = row[2];
            out[2] = row[3];
            out[6] = row[4];
            out[7] = row[5];
            out[8] = row[6];
            out[9] = row[7];
            out[10] = row[8];
            out[11] = row[9];
            out[5] = row[10];
        } else {
            out[0] = v;
            out[1] = row[1];
            out[2] = row[2];
            out[3] = row[3];
            out[4] = row[4];
            out[5] = row[5];
            out[7] = 1;
        }
    }
    return row[0];
}

s16 func_002019F4(s32 a, s32 b, s16 *out) {
    s16 *e = (s16 *)((u8 *)D_801D06A0 + D_801D06A0[a]);
    s16 kind;
    e += b * 13;
    kind = e[0];
    if (kind != -1) {
        if (out == ((void *)0)) {
            return kind;
        }
        if (kind == -2) {
            out[0] = e[1];
            out[1] = e[2];
            out[2] = e[3];
            out[9] = e[4];
            out[10] = e[5];
            out[11] = e[6];
            out[12] = e[7];
            out[13] = e[8];
            out[14] = e[9];
            out[15] = e[10];
            out[16] = e[11];
            out[17] = e[12];
        } else {
            out[0] = kind;
            out[1] = e[1];
            out[2] = e[2];
            out[4] = e[3];
            if ((u16)e[4] == 0x8000) {
                out[5] = 0;
            } else {
                out[5] = e[4];
            }
            out[6] = e[5];
            out[3] = e[6];
            out[7] = e[7];
            out[8] = e[8];
            out[11] = 1;
        }
    }
    return e[0];
}

int func_00201B18(unsigned int arg0) {
    if (!(arg0 < 0xA0U)) {
        return 0x64;
    }
    return D_801CEE14[arg0];
}

s32 func_00201B38(s32 i) {
    return D_801D06A4[i];
}

s32 func_00201B4C(s32 i) {
    return D_801D06A8[i].x;
}

int func_00201B6C(int arg0) {
    return (*(signed short *)((signed char *)(((arg0 * 6) + *(int *)0x801D06A8)) + (2)));
}

int func_00201B8C(int arg0) {
    return (*(signed short *)((signed char *)(((arg0 * 6) + *(int *)0x801D06A8)) + (4)));
}

void func_00201BAC(void)
{
    u8 *source;
    u8 *base;
    u32 offset;
    u8 *table0;
    u8 *table1;
    u8 *table2;
    u8 *table3;
    u8 *table4;
    u8 *table5;
    u8 *table6;
    u8 *table7;
    u8 *table8;
    u8 *table9;
    u8 *table10;
    u8 *table11;
    u8 *table12;
    u8 *table13;
    u8 *table14;

    source = resource_alloc_tree_scan(resource_read_header_size(0x315736));
    resource_dma_read(source, 0x315736);
    D_801D06AC = resource_alloc(((u16 *)source)[15]);
    memcpy(source, D_801D06AC, ((u16 *)source)[15]);
    base = D_801D06AC;
    offset = ((u16 *)base)[0];
    table0 = base + offset;
    offset = ((u16 *)base)[1];
    table1 = base + offset;
    offset = ((u16 *)base)[2];
    table2 = base + offset;
    offset = ((u16 *)base)[3];
    table3 = base + offset;
    offset = ((u16 *)base)[4];
    table4 = base + offset;
    offset = ((u16 *)base)[5];
    table5 = base + offset;
    offset = ((u16 *)base)[6];
    table6 = base + offset;
    offset = ((u16 *)base)[7];
    table7 = base + offset;
    offset = ((u16 *)base)[8];
    table8 = base + offset;
    offset = ((u16 *)base)[9];
    table9 = base + offset;
    offset = ((u16 *)base)[10];
    table10 = base + offset;
    offset = ((u16 *)base)[11];
    table11 = base + offset;
    offset = ((u16 *)base)[12];
    table12 = base + offset;
    offset = ((u16 *)base)[13];
    table13 = base + offset;
    offset = ((u16 *)base)[14];
    table14 = base + offset;
    D_801D0690 = table0;
    D_801D0698 = table1;
    D_801D0680 = table2;
    D_801D0684 = table3;
    D_801D0688 = table4;
    D_801D0738 = table5;
    D_801D06F4 = table6;
    D_801D0694 = table7;
    D_801D068C = (u8 (*)[2])table8;
    D_801D069C = (s16 *)table9;
    D_801D06A0 = (s16 *)table10;
    D_801D06A4 = table11;
    D_801D06A8 = (PosePoint *)table12;
    D_801D073C = table13;
    D_801D0830 = table14;
    resource_free(source);
}

void func_00201D24(void)
{
    resource_free(D_801D06AC);
    D_801D06AC = 0;
}
