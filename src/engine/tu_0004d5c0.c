#include "common/types.h"
#include "game/battle_clash.h"
#include "game/boot_mode_message_fields.h"
#include "game/descriptor_15_frame.h"

typedef struct {
    void *p0;
    void *p1;
    u8 (*mtx)[0x40];
    void *p3;
    u8 (*vtx)[0x10];
} FbSet241;

extern u8 D_8018FAE4[];
extern u16 g_state_slot_status;
extern u8 D_8018FAF8[];
extern u8 D_8018FB0C[];
extern u16 D_80197B60;
extern u8 D_8018FB20[];
extern u16 D_8018F1A2;
extern s32 D_8018FB34;
extern u8 D_8018FB38[];
extern s32 D_8018FB4C;
extern u8 D_8018FB50[];
extern u8 D_8018FB64[];
extern u8 D_8018FB78[];
extern u8 D_8018FB8C[];
extern u8 D_8018FBA0[];

/* Preserve separate linker boundaries even where their addresses coincide. */
extern u8 cold_23a3a0_icache_text_start[];
extern u8 cold_23a3a0_icache_data_start[];
extern u8 cold_23a3a0_dcache_bss_start[];
extern u8 cold_23a3a0_bss_start[];
extern u8 cold_23a3a0_bss_end[];
extern u8 cold_23a3a0_rom_start[];
extern u8 cold_23a3a0_rom_end[];
extern u8 cold_23a3a0_dcache_data_start[];
extern u8 cold_23a3a0_dma_text_start[];
extern u8 cold_213b10_icache_text_start[];
extern u8 cold_213b10_icache_data_start[];
extern u8 cold_213b10_dcache_bss_start[];
extern u8 cold_213b10_bss_start[];
extern u8 cold_213b10_bss_end[];
extern u8 cold_213b10_rom_start[];
extern u8 cold_213b10_rom_end[];
extern u8 cold_213b10_dcache_data_start[];
extern u8 cold_213b10_dma_text_start[];
extern u8 cold_22a280_icache_text_start[];
extern u8 cold_22a280_icache_data_start[];
extern u8 cold_22a280_dcache_bss_start[];
extern u8 cold_22a280_bss_start[];
extern u8 cold_22a280_bss_end[];
extern u8 cold_22a280_rom_start[];
extern u8 cold_22a280_rom_end[];
extern u8 cold_22a280_dcache_data_start[];
extern u8 cold_22a280_dma_text_start[];
extern u8 cold_23b220_icache_text_start[];
extern u8 cold_23b220_icache_data_start[];
extern u8 cold_23b220_dcache_data_start[];
extern u8 cold_23b220_dcache_bss_start[];
extern u8 cold_23b220_rom_start[];
extern u8 cold_23b220_rom_end[];
extern u8 cold_23b220_dma_text_start[];
extern u8 cold_23b220_bss_start[];
extern u8 cold_23b220_bss_end[];

void D_80198080(s32 arg);
void os_inval_icache(void *, s32);
void os_inval_dcache(void *, s32);
void func_0002de50(u32 rom_address, u8 *destination, u32 bytes);
void func_80093380(void *destination, u32 bytes);
void func_801D0A8C(void);
void func_801D14E8(void);
void func_801D0840(void);
void func_801AFC0C(s32);
void func_8007337C(void);
void func_0000377C(void);
s32 D_801C8864(void);
void func_00042714(void);
void D_801C889C(s32 arg);
void D_801B00B0(void);
void func_00049510(void);
void D_8019B2E0(void);
void func_00048294(void);
void func_000466f4(void);
s32 func_0004813c(s32 arg);
s32 D_8019BCEC(void);
void func_00048268(void);
void D_8019D548(void);
void D_8019B6D8(void);
void func_801E6FB0(void);
void func_801EE3C8(s32);
s32 D_801EE5E0(void);
void D_801EE718(FbSet241 *frame);
void D_801EE480(void);
s32 func_00046694(s32 arg);
void D_801A1A0C(void);
s32 D_801A1B54(void);
void D_801A1FAC(s32 arg);
void D_801A1AD4(void);
void D_801A39F0(void);
s32 D_801A3C80(void);
void D_801A40CC(void);
void D_801A3B98(void);
void D_801A576C(void);
s32 D_801A5914(void);
void D_801A5A34(void);
void D_801A590C(void);
void D_801AC924(void);
s16 D_801ACC04(void);
void D_801ACDE0(Descriptor15Frame *frame);
void D_801ACB04(void);
void D_801A9288(void);
void D_801A9C48(Descriptor15Frame *frame);

