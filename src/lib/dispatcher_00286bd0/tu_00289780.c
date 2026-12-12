#include "game/chapter_card.h"
#include "game/boot_memory_copy.h"
#include "game/cutscene_scene.h"
#include "common/types.h"
#include "game/combat_draw.h"
#include "game/combat_draw_commands.h"

typedef struct CardMatrix {
    u32 words[16];
} CardMatrix;

typedef struct CardGraphics {
    u8 pad00[8];
    CardMatrix *matrices;
    u8 pad0C[4];
    CombatDrawVertex *vertices;
} CardGraphics;

extern u16 D_8018F1A0;
extern s32 D_8022A990;
extern s16 D_8022A994;
extern CardGraphics *g_active_frame_buffers;
extern volatile u8 D_800A81F0;
extern volatile u16 D_800C4BE4;
extern u16 D_800E79E0;
extern u8 D_8022A996;
extern CardMatrix *D_801969B0;
extern CombatDrawVertex *D_80197178;

void bzero(void *buffer, s32 bytes);
s32 func_0002CBCC(void);
void *func_00070F30(u32 size);
void cutscene_script_load(s32 scenario, s32 mode);
s32 func_00284288(void);
void *resource_dma_read(void *buffer, u32 key);
void *resource_load_decompressed(u32 key);
void *resource_free(void *buffer);
void cutscene_script_free_all(void);
void func_0028364C(void);

#define TILE_WIDTH(image) func_0028acdc((image)->field03, (image)->width)
#define TEXEL_COORD(value) (((u32)(value) << 2) & 0xFFF)
#define TILE_LINE(width) ((((u32)((width) + 7) >> 3) & 0x1FF) << 9)

static inline u32 screenEdge(s32 coordinate)
{
    s32 fixed = coordinate * 4;
    return (fixed & (~(s32)(s16)fixed >> 31)) & 0xFFC;
}

