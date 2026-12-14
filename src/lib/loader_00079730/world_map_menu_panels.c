/*
 * World map panel callbacks. Each panel supplies its origin and index selects the alpha
 * used for drawing. Loader79730State at D_80197AF8 holds the visible commands, save
 * summaries and scrolling selections. The controller handles input and purchases.
 *
 * When adjusting a menu, keep its row spacing, cursor offsets and visible count together.
 * Command art uses command IDs, options use LoaderOption descriptors, and the battle list
 * follows the controller's ordered squad indices.
 */

#include "common/bcopy.h"
#include "common/ob64_runtime_strings.h"
#include "game/army_records.h"
#include "game/boot_display_frame_buffers.h"
#include "game/character_record.h"
#include "game/cold_boot_loader_79730.h"
#include "game/cold_boot_loader_options.h"
#include "game/cold_boot_loader_panels.h"
#include "game/combat_draw_commands.h"
#include "game/cutscene_panels.h"
#include "game/scenario_loader_draw.h"

typedef struct { s32 cms, cmt, mask_s, mask_t; } TileMode;

/* The summary starts with three label fields. Time begins at byte 4 and text at byte 8. */
typedef struct LoaderSaveRowTag {
    u8 label, number, location, pad03;
    u16 hours;
    u8 minutes, seconds;
    char text[1];
} LoaderSaveRow;

extern const char D_801A81A0[4];

static const char s_label_801A69D0[16] = "\016Castro Canyon\017";
static const char s_label_801A69E0[20] = "\016Zenobian Border\017";
static const char s_label_801A69F4[16] = "\016Crenel Canyon\017";
static const char s_label_801A6A04[16] = "\016Volmus Mine\017";
static const char s_label_801A6A14[16] = "\016Volmus Mine\017";
static const char s_label_801A6A24[16] = "\016Tenne Plains\017";
static const char s_label_801A6A34[8] = "\016Alba\017";
static const char s_label_801A6A3C[32] = "\016Dardunnelles,\0204the Crossroads\017";
static const char s_label_801A6A5C[20] = "\016Gunther Piedmont\017";
static const char s_label_801A6A70[12] = "\016Mylesia\017";
static const char s_label_801A6A7C[16] = "\016Gules Hills\017";
static const char s_label_801A6A8C[20] = "\016Tremos Mountains\017";
static const char s_label_801A6AA0[16] = "\016Fair Heights\017";
static const char s_label_801A6AB0[20] = "\016Temple of Berthe\017";
static const char s_label_801A6AC4[36] = "\016Capitrium,\0204the Land of Advent\017";
static const char s_label_801A6AE8[32] = "\016Celesis,\0204the Eastern Church\017";
static const char s_label_801A6B08[20] = "\016Tremos Mountains\017";
static const char s_label_801A6B1C[20] = "\016Sable Lowlands\017";
static const char s_label_801A6B30[20] = "\016Audvera Heights\017";
static const char s_label_801A6B44[28] = "\016The Highland\0204of Soathon\017";
static const char s_label_801A6B60[16] = "\016Mount Ithaca\017";
static const char s_label_801A6B70[16] = "\016Azure Plains\017";
static const char s_label_801A6B80[12] = "\016Wentinus\017";
static const char s_label_801A6B8C[20] = "\016Mount Keryoleth\017";
static const char s_label_801A6BA0[28] = "\016Tybell,\0204the Wicked Land\017";
static const char s_label_801A6BBC[24] = "\016The Tundra\0204of Argent\017";
static const char s_label_801A6BD4[16] = "\016Vert Plateau\017";
static const char s_label_801A6BE4[16] = "\016Aurua Plains\017";
static const char s_label_801A6BF4[12] = "\016Barpheth\017";
static const char s_label_801A6C00[12] = "\016Latium\017";
static const char s_label_801A6C0C[20] = "\016The Blue Basilica\017";
static const char s_label_801A6C20[28] = "\016Ptia,\0204the Secluded Land\017";
static const char s_label_801A6C3C[12] = "\016Romulus\017";
static const char s_label_801A6C48[12] = "\016Wentinus\017";
static const char s_label_801A6C54[32] = "\016Dardunnelles,\0204the Crossroads\017";
static const char s_label_801A6C74[20] = "\016Mount Keryoleth\017";
static const char s_label_801A6C88[32] = "\016Winnea,\0204Capital of Palatinus\017";
static const char s_label_801A6CA8[20] = "\016Castle Talpaea\017";
static const char s_label_801A6CBC[16] = "\016Fort Romulus\017";
static const char s_label_801A6CCC[8] = "\016Alba\017";
static const char s_label_801A6CD4[16] = "Message speed";
static const char s_label_801A6CE4[16] = "Cursor speed";
static const char s_label_801A6CF4[16] = "Help display";
static const char s_label_801A6D04[20] = "Icon name display";
static const char s_label_801A6D18[12] = "Game speed";
static const char s_label_801A6D24[20] = "Legion indicator";
static const char s_label_801A6D38[20] = "Destination display";
static const char s_label_801A6D4C[20] = "Unit report type";
static const char s_label_801A6D60[20] = "Battle action name";
static const char s_label_801A6D74[20] = "Battle animation";
static const char s_label_801A6D88[12] = "Quick exit";
static const char s_label_801A6D94[12] = "Cancel all";
static const char s_label_801A6DA0[16] = "Sound settings";
static const char s_label_801A6DB0[20] = "Restore defaults";
static const char s_label_801A6DC4[4] = "Off";
static const char s_label_801A6DC8[4] = "On";
static const char s_label_801A6DCC[8] = "Mono";
static const char s_label_801A6DD4[8] = "Stereo";
static const char s_label_801A6DDC[8] = "Slow";
static const char s_label_801A6DE4[8] = "Normal";
static const char s_label_801A6DEC[8] = "Fast";
static const char s_label_801A6DF4[8] = "Slower";
static const char s_label_801A6DFC[8] = "Slow";
static const char s_label_801A6E04[8] = "Normal";
static const char s_label_801A6E0C[8] = "Fast";
static const char s_label_801A6E14[8] = "Faster";
static const char s_label_801A6E1C[4] = "Off";
static const char s_label_801A6E20[4] = "On";
static const char s_label_801A6E24[4] = "On";
static const char s_label_801A6E28[4] = "Off";
static const char s_label_801A6E2C[8] = "None";
static const char s_label_801A6E34[16] = "Third Person";
static const char s_label_801A6E44[16] = "First Person";
static const char s_label_801A6E54[12] = "Prologue";
static const char s_label_801A6E60[12] = "Chapter:One";
static const char s_label_801A6E6C[12] = "Chapter:Two";
static const char s_label_801A6E78[16] = "Chapter:Three";
static const char s_label_801A6E88[16] = "Chapter:Four";
static const char D_801A6E98[8] = "No Data";
static const char s_label_801A6EA0[8] = "Deus";
static const char s_label_801A6EA8[8] = "Tierra";
static const char s_label_801A6EB0[8] = "Agua";
static const char s_label_801A6EB8[8] = "Sombra";
static const char s_label_801A6EC0[8] = "Branca";
static const char s_label_801A6EC8[8] = "Flama";
static const char s_label_801A6ED0[8] = "Vento";
static const char s_label_801A6ED8[8] = "Ouro";
static const char s_label_801A6EE0[8] = "Trueno";
static const char s_label_801A6EE8[8] = "Trevas";
static const char s_label_801A6EF0[8] = "Oceano";
static const char s_label_801A6EF8[8] = "Preta";
static const char s_label_801A6F00[8] = "Gemeo";
static const char s_label_801A6F08[8] = "Fogo";
static const char s_label_801A6F10[8] = "Raio";

