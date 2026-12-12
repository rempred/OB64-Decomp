#include "common/types.h"
#include "game/boot_archive_record.h"
#include "game/boot_command_stream.h"
#include "game/boot_mode_message_fields.h"
#include "game/combat_draw_commands.h"
#include "game/descriptor_15_frame.h"
#include "game/ovl_17_records.h"
#include "game/resource_arena.h"
#include "game/sound_channel.h"

typedef struct {
    u8 b[0x10];
    s16 h;
} Cfg699;

extern CombatDrawCommand D_8019C420[];
extern u8 D_8019C4C0[];
extern u8 D_8019C8E8;
extern void *D_8019C8D0[4];
extern ResourceArchiveTemplate D_8019C86C;
extern u16 D_8019C91A;
extern SoundChannel g_bgm_sound_channel;
extern u8 D_80196AEC;
extern Cfg699 D_800E9C08;
extern Cfg699 D_801976F8;
extern Cfg699 D_800ABD80;
extern u8 D_80196AE9;
extern s16 D_8019C918;
extern s32 D_8019C8E4;
extern void *D_8019C8E0;
extern s32 D_8019C500[];
extern u8 D_8022A820;
extern u8 D_8022A824;
extern u8 D_8022A834;
extern s16 D_8022A832;

s32 D_8019C928;

extern s32 D_80186FF0;
extern u8 D_80197AFC;
extern u8 D_801951A0;
extern u8 D_80196A9A;
extern u16 D_800C4C26;

void func_000225d0(void *matrix, float left, float right, float bottom, float top, float near_plane, float far_plane, float scale);
void guTranslate(void *matrix, float x, float y, float z);
void *func_000016C4(void *ptr);
void D_80229B18(void);
void D_80229930(void);
void D_80228378(void);
void D_80224E1C(void);
void bzero(void *destination, unsigned int bytes);
void *resource_load_decompressed(u32 key);
u32 resource_read_header_size(u32 key);
void *resource_dma_read(void *buffer, u32 key);
void *resource_free(void *buffer);
void *resource_alloc(u32 size);
u32 func_8007A7E0(const u8 *source);
u32 boot_lzss_decompress(u8 *destination, const u8 *source);
void D_800EA6C8(SoundChannel *);
void D_8016C9FC(void);
void D_80220F40(void);
void D_80224D60(void);
void D_8022845C(void);
void D_8022995C(void);
void D_80229B44(void);
void D_80220F64(u16 id, u8 v);
void *D_80074AD4(s32 a);
void D_800749C0(s32 a);
void calendar_init_state_with_flag_0x19(void);
void story_event_reset_context(void);
void story_event_reload_programs(void);
s32 D_8017223C(s32 request);
void story_event_free_programs(void);
void func_00049574(u8 mode);

Rec699 *func_0006cae0(Rec699 *matrix)
{
    u8 *image;
    u8 *palette;

    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_8019C420);
    func_000225d0(matrix, -160.0f, 160.0f, -120.0f, 120.0f, -1000.0f, 1000.0f, 1.0f);
    COMBAT_DRAW_PAIR(0xDA380007, (u32)matrix++);
    /* The two resource reads precede the texture commands. */
    palette = (u8 *)*(void *volatile *)D_8019C8D0 + 0x20;
    image = (u8 *)*(void *volatile *)D_8019C8D0 + 0x840;
    COMBAT_DRAW_PAIR(0xFD100000, (u32)palette);
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFD500000, (u32)image);
    COMBAT_DRAW_PAIR(0xF5500000, 0x07018060);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x073FF200);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5400800, 0x00018060);
    COMBAT_DRAW_PAIR(0xF2000000, 0x000FC0FC);
    guTranslate(matrix, 0.0f, 0.0f, 0.0f);
    COMBAT_DRAW_PAIR(0xDA380003, (u32)matrix++);
    COMBAT_DRAW_PAIR(0x01004008, (u32)D_8019C4C0);
    COMBAT_DRAW_PAIR(0x06000204, 0x406);
    return matrix;
}

void func_0006cd98(u8 *frame)
{
    if (D_8019C8E8 == 0) {
        Descriptor15Frame *buffers = (Descriptor15Frame *)frame;
        Rec699 *next = func_0006cae0((Rec699 *)&buffers->matrices[gCardMatrixCount]);

        gCardMatrixCount += next - (Rec699 *)&buffers->matrices[gCardMatrixCount];
    }
}

