#include "game/battle_panel_record.h"
#include "game/boot_memory_copy.h"
#include "game/chapter_card.h"
#include "game/cutscene_audio_envelope.h"
#include "game/cutscene_dialogue_handlers.h"
#include "game/cutscene_panel_timestamp.h"
#include "game/cutscene_panels.h"
#include "game/cutscene_scene.h"
#include "game/dispatch_transform.h"
#include "game/loader_scene.h"
#include "game/resource_arena.h"
#include "game/resource_dispatcher.h"

typedef float f32;

/* Volatile aliases preserve the intermediate clears during script pop. */
extern volatile s32 D_8022A950;
extern s32 *volatile D_8022A958;
extern s32 *volatile D_8022A95C;
extern s32 *g_cutscene_script_stream;
extern s32 *g_cutscene_saved_script_stream;
extern s32 g_cutscene_script_cursor;
extern volatile s32 D_8022A954;
extern u16 D_80196F60[];
extern u16 D_800E8100;
extern u16 D_8018F1A0;
extern void *D_8018F1A4;
extern u8 D_8018FC19;
extern u8 g_chaos_frame;
extern u16 g_stage_clock_hour;
extern s32 D_801CEAB0;
extern s8 D_801CFC70;
extern s32 D_801D06F4;
extern f32 D_801D0718;
extern f32 D_801D0768;
extern s32 D_801D07D0;
extern s32 D_801D07D8;
extern f32 D_801D0814;
extern s8 D_8022A960;
extern void *g_cutscene_dispatch_state;
extern s32 D_8022A990;
extern s16 D_8022A994;
extern u8 D_8022A998;
extern u8 D_8022A99A;
extern s8 D_8022AC80;
extern s8 *D_800C47F0;
extern u16 D_800C4B28;
extern u8 D_80197778[];
extern u8 D_801936A8;

u32 resource_read_header_size(u32);
void *resource_dma_read(void *, unsigned int);
void *resource_free(void *);
u32 func_8007A7E0(const u8 *source);
u32 boot_lzss_decompress(u8 *destination, const u8 *source);
void *func_8009DBB8(void *destination, u32 resource);
void *func_800712C4(void *pointer);
u32 func_8009DAF4(u32 resource);
void *func_80070F30(u32 size);
u32 func_8007A110(u8 *destination, const u8 *source);
void func_00019e10(void);
void func_00019fc0(void);
void func_0001a050(void);
void chaos_frame_adjust(s8);
s32 event_flag_test(s16);
void story_event_free_programs(void);
s32 story_event_resume_dispatch(void);
void story_event_reload_programs(void);
void cutscene_init_descriptor_12_once(void);
s32 func_0026285C(void *, u16);
void cutscene_sound_handle_request(s32, s32, s32);
void func_002831E0(s32, s32);
void func_002834C4(s32, s32);
void func_00283564(s32, s32, s32, s32);
void func_00283654(void);
s32 func_00283694(void);
void func_002836A4(void);
void func_00283740(void);
void cutscene_fade_start(s32, s32, s32, s32, s32, s32);
void cutscene_fade_stop(void);
s32 cutscene_fade_get_remaining(void);
void func_00283B30(void);
void func_0029A4C0(s32 *);
s32 func_0029A7C4(u8, s32, s32, s32, s32, s32, s32, s32, s32);
void func_0029AC44(s32);
void func_0029AF24(void);
void func_0029B78C(s32 *);
void func_0029B9E0(s32);
void func_0029BA80(s32, s32, s32, s32, s32, s32, s32, s32, s32);
s32 func_0029BDC4(s32);
s32 func_0029C19C(void);
void func_0029C5A0(s32, s32);
void func_0029D790(s32, s32, s32, s32, f32, f32, f32, u8, u8);
void func_0029DEC8(s32, f32, s32);
s32 cutscene_actor_get_pose_opcode(s32);
s32 func_0029FF74(s32);
void func_002A053C(s32);
u8 func_002A05DC(s32);
void cutscene_actor_free(s32);
s32 func_002A08C0(s32, s32, s32, s32, f32, f32, f32, s32, s32);
void cutscene_start_actor_motion(s32, f32, f32, f32, f32, s32, s32);
s32 cutscene_actor_get_motion_remaining(s32);
void func_002A1610(s32, f32, f32, f32);
void cutscene_actor_set_alpha(s32, s32);
void func_002A2C78(void);
void *func_002A7010(s32, f32, f32, f32);
s32 func_8022A428(s32, s32 *);
void func_00289D04(void);
void func_0028b088(void);
void func_0028B218(void);
void func_0028B264(void);
void func_0028B348(void);
void func_0028F918(u8);
void func_002907E8(s32);
s32 func_002907F8(void);
void func_00290810(s32);
void func_00290C50(s32, s32, s32, s32, s32, s32);
s32 func_002910DC(void);
void func_002AE4DC(void);
void func_002A91E4(f32, f32, f32, f32, s32);
s32 cutscene_camera_get_transform_remaining(void);
s32 func_002A9364(s32, s32, s32, s32, s32, s32, u8, u8);
s32 func_002A98C4(s32);
void func_002AF3EC(s32, s32);
void func_002AF5C4(void);
void func_002AAC60(s32);
s32 func_002AB4DC(void);
void func_002AB508(s32);
s32 func_002B1014(void);
s32 func_002ABB3C(s32, s32, s32);
s32 func_002ABF64(s32);
void func_002ABFD4(s32);
void func_00298914(s32, s32);
void func_002B19D8(s32);
s32 func_002AC700(s32);
void func_002AC84C(s32, s32);
void func_002AC948(s32, s32);
void func_002B20C4(s32, s32);
void func_002ACF08(s32);
void func_002ACFD8(s32);
s32 func_002AD420(void);
void func_002AD434(s32, s32);
void func_00299CA8(u8, s32);
void func_002AD6D0(s32, s32, s32, s32, s32, s32);
s32 func_002ADA20(void);
void func_002B3798(u8, u8, u8);
s32 func_002B38A0(void);
void func_002B4104(void);
void func_002B4B88(void);
void func_002B4D58(s32, s32, s32, s32, s32, s32, s32);
s32 func_002B4FA0(void);
void func_002B56A8(s32, s32);
void func_002B578C(s32, s32, s32);
void func_002B5AA8(s32, s32, s32, s32, s32, s32, s32, s32, s32);
s32 func_002B5D58(void);
void func_002B64AC(s32, s32, s32, s32, s32, s32, s32, s32, s32);
void func_002B6CD0(u8, s32, s32, s32, s32, s32, s32, s32, s32, s32);
void func_002B6E30(u8, s32, s32, s32);
s32 func_002B88C8(s16, s16);
void D_801707F4(void);
void D_8017230C(short a, s32 b, s32 c);
void D_80172394(void);
void D_801725B4(short a);
TimeStamp *D_8022EC34(u8 i);
s16 D_802394A0(s32 line);
void D_8023BD88(s32 a, s32 b);
void D_8023BC1C(s32 a);

