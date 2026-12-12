#include "common/bcopy.h"
#include "common/ob64_runtime_strings.h"
#include "common/types.h"
#include "game/boot_resource_dma.h"
#include "game/character_record.h"
#include "game/cold_boot_071280.h"
#include "game/combat_draw_commands.h"
#include "game/nu_cont_pak_file.h"
#include "game/panel_constructor.h"
#include "game/sound_channel.h"
#include "game/sound_channel_services.h"

typedef struct {
    u16 year;
    u8 month, day;
} CalendarDate;

typedef struct {
    u16 *text;
    s32 last_row;
} TextPage;

typedef struct {
    u8 pad[0x70];
    u8 page, pad71[5], length, byte77, byte78, pad79[3];
    s32 word7C, pad80[2], word88;
    s8 delta;
    u8 pad8D[3];
    s32 word90, word94, word98, word9C, wordA0, wordA4;
} PageState;

typedef struct {
    u8 key[10];
} TenKeys;

typedef struct {
    u8 key[6];
} SixKeys;

typedef struct {
    s16 phase;
    u8 timer;
    u8 flags;
    u8 frame;
    u8 pad5[23];
    u16 glyph;
    u8 term1E;
    u8 pad1F[5];
    u8 *texture;
    u16 *glyph_list;
    u8 pad2C[8];
    u8 default_name[20];
    u8 saved_name[20];
    u8 text[20]; /* 0x5C */
    u8 page;
    u8 pad71[2];
    u8 field73;
    u8 tab;
    u8 caret;
    u8 length;
    u8 pad77[5];
    s32 first_row;
    s32 saved_row;
    s32 saved_column;
    s32 alpha;
    s8 step;
    u8 pad8D[3];
    s32 row;
    s32 visible_rows;
    s32 last_row;
    s32 column;
    s32 last_column;
    s32 fieldA4;
    CalendarDate date, adjusted;
} NameMenu;

typedef struct {
    u8 pad00[8];
    u16 marker;
    u8 pad0A[22];
} NoteRecord;

typedef struct {
    s16 phase;
    u8 timer;
    u8 flags;
    u8 pad4[24];
    u8 *resource;
    u8 pad20[4];
    s32 first_row;
    s32 alpha;
    s8 fade_step;
    u8 pad2D[3];
    s32 visible_rows;
    s32 row_count;
    s32 last_column;
    s32 mode;
    s32 column;
    s32 selected_note;
    s32 slot;
    s32 field4C;
    s32 selected_row;
    NoteRecord records[16];
    NUContPakFile file;
    u8 pad264[0x438 - 0x264];
    s32 status;
    u8 pad43C[13];
    u8 field449;
    u8 pad44A[6];
    s32 row_slots[4];
    Panel *panel460;
    Panel *panel464;
    Panel *panel468;
    Panel *panel46C;
    Panel *panel470;
} PakMenu;

typedef struct {
    u8 b[26];
} Note712;

typedef struct {
    u32 size;
    u8 pad4[0x1C];
} NoteState712;

typedef struct {
    u8 pad[0x54];
    NoteState712 st[16];
    u8 pad254[0x298 - 0x254];
    Note712 notes[16];
} PakNotes712;

typedef struct {
    s16 h0;
    u8 pad2[0x18];
    s16 h1A;
    void *chunk;
    u8 pad20[4];
    s32 x24;
    s32 alpha;
    s8 step;
    u8 pad2D[3];
    s32 x30;
    s32 x34;
    s32 x38;
    s32 x3C;
    s32 x40;
    s32 x44;
    s32 x48;
    s32 x4C;
    s32 x50;
} Pak712;

typedef struct {
    s16 h[13];
} Rec712;

typedef struct {
    s16 words[13];
} NoteHeader;

typedef struct {
    u32 size;
    u8 data[28];
} NoteState;

typedef struct {
    Rec712 rec;
    u8 pad1A[6];
    u16 sum0;
    u16 sum1;
} SaveHdr712;

enum { NAME_TEXT_OFFSET = 0x5C };

extern u8 *D_801951AC;
extern TextPage D_801A2C50[];
extern const u16 D_801A1B68[];
extern u16 D_80193BF8[];
extern u8 D_801936AB;
extern u8 D_801939D4;
extern u8 D_801939D1;
extern s8 D_80196A58[];
extern SoundChannel g_bgm_sound_channel;
extern u8 D_80196AE9;
static u8 *D_801A18D0[] = {
    (u8 *)0x801A1B5C, (u8 *)0x801A1B50, (u8 *)0x801A1B44, (u8 *)0x801A1B38,
    (u8 *)0x801A1B2C, (u8 *)0x801A1B20, (u8 *)0x801A1B14, (u8 *)0x801A1B08,
    (u8 *)0x801A1AFC, (u8 *)0x801A1AF0, (u8 *)0x801A1AF0, (u8 *)0x801A1AF0,
    (u8 *)0x801A1AF0
};
static s8 *D_801A1904[] = { (s8 *)0x801A1B80, (s8 *)0x801A1B78, (s8 *)0x801A1B70 };
static s8 *D_801A1910[] = { (s8 *)0x801A1B94, (s8 *)0x801A1B88 };
extern u16 D_800E8700;
extern u16 D_800E8100;
extern SoundChannel D_800EB240;
extern u8 D_801A18C0[];
extern u8 D_80196A72[];
static const u8 D_801A1918[24] = "Reset Control Deck.";
extern s8 D_80193A78[];
extern const TenKeys D_801A1BA0;
extern const SixKeys D_801A1BAC;
extern u8 *D_8019780C;
extern u8 D_801A1DB8[];
extern u8 D_801A1DBC[];
extern signed char D_801A2464[];

void *__builtin_memcpy(void *, const void *, u32);
void func_00051cc0(void);
void *resource_alloc(u32);
void *resource_load_decompressed(u32);
s32 strlen(const s8 *);
void calendar_gregorian_to_game_date(CalendarDate *);
void func_0003fd74(SoundChannel *, s32);
void bzero(void *memory, unsigned int bytes);
s32 memcmp_0002cc90(void *, void *, s32);
s32 func_00046694(s32);
void func_0005c090(s32, s32);
void func_00019e10(void);
void *resource_free(void *);
void D_80179018(void);
void D_80180BDC(void);
void panel_destroy_all(void);
void func_00054d64(s32, u16, s16, s16, s16, s16);
void func_00054e24(s32, u16, s16, s16, s16, s16, s16, s16, s16, s16);
Panel *func_00054f10(void *, u16, s16, s16, s16, s16, s16, s16, s16, s16);
void boot_resource_probe_finalize(s32);
void func_0001aaa0(void);
void func_0001aac0(void);
void func_0001b070(NUContPakFile *);
void *D_8009DD38(u32 handle);
void *func_00001330(unsigned int);
void *func_000016C4(void *ptr);
void D_8017BDC0(void);
void *D_80074AD4(s32 k);
void func_0001b2e0(struct NUContPakFile *file, unsigned char *noteName, unsigned char *extName);
void func_0001afd0(NUContPakFile *, u32);
void func_0001b240(u8 *, u8 *);
void func_0001b320(NUContPakFile *, void *);
void func_0001b290(NUContPakFile *, int, int, u8 *, u32);
s32 func_0001b030(struct NUContPakFile *);
u16 D_80075AC4(u8 *p, u16 len);
u16 D_80075B60(u8 *p, u16 len);

static void func_00072f10(unsigned short value);
static void func_00072f3c(void);
static void func_000740e4(unsigned short value);
static void func_00074110(void);
static void func_00074374(void);
static void func_000744c0(void);
s32 func_000745c0(s32 i, void *a, void *b);
static s32 func_00074634(s32 i);
static s32 func_00074664(s32 k);
static void func_00074728(void *state);
static void func_00074738(void *state);
static s32 func_00074f90(void);

#define STATE(type, offset) (*(type *)(D_801951AC + (offset)))
#define NAME_MENU ((NameMenu *)D_801951AC)
#define PAK_MENU ((PakMenu *)D_8019780C)
#define STATE_WORD(offset) (*(s32 *)(D_8019780C + (offset)))
#define PAK_FILE ((NUContPakFile *)(D_8019780C + 0x254))
#define PAK_STATUS (*(s32 *)(D_8019780C + 0x438))
#define SAVE_OFFSET(state) (*(s32 *)((state) + 0x48) * 0x1850 + 16)
#define SAVE_SLOT (*(s32 *)(D_8019780C + 0x48))
#define NOTE_SIZE(note) (((u32 *)((u32)D_8019780C + ((u32)(note) << 5)))[0x54 / sizeof(u32)])
#define NOTES ((NoteState *)(D_8019780C + 0x54))

