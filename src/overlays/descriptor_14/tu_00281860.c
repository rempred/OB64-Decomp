#include "common/types.h"
#include "game/boot_mode_message_fields.h"
#include "game/boot_state_slot_callbacks.h"
#include "game/chapter_card.h"
#include "game/combat_draw_commands.h"
#include "game/cutscene_panels.h"
#include "game/loader_scene.h"
#include "game/ovl14_scene.h"
#include "game/ovl14_slot_callbacks.h"
#include "game/resource_dispatcher.h"

typedef struct {
    s32 w[0x58 / 4];
} Blk58;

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
extern u8 D_8022A980;
extern void *D_800E7A54;
extern u8 D_800E7A32;
extern u8 D_800E7A33;
extern u8 D_800E91D0[];
extern u8 D_8022A998;
extern u8 D_8022A7D0[];
extern u8 D_8022A99A;
extern const u8 data_002867A0[];
extern void *D_8018F1A4;
extern u16 D_800C4C26;
extern s8 D_801CFC70;
extern u8 D_8022A981;
extern Blk58 D_8022A720;
extern u8 *g_cutscene_fade_state;
extern s16 D_800E7A36;
extern s16 D_800E7A38;
extern s16 D_800E7A3A;
extern s16 D_800E7A3C;
extern u8 overlay_286bd0_icache_text_start[];
extern u8 overlay_286bd0_icache_data_start[];
extern u8 overlay_286bd0_dcache_data_start[];
extern u8 overlay_286bd0_dcache_bss_start[];
extern u8 overlay_286bd0_dma_rom_start[];
extern u8 overlay_286bd0_dma_rom_end[];
extern u8 overlay_286bd0_dma_text_start[];
extern u8 overlay_286bd0_bss_start[];
extern u8 overlay_286bd0_bss_end[];
extern u8 overlay_29a4c0_icache_text_start[];
extern u8 overlay_29a4c0_icache_data_start[];
extern u8 overlay_29a4c0_dcache_data_start[];
extern u8 overlay_29a4c0_dcache_bss_start[];
extern u8 overlay_29a4c0_dma_rom_start[];
extern u8 overlay_29a4c0_dma_rom_end[];
extern u8 overlay_29a4c0_dma_text_start[];
extern u8 overlay_29a4c0_bss_start[];
extern u8 overlay_29a4c0_bss_end[];
extern u8 overlay_2a8d20_icache_text_start[];
extern u8 overlay_2a8d20_icache_data_start[];
extern u8 overlay_2a8d20_dcache_data_start[];
extern u8 overlay_2a8d20_dcache_bss_start[];
extern u8 overlay_2a8d20_dma_rom_start[];
extern u8 overlay_2a8d20_dma_rom_end[];
extern u8 overlay_2a8d20_dma_text_start[];
extern u8 overlay_2a8d20_bss_start[];
extern u8 overlay_2a8d20_bss_end[];
extern u8 overlay_2ae3c0_icache_text_start[];
extern u8 overlay_2ae3c0_icache_data_start[];
extern u8 overlay_2ae3c0_dcache_data_start[];
extern u8 overlay_2ae3c0_dcache_bss_start[];
extern u8 overlay_2ae3c0_dma_rom_start[];
extern u8 overlay_2ae3c0_dma_rom_end[];
extern u8 overlay_2ae3c0_dma_text_start[];
extern u8 overlay_2ae3c0_bss_start[];
extern u8 overlay_2ae3c0_bss_end[];
extern u8 resource_80225C08[];
extern u8 resource_80225F40[];
extern u8 resource_80226324[];
extern u8 resource_8022643C[];
extern u16 D_8018F1A0;
extern u8 D_8022A7F0;