static s32 func_002861C8(s32 *nesting, s32 cursor, s32 *stream, s32 value,
                  s32 skip, s32 scan_mode);
static s32 func_002861C8_scan(s32 *stream, s32 cursor, s32 nesting, s32 mode);
static s32 func_002864F8(s32 mask);

s32 func_00283DF0(void)
{
    if (g_cutscene_saved_script_stream == 0) {
        return g_cutscene_script_stream == 0;
    }
    return 1;
}

s32 func_00283E14(s32 index)
{
    s32 *table;
    s32 resource;
    s32 decoded_size;
    s32 *decoded;
    s32 tag;
    s32 adjusted_size;

    table = resource_alloc_tree_scan(resource_read_header_size(0x019A8804));
    resource_dma_read(table, 0x019A8804);
    resource = table[index];
    resource_free(table);

    table = resource_alloc_tree_scan(resource_read_header_size(resource));
    resource_dma_read(table, resource);
    decoded_size = (s32)func_8007A7E0((const u8 *)table);
    decoded = resource_alloc_tree_scan(decoded_size);
    boot_lzss_decompress((u8 *)decoded, (const u8 *)table);

    if (decoded_size >= 0) {
        adjusted_size = decoded_size;
    } else {
        adjusted_size = decoded_size + 3;
    }
    tag = decoded[(adjusted_size >> 2) - 1];
    resource_free(table);
    resource_free(decoded);

    if ((tag & 0xFF000000) != 0xFF000000) {
        return 0;
    }

    switch (tag & 0xFF) {
    case 1:
        *(s8 *)0x801976DA = 0x18;
        return -3;
    case 2:
        return -6;
    case 3:
        *(s8 *)0x801976DA = 0x18;
        return -5;
    case 4:
        *(s8 *)0x801976DA = 0x18;
        return -4;
    case 5:
        *(s8 *)0x801976DA = 0x18;
        return -7;
    case 6:
        *(s8 *)0x801976DA = 0x18;
        return -8;
    case 7:
        return -9;
    case 8:
        return -10;
    }
    return 0;
}

void cutscene_script_load(s32 selector, s32 continuation)
{
    u32 *table;
    u32 resource;
    u8 *compressed;
    u32 decoded_size;
    u32 word_count;
    u32 index;
    u32 *word;
    u32 mask;
    u32 tag;
    u16 *translations;
    u32 frame_padding[2];

    (void)frame_padding;

    if (continuation == 0) {
        table = func_8009DBB8(0, 0x019A8804);
        if (g_cutscene_script_stream != 0) {
            func_800712C4(g_cutscene_script_stream);
        }
        if (g_cutscene_saved_script_stream != 0) {
            func_800712C4(g_cutscene_saved_script_stream);
        }
        g_cutscene_saved_script_stream = 0;
    } else {
        if ((g_cutscene_saved_script_stream != 0) && (g_cutscene_script_stream != 0)) {
            func_800712C4(g_cutscene_script_stream);
        } else {
            D_8022A954 = g_cutscene_script_cursor;
            g_cutscene_saved_script_stream = g_cutscene_script_stream;
        }
        table = func_8009DBB8(0, 0x0189099E);
    }

    resource = table[selector];
    compressed = func_80070F30(func_8009DAF4(resource));
    func_8009DBB8(compressed, resource);
    decoded_size = func_8007A7E0(compressed);
    g_cutscene_script_stream = func_80070F30(decoded_size);
    func_8007A110((u8 *)g_cutscene_script_stream, compressed);
    func_800712C4(compressed);
    func_800712C4(table);

    word_count = decoded_size >> 2;
    index = 0;
    if (word_count != 0) {
        mask = ~0xFF;
        tag = 0x08880000;
        translations = D_80196F60;
        word = (u32 *)g_cutscene_script_stream;
        do {
            u32 value = *word;
            index++;
            if ((value & mask) == tag) {
                *word = translations[value & 0xFF];
            }
            word++;
        } while (index < word_count);
    }
    g_cutscene_script_cursor = 0;
}

void cutscene_script_clear(void)
{
    resource_free(g_cutscene_script_stream);
    g_cutscene_script_stream = 0;
    g_cutscene_script_cursor = 0;
}

void cutscene_script_free_all(void)
{
    resource_free(g_cutscene_script_stream);
    resource_free(g_cutscene_saved_script_stream);
    g_cutscene_script_stream = 0;
    g_cutscene_saved_script_stream = 0;
    g_cutscene_script_cursor = 0;
}

void cutscene_script_reload(int selector)
{
    resource_free(g_cutscene_script_stream);
    g_cutscene_script_stream = 0;
    cutscene_script_load(selector, 0);
}

void func_00284210(int selector)
{
    cutscene_script_load(selector, 1);
}

void cutscene_script_pop(void)
{
    s32 saved_cursor;
    s32 *saved_stream;

    resource_free(D_8022A958);
    saved_cursor = D_8022A954;
    saved_stream = D_8022A95C;
    D_8022A958 = 0;
    D_8022A950 = 0;
    D_8022A95C = 0;
    D_8022A950 = saved_cursor;
    D_8022A958 = saved_stream;
}

/* KMC keeps the scaled cursor as the left operand of the address addition. */
#define SCRIPT_WORDS(stream, cursor) ((s32 *)((cursor) * 4 + (s32)(stream)))