extern const char D_801A81A4[];
extern const char D_801A81A8[];
extern const char D_801A81AC[];
extern const char D_801A81BC[];
static CombatDrawVertex D_801A6F18[] = {
    { 0, 0, 0, 0, 0, 4032, { 0, 0, 0, 255 } },
    { 0, 0, 0, 0, 0, 0, { 0, 0, 0, 255 } },
    { 0, 0, 0, 0, 4032, 0, { 0, 0, 0, 255 } },
    { 0, 0, 0, 0, 4032, 4032, { 0, 0, 0, 255 } },
};
CombatDrawCommand D_801A6F58[] = {
    { 0xE7000000, 0x00000000 },
    { 0xE7000000, 0x00000000 },
    { 0xE3000A01, 0x00200000 },
    { 0xE7000000, 0x00000000 },
    { 0xE3001001, 0x00000000 },
    { 0xE3000C00, 0x00000000 },
    { 0xE3001201, 0x00000000 },
    { 0xE200001C, 0x00000000 },
    { 0xFCFFFFFF, 0xFFFCF279 },
    { 0xD7000002, 0x80008000 },
    { 0xE7000000, 0x00000000 },
    { 0xDF000000, 0x00000000 },
};
Loader79730Tile D_801A6FB8[] = {
    { 27, 8, 0, 0 }, { 18, 22, 0, 0 }, { 64, 13, 0, 0 },
    { 25, 8, 0, 0 }, { 35, 8, 0, 8 }, { 6, 6, 0, 0 },
    { 16, 16, 0, 0 }, { 24, 23, 0, 0 }, { 24, 23, 32, 0 },
    { 1, 23, 63, 0 }, { 32, 32, 0, 0 }, { 16, 11, 0, 0 },
    { 144, 23, 0, 0 }, { 16, 24, 0, 0 }, { 16, 24, 16, 0 },
    { 16, 24, 0, 0 }, { 16, 24, 16, 0 }, { 23, 8, 25, 0 },
    { 22, 8, 0, 0 }, { 33, 8, 0, 8 }, { 16, 20, 0, 0 },
    { 16, 20, 16, 0 }, { 112, 13, 0, 0 },
};
static TileMode D_801A7070[] = {
    { 0, 0, 0, 0 },
    { 2, 0, 4, 0 },
    { 0, 0, 4, 4 },
};
static u8 s_option_order[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0, 11, 12, 0, 0, 0 };
u16 D_801A70B0[][14] = {
    { 155, 273, 163, 266, 171, 259, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 194, 241, 203, 234, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 179, 236, 175, 225, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 228, 217, 241, 212, 255, 209, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 270, 230, 270, 220, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 283, 242, 296, 245, 307, 252, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 284, 207, 297, 206, 309, 206, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 331, 203, 341, 199, 351, 194, 359, 187, 0, 0, 0, 0, 0, 0 },
    { 153, 215, 141, 216, 129, 218, 117, 221, 0, 0, 0, 0, 0, 0 },
    { 364, 163, 368, 153, 375, 144, 382, 136, 387, 128, 0, 0, 0, 0 },
    { 352, 167, 344, 162, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 416, 139, 409, 132, 400, 126, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 416, 139, 418, 129, 423, 121, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 389, 106, 389, 96, 388, 86, 389, 75, 390, 65, 0, 0, 0, 0 },
    { 389, 106, 389, 96, 388, 86, 380, 79, 371, 73, 361, 68, 0, 0 },
    { 455, 91, 445, 87, 436, 82, 435, 73, 0, 0, 0, 0, 0, 0 },
    { 455, 91, 445, 87, 435, 91, 432, 100, 0, 0, 0, 0, 0, 0 },
    { 402, 56, 413, 58, 423, 61, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 435, 73, 436, 82, 435, 91, 432, 100, 0, 0, 0, 0, 0, 0 },
    { 64, 224, 77, 222, 90, 222, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 58, 216, 66, 208, 73, 199, 78, 190, 81, 179, 0, 0, 0, 0 },
    { 99, 232, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 94, 211, 89, 201, 85, 191, 81, 179, 0, 0, 0, 0, 0, 0 },
    { 89, 156, 94, 145, 96, 133, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 95, 169, 107, 168, 117, 163, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 108, 119, 120, 116, 132, 113, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 141, 122, 138, 132, 134, 143, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 155, 118, 164, 122, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 188, 63, 198, 67, 209, 69, 220, 70, 232, 72, 244, 73, 252, 65 },
    { 188, 63, 198, 67, 209, 69, 220, 70, 232, 72, 238, 82, 234, 93 },
    { 252, 65, 244, 73, 238, 82, 234, 93, 0, 0, 0, 0, 0, 0 },
    { 266, 63, 276, 66, 286, 71, 294, 77, 0, 0, 0, 0, 0, 0 },
    { 187, 132, 196, 137, 205, 143, 214, 149, 0, 0, 0, 0, 0, 0 },
    { 234, 116, 239, 125, 245, 133, 252, 142, 258, 151, 270, 150, 0, 0 },
    { 235, 156, 246, 153, 258, 151, 270, 150, 0, 0, 0, 0, 0, 0 },
    { 294, 151, 306, 151, 319, 153, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 307, 97, 309, 109, 312, 121, 316, 132, 322, 142, 0, 0, 0, 0 },
    { 229, 232, 241, 236, 254, 240, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 234, 116, 232, 126, 230, 136, 227, 146, 0, 0, 0, 0, 0, 0 },
    { 309, 206, 302, 214, 297, 223, 295, 234, 296, 245, 307, 252, 0, 0 },
};

