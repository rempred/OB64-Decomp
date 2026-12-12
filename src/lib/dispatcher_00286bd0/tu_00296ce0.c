#include "common/types.h"
#include "game/cutscene_panels.h"
#include "game/ovl14_names.h"
#include "game/scenario_loader_draw.h"
#include "game/combat_draw_commands.h"
#include "game/chapter_card.h"

static const u8 rodata_0029a070[16] = "Saldian\0Virago";
extern s8 *D_8023E0F0[];

void *cutscene_find_character_by_class(s32);
void *resource_alloc(u32 bytes);
void bzero(void *dst, s32 bytes);
void func_00294E04(void *p);
void D_8017C4B4(int);
void D_801793AC(u8 *text, s32 x, s32 y);
struct PanelContent * func_002952D4(struct PanelContent *, s32);
void D_8017CBE8(struct Panel *, struct PanelContent *);
struct PanelContent *func_00295A54(struct PanelContent *, int);
void func_0004f2ac(u8 *text, s32 x, s32 y);
void func_000577a0(s32 x, s32 y);
int event_flag_test(s16 flag);
void func_002935F8(s16 x, s16 y, u8 a);
void func_002918F4(u8, s32, s32, s32, s32);
u8 func_00042c30(void);
void func_00052ae8(Panel *, PanelContent *);
void func_00293208(Panel *);
u8 D_8016CD30(void);

u8 *func_00296CE0(s16 subject)
{
    u8 *name;

    if (subject == 0xDC) {
        subject = 0x6D;
    }
    if (subject == 0xDD) {
        subject = 0x63;
    }
    name = cutscene_find_character_by_class(subject);
    if (subject == 0x51) {
        if (name == 0) {
            name = cutscene_find_character_by_class(0x52);
            if (name == 0) {
                name = cutscene_find_character_by_class(0x53);
            }
        }
    }
    if (subject == 0x4D) {
        name = (u8 *)rodata_0029a070;
    } else if (subject == 0x64) {
        name = (u8 *)rodata_0029a070 + 8;
    }
    return name;
}

static inline u8 *subject_name(s16 subject) {
    u8 *name;

    if (subject == 0xDC) {
        subject = 0x6D;
    }
    if (subject == 0xDD) {
        subject = 0x63;
    }
    name = cutscene_find_character_by_class(subject);
    if (subject != 0x51) {
        goto named;
    }
    if (name != 0) {
        goto named;
    }
    name = cutscene_find_character_by_class(0x52);
    if (!name) {
        name = cutscene_find_character_by_class(0x53);
    }
named:
    if (subject == 0x4D) {
        name = (u8 *)rodata_0029a070;
    } else if (subject == 0x64) {
        name = (u8 *)rodata_0029a070 + 8;
    }
    return name;
}

PanelContent *func_00296DB0(Panel *panel, s32 key) {
    PanelSubject *subject = g_cutscene_panel_position_state->subjects[g_cutscene_panel_position_state->field23D];
    s32 display_key;
    PanelContent *content;
    u8 *third;

    panel->content = resource_alloc(sizeof(PanelContent));
    bzero(panel->content, sizeof(PanelContent));
    /* KMC barrier: group the key initialization with the first layout byte. */
    do {
        content = panel->content;
        display_key = key & 0xFF;
        content->key = key;
        content->field5F3 = 26;
    } while (0);
    content->field5F6 = 16;
    content->field5FE = 2;
    content->field5F4 = 3;
    /* KMC retains the observed low-byte mask for this byte store. */
    *(volatile u8 *)&content->field5FD = display_key;
    content->field5F0 = 0;
    panel->field25 = 5;
    content->field5F5 = 5;
    content->field5F2 = 0x30;
    strcpy_0002c950((unsigned char *)content->text, (const unsigned char *)D_8023E0F0[subject->pad00[2]]);
    strcpy_0002c950((unsigned char *)content->text + 0x24, (const unsigned char *)D_8023E0F0[subject->pad00[3]]);
    {
        s8 *label = (s8 *)subject_name(subject->field2C);
        third = content->text + 0x48;
        strcpy_0002c950((unsigned char *)third, (const unsigned char *)label);
    }
    content->rows[0] = content->text;
    content->rows[1] = content->text + 0x24;
    content->rows[2] = third;
    if (!content->rows[0][0] && !content->rows[0][1] &&
        !content->rows[1][0] && !content->rows[1][1]) {
        u8 *second = content->rows[1];
        content->rows[1] = third;
        content->rows[2] = second;
    }
    return content;
}

void func_00296F98(struct Panel *panel, s32 k) {
    u8 *o = (u8 *)panel;
    s16 *e = (s16 *)(k * 2 + (s32)o);
    if (e[0xC] != 0) {
        func_00294E04((*(void * *)((u8 *)(o) + (0xD0))));
        D_8017C4B4(e[0xC]);
        D_801793AC(panel->content->rows[0], (*(s32 *)((u8 *)(o) + (0x2C))) + 4, (*(s32 *)((u8 *)(o) + (0x30))) + 4);
        func_00291194(1, panel);
    }
}