/* Each opcode consumes a variable number of words after the command. */
s32 func_00284288(void) {
    u16 code_choices[2];
    s32 *stream;
    s32 nesting;
    s32 stop_requested;
    s32 state_scan_mode;
    s32 variant_83_8b;
    s32 variant_45_ab;
    s16 args_3d;
    s16 value_bb;
    s32 command_result;
    s32 args_3f;
    s32 args_6b;
    s32 args_6c;
    s32 args_88;
    s32 args_8c;
    s32 args_9b;
    s32 args_a7;
    s32 value_aa;
    s32 next_stream_selector;
    s32 args_5;
    s32 args_6;
    s32 args_13;
    s32 args_1a;
    s32 args_29;
    void *from;
    s32 preset;
    s32 offset_33;
    void *to;
    s32 offset_47;
    void *value_80000009;
    s32 *previous_stream;
    s32 command;
    s32 first_45_ab;
    s32 args_59;
    s32 packed;
    s32 cursor_byte_offset;
    s32 second_45_ab;
    s32 cursor;
    s32 bits;
    s32 scan_mode;
    u8 value_83_8b;
    u8 stream_selector;
    s32 *args_bf;
    s32 *words;
    s32 *args_3b;
    s32 *args_3b_2;
    s32 *args_45;
    s32 *args_47;
    s32 *args_48;
    s32 *args_4a;
    s32 *args_4b;
    s32 *args_50;
    s32 *args_5f;
    s32 *args_64;
    s32 *args_69;
    s32 *args_6e;
    s32 *args_6f;
    s32 *args_70;
    s32 *args_71;
    s32 *args_7b;
    s32 *args_9c;
    s32 *args_9d;
    s32 *args_a6;
    s32 *args_ab;
    s32 *args_ae;
    u8 *state_b2;
    u8 *state_b3;
    s32 *args_b4;
    s32 *args_c2;
    s32 *args_80000009;
    s32 *args_5e;
    s32 *args_3;
    s32 *args_1b;
    s32 *args_26;
    s32 *args_2a;
    s32 *args_2c;
    s32 *args_33;
    s32 *args_3a;
    s32 *args_46;
    f32 *scene_fields;
    s32 *args_49;
    s32 *args_4d;
    s32 *args_62;
    s32 *args_63;
    s32 *args_76;
    u8 *dispatch_state;
    s32 *args_7;
    s32 *args_14;
    s32 *args_1e;
    stream = g_cutscene_script_stream;
    stream_selector = 0xFF;
    scan_mode = 0;
    cursor = g_cutscene_script_cursor;
    stop_requested = 0;
    state_scan_mode = 0;
    nesting = 0;
    for (; cursor <= 0x0FFFFFFE; cursor++) {
        cursor_byte_offset = cursor * 4;
        words = (s32 *)(cursor_byte_offset + (s32)stream);
        command = words[0];
        command_result = -0x64;
        switch (command) {
        default: break;
        case 0x0:
            stop_requested = 1;
            break;
        case 0x1:
            func_00283654();
            break;
        case 0x2:
            func_002836A4();
            break;
        case 0x3:
            { f32 x, y, z;
                args_3 = SCRIPT_WORDS(stream, cursor);
                x = (f32)args_3[5] / 1000.0f;
                y = (f32)args_3[6] / 1000.0f;
                z = (f32)args_3[7] / 1000.0f;
                func_002A08C0(
                args_3[1],
                args_3[2],
                args_3[3],
                args_3[4],
                x,
                y,
                z,
                args_3[8],
                0);
                cursor += 8;
                break;
            }
        case 0x5:
            args_5 = ((&stream[cursor])[1]);
            cursor += 1;
            cutscene_dialogue_close_window(args_5);
            break;
        case 0x6:
            args_6 = ((&stream[cursor])[1]);
            cursor += 1;
            cutscene_dialogue_resume_window(args_6);
            break;
        case 0x7:
            args_7 = SCRIPT_WORDS(stream, cursor);
            cursor += 7;
            cutscene_start_actor_motion(
                args_7[1],
                (f32) args_7[2] / 1000.0f,
                (f32) args_7[3] / 1000.0f,
                (f32) args_7[4] / 1000.0f,
                (f32) args_7[5] / 1000.0f,
                args_7[6],
                args_7[7]);
            break;
        case 0x8:
            if (D_8018FC19 == 0) {
                func_002B1028(
                    words[1],
                    words[2],
                    words[3]);
            }
            cursor += 3;
            break;
        case 0xD:
            scan_mode = 0;
            if (D_8018FC19 != 0) {
                break;
            }
            command_result = func_002B1014();
            break;
        case 0xF:
            scan_mode = 1;
            command_result = cutscene_actor_get_pose_opcode((&stream[cursor])[3]);
            break;
        case 0x10:
            scan_mode = 1;
            command_result = cutscene_dialogue_query_window(words[3]);
            break;
        case 0x11:
            scan_mode = 1;
            command_result = cutscene_actor_get_motion_remaining((&stream[cursor])[3]);
            break;
        case 0x12:
            break;
        case 0x13:
            args_13 = ((&stream[cursor])[1]);
            cursor += 1;
            cutscene_actor_free(args_13);
            break;
        case 0x14:
            args_14 = SCRIPT_WORDS(stream, cursor);
            cursor += 9;
            func_0029D790(
                args_14[1],
                args_14[2],
                args_14[3],
                args_14[4],
                (f32) args_14[5] / 1000.0f,
                (f32) args_14[6] / 1000.0f,
                (f32) args_14[7] / 1000.0f,
                (s32) ((u8 *)args_14)[35],
                (s32) ((u8 *)args_14)[39]);
            break;
        case 0x15:
            cursor += 5;
            func_0029C624(
                words[1],
                words[2],
                words[3],
                words[4],
                words[5]);
            break;
        case 0x16:
            scan_mode = 1;
            command_result = func_0029C92C((&stream[cursor])[3]);
            break;
        case 0x1A:
            args_1a = ((&stream[cursor])[1]);
            cursor += 1;
            func_002A053C(args_1a);
            break;
        case 0x1B:
            args_1b = SCRIPT_WORDS(stream, cursor);
            cursor += 6;
            cutscene_fade_start(
                args_1b[1],
                args_1b[2],
                args_1b[3],
                args_1b[4],
                args_1b[5],
                args_1b[6]);
            break;
        case 0x1C:
            if (D_8018FC19 == 0) {
                s32 *args = SCRIPT_WORDS(stream, cursor);
                func_002AF3EC(args[1], args[2]);
            }
            cursor += 2;
            break;
        case 0x1D:
            cursor += 2;
            cutscene_actor_set_scale(words[1], words[2]);
            break;
        case 0x1E:
            args_1e = SCRIPT_WORDS(stream, cursor);
            cursor += 9;
            func_0029BA80(
                args_1e[1],
                args_1e[2],
                args_1e[3],
                args_1e[4],
                args_1e[5],
                args_1e[6],
                args_1e[7],
                args_1e[8],
                args_1e[9]);
            break;
        case 0x1F:
            scan_mode = 1;
            command_result = func_0029BDC4((&stream[cursor])[3]);
            break;
            break;
        case 0x20:
            break;
        case 0x21:
            cursor += 3;
            break;
        case 0x22:
            cursor += 4;
            func_002A1610(
                words[1],
                (f32) words[2] / 1000.0f,
                (f32) words[3] / 1000.0f,
                (f32) words[4] / 1000.0f);
            break;
        case 0x25:
            scan_mode = 1;
            command_result = func_002A05DC(((&stream[cursor])[3])) & 0xFF;
            break;
        case 0x26:
            args_26 = SCRIPT_WORDS(stream, cursor);
            cursor += 4;
            func_002a3bc0(
                args_26[1],
                args_26[2],
                args_26[3],
                args_26[4]);
            break;
        case 0x27:
            scan_mode = 1;
            command_result = func_002a3efc((&stream[cursor])[3]);
            break;
        case 0x28:
            func_0029B78C((s32 *)((u8 *)stream + (cursor_byte_offset + 4)));
            cursor += 8;
            break;
        case 0x29:
            args_29 = ((&stream[cursor])[1]);
            cursor += 1;
            func_0029B9E0(args_29);
            break;
        case 0x2A:
            if (D_8018FC19 == 2) {
                args_2a = SCRIPT_WORDS(stream, cursor);
                cursor += 6;
                func_002A9364(
                    args_2a[1],
                    args_2a[2],
                    args_2a[6],
                    args_2a[3],
                    args_2a[4],
                    args_2a[5],
                    0,
                    0);
            } else {
                cursor += 6;
            }
            break;
        case 0x2B:
            if (D_8018FC19 != 2) {
                break;
            }
            scan_mode = 1;
            command_result = func_002A98C4((&stream[cursor])[1]);
            break;
        case 0x2C:
            if (D_8018FC19 == 2) {
                args_2c = SCRIPT_WORDS(stream, cursor);
                func_002A91E4(
                    (f32) args_2c[1] / 1000.0f,
                    (f32) args_2c[2] / 1000.0f,
                    (f32) args_2c[3] / 1000.0f,
                    (f32) args_2c[4] / 1000.0f,
                    args_2c[5]);
            }
            cursor += 5;
            break;
        case 0x2D:
            if (D_8018FC19 != 2) {
                break;
            }
            command_result = cutscene_camera_get_transform_remaining();
            scan_mode = 0;
            break;
        case 0x30:
            command_result = func_0029C19C();
            scan_mode = 0;
            break;
        case 0x33:
            { s32 duration, slot;
                offset_33 = cursor * 4;
                from = (u8 *)stream + (offset_33 + 4);
                args_33 = (s32 *)(offset_33 + (s32)stream);
                duration = args_33[7];
                slot = args_33[8];
                to = (u8 *)stream + (offset_33 + 0x10);
                func_0029C1B8(from, to, duration, slot);
                cursor += 8;
                break;
            }
        case 0x35:
            func_002AF6C0((u8 *)stream + (cursor * 4 + 4));
            cursor += 7;
            break;
        case 0x36:
            func_0029A4C0((s32 *)((u8 *)stream + (cursor * 4 + 4)));
            cursor += 7;
            break;
        case 0x39:
            cursor += 1;
            func_002AB508(words[1]);
            break;
        case 0x3A:
            args_3a = SCRIPT_WORDS(stream, cursor);
            cursor += 8;
            func_002B3494(
                args_3a[1],
                (f32) args_3a[2],
                (f32) args_3a[3],
                (f32) args_3a[4],
                (f32) args_3a[5],
                (f32) args_3a[6],
                args_3a[7],
                args_3a[8]);
            break;
        case 0x3B:
            if (D_8022A994 == 0) {
                args_3b = SCRIPT_WORDS(stream, cursor);
                cursor += 6;
                func_00290C50(
                    args_3b[1],
                    args_3b[2],
                    args_3b[3],
                    args_3b[4],
                    args_3b[5],
                    args_3b[6]);
            } else {
                args_3b_2 = SCRIPT_WORDS(stream, cursor);
                cursor += 6;
                func_002AD6D0(
                    args_3b_2[1],
                    args_3b_2[2],
                    args_3b_2[3],
                    args_3b_2[4],
                    args_3b_2[5],
                    args_3b_2[6]);
            }
            break;
        case 0x3C:
            if (D_8022A994 == 0) {
                command_result = func_002910DC() & 0xFF;
            } else {
                command_result = func_002ADA20();
            }
            scan_mode = 0;
            break;
        case 0x3D:
            args_3d = (((s16 *)(&stream[cursor]))[3]);
            cursor += 1;
            func_002AB2A8(args_3d);
            break;
        case 0x3E:
            command_result = (s16)func_002AB4DC();
            scan_mode = 0;
            break;
        case 0x3F:
            args_3f = ((&stream[cursor])[1]);
            cursor += 1;
            func_002AAC60(args_3f);
            break;
        case 0x40:
            command_result = func_002AD420();
            scan_mode = 0;
            break;
        case 0x45:
            args_45 = SCRIPT_WORDS(stream, cursor);
            first_45_ab = args_45[1];
            second_45_ab = args_45[2];
            variant_45_ab = 0;
            goto dispatch_45_ab;
        case 0x46:
            args_46 = SCRIPT_WORDS(stream, cursor);
            cursor += 9;
            func_0029A7C4(
                ((u8 *)args_46)[7],
                args_46[2],
                args_46[3],
                args_46[4],
                args_46[5],
                args_46[6],
                args_46[7],
                args_46[8],
                args_46[9]);
            break;
        case 0x47:
            if (D_8018FC19 == 2) {
                D_801D0768 = (f32) words[1];
                D_801D0718 = (f32) words[2];
                D_801D0814 = (f32) words[3];
            }
            offset_47 = cursor * 4;
            cursor += 3;
            scene_fields = (f32 *)g_cutscene_scene_manager;
            args_47 = (s32 *)(offset_47 + (s32)stream);
            scene_fields[1] = (f32) args_47[1];
            scene_fields[2] = (f32) args_47[2];
            scene_fields[3] = (f32) args_47[3];
            break;
        case 0x48:
            args_48 = SCRIPT_WORDS(stream, cursor);
            cursor += 2;
            cutscene_actor_set_alpha(args_48[1], args_48[2]);
            break;
        case 0x49:
            args_49 = SCRIPT_WORDS(stream, cursor);
            cursor += 9;
            func_002B5AA8(
                args_49[1],
                args_49[2],
                args_49[3],
                args_49[4],
                args_49[5],
                args_49[6],
                args_49[7],
                args_49[8],
                args_49[9]);
            break;
        case 0x4A:
            args_4a = SCRIPT_WORDS(stream, cursor);
            cursor += 3;
            func_002B578C(
                args_4a[1],
                args_4a[2],
                args_4a[3]);
            break;
        case 0x4B:
            args_4b = SCRIPT_WORDS(stream, cursor);
            cursor += 2;
            func_002B56A8(args_4b[1], args_4b[2]);
            break;
        case 0x4C:
            scan_mode = 1;
            command_result = func_002B57C4(words[3]);
            break;
        case 0x4D:
            args_4d = SCRIPT_WORDS(stream, cursor);
            cursor += 9;
            func_002B64AC(
                args_4d[1],
                args_4d[2],
                args_4d[3],
                args_4d[4],
                args_4d[5],
                args_4d[6],
                args_4d[7],
                args_4d[8],
                args_4d[9]);
            break;
        case 0x4E:
            command_result = func_002B5D58();
            scan_mode = 0;
            break;
        case 0x50:
            args_50 = SCRIPT_WORDS(stream, cursor);
            cursor += 3;
            func_002B3798(
                ((u8 *)args_50)[7],
                ((u8 *)args_50)[11],
                ((u8 *)args_50)[15]);
            break;
        case 0x54:
            command_result = func_002B38A0();
            scan_mode = 0;
            break;
        case 0x55:
            func_002B4104();
            break;
        case 0x56:
            state_scan_mode = 1;
            break;
        case 0x57:
            scan_mode = 1;
            command_result = func_002864F8((&stream[cursor])[3]);
            break;
        case 0x59:
            args_59 = ((&stream[cursor])[1]);
            g_cutscene_script_cursor = func_8022A428(args_59, stream);
            return 0;
        case 0x5C:
            cursor += 1;
            break;
        case 0x5D:
            /* Indexed call inputs let KMC hoist them above the fixed-global byte store. */
            D_8022A960 = (s8) words[3];
            cursor += 3;
            func_002B0D30(words[3], words[1]);
            func_002AE4DC();
            break;
        case 0x5E:
            args_5e = SCRIPT_WORDS(stream, cursor);
            cursor += 3;
            func_002B0E8C(
                args_5e[1],
                args_5e[2],
                args_5e[3]);
            break;
        case 0x5F:
            args_5f = SCRIPT_WORDS(stream, cursor);
            cursor += 6;
            func_002AF470(
                ((s16 *)args_5f)[3],
                ((s16 *)args_5f)[5],
                ((s16 *)args_5f)[7],
                ((s16 *)args_5f)[9],
                (s32) ((s16 *)args_5f)[11],
                (s32)((s16 *)args_5f)[13]);
            break;
        case 0x60:
            { s32 *args = SCRIPT_WORDS(stream, cursor);
                s32 index = args[1];
                s32 value = args[2];
                battle_pose_reset_state((struct Panel1F *)(D_801D07D0 + index * 0x64 + 0x14), value);
                cursor += 2;
            }
            break;
        case 0x61:
            cursor += 2;
            battle_pose_reset_state(
                (struct Panel1F *)(*(s32 *)((words[1] * 0xF8) + D_801D07D8) + 0x44),
                words[2]);
            break;
        case 0x62:
            args_62 = SCRIPT_WORDS(stream, cursor);
            preset = args_62[2];
            if (preset < 4 || (u32)(preset - 0x19) < 10U) {
                cursor += 2;
                func_002A6150(args_62[1], preset);
            } else {
                cursor += 2;
                cutscene_panel_open(args_62[1], preset);
            }
            break;
        case 0x63:
            args_63 = SCRIPT_WORDS(stream, cursor);
            cursor += 0xA;
            func_002B6CD0(
                ((u8 *)args_63)[7],
                args_63[2],
                args_63[3],
                args_63[4],
                args_63[5],
                args_63[6],
                args_63[7],
                args_63[8],
                args_63[9],
                args_63[10]);
            break;
        case 0x64:
            args_64 = SCRIPT_WORDS(stream, cursor);
            cursor += 4;
            func_002B6E30(
                ((u8 *)args_64)[7],
                args_64[2],
                args_64[3],
                args_64[4]);
            break;
        case 0x65:
            scan_mode = 1;
            command_result = func_002B6EDC((&stream[cursor])[3]);
            break;
        case 0x66:
            cursor += 1;
            func_0029AC44(words[1]);
            break;
        case 0x69:
            args_69 = SCRIPT_WORDS(stream, cursor);
            cursor += 3;
            func_0029DEC8(
                args_69[1],
                (f32) args_69[2] / 1000.0f,
                args_69[3]);
            break;
        case 0x6A:
            scan_mode = 1;
            func_00283740();
            command_result = cutscene_panel_get_status((&stream[cursor])[3]);
            break;
        case 0x6B:
            args_6b = ((&stream[cursor])[1]);
            cursor += 1;
            cutscene_panel_free_slot(args_6b);
            break;
        case 0x6C:
            args_6c = ((&stream[cursor])[1]);
            cursor += 1;
            cutscene_edges_init(args_6c);
            break;
        case 0x6D:
            func_002B4B88();
            break;
        case 0x6E:
            args_6e = SCRIPT_WORDS(stream, cursor);
            cursor += 3;
            cutscene_sound_handle_request(
                args_6e[1],
                args_6e[2],
                args_6e[3]);
            break;
        case 0x6F:
            args_6f = SCRIPT_WORDS(stream, cursor);
            cursor += 2;
            func_002831E0(args_6f[1], args_6f[2]);
            break;
        case 0x70:
            args_70 = SCRIPT_WORDS(stream, cursor);
            cursor += 2;
            func_002834C4(args_70[1], args_70[2]);
            break;
        case 0x71:
            args_71 = SCRIPT_WORDS(stream, cursor);
            cursor += 4;
            func_00283564(
                args_71[1],
                args_71[2],
                args_71[3],
                args_71[4]);
            break;
        case 0x73:
            func_0029AF24();
            break;
        case 0x75:
            func_002AF5C4();
            break;
        case 0x76:
            args_76 = SCRIPT_WORDS(stream, cursor);
            cursor += 7;
            func_002B4D58(
                args_76[1],
                args_76[2],
                args_76[3],
                args_76[4],
                args_76[5],
                args_76[6],
                args_76[7]);
            break;
        case 0x77:
            command_result = func_002B4FA0();
            scan_mode = 0;
            break;
        case 0x7B:
            args_7b = SCRIPT_WORDS(stream, cursor);
            cursor += 4;
            func_0029A59C(
                args_7b[1],
                args_7b[2],
                args_7b[3],
                args_7b[4]);
            break;
        case 0x7C:
            cursor += 1;
            g_cutscene_scene_manager->layer_1CB0 = (s8) words[1];
            break;
        case 0x7D:
            cutscene_fade_stop();
            D_8022A998 = 1;
            return 0;
        case 0x7E:
            cutscene_fade_stop();
            break;
        case 0x7F:
            command_result = cutscene_fade_get_remaining();
            scan_mode = 0;
            break;
        case 0x80:
            { s16 *record = g_cutscene_scene_manager->grid;
                u8 value = *(u8 *)(cursor * 4 + (s32)stream + 7);
                cursor++;
                record[2] = value;
                func_002A2C78();
            }
            break;
        case 0x82:
            func_0028B264();
            g_cutscene_panel_params->field66 = 1;
            break;
        case 0x83:
            value_83_8b = (((u8 *)(&stream[cursor]))[7]);
            variant_83_8b = 0;
            goto dispatch_83_8b;
        case 0x84:
            func_00019e10();
            func_00019fc0();
            break;
        case 0x85:
            func_0001a050();
            break;
        case 0x86:
            func_0028B348();
            g_cutscene_panel_params->field66 = 0;
            break;
        case 0x87:
            command_result = func_002907F8();
            scan_mode = 0;
            break;
        case 0x88:
            args_88 = ((&stream[cursor])[1]);
            cursor += 1;
            func_002907E8(args_88);
            break;
        case 0x8B:
            value_83_8b = (((u8 *)(&stream[cursor]))[7]);
            variant_83_8b = 1;
        dispatch_83_8b:
            cursor += 1;
            func_00299CA8(value_83_8b, variant_83_8b);
            break;
        case 0x8C:
            args_8c = ((&stream[cursor])[1]);
            cursor += 1;
            func_00290810(args_8c);
            break;
        case 0x8D:
            cursor += 1;
            break;
        case 0x8F:
            scan_mode = 1;
            command_result = event_flag_test(
                (s16) (((&stream[cursor])[3]) + 0xAA));
            break;
        case 0x90:
            scan_mode = 1;
            command_result = func_002AC700((&stream[cursor])[3]);
            break;
        case 0x92:
            if (D_8018FC19 == 2) {
                s32 *args = SCRIPT_WORDS(stream, cursor);
                func_002AC84C(args[1], args[2]);
            }
            cursor += 2;
            break;
        case 0x94:
            cursor += 1;
            if (D_8018FC19 != 2) {
                break;
            }
            func_0028F918(((u8 *)words)[7]);
            break;
        case 0x95:
            if (D_8018FC19 == 2) {
                s32 *args = SCRIPT_WORDS(stream, cursor);
                func_002AC948(args[1], args[2] - 1);
            }
            /* Fall through: this command consumes the same two-word tail. */
        case 0x8E:
            cursor += 2;
            break;
        case 0x96:
            if (D_8018FC19 == 2) {
                func_002ACF08(*(s32 *)(cursor * 4 + (s32)stream + 4));
            }
            cursor++;
            break;
        case 0x97:
            func_00283B30();
            break;
        case 0x99:
            stream_selector = (((u8 *)(&stream[cursor]))[7]);
            cursor += 1;
            break;
        case 0x9A:
            stream_selector = 0xFE;
            break;
        case 0x9B:
            args_9b = ((&stream[cursor])[1]);
            cursor += 1;
            func_002B19D8(args_9b);
            break;
        case 0x9C:
            args_9c = SCRIPT_WORDS(stream, cursor);
            cursor += 2;
            func_002B20C4(args_9c[1], args_9c[2]);
            break;
        case 0x9D:
            args_9d = SCRIPT_WORDS(stream, cursor);
            cursor += 2;
            func_0029C5A0(args_9d[1], args_9d[2]);
            break;
        case 0xA1:
            scan_mode = 1;
            command_result = func_002ABF64((&stream[cursor])[3]);
            break;
        case 0xA4:
            cursor += 1;
            func_002ACFD8(words[1]);
            break;
        case 0xA5:
            command_result = func_002AD420();
            scan_mode = 0;
            break;
        case 0xA6:
            args_a6 = SCRIPT_WORDS(stream, cursor);
            cursor += 2;
            func_002AD434(args_a6[1], args_a6[2]);
            break;
        case 0xA7:
            args_a7 = ((&stream[cursor])[1]);
            cursor += 1;
            func_0029BDF8(args_a7);
            break;
        case 0xA9:
            func_002ADA80();
            break;
        case 0xAA:
            code_choices[0] = 0x1009;
            code_choices[1] = 0x1005;
            value_aa = (s32)g_cutscene_scene_manager->field_0000;
            if (value_aa != 0) {
                func_0026285C((void *)value_aa, code_choices[words[1]]);
            }
            cursor += 1;
            break;
        case 0xAB:
            args_ab = SCRIPT_WORDS(stream, cursor);
            first_45_ab = args_ab[1];
            second_45_ab = args_ab[2];
            variant_45_ab = 1;
        dispatch_45_ab:
            cursor += 2;
            func_002ABB3C(first_45_ab, second_45_ab, variant_45_ab);
            break;
        case 0xAE:
            args_ae = SCRIPT_WORDS(stream, cursor);
            cursor += 2;
            func_00298914(args_ae[1], args_ae[2]);
            break;
        case 0xAF:
            func_00289D04();
            break;
        case 0xB0:
            func_00289D24();
            break;
        case 0xB1:
            command_result = func_00289E88() & 0xFF;
            scan_mode = 0;
            break;
        case 0xB2:
            state_b2 = g_cutscene_dispatch_state;
            if (state_b2 != 0) {
                state_b2[0x840] = 1;
            }
            break;
        case 0xB3:
            state_b3 = g_cutscene_dispatch_state;
            if (state_b3 != 0) {
                state_b3[0x840] = 0;
            }
            break;
        case 0xB4:
            args_b4 = SCRIPT_WORDS(stream, cursor);
            cursor += 4;
            cutscene_audio_envelope_start(
                args_b4[1],
                args_b4[2],
                args_b4[3],
                args_b4[4]);
            break;
        case 0xB5:
            if (D_800E8100 & 0x8000) {
                D_8022A990 = ((&stream[cursor])[2]) + 1;
            }
            /* fall through */
        case 0xE:
            command_result = func_00283694();
            scan_mode = 0;
            break;
        case 0xB6:
            if (D_8018F1A4 == 0) {
                chaos_frame_adjust((s8) ((u8 *)words)[7]);
            }
            cursor += 1;
            break;
        case 0xB7:
            func_0028b088();
            g_cutscene_panel_params->field66 = 2;
            break;
        case 0xB8:
            func_0028B218();
            g_cutscene_panel_params->field66 = 1;
            break;
        case 0xBB:
            { s32 next_id;
                story_event_reload_programs();
                story_event_resume_dispatch();
                story_event_free_programs();
                value_bb = D_8018F1A0 & 0x3FFF;
                D_8022A994 = value_bb;
                D_8022AC80 = func_00283E14(value_bb);
                next_id = (s32) D_8022A994;
                resource_free(g_cutscene_script_stream);
                g_cutscene_script_stream = 0;
                cutscene_script_load(next_id, 0);
                return 0;
            }
        case 0xBC:
            scan_mode = 0;
            { u32 range_value = g_stage_clock_hour - 6;
                command_result = range_value < 0xCU; }
            break;
        case 0xBD:
            scan_mode = 0;
            command_result = D_8018F1A4 != 0;
            break;
        case 0xBE:
            command_result = (g_chaos_frame / 34) & 0xFF;
            if (command_result >= 3) {
                command_result = 2;
            }
            scan_mode = 0;
            break;
        case 0xBF:
            args_bf = SCRIPT_WORDS(stream, cursor);
            packed = args_bf[11];
            bits = 0;
            if (packed == -1) {
                packed = func_0029FF74(args_bf[4]);
            }
            if (args_bf[12] == 1) {
                packed = -packed;
            }
            if (args_bf[9] == 1) {
                bits = 1;
            }
            if (args_bf[10] == 1) {
                bits |= 2;
            }
            cursor += 0xD;
            func_002A0088(
                args_bf[1],
                args_bf[3],
                args_bf[5],
                args_bf[6],
                args_bf[8],
                args_bf[4],
                bits & 0xFF,
                args_bf[2],
                args_bf[13],
                packed);
            break;
        case 0xC2:
            args_c2 = SCRIPT_WORDS(stream, cursor);
            cursor += 2;
            func_002B88C8(((s16 *)args_c2)[3], ((s16 *)args_c2)[5]);
            break;
        case 0xC3:
            { u8 i = 0;
                u8 *row = (u8 *)(D_801D06F4 + D_801CEAB0 * 6);
                do {
                    row[i] = 0;
                    i++;
                } while (i < 6);
            }
            break;
        case 0x80000000:
            next_stream_selector = stream_selector & 0xFF;
            if (stop_requested == 1) {
                g_cutscene_script_cursor = cursor + 1;
            }
            if (next_stream_selector == 0xFE) {
                resource_free(g_cutscene_script_stream);
                { s32 previous_cursor = D_8022A954;
                    previous_stream = g_cutscene_saved_script_stream;
                    g_cutscene_script_stream = 0;
                    g_cutscene_script_cursor = 0;
                    g_cutscene_saved_script_stream = 0;
                    g_cutscene_script_cursor = previous_cursor;
                    g_cutscene_script_stream = previous_stream;
                }
            } else if (next_stream_selector != 0xFF) {
                cutscene_script_load(next_stream_selector, 1);
                cursor = -1;
                stream = g_cutscene_script_stream;
                stream_selector = 0xFF;
                continue;
            }
            dispatch_state = g_cutscene_dispatch_state;
            if (dispatch_state == 0) {
                return 0;
            }
            if (dispatch_state[0x840] != 2) {
                return 0;
            }
            dispatch_state[0x840] = 0U;
            g_cutscene_script_cursor = func_8022A428(0x3039, stream);
            return 0;
        case 0x80000001:
            return -1;
            /* Its default behavior also supplies a node in KMC's balanced switch tree. */
        case 0x80000002:
            break;
        case 0x80000003:
            { s32 next_id = words[1];
                resource_free(g_cutscene_script_stream);
                g_cutscene_script_stream = 0;
                cutscene_script_load(next_id, 0);
                return 0;
            }
        case 0x80000004:
            cursor += 1;
            break;
        case 0x80000005:
            if (stream[cursor + 1] == 0x70) {
                u8 value = D_8022A99A;
                if (value >= 3) {
                    D_8022A99A = value - 1;
                }
            }
            cursor++;
            break;
        case 0x80000006:
            if (D_8018FC19 == 2) {
                func_002ABFD4(*(s32 *)(cursor * 4 + (s32)stream + 4));
            } else {
                s32 *args = SCRIPT_WORDS(stream, cursor);
                D_8022A960 = (s8)args[1];
                func_002B0D30(args[1], 0);
                func_002AE4DC();
            }
            cursor++;
            break;
        case 0x80000007:
            cursor += 1;
            break;
        case 0x80000008:
            cursor += 2;
            func_002A44EC(((u8 *)words)[7], ((u16 *)words)[5]);
            break;
        case 0x80000009:
            if (D_801CFC70 == -1) {
                cutscene_init_descriptor_12_once();
            }
            args_80000009 = SCRIPT_WORDS(stream, cursor);
            cursor += 4;
            value_80000009 = func_002A7010(
                args_80000009[1],
                (f32) args_80000009[2] / 1000.0f,
                (f32) args_80000009[3] / 1000.0f,
                (f32) args_80000009[4] / 1000.0f);
            D_801CFC70 = 2;
            g_cutscene_scene_manager->field_0000 = (u32)value_80000009;
            break;
        case 0x8000000A:
            if (D_801CFC70 == -1) {
                cutscene_init_descriptor_12_once();
            }
            func_0029BEF4(*(s32 *)(cursor * 4 + (s32)stream + 4),
            (u8 *)stream + (cursor * 4 + 8));
            cursor += 5;
        }
        if (command_result != -0x64) {
            cursor = func_002861C8(&nesting, cursor, stream, command_result, scan_mode, state_scan_mode);
        }
    }
    return 0;
}