Loader79730Node D_801A7510[] = {
    { 134, 288, (void *)s_label_801A69D0 },
    { 146, 281, (void *)s_label_801A69E0 },
    { 182, 249, (void *)s_label_801A69F4 },
    { 215, 225, (void *)s_label_801A6A04 },
    { 0, 0, (void *)s_label_801A6A14 },
    { 270, 242, (void *)s_label_801A6A24 },
    { 271, 207, (void *)s_label_801A6A34 },
    { 320, 205, (void *)s_label_801A6A3C },
    { 319, 256, (void *)s_label_801A6A5C },
    { 0, 0, (void *)D_801A81A0 },
    { 165, 214, (void *)s_label_801A6A70 },
    { 361, 176, (void *)s_label_801A6A7C },
    { 0, 0, (void *)D_801A81A0 },
    { 416, 149, (void *)s_label_801A6A8C },
    { 0, 0, (void *)D_801A81A0 },
    { 389, 117, (void *)s_label_801A6AA0 },
    { 468, 96, (void *)s_label_801A6AB0 },
    { 390, 55, (void *)s_label_801A6AC4 },
    { 0, 0, (void *)D_801A81A0 },
    { 434, 63, (void *)s_label_801A6AE8 },
    { 425, 112, (void *)s_label_801A6B08 },
    { 50, 225, (void *)s_label_801A6B1C },
    { 94, 242, (void *)s_label_801A6B30 },
    { 105, 222, (void *)s_label_801A6B44 },
    { 83, 166, (void *)s_label_801A6B60 },
    { 97, 121, (void *)s_label_801A6B70 },
    { 144, 111, (void *)s_label_801A6B80 },
    { 127, 153, (void *)s_label_801A6B8C },
    { 0, 0, (void *)D_801A81A0 },
    { 182, 52, (void *)s_label_801A6BA0 },
    { 255, 54, (void *)s_label_801A6BBC },
    { 0, 0, (void *)D_801A81A0 },
    { 350, 60, (void *)s_label_801A6BD4 },
    { 176, 124, (void *)s_label_801A6BE4 },
    { 233, 105, (void *)s_label_801A6BF4 },
    { 224, 157, (void *)s_label_801A6C00 },
    { 282, 150, (void *)s_label_801A6C0C },
    { 305, 85, (void *)s_label_801A6C20 },
    { 332, 155, (void *)s_label_801A6C3C },
    { 0, 0, (void *)D_801A81A0 },
    { 0, 0, (void *)D_801A81A0 },
    { 0, 0, (void *)D_801A81A0 },
    { 144, 111, (void *)s_label_801A6C48 },
    { 320, 205, (void *)s_label_801A6C54 },
    { 127, 153, (void *)s_label_801A6C74 },
    { 224, 157, (void *)s_label_801A6C88 },
    { 144, 111, (void *)s_label_801A6CA8 },
    { 332, 155, (void *)s_label_801A6CBC },
    { 0, 0, (void *)D_801A81A0 },
    { 0, 0, (void *)D_801A81A0 },
    { 0, 0, (void *)D_801A81A0 },
    { 0, 0, (void *)D_801A81A0 },
    { 144, 111, (void *)s_label_801A6CCC },
};
LoaderOption D_801A76B8[14] = {
    { 1, { 0 }, (void *)s_label_801A6CD4, 1, 1, 0, 2, 0x84, { 0, 0, 0 } },
    { 1, { 0 }, (void *)s_label_801A6CE4, 2, 2, 0, 4, 0x87, { 1, 0, 0 } },
    { 1, { 0 }, (void *)s_label_801A6CF4, 1, 1, 0, 1, 0x00, { 2, 0, 0 } },
    { 1, { 0 }, (void *)s_label_801A6D04, 1, 1, 0, 1, 0x00, { 3, 0, 0 } },
    { 1, { 0 }, (void *)s_label_801A6D18, 1, 1, 0, 2, 0x84, { 4, 0, 0 } },
    { 0, { 0 }, (void *)s_label_801A6D24, 1, 1, 0, 1, 0x00, { 5, 0, 0 } },
    { 1, { 0 }, (void *)s_label_801A6D38, 1, 1, 0, 1, 0x00, { 6, 0, 0 } },
    { 1, { 0 }, (void *)s_label_801A6D4C, 2, 2, 0, 2, 0x10, { 7, 0, 0 } },
    { 1, { 0 }, (void *)s_label_801A6D60, 1, 1, 0, 1, 0x00, { 8, 0, 0 } },
    { 1, { 0 }, (void *)s_label_801A6D74, 1, 1, 0, 1, 0x0C, { 9, 0, 0 } },
    { 1, { 0 }, (void *)s_label_801A6D88, 1, 1, 0, 1, 0x0E, { 10, 0, 0 } },
    { 1, { 0 }, (void *)s_label_801A6D94, 1, 1, 0, 1, 0x0E, { 11, 0, 0 } },
    { 1, { 0 }, (void *)s_label_801A6DA0, 1, 1, 0, 1, 0x02, { 12, 0, 0 } },
    { 1, { 0 }, (void *)s_label_801A6DB0, 0, 0, 0, 0, 0x13, { 13, 0, 0 } },
};
static void *D_801A7798[] = {
    (void *)s_label_801A6DC4, (void *)s_label_801A6DC8, (void *)s_label_801A6DCC,
    (void *)s_label_801A6DD4, (void *)s_label_801A6DDC, (void *)s_label_801A6DE4,
    (void *)s_label_801A6DEC, (void *)s_label_801A6DF4, (void *)s_label_801A6DFC,
    (void *)s_label_801A6E04, (void *)s_label_801A6E0C, (void *)s_label_801A6E14,
    (void *)s_label_801A6E1C, (void *)s_label_801A6E20, (void *)s_label_801A6E24,
    (void *)s_label_801A6E28, (void *)s_label_801A6E2C, (void *)s_label_801A6E34,
    (void *)s_label_801A6E44, (void *)D_801A81A0,
};
static const char *D_801A77E8[] = {
    s_label_801A6E54, s_label_801A6E60, s_label_801A6E6C,
    s_label_801A6E78, s_label_801A6E88,
};

