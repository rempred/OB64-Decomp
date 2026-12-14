/*
 * Draw the selected squad leader's class sprite and name in the shop.
 * Use the panel's dialogue selector to fetch the opening lines.
 */
#include "game/cutscene_panels.h"

typedef struct { u32 w0, w1; } ShopGfx;
extern u32 *g_display_list_cursor;
extern u16 *D_8021A134;
extern void *D_8021A130;
extern s32 D_801F3658;
extern u8 D_801971F2[][25], g_player_character_records[][56];
extern u8 D_80219DB8[], D_80219C28[][2];
extern void *D_80219C5C[];
extern void func_000523b4(int);
extern void stage_map_load_palette_256(u32 pal);
extern void stage_map_draw_icon(s32 x, s32 y, s32 size);
extern void stage_map_draw_panel_border(s32 x0, s32 y0, s32 x1, s32 y1);
extern void bzero(void *, int);
extern int sprintf(char *buffer, const char *format, ...);
extern void func_0004ef34(void *text, s32 x, s32 y);

#define COMMAND(a,b) { \
    ShopGfx *g = (ShopGfx *)g_display_list_cursor; \
    g_display_list_cursor = (u32 *)(g + 1); \
    g->w0 = (u32)(a); g->w1 = (u32)(b); \
}

void func_0019AB44(Panel *window, s32 slot)
{
    s32 x, y, inner_x, inner_y;
    s32 count, start, index, line_y;
    u32 sync;
    /* Stack capacity reconstructed from the complete framed owner; the
     * observed initialization call consumes 33 bytes. */
    char buffer[50];
    u32 slot_word = ((u32)slot << 1) + (u32)window;
    if (*(s16 *)(slot_word + 0x18) == 0) {
        return;
    }
    x = window->field2C;
    y = window->field30;
    /* Capture this opcode only after the coordinate reads. The pinned
     * compiler then preserves the retail saved-register and load order. */
    sync = 0xE7000000;
    {
        ShopGfx *g = (ShopGfx *)g_display_list_cursor;
        s32 value;
        g->w0 = sync;
        g->w1 = 0;
        value = *(s16 *)(slot_word + 0x18);
        g_display_list_cursor = (u32 *)(g + 1);
        inner_x = x + 6;
        func_000523b4(value);
    }
    COMMAND(0xE3001001, 0x8000);
    stage_map_load_palette_256((u32)D_8021A134);
    inner_y = y + 6;
    COMMAND(0xD7000002, 0x80008000);
    COMMAND(0xFD500000, D_8021A130);
    COMMAND(0xF5500000, 0x07000000);
    COMMAND(0xE6000000, 0);
    COMMAND(0xF3000000, 0x073BF19A);
    COMMAND(sync, 0);
    COMMAND(0xF5480A00, 0);
    COMMAND(0xF2000000, 0x0009C0BC);
    stage_map_draw_icon(inner_x, inner_y, 28);
    stage_map_draw_panel_border(inner_x, inner_y, x + 46, y + 54);
    bzero(buffer, 33);
    sprintf(buffer, (const char *)D_80219DB8,
                 (const char *)g_player_character_records[D_801971F2[D_801F3658][0]]);
    func_0004ef34(buffer, x + 52, inner_y);
    count = D_80219C28[(s8)window->field22][1];
    start = D_80219C28[(s8)window->field22][0];
    index = 0;
    if (count != 0) {
        /* Retain the stable table base before initializing the line offset. */
        void **texts = D_80219C5C;
        line_y = 22;
        do {
            func_0004ef34(texts[start + index], x + 52, y + line_y);
            line_y += 16;
            index++;
        } while (index < count);
    }
}






