#include "game/cutscene_scene.h"
#include "game/panel_constructor.h"
#include "game/story_event_entry.h"
#include "game/cutscene_panels.h"
#include "game/sound_channel.h"
#include "game/boot_memory_copy.h"
#include "game/combat_draw.h"

typedef float f32;

typedef struct {
    u8 unk00[2];
    u16 hi;
    u8 mid;
    u8 lo;
} TimeStamp;

typedef struct PanelRect {
    s16 left, top, right, bottom;
} PanelRect;

typedef struct CardMatrix {
    u32 words[16];
} CardMatrix;

typedef struct CardGraphics {
    u8 pad00[8];
    CardMatrix *matrices;
    u8 pad0C[4];
    CombatDrawVertex *vertices;
} CardGraphics;

extern u8 D_8023E5FF[];
extern u8 D_8022A99A;
extern u16 D_800E8100;
extern u16 D_800E8700;
extern SoundChannel D_800EB1F0;
extern u16 D_800C4B28;
extern u16 D_800E79B0;
extern void *D_8018F1A4;
extern CardGraphics *g_active_frame_buffers;
/* Ordinary access to the counter also exposed through the title-card volatile view. */
extern u16 gCardMatrixCount;
extern u16 D_800E79E0;
extern CardMatrix *D_801969B0;
extern CombatDrawVertex *D_80197178;

s32 D_8016FEF4(s16);
void *resource_alloc(u32);
void func_80093380(void *, s32);
void *func_0002CD70(void *, s32, u32);
s32 event_flag_test(s16);
TimeStamp *func_0028ab74(u8);
void func_0028F918(u8 mode);
void func_00296F98(Panel *, s32);
void func_0029700C(Panel *, s32);
void func_0029709C(Panel *, s32);
void func_0029712C(Panel *, s32);
void func_002971B4(Panel *, s32);
void func_0029739C(Panel *, s32);
void func_002974E8(Panel *, s32);
void func_0029779C(Panel *, s32);
void *func_00294940(s32, u16 *, PanelSlot *);
void func_00294B8C(struct PanelContent *, u16, struct PanelSlot *);
void *func_00294C54(s32 entry, s32 paragraph, u16 *count, PanelSlot *slot);
void *func_00294FAC(void);
s16 func_00294FEC(s32);
s16 func_002950A0(PanelContent *content, s32 section, PanelSlot *slot);
PanelContent *func_002952D4(PanelContent *, s32);
s16 func_002953E0(s32);
s32 func_002954B0(s32);
PanelContent *func_00295A54(PanelContent *, s32);
PanelContent *func_00295B9C(PanelContent *content, s32 line);
PanelContent *func_0029636C(Panel *, s32);
PanelContent *func_002969B0(Panel *, s32, void *, u16);
PanelContent *func_00296AB4(Panel *, s32, PanelSlot *);
struct PanelContent * cutscene_panel_alloc_content(struct Panel *, s32, u8);
PanelContent *func_00296DB0(Panel *panel, s32 key);
void func_00052284(struct Panel *);
void func_800EA604(SoundChannel *, s32);
s32 func_00295574(s32);
void func_00286544(void);
s32 func_00055390(void);
s32 func_00283DF0(void);
void func_00291854(Panel *);

void func_00297A50(s16 k, s16 *x0, s16 *y0, s16 *x1, s16 *y1) {
    switch (k) {
        case 0:
            *x0 = 0x9E;
            *y0 = 0x9B;
            *x1 = 0x126;
            *y1 = 0xCD;
            break;
        case 1:
            *x0 = 0x1C;
            *y0 = 0x9B;
            *x1 = 0x1C;
            *y1 = 0xCD;
            break;
        case 2:
            *x0 = 0x9E;
            *y0 = 0x1D;
            *x1 = 0x126;
            *y1 = 0x1D;
            break;
        case 3:
            *x0 = 0x1C;
            *y0 = 0x1D;
            *x1 = 0x1C;
            *y1 = 0x1D;
            break;
    }
}

void func_00297B0C(Panel *n) {
    if (g_panel_list->link04 != n) {
        Panel *nx = n->link04;
        Panel *pv = n->link00;
        if (nx != ((void *)0)) {
            nx->link00 = pv;
        }
        pv->link04 = nx;
        n->link00 = ((void *)0);
        n->link04 = g_panel_list->link04;
        g_panel_list->link04->link00 = n;
        g_panel_list->link04 = n;
    }
}