static s32 func_002861C8(s32 *nesting, s32 cursor, s32 *stream, s32 value,
                  s32 skip, s32 scan_mode)
{
    s32 matched;
    s32 advance;

    *nesting += 1;
    matched = 0;

    switch ((u32)stream[cursor + 1]) {
    case 0:
        if (value == stream[cursor + 2]) {
            matched = 1;
        }
        break;
    case 1:
        if (value != stream[cursor + 2]) {
            matched = 1;
        }
        break;
    case 2:
        if (value >= stream[cursor + 2]) {
            matched = 1;
        }
        break;
    case 3:
        if (stream[cursor + 2] >= value) {
            matched = 1;
        }
        break;
    case 4:
        if (stream[cursor + 2] < value) {
            matched = 1;
        }
        break;
    case 5:
        if (value < stream[cursor + 2]) {
            matched = 1;
        }
        break;
    }

    if (matched != 0) {
        advance = skip + 2;
        return cursor + advance;
    }
    {
        s32 result;

        result = func_002861C8_scan(stream, cursor + 2, *nesting, scan_mode);
        *nesting -= 1;
        return result;
    }
}

static s32 func_002861C8_scan(s32 *stream, s32 cursor, s32 nesting, s32 mode)
{
    s32 *outer;
    s32 outer_marker;
    s32 limit;
    s32 backward_marker;
    s32 offset;
    s32 current;
    s32 found;

    found = 0;
    if (mode == 1) {
        current = cursor;
        if (current <= 0x0FFFFFFE) {
            s32 *address;

            nesting = (s32)0x80000002;
            cursor = 0x0FFFFFFE;
            address = SCRIPT_WORDS(stream, current);
            stream = address;
loop_forward:
            if (*stream != nesting) {
                current += 1;
                stream += 1;
                if (current > cursor) {
                    return -1;
                }
                goto loop_forward;
            }
            return current;
        }
        return -1;
    }

    current = cursor;
    if (current <= 0x0FFFFFFE) {
        outer_marker = (s32)0x80000000;
        limit = (s32)0x80000002;
        backward_marker = 0x0FFFFFFE;
        outer = SCRIPT_WORDS(stream, current);
        do {
            offset = current * 4;
            if (*outer == outer_marker) {
                if (cursor < current) {
                    s32 *address;

                    address = (s32 *)(offset + (s32)stream);
                    stream = address;
                    while (1) {
                        if ((*stream == limit) && (++found, nesting == found)) {
                            return current;
                        }
                        current -= 1;
                        stream -= 1;
                        if (cursor >= current) {
                            return -1;
                        }
                    }
                }
                return -1;
            }
            current += 1;
            outer += 1;
            if (current > backward_marker) {
                return -1;
            }
        } while (1);
    }
    return -1;
}