void func_00289780(void)
{
    u32 textureOn = 0xD7000002;
    u32 textureScale = 0x80008000;
    CombatDrawCommand *setup = gTitleCardDisplayListCursor;
    u32 commandWord = 0xE3000C00;
    ChapterCard *initial = D_8023DE20;
    u8 slot = 1;
    u8 alpha;

    gTitleCardDisplayListCursor = setup + 1;
    gTitleCardDisplayListCursor = setup + 2;
    setup[0].first = 0xE7000000;
    setup[0].second = 0;
    setup[1].first = 0xFA000000;
    alpha = ((u8 *)&initial->alpha[1])[1];
    gTitleCardDisplayListCursor = setup + 3;
    gTitleCardDisplayListCursor = setup + 4;
    gTitleCardDisplayListCursor = setup + 5;
    setup[2].first = textureOn;
    setup[2].second = textureScale;
    setup[3].first = 0xE7000000;
    setup[3].second = 0;
    setup[4].first = commandWord;
    setup[4].second = 0;
    setup[1].second = 0xFFFFFF00 | alpha;

    do {
        u8 index = slot;
        volatile ChapterCard *card = D_8023DE20;
        TitleImageHeader *image = card->images[index];
        TitleImageHeader *pixels = card->secondary[index];
        s16 rawX = card->x[index];
        u16 x = rawX;
        u16 y = card->y[index];

        if (image != 0) {
            u32 zeroPosition = (rawX == 0) & (y == 0);
            if (!zeroPosition) {
                CombatDrawCommand *mode = gTitleCardDisplayListCursor;
                u16 height;
                s32 row;
                u32 hasRows;

                mode[0].first = 0xE7000000;
                mode[0].second = 0;
                mode[1].first = 0xE200001C;
                mode[1].second = 0x00504240;
                mode[2].first = 0xFCFF97FF;
                mode[2].second = 0xFF2DFEFF;
                height = image->height;
                gTitleCardDisplayListCursor = mode + 1;
                gTitleCardDisplayListCursor = mode + 2;
                gTitleCardDisplayListCursor = mode + 3;
                /* KMC barrier: preserves hasRows test scheduling. */
                do { hasRows = zeroPosition < height; } while (0);
                row = 0;
                if (hasRows) {
                    s32 fixedX;
                    s32 signedX;
                    s32 scaledX;

                    fixedX = x;
                    fixedX <<= 2;
                    signedX = (s16)(x * 4);
                    scaledX = signedX * 1024;
                    do {
                        s32 currentRow = (u16)row;
                        s32 remaining = height - currentRow;
                        s32 rows = 4;
                        s32 topTexel;
                        s32 bottomTexel;
                        s32 lastRow;
                        u32 tileWidth;
                        u16 imageWidth;
                        s32 top;
                        s32 sOrigin;
                        s32 tOrigin;
                        s32 yFixed;
                        s32 baseT;
                        CombatDrawCommand *imageCmd;
                        CombatDrawCommand *load;
                        CombatDrawCommand *renderTile;
                        CombatDrawCommand *size;
                        CombatDrawCommand *rect;
                        CombatDrawCommand *end;

                        if (remaining < 4) {
                            rows = remaining;
                        }
                        imageCmd = gTitleCardDisplayListCursor;
                        imageWidth = image->width;
                        gTitleCardDisplayListCursor = imageCmd + 1;
                        topTexel = currentRow * 4;
                        imageCmd->first = 0xFD880000 | ((func_0028acdc(image->field03, imageWidth) - 1) & 0xFFF);
                        imageCmd->second = (u32)((u8 *)pixels + 8);

                        imageCmd = gTitleCardDisplayListCursor;
                        imageWidth = image->width;
                        gTitleCardDisplayListCursor = imageCmd + 1;
                        topTexel &= 0xFFF;
                        imageCmd->first = 0xF5880000 | TILE_LINE(func_0028acdc(image->field03, imageWidth));
                        imageCmd->second = 0x07000000;

                        load = gTitleCardDisplayListCursor;
                        gTitleCardDisplayListCursor = load + 1;
                        load[0].first = 0xE6000000;
                        gTitleCardDisplayListCursor = load + 2;
                        load[0].second = 0;
                        load[1].first = 0xF4000000 | topTexel;
                        tileWidth = TILE_WIDTH(image);
                        /* KMC barrier: preserves tile coordinate register allocation. */
                        do {
                            lastRow = currentRow + rows;
                            tileWidth = TEXEL_COORD(tileWidth - 1) << 12;
                            bottomTexel = TEXEL_COORD(lastRow - 1);
                        } while (0);
                        renderTile = gTitleCardDisplayListCursor;
                        {
                            u32 tileEnd = bottomTexel | 0x07000000;
                            load[1].second = tileWidth | tileEnd;
                        }

                        gTitleCardDisplayListCursor = renderTile + 1;
                        renderTile[0].first = 0xE7000000;
                        renderTile[0].second = 0;
                        gTitleCardDisplayListCursor = renderTile + 2;
                        renderTile[1].first = 0xF5880000 | TILE_LINE(TILE_WIDTH(image));
                        renderTile[1].second = 0;

                        size = gTitleCardDisplayListCursor;
                        gTitleCardDisplayListCursor = size + 1;
                        size->first = 0xF2000000 | topTexel;
                        {
                            s32 right, left, leftMask, topField;
                            u32 sizeWidth;
                            s32 bottom;
                            u32 stepCommand;
                            u32 cursorWord;

                            /* KMC barrier: preserves sizeWidth register/scheduling codegen. */
                            do {
                                sizeWidth = TEXEL_COORD(TILE_WIDTH(image) - 1);
                            } while (0);

                            rect = gTitleCardDisplayListCursor;

                            sizeWidth <<= 12;
                            sizeWidth |= bottomTexel;

                            top = y + row;
                            topField = (u32)top << 2;

                            size->second = sizeWidth;

                            rect[0].first = 0xE7000000;
                            rect[0].second = 0;
                            /* KMC barrier: preserves rectangle packet register and scheduling codegen. */
                            do {
                                right = image->width;
                                cursorWord = (u32)(rect + 1);
                                // Reuse the setup word so KMC schedules this address with the first advance.
                                commandWord = (u32)(rect + 2);
                                gTitleCardDisplayListCursor = (CombatDrawCommand *)cursorWord;
                                leftMask = ~signedX;
                                cursorWord = (u32)top << 18;
                                cursorWord = (s32)cursorWord >> 16;
                                cursorWord = ~cursorWord;
                                cursorWord = (s32)cursorWord >> 31;
                                topField &= cursorWord;
                                topField &= 0xFFC;
                                gTitleCardDisplayListCursor = (CombatDrawCommand *)commandWord;
                                gTitleCardDisplayListCursor = rect + 3;
                                stepCommand = 0xE1000000;

                                bottom = top + rows;
                                leftMask >>= 31;
                                left = fixedX & leftMask;
                                rect[2].first = stepCommand;
                                // Pack into the clipped X value to keep its reload ahead of the origin store.
                                left &= 0xFFC;
                                left <<= 12;
                                left |= topField;
                                rect[1].second = left;
                                rect[1].first = (screenEdge(x + right) << 12)
                                    | ((screenEdge(bottom) | 0xE4000000) & 0xFF000FFFU);
                            } while (0);
                        }

                        baseT = currentRow * 32;
                        if (signedX < 0) {
                            s32 clippedS = scaledX;
                            s32 mask;
                            clippedS >>= 7;
                            mask = clippedS < 1;
                            mask = -mask;
                            clippedS &= mask;
                            clippedS = -clippedS;
                            sOrigin = (u32)clippedS << 16;
                        } else {
                            sOrigin = 0;
                        }
                        yFixed = (s16)y;
                        yFixed += (u16)row;
                        yFixed = (u32)yFixed << 2;
                        if (yFixed < 0) {
                            s32 delta = (s32)((u32)(y + row) << 18) >> 13;
                            delta &= -(delta < 1);
                            tOrigin = (u16)(baseT - delta);
                            ((CombatDrawCommand *)commandWord)->second = sOrigin | tOrigin;
                        } else {
                            tOrigin = (u16)baseT;
                            ((CombatDrawCommand *)commandWord)->second = sOrigin | tOrigin;
                        }

                        end = gTitleCardDisplayListCursor;
                        row += 4;
                        end[0].first = 0xF1000000;
                        end[0].second = 0x04000400;
                        end[1].first = 0xE7000000;
                        end[1].second = 0;
                        height = image->height;
                        gTitleCardDisplayListCursor = end + 1;
                        gTitleCardDisplayListCursor = end + 2;
                    } while ((u16)row < height);
                }
            }
        }
        ++slot;
    } while (slot < 5);

    {
        CombatDrawCommand *sync = gTitleCardDisplayListCursor;
        gTitleCardDisplayListCursor = sync + 1;
        sync->first = 0xE7000000;
        sync->second = 0;
    }
}