void func_00297B5C(u8 k) {
    u8 *o = (*(u8 * *)((u8 *)(g_cutscene_scene_manager->panel_slots[k]) + (0xC)));
    f32 d0;
    f32 d1;
    f32 d2;
    f32 d3;
    (*(volatile s32 *)((u8 *)(o) + (0x2C))) = (*(volatile s32 *)((u8 *)(o) + (0x3C)));
    d0 = (f32)((*(volatile s32 *)((u8 *)(o) + (0x3C))) - (*(volatile s32 *)((u8 *)(o) + (0x2C)))) / 8.0f;
    (*(volatile s32 *)((u8 *)(o) + (0x30))) = (*(volatile s32 *)((u8 *)(o) + (0x40)));
    d1 = (f32)((*(volatile s32 *)((u8 *)(o) + (0x40))) - (*(volatile s32 *)((u8 *)(o) + (0x30)))) / 8.0f;
    (*(volatile s32 *)((u8 *)(o) + (0x34))) = (*(volatile s32 *)((u8 *)(o) + (0x44)));
    d2 = (f32)((*(volatile s32 *)((u8 *)(o) + (0x44))) - (*(volatile s32 *)((u8 *)(o) + (0x34)))) / 8.0f;
    (*(volatile s32 *)((u8 *)(o) + (0x38))) = (*(volatile s32 *)((u8 *)(o) + (0x48)));
    d3 = (f32)((*(volatile s32 *)((u8 *)(o) + (0x48))) - (*(volatile s32 *)((u8 *)(o) + (0x38)))) / 8.0f;
    (*(s16 *)((u8 *)(o) + (0x28))) = 0;
    (*(f32 *)((u8 *)(o) + (0x5C))) = (*(s32 *)((u8 *)(o) + (0x2C)));
    (*(f32 *)((u8 *)(o) + (0x60))) = (*(s32 *)((u8 *)(o) + (0x30)));
    (*(f32 *)((u8 *)(o) + (0x64))) = (*(s32 *)((u8 *)(o) + (0x34)));
    (*(f32 *)((u8 *)(o) + (0x68))) = (*(s32 *)((u8 *)(o) + (0x38)));
    (*(s16 *)((u8 *)(o) + (0x18))) = 0xFF;
    (*(u16 *)((u8 *)(o) + (0x26))) |= 1;
    (*(f32 *)((u8 *)(o) + (0x6C))) = d0;
    (*(f32 *)((u8 *)(o) + (0x70))) = d1;
    (*(f32 *)((u8 *)(o) + (0x74))) = d2;
    (*(f32 *)((u8 *)(o) + (0x78))) = d3;
}

void func_00297C6C(u8 *o) {
    if (D_8016FEF4(1) != 1) {
        u8 *p = (*(u8 * *)((u8 *)(o) + (0xD0)));
        p[0x5F4]--;
        p[0x5F1]++;
        o[0x25]--;
    }
}