u16 *func_00071280(u16 *p, s32 n) {
    u16 c = *p;
    u8 k = n - 1;
    while (c != 0x8197) {
        if (c == 0) {
            p++;
            k--;
        }
        if (k == 0) {
            return p;
        }
        p++;
        c = *p;
    }
    return (*(u16 * *)((u8 *)(D_801951AC) + (0x2C)));
}

u16 *func_000712dc(u16 key) {
    u16 *p = (*(u16 * *)((u8 *)(D_801951AC) + (0x28)));
    u16 c = *p;
    while (c != 0x8197) {
        if (c == 0) {
            p++;
        }
        if (*p == key) {
            return p + 1;
        }
        p++;
        c = *p;
    }
    return (*(u16 * *)((u8 *)(D_801951AC) + (0x28))) + 1;
}

static inline u16 *page_text(u16 *cursor, s32 page)
{
    u16 code = *cursor;
    u8 remaining = page - 1;
    while (code != 0x8197) {
        if (code == 0) {
            cursor++;
            remaining--;
        }
        if (remaining == 0) {
            return cursor;
        }
        code = *++cursor;
    }
    return STATE(u16 *, 0x2C);
}

void func_00071344(void)
{
    s32 i, padding;

    func_00051cc0();
    D_801951AC = resource_alloc(0xB0);
    {
        s16 *fields = (s16 *)D_801951AC;
        fields[0] = 0;
        fields[13] = 0;
    }
    STATE(void *, 0x24) = resource_load_decompressed(0x01DEDD82);
    STATE(void *, 0x28) = resource_load_decompressed(0x01E355F4);
    STATE(void *, 0x2C) = resource_load_decompressed(0x01E382D2);
    STATE(void *, 0x30) = resource_load_decompressed(0x01E399EC);
    for (i = 0; i < 6; i++) {
        D_801A2C50[i].text = page_text(STATE(u16 *, 0x30), i + 1);
        D_801A2C50[i].last_row = (u32)strlen((s8 *)D_801A2C50[i].text) / 20 - 1;
    }
    D_801A2C50[2].last_row = 8;
    D_801951AC[0x70] = 2;
    D_801951AC[0x72] = D_801951AC[0x73] = 0;
    D_801951AC[0x74] = 0;
    {
        PageState *state = (PageState *)D_801951AC;
        state->word7C = 0;
        state->word94 = 5;
        state->word98 = D_801A2C50[state->page].last_row;
        state->length = 11;
    }
    {
        PageState *state = (PageState *)D_801951AC;
        state->byte78 = state->byte77 = 1;
        state->word90 = -1;
        state->wordA0 = state->word9C = 5;
    }
    D_801951AC[4] = 0;
    D_801951AC[0x75] = 0;
    {
        PageState *state = (PageState *)D_801951AC;
        state->delta = -8;
        state->wordA4 = 0;
    }
    STATE(s32, 0x88) = 255 + STATE(s8, 0x8C);
    switch (D_801939D1) {
    case 0:
        D_801951AC[0x76] = 12;
        strcpy_0002c950((unsigned char *)(D_801951AC + 0x5C), (const unsigned char *)D_80196A58);
        bcopy(D_80196A58, D_801951AC + 0x34, D_801951AC[0x76] + 1);
        break;
    case 1:
        if (!D_801936AB) {
            D_801939D4 = 1;
            __builtin_memcpy(D_80193BF8, D_801A1B68, 7);
        }
        /* Fall through to the selected character. */
    case 3:
        bcopy(g_player_character_records[D_801939D4].record.name, D_801951AC + 0x5C, 17);
        bcopy(D_801951AC + 0x5C, D_801951AC + 0x34, D_801951AC[0x76] + 1);
        break;
    case 2:
        D_801951AC[0xAA] = 7;
        D_801951AC[0xAB] = 25;
        bcopy(D_801951AC + 0xA8, D_801951AC + 0xAC, 4);
        calendar_gregorian_to_game_date((CalendarDate *)(D_801951AC + 0xAC));
        D_801951AC[0x75] = 1;
        STATE(s16, 0) = 10;
        break;
    }
    padding = 0;
    for (i = 0; i < D_801951AC[0x76]; i++) {
        padding += (D_801951AC + i)[0x5C] == 0;
        if (padding) {
            (D_801951AC + i)[0x5C] = ' ';
        }
    }
    (D_801951AC + D_801951AC[0x76])[0x5C] = 0;
}

static inline void trim_name(s32 length, u8 *text)
{
    s8 buffer[24];
    s32 seen, i;
    u8 *start;
    bzero(buffer, sizeof(buffer));
    seen = 0;
    /* The separate end tests keep the backwards scan indexed in KMC. */
    i = length - 1;
    if (i >= 0) {
        for (;;) {
            u8 *at = text + i;
            if (!seen && *at == ' ') {
                *at = 0;
                if (--i >= 0) {
                    continue;
                }
                break;
            }
            seen++;
            if (--i < 0) {
                break;
            }
        }
    }
    if (text[0] == 0) {
        bcopy(NAME_MENU->default_name, text, length + 1);
    } else {
        u8 *cursor = text;
        start = text;
        seen = 0;
        for (i = 0; i < length; i++, cursor++) {
            if (seen == 0 && *cursor != ' ') {
                start = cursor;
                seen = 1;
            }
        }
        strcpy_0002c950((unsigned char *)buffer, (const unsigned char *)start);
        strcpy_0002c950((unsigned char *)(NAME_MENU->text), (const unsigned char *)buffer);
    }
    text[length] = 0;
}

static inline s32 select_exit(void)
{
    s32 i, found, selection;
    selection = 1;
    if (D_801939D1 == 1 && D_801936AB == 0) {
        found = 0;
        for (i = 0; i < 2; i++) {
            if (!memcmp_0002cc90(D_801A1910[i], NAME_MENU->text, 8)) {
                found++;
                break;
            }
        }
        if (found) {
            selection = i + 2;
        }
    }
    return selection;
}

s32 func_00071744(void)
{
    s32 selection;
    (D_801951AC + D_801951AC[0x76])[0x5C] = 0;
    trim_name(D_801951AC[0x76], D_801951AC + 0x5C);
    switch (D_801939D1) {
    case 0:
        bcopy(D_801951AC + 0x5C, D_80196A58, D_801951AC[0x76] + 1);
        break;
    case 1:
    case 3:
        bcopy(D_801951AC + 0x5C, g_player_character_records[D_801939D4].record.name, D_801951AC[0x76] + 1);
        break;
    case 2:
        break;
    }
    if (func_00046694(0x20)) {
        s32 option, i, found;
        option = 0;
        if (D_801939D1 == 3) {
            found = 0;
            for (i = 0; i < 3; i++) {
                if (!memcmp_0002cc90(D_801A1904[i], D_801951AC + 0x5C, strlen(D_801A1904[i]) + 1)) {
                    found++;
                    break;
                }
            }
            if (found) {
                option = i + 1;
            }
        }

        if (option) {
            switch (option) {
            case 1:
                func_0005c090(0x1C, 1);
                func_0005c090(0x1F, 1);
                func_0005c090(0x20, 1);
                break;
            case 2:
                func_0005c090(0x1C, 1);
                D_80196AE9 = 1;
                break;
            case 3:
                func_0005c090(0x1C, 0);
                func_0005c090(0x1F, 0);
                func_0005c090(0x20, 0);
                break;
            }
        }
    }
    selection = select_exit();
    if (selection == 3) {
        *(s16 *)D_801951AC = 101;
        selection = 0;
    } else {
        if (selection != 1) {
            func_0003fd74(&g_bgm_sound_channel, 1);
        }
        func_00019e10();
        resource_free(*(void **)(D_801951AC + 0x30));
        resource_free(*(void **)(D_801951AC + 0x2C));
        resource_free(*(void **)(D_801951AC + 0x28));
        resource_free(*(void **)(D_801951AC + 0x24));
        resource_free(D_801951AC);
        D_801951AC = 0;
    }
    return selection;
}

void func_00071b20(void) {
    if ((D_801951AC) != ((void *)0) && (*(s16 *)((u8 *)(D_801951AC) + (0))) > 0) { u32 sync = 0xE7000000; u32 cyc = 0xE3000A01; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (sync); _g->second = (0); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (sync); _g->second = (0); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (cyc); _g->second = (0x200000); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (sync); _g->second = (0); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE3001001); _g->second = (0); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE3000C00); _g->second = (0); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE3001201); _g->second = (0); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE200001C); _g->second = (0); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xFCFFFFFF); _g->second = (0xFFFCF279); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (sync); _g->second = (0); }; D_80179018(); { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xD7000000); _g->second = (0x80008000); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (sync); _g->second = (0); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (sync); _g->second = (0); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (cyc); _g->second = (0); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (sync); _g->second = (0); }; func_000754a0(0); D_80180BDC(); } { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (0); };;
}