void func_0029700C(struct Panel *panel, s32 k) {
        s16 *e = (s16 *)(k * 2 + (s32)panel);
    if (e[0xC] != 0) {
        PanelContent *p = panel->content;
        func_002952D4(p, (*(u16 *)((u8 *)(g_cutscene_panel_params) + (0x1A))));
        D_8017C4B4(e[0xC]);
        D_801793AC(panel->content->rows[0], (*(s32 *)((u8 *)(panel) + (0x2C))) + 4, (*(s32 *)((u8 *)(panel) + (0x30))) + 4);
        D_8017CBE8(panel, p);
    }
}

void func_0029709C(struct Panel *panel, s32 k) {
        s16 *e = (s16 *)(k * 2 + (s32)panel);
    if (e[0xC] != 0) {
        PanelContent *p = panel->content;
        func_00295A54(p, (*(u16 *)((u8 *)(g_cutscene_panel_params) + (0x1C))));
        D_8017C4B4(e[0xC]);
        D_801793AC(panel->content->rows[0], (*(s32 *)((u8 *)(panel) + (0x2C))) + 4, (*(s32 *)((u8 *)(panel) + (0x30))) + 4);
        D_8017CBE8(panel, p);
    }
}

void func_0029712C(struct Panel *panel, s32 k) {
    s16 *e = (s16 *)(k * 2 + (s32)panel);
    s32 i;
    if (e[0xC] != 0) {
        D_8017C4B4(e[0xC]);
        for (i = 0; i < 2; i++) {
            D_801793AC(panel->content->rows[i], panel->field2C + 4, panel->field30 + 6 + i * 0x11);
        }
    }
}

void func_002971B4(Panel *panel, s32 index) {
    s32 x = 0;
    s32 y = 0;
    s32 cursor_x = 0;
    s32 row;
    s32 selected;
    PanelContent *content;
    s16 kind;

    if (PANEL_ALPHA(panel, index) == 0) {
        return;
    }
    content = panel->content;
    kind = content->field5FD;
    switch (kind) {
    case 6:
        x = panel->field2C + 8;
        y = panel->field30 + 8;
        cursor_x = panel->field2C + 2;
        break;
    case 11:
        x = panel->field2C + 22;
        y = panel->field30 + 6;
        cursor_x = panel->field2C;
        break;
    case 16:
        x = panel->field2C + 8;
        y = panel->field30 + 8;
        cursor_x = panel->field2C + 3;
        break;
    }
    selected = content->field5FC - content->field5F1;
    func_000523b4(PANEL_ALPHA(panel, index));
    for (row = 0; row < content->field5F4; row++) {
        if (content->field5F1 + row < content->field5F5) {
            func_0004f2ac(panel->content->rows[row], x, y + row * content->field5F6);
        }
    }
    func_000577a0(cursor_x, y + selected * content->field5F6);
    if (kind == 11) {
        s32 flag = event_flag_test(1) == 1;
        if (g_cutscene_panel_params->field18 != flag + 1) {
            func_00291194(2, panel);
        } else {
            func_00291194(5, panel);
        }
    } else {
        func_00291194(3, panel);
        func_00291194(4, panel);
    }
}

void func_0029739C(struct Panel *panel, s32 k) {
        s16 *e = (s16 *)(k * 2 + (s32)panel);
    if (e[0xC] != 0) {
        s32 x = (*(s32 *)((u8 *)(panel) + (0x2C)));
        s32 y = (*(s32 *)((u8 *)(panel) + (0x30)));
        PanelContent *w = panel->content;
        s32 i;
        D_8017C4B4(e[0xC]);
        {
            CombatDrawCommand *_g = g_display_list_cursor++;
            _g->first = 0xFA000000;
            _g->second = ((u8 *)e)[0x19] | 0xC8C8C800;
        }
        {
            CombatDrawCommand *_g = g_display_list_cursor++;
            _g->first = 0xFC11FE23;
            _g->second = 0xFFFFF3F9;
        }
        for (i = 0; i < w->field5F4; i++) {
            s32 j = w->field5F1 + i;
            if (j < w->field5F5) {
                s32 dy = i * w->field5F6;
                dy += 2;
                D_801793AC(panel->content->rows[j], x + 0x2B, y + dy);
            }
        }
        func_002935F8(x, y, ((u8 *)panel)[k * 2 + 0x19]);
        D_8017CBE8(panel, w);
    }
}