void *func_0004d5c0(void) {
    return D_8018FAE4;
}

void func_0004d5cc(void) {
    D_80198080(-1);
    g_state_slot_status = 0x800E;
}

void *func_0004d5f4(void) {
    return D_8018FAF8;
}

void func_0004d600(void) {
    D_80198080(0x29);
    g_state_slot_status = 0x8014;
}

void *func_0004d628(void) {
    return D_8018FB0C;
}

void func_0004d634(void)
{
    if ((g_battle_clash_descriptor.flags & 8) || D_80197B60 != 0) {
        os_inval_icache(cold_23a3a0_icache_text_start, cold_23a3a0_icache_data_start - cold_23a3a0_icache_text_start);
        os_inval_dcache(cold_23a3a0_dcache_data_start, cold_23a3a0_dcache_bss_start - cold_23a3a0_dcache_data_start);
        func_0002de50((u32)cold_23a3a0_rom_start, cold_23a3a0_dma_text_start,
            (u32)cold_23a3a0_rom_end - (u32)cold_23a3a0_rom_start);
        if (&cold_23a3a0_bss_start[0] != &cold_23a3a0_bss_end[0]) {
            func_80093380(cold_23a3a0_bss_start, cold_23a3a0_bss_end - cold_23a3a0_bss_start);
        }
        func_801D0A8C();
    } else if (g_battle_clash_descriptor.flags & 0x40) {
        os_inval_icache(cold_23a3a0_icache_text_start, cold_23a3a0_icache_data_start - cold_23a3a0_icache_text_start);
        os_inval_dcache(cold_23a3a0_dcache_data_start, cold_23a3a0_dcache_bss_start - cold_23a3a0_dcache_data_start);
        func_0002de50((u32)cold_23a3a0_rom_start, cold_23a3a0_dma_text_start,
            (u32)cold_23a3a0_rom_end - (u32)cold_23a3a0_rom_start);
        if (&cold_23a3a0_bss_start[0] != &cold_23a3a0_bss_end[0]) {
            func_80093380(cold_23a3a0_bss_start, cold_23a3a0_bss_end - cold_23a3a0_bss_start);
        }
        func_801D14E8();
    }
    os_inval_icache(cold_213b10_icache_text_start, cold_213b10_icache_data_start - cold_213b10_icache_text_start);
    os_inval_dcache(cold_213b10_dcache_data_start, cold_213b10_dcache_bss_start - cold_213b10_dcache_data_start);
    func_0002de50((u32)cold_213b10_rom_start, cold_213b10_dma_text_start,
        (u32)cold_213b10_rom_end - (u32)cold_213b10_rom_start);
    if (&cold_213b10_bss_start[0] != &cold_213b10_bss_end[0]) {
        func_80093380(cold_213b10_bss_start, cold_213b10_bss_end - cold_213b10_bss_start);
    }
    os_inval_icache(cold_22a280_icache_text_start, cold_22a280_icache_data_start - cold_22a280_icache_text_start);
    os_inval_dcache(cold_22a280_dcache_data_start, cold_22a280_dcache_bss_start - cold_22a280_dcache_data_start);
    func_0002de50((u32)cold_22a280_rom_start, cold_22a280_dma_text_start,
        (u32)cold_22a280_rom_end - (u32)cold_22a280_rom_start);
    if (&cold_22a280_bss_start[0] != &cold_22a280_bss_end[0]) {
        func_80093380(cold_22a280_bss_start, cold_22a280_bss_end - cold_22a280_bss_start);
    }
    func_801D0840();
    func_801AFC0C(0);
    func_80073164(0, 16, 16, 0x200, 16, 0x800, 0x1900);
    func_8007337C();
}

void func_0004d88c(void) {
    func_0000377C();
    D_801C8864();
}

void func_0004d8b0(s32 arg) {
    func_00042714();
    D_801C889C(arg);
}

void func_0004d8dc(void) {
    D_801B00B0();
}

void *func_0004d8f8(void) {
    func_00049510();
    return D_8018FB20;
}

void func_0004d91c(void) {
    D_8019B2E0();
}

void func_0004d938(void) {
    switch (D_8019BCEC()) {
        case 1:
            func_00048268();
            func_00048294();
            func_0004813c(1);
            func_000466f4();
            g_state_slot_status = D_8018F1A2;
            break;
        case 2:
            g_state_slot_status = 0x8012;
            break;
        case 3:
            g_state_slot_status = 0x17;
            break;
        case 4:
            switch (D_8018FB34) {
                case 0:
                    g_state_slot_status = 0xB;
                    break;
                case 1:
                    g_state_slot_status = 0xC;
                    break;
            }
            D_8018FB34 = (D_8018FB34 + 1) % 2;
            break;
    }
}