/* Keep separate flag-clear tails so KMC can merge them after scheduling. */
void cutscene_panel_open(s32 slot, s32 preset)
{
    Panel *panel = 0;
    register PanelSlot *record;
    PanelContent *content;
    PanelRect first, second;
    struct {
        u16 selection;
        /* Preserve the observed frame extent around the selection halfword. */
        u8 reserve[16];
    } frame;

    cutscene_panel_free_slot(slot);
    record = resource_alloc(sizeof(*record));
    g_cutscene_scene_manager->panel_slots[slot] = record;
    func_80093380(record, sizeof(*record));

    switch (preset) {
    case 4:
    case 7: {
        u16 initial;
        panel = func_00051eb0(0x400, 0, func_002978F4, 0x20, 0x5E, 0x20, 0x5E, 0x20, 0x5E, 0x78, 0xA0);
        content = cutscene_panel_load_content(panel, (preset + 0x400) | 0x20000);
        panel->field23 = 0;
        panel->field22 = 0;
        panel->field24 = -2;
        initial = g_cutscene_panel_params->field18;
        if (initial != 0) {
            panel->field22 = initial;
        }
        if (event_flag_test(1) != 1) {
            PanelContent *current = panel->content;
            current->field5F4--;
            current->field5F1++;
            panel->field25--;
        }
        panel->field48 = panel->field40 + content->field5F6 * content->field5F4 + 8;
        break;
    }
    case 5:
        panel = panel_create(0, 0, func_00297644, 0x18, 0x13, 0x124, 0x50);
        if (g_panel_list->link04 != panel) {
            Panel *link04 = panel->link04;
            Panel *link00 = panel->link00;
            PanelList *list;
            if (link04 != 0) {
                link04->link00 = link00;
            }
            list = g_panel_list;
            link00->link04 = link04;
            panel->link00 = 0;
            panel->link04 = list->link04;
            list->link04->link00 = panel;
            list->link04 = panel;
        }
        cutscene_panel_load_content(panel, 0xD)->key = 5;
        panel->flags |= 3;
        break;
    case 6:
        g_cutscene_panel_params->field65 = 0x80;
        panel = func_00051eb0(0x400, 0, func_002971B4, 0x122, 0x7A, 0x122, 0x7A, 0x7F, 0x7A, 0x122, 0xDC);
        content = func_00296AB4(panel, preset + 0x400, record);
        content->field5F5 = func_00294FEC(0x79);
        if (g_cutscene_panel_params->field1A != 0) {
            content->field5F1 = g_cutscene_panel_params->field20;
            content->field5FC = g_cutscene_panel_params->field1A;
            func_002950A0(content, content->field5F1, record);
        }
        panel->field23 = 0;
        panel->field22 = 0;
        panel->field24 = -2;
        break;
    case 8:
    case 10: {
        g_cutscene_panel_position_state->field23D = g_cutscene_panel_position_state->field23E;
        func_0028F918(1);
        switch (g_cutscene_panel_position_state->position) {
        case 0:
            first.left = 0x9E;
            first.top = 0x9B;
            first.right = 0x126;
            first.bottom = 0xCD;
            break;
        case 1:
            first.left = 0x1C;
            first.top = 0x9B;
            first.right = 0x1C;
            first.bottom = 0xCD;
            break;
        case 2:
            first.left = 0x9E;
            first.top = 0x1D;
            first.right = 0x126;
            first.bottom = 0x1D;
            break;
        case 3:
            first.left = 0x1C;
            first.top = 0x1D;
            first.right = 0x1C;
            first.bottom = 0x1D;
            break;
        }
        {
            /* Indirect coordinate reads let KMC reuse the halfwords in the merged call tail. */
            s16 *left = &first.left;
            s16 *top = &first.top;
            if (preset == 8) {
                s16 right = first.right;
                s16 bottom = first.bottom;
                panel = func_00051eb0(0x100, 0, func_0029739C, right, bottom, right, bottom,
                                      *left, *top, (s16)(*left + 0x88), (s16)(*top + 0x32));
            } else {
                panel = func_00051eb0(0x100, 0, func_002974E8, 0x1C, 0x58, 0x122, 0xDC,
                                      *left, *top, (s16)(*left + 0x88), (s16)(*top + 0x32));
            }
        }
        func_00296DB0(panel, preset + 0x100);
        panel->field23 = 0;
        panel->field22 = 0;
        panel->field24 = -2;
        break;
    }
    case 9: {
        s32 left, top;
        switch (g_cutscene_panel_position_state->position) {
        case 0:
            second.left = 0x9E;
            second.top = 0x9B;
            second.right = 0x126;
            second.bottom = 0xCD;
            break;
        case 1:
            second.left = 0x1C;
            second.top = 0x9B;
            second.right = 0x1C;
            second.bottom = 0xCD;
            break;
        case 2:
            second.left = 0x9E;
            second.top = 0x1D;
            second.right = 0x126;
            second.bottom = 0x1D;
            break;
        case 3:
            second.left = 0x1C;
            second.top = 0x1D;
            second.right = 0x1C;
            second.bottom = 0x1D;
            break;
        }
        left = second.left;
        top = second.top;
        panel = func_00051eb0(0x100, 0, func_0029779C, left, top,
                              (s16)(left + 0x88), (s16)(top + 0x32),
                              0x1C, 0x58, 0x122, 0xDC);
        content = func_0029636C(panel, preset + 0x100);
        panel->field24 = -2;
        panel->field23 = 0;
        panel->field22 = 0;
        content->field5F6 = 0x11;
        break;
    }
    case 11: {
        s32 mode;
        g_cutscene_panel_params->field65 = 0x80;
        panel = func_00051eb0(0x400, 0, func_002971B4, 0x11E, 0x5E, 0x11E, 0x5E, 0x7F, 0x5E, 0x11E, 0xDC);
        func_0002CD70(D_8023E5FF, 0xFF, 8);
        if (g_cutscene_panel_params->field18 != event_flag_test(1) + 1) {
            func_00047ee0(0x43, 5);
            mode = 3;
        } else {
            func_00047ee0(0x43, 4);
            mode = 6;
        }
        /* KMC barrier: preserves call delay slot scheduling. */
        do {
            record->field08 = func_00294940(mode, &frame.selection, record);
        } while (0);
        content = func_00296AB4(panel, preset + 0x400, record);
        if (g_cutscene_panel_params->field1A != 0) {
            content->field5F1 = g_cutscene_panel_params->field20;
            content->field5FC = g_cutscene_panel_params->field1A;
            func_00294B8C(content, content->field5F1, record);
        }
        content->field5F5 = frame.selection;
        panel->field23 = 0;
        panel->field22 = 0;
        panel->field24 = -2;
        break;
    }
    case 12: {
        s32 mode;
        u8 index;
        panel = func_00051eb0(0x100, 0, func_00052484, 0x1A, 0x58, 0x1A, 0x58, 0x1A, 0x58, 0x120, 0xDC);
        if (g_cutscene_panel_params->field18 != event_flag_test(1) + 1) {
            mode = 4;
            index = g_cutscene_panel_params->field67;
        } else {
            mode = 7;
            index = g_cutscene_panel_params->field67;
        }
        record->field08 = func_00294C54(mode, index, &frame.selection, record);
        /* Keep the reload after writing the returned pointer. */
        func_002969B0(panel, preset + 0x100, *(void *volatile *)&record->field08, frame.selection);
        panel->field23 = 0;
        panel->field22 = 0;
        panel->field24 = -2;
        break;
    }
    case 13: {
        void *data;
        panel = func_00051eb0(0, 0, func_00296F98, 0x120, 0x60, 0x120, 0x76, 0xC2, 0x60, 0x120, 0x76);
        if (g_panel_list->link04 != panel) {
            Panel *link04 = panel->link04;
            Panel *link00 = panel->link00;
            PanelList *list;
            if (link04 != 0) {
                link04->link00 = link00;
            }
            list = g_panel_list;
            link00->link04 = link04;
            panel->link00 = 0;
            panel->link04 = list->link04;
            list->link04->link00 = panel;
            list->link04 = panel;
        }
        data = func_00294FAC();
        record->field08 = data;
        func_002969B0(panel, preset, data, 1)->field5F5 = 1;
        panel->field23 = 0;
        panel->field22 = 0;
        panel->field24 = -2;
        break;
    }
    case 14: {
        PanelContent *helpContent;
        panel = func_00051eb0(0, 0, func_0029700C, 0x122, 0x58, 0x122, 0x58, 0x7F, 0x58, 0x122, 0x6E);
        helpContent = cutscene_panel_alloc_content(panel, preset, 1);
        func_002952D4(helpContent, 0);
        helpContent->field5F5 = 1;
        panel->field23 = 0;
        panel->field22 = 0;
        panel->field24 = -2;
        break;
    }
    case 15:
    case 24: {
        PanelContent *detailContent;
        if (preset == 15) {
            panel = func_00051eb0(0, 0, func_0029709C, 0x1F, 0x14, 0x1F, 0x14, 0x1F, 0x14, 0x121, 0x32);
        } else {
            panel = func_00051eb0(0, 0, func_0029709C, 0x1F, 0x14, 0x121, 0x40, 0x1F, 0x14, 0x121, 0x32);
        }
        detailContent = cutscene_panel_alloc_content(panel, preset, 1);
        func_00295A54(detailContent, 0);
        detailContent->field5F5 = 1;
        panel->field23 = 0;
        panel->field22 = 0;
        panel->field24 = -2;
        break;
    }
    case 16:
    case 23:
        panel = func_00051eb0(0x400, 0, func_002971B4, 0x121, 0x47, 0x121, 0x47, 0x1F, 0x47, 0x121, 0xDC);
        record->field08 = func_00294940(1, &frame.selection, record);
        content = func_00296AB4(panel, 0x410, record);
        content->field5F5 = func_002953E0(0xFFFFFF);
        if (preset == 16) {
            u16 id = g_cutscene_panel_params->field1A;
            if (id == 0) {
                panel->field23 = 0;
                panel->field22 = 0;
                panel->field24 = -2;
                break;
            }
            {
                s32 position = func_002954B0(id);
                u8 visible = content->field5F4;
                s32 selected;
                /* KMC barrier: keeps return register separate from comparison copy. */
                do {
                    selected = position;
                } while (0);
                ((volatile PanelContent *)content)->field5FC = position;
                if ((u8)selected >= visible) {
                    content->field5F1 = selected - visible + 1;
                }
            }
            func_002956F8(content, content->field5F1, record);
        } else {
            content->field5F1 = g_cutscene_panel_params->field22;
            content->field5FC = g_cutscene_panel_params->field1C;
            func_002956F8(content, content->field5F1, record);
        }
        panel->field23 = 0;
        panel->field22 = 0;
        panel->field24 = -2;
        break;
    case 17:
        panel = func_00051eb0(0, 0, func_0029712C, 0x1F, 0x14, 0x121, 0x32, 0x1F, 0x14, 0x121, 0x40);
        content = cutscene_panel_alloc_content(panel, preset, 2);
        func_00295B9C(content, g_cutscene_panel_params->field1C);
        content->field5F5 = 1;
        panel->field23 = 0;
        panel->field22 = 0;
        panel->field24 = -2;
        break;
    case 18: {
        void *data;
        u16 row;
        s32 key;
        panel = func_00051eb0(0x100, 0, func_00052484, 0x1F, 0x58, 0x1F, 0x58, 0x1F, 0x58, 0x121, 0xDC);
        data = func_00294C54(5, func_0028ab74((u8)func_002953E0(g_cutscene_panel_params->field1C))->unk00[0],
                                       &frame.selection, record);
        row = frame.selection;
        key = preset + 0x100;
        record->field08 = data;
        func_002969B0(panel, key, data, row);
        panel->field23 = 0;
        panel->field22 = 0;
        panel->field24 = -2;
        break;
    }
    case 19:
    case 20:
    case 21:
    case 22:
        g_cutscene_panel_params->field65 = 0x80;
        frame.selection = g_cutscene_panel_params->field18;
        if (event_flag_test(1) != 1) {
            frame.selection++;
        }
        panel = func_00051eb0(0x200, 0, func_00052484, 0x1F, 0xB4, 0x1F, 0xB4, 0x1F, 0xB4, 0x121, 0xDC);
        cutscene_panel_load_content(panel, frame.selection + 9);
        content = panel->content;
        content->key = (frame.selection + 0x13) | 0x30200;
        panel->field24 = -2;
        panel->field23 = 0;
        panel->field22 = 0;
        content->field5F4 = 2;
        break;
    }
    panel->flags |= 8;
    /* KMC barrier: preserves saved-register assignment. */
    do {
        record->panel = panel;
        content = panel->content;
        if (content != 0) {
            record->key = content->key;
        }
    } while (0);
}