s16 func_00071d14(void) {
    u16 *p = &D_800E8700;
    s16 r = -1;
    if (*p & 0x800) {
        r = 2;
    } else if (*p & 0x400) {
        r = 3;
    } else if (*p & 0x200) {
        r = 4;
    } else if (*p & 0x100) {
        r = 5;
    } else if (D_800E8100 & 0x8000) {
        r = 0;
    } else if (D_800E8100 & 0x4000) {
        r = 1;
    } else if (D_800E8100 & 0x1000) {
        r = 6;
    } else if (*p & 0x20) {
        r = 7;
    } else if (*p & 0x10) {
        r = 8;
    } else if (*p & 0x2000) {
        r = 9;
    } else if (*p & 2) {
        r = 10;
    } else if (*p & 1) {
        r = 11;
    }
    return r;
}

static inline u16 *find_glyph_page(u16 *cursor, u16 glyph)
{
    u16 code = *cursor;
    while (code != 0x8197) {
        if (code == 0) {
            cursor++;
        }
        if (*cursor == glyph) {
            return cursor + 1;
        }
        code = *++cursor;
    }
    return NAME_MENU->glyph_list + 1;
}

static inline s32 selected_help_index(void)
{
    s32 value = NAME_MENU->column;
    if (value > 0 && NAME_MENU->row == -1) {
        return value;
    }
    if (NAME_MENU->tab == 1) {
        return NAME_MENU->field73 + 7;
    }
    return 6;
}