void func_0004da40(void) {
    D_8019D548();
}

void func_0004da5c(void) {
    D_8019B6D8();
}

void *func_0004da78(void) {
    return D_8018FB38;
}

void func_0004da84(void)
{
    os_inval_icache(cold_213b10_icache_text_start, cold_213b10_icache_data_start - cold_213b10_icache_text_start);
    os_inval_dcache(cold_213b10_dcache_data_start, cold_213b10_dcache_bss_start - cold_213b10_dcache_data_start);
    func_0002de50((u32)cold_213b10_rom_start, cold_213b10_dma_text_start,
        (u32)cold_213b10_rom_end - (u32)cold_213b10_rom_start);
    if (&cold_213b10_bss_start[0] != &cold_213b10_bss_end[0]) {
        func_80093380(cold_213b10_bss_start, cold_213b10_bss_end - cold_213b10_bss_start);
    }
    os_inval_icache(cold_23b220_icache_text_start, cold_23b220_icache_data_start - cold_23b220_icache_text_start);
    os_inval_dcache(cold_23b220_dcache_data_start, cold_23b220_dcache_bss_start - cold_23b220_dcache_data_start);
    func_0002de50((u32)cold_23b220_rom_start, cold_23b220_dma_text_start,
        (u32)cold_23b220_rom_end - (u32)cold_23b220_rom_start);
    if (&cold_23b220_bss_start[0] != &cold_23b220_bss_end[0]) {
        func_80093380(cold_23b220_bss_start, cold_23b220_bss_end - cold_23b220_bss_start);
    }
    func_801E6FB0();
    func_801EE3C8(D_8018FB4C);
    func_80073164(0, 1, 1, 0x80, 1, 0x240, 0x2000);
    func_8007337C();
}

void func_0004dbc0(void) {
    s32 v;
    func_0000377C();
    v = D_801EE5E0();
    if (v < 3) {
        if (v > 0) {
            g_state_slot_status = 0xFFFE;
        }
    }
}

void func_0004dc04(FbSet241 *frame) {
    D_801EE718(frame);
}

void func_0004dc20(void) {
    D_801EE480();
    D_8018FB4C = (D_8018FB4C + 1) % 3;
}

void *func_0004dc74(void) {
    return D_8018FB50;
}

void func_0004dc80(void) {
    if (!func_00046694(1)) {
        D_801A1A0C();
    }
}

void func_0004dcac(void) {
    if (func_00046694(1) || D_801A1B54()) {
        g_state_slot_status = 0x800A;
    }
}

void func_0004dce8(s32 arg) {
    if (!func_00046694(1)) {
        D_801A1FAC(arg);
    }
}

void func_0004dd20(void) {
    if (!func_00046694(1)) {
        D_801A1AD4();
    }
}

void *func_0004dd4c(void) {
    return D_8018FB64;
}

void func_0004dd58(void) {
    D_801A39F0();
}

void func_0004dd74(void) {
    if (D_801A3C80()) {
        g_state_slot_status = 0x8004;
    }
}

void func_0004dda0(void) {
    D_801A40CC();
}

void func_0004ddbc(void) {
    D_801A3B98();
}

void *func_0004ddd8(void) {
    return D_8018FB78;
}

void func_0004dde4(void) {
    D_801A576C();
}

void func_0004de00(void) {
    D_801A5914();
}

void func_0004de1c(void) {
    D_801A5A34();
}

void func_0004de38(void) {
    D_801A590C();
}

void *func_0004de54(void) {
    return D_8018FB8C;
}

void func_0004de60(void) {
    D_801AC924();
}

void func_0004de7c(void) {
    if (D_801ACC04() == -1) {
        g_state_slot_status = 0xFFFE;
    }
}

void func_0004deb4(Descriptor15Frame *frame) {
    D_801ACDE0(frame);
}

void func_0004ded0(void) {
    D_801ACB04();
    func_00048294();
    func_0004813c(1);
    func_000466f4();
    g_state_slot_status = D_8018F1A2;
}

void func_0004df14(void) {
    D_801A9288();
    func_0000377C();
}

void func_0004df38(Descriptor15Frame *frame) {
    D_801A9C48(frame);
}

void *func_0004df54(void) {
    return D_8018FBA0;
}