void func_002974E8(struct Panel *panel, s32 k) {
        s16 *e = (s16 *)(k * 2 + (s32)panel);
    s32 x = (*(s32 *)((u8 *)(panel) + (0x2C)));
    s32 y = (*(s32 *)((u8 *)(panel) + (0x30)));
    if (e[0xC] != 0) {
        PanelContent *w = panel->content;
        s32 i;
        D_8017C4B4(e[0xC]);
        {
            CombatDrawCommand *_g = g_display_list_cursor++;
            _g->first = 0xFA000000;
            _g->second = ((u8 *)e)[0x19] | 0xC8C8C800;
        }
        {
            CombatDrawCommand *_g = g_display_list_cursor++;
            _g->first = 0xFC11FE23;
            _g->second = 0xFFFFF3F9;
        }
        for (i = 0; i < w->field5F4; i++) {
            s32 j = w->field5F1 + i;
            if (j < w->field5F5) {
                s32 dy = i * w->field5F6;
                dy += 1;
                D_801793AC(panel->content->rows[j], x + 0x2B, y + dy);
            }
        }
        func_002935F8(x, y, 0xFF);
        D_8017CBE8(panel, w);
    } else {
        D_8017C4B4(0);
        func_002935F8(x, y, 0xFF);
    }
}

void func_00297644(Panel *panel, s32 index)
{
    /* Keep the scaled index first in the KMC address addition. */
    u8 *indexedPanel = (u8 *)((u32)(index * 2) + (u32)panel);

    func_002918F4(indexedPanel[0x19], panel->field2C, panel->field30, panel->field34, panel->field38);
    if (*(s16 *)(indexedPanel + 0x18) != 0) {
        s32 x = panel->field2C;
        s32 y = panel->field30;
        PanelContent *content = panel->content;
        s32 row;

        func_000523b4(*(s16 *)(indexedPanel + 0x18));
        if (func_00042c30() == 1) {
            u32 color = 0xC8C8C800;
            u32 combine = 0xFC11FE23;
            CombatDrawCommand *command = g_display_list_cursor;
            u8 alpha;

            gTitleCardDisplayListCursor = command + 1;
            command[0].first = 0xFA000000;
            alpha = indexedPanel[0x19];
            gTitleCardDisplayListCursor = command + 2;
            command[1].first = combine;
            command[1].second = 0xFFFFF3F9;
            command[0].second = color | alpha;
        }

        for (row = 0; row < content->field5F4; row++) {
            s32 line = content->field5F1 + row;
            s32 rowX = x + 8;

            if (line < content->field5F5) {
                s32 distance = row * content->field5F6;
                u8 *text = panel->content->rows[line];

                distance += 5;
                func_0004f2ac(text, rowX, y + distance);
            }
        }
        func_00052ae8(panel, content);
        func_00293208(panel);
    }
}

void func_0029779C(struct Panel *panel, s32 k) {
    u8 *o = (u8 *)panel;
    s16 *e = (s16 *)(k * 2 + (s32)o);
    s32 x = (*(s32 *)((u8 *)(o) + (0x2C)));
    s32 y = (*(s32 *)((u8 *)(o) + (0x30)));
    if (e[0xC] != 0) {
        u8 *w = (*(u8 * *)((u8 *)(o) + (0xD0)));
        s32 i;
        D_8017C4B4(e[0xC]);
        if (D_8016CD30() == 1) {
            {
                CombatDrawCommand *_g = g_display_list_cursor++;
                _g->first = 0xFA000000;
                _g->second = ((u8 *)e)[0x19] | 0xC8C8C800;
            }
            {
                CombatDrawCommand *_g = g_display_list_cursor++;
                _g->first = 0xFC11FE23;
                _g->second = 0xFFFFF3F9;
            }
        }
        for (i = 0; i < w[0x5F5]; i++) {
            u8 *text = panel->content->rows[w[0x5F1] + i];
            s32 dy = i * 17 + 8;
            if (i < 3) {
                /* KMC barrier: preserves x vs w register allocation. */
                do {
                    D_801793AC(text, x + 0x36, y + dy);
                } while (0);
            } else if (i < 7) {
                D_801793AC(text, x + 2, y + dy);
            }
        }
    } else {
        D_8017C4B4(0);
    }
    func_002935F8(x + 10, y + 8, 0xFF);
}

void func_002978F4(Panel *panel, s32 index)
{
    /* Keep the scaled index first in the KMC address addition. */
    u8 *indexedPanel = (u8 *)((u32)(index * 2) + (u32)panel);
    s16 state = *(s16 *)(indexedPanel + 0x18);

    if (state != 0) {
        PanelContent *content = panel->content;
        s32 indicatorOffset = (s8)panel->field22 * content->field5F6 + 6;
        s32 x = panel->field2C;
        s32 y = panel->field30;
        s32 row;

        func_000523b4(state);
        for (row = 0; row < content->field5F4; row++) {
            s32 line = content->field5F1 + row;

            if (line < content->field5F5) {
                s32 distance = 6;
                s32 stride = content->field5F6;
                u8 *text;

                distance += row * stride;
                text = panel->content->rows[line];
                func_0004f2ac(text, x + 22, y + distance);
                stride = content->field5F6;
                distance = row * stride;
                distance += 6;
                func_0004f2ac(text, x + 22, y + distance);
            }
        }
        func_000577a0(x, (y + indicatorOffset) + 2);
        if (panel == panel_list_get_tail()) {
            panel->flags |= 8;
        } else {
            panel->flags &= ~8;
        }
        func_00291194(0, panel);
    }
}