s32 func_00071e00(void)
{
    u8 *position;
    s32 text_offset;
    s32 result = 0;
    s32 previous_row, previous_column, was_on_first_header, sound, index, selection, active_panels;
    s32 value;
    u8 mapped_column;
    s32 help_id;
    u8 page;
    u16 *cells;
    s32 glyph_row;
    Panel *panel;
    if (!D_801951AC) {
        return 0;
    }
    switch (NAME_MENU->phase) {
    case 0:
        panel_create(0x400, 0, func_000762d8, 30, 80, 290, 224);
        panel_create(3, 0, func_00075f78, 92, 40, 228, 64);
        panel_create(5, 3, func_00075998, 0, 0, 319, 239);
        NAME_MENU->flags = 1;
        NAME_MENU->phase++;
        break;
    case 1:
        if (!NAME_MENU->step) {
            NAME_MENU->phase++;
        }
        break;
    case 2:
        was_on_first_header = 0;
        if (NAME_MENU->row == -1) {
            was_on_first_header = NAME_MENU->column == 0;
        }
        previous_row = NAME_MENU->row;
        previous_column = NAME_MENU->column;
        switch ((s16)(func_00071d14() + 1)) {
        case 0:
        case 2:
        case 8:
        case 9:
        case 10:
            break;
        case 1:
            sound = 1;
            if (NAME_MENU->fieldA4 != 0) {
                break;
            }
            if (NAME_MENU->row < 0) {
                switch (NAME_MENU->column) {
                case 0:
                    sound = 2;
                    if (NAME_MENU->caret > 0) {
                        NAME_MENU->caret--;
                    } else {
                        sound = 0;
                    }
                    break;
                case 1:
                    sound = 2;
                    if (NAME_MENU->caret < NAME_MENU->length - 1) {
                        NAME_MENU->caret++;
                    } else {
                        sound = 0;
                    }
                    break;
                case 2:
                    for (index = NAME_MENU->length - 1; index > NAME_MENU->caret; index--) {
                        text_offset = index + NAME_TEXT_OFFSET;
                        position = D_801951AC + text_offset;
                        *position = position[-1];
                    }
                    NAME_MENU->text[NAME_MENU->caret] = ' ';
                    break;
                case 3:
                    if (NAME_MENU->caret > 0) {
                        NAME_MENU->caret--;
                        for (index = NAME_MENU->caret; index < NAME_MENU->length - 1; index++) {
                            text_offset = index + NAME_TEXT_OFFSET;
                            position = D_801951AC + text_offset;
                            *position = position[1];
                        }
                        NAME_MENU->text[NAME_MENU->length - 1] = ' ';
                    }
                    break;
                case 4:
                    for (index = NAME_MENU->caret; index < NAME_MENU->length - 1; index++) {
                        text_offset = index + NAME_TEXT_OFFSET;
                        position = D_801951AC + text_offset;
                        *position = position[1];
                    }
                    NAME_MENU->text[NAME_MENU->length - 1] = ' ';
                    break;
                case 5:
                    func_00072f10(90);
                    break;
                }
                if (sound == 2) {
                    func_0003fb94(&D_800EB240, 2);
                } else if (sound == 1) {
                    func_0003fb94(&D_800EB240, 6);
                }
            } else {
                func_0003fb94(&D_800EB240, 6);
                if (NAME_MENU->tab == 2) {
                    page = 6;
                } else {
                    page = NAME_MENU->page;
                }
                glyph_row = NAME_MENU->row;
                cells = D_801A2C50[page].text + glyph_row * 10;
                {
                    NameMenu *keyboard = NAME_MENU;
                    NameMenu *dest;
                    s32 mode = NAME_MENU->tab;
                    if (mode == 1) {
                        keyboard->saved_row = glyph_row;
                        keyboard->tab++;
                        keyboard->saved_column = keyboard->column;
                        dest = NAME_MENU;
                        dest->term1E = 0;
                        dest->glyph = cells[NAME_MENU->column];
                        NAME_MENU->column = 0;
                        NAME_MENU->row = 0;
                        D_801A2C50[6].text = find_glyph_page(NAME_MENU->glyph_list, dest->glyph);
                        D_801A2C50[6].last_row = (u32)strlen((s8 *)D_801A2C50[6].text) / 20 - 1;
                        NAME_MENU->last_row = D_801A2C50[6].last_row;
                    } else {
                        NAME_MENU->text[NAME_MENU->caret] = D_801A18D0[NAME_MENU->row][NAME_MENU->column];
                        if (NAME_MENU->caret < NAME_MENU->length - 1) {
                            NAME_MENU->caret++;
                        }
                    }
                }
            }
            break;
        case 3:
            if (NAME_MENU->row >= 0) {
                if (--NAME_MENU->row >= 0) {
                    if (NAME_MENU->row < NAME_MENU->first_row) {
                        NAME_MENU->first_row = NAME_MENU->row;
                    }
                    if (NAME_MENU->row >= 0) {
                        break;
                    }
                }
                {
                    TenKeys keys = D_801A1BA0;
                    mapped_column = keys.key[NAME_MENU->column];
                    NAME_MENU->column = mapped_column;
                    NAME_MENU->last_column = 5;
                }
            }
            break;
        case 4:
            if (NAME_MENU->row < NAME_MENU->last_row) {
                if (++NAME_MENU->row == NAME_MENU->first_row + NAME_MENU->visible_rows) {
                    NAME_MENU->first_row++;
                }
                if (NAME_MENU->row == 0) {
                    SixKeys keys = D_801A1BAC;
                    if (NAME_MENU->row != NAME_MENU->first_row) {
                        NAME_MENU->row = NAME_MENU->first_row;
                    }
                    mapped_column = keys.key[NAME_MENU->column];
                    NAME_MENU->column = mapped_column;
                    NAME_MENU->last_column = 9;
                }
            }
            break;
        case 5:
            if (NAME_MENU->column != 0) {
                NAME_MENU->column--;
            } else {
                NAME_MENU->column = NAME_MENU->last_column;
            }
            break;
        case 6:
            if (NAME_MENU->column < NAME_MENU->last_column) {
                NAME_MENU->column++;
            } else {
                NAME_MENU->column = 0;
            }
            break;
        case 7:
            help_id = selected_help_index() | 0x38000;
            func_0003fb94(&D_800EB240, 16);
            func_00054e24(help_id, 1, 152, 172, 168, 188, 36, 160, 284, 200);
            panel_find_by_id(0x101)->content->field5F4 = 2;
            func_00072f10(80);
            break;
        case 11:
            if (NAME_MENU->caret > 0) {
                func_0003fb94(&D_800EB240, 2);
                NAME_MENU->caret--;
            }
            break;
        case 12:
            if (NAME_MENU->caret < NAME_MENU->length - 1) {
                func_0003fb94(&D_800EB240, 2);
                NAME_MENU->caret++;
            }
            break;
        }
        if (result == 0 &&
            (previous_row != NAME_MENU->row ||
             previous_column != NAME_MENU->column)) {
            /* Retail clears this flag on both paths before playing the move sound. */
            s32 suppress_move_sound = was_on_first_header;
            if (was_on_first_header) {
                suppress_move_sound = 0;
            }
            if (!suppress_move_sound) {
                func_0003fb94(&D_800EB240, 2);
            }
        }
        break;
    case 10:
        panel_create(3, 0, func_00075b50, 104, 100, 208, 132);
        panel_create(3, 0, func_00075b9c, 112, 80, 200, 104);
        panel_create(5, 3, func_00075998, 0, 0, 319, 239);
        NAME_MENU->phase++;
        break;
    case 11:
        switch (func_00071d14()) {
        case 0:
            func_0003fb94(&D_800EB240, 0);
            NAME_MENU->adjusted.year = 233;
            if (NAME_MENU->adjusted.month < 4 || (NAME_MENU->adjusted.month == 4 && NAME_MENU->adjusted.day < 2)) {
                NAME_MENU->adjusted.year = 234;
            }
            bcopy(&NAME_MENU->adjusted, D_80196A72, 4);
            NAME_MENU->phase = 99;
            break;
        case 2:
            if (NAME_MENU->caret == 0) {
                value = NAME_MENU->date.month;
                value++;
                if (value >= 13) {
                    value = 12;
                } else {
                    func_0003fb94(&D_800EB240, 6);
                }
                NAME_MENU->date.month = value;
                if (NAME_MENU->date.day > D_801A18C0[NAME_MENU->date.month]) {
                    NAME_MENU->date.day = D_801A18C0[NAME_MENU->date.month];
                }
            } else {
                value = NAME_MENU->date.day;
                if (NAME_MENU->caret == 2) {
                    value++;
                } else {
                    value += 10;
                }
                if (value > D_801A18C0[NAME_MENU->date.month]) {
                    value = D_801A18C0[NAME_MENU->date.month];
                } else {
                    func_0003fb94(&D_800EB240, 6);
                }
                NAME_MENU->date.day = value;
            }
            break;
        case 3:
            if (NAME_MENU->caret == 0) {
                value = NAME_MENU->date.month;
                value--;
                if (value <= 0) {
                    value = 1;
                } else {
                    func_0003fb94(&D_800EB240, 6);
                }
                NAME_MENU->date.month = value;
                if (NAME_MENU->date.day > D_801A18C0[NAME_MENU->date.month]) {
                    NAME_MENU->date.day = D_801A18C0[NAME_MENU->date.month];
                }
            } else {
                value = NAME_MENU->date.day;
                if (NAME_MENU->caret == 2) {
                    value--;
                } else {
                    value -= 10;
                }
                if (value <= 0) {
                    value = 1;
                } else {
                    func_0003fb94(&D_800EB240, 6);
                }
                NAME_MENU->date.day = value;
            }
            break;
        case 5:
            NAME_MENU->caret = (NAME_MENU->caret + 1) % 3;
            func_0003fb94(&D_800EB240, 2);
            break;
        case 4:
            NAME_MENU->caret--;
            if (NAME_MENU->caret == 255) {
                NAME_MENU->caret = 2;
            }
            func_0003fb94(&D_800EB240, 2);
            break;
        }
        bcopy(&NAME_MENU->date, &NAME_MENU->adjusted, 4);
        calendar_gregorian_to_game_date(&NAME_MENU->adjusted);
        break;
    case 80:
        NAME_MENU->phase++;
        func_00072f10(88);
        break;
    case 81:
        if (!panel_find_by_id(0x101)) {
            func_00072f3c();
        }
        break;
    case 87:
        active_panels = 0;
        panel = panel_find_by_id(0x106);
        if (panel) {
            active_panels = ((u16)panel->field28) != 0;
        }
        if (!active_panels) {
            func_00072f3c();
        }
        break;
    case 88:
        active_panels = 0;
        panel = panel_find_by_id(0x101);
        if (panel) {
            active_panels = ((u16)panel->field28) != 0;
        }
        panel = panel_find_by_id(0x2000);
        if (panel) {
            active_panels += ((u16)panel->field28) != 0;
        }
        panel = panel_find_by_id(0x2001);
        if (panel) {
            active_panels += ((u16)panel->field28) != 0;
        }
        if (!active_panels) {
            func_00072f3c();
        }
        break;
    case 89:
        panel = panel_list_get_tail();
        if (!panel || *(u16 *)&panel->field28 == 0) {
            func_00072f3c();
        }
        break;
    case 90:
        bcopy(NAME_MENU->text, NAME_MENU->saved_name, NAME_MENU->length + 1);
        trim_name(NAME_MENU->length, NAME_MENU->text);
        strcpy_0002c950((unsigned char *)D_80193A78, (const unsigned char *)NAME_MENU->text);
        selection = select_exit();
        if (selection == 3) {
            func_00054d64(0x10088, 1, 56, 130, 264, 170);
            NAME_MENU->phase = 92;
        } else if (selection == 2) {
            func_00054d64(0x10089, 1, 56, 130, 264, 170);
            NAME_MENU->phase++;
        } else {
            func_00054d64(0x10001, 1, 56, 130, 264, 170);
            NAME_MENU->phase++;
        }
        break;
    case 91:
        if ((s32)g_panel_list->fieldD4 != -1) {
            if (g_panel_list->fieldD4 == 1) {
                bcopy(NAME_MENU->saved_name, NAME_MENU->text, NAME_MENU->length + 1);
                func_00072f3c();
            } else {
                NAME_MENU->timer = 30;
                NAME_MENU->phase = 98;
            }
        }
        break;
    case 92:
        if ((s32)g_panel_list->fieldD4 != -1) {
            if (g_panel_list->fieldD4 == 1) {
                bcopy(NAME_MENU->saved_name, NAME_MENU->text, NAME_MENU->length + 1);
                NAME_MENU->row = -1;
                NAME_MENU->column = 5;
                func_00072f3c();
            } else {
                NAME_MENU->phase = 93;
                func_00054d64(0x1008A, 1, 56, 130, 264, 170);
            }
        }
        break;
    case 93:
        if ((s32)g_panel_list->fieldD4 != -1) {
            if (g_panel_list->fieldD4 == 1) {
                bcopy(NAME_MENU->saved_name, NAME_MENU->text, NAME_MENU->length + 1);
                NAME_MENU->row = -1;
                NAME_MENU->column = 5;
                func_00072f3c();
                func_00072f10(89);
            } else {
                NAME_MENU->timer = 30;
                NAME_MENU->phase = 98;
            }
        }
        break;

    case 98:
        if (NAME_MENU->timer) {
            NAME_MENU->timer--;
        } else {
            NAME_MENU->phase++;
        }
        break;
    case 99:
        NAME_MENU->step = 8;
        NAME_MENU->alpha = NAME_MENU->step;
        NAME_MENU->phase++;
        break;
    case 100:
        if (NAME_MENU->alpha >= 255) {
            panel_destroy_all();
            NAME_MENU->phase = -1;
            result = func_00071744();
        }
        break;
    case 101:
        func_00054f10((void *)D_801A1918, 5, 156, 116, 164, 124, 80, 106, 240, 134);
        for (index = 0; index < 2; index++) {
            boot_resource_probe_finalize(index);
        }
        boot_resource_probe_finalize(15);
        boot_resource_probe_finalize(14);
        NAME_MENU->phase++;
        break;
    }
    return result;
}

static void func_00072f10(unsigned short value) {
    unsigned char *state = *(unsigned char **)0x801951AC;
    unsigned short depth = *(unsigned short *)(state + 0x1A);

    *(unsigned short *)(state + 0x1A) = depth + 1;
    ((unsigned short *)(state + 6))[depth] = *(unsigned short *)state;
    *(unsigned short *)state = value;
}

static void func_00072f3c(void) {
    unsigned char *state = *(unsigned char **)0x801951AC;
    unsigned short depth = *(unsigned short *)(state + 0x1A) - 1;

    *(unsigned short *)(state + 0x1A) = depth;
    *(unsigned short *)state = ((unsigned short *)(state + 6))[depth];
}

void func_00072f68(void) {
    if ((D_8019780C) != ((void *)0) && (*(s16 *)((u8 *)(D_8019780C) + (0))) > 0) { u32 sync = 0xE7000000; u32 cyc = 0xE3000A01; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (sync); _g->second = (0); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (sync); _g->second = (0); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (cyc); _g->second = (0x200000); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (sync); _g->second = (0); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE3001001); _g->second = (0); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE3000C00); _g->second = (0); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE3001201); _g->second = (0); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE200001C); _g->second = (0); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xFCFFFFFF); _g->second = (0xFFFCF279); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (sync); _g->second = (0); }; D_80179018(); { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xD7000000); _g->second = (0x80008000); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (sync); _g->second = (0); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (sync); _g->second = (0); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (cyc); _g->second = (0); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (sync); _g->second = (0); }; func_000754a0(1); D_80180BDC(); } { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (0); };;
}