static u16 s_digit_codes[] = {
    0x824F, 0x8250, 0x8251, 0x8252, 0x8253, 0x8254,
    0x8255, 0x8256, 0x8257, 0x8258, 0x0000, 0x0000,
};

/* Flags 5 through 20 index 16 bytes, including the first command word. */
typedef union {
    struct {
        u8 ids[12];
        CombatDrawCommand commands[7];
    } panel;
    u8 attackIds[16];
} PanelAttackTable;

static PanelAttackTable D_801A7814 = { {
    { 62, 70, 78, 86, 156, 98, 0, 0, 0, 0, 0, 0 },
    {
        { 0xE7000000, 0x00000000 },
        { 0xE3001001, 0x00000000 },
        { 0xE200001C, 0x00504240 },
        { 0xFCFFFFFF, 0xFFFCF279 },
        { 0xD7000002, 0x80008000 },
        { 0xE3000C00, 0x00080000 },
        { 0xDF000000, 0x00000000 },
    }
} };
static CombatDrawCommand D_801A7858[] = {
    { 0xE7000000, 0x00000000 },
    { 0xE200001C, 0x0F0A7008 },
    { 0xFA000000, 0xFFFFFFFF },
    { 0xE3001001, 0x00008000 },
    { 0xE3000C00, 0x00000000 },
    { 0xDF000000, 0x00000000 },
};
u8 D_801A7888[] = { 44, 44, 48, 44, 44, 46, 48, 48, 44, 44, 44, 46, 46, 48, 48, 0 };
u8 *D_801A7898[] = {
    (u8 *)s_label_801A6EA0, (u8 *)s_label_801A6EA8, (u8 *)s_label_801A6EB0,
    (u8 *)s_label_801A6EB8, (u8 *)s_label_801A6EC0, (u8 *)s_label_801A6EC8,
    (u8 *)s_label_801A6ED0, (u8 *)s_label_801A6ED8, (u8 *)s_label_801A6EE0,
    (u8 *)s_label_801A6EE8, (u8 *)s_label_801A6EF0, (u8 *)s_label_801A6EF8,
    (u8 *)s_label_801A6F00, (u8 *)s_label_801A6F08, (u8 *)s_label_801A6F10,
};

