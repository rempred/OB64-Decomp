#include "game/resource_arena.h"
#include "game/launch_config.h"
#include "game/battle_clash.h"
#include "game/boot_mode_message_fields.h"
#include "game/ovl14_scene.h"
#include "common/types.h"
#include "game/cutscene_audio_envelope.h"
#include "game/cutscene_panels.h"

extern u8 D_8018FC1C[];
extern void *g_cutscene_fade_state;
extern u8 D_8018FC30[];
extern u8 D_80243DB0[];
extern u8 D_8018FC44[];
extern struct { u8 pad[4]; u16 state; } *D_800C4BBC;
extern u16 D_80197B60;
/* These are separate linker boundaries even where their addresses coincide.
 * The original loader subtracts boundaries and conditionally clears each BSS. */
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
extern u16 D_800E9C0C;
extern u16 D_80190F30;
extern u16 D_8018F1A0;
extern u8 D_8022A999;
extern u8 D_8018FC19;
extern u8 D_8022A980;
extern Func0004ED60Launch D_80190C80;
extern u8 *D_80197AF0;
extern unsigned char D_8018FC18;
extern unsigned short D_800C4C26;
extern u16 D_800E8100;
extern u16 D_800E79B0;
extern u8 D_8022A998;
extern s32 D_8018F1A4;
extern u16 D_800E9C0A[];
extern u16 g_state_slot_status;
extern u16 D_8018F1A2;
extern u16 *D_8018FC08[2];
extern void *D_8018FC00[2];
extern u16 *volatile D_8018FC04;
extern u16 *D_8018FC0C;

void func_00001314(void);
void D_8009DAEC(void);
extern void os_inval_icache(void *, s32);
extern void os_inval_dcache(void *, s32);
extern void func_0002de50(u32 rom_address, u8 *destination, u32 bytes);
extern void func_80093380(void *, s32);
extern void func_801D0A8C(void);
extern void func_801D14E8(void);
extern void func_801D0840(void);
extern void func_801AFC0C(s32);
extern void *resource_alloc(u32);
extern void func_0020BCE0(void);
void D_8022681C(s32 a, s32 b);
void func_80198D08(void);
extern s32 event_flag_test(s16 flag);
extern s32 func_00283DF0(void);
extern void func_00286524(void);
extern void event_flag_set(s32 flag, s32 value);
extern s32 func_00046694(s32 mask);
extern u8 func_002836BC(void);
extern void func_8007337C(void);
extern s32 func_0020BCF4(void);
extern void func_00208EB0(void);
extern void func_00208D80(void);
void D_801C889C(s32 arg);
u8 D_802276EC(s32 arg);
void D_80227348(void);
void *func_000016C4(void *p);
void D_801B00B0();
void D_801C58F0(void);
void func_00019e10(void);
void D_8022F264(void);
void func_00048294(void);
int func_00048024(void);
void func_000466f4(void);
void boot_resource_global_handle_release(void);
void func_0004f1bc(void);
void func_00051e10(void);
void func_00003798(void);
void func_0004ef60(void);
void boot_resource_global_handle_slot_record_prepare(void);
void func_00051cc0(void);
void func_0025FBE0(void);
void func_0025FC48(void);
u32 resource_read_header_size(u32 resource);
void *resource_dma_read(void *destination, u32 resource);
void *resource_free(void *pointer);
u32 func_8007A7E0(const u8 *source);
u32 boot_lzss_decompress(u8 *destination, const u8 *source);

void func_0004eb90(void);
static void func_0004ebcc(s32 flags);
static void func_0004ec3c(void);
void func_0004ed30(void);

void *func_0004e360(void) {
    return D_8018FC1C;
}

void *func_0004e36c(void) {
    g_cutscene_fade_state = ((void *)0);
    func_0004ebcc(1);
    func_00001314();
    resource_arena_init(D_80243DB0, 0x80400000U - (u32)D_80243DB0);
    D_8009DAEC();
    return D_8018FC30;
}