s32 func_0007315c(void)
{
    s32 completed = 0;
    s32 old_note, old_column, old_row, old_slot;
    u8 timer;
    Panel *panel;
    s32 active_panels;

    if (D_8019780C == 0) {
        return 0;
    }
    switch (PAK_MENU->phase) {
    case 0x0:
        panel_create(0x400U, 0U, func_00076cdc, 0x1E, 0x22, 0x122, 0x94);
        panel_create(3U, 0U, func_00076c2c, 0x5C, 0xE, 0xE4, 0x1C);
        PAK_MENU->panel460 = panel_create(0x401U, 0U, func_00077770, 0x60, 0x98, 0xE0, 0xDE);
        PAK_MENU->panel464 = panel_create(0x402U, 0U, func_00077974, 0x28, 0x98, 0x96, 0xDE);
        PAK_MENU->panel468 = panel_create(0x403U, 0U, func_00077b70, 0xAA, 0x98, 0x118, 0xDE);
        PAK_MENU->panel46C = panel_create(3U, 0U, func_00077d78, 0x1E, 0xA0, 0x122, 0xC0);
        PAK_MENU->panel470 = panel_create(3U, 0U, func_00077ef0, 0x1E, 0x88, 0x122, 0xC8);
        func_00074738(PAK_MENU->panel464);
        func_00074738(PAK_MENU->panel468);
        func_00074728(PAK_MENU->panel460);
        func_00074738(PAK_MENU->panel46C);
        func_00074738(PAK_MENU->panel470);
        panel_create(5U, 3U, func_000775b8, 0, 0, 0x13F, 0xEF);
        PAK_MENU->flags = 1;
        PAK_MENU->phase = 1;
        break;
    case 0x1:
        if (PAK_MENU->fade_step == 0) {
            PAK_MENU->phase = 2;
        }
        break;
    case 0x2:
        switch (PAK_MENU->mode) {
        case 0xB:
            func_00074728(PAK_MENU->panel46C);
        case 0x2:
        case 0x9:
        case 0xA:
        case 0xC:
            func_00074728(PAK_MENU->panel464);
            func_00074728(PAK_MENU->panel468);
            func_00074738(PAK_MENU->panel460);
            break;
        case 0x64:
        case 0x74:
            func_00074728(PAK_MENU->panel470);
            break;
        case 0x65:
        case 0x66:
        case 0x67:
        case 0x68:
        case 0x69:
        case 0x6A:
        case 0x6B:
        case 0x6C:
        case 0x73:
        case 0x75:
        case 0x76:
            func_00074728(PAK_MENU->panel46C);
            break;
        case 0x5:
        case 0xE:
            func_00074728(PAK_MENU->panel46C);
        default:
            func_00074738(PAK_MENU->panel464);
            func_00074738(PAK_MENU->panel468);
            func_00074728(PAK_MENU->panel460);
            break;
        }
        old_column = PAK_MENU->column;
        old_note = PAK_MENU->selected_note;
        old_row = PAK_MENU->selected_row;
        old_slot = PAK_MENU->slot;
        switch (PAK_MENU->mode) {
        case 0:
            func_00074374();
            if (func_00074974() != 0) {
                PAK_MENU->mode = 100;
                PAK_MENU->field4C = 0;
            } else {
                if (PAK_MENU->status == 0) {
                    PAK_MENU->mode = 1;
                } else
                    switch ((u32)PAK_MENU->status) {
                    case 1:
                        PAK_MENU->mode = 115;
                        break;
                    case 2:
                        PAK_MENU->mode = 107;
                        break;
                    case 7:
                        PAK_MENU->mode = 108;
                        break;
                    }
            }
            break;
        case 1:
            switch ((s16)(func_00071d14() + 1)) {
            case 1:
                switch (PAK_MENU->column) {
                case 0:
                    PAK_MENU->mode = 2;
                    break;
                case 1:
                    PAK_MENU->mode = 8;
                    break;
                case 2:
                    PAK_MENU->mode = 13;
                    break;
                case 3:
                    func_000740e4(90);
                    break;
                }
                func_0003fb94(&D_800EB240, 6);
                break;
            case 5:
                if (PAK_MENU->column != 0) {
                    PAK_MENU->column--;
                } else {
                    PAK_MENU->column = PAK_MENU->last_column;
                }
                break;
            case 6:
                if (PAK_MENU->column < PAK_MENU->last_column) {
                    PAK_MENU->column++;
                } else {
                    PAK_MENU->column = 0;
                }
                break;
            case 0:
            case 2:
            case 3:
            case 4:
            case 7:
            case 8:
            case 9:
            case 10:
            case 11:
            case 12:
                break;
            }
            break;
        case 2:
            switch ((s16)(func_00071d14() + 1)) {
            case 1:
                if (func_00074634(PAK_MENU->slot)) {
                    PAK_MENU->mode = 3;
                }
                func_0003fb94(&D_800EB240, 6);
                break;
            case 2:
                PAK_MENU->mode = 1;
                func_0003fb94(&D_800EB240, 2);
                break;
            case 5:
            case 6:
                if (PAK_MENU->slot != 0) {
                    PAK_MENU->slot = 0;
                } else {
                    PAK_MENU->slot = 1;
                }
                break;
            case 0:
            case 3:
            case 4:
            case 7:
            case 8:
            case 9:
            case 10:
            case 11:
            case 12:
                break;
            }
            break;
        case 3:
            switch ((s16)(func_00071d14() + 1)) {
            case 1:
                if (PAK_MENU->row_slots[PAK_MENU->selected_row] == -1) {
                    PAK_MENU->mode = 7;
                } else {
                    PAK_MENU->mode = 5;
                }
                func_0003fb94(&D_800EB240, 6);
                break;
            case 2:
                PAK_MENU->mode = 2;
                func_0003fb94(&D_800EB240, 2);
                break;
            case 3:
                if (PAK_MENU->selected_row > 0) {
                    PAK_MENU->selected_row--;
                }
                break;
            case 4:
                if (PAK_MENU->selected_row < PAK_MENU->visible_rows - 1) {
                    PAK_MENU->selected_row++;
                }
                break;
            case 0:
            case 5:
            case 6:
            case 7:
            case 8:
            case 9:
            case 10:
            case 11:
            case 12:
                break;
            }
            break;
        case 5:
            switch (func_00071d14()) {
            case 0:
                PAK_MENU->field449 = PAK_MENU->selected_row + 17;
                PAK_MENU->mode = 6;
                func_0003fb94(&D_800EB240, 6);
                break;
            case 1:
                PAK_MENU->mode = 3;
                func_00074738(PAK_MENU->panel46C);
                func_0003fb94(&D_800EB240, 2);
                break;
            }
            break;
        case 6:
            switch (func_00074f90()) {
            case 1:
                PAK_MENU->mode = 100;
                PAK_MENU->field4C = 0;
                break;
            case 2:
                break;
            default:
                PAK_MENU->mode = 102;
                switch ((u32)PAK_MENU->status) {
                case 0:
                    PAK_MENU->mode = 101;
                    break;
                case 7:
                    PAK_MENU->mode = 108;
                    break;
                case 2:
                    PAK_MENU->mode = 107;
                    break;
                }
            }
            break;
        case 7:
            PAK_MENU->field449 = PAK_MENU->selected_row + 17;
            PAK_MENU->mode = 6;
            break;
        case 8:
            switch ((s16)(func_00071d14() + 1)) {
            case 1:
                if (PAK_MENU->records[PAK_MENU->selected_note].marker != 0 &&
                    func_000745c0(PAK_MENU->selected_note, D_801A1DB8, D_801A1DBC)) {
                    PAK_MENU->mode = 9;
                    func_0003fb94(&D_800EB240, 6);
                }
                break;
            case 2:
                PAK_MENU->mode = 1;
                func_0003fb94(&D_800EB240, 2);
                break;
            case 3:
                if (PAK_MENU->selected_note > 0) {
                    if (--PAK_MENU->selected_note < PAK_MENU->first_row) {
                        PAK_MENU->first_row = PAK_MENU->selected_note;
                    }
                }
                break;
            case 4:
                if (PAK_MENU->selected_note < PAK_MENU->row_count - 1) {
                    if (++PAK_MENU->selected_note == PAK_MENU->first_row + PAK_MENU->visible_rows) {
                        PAK_MENU->first_row++;
                    }
                }
                break;
            case 0:
            case 5:
            case 6:
            case 7:
            case 8:
            case 9:
            case 10:
            case 11:
            case 12:
                break;
            }
            break;
        case 9:
            switch ((s16)(func_00071d14() + 1)) {
            case 1:
                PAK_MENU->mode = 10;
                func_0003fb94(&D_800EB240, 6);
                break;
            case 2:
                PAK_MENU->mode = 8;
                func_0003fb94(&D_800EB240, 2);
                break;
            case 5:
            case 6:
                if (PAK_MENU->slot != 0) {
                    PAK_MENU->slot = 0;
                } else {
                    PAK_MENU->slot = 1;
                }
                break;
            case 0:
            case 3:
            case 4:
            case 7:
            case 8:
            case 9:
            case 10:
            case 11:
            case 12:
                break;
            }
            break;
        case 10:
            if (func_00074634(PAK_MENU->slot)) {
                PAK_MENU->mode = 11;
            } else {
                PAK_MENU->mode = 12;
            }
            break;
        case 11:
            switch (func_00071d14()) {
            case 0:
                PAK_MENU->mode = 12;
                func_0003fb94(&D_800EB240, 6);
                break;
            case 1:
                PAK_MENU->mode = 9;
                func_00074738(PAK_MENU->panel46C);
                func_0003fb94(&D_800EB240, 6);
                break;
            }
            break;
        case 12:
            if (func_00074a9c(PAK_MENU->selected_note)) {
                PAK_MENU->mode = 100;
                PAK_MENU->field4C = 0;
            } else {
                PAK_MENU->mode = 104;
                switch ((u32)PAK_MENU->status) {
                case 0:
                    PAK_MENU->mode = 103;
                    break;
                case 2:
                    PAK_MENU->mode = 107;
                    break;
                }
            }
            break;
        case 13:
            switch ((s16)(func_00071d14() + 1)) {
            case 1:
                if (PAK_MENU->records[PAK_MENU->selected_note].marker != 0) {
                    PAK_MENU->mode = 14;
                    func_0003fb94(&D_800EB240, 6);
                }
                break;
            case 2:
                PAK_MENU->mode = 1;
                func_0003fb94(&D_800EB240, 2);
                break;
            case 3:
                if (PAK_MENU->selected_note > 0) {
                    if (--PAK_MENU->selected_note < PAK_MENU->first_row) {
                        PAK_MENU->first_row = PAK_MENU->selected_note;
                    }
                }
                break;
            case 4:
                if (PAK_MENU->selected_note < PAK_MENU->row_count - 1) {
                    if (++PAK_MENU->selected_note == PAK_MENU->first_row + PAK_MENU->visible_rows) {
                        PAK_MENU->first_row++;
                    }
                }
                break;
            case 0:
            case 5:
            case 6:
            case 7:
            case 8:
            case 9:
            case 10:
            case 11:
            case 12:
                break;
            }
            break;
        case 14:
            switch (func_00071d14()) {
            case 0:
                PAK_MENU->mode = 15;
                func_0003fb94(&D_800EB240, 6);
                break;
            case 1:
                PAK_MENU->mode = 13;
                func_00074738(PAK_MENU->panel46C);
                func_0003fb94(&D_800EB240, 2);
                break;
            }
            break;
        case 15:
            if (func_00074664(PAK_MENU->selected_note)) {
                PAK_MENU->mode = 100;
                PAK_MENU->field4C = 0;
            } else {
                PAK_MENU->mode = 106;
                switch ((u32)PAK_MENU->status) {
                case 0:
                    PAK_MENU->mode = 105;
                    break;
                case 2:
                    PAK_MENU->mode = 107;
                    break;
                }
            }
            break;
        case 100:
            switch (func_00071d14()) {
            case 0:
                if (PAK_MENU->field4C == 2) {
                    func_000740e4(90);
                    func_0003fb94(&D_800EB240, 6);
                    break;
                }
                if (PAK_MENU->field4C == 1) {
                    PAK_MENU->mode = 116;
                    PAK_MENU->field4C = 0;
                    func_0003fb94(&D_800EB240, 6);
                    break;
                }
            case 1:
                PAK_MENU->mode = 0;
                func_00074738(PAK_MENU->panel470);
                func_0003fb94(&D_800EB240, 6);
                break;
            case 2:
                if (PAK_MENU->field4C != 0) {
                    PAK_MENU->field4C--;
                    func_0003fb94(&D_800EB240, 2);
                }
                break;
            case 3:
                if (PAK_MENU->field4C < 2) {
                    PAK_MENU->field4C++;
                    func_0003fb94(&D_800EB240, 2);
                }
                break;
            }
            break;
        case 116:
            switch (func_00071d14()) {
            case 0:
                if (PAK_MENU->field4C == 0) {
                    func_0001aaa0();
                    func_0001b070(&PAK_MENU->file);
                    func_0001aac0();
                }
            case 1:
                PAK_MENU->mode = 0;
                func_00074738(PAK_MENU->panel470);
                func_0003fb94(&D_800EB240, 6);
                break;
            case 2:
                if (PAK_MENU->field4C != 0) {
                    PAK_MENU->field4C = 0;
                    func_0003fb94(&D_800EB240, 2);
                }
                break;
            case 3:
                if (PAK_MENU->field4C == 0) {
                    PAK_MENU->field4C = 1;
                    func_0003fb94(&D_800EB240, 2);
                }
                break;
            }
            break;
        case 101:
        case 102:
        case 103:
        case 104:
        case 105:
        case 106:
        case 107:
        case 108:
        case 115:
        case 117:
        case 118:
            switch (func_00071d14()) {
            case 0:
            case 1:
                PAK_MENU->mode = 0;
                func_00074738(PAK_MENU->panel46C);
                func_0003fb94(&D_800EB240, 6);
                break;
            }
            break;
        }
        if (completed == 0 && (old_column != PAK_MENU->column || old_note != PAK_MENU->selected_note ||
                               old_row != PAK_MENU->selected_row || old_slot != PAK_MENU->slot)) {
            func_0003fb94(&D_800EB240, 2);
        }
        break;
    case 0x5A:
        PAK_MENU->timer = 0x1E;
        PAK_MENU->phase = 0x62;
        break;
    case 0x62:
        timer = PAK_MENU->timer;
        if (timer != 0) {
            PAK_MENU->timer = timer - 1;
        } else {
            PAK_MENU->phase++;
        }
        break;
    case 0x63:
        PAK_MENU->fade_step = 8;
        PAK_MENU->alpha = (s32)PAK_MENU->fade_step;
        PAK_MENU->phase++;
        break;
    case 0x64:
        if (PAK_MENU->alpha >= 0xFF) {
            completed = 1;
            panel_destroy_all();
            PAK_MENU->phase = -1;
            func_00019e10();
            resource_free(PAK_MENU->resource);
            resource_free(D_8019780C);
            D_8019780C = 0;
            break;
        }
        break;
    case 0x50:
        PAK_MENU->phase++;
        func_000740e4(0x58U);
        break;
    case 0x51:
        if (panel_find_by_id(0x101U) == 0) {
            func_00074110();
        }
        break;
    case 0x57:
        active_panels = 0;
        panel = panel_find_by_id(0x106U);
        if (panel != 0) {
            active_panels = (u16)panel->field28 != 0;
        }
        if (active_panels == 0) {
            func_00074110();
        }
        break;
    case 0x58:
        active_panels = 0;
        panel = panel_find_by_id(0x101U);
        if (panel != 0) {
            active_panels = (u16)panel->field28 != 0;
        }
        panel = panel_find_by_id(0x2000U);
        if (panel != 0) {
            active_panels += (u16)panel->field28 != 0;
        }
        panel = panel_find_by_id(0x2001U);
        if (panel != 0) {
            active_panels += (u16)panel->field28 != 0;
        }
        if (active_panels == 0) {
            func_00074110();
        }
        break;
    }
    return completed;
}

