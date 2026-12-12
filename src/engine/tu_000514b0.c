#include "common/types.h"
#include "game/boot_mode_message_fields.h"
#include "game/cold_boot_071280.h"
#include "game/cold_boot_loader_79730.h"

typedef union {
    u8 *buffer;
    s32 value;
} LoaderArgument;

extern u8 D_8018FD50[];
extern u8 D_801936E0;
extern u8 D_8018FD64[];
extern u8 D_8018FD78[];
extern u8 D_8018FD8C[];

s32 D_801977C8;

extern u16 D_800C4C26;
extern u16 D_8018F1A2;
extern u8 D_801939D1;
extern u8 D_8018FDA0[];
extern u16 g_state_slot_status;

/* Preserve separate linker boundaries even where their addresses coincide. */
extern u8 cold_079730_icache_text_start[];
extern u8 cold_079730_icache_data_start[];
extern u8 cold_079730_dcache_data_start[];
extern u8 cold_079730_dcache_bss_start[];
extern u8 cold_079730_rom_start[];
extern u8 cold_079730_rom_end[];
extern u8 cold_079730_dma_text_start[];
extern u8 cold_079730_bss_start[];
extern u8 cold_079730_bss_end[];
extern u8 cold_087200_icache_text_start[];
extern u8 cold_087200_icache_data_start[];
extern u8 cold_087200_dcache_data_start[];
extern u8 cold_087200_dcache_bss_start[];
extern u8 cold_087200_rom_start[];
extern u8 cold_087200_rom_end[];
extern u8 cold_087200_dma_text_start[];
extern u8 cold_087200_bss_start[];
extern u8 cold_087200_bss_end[];
extern u8 cold_071280_icache_text_start[];
extern u8 cold_071280_icache_data_start[];
extern u8 cold_071280_dcache_data_start[];
extern u8 cold_071280_dcache_bss_start[];
extern u8 cold_071280_rom_start[];
extern u8 cold_071280_rom_end[];
extern u8 cold_071280_dma_text_start[];
extern u8 cold_071280_bss_start[];
extern u8 cold_071280_bss_end[];

void os_inval_icache(void *, s32);
void os_inval_dcache(void *, s32);
void func_0002de50(u32 rom_address, u8 *destination, u32 bytes);
void func_80093380(void *destination, u32 bytes);
void army_org_init_menu(void);
s32 army_org_update_menu(void);
void story_event_reload_programs(void);
int story_event_resume_dispatch(void);
void story_event_free_programs(void);
void func_00042714(void);
void D_801B7FA0(u8 *p);
void D_8019B040(s32 a);
s32 func_0007413c(void);
void D_8019C488(s32 a);

void *func_000514b0(void)
{
    return D_8018FD50;
}

void *func_000514bc(void)
{
    u8 *p = D_8018FD64;
    if (D_801936E0) {
        p = D_8018FD78;
    }
    return p;
}

void *func_000514e0(void)
{
    return D_8018FD8C;
}

void func_000514ec(void)
{
    os_inval_icache(cold_079730_icache_text_start,
        (u32)cold_079730_icache_data_start - (u32)cold_079730_icache_text_start);
    os_inval_dcache(cold_079730_dcache_data_start,
        (u32)cold_079730_dcache_bss_start - (u32)cold_079730_dcache_data_start);
    func_0002de50((u32)cold_079730_rom_start, cold_079730_dma_text_start,
        (u32)cold_079730_rom_end - (u32)cold_079730_rom_start);
    if (&cold_079730_bss_start[0] != &cold_079730_bss_end[0]) {
        func_80093380(cold_079730_bss_start,
            (u32)cold_079730_bss_end - (u32)cold_079730_bss_start);
    }
    func_80073164(0, 8, 2, 0x40, 0x40, 0x100, 0x1800);
    func_00079730();
    D_801977C8 = 1;
}