void func_00289D04(void) {
    unsigned char *state = *(unsigned char **)0x8023DE20;

    *(signed short *)(state + 0x52) = 0x55;
    *(signed short *)(state + 0x48) = 0;
    *(signed short *)(state + 0x3E) = 3;
}

void func_00289D24(void)
{
    ChapterCard *card = D_8023DE20;
    u16 selection = D_8018F1A0;
    u16 variant;
    s32 i = 2;
    s32 centerX = 160;
    TitleImageHeader *image = card->secondary[1];
    TitleImageHeader *mask;
    s32 y;
    s32 baseY;
    u16 height;
    u8 secondaryCount;

    variant = selection - 1073;
    card->revealSlot = 2;
    mask = card->images[0];
    height = image->height;
    secondaryCount = D_8023DE20->secondaryCount;
    baseY = 120 - (height >> 1);
    y = baseY - secondaryCount * 16;

    do {
        u8 slot = i;
        image = D_8023DE20->secondary[slot];
        ++i;
        if (image != 0) {
            ChapterCard *reveal;
            s32 rowBytes = func_0028ac88(image->field03, image->width);
            bzero(image->pixels, rowBytes * image->height);
            reveal = D_8023DE20;
            reveal->x[slot] = centerX - (image->width >> 1);
            reveal->y[slot] = y + (slot - 1) * 32 + 12;
            reveal->revealTicks[slot] = image->width + mask->width;
        }
    } while ((u8)i < 5);

    if (variant == 4) {
        ChapterCard *adjusted = D_8023DE20;
        adjusted->x[2] -= 30;
        adjusted->x[4] += 30;
    }
}

s32 func_00289E88(void)
{
    s32 i = 2;
    ChapterCard *card = D_8023DE20;

    do {
        if (card->revealTicks[(u8)i] != 0) {
            return 1;
        }
        ++i;
    } while ((u8)i < 5);

    return 0;
}

static inline u8 revealActive(void)
{
    s32 i = 2;
    ChapterCard *card = D_8023DE20;

    do {
        if (card->revealTicks[(u8)i] != 0) {
            return 1;
        }
        ++i;
    } while ((u8)i < 5);
    return 0;
}