void *func_0004e3bc(void) {
    g_cutscene_fade_state = ((void *)0);
    func_0004ebcc(1);
    func_00001314();
    resource_arena_init(D_80243DB0, 0x80400000U - (u32)D_80243DB0);
    D_8009DAEC();
    return D_8018FC44;
}

void func_0004e40c(void) {
    if (D_800C4BBC != ((void *)0) && D_800C4BBC->state == 13) {
        D_800C4BBC->state = 2;
    }
}

void func_0004e434(void) {
    *(unsigned short *)0x800E9C0C = *(unsigned short *)0x80190F30;
}

void func_0004e448(void)
{
    Func0004ED60Launch launch;
    u16 *request;
    D_8022A999 = 0;
    D_80190F30 = D_800E9C0C;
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
    launch = D_80190C80;
    func_0004ed60(D_8018F1A0 & 0x3FFF, &launch);
    if (launch.field_6 == 1) D_80197AF0 = resource_alloc(0x25800);
    else D_80197AF0 = 0;
    func_0020BCE0();
    request = &D_8018F1A0;
    if ((*request & 0x8000) || *request == 0) {
        D_8018FC19 = 2;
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
        *request = 0;
        func_801D0840();
        func_801AFC0C(0);
        func_80073164(0, 16, 16, 0x200, 16, 0x800, 0x1900);
        D_8022A980 = 0xFF;
    } else {
        func_80073164(0, 8, 8, 0x400, 8, 0x800, 0x2400);
        func_00282F58();
    }
}

void func_0004e798(void) {
    u16 *p = &D_8018F1A0;
    *p = 0;
    func_0004ec3c();
    func_00003564(0, 8, 8, 0x80, 8, 0x80, 0x2800);
    D_8022681C(-5, *p & 0xFFF);
}

void func_0004e800(void)
{
    D_8018FC18 = 0;
    func_80198D08();
    D_800C4C26 = 0x800D;
}

void func_0004e82c(void)
{
}

void func_0004e834(void)
{
    s32 state;
    cutscene_audio_envelope_update();
    if (event_flag_test(0xB3) == 1 && (u8)func_00283DF0() != 1 &&
        (D_800E8100 & 0x1000) && D_8022A998 != 1) {
        func_00286524();
        D_8022A999 = 1;
        event_flag_set(0xB4, 1);
    }
    if (D_8018F1A4) {
        if ((u8)func_00283DF0() != 1 && (D_800E8100 & 0x4000) && D_8022A998 != 1) {
            func_00286524();
            D_8022A999 = 1;
        }
    } else if ((u8)func_00283DF0() != 1) {
        if (D_800E79B0 & 8) {
            if (D_800E79B0 & 4) {
                if (D_800E79B0 & 2) {
                    if (D_800E79B0 & 1) {
                        if (func_00046694(0x40) == 0x40) func_00286524();
                    }
                }
            }
        }
    }
    if (func_002836BC() == 0xFF) {
        func_8007337C();
        state = func_0020BCF4();
        if (state != 0) {
            if (state == 6) D_800C4C26 = 0x8006;
            else if (state != 5) {
                if (state == 2) D_800C4C26 = 0x8002;
                else func_00282F58();
            } else func_0004eb90();
        }
    } else {
        func_00208EB0();
        func_00208D80();
    }
}

void func_0004ea20(s32 arg) {
    if (D_802276EC(arg) == 0xFF) {
        D_801C889C(arg);
    }
}

void func_0004ea5c(void) {
    func_000016C4(D_80197AF0);
    D_800E9C0A[1] = D_80190F30;
    D_80227348();
    if (D_8018FC19 != 0) {
        D_801B00B0();
    }
    func_0004ed30();
    if (D_800C4BBC != ((void *)0) && D_800C4BBC->state == 0xD) {
        D_800C4BBC->state = 2;
    }
    D_801C58F0();
    if (g_cutscene_fade_state != ((void *)0)) {
        func_000016C4(g_cutscene_fade_state);
    }
}

