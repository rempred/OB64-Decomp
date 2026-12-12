#include "game/army_records.h"

s32 event_flag_test(s16 flag);
s32 func_00048abc(s32 a);
int func_0005c110(int index);
void event_flag_set(s32 flag, s32 value);
void func_00048a10(u8 a, u8 b);
void func_00048a68(u8 a, u8 b);

u8 func_00046090(s32 squad, s32 i)
{
    return g_squad_records[squad].members[i];
}

unsigned short func_000460b8(int arg0)
{
    return (*(unsigned short *)((signed char *)(((arg0 * 0x38) + 0x80190000)) + (0x3BD8)));
}

unsigned char func_000460d4(int arg0)
{
    return (*(unsigned char *)((signed char *)(((arg0 * 0x38) + 0x80190000)) + (0x3BD1)));
}

unsigned char func_000460f0(int arg0)
{
    return (*(unsigned char *)((signed char *)(((arg0 * 0x38) + 0x80190000)) + (0x3BD2)));
}

unsigned char func_0004610c(int arg0)
{
    return (*(unsigned char *)((signed char *)(((arg0 * 0x38) + 0x80190000)) + (0x3BF3)));
}

unsigned char func_00046128(int arg0)
{
    return (*(unsigned char *)((signed char *)(((arg0 * 0x38) + 0x80190000)) + (0x3BD4)));
}

unsigned short func_00046144(int arg0)
{
    return (*(unsigned short *)((signed char *)(((arg0 * 0x34) + 0x80190000)) + (0x5578)));
}

unsigned char func_00046168(int arg0)
{
    return (*(unsigned char *)((signed char *)(((arg0 * 0x34) + 0x80190000)) + (0x5571)));
}

unsigned char func_0004618c(int arg0)
{
    return (*(unsigned char *)((signed char *)(((arg0 * 0x34) + 0x80190000)) + (0x5572)));
}

unsigned char func_000461b0(int arg0)
{
    return (*(unsigned char *)((signed char *)(((arg0 * 0x34) + 0x80190000)) + (0x5593)));
}

unsigned char func_000461d4(int arg0)
{
    return (*(unsigned char *)((signed char *)(((arg0 * 0x34) + 0x80190000)) + (0x5574)));
}

s32 func_000461f8(s32 flag)
{
    return event_flag_test(flag);
}

unsigned char func_00046218(int arg0)
{
    return (*(unsigned char *)((signed char *)(((arg0 * 0x19) + 0x80190000)) + (0x71F1)));
}

unsigned short func_00046238(int arg0)
{
    return (*(unsigned short *)((signed char *)(((arg0 * 2) + 0x80190000)) + (0xEBC)));
}

unsigned char func_0004624c(int index)
{
    return *(unsigned char *)((signed char *)(index + 0x80190000) + 0x1010);
}

unsigned short func_0004625c(int arg0)
{
    return (*(unsigned short *)((signed char *)(((arg0 * 2) + 0x80190000)) + (0x532C)));
}

unsigned char func_00046270(int index)
{
    return *(unsigned char *)((signed char *)(index + 0x80190000) + 0x5480);
}

unsigned char func_00046280(int index)
{
    return *(unsigned char *)((signed char *)(index + 0x801A0000) - 0x11C0);
}

int func_00046290(int arg0)
{
    return (*(unsigned short *)((signed char *)(((arg0 * 0x24) + 0x80190000)) + (0x51CC))) & 2;
}

int func_000462b0(int arg0)
{
    return (*(unsigned short *)((signed char *)(((arg0 * 0x24) + 0x80190000)) + (0x51CC))) & 4;
}

int func_000462d0(int arg0)
{
    return ((*(unsigned short *)((signed char *)(((arg0 * 0x24) + 0x80190000)) + (0x51CC))) & 6) == 0;
}

u8 func_000462f4(s32 a)
{
    return (u8)func_00048abc((u8)a);
}

unsigned char func_00046314(int index)
{
    return *(unsigned char *)((signed char *)(index + 0x80190000) + 0x367C);
}

unsigned char func_00046324(int index)
{
    return *(unsigned char *)((signed char *)(index + 0x80190000) + 0x3681);
}

int func_00046334(void)
{
    return 0;
}

int func_0004633c(int index, int unused)
{
    return func_0005c110(index);
}

unsigned char func_00046358(int arg0)
{
    return (*(unsigned char *)((signed char *)(((arg0 * 0x38) + 0x80190000)) + (0x3BDB)));
}

void func_00046374(s32 squad, s32 i, u8 value)
{
    g_squad_records[squad].members[i] = value;
}

void func_0004639c(s32 flag, s32 unused, s32 value)
{
    event_flag_set(flag, value);
}

void func_000463b8(int arg0, int unused_arg1, signed char arg2)
{
    (*(signed char *)((signed char *)(((arg0 * 0x19) + 0x80190000)) + (0x71F1))) = arg2;
}

void func_000463d8(int unused0, int unused1, int index)
{
    int offset = index * 0x24;

    *(unsigned short *)((unsigned char *)0x801951CC + offset) =
        *(unsigned short *)((unsigned char *)0x801951CC + offset) | 2;
}

void func_00046404(int unused0, int unused1, int index)
{
    int offset = index * 0x24;

    *(unsigned short *)((unsigned char *)0x801951CC + offset) =
        *(unsigned short *)((unsigned char *)0x801951CC + offset) | 4;
}

void func_00046430(int unused0, int unused1, int index)
{
    int offset = index * 0x24;

    *(unsigned short *)((unsigned char *)0x801951CC + offset) =
        *(unsigned short *)((unsigned char *)0x801951CC + offset) & 0xFFF9;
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
    *(signed char *)((signed char *)(index + 0x80190000) + 0x367C) = value;
}

void func_000464ac(int index, int unused, signed char value)
{
    *(signed char *)((signed char *)(index + 0x80190000) + 0x3681) = value;
}

void func_000464bc(int arg0, int unused_arg1, signed short arg2)
{
    (*(signed short *)((signed char *)(((arg0 * 2) + 0x80190000)) + (0x6F60))) = arg2;
}