void os_inval_icache(void *, s32);
void os_inval_dcache(void *, s32);
void func_0002de50(u32 rom_address, u8 *destination, u32 bytes);
void memset_00023780(void *buffer, int bytes);
void func_00213B10(void);
u8 func_002836BC(void);
void func_002AC11C(void);
void func_0020BD5C(int selector);
int func_0020BCF4(void);
void func_00048294(void);
int func_00048024(void);
void func_000466f4(void);
void func_0025FE4C(void);
void func_0029C9DC(void);
void func_002A0680(void);
void func_002AEFB8(void);
void func_00019e10(void);
void func_0004eb90(void);
void bzero(void *buffer, s32 size);
void func_00283664(void);
s32 func_00284288(void);
void cutscene_panel_update_active(void);
void func_0028B788(void);
void func_00290CF8(void);
u8 func_00042c30(void);
void func_00290D50(void);
s32 D_8023E050(void);
void D_8023C9EC(void);
void func_0004ed30(void);
void func_0020BCE0(void);
void func_00008A74(s16 a, s16 b, s16 c, s16 d);
void *resource_free(void *pointer);
void func_002836B0(signed char);
s32 func_00283E14(s32);
int func_80076F5C(unsigned short, void *, short, short, short, short, unsigned short);
void func_8024026C(void);
void func_00208D80(void);
void func_00050614(void);

void func_00282508(int slot);
void func_002825BC(int slot);

#define SCENE_PIPE_SYNC() { \
    CombatDrawCommand *sync = gTitleCardDisplayListCursor++; \
    sync->first = 0xE7000000; \
    sync->second = 0; \
}

#define SCENE_CLIP_END(command, lowerRight) { \
    gTitleCardDisplayListCursor = (command) + 1; \
    (command)[0].first = 0xE7000000; \
    (command)[0].second = 0; \
    gTitleCardDisplayListCursor = (command) + 2; \
    (command)[1].first = 0xED000000; \
    (command)[1].second = (lowerRight); \
    gTitleCardDisplayListCursor = (command) + 3; \
    (command)[2].first = 0xE7000000; \
    (command)[2].second = 0; \
}

void func_00281860(void)
{
    if ((u8)(func_002836BC() ^ 0xD7) == 0) {
        func_002AC11C();
        func_0029DA44(0);
        os_inval_icache(cold_213b10_icache_text_start, cold_213b10_icache_data_start - cold_213b10_icache_text_start);
        os_inval_dcache(cold_213b10_dcache_data_start, cold_213b10_dcache_bss_start - cold_213b10_dcache_data_start);
        func_0002de50((u32)cold_213b10_rom_start, cold_213b10_dma_text_start,
            (u32)cold_213b10_rom_end - (u32)cold_213b10_rom_start);
        if ((u8 *)cold_213b10_bss_start != cold_213b10_bss_end) {
            memset_00023780(cold_213b10_bss_start, cold_213b10_bss_end - cold_213b10_bss_start);
        }
        os_inval_icache(cold_22a280_icache_text_start, cold_22a280_icache_data_start - cold_22a280_icache_text_start);
        os_inval_dcache(cold_22a280_dcache_data_start, cold_22a280_dcache_bss_start - cold_22a280_dcache_data_start);
        func_0002de50((u32)cold_22a280_rom_start, cold_22a280_dma_text_start,
            (u32)cold_22a280_rom_end - (u32)cold_22a280_rom_start);
        if ((u8 *)cold_22a280_bss_start != cold_22a280_bss_end) {
            memset_00023780(cold_22a280_bss_start, cold_22a280_bss_end - cold_22a280_bss_start);
        }
        func_00213B10();
        func_001F32C0(0);
        func_80073164(0, 16, 16, 0x200, 16, 0x800, 0x1900);
        func_0020BD5C(2);
        func_0020BCF4();
        func_00048294();
        func_00048024();
        func_000466f4();
        D_8022A980 = 0xFF;
    }
}

void func_002819EC(int slot)
{
    D_800E7A44.update = func_00281A8C;
    D_800E7A44.draw = func_00281AE0;
    D_800E7A44.exit = func_00281BAC;
    D_800E7A44.size = 0x5C;
    D_800E7A54 = 0;
    D_800E7A32 |= 9;
    D_800E7A33 |= 1;
    memset_00023780(D_800E91D0, 0x5C);
    func_0025FE4C();
    func_0029C9DC();
}

void func_00281A8C(int slot)
{
    func_002A0680();
    if (D_8022A998 == 1) {
        u8 *flags = &D_800E7A32;
        D_8022A998 = 0;
        *flags |= 2;
    }
    func_002A6E50();
}

void func_00281AE0(int slot)
{
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xDC080008, (u32)D_8022A7D0);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xED000060, 0x004FC360);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    func_002AEFB8();
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