void func_00298914(s32 slot, s32 section)
{
    cutscene_panel_load_section(g_cutscene_scene_manager->panel_slots[slot]->panel, section + 13);
}

static s32 func_00298948(Panel *panel)
{
    PanelContent *content;
    s32 status;
    s8 selection = (s8)panel->field24;

    status = -1;
    if (selection == (s8)panel->field22) {
        status = selection;
    }
    content = panel->content;

    switch (content->field5F0) {
    case 4:
        if (D_8022A99A != 2) {
            return status;
        }
        D_8022A99A = 0;
        content->field5F0 = 6;
        goto done;

    case 3:
        func_00052284(panel);
        content->field5F0++;
        goto done;

    case 6: {
        volatile u16 *pressed;
        u16 buttons;
        s8 previous;
        s8 nextSelection;
        PanelParameters *parameters;
        s32 selectionValue;

        if (panel->field18 != 0xFF) {
            return status;
        }
        if (D_8022A99A == 1) {
            content->field5F0 = 4;
            goto done;
        }

        /* The two tests sample the input word separately. */
        pressed = &D_800E8100;
        if (*pressed & 0x1000) {
            status = 20;
            content->field5F0 = 4;
            D_8022A99A = 5;
        }
        buttons = *pressed;
        if (buttons & 0x8000) {
            status = (s8)panel->field22;
            status += event_flag_test(1) != 1;
            func_800EA604(&D_800EB1F0, 3);
            goto submitted;
        }
        if (buttons & 0x4000) {
            u8 selected = (u8)panel->field24;
            panel->field22 = selected;
            status = (s8)selected;
            func_800EA604(&D_800EB1F0, 13);
        submitted:
            D_8022A99A = 5;
            content->field5F0 = 4;
            goto done;
        }

        buttons = D_800E8700;
        if (buttons & 0x0800) {
            s8 byte = panel->field22;
            s32 observed = byte;
            previous = (u8)byte;
            if (observed != 0) {
                nextSelection = (s8)previous - 1;
            } else {
                nextSelection = 0;
            }
            goto updateSelection;
        }
        if (!(buttons & 0x0400)) {
            return status;
        }
        {
            s8 byte = panel->field22;
            s32 position = byte;
            /* A direct cast loses a KMC allocation used in the retail frame. */
            s32 savedSelection = (s32)((u32)(u8)byte << 24) >> 24;
            selectionValue = (s8)panel->field25;
            position++;
            position = position < selectionValue;
            position += savedSelection;
            nextSelection = position;
            previous = savedSelection;
        }
    updateSelection:
        ((volatile Panel *)panel)->field22 = nextSelection;
        /* Compare the signed new selection with the unsigned prior byte. */
        if ((s8)nextSelection != (u8)previous) {
            func_800EA604(&D_800EB1F0, 2);
        }
        parameters = g_cutscene_panel_params;
        selectionValue = (s8)panel->field22;
        if (parameters->field18 == selectionValue) {
            return status;
        }
        parameters->field18 = selectionValue;
        parameters->field1A = 0;
        parameters->field20 = 0;
        break;
    }

    default:
        return status;
    }

done:
    return status;
}