void func_000515b0(void)
{
    os_inval_icache(cold_087200_icache_text_start,
        (u32)cold_087200_icache_data_start - (u32)cold_087200_icache_text_start);
    os_inval_dcache(cold_087200_dcache_data_start,
        (u32)cold_087200_dcache_bss_start - (u32)cold_087200_dcache_data_start);
    func_0002de50((u32)cold_087200_rom_start, cold_087200_dma_text_start,
        (u32)cold_087200_rom_end - (u32)cold_087200_rom_start);
    if (&cold_087200_bss_start[0] != &cold_087200_bss_end[0]) {
        func_80093380(cold_087200_bss_start,
            (u32)cold_087200_bss_end - (u32)cold_087200_bss_start);
    }
    func_80073164(0, 1, 1, 0x40, 1, 0x600, 0x2200);
    army_org_init_menu();
    D_801977C8 = 2;
}

void func_00051674(void)
{
    os_inval_icache(cold_071280_icache_text_start,
        (u32)cold_071280_icache_data_start - (u32)cold_071280_icache_text_start);
    os_inval_dcache(cold_071280_dcache_data_start,
        (u32)cold_071280_dcache_bss_start - (u32)cold_071280_dcache_data_start);
    func_0002de50((u32)cold_071280_rom_start, cold_071280_dma_text_start,
        (u32)cold_071280_rom_end - (u32)cold_071280_rom_start);
    if (&cold_071280_bss_start[0] != &cold_071280_bss_end[0]) {
        func_80093380(cold_071280_bss_start,
            (u32)cold_071280_bss_end - (u32)cold_071280_bss_start);
    }
    func_80073164(0, 8, 2, 0x40, 0x40, 0x100, 0x3000);
    func_00071344();
    D_801977C8 = 3;
}

void func_00051738(void)
{
    s32 result;
    switch (D_801977C8) {
    case 0: break;
    case 1:
        switch (func_00079e7c()) {
        case 1: D_800C4C26 = 0xfffe; break;
        case 2: D_800C4C26 = 6; break;
        case 3: D_800C4C26 = 8; break;
        case 9:
        case 10:
        case 11: D_800C4C26 = 2; break;
        case 12: D_800C4C26 = 1; break;
        }
        break;
    case 2:
        result = army_org_update_menu();
        switch (result) {
        case 1: D_800C4C26 = 0xfffe; break;
        case 3:
            story_event_reload_programs();
            story_event_resume_dispatch();
            story_event_free_programs();
            D_800C4C26 = D_8018F1A2;
            break;
        case 2: D_800C4C26 = 7; break;
        }
        break;
    case 3:
        result = func_00071e00();
        switch (result) {
        case 1:
            if (D_801939D1 == 3) {
                D_800C4C26 = 0xfffe;
            } else {
                story_event_reload_programs();
                story_event_resume_dispatch();
                story_event_free_programs();
                D_800C4C26 = D_8018F1A2;
            }
            break;
        case 2: D_800C4C26 = 0x8010; break;
        }
        break;
    }
}

void func_000518a8(u8 *data)
{
    LoaderArgument *argument = (LoaderArgument *)(data + 0x10);

    func_00042714();
    switch (D_801977C8) {
    case 0:
        break;
    case 1:
        D_801A101C();
        break;
    case 2:
        D_801B7FA0(argument->buffer + 0x200);
        break;
    case 3:
        D_8019B040(argument->value);
        break;
    }
}

void func_0005192c(void)
{
}

void *func_00051934(void)
{
    return D_8018FDA0;
}

void func_00051940(void)
{
    os_inval_icache(cold_071280_icache_text_start,
        (u32)cold_071280_icache_data_start - (u32)cold_071280_icache_text_start);
    os_inval_dcache(cold_071280_dcache_data_start,
        (u32)cold_071280_dcache_bss_start - (u32)cold_071280_dcache_data_start);
    func_0002de50((u32)cold_071280_rom_start, cold_071280_dma_text_start,
        (u32)cold_071280_rom_end - (u32)cold_071280_rom_start);
    if (&cold_071280_bss_start[0] != &cold_071280_bss_end[0]) {
        func_80093380(cold_071280_bss_start,
            (u32)cold_071280_bss_end - (u32)cold_071280_bss_start);
    }
    func_80073164(0, 8, 2, 0x40, 0x40, 0x100, 0x3000);
    if (func_0007413c()) {
        D_800C4C26 = 9;
    }
}

void func_00051a08(void)
{
    if (D_8019C67C()) {
        g_state_slot_status = 9;
    }
}

void func_00051a34(u8 *data)
{
    LoaderArgument *argument = (LoaderArgument *)(data + 0x10);
    D_8019C488(argument->value);
}