void func_00281BAC(int slot)
{
    func_00019e10();
    func_0029DA44(0);
    func_0004eb90();
}

void func_00281BD8(s32 slot)
{
    /* Snapshot both flag bytes before installing the callbacks. Keep this
     * store order for KMC's scheduling of the two independent flag writes.
     */
    u8 flags32 = D_800E7A32;
    u8 flags33 = D_800E7A33;

    D_800E7A44.update = func_00281C78;
    D_800E7A44.draw = func_00281CE4;
    D_800E7A44.exit = func_00281ED0;
    D_800E7A44.size = 0x5C;
    D_800E7A54 = 0;
    D_800E7A32 = flags32 | 9;
    D_800E7A33 = flags33 | 1;
    bzero(D_800E91D0, 0x5C);
    D_8022A99A = 3;
    cutscene_panel_scene_init();
}

void func_00281C78(s32 slot)
{
    func_00283664();
    func_00284288();

    if ((u8)D_8022A998 == 1) {
        u8 *flags = &D_800E7A32;
        u8 previous = *flags;

        D_8022A998 = 0;
        *flags = previous | 2;
    }

    cutscene_panel_update_active();
    func_0028B788();
    func_00290CF8();
}

void func_00281CE4(s32 slot)
{
    /* Use the ordinary cursor for the single viewport advance and the
     * clip reads. The clip writes retain the volatile cursor advances.
     */
    if (func_00042c30() == 0) {
        CombatDrawCommand *viewport = g_display_list_cursor;
        g_display_list_cursor = viewport + 1;
        viewport->first = 0xDC080008;
        viewport->second = (u32)data_002867A0;
    } else {
        CombatDrawCommand *viewport = g_display_list_cursor;
        g_display_list_cursor = viewport + 1;
        viewport->first = 0xDC080008;
        viewport->second = (u32)(data_002867A0 + 0x10);
    }

    if (func_00042c30() == 0) {
        CombatDrawCommand *command = g_display_list_cursor;

        SCENE_CLIP_END(command, 0x004FC3BC);
    } else {
        CombatDrawCommand *command = g_display_list_cursor;

        SCENE_CLIP_END(command, 0x00A00780);
    }

    SCENE_PIPE_SYNC();
    cutscene_panel_scene_draw();
    if ((u8)(func_002836BC() ^ 0xD7) == 0) {
        u8 *flags = &D_800E7A32;

        *flags |= 2;
    }
    SCENE_PIPE_SYNC();

    if (func_00042c30() == 0) {
        CombatDrawCommand *command = g_display_list_cursor;

        SCENE_CLIP_END(command, 0x004FC3BC);
    } else {
        CombatDrawCommand *command = g_display_list_cursor;

        SCENE_CLIP_END(command, 0x00A00780);
    }

    SCENE_PIPE_SYNC();
    func_00290D50();
}

void func_00281ED0(s32 slot)
{
    func_00019e10();
    cutscene_panel_scene_cleanup();

    if (D_8018F1A4 != 0) {
        D_800C4C26 = 2;
    } else {
        D_800C4C26 = 0xFFFE;
    }
}

void func_00281F10(s32 slot)
{
    /* Snapshot both flag bytes before installing the callbacks. Keep this
     * store order for KMC's scheduling of the two independent flag writes.
     */
    u8 flags32 = D_800E7A32;
    u8 flags33 = D_800E7A33;

    D_800E7A44.update = func_00281FA8;
    D_800E7A44.draw = func_00282004;
    D_800E7A44.exit = func_00282094;
    D_800E7A44.size = 0x5C;
    D_800E7A54 = 0;
    D_800E7A32 = flags32 | 9;
    D_800E7A33 = flags33 | 1;
    bzero(D_800E91D0, 0x5C);
    func_0028A310();
}

void func_00281FA8(s32 slot)
{
    func_00283664();
    func_00284288();
    func_0028A678();

    if ((u8)D_8022A998 == 1) {
        u8 *flags = &D_800E7A32;
        u8 previous = *flags;

        D_8022A998 = 0;
        *flags = previous | 2;
    }
}