static s32 func_00298B70(Panel *panel, PanelSlot *slot)
{
    PanelContent *content = panel->content;
    u8 refresh = 0;
    s32 status = -1;
    u16 buttons;
    u8 adjustedSelection;
    /* The signed lookup step is reused across the navigation cases. */
    s32 step;
    u8 adjustedPageSelection;
    u8 adjustedPageStart;

    switch (content->field5F0) {
    case 3:
        func_00052284(panel);
        content->field5F0++;
        goto returnStatus;

    case 6:
        if (panel->field18 != 0xFF) {
            goto returnStatus;
        }
        break;

    default:
        goto returnStatus;
    }

    buttons = D_800C4B28;
    if (buttons & 0x8000) {
        func_00052284(panel);
        /* The selection byte is unsigned. The cancel status below is signed. */
        status = content->field5FC;
        content->field5F0 = 3;
        func_800EA604(&D_800EB1F0, 3);
    } else if (buttons & 0x4000) {
        func_800EA604(&D_800EB1F0, 1);
        status = panel->field24;
        if (content->field5FD == 16) {
            PanelSlot *other = g_cutscene_scene_manager->panel_slots[5];
            if (other != 0) {
                Panel *linked = other->panel;
                linked->field4C = 31;
                linked->field50 = 20;
                linked->field54 = 289;
                linked->field58 = 20;
            }
        }
        func_00052284(panel);
        content->field5F0 = 3;
    } else {
        buttons = D_800E8700;
        if (buttons & 0x0800) {
            u8 old = content->field5FC;
            u8 selected = old - 1;
            if (old != 0) {
                content->field5FC = selected;
                if (content->field5FD == 16) {
                    if (selected == 0) {
                        goto restoreSelection;
                    }
                    content->field5FC -= func_00295574(selected);
                    func_800EA604(&D_800EB1F0, 2);
                    goto clampStart;
                }
                func_800EA604(&D_800EB1F0, 2);
            }

clampStart:
            selected = content->field5FC;
            refresh = 1;
            if (content->field5F1 < selected) {
                goto checkRefresh;
            }
            content->field5F1 = selected;
            if (content->field5FD != 16) {
                goto refreshContent;
            }
            if (content->field5FC == 1) {
                goto resetStart;
            }
            goto checkRefresh;

restoreSelection:
            content->field5FC = old;
            goto clampStart;
resetStart:
            content->field5F1 = 0;
            goto refreshContent;
        } else if (buttons & 0x0400) {
            u8 selected = content->field5FC;

            if (content->field5F5 != selected + 1) {
                u8 next = selected + 1;
                content->field5FC = next;
                func_800EA604(&D_800EB1F0, 2);
                if (content->field5FD == 16) {
                    content->field5FC += func_00295574(content->field5FC);
                }
            }
            {
            u8 start = content->field5F1;
            u8 visible = content->field5F4;
            if (content->field5FC - (start & 0xFF) < visible) {
                goto refreshContent;
            }
            if (content->field5F5 - visible == (start & 0xFF)) {
                goto refreshContent;
            }
            {
                u8 next = start + 1;
                content->field5F1 = next;
                if (content->field5FD != 16) {
                    goto refreshContent;
                }
                if ((s16)func_00295574(next + 6) == 0) {
                    content->field5F1 += func_00295574(content->field5FC - 1);
                }
            }
            goto refreshContent;
            }
        } else if (buttons & 4) {
            if (content->field5F1 + content->field5F4 < content->field5F5) {
                u8 selected;
                u8 start;

                func_800EA604(&D_800EB1F0, 2);
                start = content->field5F1 + 1;
                selected = content->field5FC;
                content->field5F1 = start;
                if (selected < start) {
                    content->field5FC = selected + 1;
                }
                if (content->field5FD == 16) {
                    u8 current = content->field5FC;
                    step = (s32)((u32)(u16)func_00295574(current) << 16) >> 16;
                    current = content->field5FC;
                    if (content->field5F5 < current + content->field5F4 + step) {
                        adjustedSelection = current + step;
                        goto storeSelection;
                    }
                    content->field5FC = current + step;
                    content->field5F1 += step;
                }
            }
            goto refreshContent;
        } else if (buttons & 8) {
            if (content->field5F1 != 0) {
                u8 selected;
                u8 start;

                func_800EA604(&D_800EB1F0, 2);
                start = content->field5F1 - 1;
                selected = content->field5FC;
                content->field5F1 = start;
                if (selected >= start + content->field5F4) {
                    content->field5FC = selected - 1;
                }
                if (content->field5FD == 16) {
                    if (content->field5FC == 0) {
                        content->field5FC++;
                    }
                    step = (s32)((u32)(u16)func_00295574(content->field5FC) << 16) >> 16;
                    if (content->field5F1 != 0) {
                        content->field5F1 -= step;
                    }
                    if (content->field5FC != 0) {
                        content->field5FC -= step;
                    }
                }
            }
            goto refreshContent;
        } else if (buttons & 1) {
            u8 limit = content->field5F5;
            u8 start = content->field5F1;
            u8 visible = content->field5F4;

            s32 total = limit & 0xFF;
            s32 first = start & 0xFF;
            s32 width = visible & 0xFF;

            if (first + width * 2 < total) {
                u8 next;
                content->field5F1 = start + visible;
                next = content->field5F1;
                if (content->field5FC < next) {
                    content->field5FC = next;
                }
                func_800EA604(&D_800EB1F0, 2);
                refresh = 1;
                if (content->field5FD == 16) {
                    step = (s32)((u32)(u16)func_00295574(content->field5FC) << 16) >> 16;
                    adjustedPageSelection = content->field5FC - step;
                    adjustedPageStart = content->field5F1 - step;
                    goto storePage;
                }
            } else if (first + width < total) {
                u8 next;
                content->field5F1 = limit - visible;
                next = content->field5F1;
                if (content->field5FC < next) {
                    content->field5FC = next;
                }
                func_800EA604(&D_800EB1F0, 2);
                refresh = 1;
                if (content->field5FD == 16) {
                    content->field5FC += func_00295574(content->field5FC);
                }
            } else {
                goto refreshContent;
            }
        } else if (buttons & 2) {
            u8 start = content->field5F1;
            u8 visible = content->field5F4;
            s32 first = start & 0xFF;
            if (first - visible >= 0) {
                u8 next;
                s32 rowCount;
                content->field5F1 = start - visible;
                next = content->field5F1;
                rowCount = content->field5F4;
                if (content->field5FC >= rowCount + (u8)next) {
                    content->field5FC = next + rowCount - 1;
                }
                func_800EA604(&D_800EB1F0, 2);
                refresh = 1;
                if (content->field5FD == 16) {
                    step = (s32)((u32)(u16)func_00295574(content->field5FC) << 16) >> 16;
                    adjustedPageSelection = content->field5FC + step;
                    adjustedPageStart = content->field5F1 + step;
                /* Both page directions use this pair of byte stores. */
            storePage:
                    content->field5FC = adjustedPageSelection;
                    content->field5F1 = adjustedPageStart;
                    goto refreshContent;
                }
            } else {
                if (first != 0) {
                    s32 rowCount;
                    content->field5F1 = 0;
                    rowCount = content->field5F4;
                    if (content->field5FC >= rowCount) {
                        content->field5FC = rowCount - 1;
                    }
                    func_800EA604(&D_800EB1F0, 2);
                    if (content->field5FD != 16) {
                        goto refreshContent;
                    }
                    refresh = 1;
                    if ((s16)func_00295574(content->field5FC) != 1) {
                        goto checkRefresh;
                    }
                    adjustedSelection = content->field5FC - 1;
                    goto storeSelection;
                }
                goto refreshContent;
            }
        }
    }
    goto checkRefresh;

storeSelection:
    content->field5FC = adjustedSelection;
refreshContent:
    refresh = 1;
checkRefresh:
    if (refresh == 1) {
        switch (content->field5FD) {
        case 6:
            func_002950A0(content, content->field5F1, slot);
            break;
        case 11:
            func_00294B8C(content, content->field5F1, slot);
            break;
        case 16:
            func_002956F8(content, content->field5F1, slot);
            break;
        }
    }

returnStatus:
    return status;
}