extern u16 D_800E79E0;
extern u8 D_800E9C0E;
extern u32 g_player_goth;

s32 sprintf(char *buffer, const char *format, ...);
void panel_draw_selection_cursor(s32 x, s32 y);
void world_map_draw_text_digits(s32 x, s32 y, s32 value, s32 digits);
void panel_draw_discrete_slider(s32 left, s32 y, s32 right, s32 selected, s32 count);
s32 event_flag_test(s16 flag);
char *attack_get_name(s32 classId);

#define FLAGS(tile, mode) \
    (COMBAT_DRAW_FIELD(tile, 24, 3) | \
     COMBAT_DRAW_FIELD((mode)->cmt, 18, 2) | COMBAT_DRAW_FIELD((mode)->mask_t, 14, 4) | \
     COMBAT_DRAW_FIELD((mode)->cms, 8, 2) | COMBAT_DRAW_FIELD((mode)->mask_s, 4, 4))
#define MAX_ONE(v) ((v) < 1 ? 1 : (v))
#define LOAD_COUNT(w, h) ((((w) * (h) + 3) >> 2) - 1)
#define DXT(w) ((2048 + MAX_ONE((w) / 16) - 1) / MAX_ONE((w) / 16))
#define QUARTER_S32(p) ((s32)((u32)(p) << 2))
#define CLIP(p) ((u32)((s16)QUARTER_S32(p) > 0 ? (s16)QUARTER_S32(p) : 0) & 0xFFF)
#define ADJUST(p) (((s16)QUARTER_S32(p) * 1024) >> 7)
#define NEG(p) (ADJUST(p) < 0 ? ADJUST(p) : 0)
#define QUARTER(v) ((s16)((v) * 4))
#define EDGE(v) ((u32)(QUARTER(v) > 0 ? QUARTER(v) : 0) & 0xFFF)
#define STEP(v) (((s32)QUARTER(v) * 1024) >> 7)
#define NEGATIVE(v) ((v) < 0 ? (v) : 0)

/* === Shared tile drawing === */

/* Load a palette and image with the indexed tile mode, capping the load count at 2047. */
void world_map_load_paletted_tile(void *palette, void *image, u16 width, u16 height, u16 index)
{
    TileMode *mode = &D_801A7070[index];
    COMBAT_DRAW_PAIR(0xFD100000, (u32)palette);
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFD500000, (u32)image);
    COMBAT_DRAW_PAIR(0xF5500000, FLAGS(7, mode));
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x07000000 |
        COMBAT_DRAW_FIELD(LOAD_COUNT(width, height) < 2047 ? LOAD_COUNT(width, height) : 2047, 12, 12) |
        COMBAT_DRAW_FIELD(DXT(width), 0, 12));
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5400000 | COMBAT_DRAW_FIELD(((width >> 1) + 7) >> 3, 9, 9), FLAGS(0, mode));
    COMBAT_DRAW_PAIR(0xF2000000, COMBAT_DRAW_FIELD((width - 1) * 4, 12, 12) |
                                 COMBAT_DRAW_FIELD((height - 1) * 4, 0, 12));
}

/* Draw the indexed tile at (x,y), adjusting texture coordinates for clipped edges. */
void world_map_draw_tile(s32 x, s32 y, u16 index)
{
    Loader79730Tile *tile = &D_801A6FB8[index];
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE4000000 | (CLIP(x + tile->width) << 12) | CLIP(y + tile->height),
                     (CLIP(x) << 12) | CLIP(y));
    COMBAT_DRAW_PAIR(0xE1000000,
        COMBAT_DRAW_FIELD((tile->s << 5) - ((s16)QUARTER_S32(x) < 0 ? NEG(x) : 0), 16, 16) |
        COMBAT_DRAW_FIELD((tile->t << 5) - (QUARTER_S32(y) < 0 ? NEG(y) : 0), 0, 16));
    COMBAT_DRAW_PAIR(0xF1000000, 0x04000400);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

/* Place the cursor ten pixels into the selected 38 pixel row. */
static inline void draw_save_cursor(s16 cursor, s32 x, s32 y)
{
    s32 offset = cursor * 38;
    offset += 10;
    panel_draw_selection_cursor(x - 2, y + offset);
}

/* === Save slots and commands === */

/*
 * Show both internal slots from their cached summaries. A null pointer selects the empty
 * label. All time and label adjustments stay local to the display.
 */