static void func_000740e4(unsigned short value) {
    unsigned char *state = *(unsigned char **)0x8019780C;
    unsigned short depth = *(unsigned short *)(state + 0x1A);

    *(unsigned short *)(state + 0x1A) = depth + 1;
    ((unsigned short *)(state + 6))[depth] = *(unsigned short *)state;
    *(unsigned short *)state = value;
}

static void func_00074110(void) {
    unsigned char *state = *(unsigned char **)0x8019780C;
    unsigned short depth = *(unsigned short *)(state + 0x1A) - 1;

    *(unsigned short *)(state + 0x1A) = depth;
    *(unsigned short *)state = ((unsigned short *)(state + 6))[depth];
}

s32 func_0007413c(void) {
    s32 i;
    s32 st;
    D_8017BDC0();
    {
        Pak712 *p = func_00001330(0x47C);
        D_8019780C = (u8 *)p;
        p->h0 = 0;
        p->h1A = 0;
    }
    {
        void *c = D_8009DD38(0x1DEDD82);
        Pak712 *p = (Pak712 *)D_8019780C;
        D_8019780C[4] = 0;
        p->chunk = c;
        p->x30 = 4;
        p->x34 = 0x10;
        p->x3C = 1;
        p->x24 = 0;
        p->x38 = 3;
        p->x40 = 0;
        p->x44 = 0;
        p->x48 = 0;
        p->x4C = 0;
        p->x50 = 0;
    }
    D_8019780C[0x20] = 0;
    (*(s8 *)((u8 *)(D_8019780C) + (0x2C))) = -8;
    (*(s32 *)((u8 *)(D_8019780C) + (0x28))) = (*(s8 *)((u8 *)(D_8019780C) + (0x2C))) + 0xFF;
    bzero(D_8019780C + 0x54, 0x200);
    bzero(D_8019780C + 0x254, 0x10);
    {
        u8 *b = D_8019780C;
        for (i = 0; i < 4; i++) {
            (*(s32 *)((u8 *)(b) + (i * 4 + 0x450))) = -1;
        }
    }
    for (i = 0; i < 16; i++) {
        ((PakNotes712 *)D_8019780C)->notes[i].b[0] = 0xFF;
    }
    (*(s32 *)((u8 *)(D_8019780C) + (0x46C))) = 0;
    (*(s32 *)((u8 *)(D_8019780C) + (0x460))) = 0;
    (*(s32 *)((u8 *)(D_8019780C) + (0x468))) = 0;
    (*(s32 *)((u8 *)(D_8019780C) + (0x464))) = 0;
    (*(s32 *)((u8 *)(D_8019780C) + (0x470))) = 0;
    (*(s32 *)((u8 *)(D_8019780C) + (0x438))) = 0;
    func_000744c0();
    func_00074374();
    (*(s32 *)((u8 *)(D_8019780C) + (0x478))) = 0;
    (*(s32 *)((u8 *)(D_8019780C) + (0x474))) = 0;
    if (func_00074974() != 0) {
        goto retry;
    }
    st = (*(s32 *)((u8 *)(D_8019780C) + (0x438)));
    if (st != 1) {
        if (st != 0) {
            if (st == 2) {
                (*(s32 *)((u8 *)(D_8019780C) + (0x3C))) = 0x6B;
            }
        } else {
            (*(s32 *)((u8 *)(D_8019780C) + (0x3C))) = 1;
        }
    } else if (func_00074974() != 0) {
    retry:
        (*(s32 *)((u8 *)(D_8019780C) + (0x3C))) = 0x64;
        (*(s32 *)((u8 *)(D_8019780C) + (0x4C))) = 0;
    } else {
        s32 t = (*(s32 *)((u8 *)(D_8019780C) + (0x438)));
        if (t == st) {
            goto done;
        }
        if (t == 0) {
            goto zero;
        }
        if (t == 2) {
            goto two;
        }
        return 0;
    zero:
        (*(s32 *)((u8 *)(D_8019780C) + (0x3C))) = st;
        return 0;
    two:
        (*(s32 *)((u8 *)(D_8019780C) + (0x3C))) = 0x6B;
        return 0;
    done:
        func_000016C4((*(void * *)((u8 *)(D_8019780C) + (0x1C))));
        func_000016C4(D_8019780C);
        D_8019780C = ((void *)0);
        return 1;
    }
    return 0;
}

