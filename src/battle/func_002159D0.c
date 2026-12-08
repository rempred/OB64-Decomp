#include "common/bcopy.h"
#include "common/types.h"

void func_00208DC8(void *channel, s32 request);
s32 func_0020BF7C(void);
s32 func_0020BF8C(void);
s32 func_0020F80C(void);
void battle_roster_write_back_members(void);
u32 func_0021C970(u32 offset);
void func_801EFAAC(void);
void *func_80070F30(u32 size);
void *func_800712C4(void *pointer);

extern u8 *g_battle_scene_context;
extern u8 *g_battle_command_stream;
extern u8 D_800EB1F0[];
extern u8 D_801E5C70[];

void func_002159D0(void)
{
    s32 cmd_offset;
    s32 selected_offset;
    s32 type_38;
    s32 type_41;
    s32 type_16;
    s32 cmd_type;
    u8 loop_type;
    u8 saved_stream_byte;
    void *cmd_entry;
    void *allocation;
    void *snapshot;
    void *stream_ptr;
    void *stream_base;
    void *size_entry;
    void *selected_stream;
    void *scene_ctx;
    u8 *first_marker_ptr;
    u8 *second_marker_ptr;

    selected_offset = -1;
    if (*(s32 *)(g_battle_command_stream + 0x814) != 0) {
        goto block_2;
    }
    allocation = func_80070F30(0x6094);
    /* Keep the clear as a word-array element for KMC memory classification.
     * Loading the copy owner directly here avoids an intervening store between
     * its temporary load and argument move. The allocator still runs first.
     */
    ((s32 *)g_battle_command_stream)[0x205] = 0;
    func_00023460(g_battle_scene_context, snapshot = allocation, 0x6094);
    saved_stream_byte = g_battle_command_stream[0x82E];
    func_801EFAAC();
    g_battle_command_stream[0x82E] = saved_stream_byte;
    func_00023460(snapshot + 0x1C4, g_battle_scene_context + 0x1C4, 0x1360);
    func_00023460(snapshot + 0x1524, g_battle_scene_context + 0x1524, 0x3C00);
    func_00023460(snapshot + 0x5124, g_battle_scene_context + 0x5124, 0x19C);
    func_00023460(snapshot + 0x52C0, g_battle_scene_context + 0x52C0, 0x400);
    *(s32 *)(g_battle_scene_context + 0x56C0) = *(s32 *)((s8 *)snapshot + 0x56C0);
    func_800712C4(snapshot);
    battle_roster_write_back_members();
block_2:
    if (func_0020F80C() != 0) {
        goto block_24;
    }
    cmd_offset = *(s32 *)(g_battle_command_stream + 0x810);
    if (cmd_offset < 0) {
        goto block_24;
    }
    type_38 = 0x38;
    type_16 = 0x16;
    type_41 = 0x41;
loop_5:
    stream_base = g_battle_command_stream;
    cmd_entry = stream_base + cmd_offset;
    cmd_type = *(u8 *)((s8 *)cmd_entry + 0x10);
    if (*(u8 *)((s8 *)stream_base + 0x819) <
        *(u8 *)((s8 *)cmd_entry + 0x11)) {
        goto block_7;
    }
    selected_offset = -1;
    goto block_23;
block_7:
    if (selected_offset >= 0) {
        goto block_9;
    }
    selected_offset = cmd_offset;
    goto block_11;
block_9:
block_11:
    if (cmd_type == type_38) {
        goto block_23;
    }
    if (cmd_type < 0x39U) {
        if (cmd_type == type_16) {
            goto block_store_type_38;
        }
    } else {
        loop_type = (u8)cmd_type;
        for (;;) {
            if (loop_type != type_41) {
                goto block_20;
            }
            goto block_23;
        }
    }
    goto block_20;
block_store_type_38:
    *(u8 *)((s8 *)cmd_entry + 0x10) = type_38;
    goto block_19;
block_19:
    size_entry = g_battle_command_stream + cmd_offset;
    *(u8 *)((s8 *)size_entry + 0x13) =
        (u8)(*(u8 *)((s8 *)size_entry + 0x13) + 4);
    goto block_23;
block_20:
    if (D_801E5C70[cmd_type] != 3) {
        goto block_22;
    }
    *(s8 *)(g_battle_command_stream + cmd_offset + 0x10) = 0x1E;
    goto block_23;
block_22:
    {
        void *field_ptr;

        *(s8 *)(g_battle_command_stream + cmd_offset + 0x10) = type_38;
        field_ptr = g_battle_command_stream;
        field_ptr += cmd_offset;
        *(u8 *)((s8 *)field_ptr + 0x13) = D_801E5C70[cmd_type];
    }
block_23:
    cmd_offset = (s32)func_0021C970((u32)cmd_offset);
    if (cmd_offset >= 0) {
        goto loop_5;
    }
block_24:
    if (selected_offset < 0) {
        goto block_28;
    }
    *(s8 *)(g_battle_command_stream + selected_offset + 0x10) = 0x41;
    stream_ptr = g_battle_command_stream;
    *(u8 *)((s8 *)(stream_ptr + selected_offset) + 0x11) =
        *(u8 *)((s8 *)stream_ptr + 0x819);
    selected_stream = g_battle_command_stream;
    {
        s32 selected;

        selected = *(s32 *)((s8 *)selected_stream + 0x810);
        if (selected == selected_offset) {
            stream_ptr = selected_stream + selected_offset;
            goto block_27;
        }
        stream_ptr = selected_stream + selected_offset;
        *(s8 *)((s8 *)stream_ptr + 0x12) = 0;
    }
block_27:
    first_marker_ptr = g_battle_scene_context;
    first_marker_ptr += *(u8 *)((s8 *)first_marker_ptr + 0x6072);
    *(s8 *)((s8 *)first_marker_ptr + 0x606E) = 2;
    goto block_after_marker;
block_28:
    if (func_0020BF7C() != 0) {
        goto block_30;
    }
    if (func_0020BF8C() == 0) {
        goto block_33;
    }
block_30:
    scene_ctx = g_battle_scene_context;
    if (*(u8 *)((s8 *)scene_ctx + 0x6086) != 0) {
        goto block_33;
    }
    second_marker_ptr = scene_ctx + *(u8 *)((s8 *)scene_ctx + 0x6072);
    *(s8 *)((s8 *)second_marker_ptr + 0x606E) = 9;
block_after_marker:
    g_battle_scene_context[0x6073] = 0;
    func_00208DC8(D_800EB1F0, 0);
    g_battle_scene_context[0x608C] = 1;
    return;
block_33:
    g_battle_scene_context[0x606E] = 0;
    g_battle_scene_context[0x6072] = 0;
    g_battle_scene_context[0x608C] = 0;
    return;
}
