#include "game/army_records.h"
#include "game/character_record.h"
#include "game/stage_map_command_data.h"

/* Fixed addresses keep these table accesses free of symbol relocations. */
#define RECORDS_80193BC0 ((CharacterRecord56 *)0x80193BC0)
#define RECORDS_80195560 ((CharacterRecord *)0x80195560)
#define SQUADS_801971F0  ((SquadRecord *)0x801971F0)
#define LOCATIONS_801951B0 ((MapLocation *)0x801951B0)

s32 event_flag_test(s16 flag);
s32 func_00048abc(s32 a);
int func_0005c110(int index);
void event_flag_set(s32 flag, s32 value);
void func_00048a10(u8 a, u8 b);
void func_00048a68(u8 a, u8 b);

u8 func_00046090(s32 squad, s32 slot)
{
    return g_squad_records[squad].members[slot];
}

unsigned short func_000460b8(int index)
{
    return RECORDS_80193BC0[index].record.hp;
}

unsigned char func_000460d4(int index)
{
    return RECORDS_80193BC0[index].record.primary_class_id;
}

unsigned char func_000460f0(int index)
{
    return RECORDS_80193BC0[index].record.secondary_class_id;
}

unsigned char func_0004610c(int index)
{
    return RECORDS_80193BC0[index].record.status_flags;
}

unsigned char func_00046128(int index)
{
    return RECORDS_80193BC0[index].record.gender;
}

unsigned short func_00046144(int index)
{
    return RECORDS_80195560[index].hp;
}

unsigned char func_00046168(int index)
{
    return RECORDS_80195560[index].primary_class_id;
}

unsigned char func_0004618c(int index)
{
    return RECORDS_80195560[index].secondary_class_id;
}

unsigned char func_000461b0(int index)
{
    return RECORDS_80195560[index].status_flags;
}

unsigned char func_000461d4(int index)
{
    return RECORDS_80195560[index].gender;
}

s32 func_000461f8(s32 flag)
{
    return event_flag_test(flag);
}

unsigned char func_00046218(int squad)
{
    return SQUADS_801971F0[squad].flags;
}

unsigned short func_00046238(int index)
{
    return ((u16 *)0x80190EBC)[index];
}

unsigned char func_0004624c(int index)
{
    return ((u8 *)0x80191010)[index];
}

unsigned short func_0004625c(int index)
{
    return ((u16 *)0x8019532C)[index];
}

unsigned char func_00046270(int index)
{
    return ((u8 *)0x80195480)[index];
}

unsigned char func_00046280(int index)
{
    return ((u8 *)0x8019EE40)[index];
}

int func_00046290(int index)
{
    return LOCATIONS_801951B0[index].flags & 2;
}

int func_000462b0(int index)
{
    return LOCATIONS_801951B0[index].flags & 4;
}

int func_000462d0(int index)
{
    return (LOCATIONS_801951B0[index].flags & 6) == 0;
}

u8 func_000462f4(s32 value)
{
    return (u8)func_00048abc((u8)value);
}

unsigned char func_00046314(int index)
{
    return ((u8 *)0x8019367C)[index];
}

unsigned char func_00046324(int index)
{
    return ((u8 *)0x80193681)[index];
}

int func_00046334(void)
{
    return 0;
}

int func_0004633c(int index, int unused)
{
    return func_0005c110(index);
}

unsigned char func_00046358(int index)
{
    return RECORDS_80193BC0[index].record.alignment;
}

void func_00046374(s32 squad, s32 slot, u8 value)
{
    g_squad_records[squad].members[slot] = value;
}

void func_0004639c(s32 flag, s32 unused, s32 value)
{
    event_flag_set(flag, value);
}

void func_000463b8(int squad, int unused, signed char value)
{
    SQUADS_801971F0[squad].flags = (u8)value;
}

void func_000463d8(int unused0, int unused1, int index)
{
    LOCATIONS_801951B0[index].flags |= 2;
}

void func_00046404(int unused0, int unused1, int index)
{
    LOCATIONS_801951B0[index].flags |= 4;
}

void func_00046430(int unused0, int unused1, int index)
{
    LOCATIONS_801951B0[index].flags &= 0xFFF9;
}

void func_0004645c(s32 a, s32 unused, s32 b)
{
    func_00048a10(a, b);
}

void func_0004647c(s32 a, s32 unused, s32 b)
{
    func_00048a68(a, b);
}

void func_0004649c(int index, int unused, signed char value)
{
    ((s8 *)0x8019367C)[index] = value;
}

void func_000464ac(int index, int unused, signed char value)
{
    ((s8 *)0x80193681)[index] = value;
}

void func_000464bc(int index, int unused, signed short value)
{
    ((s16 *)0x80196F60)[index] = value;
}
