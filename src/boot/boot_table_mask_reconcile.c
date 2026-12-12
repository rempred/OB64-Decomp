#include "common/types.h"

typedef struct {
    u16 button;
    s8 stick_x;
    s8 stick_y;
    u8 errno;
} OSContPad;

void func_0001aa00(OSContPad *contdata);

extern OSContPad D_800AEE78[4];
extern OSContPad *D_800C47F0[4];
extern u16 D_800AEE90[4][16], D_800AEF10[4][16];
extern u8 D_800AEF90[4], D_800AEF94[4];
extern s32 D_800C6D60;

extern struct {
    u16 initial;
    u16 period;
    u8 unknown_04[14];
} D_800E9C08;

extern u16 D_800E79B0[4], D_800E79BC[4], D_800E8100[4], D_800C4BD0[4];
extern u16 D_800C49D2[4], D_800C480A[4], D_800E7A24[4], D_800E797C[4];
extern u16 D_800E9BE4[4], D_800C4B28[4], D_800C4BB0[4], D_800E8700[4];

void boot_table_mask_reconcile(void)
{
    s32 port;
    u16 bit;
    u16 button_index;
    u16 previous;
    u16 repeat_threshold = D_800E9C08.initial + D_800E9C08.period;

    func_0001aa00(D_800AEE78);

    /* Keep both repeat scans indexed so KMC derives the per-port pointers. */
    for (port = 0; port < D_800C6D60; ++port) {
        if ((D_800C47F0[port]->button & 0xC00) == 0xC00) {
            D_800C47F0[port]->button &= ~0x400;
        }
        if ((D_800C47F0[port]->button & 0x300) == 0x300) {
            D_800C47F0[port]->button &= ~0x100;
        }

        D_800E8100[port] = D_800E79BC[port] = D_800C47F0[port]->button & ~D_800E79B0[port];
        D_800C4BD0[port] = D_800E79B0[port] & ~D_800C47F0[port]->button;
        D_800E79B0[port] = D_800C47F0[port]->button;

        for (bit = 1, button_index = 0; bit != 0; bit <<= 1, ++button_index) {
            if (D_800E79B0[port] & bit) {
                if (D_800AEE90[port][button_index] >= repeat_threshold) {
                    D_800E79BC[port] |= bit;
                    D_800AEE90[port][button_index] -= D_800E9C08.period;
                } else {
                    D_800AEE90[port][button_index] += 0x100;
                }
            } else {
                D_800AEE90[port][button_index] = 0;
            }
        }

        if (D_800C47F0[port]->stick_x < -61) {
            D_800C47F0[port]->stick_x = -61;
        } else if (D_800C47F0[port]->stick_x > 61) {
            D_800C47F0[port]->stick_x = 61;
        } else if (D_800C47F0[port]->stick_x >= -5 && D_800C47F0[port]->stick_x <= 5) {
            D_800C47F0[port]->stick_x = 0;
        }

        if (D_800C47F0[port]->stick_y < -61) {
            D_800C47F0[port]->stick_y = -61;
        } else if (D_800C47F0[port]->stick_y > 61) {
            D_800C47F0[port]->stick_y = 61;
        } else if (D_800C47F0[port]->stick_y >= -5 && D_800C47F0[port]->stick_y <= 5) {
            D_800C47F0[port]->stick_y = 0;
        }
    }

    for (port = 0; port < D_800C6D60; ++port) {
        previous = D_800C49D2[port];

        /* Retail zero-extends both direction bytes but still tests for -1. */
        switch ((s32)D_800AEF90[port]) {
        case -1:
            if (D_800C47F0[port]->stick_x < -15) {
                D_800C49D2[port] = (D_800C49D2[port] & ~0x100) | 0x200;
            } else if (D_800C47F0[port]->stick_x > 25) {
                D_800C49D2[port] = (D_800C49D2[port] & ~0x200) | 0x100;
                D_800AEF90[port] = 1;
            } else {
                D_800C49D2[port] &= ~0x300;
                D_800AEF90[port] = 0;
            }
            break;
        case 1:
            if (D_800C47F0[port]->stick_x > 15) {
                D_800C49D2[port] = (D_800C49D2[port] & ~0x200) | 0x100;
            } else if (D_800C47F0[port]->stick_x < -25) {
                D_800C49D2[port] = (D_800C49D2[port] & ~0x100) | 0x200;
                D_800AEF90[port] = 0xFF;
            } else {
                D_800C49D2[port] &= ~0x300;
                D_800AEF90[port] = 0;
            }
            break;
        default:
            if (D_800C47F0[port]->stick_x < -25) {
                D_800C49D2[port] = (D_800C49D2[port] & ~0x100) | 0x200;
                D_800AEF90[port] = 0xFF;
            } else if (D_800C47F0[port]->stick_x > 25) {
                D_800C49D2[port] = (D_800C49D2[port] & ~0x200) | 0x100;
                D_800AEF90[port] = 1;
            } else {
                D_800C49D2[port] &= ~0x300;
            }
            break;
        }

        switch ((s32)D_800AEF94[port]) {
        case -1:
            if (D_800C47F0[port]->stick_y < -15) {
                D_800C49D2[port] = (D_800C49D2[port] & ~0x800) | 0x400;
            } else if (D_800C47F0[port]->stick_y > 25) {
                D_800C49D2[port] = (D_800C49D2[port] & ~0x400) | 0x800;
                D_800AEF94[port] = 1;
            } else {
                D_800C49D2[port] &= ~0xC00;
                D_800AEF94[port] = 0;
            }
            break;
        case 1:
            if (D_800C47F0[port]->stick_y > 15) {
                D_800C49D2[port] = (D_800C49D2[port] & ~0x400) | 0x800;
            } else if (D_800C47F0[port]->stick_y < -25) {
                D_800C49D2[port] = (D_800C49D2[port] & ~0x800) | 0x400;
                D_800AEF94[port] = 0xFF;
            } else {
                D_800C49D2[port] &= ~0xC00;
                D_800AEF94[port] = 0;
            }
            break;
        default:
            if (D_800C47F0[port]->stick_y < -25) {
                D_800C49D2[port] = (D_800C49D2[port] & ~0x800) | 0x400;
                D_800AEF94[port] = 0xFF;
            } else if (D_800C47F0[port]->stick_y > 25) {
                D_800C49D2[port] = (D_800C49D2[port] & ~0x400) | 0x800;
                D_800AEF94[port] = 1;
            } else {
                D_800C49D2[port] &= ~0xC00;
            }
            break;
        }

        D_800E7A24[port] = D_800C480A[port] = D_800C49D2[port] & ~previous;
        D_800E797C[port] = previous & ~D_800C49D2[port];

        for (bit = 1, button_index = 0; bit != 0; bit <<= 1, ++button_index) {
            if (D_800C49D2[port] & bit) {
                if (D_800AEF10[port][button_index] >= repeat_threshold) {
                    D_800C480A[port] |= bit;
                    D_800AEF10[port][button_index] -= D_800E9C08.period;
                } else {
                    D_800AEF10[port][button_index] += 0x100;
                }
            } else {
                D_800AEF10[port][button_index] = 0;
            }
        }

        /* Only the four direction bits come from the stick masks. */
        D_800C49D2[port] = (D_800E79B0[port] & 0xF0FF) | (D_800C49D2[port] & 0xF00);
        D_800E7A24[port] = (D_800E8100[port] & 0xF0FF) | (D_800E7A24[port] & 0xF00);
        D_800E797C[port] = (D_800C4BD0[port] & 0xF0FF) | (D_800E797C[port] & 0xF00);
        D_800C480A[port] = (D_800E79BC[port] & 0xF0FF) | (D_800C480A[port] & 0xF00);
    }

    for (port = 0; port < D_800C6D60; ++port) {
        if (D_800C49D2[port] & 0xF00) {
            D_800E9BE4[port] = D_800C49D2[port];
            D_800C4B28[port] = D_800E7A24[port];
            D_800C4BB0[port] = D_800E797C[port];
            D_800E8700[port] = D_800C480A[port];
        } else {
            D_800E9BE4[port] = D_800E79B0[port];
            D_800C4B28[port] = D_800E8100[port];
            D_800C4BB0[port] = D_800C4BD0[port];
            D_800E8700[port] = D_800E79BC[port];
        }
    }
}