static s32 cutscene_panel_commit_selection(Panel *panel)
{
    PanelRect rect;
    s8 selected = panel->field24;
    s32 right, bottom;

    if (selected == -1) {
        return -1;
    }
    panel->field22 = selected;
    /* The position producer selects the same four rectangles as the constructor. */
    switch (g_cutscene_panel_position_state->position) {
    case 0:
        rect.left = 0x9E;
        rect.top = 0x9B;
        rect.right = 0x126;
        rect.bottom = 0xCD;
        break;
    case 1:
        rect.left = 0x1C;
        rect.top = 0x9B;
        rect.right = 0x1C;
        rect.bottom = 0xCD;
        break;
    case 2:
        rect.left = 0x9E;
        rect.top = 0x1D;
        rect.right = 0x126;
        rect.bottom = 0x1D;
        break;
    case 3:
        rect.left = 0x1C;
        rect.top = 0x1D;
        rect.right = 0x1C;
        rect.bottom = 0x1D;
        break;
    }
    right = rect.right;
    bottom = rect.bottom;
    panel->field4C = right;
    panel->field50 = bottom;
    panel->field54 = right;
    panel->field58 = bottom;
    func_0028F918(0);
    return (s8)panel->field22;
}

s32 func_00299324(struct Panel *o) {
    u8 *s = (u8 *)g_cutscene_panel_position_state;
    s32 r = -1;
    if (s[0x23C] == 0) {
        return cutscene_panel_commit_selection(o);
    }
    if ((*(s16 *)((u8 *)(o) + (0x18))) < 0xDF) {
        (*(s16 *)((u8 *)(o) + (0x18))) += 0x20;
        return -1;
    }
    if (D_800E8100 & 0x8000) {
        /* KMC barrier: preserves r vs s register allocation. */
        do {
            r = 0;
        } while (0);
    } else if ((D_800E8100 & 0x4000) || s[0x23E] != s[0x23D]) {
        r = cutscene_panel_commit_selection(o);
    }
    return r;
}