static inline s32 nonnegative(s32 value)
{
    return value & (~value >> 31);
}

void func_00289ECC(void)
{
    s32 i = 2;
    s16 row;
    s16 band;
    TitleImageHeader *image;

    do {
        u8 slot = i;
        ChapterCard *card = D_8023DE20;
        u16 ticks = card->revealTicks[slot];

        if (ticks != 0) {
            u16 left = ticks - 1;
            card->revealTicks[slot] = left;
            if (left != 0) {
                card->revealTicks[slot] = ticks - 2;
            }
            {
                ChapterCard *updated = D_8023DE20;
                if (updated->revealTicks[slot] == 2) {
                    s32 stride;
                    image = updated->secondary[slot];
                    stride = func_0028ac88(image->field03, image->width);

                    func_80080998(image, D_8023DE20->images[slot], stride * image->height + 8);
                    return;
                }
            }
            break;
        }
        ++i;
    } while ((u8)i < 5);

    if (revealActive()) {
        u8 slot = i;
        ChapterCard *card = D_8023DE20;
        image = card->secondary[slot];

        if (image != 0) {
            TitleImageHeader *mask = card->images[0];
            u16 width = image->width;
            s32 maskWidth = mask->width;

            s32 initialBand;
            s32 limited;
            u16 currentBand;
            s16 maskSkip;
            s16 imageSkip;
            s32 stride;
            s32 height;
            ChapterCard *buffers;
            u8 *dst;
            u8 *src;
            u8 *maskPixels;
            u8 *end;
            u16 strideWidth;

            /* The slot index is captured above. Reuse its word temporary for the countdown. */
            i = card->revealTicks[slot];
            initialBand = width + maskWidth - i;
            band = initialBand;
            if ((s16)initialBand > maskWidth) {
                band = maskWidth;
            }
            currentBand = band;
            limited = (s16)currentBand > i;
            maskSkip = maskWidth - currentBand;
            if (limited) {
                band = i;
            }
            /* Keep the unmodified halfword width for the stride call. */
            strideWidth = width;
            width -= i;
            imageSkip = (s16)width < 0 ? 0 : width;
            stride = func_0028ac88(image->field03, strideWidth);
            height = image->height;
            buffers = D_8023DE20;
            dst = image->pixels;
            maskPixels = buffers->images[0]->pixels;
            src = buffers->images[slot]->pixels;
            row = 0;
            end = (u8 *)image + stride * height + 8;

            if (height != 0) {
                u16 widthHalfword = band;
                s32 maskAdvance = maskSkip;
                s32 imageAdvance = imageSkip;
                s32 spanWidth = (s16)widthHalfword;
                do {
                    s16 pixel;

                    maskPixels += maskAdvance;
                    dst += imageAdvance;
                    src += imageAdvance;
                    if (dst < end) {
                        *dst = *src;
                    }
                    --dst;
                    --src;
                    if (dst < end) {
                        *dst = *src;
                    }
                    ++dst;
                    ++src;

                    /* Compare directly against the halfword band to retain the retail loop setup. */
                    for (pixel = 0; pixel < band; ++pixel) {
                        s32 coverage = *maskPixels;
                        s32 chance = func_0002CBCC() % 90;

                        chance = (chance * chance) % 90;
                        coverage = (coverage * chance) / 50;
                        coverage = nonnegative(coverage);
                        if (coverage >= 256) {
                            coverage = 255;
                        }
                        coverage *= *src;
                        coverage /= 255;
                        if (*dst < (u8)coverage) {
                            if (dst < end) {
                                *dst = coverage;
                            }
                        }
                        ++dst;
                        ++maskPixels;
                        ++src;
                    }
                    maskPixels += mask->width - maskAdvance - spanWidth;
                    dst += func_0028ac88(image->field03, image->width) - imageAdvance - spanWidth;
                    src += func_0028ac88(image->field03, image->width) - imageAdvance - spanWidth;
                    ++row;
                } while (row < image->height);
            }
        }
    }
}