static void func_00074374(void) {
    Rec712 *r;
    r = D_80074AD4(0);
    if (r != ((void *)0)) {
        *(Rec712 *)(D_8019780C + 0x264) = *r;
    } else {
        D_8019780C[0x264] = 0xFF;
    }
    func_000016C4(r);
    r = D_80074AD4(1);
    if (r != ((void *)0)) {
        *(Rec712 *)(D_8019780C + 0x27E) = *r;
    } else {
        D_8019780C[0x27E] = 0xFF;
    }
    func_000016C4(r);
}

static void func_000744c0(void) {
    bzero(D_8019780C + 0x43C, 0x11);
    D_8019780C[0x43C] = 0x28;
    D_8019780C[0x43D] = 0x20;
    D_8019780C[0x43E] = 0x2B;
    D_8019780C[0x43F] = 0x1E;
    D_8019780C[0x440] = 0x1B;
    D_8019780C[0x441] = 0x1A;
    D_8019780C[0x442] = 0x2D;
    D_8019780C[0x443] = 0x2D;
    D_8019780C[0x444] = 0x25;
    D_8019780C[0x445] = 0x1E;
    D_8019780C[0x446] = 0x16;
    D_8019780C[0x447] = 0x14;
    D_8019780C[0x448] = 0xF;
    D_8019780C[0x449] = 0x11;
}

s32 func_000745c0(s32 i, void *a, void *b) {
    s32 o = i * 32 + 0x54;
    s32 r;
    if (memcmp_0002cc90(a, D_8019780C + o + 8, 2) != 0) {
        r = 0;
    } else {
        r = memcmp_0002cc90(b, D_8019780C + o + 4, 4) == 0;
    }
    return r;
}

static s32 func_00074634(s32 i) {
    u8 *b = D_8019780C;
    u8 *g = b + i * 26;
    return g[0x264] != 0xFF;
}

static s32 func_00074664(s32 k) {
    s32 r = 0;
    s32 o;
    s32 v;
    (*(s32 *)((u8 *)(D_8019780C) + (0x438))) = 0;
    func_0001aaa0();
    func_0001afd0((struct NUContPakFile *)(D_8019780C + 0x254), 0);
    v = (*(s32 *)((u8 *)(D_8019780C) + (0x25C)));
    if (v != 0) {
        (*(s32 *)((u8 *)(D_8019780C) + (0x438))) = v;
        r = v == 10;
    } else {
        o = k * 32 + 0x54;
        func_0001b240(D_8019780C + o + 8, D_8019780C + o + 4);
        func_0001b2e0((struct NUContPakFile *)(D_8019780C + 0x254), D_8019780C + o + 0xE, D_8019780C + o + 0xA);
        if ((*(s32 *)((u8 *)(D_8019780C) + (0x25C))) != 0) {
            (*(s32 *)((u8 *)(D_8019780C) + (0x438))) = (*(s32 *)((u8 *)(D_8019780C) + (0x25C)));
        }
        func_0001aac0();
    }
    return r;
}

static void func_00074728(void *state)
{
    unsigned char *flags = (unsigned char *)state + 0x14;

    *flags |= 0x80;
}

static void func_00074738(void *state)
{
    unsigned char *flags = (unsigned char *)state + 0x14;

    *flags &= 0x7F;
}

static inline s32 IsGameNote712(s32 i, void *a, void *b) {
    s32 o = i * 32 + 0x54;
    s32 r;
    if (memcmp_0002cc90(a, D_8019780C + o + 8, 2) != 0) {
        r = 0;
    } else {
        r = memcmp_0002cc90(b, D_8019780C + o + 4, 4) == 0;
    }
    return r;
}

static void func_00074748(void) {
    s32 i;
    Rec712 rec;
    {
        u8 *b = D_8019780C;
        for (i = 0; i < 4; i++) {
            (*(s32 *)((u8 *)(b) + (i * 4 + 0x450))) = -1;
        }
    }
    for (i = 0; i < 16; i++) {
        (*(s32 *)((u8 *)(D_8019780C) + (0x258))) = i;
        func_0001b320((struct NUContPakFile *)(D_8019780C + 0x254), &((PakNotes712 *)D_8019780C)->st[i]);
        if ((*(s32 *)((u8 *)(D_8019780C) + (0x25C))) != 0) {
            bzero(&((PakNotes712 *)D_8019780C)->st[i], 0x20);
            ((PakNotes712 *)D_8019780C)->notes[i].b[0] = 0xFF;
        } else if (IsGameNote712(i, D_801A1DB8, D_801A1DBC)) {
            s32 e;
            *(s32 *)((((PakNotes712 *)D_8019780C)->st[i].pad4[0x17] << 2) + D_8019780C + 0x40C) = i;
            func_0001b240(D_801A1DB8, D_801A1DBC);
            func_0001b0a0((struct NUContPakFile *)(D_8019780C + 0x254), (u8 *)&((PakNotes712 *)D_8019780C)->st[i] + 0xE, (u8 *)&((PakNotes712 *)D_8019780C)->st[i] + 0xA, 0,
                          ((PakNotes712 *)D_8019780C)->st[i].size);
            if ((e = (*(s32 *)((u8 *)(D_8019780C) + (0x25C)))) != 0) {
                (*(s32 *)((u8 *)(D_8019780C) + (0x438))) = e;
            } else {
                func_0001b290((struct NUContPakFile *)(D_8019780C + 0x254), 0, 0x20, (u8 *)&rec, 0);
                *(Rec712 *)&((PakNotes712 *)D_8019780C)->notes[i] = rec;
                if ((e = (*(s32 *)((u8 *)(D_8019780C) + (0x25C)))) != 0) {
                    (*(s32 *)((u8 *)(D_8019780C) + (0x438))) = e;
                }
            }
        }
    }
}