int func_002993C0(void *entry) {
    unsigned char *base = (unsigned char *)entry;
    int result = -1;

    if (*(unsigned short *)0x800E8100 & 0xC000) {
        result = 0 - (*(signed short *)(base + 0x18) != 0xFF);
    }
    return result;
}

static s32 func_002993EC(void)
{
    /* The independent list head has a halfword counter at +0xD0. */
    PanelList *head = g_panel_list;
    Panel *panel;
    PanelContent *content;
    s32 result = -1;

    if (head == 0) {
        goto missingContent;
    }
    if (head->link04 == 0) {
        return -1;
    }
    panel = panel_list_get_tail();
    if (panel == 0) {
        return -1;
    }
    content = panel->content;
    if (content != 0) {
        goto contentReady;
    }

missingContent:
    return -1;

contentReady:
    switch (content->field5F0) {
    case 0:
        if (panel->field18 != 0xFF) {
            goto done;
        }
        if ((panel->flags & 4) && content->field5FC < content->field5F4) {
            if (g_panel_list->fieldD0 % content->field5FE == 0) {
                content->field5FD++;
            }
            if (content->field5FD >= content->field5F3) {
                content->field5FD = 0;
                content->field5FC++;
            }
        }
        if (content->field5F1 != 0 && (D_800C4B28 & 0x10)) {
            content->field5F0 = 1;
        } else if (content->field5F1 + content->field5F4 < content->field5F5) {
            if (D_800E8100 & 0x8000) {
                func_800EA604(&D_800EB1F0, 3);
                content->field5FC = 0;
                content->field5F1 += content->field5F4;
            }
        } else if (content->field5F7 != 0) {
            content->field5F0 = 5;
        } else {
            u16 buttons = D_800E8100;
            if (buttons & 0xC000) {
                func_800EA604(&D_800EB1F0, 1);
                content->field5F0 = 3;
                result = -2;
            } else if ((buttons & 0x2020) && g_cutscene_panel_params->field64 == 1) {
                func_00286544();
            }
        }
        if (content->field5F2 < content->field5F1) {
            content->field5F2 = content->field5F1;
        }
        return result;

    case 1: {
        u16 buttons;
        s32 oldValue;

        if (!(D_800E79B0 & 0x10)) {
            content->field5F0 = 2;
            break;
        }
        buttons = D_800E8700;
        oldValue = content->field5F1;
        if (buttons & 0x0800) {
            s32 value = oldValue - 1;
            content->field5F1 = value & (~value >> 31);
        } else if (buttons & 0x0400) {
            s32 value;
            if (content->field5F2 < oldValue + 1) {
                value = oldValue;
            } else {
                /* Retain the byte-width input for the second increment in KMC output. */
                value = (u8)oldValue + 1;
            }
            content->field5F1 = value;
        }
        if (oldValue != content->field5F1) {
            func_800EA604(&D_800EB1F0, 2);
        }
        return result;
    }

    case 2:
        if (D_800C4B28 & 0x10) {
            content->field5F0 = 1;
            goto done;
        }
        if (content->field5F1 >= content->field5F2) {
            goto resetState;
        }
        if (g_panel_list->fieldD0 & 1) {
            func_800EA604(&D_800EB1F0, 2);
            content->field5F1++;
        }
        break;
        /* This exit places the zero store in the likely branch's delay slot. */
resetState:
        content->field5F0 = 0;
        break;

    case 3:
        func_00052284(panel);
        content->field5F0++;
        break;
    }

done:
    return result;
}

