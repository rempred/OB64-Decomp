#include "game/panel_constructor.h"
#include "game/scenario_item_views.h"
#include "game/ovl09_draw.h"
#include "game/ovl09_legion_slot.h"

#define FIELD(base, type, offset) (*(type)((u8 *)(base) + (offset)))

extern u16 *D_800C4BDC;
extern u16 *D_800C4C4C;
extern u16 D_800E79B0;
extern u8 D_800E7A32[];
extern s32 D_801ED5B0;
extern s32 D_801F0B94;
extern s32 D_801F0B98;
extern s32 D_801F0DE0;
extern s32 D_801F3618;
void func_00159FD4(Panel *, s32);
void func_0015D3F4(Panel *, s32);
extern u8 *D_80213778;
extern s16 D_8021377C;
extern s16 D_8021377E;
extern u8 D_80213780;
extern u8 D_80213781;
extern u8 D_80213782;
extern u8 D_80213783;
extern u8 D_80214E74;
extern s32 D_80214E90;
void func_00157EE8(void);
s8 func_00157F54(s8, s8);
void *resource_load_decompressed(u32);
void func_00052284(Panel *panel);
void func_0005c090(s32, s32);
s32 func_0005c110(s32);

void func_00158024(s8, void *, void *, void *, void *);
void func_001581D8(s8, void *, void *, void *, void *);
void func_0015DF10(u32);
struct ShopCategoryRow;
void func_0015EF40(struct ShopCategoryRow *row);
void *resource_free(void *);

typedef struct {
    u8 pad0[0x3DC];
    struct {
        u8 flag;
        u8 pad[7];
    } entries[64];
} State3DCView;