s32 func_00074974(void)
{
    s32 status, mode;

    bzero(D_8019780C + 0x54, 0x200);
    bzero(D_8019780C + 0x254, 0x10);
    STATE_WORD(0x438) = 0;
    func_0001aaa0();
    func_0001afd0(PAK_FILE, 0);
    mode = PAK_FILE->type;
    if (mode == 1) {
        status = PAK_FILE->error;
        if (status != 0) {
            if (status != 2 || STATE_WORD(0x474) != 0) {
                STATE_WORD(0x438) = status;
                goto done;
            }
            STATE_WORD(0x474) = 1;
        }
        func_00074748();
        STATE_WORD(0x478) = func_0001b030(PAK_FILE);
        if (PAK_FILE->error != 0) {
            if (PAK_FILE->error < 0) {
                goto done;
            }
            if (PAK_FILE->error < 6) {
                STATE_WORD(0x438) = PAK_FILE->error;
            }
        }
    } else {
        status = PAK_FILE->error;
        if (((u32)status - 10) < 2) {
            STATE_WORD(0x438) = 10;
        } else if (mode == 0) {
            STATE_WORD(0x438) = 1;
        } else {
            STATE_WORD(0x438) = status;
        }
    }
done:
    func_0001aac0();
    return STATE_WORD(0x438) == 10;
}

static inline s32 pak_notes_changed(void)
{
    u8 states[16][0x20];
    s32 i;
    s32 status;
    s32 changed = 0;
    for (i = 0; i < 16; i++) {
        PAK_FILE->file_no = i;
        func_0001b320(PAK_FILE, states[i]);
        if ((status = PAK_FILE->error) != 0) {
            PAK_STATUS = status;
            changed = 1;
            break;
        }
    }
    if (changed != 0) {
        return 1;
    }
    for (i = 0; i < 16; i++) {
        if (memcmp_0002cc90(&NOTES[i], states[i], 0x20) != 0) {
            changed = 1;
            break;
        }
    }
    return changed != 0;
}

static inline void refresh_headers(void)
{
    NoteHeader *header = D_80074AD4(0);
    if (header) {
        *(NoteHeader *)(D_8019780C + 0x264) = *header;
    } else {
        D_8019780C[0x264] = 0xFF;
    }
    resource_free(header);
    header = D_80074AD4(1);
    if (header) {
        *(NoteHeader *)(D_8019780C + 0x27E) = *header;
    } else {
        D_8019780C[0x27E] = 0xFF;
    }
    resource_free(header);
}

s32 func_00074a9c(s32 note)
{
    s32 result = 0;
    u8 *save = resource_alloc(NOTE_SIZE(note));
    u8 *payload = save + 0x20;
    NoteHeader *header = (NoteHeader *)save;
    u16 first, second;
    s32 status;

    PAK_STATUS = 0;
    func_0001aaa0();
    func_0001afd0(PAK_FILE, 0);
    if ((status = PAK_FILE->error) != 0) {
        PAK_STATUS = status;
    }
    switch ((u32)PAK_STATUS) {
    case 2:
        if (pak_notes_changed()) {
            break;
        }
        /* Fall through after the note directory has been checked. */
    case 0:
        func_0001b240(D_801A1DB8, D_801A1DBC);
        func_0001b0a0(PAK_FILE, (u8 *)&NOTES[note] + 14, (u8 *)&NOTES[note] + 10, 0,
                      NOTE_SIZE(note));
        if (PAK_FILE->error != 0) {
            PAK_STATUS = PAK_FILE->error;
        } else {
            func_0001b290(PAK_FILE, 0, NOTE_SIZE(note), save, 0);
            if ((status = PAK_FILE->error) != 0) {
                PAK_STATUS = status;
                break;
            }
            first = D_80075AC4(payload + 12, 0x1844);
            second = D_80075B60(payload + 12, 0x1844);
            if (((u16 *)payload)[0] == first && ((u16 *)payload)[1] == second) {
                u8 *state = D_8019780C;
                ((u16 *)payload)[0] += SAVE_OFFSET(state);
                ((u16 *)payload)[1] += SAVE_OFFSET(state);
                func_0001a4f0(SAVE_OFFSET(state), payload, 0x1850, 1);
                *(NoteHeader *)(SAVE_SLOT * 26 + D_8019780C + 0x264) = *header;
            }
        }
        break;
    case 10:
        result = 1;
        break;
    }
    func_0001aac0();
    resource_free(save);
    refresh_headers();
    return result;
}

static inline s32 PakChanged712(void) {
    u8 states[16][0x20];
    s32 i;
    s32 v;
    s32 err = 0;
    for (i = 0; i < 16; i++) {
        (*(s32 *)((u8 *)(D_8019780C) + (0x258))) = i;
        func_0001b320((struct NUContPakFile *)(D_8019780C + 0x254), states[i]);
        if ((v = (*(s32 *)((u8 *)(D_8019780C) + (0x25C)))) != 0) {
            (*(s32 *)((u8 *)(D_8019780C) + (0x438))) = v;
            err = 1;
            break;
        }
    }
    if (err != 0) {
        return 1;
    }
    for (i = 0; i < 16; i++) {
        if (memcmp_0002cc90(&((PakNotes712 *)D_8019780C)->st[i], states[i], 0x20) != 0) {
            err = 1;
            break;
        }
    }
    return err != 0;
}

static s32 func_00074f90(void) {
    s32 r;
    u8 *save;
    s32 i;
    s32 v;
    if ((*(s32 *)((u8 *)(D_8019780C + (*(s32 *)((u8 *)(D_8019780C) + (0x50))) * 4) + (0x450))) == -1) {
        s32 code = 0;
        s32 n = 0;
        s32 j;
        for (j = 0; j < 16; j++) {
            n += (*(u16 *)((u8 *)(D_8019780C + j * 32) + (0x5C))) != 0;
        }
        if (n == 16) {
            code = 0x76;
        }
        if (code != 0) {
            (*(s32 *)((u8 *)(D_8019780C) + (0x3C))) = code;
            return 2;
        }
    }
    save = func_00001330(0x1900);
    func_0001a4f0((*(s32 *)((u8 *)(D_8019780C) + (0x48))) * 0x1850 + 0x10, save + 0x20, 0x1850, 0);
    ((SaveHdr712 *)save)->sum0 = D_80075AC4(save + 0x2C, 0x1844);
    ((SaveHdr712 *)save)->sum1 = D_80075B60(save + 0x2C, 0x1844);
    ((SaveHdr712 *)save)->rec = *(Rec712 *)(D_8019780C + (*(s32 *)((u8 *)(D_8019780C) + (0x48))) * 26 + 0x264);
    (*(s32 *)((u8 *)(D_8019780C) + (0x438))) = 0;
    func_0001aaa0();
    func_0001afd0((struct NUContPakFile *)(D_8019780C + 0x254), 0);
    r = 0;
    if ((v = (*(s32 *)((u8 *)(D_8019780C) + (0x25C)))) != 0) {
        (*(s32 *)((u8 *)(D_8019780C) + (0x438))) = v;
    }
    switch ((*(u32 *)((u8 *)(D_8019780C) + (0x438)))) {
        case 2:
            if (PakChanged712()) {
                break;
            }
        case 0:
            func_0001b240(D_801A1DB8, D_801A1DBC);
            func_0001b0a0((struct NUContPakFile *)(D_8019780C + 0x254), D_8019780C + 0x43C, (u8 *)D_801A2464, 1, 0x1900);
            if ((v = (*(s32 *)((u8 *)(D_8019780C) + (0x25C)))) != 0) {
                (*(s32 *)((u8 *)(D_8019780C) + (0x438))) = v;
            } else {
                func_0001b290((struct NUContPakFile *)(D_8019780C + 0x254), 0, 0x1900, save, 1);
                if ((v = (*(s32 *)((u8 *)(D_8019780C) + (0x25C)))) != 0) {
                    (*(s32 *)((u8 *)(D_8019780C) + (0x438))) = v;
                }
            }
            break;
        case 10:
            r = 1;
            break;
    }
    func_0001aac0();
    func_000016C4(save);
    return r;
}