void cutscene_panel_update_active(void)
{
    Panel *panel;
    u8 slot;
    PanelContent *content;
    PanelSlot *record;
    s32 result;

    panel = panel_list_get_tail();
    if (panel == 0) {
        return;
    }

    g_panel_list->fieldD2 = 0;
    if (panel->field16 & 4) {
        panel = func_0005526c(0x100);
    }
    slot = 0;
    do {
        PanelSlot *found = g_cutscene_scene_manager->panel_slots[slot];
        if (found != 0 && (content = panel->content) != 0) {
            record = found;
            if (content->key != record->key) {
                ++slot;
                continue;
            }
            switch ((u8)content->key) {
            case 4:
                g_cutscene_panel_params->field65 = 0;
                record->status = func_00298948(panel);
                break;
            case 6: {
                PanelParameters *params;
                record->status = func_00298B70(panel, g_cutscene_scene_manager->panel_slots[slot]);
                content = panel->content;
                params = g_cutscene_panel_params;
                params->field1A = content->field5FC;
                params->field20 = content->field5F1;
                break;
            }
            case 11: {
                PanelParameters *params;
                record->status = func_00298B70(panel, g_cutscene_scene_manager->panel_slots[slot]);
                content = panel->content;
                g_cutscene_panel_params->field67 = ((u8 *)record->field10)[content->field5FC];
                params = g_cutscene_panel_params;
                params->field1A = content->field5FC;
                params->field20 = content->field5F1;
                func_80093380(params->field24, sizeof(params->field24));
                memcpy_aligned(g_cutscene_panel_params->field24, ((const u8 **)record->field04)[content->field5FC], 0x3F);
                break;
            }
            case 8:
            case 10: {
                PanelPositionState *state = g_cutscene_panel_position_state;
                s32 status = -1;
                if (state->field23C == 0) {
                    record->status = cutscene_panel_commit_selection(panel);
                } else {
                    s16 position = panel->field18;
                    if (position < 0xDF) {
                        panel->field18 = position + 0x20;
                        result = -1;
                        goto storeStatus;
                    }
                    {
                        u16 buttons = D_800E8100;
                        if (buttons & 0x8000) {
                            status = 0;
                        } else if ((buttons & 0x4000) || state->field23E != state->field23D) {
                            status = cutscene_panel_commit_selection(panel);
                        }
                    }
                    result = status;
                    goto storeStatus;
                }
                break;
            }
            case 9: {
                s32 status = -1;
                if (D_800E8100 & 0xC000) {
                    status = -(panel->field18 != 0xFF);
                }
                record->status = status;
                break;
            }
            case 16: {
                PanelParameters *params;
                record->status = func_00298B70(panel, g_cutscene_scene_manager->panel_slots[slot]);
                content = panel->content;
                params = g_cutscene_panel_params;
                params->field1C = content->field5FC;
                params->field22 = content->field5F1;
                if (record->status >= 0) {
                    u8 index = func_0028ab74((u8)func_002953E0(content->field5FC))->unk00[0];
                    func_80093380(g_cutscene_panel_params->field24, sizeof(params->field24));
                    memcpy_aligned(g_cutscene_panel_params->field24, ((const u8 **)record->field04)[index], 0x3F);
                }
                break;
            }
            case 18:
                if (D_8018F1A4 == 0 && (u8)func_00283DF0() != 1) {
                    record->status = func_002993EC();
                }
                break;
            case 5:
            case 13:
            case 14:
            case 15:
            case 17:
            case 24:
                break;
            default:
                result = func_00055390();
            storeStatus:
                record->status = result;
                break;
            }
            func_0005a0f4();
            break;
        }
        ++slot;
    } while (slot < 14);
    g_panel_list->fieldD2 = 1;
}

void cutscene_panel_draw_active(void)
{
    Panel *panel = panel_list_get_tail();
    u8 slot;

    if (panel == 0) {
        return;
    }
    g_panel_list->fieldD2 = 0;
    if (panel->field16 & 4) {
        panel = func_0005526c(0x100);
    }

    for (slot = 0; slot < 14; ++slot) {
        PanelSlot *record = g_cutscene_scene_manager->panel_slots[slot];
        u32 contentOrKey;

        /* KMC reuses one register for the content pointer and its key. */
        if (record != 0 && (contentOrKey = (u32)panel->content) != 0 &&
            (contentOrKey = ((PanelContent *)contentOrKey)->key) == (u32)record->key) {
            CardGraphics *graphics = g_active_frame_buffers;
            u16 matrixCount = gCardMatrixCount;
            u16 vertexCount;
            u16 preset;

            gCardMatrixCount = matrixCount + (D_801969B0 - (graphics->matrices + matrixCount));
            vertexCount = D_800E79E0;
            D_800E79E0 = vertexCount + (D_80197178 - (graphics->vertices + vertexCount));

            preset = contentOrKey & 0xFF;
            panel_list_draw();
            {
                CardGraphics *current = g_active_frame_buffers;
                D_801969B0 = current->matrices + gCardMatrixCount;
                D_80197178 = current->vertices + D_800E79E0;
            }

            if (((preset == 6) | (preset == 11)) || preset == 16) {
                s32 count = 0;
                Panel *node = g_panel_list->link04;
            nextPanel:
                if (node != 0) {
                    if (node == panel) {
                        func_00291854(node);
                    }
                    node = node->link04;
                    if (++count < 10) {
                        goto nextPanel;
                    }
                }
            }
            break;
        }
    }
    g_panel_list->fieldD2 = 1;
}

void func_00299CA8(u8 slot, s32 mode)
{
    PanelSlot *record = g_cutscene_scene_manager->panel_slots[slot];
    if (record != 0) {
        Panel *panel = record->panel;
        if (cutscene_panel_get_status(slot) >= -4) {
            /* Both modes update the content captured before the transition call. */
            PanelContent *content = panel->content;
            if (content->field5F0 != 3) {
                if ((u8)mode == 0) {
                    func_00052284(panel);
                } else {
                    panel_destroy(panel);
                }
                content->field5F0 = 3;
            }
        }
    }
}