void func_001574B0(s32 slot) {
    u8 *state_entry = D_80213778;
    u8 phase = FIELD(state_entry, u8 *, 0x640);
    ScenarioCursor *active_page = (ScenarioCursor *)(D_80213778 + ((FIELD(D_80213778, s8 *, 0x5E) * 0xA) + 0x604));
    u8 rows;
    /* KMC frame gap above the outgoing arguments. The original locals are unknown. */
    u8 unused_frame[16];

    switch (phase) {
    case 0: {
        u8 step = FIELD(D_80213778, u8 *, 0x638);
        if (step == 0) {
            s32 *mode = &D_801F0DE0;
            u32 width = ((*mode != 12) ? 0x9E : 0x80);
            Panel *panel;
            {
                u16 x, y;
                s32 center;
                u8 *owner;
                void *data;
                data = resource_load_decompressed(0x01DEDD82U);
                owner = D_80213778;
                x = D_8021377C;
                center = x + (width >> 1);
                y = D_8021377E;
                FIELD(owner, void **, 0x63C) = data;
                panel = func_00051eb0(0x400, 0, func_00159FD4, center - 4, y + 53, center + 4, y + 61, x, y,
                                      x + width, y + 114);
            }
            FIELD(D_80213778, void **, 0x5FC) = panel;
            FIELD(panel, u8 *, 0x14) |= 8;
            FIELD(D_80213778, u8 *, 0x638)++;
            if (*mode == 0xC) {
                s32 selection_id;
                func_001581D8(FIELD(D_80213778, s8 *, 0x5E), D_80213778 + 0x604, D_80213778 + 0x60,
                              D_80213778 + 0x2B8, D_80213778 + 0x358);
                D_801ED5B0 = -1;
                D_801F0B94 = 0xAF;
                D_801F0B98 = 0x38;
                selection_id = D_80213783 & 0x3F;
                D_80214E90 = selection_id;
                D_801F3618 = selection_id;
                func_0014EBE0(1, selection_id);
                return;
            }
            return;
        }
        if (step == 6) {
            FIELD(state_entry, u8 *, 0x640) = 1;
            FIELD(D_80213778, u8 *, 0x638) = 0;
            return;
        }
        FIELD(state_entry, u8 *, 0x638) = step + 1;
        return;
    }
    case 1:
        if (D_80214E74 != 0) {
            void *sub = FIELD(D_80213778, void **, 0x600);
            if (sub != 0) {
                if (FIELD(D_80213778, u8 *, 0x636) != active_page->field00) {
                    panel_destroy(sub);
                    FIELD(D_80213778, void **, 0x600) = 0;
                    goto open_sub;
                }
            } else {
            open_sub:
                func_00157EE8();
                func_00157F2C(FIELD(D_80213778, u8 *, 0x5D8), D_80213778 + 0x62C, 0);
                rows = FIELD(D_80213778, u8 *, 0x5D8);
                if (rows >= 5U) {
                    rows = 4;
                }
                FIELD(D_80213778, u8 *, 0x636) = (u8)(u16)active_page->field00;
                FIELD(D_80213778, void **, 0x600) = panel_create(
                    0x400U, 0U, func_0015D3F4, (s16)((u16)D_8021377C + 0xAA),
                    (s16)(s32)(s16)((u16)D_8021377E +
                                    (((active_page->field00 - active_page->field02) * 0x10) + 6)),
                    (s16)(s32)(s16)((u16)D_8021377C + 0x108),
                    (s16)(s32)(s16)((s32)((u16)D_8021377E +
                                    (((active_page->field00 - active_page->field02) * 0x10) + 6)) +
                                    (u32)((rows * 0x10) + 0xC)));
            }
            if (D_80214E74 == 0) {
                goto close_sub;
            }
        } else {
        close_sub:
            if (FIELD(D_80213778, void **, 0x600) != 0) {
                panel_destroy(FIELD(D_80213778, void **, 0x600));
                FIELD(D_80213778, void **, 0x600) = 0;
            }
        }
        goto handle_keys;
    case 2: {
        u8 step = FIELD(D_80213778, u8 *, 0x638);
        if (step == 0) {
            Panel *sub;
            FIELD(FIELD(D_80213778, void **, 0x5FC), s32 *, 0x4C) = D_8021377C + 0x4B;
            FIELD(FIELD(D_80213778, void **, 0x5FC), s32 *, 0x50) = D_8021377E + 0x35;
            FIELD(FIELD(D_80213778, void **, 0x5FC), s32 *, 0x54) = D_8021377C + 0x53;
            FIELD(FIELD(D_80213778, void **, 0x5FC), s32 *, 0x58) = D_8021377E + 0x3D;
            func_00052284(FIELD(D_80213778, void **, 0x5FC));
            sub = FIELD(D_80213778, void **, 0x600);
            if (sub != 0) {
                s32 height, base_y;
                rows = FIELD(D_80213778, u8 *, 0x5D8);
                if (rows >= 5U) {
                    rows = 4;
                }
                height = rows;
                height = height * 16;
                height += 12;
                sub->field4C = D_8021377C + 213;
                {
                    Panel *p = FIELD(D_80213778, void **, 0x600);
                    base_y = D_8021377E;
                    {
                        s32 off = ((active_page->field00 - active_page->field02) * 16) + 20;
                        p->field50 = (((base_y + off) * 2 + height) >> 1) - 4;
                    }
                }
                ((Panel *)FIELD(D_80213778, void **, 0x600))->field54 = D_8021377C + 221;
                {
                    Panel *p = FIELD(D_80213778, void **, 0x600);
                    s32 off = ((active_page->field00 - active_page->field02) * 16) + 20;
                    p->field58 = (((base_y + off) * 2 + height) >> 1) + 4;
                }
                func_00052284(FIELD(D_80213778, void **, 0x600));
            }
            FIELD(D_80213778, u8 *, 0x638)++;
            if (D_801F0DE0 == 0xC) {
                func_0014EBE0(0, D_80214E90);
                D_801F3618 = -1;
                return;
            }
            return;
        }
        if (step == 6) {
            FIELD(state_entry, u8 *, 0x640) = 3;
            FIELD(D_80213778, u8 *, 0x638) = 0;
            return;
        }
        FIELD(state_entry, u8 *, 0x638) = step + 1;
        return;
    }
    case 3:
        D_80213780 = 1;
        { void *buf = FIELD(D_80213778, void **, 0x63C); D_80213783 = 0; resource_free(buf); }
        *D_800E7A32 |= 2;
        return;
    default:
    handle_keys: {
        u16 btn = *D_800C4BDC;
        s8 focus;
        if (btn & 0x8000) {
            func_00158024(FIELD(D_80213778, s8 *, 0x5E), D_80213778 + 0x604, D_80213778 + 0x60,
                          D_80213778 + 0x2B8, D_80213778 + 0x358);
            FIELD(D_80213778, u8 *, 0x640) = 2U;
            func_0015DF10(6U);
            return;
        }
        if (btn & 0x4000) {
            if (FIELD(D_80213778, s8 *, 0x5F6) == 1) {
                D_80213781 = 0xFF;
                D_80213782 = 0xFF;
                FIELD(D_80213778, u8 *, 0x640) = 2U;
            } else {
                FIELD(D_80213778, s8 *, 0x5F6) = 1;
            }
            func_0015DF10(1U);
            return;
        }
        FIELD(D_80213778, s8 *, 0x5F6) =
            func_00157F54(FIELD(D_80213778, s8 *, 0x5F6), FIELD(D_80213778, s8 *, 0x5E));
        focus = FIELD(D_80213778, s8 *, 0x5F6);
        if (focus == 1) {
            s8 page = FIELD(D_80213778, s8 *, 0x5E);
            if (page == 3) {
                s16 prev_sel = FIELD(D_80213778, s16 *, 0x622);
                ScenarioCursor *cur;
                s16 sel;
                func_0015EF40((struct ShopCategoryRow *)(D_80213778 + 0x622));
                cur = (ScenarioCursor *)(D_80213778 + ((FIELD(D_80213778, s8 *, 0x5E) * 0xA) + 0x604));
                sel = cur->field00;
                if (((State3DCView *)D_80213778)->entries[sel].flag == 0xFE) {
                    if (prev_sel < sel) {
                        if (sel == (cur->field04 - 1) + cur->field02) {
                            if (cur->field02 < cur->field06 - (cur->field04 - 1)) {
                                cur->field02++;
                            }
                        }
                        cur->field00 = (cur->field00 < cur->field06) ? (cur->field00 + 1) : cur->field06;
                    } else {
                        if (sel == cur->field02) {
                            if (sel != 0) {
                                cur->field02--;
                            }
                        }
                        cur->field00 = (cur->field00 > 0) ? (cur->field00 - 1) : 0;
                    }
                }
            } else {
                func_0015EF40((struct ShopCategoryRow *)(D_80213778 + ((page * 0xA) + 0x604)));
            }
            {
                u16 rep = *D_800C4C4C;
                if (rep & 0x10) {
                    u8 old_page = ((s8 *)D_80213778)[94];
                    D_80213778[94] = (D_80213778[92] < ((s8 *)D_80213778)[94]) ? (((s8 *)D_80213778)[94] - 1) : D_80213778[93];
                    if (((s8 *)D_80213778)[94] != old_page) {
                        func_0015DF10(2U);
                        if (FIELD(D_80213778, void **, 0x600) != 0) {
                            panel_destroy(FIELD(D_80213778, void **, 0x600));
                            FIELD(D_80213778, void **, 0x600) = 0;
                        }
                    }
                } else if (!D_80213778[0x637] && (rep & 0x2020)) {
                    u8 old_page = ((s8 *)D_80213778)[94];
                    D_80213778[94] = (((s8 *)D_80213778)[94] < D_80213778[93]) ? (((s8 *)D_80213778)[94] + 1) : D_80213778[92];
                    if (((s8 *)D_80213778)[94] != old_page) {
                        func_0015DF10(2U);
                        if (FIELD(D_80213778, void **, 0x600) != 0) {
                            panel_destroy(FIELD(D_80213778, void **, 0x600));
                            FIELD(D_80213778, void **, 0x600) = 0;
                        }
                    }
                } else if ((*D_800C4BDC & 0x1000) && ((FIELD(D_80213778, s8 *, 0x5E) == 0 ||
                                                       FIELD(D_80213778, s8 *, 0x5E) == 2) ||
                                                      (FIELD(D_80213778, s8 *, 0x5E) == 3 && D_801F0DE0 != 0xC))) {
                    if (func_0005c110(35) != 0) {
                        func_0005c090(35, 0);
                    } else {
                        func_0005c090(35, 1);
                    }
                    func_0015DF10(0U);
                }
            }
            if ((FIELD(D_80213778, u8 *, 0x637) != 0) && (!(D_800E79B0 & 0x2020) || (D_800E79B0 & 0x10))) {
                FIELD(D_80213778, u8 *, 0x637) = 0U;
            }
            func_00157EE8();
        } else if (focus == 2) {
            func_0015EF40((struct ShopCategoryRow *)(D_80213778 + 0x62C));
        }
        D_80213780 = 0;
        func_001581D8(FIELD(D_80213778, s8 *, 0x5E), D_80213778 + 0x604, D_80213778 + 0x60,
                      D_80213778 + 0x2B8, D_80213778 + 0x358);
        if (D_801F0DE0 == 0xC) {
            s32 val = D_80213783 & 0x3F;
            D_80214E90 = val;
            D_801F3618 = val;
        }
        break;
    }
    }
}