void func_0006ce04(void) {
    u32 i;
    D_80079618(0x21C3C38, -0x11);
    D_80229B18();
    D_80229930();
    D_80228378();
    D_80224E1C();
    for (i = 0; i < 4; i++) {
        func_000016C4(D_8019C8D0[i]);
        D_8019C8D0[i] = 0;
    }
}

static inline void copy_archive_template(ResourceArchiveTemplate *destination)
{
    *destination = D_8019C86C;
}

void func_0006ce7c(void)
{
    void *buffer;
    u32 *additional_keys;
    u32 payload_key;
    u32 payload_size;
    u8 *packed;

    bzero(D_8019C8D0, sizeof(D_8019C8D0));
    D_8019C8D0[0] = resource_load_decompressed(0x01DB156C);
    buffer = resource_alloc_tree_scan(resource_read_header_size(0x018855FE));
    resource_dma_read(buffer, 0x018855FE);
    payload_key = ((u32 *)buffer)[8];
    payload_size = resource_read_header_size(payload_key);
    resource_free(buffer);

    packed = resource_alloc_tree_scan(payload_size);
    resource_dma_read(packed, payload_key);
    if (packed[2] == '-' && packed[3] == 'l' && packed[4] == 'h') {
        ResourceArchiveTemplate input, request;
        copy_archive_template(&input);
        copy_archive_template(&request);
        input.input.buffer = packed;
        input.input.size = payload_size;
        boot_resource_archive_load_many(&input.input, &request.request, 1);
        buffer = request.request.buffer;
    } else {
        buffer = resource_alloc(func_8007A7E0(packed));
        boot_lzss_decompress(buffer, packed);
    }
    resource_free(packed);
    D_8019C8D0[1] = buffer;
    additional_keys = resource_dma_read(0, 0x021C3B04);
    D_8019C8D0[2] = resource_dma_read(0, additional_keys[0]);
    D_8019C8D0[3] = resource_dma_read(0, additional_keys[1]);
    resource_free(additional_keys);
}

void func_0006d030(void) {
    u32 i;
    if ((D_80196AEC & 0x11) != 1) {
        D_801976F8 = D_800E9C08;
        D_80196AEC &= 0xEF;
    }
    func_00003564(0, 1, 1, 0x100, 1, 0x100, 0x1400);
    D_80196AEC &= 0xF9;
    D_800EA6C8(&g_bgm_sound_channel);
    D_8019C8E8 = 0;
    D_8019C91A = 0;
    D_8019C918 = (D_80196AEC & 1) ? 6 : 0;
    func_0006ce7c();
    D_80220F40();
    D_80224D60();
    D_8022845C();
    D_8022995C();
    D_8022A824 = 8;
    D_80220F64(0x5500, 0);
    D_80229B44();
    D_8022A820 = 3;
    D_8022A834 = 8;
    D_8022A832 = 0xFF;
    D_80220F64(0x5501, 0x80);
    D_8019C8E4 = 0;
    for (i = 0; i < 3; i++) {
        void *resource = D_80074AD4(D_8019C500[i]);
        if (resource != 0) {
            func_000016C4(resource);
            D_800749C0(D_8019C500[i]);
            if (D_80196AE9 != 0) {
                D_8019C8E4 = 1;
            }
        }
    }
    D_800E9C08 = D_800ABD80;
    D_800E9C08.b[9] = D_801976F8.b[9];
    D_8016C9FC();
    D_8019C8E0 = func_0000978C(0x21C3C38, 0, -4, 0);
}

void func_0006d2b0(void) {
    func_00003564(0, 1, 1, 0x100, 1, 0x100, 0x1400);
    D_8019C928 = 0;
}

void func_0006d2f8(void)
{
    switch (D_8019C928) {
    case 0:
        D_800EA6C8(&g_bgm_sound_channel);
        D_8019C928++;
        break;
    case 1:
        D_80197AFC = 9;
        D_801951A0 = 9;
        D_80196A9A = 50;
        D_80196AEC &= 0xF7;
        calendar_init_state_with_flag_0x19();
        D_80186FF0 = 0;
        story_event_reset_context();
        story_event_reload_programs();
        D_8017223C(1);
        story_event_free_programs();
        func_00049574(1);
        D_800C4C26 = 2;
        D_8019C928++;
        break;
    }
}