void world_map_draw_save_slots(Panel *panel, s32 index)
{
    s32 numbers[2];
    char nameStorage[64], previousStorage[64];
    char *name, *previous;
    s32 x = panel->field2C, y = panel->field30;
    s32 i, slot;
    s32 offset, textY, timeY;
    s32 label;
    u16 hours;
    u8 minutes, seconds;
    s32 textX;
    s32 emptyOffset, detailOffset, timeOffset, nameOffset;

    func_000523b4(PANEL_ALPHA(panel, index));
    name = nameStorage;
    i = 0;
    previous = previousStorage;
    emptyOffset = 7;
    textX = x + 18;
    timeOffset = 0;
    detailOffset = 24;
    slot = 0;
    nameOffset = 8;
    for (; i < 2; slot++, i++) {
        LoaderSaveRow *row = D_80197AF8->saveRows[slot];
        if (row) {
            hours = row->hours;
            minutes = row->minutes;
            seconds = row->seconds;
            offset = nameOffset;
            textY = y + offset;
            /* Saturate the entire time at 99 hours, 59 minutes and 59 seconds. */
            if (hours >= 100) {
                hours = 99;
                minutes = 59;
                seconds = 59;
            }
            offset = timeOffset;
            offset += 24;
            timeY = y + offset;
            world_map_draw_text_digits(x + 128, timeY, hours, 2);
            func_0004ef34((void *)D_801A81A4, x + 148, timeY);
            world_map_draw_text_digits(x + 158, timeY, minutes, 2);
            func_0004ef34((void *)D_801A81A4, x + 178, timeY);
            world_map_draw_text_digits(x + 188, timeY, seconds, 2);
            /*
             * Location 0x35 advances the label index and suppresses the number. A zero
             * number also uses the unnumbered format.
             */
            label = D_80197AF8->saveRows[slot]->label;
            sprintf(name, D_801A81A8,
                    D_801A77E8[D_80197AF8->saveRows[slot]->location == 0x35 ? label + 1 : label]);
            numbers[slot] = D_80197AF8->saveRows[slot]->number;
            if (numbers[slot] == 0) {
                strcpy_0002c950((unsigned char *)previous, (const unsigned char *)name);
                sprintf(name, D_801A81BC, previous);
            } else if (D_80197AF8->saveRows[slot]->location != 0x35) {
                strcpy_0002c950((unsigned char *)previous, (const unsigned char *)name);
                sprintf(name, D_801A81AC, previous, numbers[slot]);
            } else {
                strcpy_0002c950((unsigned char *)previous, (const unsigned char *)name);
                sprintf(name, D_801A81BC, previous);
            }
            func_0004ef34(nameStorage, textX, textY);
            /*
             * Save locations use one based node numbers. The summary already carries the
             * location.
             */
            func_0004ef34(D_801A7510[D_80197AF8->saveRows[slot]->location - 1].text, x + 107, textY);
            offset = detailOffset;
            func_0004ef34(D_80197AF8->saveRows[slot]->text, textX, y + offset);
        } else {
            offset = emptyOffset;
            func_0004ef34((void *)D_801A6E98, x + 18, y + offset);
        }
        /*
         * Occupied lines advance by 40 pixels while the empty label and cursor advance by
         * 38.
         */
        emptyOffset += 38;
        detailOffset += 40;
        timeOffset += 40;
        nameOffset += 40;
    }
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xED000000, 0x4FC3BC);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    draw_save_cursor(D_80197AF8->saveRowIndex, x, y);
    world_map_load_paletted_tile(D_80197AF8->buffer04 + 0x80, D_80197AF8->buffer04 + 0x340, 48, 16, 0);
    world_map_draw_tile(x + 16, y - 3, 3);
}

/*
 * Draw the available commands in order and dim unselected icons. D_800E9C0E gates the
 * selected label and its backing. The icons remain visible with that byte clear.
 */
