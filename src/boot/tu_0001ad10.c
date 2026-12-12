#include "common/types.h"

extern u8 D_800AA050[][2];

void encode_ascii_to_glyph(u8 *jis, u8 *n64, u32 len) {
    u32 cnt;
    u32 cnt2;
    for (cnt = 0; cnt < len; cnt++) {
        if (*jis == 0) {
            break;
        }
        if ((*jis >= 'A') && (*jis <= 'Z')) {
            *n64 = *jis - 0x27;
        } else if (((u8)(*jis - 'a')) < 26) {
            *n64 = *jis - 0x47;
        } else if ((*jis >= '0') && (*jis <= '9')) {
            *n64 = *jis - 0x20;
        } else if ((*jis >= 0xB1) && (*jis <= 0xDC)) {
            if (*(jis + 1) == 0xDE) {
                if (*jis < 0xCA) {
                    *n64 = *jis - 0x3A;
                } else {
                    *n64 = *jis - 0x3F;
                }
                jis++;
            } else if (*(jis + 1) == 0xDF) {
                *n64 = *jis - 0x3A;
                jis++;
            } else {
                *n64 = *jis - 0x61;
            }
        } else {
            for (cnt2 = 0; D_800AA050[cnt2][1]; cnt2++) {
                if (D_800AA050[cnt2][0] == *jis) {
                    *n64 = D_800AA050[cnt2][1];
                    break;
                }
            }
            if (!D_800AA050[cnt2][1]) {
                *n64 = 0xF;
            }
        }
        n64++;
        jis++;
    }
}

void decode_glyph_to_ascii(const u8 *glyphs, u8 *output, u32 length)
{
    u32 index = 0;
    while (index < length) {
        u32 glyph = *glyphs;
        if ((u8)glyph == 0) {
            *output = glyph;
        } else if ((u32)(glyph - 0x1A) < 26) {
            *output = glyph + 0x27;
        } else if ((u32)(glyph - 0x10) < 10) {
            *output = glyph + 0x20;
        } else if ((u32)(glyph - 0x50) < 44) {
            *output = glyph + 0x61;
        } else if ((u32)(glyph - 0x7C) < 15) {
            *output = glyph + 0x3A;
            output[1] = 0xDE;
            output++;
        } else if ((u8)(glyph - 0x8B) < 5) {
            *output = glyph + 0x3F;
            output[1] = 0xDE;
        } else if ((u8)(glyph - 0x90) < 5) {
            *output = glyph + 0x3A;
            output[1] = 0xDF;
        } else {
            u32 entry;
            for (entry = 0; D_800AA050[entry][1] != 0; entry++) {
                if (D_800AA050[entry][1] == (u8)glyph) {
                    *output = D_800AA050[entry][0];
                    break;
                }
            }
            if (D_800AA050[entry][1] == 0) {
                *output = 0x0F;
            }
        }
        output++;
        index++;
        glyphs++;
    }
}