void func_00282004(s32 slot)
{
    CombatDrawCommand *command = gTitleCardDisplayListCursor;

    /* Keep the volatile cursor advances for all four commands. */
    gTitleCardDisplayListCursor = command + 1;
    command[0].first = 0xDC080008;
    command[0].second = (u32)data_002867A0;
    gTitleCardDisplayListCursor = command + 2;
    command[1].first = 0xE7000000;
    command[1].second = 0;
    gTitleCardDisplayListCursor = command + 3;
    command[2].first = 0xED000000;
    command[2].second = 0x004FC3BC;
    gTitleCardDisplayListCursor = command + 4;
    command[3].first = 0xE7000000;
    command[3].second = 0;

    func_0028A534();
}

void func_00282094(s32 slot)
{
    func_00019e10();
    func_0028a6e4();
    func_0004eb90();
}

void func_002820C0(int slot)
{
    D_800E7A44.update = func_00282160;
    D_800E7A44.draw = func_002821DC;
    D_800E7A44.exit = func_00282294;
    D_800E7A44.size = 0x5C;
    D_800E7A54 = 0;
    D_800E7A32 |= 9;
    D_800E7A33 |= 1;
    memset_00023780(D_800E91D0, 0x5C);
    func_0025FE4C();
    func_0029C9DC();
}

void func_00282160(int slot)
{
    if (D_8022A998 == 1) {
        u8 *flags = &D_800E7A32;
        D_8022A998 = 0;
        *flags |= 2;
    }
    func_002A0680();
    if ((u8)(func_002836BC() ^ 0xD7) == 0) {
        u8 *flags = &D_800E7A32;
        *flags |= 2;
    }
    func_002A6E50();
}

void func_002821DC(int slot) {
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xDC080008); _g->second = ((u32)D_8022A7D0); };
    if (!D_8023E050()) {
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (0); };
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xED000060); _g->second = (0x004FC35C); };
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (0); };
    }
    if (D_8022A998 == 0) {
        D_8023C9EC();
    }
}

void func_00282294(int slot)
{
    func_00019e10();
    if ((u8)(func_002836BC() ^ 0xD7) == 0) {
        func_0004ed30();
        D_801CFC70 = 0;
        func_00281860();
    } else {
        func_00282394(slot);
    }
}

void func_002822F4(int slot) {
    D_800E7A44.update = D_80226190;
    D_800E7A44.draw = func_002821DC;
    D_800E7A44.exit = D_802263C4;
    D_800E7A44.size = 0x5C;
    D_800E7A54 = 0;
    D_800E7A32 |= 9;
    D_800E7A33 |= 1;
    bzero(D_800E91D0, 0x5C);
    D_8022A980 = 1;
    /* The next overlay entry shares the preceding BSS end address. */
    ((void (*)(void))overlay_29a4c0_bss_end)();
}

void func_00282394(int slot)
{
    func_00019e10();
    if (D_8022A981 == 2) {
        func_0004ed30();
        D_801CFC70 = 0;
        func_00281860();
    } else {
        func_0020BCE0();
        func_002AC11C();
        func_0029DA44(0);
        func_002ADF30();
        D_8022A981 = 0;
        func_0004eb90();
    }
}

void func_0028240C(int id) {
    D_800E7A44.update = func_00282508;
    D_800E7A44.draw = func_002825BC;
    D_800E7A44.exit = D_802267DC;
    D_800E7A44.size = 0x5C;
    D_800E7A54 = 0;
    D_800E7A32 |= 9;
    D_800E7A33 |= 5;
    bzero(D_800E91D0, 0x5C);
    *(s32 *)D_800E91D0 = (u16)id;
    *(Blk58 *)(D_800E91D0 + 4) = D_8022A720;
}

void func_00282508(int slot) {
    u8 *f = g_cutscene_fade_state;
    if (f == ((void *)0)) {
        return;
    }
    if (f[7] == 1) {
        u8 *flags = &D_800E7A32;
        *flags |= 2;
        return;
    }
    if (f[7] == 2) {
        f[7] = 0;
    }
    if (*(s16 *)f > 0) {
        s16 n = *(s16 *)f - 1;
        f[8] = f[9] + (f[0xA] - f[9]) * n / *(s16 *)(f + 2);
        *(s16 *)f = n;
    }
}