void world_map_draw_command_strip(Panel *panel, s32 index)
{
    s32 x = panel->field2C, y = panel->field30;
    s32 i, left, selectionOffset, vertexX, labelX;

    if (D_800E9C0E) {
        /* Center the label using half the 18 pixel pitch per command. */
        left = D_80197AF8->count * 9;
        left = 160 - left;
        selectionOffset = D_80197AF8->selection * 18;
        labelX = left + selectionOffset;
        vertexX = 160 - selectionOffset;
        vertexX -= left;
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xED000000, 0x4FC3BC);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        D_801A6F18[0].x = vertexX + 23;
        D_801A6F18[1].x = vertexX + 23;
        D_801A6F18[2].x = vertexX - 41;
        D_801A6F18[2].y = D_801A6F18[1].y = -32;
        D_801A6F18[3].y = D_801A6F18[0].y = 0;
        D_801A6F18[3].x = vertexX - 41;
        COMBAT_DRAW_PAIR(0xFA000000, -1);
        bcopy(D_801A6F18, (CombatDrawVertex *)g_active_frame_buffers->slot4 + D_800E79E0, 64);
        COMBAT_DRAW_PAIR(0xDE000000, (u32)D_801A7814.panel.commands);
        COMBAT_DRAW_PAIR(0xFD180000, (u32)D_80197AF8->buffer24);
        COMBAT_DRAW_PAIR(0xF5180000, 0x07054150);
        COMBAT_DRAW_PAIR(0xE6000000, 0);
        COMBAT_DRAW_PAIR(0xF3000000, 0x073FF080);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xF5181000, 0x54150);
        COMBAT_DRAW_PAIR(0xF2000000, 0x7C07C);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0x01004008, (u32)((CombatDrawVertex *)g_active_frame_buffers->slot4 + D_800E79E0));
        D_800E79E0 += 4;
        COMBAT_DRAW_PAIR(0x06000204, 0x406);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xDE000000, (u32)D_801A7858);
        /*
         * The selected position resolves to an ID before indexing the 0x2D8 byte label
         * images.
         */
        world_map_load_paletted_tile(D_80197AF8->buffer20, (u8 *)D_80197AF8->buffer1C +
                     D_80197AF8->choices[D_80197AF8->selection] * 0x2D8, 112, 13, 0);
        world_map_draw_tile(labelX - 44, y + 26, 22);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
    }
    func_000523b4(PANEL_ALPHA(panel, index));
    COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
    COMBAT_DRAW_PAIR(0xD7000002, 0x80008000);
    world_map_load_paletted_tile((u8 *)D_80197AF8->buffer10 + 0x500, (u8 *)D_80197AF8->buffer0C + 0x3CC8, 32, 22, 0);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    for (i = 0; i < D_80197AF8->count; i++) {
        s32 offset = i * 18 + 2;
        if (i == D_80197AF8->selection) {
            COMBAT_DRAW_PAIR(0xFA000000, 0xFFFFFFFF);
        } else {
            COMBAT_DRAW_PAIR(0xFA000000, 0x606060FF);
        }

        world_map_draw_tile(x + offset, y + 2, 1);
    }
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFD100000, (u32)D_80197AF8->buffer18);
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x073FC000);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFD500000, (u32)D_80197AF8->buffer14);
    COMBAT_DRAW_PAIR(0xF5500000, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x073FF400);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5480400, 0);
    COMBAT_DRAW_PAIR(0xF2000000, 0x3C1FC);
    for (i = 0; i < D_80197AF8->count; i++) {
        s32 offset = i * 18 + 3;
        s32 texture, vertical, digitX, digitY;
        CombatDrawCommand *command;

        digitY = y + 4;
        texture = D_80197AF8->choices[i];
        if (i == D_80197AF8->selection) {
            COMBAT_DRAW_PAIR(0xFA000000, 0xFFFFFFFF);
        } else {
            COMBAT_DRAW_PAIR(0xFA000000, 0x606060FF);
        }
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        digitX = x + offset;
        command = g_display_list_cursor++;
        command->first = 0xE4000000 | (EDGE(digitX + 16) << 12) | EDGE(digitY + 16);
        command->second = (EDGE(digitX) << 12) | EDGE(digitY);

        command = g_display_list_cursor++;
        command->first = 0xE1000000;
        /* Each command ID skips 16 texture rows in units of 1/32 pixel. */
        vertical = texture * 512;
        command->second =
            ((u32)(0 - (QUARTER(digitX) < 0 ? NEGATIVE(STEP(digitX)) : 0)) << 16) |
            ((vertical - (digitY * 4 < 0 ? NEGATIVE(STEP(digitY)) : 0)) & 0xFFFF);
        COMBAT_DRAW_PAIR(0xF1000000, 0x04000400);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
    }
}

/* === Options and attack names === */

/*
 * Draw the visible window of enabled options. The cursor counts selectable rows, while the
 * text and values use physical indices into D_801A76B8.
 */
void world_map_draw_options(Panel *panel, s32 index)
{
    s32 i, rowIndex, x, y, textX, offset;
    s16 alpha = PANEL_ALPHA(panel, index);
    if (!alpha) return;
    x = panel->field2C;
    y = panel->field30;
    func_000523b4(alpha);
    rowIndex = 0;
    /*
     * Count disabled descriptors through first, then skip any more encountered while
     * drawing.
     */
    for (i = 0; i <= (u16)D_80197AF8->first; i++) {
        LoaderOption *rows = D_801A76B8;
        rowIndex += !rows[i].enabled;
    }
    {
        s32 skipped = rowIndex;
        rowIndex = D_80197AF8->first + skipped;
    }
    for (i = 0; i < D_80197AF8->visibleRows; i++, rowIndex++) {
        LoaderOption *row = &D_801A76B8[rowIndex];
        s32 rowY;
        offset = i * 16 + 6;
        while (!row->enabled) {
            rowIndex++;
            row = &D_801A76B8[rowIndex];
        }
        rowY = y + offset;
        func_0004ef34(row->text, x + 18, rowY);
        /* Bit 7 reserves room for a slider. Its zero based position spans both endpoints. */
        if (row->flags & 0x80) {
            panel_draw_discrete_slider(x + 152, rowY, x + 190, row->saved - row->first, row->last - row->first + 1);
            textX = x + 194;
        } else textX = x + 152;
        /* The low seven bits select the start of the value strings for this option. */
        func_0004ef34(D_801A7798[(row->flags & 0x7F) + row->saved - row->first], textX, y + offset);
    }
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xED000000, 0x004FC3BC);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    {
        s32 offset = (D_80197AF8->cursor - (u16)D_80197AF8->first) * 16;
        offset += 8;
        panel_draw_selection_cursor(x - 2, y + offset);
    }
    world_map_load_paletted_tile(D_80197AF8->buffer04 + 0x80, D_80197AF8->buffer04 + 0x340, 48, 16, 0);
    world_map_draw_tile(x + 88, y - 3, 4);
    if (D_80197AF8->visibleRows <= D_80197AF8->totalRows)
        func_000535d0(panel, D_80197AF8->first, D_80197AF8->visibleRows, D_80197AF8->totalRows,
                      panel->field34 - 3, panel->field30 + 4, panel->field38 - 12);
}

/*
 * List names for set event flags 5 through 20. Each flag indexes D_801A7814 relative to 5.
 * Only displayed names use a row. This callback performs no attack action.
 */