static s32 func_002861C8_find(s32 value, s32 *stream)
{
    s32 cursor;

    cursor = 0;
    do {
        if ((stream[0] == (s32)0x80000005) && (stream[1] == value)) {
            return cursor;
        }
        cursor += 1;
        stream += 1;
    } while (cursor <= 0x0FFFFFFE);
    return 0;
}

s32 func_00286444(void) {
    f32 x = 0.0f;
    f32 y = x;
    if (D_800C47F0 != ((void *)0)) {
        if ((u8)(D_800C47F0[2] + 4) >= 9) {
            x = D_800C47F0[2] / 16.0f;
        }
        if ((u8)(D_800C47F0[3] + 4) >= 9) {
            y = D_800C47F0[3] / 16.0f;
        }
    }
    return (x + y) != 0.0;
}

static s32 func_002864F8(s32 mask) {
    s32 r;
    if (mask) {
        r = (D_800C4B28 & mask) == 0;
    } else {
        r = D_800C4B28;
    }
    return r;
}

void func_00286524(void) {
    cutscene_script_load(2, 1);
}

void func_00286544(void) {
    u8 *e;
    D_8018F1A4 = D_80197778;
    *(s32 *)D_80197778 = g_cutscene_script_cursor;
    memcpy_aligned(D_80197778 + 0x44, &g_cutscene_panel_params->field18, 6);
    memcpy_aligned(D_80197778 + 0x4A, g_cutscene_panel_params->pad1E, 6);
    memcpy_aligned(D_80197778 + 4, g_cutscene_panel_params->field24, 0x40);
    e = (u8 *)D_8022EC34(D_802394A0(g_cutscene_panel_params->field1C));
    D_801936A8 = 0x42;
    D_801725B4(-1);
    D_80172394();
    D_8017230C(1, 0, *e);
    D_801707F4();
    cutscene_script_load(3, 1);
}

void func_00286620(void) {
    g_cutscene_script_cursor = *(s32 *)D_80197778;
    memcpy_aligned(&g_cutscene_panel_params->field18, D_80197778 + 0x44, 6);
    memcpy_aligned(g_cutscene_panel_params->pad1E, D_80197778 + 0x4A, 6);
    memcpy_aligned(g_cutscene_panel_params->field24, D_80197778 + 4, 0x40);
    D_8023BD88(10, 0x11);
    D_8023BC1C(10);
    D_8023BD88(11, 0x12);
    D_8023BC1C(11);
    D_8018F1A4 = 0;
    g_cutscene_panel_params->field64 = 1;
    cutscene_script_load(4, 1);
}