void func_002825BC(int slot) {
    u8 *f = g_cutscene_fade_state;
    if (f != ((void *)0)) {
        func_00008A74(D_800E7A36, D_800E7A38, D_800E7A3A, D_800E7A3C);
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (0); };
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (0); };
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE3000A01); _g->second = (0); };
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (0); };
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xD9C0F9FA); _g->second = (0); };
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xFA000000); _g->second = ((f[4] << 24) | (f[5] << 16) | (f[6] << 8) | f[8]); };
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xFCFFFFFF); _g->second = (0xFFFDF6FB); };
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE200001C); _g->second = (0x5041C8); };
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (0); };
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (0); };
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE44FC3BC); _g->second = (0); };
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE1000000); _g->second = (0); };
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xF1000000); _g->second = (0); };
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (0); };
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (0); };
    }
}

void func_002827AC(int slot)
{
    u8 *entry = g_cutscene_fade_state;

    if (entry != 0) {
        *(s16 *)entry = 0;
        if (entry[7] == 1) {
            resource_free(entry);
            g_cutscene_fade_state = 0;
        }
    }
}

void func_002827EC(s32 arg0, s32 arg1) {
    s32 scene_id;
    s32 resolved_scene_id;
    u8 *flags_ptr;
    u32 flags_val;

    scene_id = arg0;
    resolved_scene_id = 0;
    if (arg1 == -1) {
        goto block_2;
    }
    *(s16 *)0x8022A994 = arg1;
block_2:
    if (scene_id >= -2) {
        goto block_4;
    }
    resolved_scene_id = func_00283E14(*(s16 *)0x8022A994);
block_4:
    if (resolved_scene_id == 0) {
        goto block_6;
    }
    scene_id = resolved_scene_id;
    goto block_8;
block_6:
block_8:
    if (scene_id == -2) {
        goto block_10;
    }
    *(s8 *)0x8022AC80 = scene_id;
block_10:
    if ((u32) (scene_id + 0xA) >= 9U) {
        goto block_44;
    }
    switch (scene_id) {
    case -9:
        os_inval_icache(overlay_29a4c0_icache_text_start, overlay_29a4c0_icache_data_start - overlay_29a4c0_icache_text_start);
        os_inval_dcache(overlay_29a4c0_dcache_data_start, overlay_29a4c0_dcache_bss_start - overlay_29a4c0_dcache_data_start);
        func_0002de50((u32)overlay_29a4c0_dma_rom_start, overlay_29a4c0_dma_text_start,
            (u32)overlay_29a4c0_dma_rom_end - (u32)overlay_29a4c0_dma_rom_start);
        if ((u8 *)overlay_29a4c0_bss_start != overlay_29a4c0_bss_end)
            memset_00023780(overlay_29a4c0_bss_start, overlay_29a4c0_bss_end - overlay_29a4c0_bss_start);
        os_inval_icache(overlay_2a8d20_icache_text_start, overlay_2a8d20_icache_data_start - overlay_2a8d20_icache_text_start);
        os_inval_dcache(overlay_2a8d20_dcache_data_start, overlay_2a8d20_dcache_bss_start - overlay_2a8d20_dcache_data_start);
        func_0002de50((u32)overlay_2a8d20_dma_rom_start, overlay_2a8d20_dma_text_start,
            (u32)overlay_2a8d20_dma_rom_end - (u32)overlay_2a8d20_dma_rom_start);
        if ((u8 *)overlay_2a8d20_bss_start != overlay_2a8d20_bss_end)
            memset_00023780(overlay_2a8d20_bss_start, overlay_2a8d20_bss_end - overlay_2a8d20_bss_start);
        func_002836B0(2);
        *(s8 *)0x8022A981 = 2;
        func_80076F5C(0xC000, resource_80226324, 0, 0, 0x13F, 0xEF, 0x12C);
        break;
    case -8:
        os_inval_icache(overlay_286bd0_icache_text_start, overlay_286bd0_icache_data_start - overlay_286bd0_icache_text_start);
        os_inval_dcache(overlay_286bd0_dcache_data_start, overlay_286bd0_dcache_bss_start - overlay_286bd0_dcache_data_start);
        func_0002de50((u32)overlay_286bd0_dma_rom_start, overlay_286bd0_dma_text_start,
            (u32)overlay_286bd0_dma_rom_end - (u32)overlay_286bd0_dma_rom_start);
        if ((u8 *)overlay_286bd0_bss_start != overlay_286bd0_bss_end)
            memset_00023780(overlay_286bd0_bss_start, overlay_286bd0_bss_end - overlay_286bd0_bss_start);
        func_002836B0(2);
        *(s8 *)0x8022A980 = 0;
        if (*(s16 *)0x8022A994 != 0)
            goto resource_nonzero;
        func_80076F5C(0xC000, resource_80225C08, 0, 0, 0x13F, 0xEF, 0x12C);
        break;
resource_nonzero:
        func_80076F5C(0xC000, resource_80225F40, 0, 0, 0x13F, 0xEF, 0x12C);
        break;
    case -7:
        *(s8 *)0x8022A980 = 0;
        os_inval_icache(overlay_29a4c0_icache_text_start, overlay_29a4c0_icache_data_start - overlay_29a4c0_icache_text_start);
        os_inval_dcache(overlay_29a4c0_dcache_data_start, overlay_29a4c0_dcache_bss_start - overlay_29a4c0_dcache_data_start);
        func_0002de50((u32)overlay_29a4c0_dma_rom_start, overlay_29a4c0_dma_text_start,
            (u32)overlay_29a4c0_dma_rom_end - (u32)overlay_29a4c0_dma_rom_start);
        if ((u8 *)overlay_29a4c0_bss_start != overlay_29a4c0_bss_end)
            memset_00023780(overlay_29a4c0_bss_start, overlay_29a4c0_bss_end - overlay_29a4c0_bss_start);
        os_inval_icache(overlay_2ae3c0_icache_text_start, overlay_2ae3c0_icache_data_start - overlay_2ae3c0_icache_text_start);
        os_inval_dcache(overlay_2ae3c0_dcache_data_start, overlay_2ae3c0_dcache_bss_start - overlay_2ae3c0_dcache_data_start);
        func_0002de50((u32)overlay_2ae3c0_dma_rom_start, overlay_2ae3c0_dma_text_start,
            (u32)overlay_2ae3c0_dma_rom_end - (u32)overlay_2ae3c0_dma_rom_start);
        if ((u8 *)overlay_2ae3c0_bss_start != overlay_2ae3c0_bss_end)
            memset_00023780(overlay_2ae3c0_bss_start, overlay_2ae3c0_bss_end - overlay_2ae3c0_bss_start);
        *(s32 *)0x8022A970 = 0;
        func_002836B0(0);
        func_80076F5C(0xC000, resource_80225A1C, 0, 0, 0x13F, 0xEF, 0x12C);
        break;
    case -6:
        os_inval_icache(overlay_29a4c0_icache_text_start, overlay_29a4c0_icache_data_start - overlay_29a4c0_icache_text_start);
        os_inval_dcache(overlay_29a4c0_dcache_data_start, overlay_29a4c0_dcache_bss_start - overlay_29a4c0_dcache_data_start);
        func_0002de50((u32)overlay_29a4c0_dma_rom_start, overlay_29a4c0_dma_text_start,
            (u32)overlay_29a4c0_dma_rom_end - (u32)overlay_29a4c0_dma_rom_start);
        if ((u8 *)overlay_29a4c0_bss_start != overlay_29a4c0_bss_end)
            memset_00023780(overlay_29a4c0_bss_start, overlay_29a4c0_bss_end - overlay_29a4c0_bss_start);
        os_inval_icache(overlay_2a8d20_icache_text_start, overlay_2a8d20_icache_data_start - overlay_2a8d20_icache_text_start);
        os_inval_dcache(overlay_2a8d20_dcache_data_start, overlay_2a8d20_dcache_bss_start - overlay_2a8d20_dcache_data_start);
        func_0002de50((u32)overlay_2a8d20_dma_rom_start, overlay_2a8d20_dma_text_start,
            (u32)overlay_2a8d20_dma_rom_end - (u32)overlay_2a8d20_dma_rom_start);
        if ((u8 *)overlay_2a8d20_bss_start != overlay_2a8d20_bss_end)
            memset_00023780(overlay_2a8d20_bss_start, overlay_2a8d20_bss_end - overlay_2a8d20_bss_start);
        func_002836B0(2);
        *(s8 *)0x8022A981 = 1;
        func_80076F5C(0xC000, resource_80226324, 0, 0, 0x13F, 0xEF, 0x12C);
        break;
    case -4:
        *(s8 *)0x8022A980 = 0;
        os_inval_icache(overlay_29a4c0_icache_text_start, overlay_29a4c0_icache_data_start - overlay_29a4c0_icache_text_start);
        os_inval_dcache(overlay_29a4c0_dcache_data_start, overlay_29a4c0_dcache_bss_start - overlay_29a4c0_dcache_data_start);
        func_0002de50((u32)overlay_29a4c0_dma_rom_start, overlay_29a4c0_dma_text_start,
            (u32)overlay_29a4c0_dma_rom_end - (u32)overlay_29a4c0_dma_rom_start);
        if ((u8 *)overlay_29a4c0_bss_start != overlay_29a4c0_bss_end)
            memset_00023780(overlay_29a4c0_bss_start, overlay_29a4c0_bss_end - overlay_29a4c0_bss_start);
        os_inval_icache(overlay_2ae3c0_icache_text_start, overlay_2ae3c0_icache_data_start - overlay_2ae3c0_icache_text_start);
        os_inval_dcache(overlay_2ae3c0_dcache_data_start, overlay_2ae3c0_dcache_bss_start - overlay_2ae3c0_dcache_data_start);
        func_0002de50((u32)overlay_2ae3c0_dma_rom_start, overlay_2ae3c0_dma_text_start,
            (u32)overlay_2ae3c0_dma_rom_end - (u32)overlay_2ae3c0_dma_rom_start);
        if ((u8 *)overlay_2ae3c0_bss_start != overlay_2ae3c0_bss_end)
            memset_00023780(overlay_2ae3c0_bss_start, overlay_2ae3c0_bss_end - overlay_2ae3c0_bss_start);
        func_8024026C();
        func_80076F5C(0xC000, resource_80225A1C, 0, 0, 0x13F, 0xEF, 0x12C);
        break;
    case -10:
    case -3:
        *(s8 *)0x8022A980 = 0;
        os_inval_icache(overlay_29a4c0_icache_text_start, overlay_29a4c0_icache_data_start - overlay_29a4c0_icache_text_start);
        os_inval_dcache(overlay_29a4c0_dcache_data_start, overlay_29a4c0_dcache_bss_start - overlay_29a4c0_dcache_data_start);
        func_0002de50((u32)overlay_29a4c0_dma_rom_start, overlay_29a4c0_dma_text_start,
            (u32)overlay_29a4c0_dma_rom_end - (u32)overlay_29a4c0_dma_rom_start);
        if ((u8 *)overlay_29a4c0_bss_start != overlay_29a4c0_bss_end)
            memset_00023780(overlay_29a4c0_bss_start, overlay_29a4c0_bss_end - overlay_29a4c0_bss_start);
        os_inval_icache(overlay_2a8d20_icache_text_start, overlay_2a8d20_icache_data_start - overlay_2a8d20_icache_text_start);
        os_inval_dcache(overlay_2a8d20_dcache_data_start, overlay_2a8d20_dcache_bss_start - overlay_2a8d20_dcache_data_start);
        func_0002de50((u32)overlay_2a8d20_dma_rom_start, overlay_2a8d20_dma_text_start,
            (u32)overlay_2a8d20_dma_rom_end - (u32)overlay_2a8d20_dma_rom_start);
        if ((u8 *)overlay_2a8d20_bss_start != overlay_2a8d20_bss_end)
            memset_00023780(overlay_2a8d20_bss_start, overlay_2a8d20_bss_end - overlay_2a8d20_bss_start);
        func_002836B0(2);
        func_80076F5C(0xC000, resource_802260F0, 0, 0, 0x13F, 0xEF, 0x12C);
        break;
    case -2:
        flags_ptr = &D_800E7A33;
        flags_val = *flags_ptr;
        *flags_ptr = flags_val | 8;
        func_80076F5C(0xC000, resource_8022643C, 0, 0, 0x13F, 0xEF, 0xFFFF);
        break;
    }
block_44:
    return;
}

int func_00282F58(void)
{
    u16 *request;

    func_00208D80();
    func_00050614();
    D_801CFC70 = -1;
    if (D_8018F1A0 & 0x4000) {
        D_8022A7F0 = 1;
    } else {
        D_8022A7F0 = 0;
    }
    request = &D_8018F1A0;
    func_002827EC(-5, *request & 0xFFF);
    return *request + 1;
}