void func_0028A310(void)
{
    u16 variant = (D_8018F1A0 & 0xFFF) - 1073;
    s32 secondaryCount = 0;
    s32 firstSecondary;
    u8 i;
    u8 child;
    u32 *keys;
    ChapterCard *card;
    TitleImageHeader *image;

    g_cutscene_scene_manager = func_00070F30(0x1CB8);
    bzero(g_cutscene_scene_manager, 0x1CB8);
    cutscene_script_load(D_8022A994, 0);
    firstSecondary = 0;
    D_8022A990 = 0;
    func_00284288();
    D_8023DE20 = func_00070F30(0x5C);
    bzero(D_8023DE20, 0x5C);

    switch (variant) {
    case 0:
        firstSecondary = 1;
        secondaryCount = 3;
        break;
    case 1:
        firstSecondary = 4;
        secondaryCount = 3;
        break;
    case 2:
        firstSecondary = 7;
        secondaryCount = 3;
        break;
    case 3:
        firstSecondary = 10;
        secondaryCount = 3;
        break;
    case 4:
        firstSecondary = 13;
        secondaryCount = 4;
        break;
    }

    /* Mission entry is a separate comparison after the five chapter cases. */
    if (variant == 5) {
        func_002878F4();
        func_002893E4();
        return;
    }

    D_8023DE20->secondaryCount = secondaryCount;
    keys = resource_dma_read(0, 0x01890C90);
    child = firstSecondary;
    D_8023DE20->images[0] = resource_load_decompressed(keys[0]);
    for (i = 1; i < secondaryCount + 1; ++i) {
        D_8023DE20->images[i] = resource_load_decompressed(keys[child]);
        D_8023DE20->secondary[i] = resource_load_decompressed(keys[child]);
        ++child;
    }
    resource_free(keys);
    card = D_8023DE20;
    image = card->images[1];
    card->x[1] = 160 - (image->width >> 1);
    card->y[1] = 120 - (image->height >> 1) - 16 * card->secondaryCount;
}

void func_0028A534(void)
{
    {
        /* Preserve the KMC order and allocation of the two pool loads. */
        volatile CardGraphics *graphics = g_active_frame_buffers;
        u8 renderState = D_800A81F0;
        u16 matrixCount = D_800C4BE4;
        CombatDrawCommand *command = gTitleCardDisplayListCursor;
        CardMatrix *matrices = graphics->matrices;
        CombatDrawVertex *vertices = graphics->vertices;
        u16 vertexCount;
        u16 selector;
        s32 variant;

        gTitleCardDisplayListCursor = command + 1;
        command->first = 0xDE000000;
        command->second = (u32)D_8022AA40;

        vertexCount = D_800E79E0;
        selector = D_8018F1A0;
        matrices += matrixCount;
        D_8022A996 = renderState;
        vertices += vertexCount;
        variant = selector - 1073;
        D_801969B0 = matrices;
        D_80197178 = vertices;

        if (variant != 5) {
            func_00289780();
        } else {
            CombatDrawCommand *sync;

            func_00287AA4();
            sync = gTitleCardDisplayListCursor;
            gTitleCardDisplayListCursor = sync + 1;
            sync->first = 0xE7000000;
            sync->second = 0;
            func_00289558();
        }
    }

    {
        CardGraphics *graphics = g_active_frame_buffers;
        u16 matrixCount = D_800C4BE4;
        u16 vertexCount;

        D_800C4BE4 = matrixCount + (D_801969B0 - (graphics->matrices + matrixCount));
        vertexCount = D_800E79E0;
        D_800E79E0 = vertexCount + (D_80197178 - (graphics->vertices + vertexCount));
    }
}

void func_0028A678(void)
{
    /* KMC must keep the second countdown load inside the active fade. */
    volatile ChapterCard *card = D_8023DE20;

    if (card->revealTicks[1] != 0) {
        u16 alpha = card->alpha[1];
        u16 ticks = card->revealTicks[1] - 1;
        u16 step = card->fadeStep[1];

        card->alpha[1] = alpha + step;
        card->revealTicks[1] = ticks;
    }

    func_00289ECC();
    if (D_8018F1A0 - 1073 == 5) {
        func_00287A4C();
    }
}

void func_0028a6e4(void)
{
    u8 i;
    s32 variant;

    for (i = 0; i < 5; ++i) {
        resource_free(D_8023DE20->images[i]);
        resource_free(D_8023DE20->secondary[i]);
    }
    resource_free(D_8023DE20);
    variant = D_8018F1A0 - 1073;
    D_8023DE20 = 0;

    if (variant == 5) {
        func_002879F8();
        func_00289504();
    }

    cutscene_script_free_all();
    resource_free(g_cutscene_scene_manager);
    g_cutscene_scene_manager = 0;
    func_0028364C();
}