void func_0004eaf4(void) {
    D_80227348();
    func_00019e10();
    D_8022F264();
    g_panel_list->fieldD2 = 0;
    if (D_800C4BBC != ((void *)0) && D_800C4BBC->state == 13) {
        D_800C4BBC->state = 2;
    }
    if (g_cutscene_fade_state != ((void *)0)) {
        func_000016C4(g_cutscene_fade_state);
    }
}

int func_0004eb64(void)
{
    if (D_800C4BBC->state == 2 && !D_8018FC19) {
        return 1;
    }
    return 0;
}

void func_0004eb90(void) {
    func_00048294();
    func_00048024();
    func_000466f4();
    g_state_slot_status = D_8018F1A2;
}

static void func_0004ebcc(s32 flags) {
    boot_resource_global_handle_release();
    func_0004f1bc();
    func_00051e10();
    if (flags & 1) {
        func_00003798();
    }
}

void func_0004ec10(void) {
    func_0004ef60();
    boot_resource_global_handle_slot_record_prepare();
    func_00051cc0();
}

static void func_0004ec3c(void)
{
    u16 *first, *second;
    u32 offset;
    boot_resource_global_handle_release();
    func_0004f1bc();
    func_00051e10();
    D_8018FC08[0] = resource_alloc(0x96040);
    second = resource_alloc(0x96040);
    D_8018FC0C = second;
    first = D_8018FC08[0];
    /* Both the allocation and its aligned address are written to each active slot. */
    D_8018FC04 = second;
    *(void *volatile *)&D_8018FC00[0] = first;
    offset = (u32)first & 63;
    *(void *volatile *)&D_8018FC00[0] = first + ((64 - offset) / 2);
    offset = (u32)second & 63;
    D_8018FC04 = second + ((64 - offset) / 2);
    func_0004ef60();
    boot_resource_global_handle_slot_record_prepare();
    func_00051cc0();
}

void func_0004ecfc(void)
{
    if (D_8018FC18 == 0) {
        func_0025FBE0();
    }
    D_8018FC18 = 1;
}

void func_0004ed30(void)
{
    if (D_8018FC18 != 0) {
        func_0025FC48();
    }
    D_8018FC18 = 0;
}

s32 func_0004ed60(s32 selector, Func0004ED60Launch *launch)
{
    u32 *buffer;
    u32 flags;
    u32 resource;
    u32 *decoded;
    s32 word_count;
    u32 unused[2];

    flags = 0;
    buffer = resource_alloc_tree_scan(resource_read_header_size(0x019A8804));
    resource_dma_read(buffer, 0x019A8804);
    selector *= 4;
    selector += (u32)buffer;
    resource = *(u32 *)selector;
    resource_free(buffer);

    buffer = resource_alloc_tree_scan(resource_read_header_size(resource));
    resource_dma_read(buffer, resource);
    selector = (s32)func_8007A7E0((const u8 *)buffer);
    decoded = resource_alloc_tree_scan(selector);
    boot_lzss_decompress((u8 *)decoded, (const u8 *)buffer);
    resource_free(buffer);

    word_count = selector / 4;
    selector = decoded[word_count - 1];
    if ((selector & 0xFF000000) == 0xFF000000) {
        selector &= 0xFF;
    } else {
        selector = 0;
    }
    launch->terminal_class = selector;

    selector = 0;
    if (word_count > 0) {
        do {
            if (decoded[selector] == 0x80000008) {
                flags |= 4;
                launch->field_6 = 1;
            }
            if (decoded[selector] == 0x80000007) {
                flags |= 2;
                launch->field_4 = decoded[selector + 1];
            }
            if (decoded[selector] == 0x80000006) {
                flags |= 1;
                launch->environment = decoded[selector + 1];
            }
            if ((flags == 4) || (decoded[selector] == 0x80000001)) {
                break;
            }
            selector++;
        } while (selector < word_count);
    }
    return (s32)resource_free(decoded);
}