void world_map_draw_flagged_attack_names(Panel *panel, s32 index)
{
    s32 x, y;
    s32 offsetY;
    s32 classIndex;
    s32 flagHigh;
    s32 endHigh;
    s16 alpha = PANEL_ALPHA(panel, index);

    if (alpha != 0) {
        x = panel->field2C;
        y = panel->field30;
        func_000523b4(alpha);
        /* The explicit back edge keeps KMC from hoisting the high-halfword increment. */
        flagHigh = 5 << 16;
        classIndex = 5;
        endHigh = 21 << 16;
        offsetY = 6;
next_flag:
        /*
         * The high halfword supplies the flag while classIndex walks the parallel ID table.
         */
        if (event_flag_test(flagHigh >> 16)) {
            func_0004ef34(attack_get_name(D_801A7814.attackIds[classIndex - 5]), x + 32, y + offsetY);
            offsetY += 16;
        }
        classIndex++;
        flagHigh += 1 << 16;
        if (flagHigh < endHigh) {
            goto next_flag;
        }
    }
}

/* === Paid squad battle panels === */

/* Display the current goth balance in seven places. Payment occurs in world_map_update. */
void world_map_draw_goth_panel(Panel *panel, s32 index)
{
    s32 x = panel->field2C;
    s32 y = panel->field30;
    s16 alpha = PANEL_ALPHA(panel, index);
    if (alpha) {
        func_000523b4(alpha);
        COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
        COMBAT_DRAW_PAIR(0xD7000002, 0x80008000);
        world_map_load_paletted_tile((u8 *)D_80197AF8->buffer10 + 0x2A0, (u8 *)D_80197AF8->buffer0C + 0x948, 64, 64, 0);
        world_map_draw_menu_digits(x + 8, y + 8, g_player_goth, 7);
        COMBAT_DRAW_PAIR(0xFD100000, (u32)((u8 *)D_80197AF8->buffer10 + 0x320));
        COMBAT_DRAW_PAIR(0xE8000000, 0);
        COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
        COMBAT_DRAW_PAIR(0xE6000000, 0);
        COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xFD500000, (u32)((u8 *)D_80197AF8->buffer0C + 0x2828));
        COMBAT_DRAW_PAIR(0xF5500000, 0x07000000);
        COMBAT_DRAW_PAIR(0xE6000000, 0);
        COMBAT_DRAW_PAIR(0xF3000000, 0x0717F2AB);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xF5400600, 0);
        COMBAT_DRAW_PAIR(0xF2000000, 0xBC07C);
        world_map_draw_tile(x + 60, y + 10, 17);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xED000000, 0x4FC3BC);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        world_map_draw_tile(x + 8, y - 6, 18);
        world_map_draw_tile(x + 32, y - 6, 19);
    }
}

/*
 * Show squad numbers and leader names for the current list window. field31A selects a row,
 * field31C is the first visible row and field31E gives the window size.
 */
void world_map_draw_squad_list(Panel *panel, s32 index)
{
    s16 alpha = PANEL_ALPHA(panel, index);
    if (alpha) {
        s32 x = panel->field2C, y = panel->field30;
        s32 i;
        s32 row;
        func_000523b4(alpha);
        row = (u16)D_80197AF8->field31C;
        for (i = 0; i < (u16)D_80197AF8->field31E; i++, row++) {
            /*
             * The guard tests the visible offset i. The lookup includes the scroll offset
             * in row.
             */
            if (i < D_80197AF8->squadCount) {
                s32 numberY, textY;
                numberY = i * 16 + 10;
                textY = i * 16 + 6;
                COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
                COMBAT_DRAW_PAIR(0xD7000002, 0x80008000);
                world_map_load_paletted_tile((u8 *)D_80197AF8->buffer10 + 0x2A0, (u8 *)D_80197AF8->buffer0C + 0x948, 64, 64, 0);
                /*
                 * Resolve the ordered row to its squad record, then member zero to the
                 * player name.
                 */
                world_map_draw_menu_digits(x + 16, y + numberY, g_squad_records[D_80197AF8->squads[row].squad].number, -2);
                func_0004ef34(g_player_character_records[g_squad_records[D_80197AF8->squads[row].squad].members[0]].record.name, x + 32, y + textY);
            }
        }
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xED000000, 0x4FC3BC);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        {
            s32 offset = (D_80197AF8->field31A - (u16)D_80197AF8->field31C) * 16;
            offset += 8;
            panel_draw_selection_cursor(x - 2, y + offset);
        }
        COMBAT_DRAW_PAIR(0xFD100000, (u32)((u8 *)D_80197AF8->buffer10 + 0x4E0));
        COMBAT_DRAW_PAIR(0xE8000000, 0);
        COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
        COMBAT_DRAW_PAIR(0xE6000000, 0);
        COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xFD500000, (u32)((u8 *)D_80197AF8->buffer0C + 0x3C48));
        COMBAT_DRAW_PAIR(0xF5500000, 0x07000000);
        COMBAT_DRAW_PAIR(0xE6000000, 0);
        COMBAT_DRAW_PAIR(0xF3000000, 0x0703F400);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xF5400400, 0);
        COMBAT_DRAW_PAIR(0xF2000000, 0x7C01C);
        world_map_draw_tile(x + 32, y - 3, 0);
        /*
         * lastSquad is an inclusive index. Show the scroll control if another row can fit
         * beyond the window.
         */
        if ((u16)D_80197AF8->field31E <= (u16)D_80197AF8->lastSquad)
            func_000535d0(panel, D_80197AF8->field31C, D_80197AF8->field31E, D_80197AF8->lastSquad,
                          panel->field34 - 3, panel->field30 + 4, panel->field38 - 12);
    }
}
