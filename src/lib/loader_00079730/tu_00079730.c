#include "common/types.h"
#include "game/army_records.h"
#include "game/battle_clash.h"
#include "game/character_record.h"
#include "game/cold_boot_loader_79730.h"
#include "game/cold_boot_loader_options.h"
#include "game/cold_boot_loader_panels.h"
#include "game/panel_constructor.h"
#include "game/sound_channel.h"
#include "game/sound_channel_services.h"
#include "game/sound_channel_table.h"
#include "game/sprite_sequence.h"
#include "game/story_event_entry.h"

typedef struct {
    u16 year;
    u8 month, day;
} Date420;

typedef struct {
    u16 value;
    u8 field2, field3;
} LoaderOptionValue;

typedef struct {
    u8 value;
} RouteModeByte;

extern SoundChannel g_bgm_sound_channel[];
extern u8 D_801936A7[];
extern u8 D_80196A9A;
extern u8 D_80196AA5;
extern u8 D_80196AEA;
extern u8 D_80196AEB;
extern u16 D_80196A9C[4];
extern Date420 g_calendar_date;
extern u16 D_801A70B0[][14];
extern u16 D_801A69BC[];
extern u16 D_801A69A2[];
extern u16 D_801A7AF4[][12];
extern LoaderOptionValue D_801A7AE0[][6];
extern u8 D_801939D7[];
extern u8 D_80196AA6;
extern u8 D_801936AA[];
extern u8 D_80193A90[];
extern s8 *D_800C47F0;
extern u16 D_800C4B28;
extern u16 D_800E79B0;
extern u16 D_800E8100;
extern u16 D_800E8700;
extern u16 D_800E9BE4;
extern u8 D_80187031;
extern s8 D_8018F320;
extern u8 D_8018F481;
extern u8 D_80193670;
extern u8 D_80193671[];
extern s32 D_801939DC[];
extern u32 g_player_goth[];
extern const SpriteCommand D_8019A544[];
extern const SpriteCommand D_8019A554[];
extern u8 D_80193672;
extern s8 D_801936A8;
extern u8 D_801A7AE2[];
extern SoundChannel D_800EB240;
extern SoundChannel D_800EB290;

void memset_00023780(void *destination, s32 size);
void *resource_alloc(u32 size);
void *resource_free(void *allocation);
void *resource_load_decompressed(u32 resource);
u32 resource_read_header_size(u32 resource);
void *resource_dma_read(void *destination, u32 resource);
void func_00048294(void);
void func_0007e148(void);
void army_clear_scenario_records(void);
void func_00051cc0(void);
void func_000837f0(void);
void func_000225d0(void *matrix, float, float, float, float, float, float, float);
void func_000210c0(void *matrix, float, float, float, float, float, float, float, float, float);
void guMtxIdent(void *matrix);
void func_0007e2e4(void);
void func_000838d0(void);
void func_000466f4(void);
void func_00019e10(void);
int __builtin_abs(int);
void *func_800712C4(void *);
void func_8007485C(s32);
void func_800749C0(s32);
void *func_80074AD4(s32);
u8 *func_8009C550(u8 *, const u8 *);
void func_800EA7E4(SoundChannel *channel, s32 gain);
s32 func_8016C5BC(Date420 *date);
s32 func_8016FEF4(s16);
void func_801707F4(void);
s32 func_80171FE0(s32, s32);
s32 func_8017223C(s32);
void func_80172368(void);
void func_80172394(void);
void func_801725B4(s16);
void func_8017BED4(void);
void func_8017C2FC(Panel *panel);
void func_8017C384(Panel *panel);
void func_8017EF24(s32, u16, s16, s16, s16, s16, s16, s16, s16, s16);
Panel *func_8017F334(u16);
Panel *func_8017F3C0(void);
void func_0007d1d0(s32, u16);
void func_0007d224(s32, u16);
void func_0007d2a4(s32, u16);
void func_0007d2f8(s32, u16);
void func_0007d3a4(u32);
void func_0007d450(u8, u8, u8 *);
void func_0007d834(s32, s32);
void func_0007d90c(u8, u8);
s8 func_0007d9cc(void);
void *func_0007dca0(void);
void func_0007dea8(s16, s16);
void func_00083970(s32 useSourcePositions, const SquadRecord *record);
int func_0007d994(int number);
float __builtin_sqrtf(float);
s32 event_flag_test(s16 flag);

static void func_0007ca04(void);
static void func_0007cb38(void);
static s16 func_0007cc68(void);
static void func_0007cdd4(void);
static void func_0007d064(s32 request);

#define FIELD(type, offset) (*(type *)((u8 *)D_80197AF8 + (offset)))
#define NULL ((void *)0)
/* The field access keeps KMC using a base register for the route updates. */
#define ROUTE_MODE (((RouteModeByte *)&D_80196A9A)->value)

void func_00079730(void)
{
    u32 modeValue;
    Loader79730State *state;
    u8 reset = 0;
    s32 i, j;
    u32 *directory, *output;
    u32 colorKey, alphaKey;
    u8 *colorImage, *alphaImage, *alpha;
    u16 *palette;
    u8 *row, *indices;
    volatile u8 *mode;

    if (g_bgm_sound_channel[0].saved[0] != 7) {
        func_800EA6B0(g_bgm_sound_channel, 6, 10);
    }
    memset_00023780(&g_battle_clash_descriptor, 0x1C);
    D_80197AF8 = resource_alloc(0x470);
    memset_00023780(D_80197AF8, 0x470);
    FIELD(s16, 0x1CA) = FIELD(s16, 0x1C4) = D_80197AF8->radiusScale = FIELD(s16, 0x1C8) = 0;
    D_80197AF8->buffer00 = resource_load_decompressed(0x01D91CF6);
    D_80197AF8->buffer04 = resource_load_decompressed(0x01DD2486);
    D_80197AF8->buffer28 = resource_load_decompressed(0x01DC2EE8);
    D_80197AF8->buffer0C = resource_load_decompressed(0x01DC873E);
    D_80197AF8->buffer10 = resource_load_decompressed(0x01DCB92C);
    D_80197AF8->buffer38 = resource_load_decompressed(0x01DDBDBE);
    D_80197AF8->palette = resource_load_decompressed(0x01DD375A);
    D_80197AF8->buffer2C = resource_load_decompressed(0x01DDDB12);
    D_80197AF8->buffer24 = resource_load_decompressed(0x01DF98EA);
    directory = resource_alloc(resource_read_header_size(0x01DEA00A));
    resource_dma_read(directory, 0x01DEA00A);
    D_80197AF8->buffer18 = resource_load_decompressed(directory[0]);
    D_80197AF8->buffer14 = resource_load_decompressed(directory[9]);
    resource_free(directory);
    directory = resource_alloc(resource_read_header_size(0x01DEC07C));
    resource_dma_read(directory, 0x01DEC07C);
    D_80197AF8->buffer20 = resource_load_decompressed(directory[0]);
    D_80197AF8->buffer1C = resource_load_decompressed(directory[9]);
    resource_free(directory);

    D_80197AF8->buffer34 = resource_alloc(0x18000);
    if (g_player_character_records[1].record.primary_class_id == 0x53) {
        colorKey = 0x01DD7E60;
        alphaKey = 0x01DDA29E;
    } else {
        colorKey = 0x01DD40CA;
        alphaKey = 0x01DD640E;
    }
    output = D_80197AF8->buffer34;
    colorImage = resource_load_decompressed(colorKey);
    indices = (u8 *)((u16 *)colorImage + 256);
    palette = (u16 *)colorImage;
    alphaImage = resource_load_decompressed(alphaKey);
    alpha = alphaImage;

    for (i = 0, row = indices; i < 0x300; i++, row += 32) {
        for (j = 0; j < 32; j++) {
            u16 color = palette[row[j]];
            u32 opacity = *alpha++;
            *output++ = ((u32)(color & 0xF800) << 16) | ((color & 0x7C0) << 13) |
                        ((color & 0x3E) << 10) | opacity;
        }
    }
    resource_free(alphaImage);
    resource_free(colorImage);
    func_00047ee0(0x43, 3);
    FIELD(u8, 0xE5) = 1;
    D_80197AF8->alpha = 0;
    {
        Loader79730State *pathState = D_80197AF8;
        D_80197AF8->direction = 0;
        pathState->field1D8 = 0;
        pathState->pathIndex = -1;
        FIELD(u8, 0x50) = 1;
    }
    D_80197AF8->offsetX = D_80196A9C[2];
    D_80197AF8->offsetY = D_80196A9C[3];
    D_80197AF8->x = D_80196A9C[0];
    D_80197AF8->y = D_80196A9C[1];
    FIELD(float, 0xF0) = 0;
    FIELD(float, 0xF4) = -100.0f;
    FIELD(float, 0xF8) = 25.0f;
    FIELD(s32, 0xFC) = 0;
    FIELD(s32, 0x100) = 0;
    FIELD(s32, 0x104) = 0;
    D_80197AF8->selection = 0;
    func_00048294();
    func_0007e148();
    for (i = 0; i < 40; i++) {
        D_80197AF8->nodes[i] = i;
    }
    D_80197AF8->nodes[D_80196AEA] = D_80196AEB;
    if (D_80196A9A == 0) {
        D_801936A7[0] = 0xFF;
        D_80196A9A = 0xA4;
        reset++;
    } else if (D_80196A9A & 0x80) {
        army_clear_scenario_records();
    }
    mode = &D_80196A9A;
    FIELD(u8, 0xE6) = 0;
    if (*mode & 0x80) {
        D_80196AA5 = 1;
    }
    if (D_80196AA5) {
        FIELD(u8, 0xE6)++;
    }
    func_0007dc00(*mode >> 7);
    *mode = modeValue = *mode & 63;
    state = D_80197AF8;
    *((u8 *)state + 0xA0) = modeValue;
    D_80197AF8->referenceX = D_801A7510[*mode - 1].x;
    D_80197AF8->referenceY = D_801A7510[*mode - 1].y;
    if (reset) {
        *mode = 0;
    }
    func_00051cc0();
    func_000837f0();
    func_000225d0((u8 *)D_80197AF8 + 0x208, -160, 160, -120, 120, -10, 100, 1);
    func_000210c0((u8 *)D_80197AF8 + 0x248, 0, 0, -10, 0, 0, 0, 0, 1, 0);
    guMtxIdent((u8 *)D_80197AF8 + 0x288);
    func_0007e2e4();
}

static void func_00079d18(void)
{
    func_000838d0();
    func_000466f4();
    D_80196A9C[0] = D_80197AF8->x;
    D_80196A9C[1] = D_80197AF8->y;
    D_80196A9C[2] = D_80197AF8->offsetX;
    D_80196A9C[3] = D_80197AF8->offsetY;
    func_00019e10();
    resource_free(D_80197AF8->buffer3C);
    resource_free(D_80197AF8->buffer34);
    resource_free(D_80197AF8->buffer18);
    resource_free(D_80197AF8->buffer14);
    resource_free(D_80197AF8->buffer20);
    resource_free(D_80197AF8->buffer1C);
    resource_free(D_80197AF8->buffer24);
    resource_free(D_80197AF8->buffer2C);
    resource_free(D_80197AF8->palette);
    resource_free(D_80197AF8->buffer38);
    resource_free(D_80197AF8->buffer0C);
    resource_free(D_80197AF8->buffer10);
    resource_free(D_80197AF8->buffer28);
    resource_free(D_80197AF8->buffer04);
    resource_free(D_80197AF8->buffer00);
    resource_free(D_80197AF8);
    D_80197AF8 = 0;
}

static inline float route_displacement(float step, float frame)
{
    if (step < 0.0f)
        return step * frame - 0.5f;
    return step * frame + 0.5f;
}

s32 func_00079e7c(void)
{
    Loader79730State *state;
    s16 routeIndex;
    s32 optionIndex, skipped;
    LoaderOption *listRow;
    Loader79730State *motion, *phaseMap;
    s32 squadIndex, memberIndex;
    s32 mapOriginX;
    s32 mapOriginY;
    s32 targetX;
    s32 targetY;
    CharacterRecord56 *offeredMember;
    CharacterRecord56 *squadMember;
    Loader79730Path *path;
    LoaderOption *optionRow;
    float segmentEndY;
    float segmentEndX;
    float segmentStartX;
    float segmentStartY;
    s16 initialNode;
    s16 originalCursorX;
    s16 pathStage;
    s16 cursorYBeforeSnap;
    s32 previousOption;
    s16 nextSquadPhase;
    s16 cursorXBeforeSnap;
    s16 highlightedNode;
    s16 offerIndex;
    s16 poppedDepth;
    s16 fadeFrame;
    s16 finalFrame;
    s16 cursorBeforeUp;
    s16 cursorBeforeDown;
    s16 nodeIndex;
    s16 selectedIndex;
    s32 nodeOffset;
    s16 saveStage;
    s16 routeStage;
    s16 phase;
    s16 squadStage;
    s16 restoreDepth;
    s16 panelDepth;
    s16 nextMenuPhase;
    s16 menuPhase;
    s32 scrollStepY;
    s32 cursorDeltaX;
    s32 nodeDeltaX;
    s32 panelLeft;
    s32 pixelStep;
    s32 selectedRegion;
    s32 offerRegion;
    s32 nodeDeltaY;
    s32 cursorDeltaY;
    s32 panelTop;
    s32 panelRight;
    s32 mapX;
    s32 mapY;
    s32 saveInput;
    s32 savePromptResult;
    s32 mapLeft;
    s32 mapRight;
    s32 mapUp;
    s32 mapDown;
    s32 optionInput;
    s32 squadInput;
    s32 squadPromptResult;
    s32 panelBottom;
    s32 pathPromptResult;
    s32 panelAnswer;
    s32 boundedRight;
    s32 boundedBottom;
    s32 optionSound;
    s32 centerDeltaX;
    s32 stepChanged;
    s32 skippedRows;
    s32 pointCount;
    s8 scrollY;
    s32 centerDeltaY;
    s8 pathResult;
    s32 signedEdge;
    s8 scrollX;
    struct LoaderSaveRowTag *selectedSaveRow;
    struct LoaderSaveRowTag *firstSaveRow;
    struct LoaderSaveRowTag *secondSaveRow;
    u16 *regionValues;
    u16 *offerValues;
    s32 regionValue;
    s32 offeredItem;

    u16 previousCursorX;
    u16 previousCursorY;
    u16 animationFrame;
    s32 result;
    u16 savePhase;
    u16 previousDepth;
    u16 historyDepth;
    s32 priorPanelDepth;
    u32 optionRowIndex;
    u8 offeredSquad;
    u8 savedByte;
    u8 oneBasedNode;
    u8 savedOption;
    u8 routeIndexBeforeStep;
    u8 pointIndex;
    u8 choice;
    u32 itemIndex;
    u8 previousValue;
    s32 itemSlot;
    Panel *currentPanel;
    void *panelStatus;

    phase = D_80197AF8->phase;
    result = 0;
    switch (phase) {
        case 0x0:
            D_80197AF8->history[D_80197AF8->depth].phase = ++D_80197AF8->phase;
            D_80197AF8->phase = 0x4D;
            D_80197AF8->depth++;
            goto finishFrame;
        case 0x1:
            if (D_80193A8C == NULL) {
                goto advancePhase;
            }
            D_80197AF8->history[D_80197AF8->depth].phase = ++D_80197AF8->phase;
            D_80197AF8->phase = 0x1E;
            D_80197AF8->depth++;
            goto finishFrame;
        case 0x2:
            D_80197AF8->speed = 1.0f;
            D_80197AF8->saveRows[0] = NULL;
            D_80197AF8->saveRows[1] = NULL;
            D_80197AF8->radiusScale = 0;
            if (D_801939D7[0] == 0) {
                goto clearNode;
            }
            ROUTE_MODE &= 0x7F;
            D_80197AF8->pathIndex = D_801939D7[0] - 1;
            func_0007d450(ROUTE_MODE, D_801939D7[0], D_80197AF8->route);
            if (D_80197AF8->route[0] == 0) {
                goto clearStartupFlag;
            }
            D_80197AF8->phase = 7;
        clearStartupFlag:
            D_801939D7[0] = 0;
            goto finishFrame;
        clearNode:
            D_80197AF8->pathIndex = -1;
            D_80197AF8->phase = (u16)D_80197AF8->phase + 1;
            goto finishFrame;
        case 0x3:
            if (D_80197AF8->field50 != 0) {
                goto updateReference;
            }
            D_80197AF8->field50 = 1;
        updateReference:
            func_0007d834((D_80197AF8->x + D_80197AF8->offsetX) - 0x20,
                          (D_80197AF8->y + D_80197AF8->offsetY) - 0x20);
            if (!(D_800E8100 & 0x1000)) {
                goto handleMapButtons;
            }
            initialNode = D_80197AF8->pathIndex;
            if (initialNode < 0) {
                goto finishFrame;
            }
            func_0007d224((D_80197AF8->nodes[initialNode + 1] - 1) | 0x3B000, 0U);
            D_80197AF8->history[D_80197AF8->depth].phase = D_80197AF8->phase;
            D_80197AF8->phase = 0x50;
            D_80197AF8->depth++;
            goto finishFrame;
        handleMapButtons:
            if (!(D_800E8100 & 0x8000)) {
                goto testMapMenu;
            }
            highlightedNode = D_80197AF8->pathIndex;
            if (highlightedNode < 0) {
                goto finishFrame;
            }
            if (ROUTE_MODE == (highlightedNode + 1)) {
                goto testForwardTransition;
            }
            func_0007d450(ROUTE_MODE, (highlightedNode + 1) & 0xFF, D_80197AF8->route);
            if (D_80197AF8->route[0] == 0) {
                goto finishFrame;
            }
            D_80197AF8->phase = 7;
            D_80197AF8->radiusScale = 0;
            goto finishFrame;
        testForwardTransition:
            func_801725B4(1);
            if (func_8017223C(1) == 0) {
                goto returnResult;
            }
            if (D_80197AF8->fieldE6 == 0) {
                goto requestResult10;
            }
            func_0007d1d0(0x10002, 0U);
            D_80197AF8->history[D_80197AF8->depth].phase = D_80197AF8->phase;
            D_80197AF8->phase = 0x4E;
            D_80197AF8->depth++;
            goto finishFrame;
        requestResult10:
            ROUTE_MODE |= 0x80;
            D_80197AF8->result = 0xA;
            D_80197AF8->phase = 0x63;
            goto finishFrame;
        testMapMenu:
            if (!(D_800E8100 & 2)) {
                goto testShoulderButton;
            }
            {
                SpriteSequence *sequence;
                sequence = &D_80197AF8->frames[0];
                sequence->flags = 0x80;
                sequence->commands = D_8019A544;
                sequence = &D_80197AF8->frames[1];
                sequence->flags = 0x80;
                sequence->commands = D_8019A554;
            }
            D_80197AF8->alphaStep = 0x10;
            D_80197AF8->alpha += (u8)D_80197AF8->alphaStep;
            D_80197AF8->phase = 9;
            goto finishFrame;
        testShoulderButton:
            scrollY = 0;
            if (!(D_800E8100 & 0x10)) {
                goto readCursor;
            }
            func_0007d064(6);
            D_80197AF8->selection = 0;
            func_0007e148();
            panelLeft = 0xA0 - (D_80197AF8->count * 9);
            panelTop = 0x78 - (D_800E9C0A.b4 * 0x10);
            panelBottom = panelTop + 0x1A;
            panelRight = panelLeft + 0x80;
            func_8017BFB0(0x800U, 3U, func_0007ecec, (s16)panelLeft, (s16)panelTop, (s16)panelRight,
                          (s16)panelBottom, (s16)panelLeft, (s16)panelTop, (s16)panelRight,
                          (s16)panelBottom);
            D_80197AF8->field50 = 0;
            goto advancePhase;
        readCursor:
            previousCursorX = (u16)D_80197AF8->offsetX;
            previousCursorY = (u16)D_80197AF8->offsetY;
            pixelStep = (s32)(D_80197AF8->speed + 0.5f);
            scrollX = 0;
            if (!(D_800E79B0 & 0x200)) {
                goto testRightInput;
            }
            scrollX++;
            if ((s16)previousCursorX < 0x29) {
                goto testUpInput;
            }
            D_80197AF8->offsetX = previousCursorX - pixelStep;
            goto checkVerticalButtons;
        testRightInput:
            if (!(D_800E79B0 & 0x100)) {
                goto checkVerticalButtons;
            }
            if ((s16)previousCursorX >= 0x110) {
                goto scrollRight;
            }
            D_80197AF8->offsetX = previousCursorX + pixelStep;
        scrollRight:
            scrollX--;
        checkVerticalButtons:
        testUpInput:
            if (!(D_800E79B0 & 0x800)) {
                goto testDownInput;
            }
            cursorBeforeUp = D_80197AF8->offsetY;
            scrollY++;
            if (cursorBeforeUp < 0x29) {
                goto finishButtonScroll;
            }
            D_80197AF8->offsetY = cursorBeforeUp - pixelStep;
            goto finishButtonScroll;
        testDownInput:
            if (!(D_800E79B0 & 0x400)) {
                goto readAnalogInput;
            }
            cursorBeforeDown = D_80197AF8->offsetY;
            if (cursorBeforeDown >= 0xC0) {
                goto scrollDown;
            }
            D_80197AF8->offsetY = cursorBeforeDown + pixelStep;
        scrollDown:
            scrollY--;
        finishButtonScroll:
        readAnalogInput:
            if ((scrollX == 0) & (scrollY == 0)) {
                s16 stickX = D_800C47F0[2];
                s16 stickY = D_800C47F0[3];
                s16 nextX = D_80197AF8->offsetX + stickX / 8;
                s16 nextY = D_80197AF8->offsetY - stickY / 8;
                if (nextX < 40)
                    nextX = 40;
                else if (nextX > 272)
                    nextX = 272;
                if (nextY < 40)
                    nextY = 40;
                else if (nextY > 192)
                    nextY = 192;
                D_80197AF8->offsetX = nextX;
                D_80197AF8->offsetY = nextY;
                if (stickX / 8 < 0)
                    scrollX++;
                else if (stickX / 8 > 0)
                    scrollX--;
                if (stickY / 8 > 0)
                    scrollY++;
                else if (stickY / 8 < 0)
                    scrollY--;
            }
            if ((scrollX != 0) | (scrollY != 0)) {
                if (D_80197AF8->speed < 8.0f)
                    D_80197AF8->speed *= 1.5f;
                else
                    D_80197AF8->speed = 8.0f;
            } else {
                D_80197AF8->speed = 1.0f;
            }
            if (scrollX == 0) {
                goto finishHorizontalScroll;
            }
            if (D_80197AF8->offsetX != (s16)previousCursorX) {
                goto updateVerticalScroll;
            }
            D_80197AF8->x -= pixelStep * scrollX;
        finishHorizontalScroll:
        updateVerticalScroll:
            scrollStepY = scrollY;
            if (scrollStepY == 0) {
                goto clampMapX;
            }
            if (D_80197AF8->offsetY != (s16)previousCursorY) {
                goto clampMapX;
            }
            D_80197AF8->y -= pixelStep * scrollStepY;
        clampMapX:
            mapX = D_80197AF8->x;
            if (mapX >= 0) {
                goto checkMapRight;
            }
            D_80197AF8->x = 0;
            goto clampMapY;
        checkMapRight:
            if (mapX < 0x100) {
                goto clampMapY;
            }
            D_80197AF8->x = 0x100;
        clampMapY:
            mapY = D_80197AF8->y;
            if (mapY >= 0) {
                goto checkMapBottom;
            }
            D_80197AF8->y = 0;
            goto findMapNode;
        checkMapBottom:
            if (mapY < 0x7C) {
                goto findMapNode;
            }
            D_80197AF8->y = 0x7C;
        findMapNode:
            nodeIndex = func_0007cc68();
            D_80197AF8->pathIndex = nodeIndex;
            selectedIndex = nodeIndex;
            if (selectedIndex < 0) {
                goto finishFrame;
            }
            nodeOffset = selectedIndex * 8;
            cursorXBeforeSnap = D_80197AF8->offsetX;
            mapOriginX = D_80197AF8->x - 32;
            nodeDeltaX = (((Loader79730Node *)((u8 *)D_801A7510 + nodeOffset))->x - mapOriginX) -
                         cursorXBeforeSnap;
            cursorYBeforeSnap = D_80197AF8->offsetY;
            mapOriginY = D_80197AF8->y - 32;
            nodeDeltaY = (((Loader79730Node *)((u8 *)D_801A7510 + nodeOffset))->y - mapOriginY) -
                         cursorYBeforeSnap;
            cursorDeltaX = (s16)previousCursorX - cursorXBeforeSnap;
            cursorDeltaY = (s16)previousCursorY - cursorYBeforeSnap;
            if (((cursorDeltaX > 0) & (nodeDeltaX > 0)) || ((cursorDeltaX < 0) & (nodeDeltaX < 0))) {
                if (__builtin_abs(cursorDeltaX) >= 2)
                    D_80197AF8->offsetX = D_80197AF8->offsetX - cursorDeltaX / 2;
            } else if (cursorDeltaX == 0 ||
                       __builtin_abs(cursorDeltaX) > __builtin_abs(nodeDeltaX / 4)) {
                D_80197AF8->offsetX += nodeDeltaX / 4;
            } else if (((__builtin_abs(cursorDeltaX) >= 2) & (nodeDeltaX != 0))) {
                D_80197AF8->offsetX = cursorXBeforeSnap + (nodeDeltaX > 0 ? 1 : -1);
            }
            if (((cursorDeltaY > 0) & (nodeDeltaY > 0)) || ((cursorDeltaY < 0) & (nodeDeltaY < 0))) {
                if (__builtin_abs(cursorDeltaY) >= 2)
                    D_80197AF8->offsetY = D_80197AF8->offsetY - cursorDeltaY / 2;
            } else if (cursorDeltaY == 0 ||
                       __builtin_abs(cursorDeltaY) > __builtin_abs(nodeDeltaY / 4)) {
                D_80197AF8->offsetY += nodeDeltaY / 4;
            } else if (((__builtin_abs(cursorDeltaY) >= 2) & (nodeDeltaY != 0))) {
                D_80197AF8->offsetY += nodeDeltaY > 0 ? 1 : -1;
            }
            if (D_80197AF8->offsetX < 40)
                D_80197AF8->offsetX = 40;
            else if (D_80197AF8->offsetX > 272)
                D_80197AF8->offsetX = 272;
            if (D_80197AF8->offsetY < 40)
                D_80197AF8->offsetY = 40;
            else if (D_80197AF8->offsetY > 192)
                D_80197AF8->offsetY = 192;
            goto finishFrame;
        case 0x4:
            if (!(D_800E8100 & 0x8000)) {
                goto testMenuCancel;
            }
            func_0007d064(6);
            D_80197AF8->result = 0;
            choice = D_80197AF8->choices[D_80197AF8->selection];
            switch (choice) {
                case 0:
                    D_8018F320 = 0;
                    D_80197AF8->result = 2;
                    goto finishChoice;
                case 1:
                    func_0007d3a4(0x5C000U);
                    func_8017BFB0(0x400U, 0U, func_0007f53c, 0xA0, 0x2C, 0xA0, 0x30, 0x28, 0x2C,
                                  0x11A, 0x96);
                    D_80197AF8->visibleRows = 6;
                    D_80197AF8->first = 0;
                    D_80197AF8->cursor = 0;
                    D_80197AF8->totalRows = 0xC;
                    if (func_8016FEF4(3)) {
                        D_801A76B8[5].enabled = 1;
                        D_80197AF8->totalRows++;
                    } else {
                        D_801A76B8[5].enabled = 0;
                    }
                    func_0007ca04();
                    D_80197AF8->phase = 10;
                    goto finishChoice;
                case 2:
                    func_0007cdd4();
                    if (D_80197AF8->squadCount == 0) {
                        goto finishChoice;
                    }
                    func_8017BFB0(0x400U, 0U, func_0007fb98, 0x98, 0x6A, 0xA8, 0x7A, 0x60, 0x3C, 0xE0,
                                  0x98);
                    func_8017BFB0(5U, 0U, func_0007f8bc, 0xEE, 0x22, 0xF6, 0x32, 0xC8, 0x20, 0x124,
                                  0x34);
                    func_00083970(0, &g_squad_records[D_80197AF8->squads[0].squad]);
                    D_80197AF8->phase = 0xB;
                    goto finishChoice;
                case 3:
                    D_80197AF8->result = 3;
                    goto finishChoice;
                case 4:
                    D_80197AF8->saveVisible = 2;
                    D_80197AF8->saveLast = 1;
                    D_80197AF8->saveFirst = 0;
                    func_800749C0(0xE);
                    D_80197AF8->saveRowIndex = (s16)D_80187031;
                    if (D_80197AF8->saveRowIndex < 2) {
                        goto allocateSaveRows;
                    }
                    D_80197AF8->saveRowIndex = 0;
                allocateSaveRows:
                    D_80197AF8->saveRows[0] = func_80074AD4(0);
                    D_80197AF8->saveRows[1] = func_80074AD4(1);
                    func_8017BFB0(0x400U, 0U, func_0007e94c, 0xA0, 0x14, 0xA0, 0x14, 0x30, 0x50,
                                  0x110, 0xAC);
                    D_80197AF8->history[D_80197AF8->depth].phase = ++D_80197AF8->phase;
                    D_80197AF8->phase = 0x51;
                    D_80197AF8->depth++;
                    goto finishChoice;
                case 6:
                    func_8017223C(0x40);
                    func_8009C550(D_80193A90,
                                  D_801A7510[(D_80197AF8->nodes[ROUTE_MODE] - 1)].text);
                    func_0007d1d0(0x1000D, 0U);
                    D_80197AF8->phase = 3;
                    D_80197AF8->history[D_80197AF8->depth].phase = 3;
                    historyDepth = (u16)D_80197AF8->depth;
                    menuPhase = 0x28;
                    D_80197AF8->phase = menuPhase;
                    D_80197AF8->depth = historyDepth + 1;
                case 5:
                case 7:
                default:
                    break;
            }
        finishChoice:
            if (D_80197AF8->result == 0) {
                goto checkMenuPhase;
            }
            D_80197AF8->phase = 0x62;
        checkMenuPhase:
            if (D_80197AF8->phase == 4) {
                goto returnResult;
            }
            func_8017C2FC(func_8017F334(0x800U));
            return result;
        testMenuCancel:
            if (!(D_800E8100 & 0x4000)) {
                goto testPreviousChoice;
            }
            func_8017C2FC(func_8017F334(0x800U));
            func_0007d064(8);
            D_80197AF8->field50 = 1;
            D_80197AF8->phase = (u16)D_80197AF8->phase - 1;
            goto finishFrame;
        testPreviousChoice:
            if (!(D_800E8700 & 0x200)) {
                goto testNextChoice;
            }
            func_0007d064(2);
            if (D_80197AF8->selection)
                D_80197AF8->selection--;
            else
                D_80197AF8->selection = D_80197AF8->count - 1;
            goto finishFrame;
        testNextChoice:
            if (!(D_800E8700 & 0x100)) {
                goto testMenuStart;
            }
            func_0007d064(2);
            D_80197AF8->selection =
                D_80197AF8->selection == D_80197AF8->count - 1 ? 0 : D_80197AF8->selection + 1;
            goto finishFrame;
        testMenuStart:
            if (!(D_800E8100 & 0x1000)) {
                goto finishFrame;
            }
            func_0007d224((D_80197AF8->choices[D_80197AF8->selection] + 0x28) | 0x31000, 0U);
            D_80197AF8->history[D_80197AF8->depth].phase = D_80197AF8->phase;
            D_80197AF8->phase = 0x50;
            D_80197AF8->depth++;
            goto finishFrame;
        case 0x5:
            saveInput = func_0007d0a0((LoaderSelection *)&D_80197AF8->saveRowIndex) & 0xFFFF;
            if (saveInput == 1) {
                goto openSavePrompt;
            }
            if (saveInput == 2) {
                goto cancelSaveMenu;
            }
            return result;
        openSavePrompt:
            func_0007d064(9);
            func_8017EF24(0x46048, 0x100U, 0x98, 0xAC, 0xA8, 0xBC, 0x24, 0xA0, 0x11C, 0xC8);
            savePhase = (u16)D_80197AF8->phase;
            D_80197AF8->radiusScale = 0;
            D_80197AF8->phase = savePhase + 1;
            goto finishFrame;
        cancelSaveMenu:
            func_0007d064(8);
            D_80197AF8->radiusScale = 2;
            D_80197AF8->phase = (u16)D_80197AF8->phase + 1;
            goto finishFrame;
        case 0x6:
            saveStage = D_80197AF8->radiusScale;
            if (saveStage == 1) {
                goto selectSaveNode;
            }
            if (saveStage < 2) {
                goto testSaveBegin;
            }
            goto testSaveClose;
        testSaveBegin:
            if (saveStage == 0) {
                goto readSavePrompt;
            }
            return result;
        testSaveClose:
            if (saveStage == 2) {
                goto closeSavePanel;
            }
            if (saveStage == 3) {
                goto releaseFirstSaveRow;
            }
            return result;
        readSavePrompt:
            savePromptResult = (s32)g_panel_list->fieldD4;
            if (savePromptResult == -1) {
                goto finishFrame;
            }
            if (savePromptResult != 0) {
                goto previousSavePhase;
            }
            D_80197AF8->radiusScale = saveStage + 1;
            goto pushSavePhase;
        previousSavePhase:
            D_80197AF8->phase = (u16)D_80197AF8->phase - 1;
        pushSavePhase:
            D_80197AF8->history[D_80197AF8->depth].phase = D_80197AF8->phase;
            D_80197AF8->phase = 0x51;
            D_80197AF8->depth++;
            goto finishFrame;
        selectSaveNode:
            savedByte = D_801936AA[0];
            D_801936AA[0] = D_80197AF8->nodes[ROUTE_MODE];
            func_8007485C((s32)D_80197AF8->saveRowIndex);
            D_801936AA[0] = savedByte;
            D_80187031 = (u8)(u16)D_80197AF8->saveRowIndex;
            func_8007485C(0xE);
            func_0007d064(0);
            selectedSaveRow = D_80197AF8->saveRows[D_80197AF8->saveRowIndex];
            if (selectedSaveRow == NULL) {
                goto reloadSaveRow;
            }
            func_800712C4(selectedSaveRow);
        reloadSaveRow:
            D_80197AF8->saveRows[D_80197AF8->saveRowIndex] =
                func_80074AD4((s32)D_80197AF8->saveRowIndex);
            D_80197AF8->radiusScale = (u16)D_80197AF8->radiusScale + 1;
        closeSavePanel:
            func_8017C384(func_8017F334(0x400U));
            D_80197AF8->radiusScale = (u16)D_80197AF8->radiusScale + 1;
            D_80197AF8->history[D_80197AF8->depth].phase = D_80197AF8->phase;
            D_80197AF8->phase = 0x51;
            D_80197AF8->depth++;
            goto finishFrame;
        releaseFirstSaveRow:
            firstSaveRow = D_80197AF8->saveRows[0];
            if (firstSaveRow == NULL) {
                goto releaseSecondSaveRow;
            }
            func_800712C4(firstSaveRow);
        releaseSecondSaveRow:
            secondSaveRow = D_80197AF8->saveRows[1];
            if (secondSaveRow == NULL) {
                goto returnToMap;
            }
            func_800712C4(secondSaveRow);
        returnToMap:
            D_80197AF8->phase = 3;
            goto finishFrame;
        case 0x7:
            routeStage = D_80197AF8->radiusScale;
            switch (routeStage) {
                case 0:
                    D_80197AF8->fieldE2 = 0;
                    D_80197AF8->radiusScale = (u16)D_80197AF8->radiusScale + 1;
                case 1:
                    routeIndexBeforeStep = D_80197AF8->fieldE2;
                    D_80197AF8->fieldE1 = func_0007dc08(D_80197AF8->route[routeIndexBeforeStep],
                                                        D_80197AF8->route[routeIndexBeforeStep + 1]);
                    D_80197AF8->fieldE4 = 0;
                    ROUTE_MODE = D_80197AF8->route[D_80197AF8->fieldE2];
                    if (D_80197AF8->fieldE2 == 0) {
                        goto checkRouteResult;
                    }
                    func_801725B4(-1);
                    if (func_8017223C(1) == 0) {
                        goto checkRouteResult;
                    }
                    D_80197AF8->result = 0xA;
                    D_80197AF8->phase = 0x63;
                checkRouteResult:
                    if (D_80197AF8->result == 0xA) {
                        goto prepareWaypoints;
                    }
                    func_801725B4(1);
                    if (func_8017223C(1) == 0) {
                        goto prepareWaypoints;
                    }
                    if (D_80197AF8->fieldE2 != 0) {
                        goto requestRouteExit;
                    }
                    if (D_80197AF8->fieldE6 == 0) {
                        goto finishRouteResult;
                    }
                    func_0007d1d0(0x10002, 0U);
                    D_80197AF8->phase = 3;
                    D_80197AF8->history[D_80197AF8->depth].phase = 3;
                    D_80197AF8->phase = 0x4E;
                    D_80197AF8->depth = (u16)D_80197AF8->depth + 1;
                    goto prepareWaypoints;
                finishRouteResult:
                requestRouteExit:
                    D_80197AF8->result = 0xA;
                    D_80197AF8->phase = 0x63;
                    ROUTE_MODE |= 0x80;
                prepareWaypoints:
                    D_80197AF8->radiusScale = (u16)D_80197AF8->radiusScale + 1;
                case 2:
                    pointCount = 1;
                    if (D_80197AF8->fieldE4 != 0) {
                        goto beginRouteSegment;
                    }
                    D_80197AF8->pathX[0] =
                        (s16)(u16)D_801A7510[D_80197AF8->route[D_80197AF8->fieldE2] - 1].x;
                    signedEdge = (s8)D_80197AF8->fieldE1;
                    D_80197AF8->pathY[0] =
                        (s16)D_801A7510[(D_80197AF8->route[D_80197AF8->fieldE2] - 1)].y;
                    {
                        s32 i;
                        s16 edge;
                        s16 px, py;
                        if (signedEdge < 0) {
                            edge = (~signedEdge);
                            for (i = 6; i >= 0; i--) {
                                px = ((u16 *)D_801A70B0)[edge * 14 + i * 2];
                                py = ((u16 *)D_801A70B0)[edge * 14 + i * 2 + 1];
                                if (((s16 *)D_801A70B0)[edge * 14 + i * 2]) {
                                    D_80197AF8->pathX[pointCount] = px;
                                    D_80197AF8->pathY[pointCount] = py;
                                    pointCount++;
                                }
                            }
                            {
                                Loader79730State *const map = D_80197AF8;
                                map->pathX[pointCount] =
                                    D_801A7510[map->route[map->fieldE2 + 1] - 1].x;
                                py = D_801A7510[map->route[map->fieldE2 + 1] - 1].y;
                                map->pathY[pointCount++] = py;
                            }
                        } else {
                            edge = signedEdge - 1;
                            for (i = 0; i < 7; i++) {
                                px = ((u16 *)D_801A70B0)[edge * 14 + i * 2];
                                py = ((u16 *)D_801A70B0)[edge * 14 + i * 2 + 1];
                                if (((s16 *)D_801A70B0)[edge * 14 + i * 2]) {
                                    D_80197AF8->pathX[pointCount] = px;
                                    D_80197AF8->pathY[pointCount] = py;
                                    pointCount++;
                                }
                            }
                            {
                                Loader79730State *const map = D_80197AF8;
                                map->pathX[pointCount] =
                                    D_801A7510[map->route[map->fieldE2 + 1] - 1].x;
                                py = D_801A7510[map->route[map->fieldE2 + 1] - 1].y;
                                map->pathY[pointCount++] = py;
                            }
                        }
                        {
                            Loader79730State *const sentinel = D_80197AF8;
                            sentinel->pathX[pointCount] = 0;
                            sentinel->pathY[pointCount] = 0;
                        }
                    }
                beginRouteSegment: {
                    s16 startX, startY;
                    s32 endX, endY;
                    pointIndex = D_80197AF8->fieldE4;
                    segmentStartX = (float)D_80197AF8->pathX[pointIndex];
                    segmentStartY = (float)D_80197AF8->pathY[pointIndex];
                    segmentEndX = (float)D_80197AF8->pathX[pointIndex + 1];
                    segmentEndY = (float)D_80197AF8->pathY[pointIndex + 1];
                    D_80197AF8->fieldE4 = pointIndex + 1;
                    startX = (s32)segmentStartX;
                    startY = (s32)segmentStartY;
                    endX = (s32)segmentEndX;
                    endY = (s32)segmentEndY;
                    D_80197AF8->referenceX = startX;
                    D_80197AF8->referenceY = startY;
                    func_0007d834(endX, endY);
                    motion = D_80197AF8;
                    motion->fieldE3 = 0;
                    phaseMap = D_80197AF8;
                    motion->stepX = (segmentEndX - segmentStartX) / 6.0f;
                    motion->stepY = (segmentEndY - segmentStartY) / 6.0f;
                }
                    goto incrementRadius;
                case 3:
                    D_80197AF8->fieldE6 = 0;
                    D_80196AA5 = 0;
                    D_80197AF8->fieldE3 += 1;
                    {
                        float delta;
                        float frame;

                        frame = D_80197AF8->fieldE3;
                        delta = route_displacement(D_80197AF8->stepX, frame);
                        D_80197AF8->referenceX =
                            (s32)(D_80197AF8->pathX[D_80197AF8->fieldE4 - 1] + delta);
                        delta = route_displacement(D_80197AF8->stepY, frame);
                        D_80197AF8->referenceY =
                            (s32)(D_80197AF8->pathY[D_80197AF8->fieldE4 - 1] + delta);
                    }
                    if (D_80197AF8->fieldE3 != 6) {
                        goto returnResult;
                    }
                    func_8016C5BC(&g_calendar_date);
                    func_80171FE0(0x43, 3);
                    if (D_80197AF8->pathX[D_80197AF8->fieldE4 + 1] != 0) {
                        goto previousPathStage;
                    }
                    if (D_80197AF8->route[D_80197AF8->fieldE2 + 2] == 0) {
                        goto finishRouteStage;
                    }
                    func_0007d064(0x18);
                    D_80197AF8->fieldE2 += 1;
                    D_80197AF8->radiusScale = 1;
                    goto finishFrame;
                finishRouteStage:
                    func_0007d064(0x18);
                    goto advanceStage;
                case 4: {
                    s16 nodeY;
                    Loader79730State *state = D_80197AF8;
                    oneBasedNode = (u8)state->pathIndex + 1;
                    ROUTE_MODE = oneBasedNode;
                    state->referenceX = D_801A7510[(u8)oneBasedNode - 1].x;
                    nodeY = D_801A7510[ROUTE_MODE - 1].y;
                    state->phase = 3;
                    state->referenceY = nodeY;
                    func_801725B4(-1);
                }
                    if (func_8017223C(1) == 0) {
                        goto checkRouteTransition;
                    }
                    D_80197AF8->result = 0xA;
                    D_80197AF8->phase = 0x63;
                checkRouteTransition:
                    if (func_8017223C(1) == 0) {
                        goto finishFrame;
                    }
                    if (D_801936A7[0] != 0xFF) {
                        goto applyRouteFlags;
                    }
                    D_801936A7[0] = 0;
                    D_8018F481 = 0;
                applyRouteFlags:
                    D_8018F481 = D_801936A7[0];
                    ROUTE_MODE |= 0x80;
                    D_80197AF8->result = 0xA;
                    D_80197AF8->phase = 0x63;
                    goto finishFrame;
                default:
                    goto finishFrame;
            }
        case 0x9:
            if (!(D_800E9BE4 & 2)) {
                goto fadeMap;
            }
            if (!(D_800E9BE4 & 0x200)) {
                goto scrollMapRight;
            }
            mapLeft = D_80197AF8->x - 4;
            D_80197AF8->x = mapLeft & ((s32)~mapLeft >> 0x1F);
            goto checkMapUp;
        scrollMapRight:
            if (!(D_800E9BE4 & 0x100)) {
                goto checkMapUp;
            }
            mapRight = D_80197AF8->x + 4;
            boundedRight = 0x100;
            if (mapRight >= 0x101) {
                goto storeMapRight;
            }
            boundedRight = mapRight;
        storeMapRight:
            D_80197AF8->x = boundedRight;
        checkMapUp:
            if (!(D_800E9BE4 & 0x800)) {
                goto scrollMapDown;
            }
            mapUp = D_80197AF8->y - 4;
            D_80197AF8->y = mapUp & ((s32)~mapUp >> 0x1F);
            goto recenterCursor;
        scrollMapDown:
            if (!(D_800E9BE4 & 0x400)) {
                goto recenterCursor;
            }
            mapDown = D_80197AF8->y + 4;
            boundedBottom = 0x7C;
            if (mapDown >= 0x7D) {
                goto storeMapDown;
            }
            boundedBottom = mapDown;
        storeMapDown:
            D_80197AF8->y = boundedBottom;
            goto recenterCursor;
        fadeMap:
            D_80197AF8->alphaStep = -0x10;
            D_80197AF8->phase = 3;
        recenterCursor:
            originalCursorX = D_80197AF8->offsetX;
            centerDeltaX = 0xA0 - originalCursorX;
            centerDeltaY = 0x78 - D_80197AF8->offsetY;
            if (centerDeltaX >= 0) {
                goto recenterX;
            }
            centerDeltaX += 7;
        recenterX:
            D_80197AF8->offsetX = originalCursorX + (centerDeltaX >> 3);
            if (centerDeltaY >= 0) {
                goto recenterY;
            }
            centerDeltaY += 7;
        recenterY:
            D_80197AF8->offsetY = (u16)D_80197AF8->offsetY + (centerDeltaY >> 3);
            goto finishFrame;
        case 0xA: {
            skipped = 0;
            optionIndex = 0;
            if (D_80197AF8->cursor >= 0) {
                listRow = D_801A76B8;
                do {
                    skipped += !listRow[optionIndex].enabled;
                    optionIndex++;
                } while (optionIndex <= D_80197AF8->cursor);
            }
            optionRowIndex = D_80197AF8->cursor + skipped;
            previousOption = D_80197AF8->cursor;
        }
            optionRow = &D_801A76B8[optionRowIndex];
            previousValue = optionRow->saved;
            optionInput = func_0007d0a0((LoaderSelection *)&D_80197AF8->cursor) & 0xFFFF;
            if (optionInput == 1) {
                goto acceptOption;
            }
            if (optionInput == 2) {
                goto closeOptionPanels;
            }
            goto refreshOptionRow;
        acceptOption:
            if (optionRow->flags & 0x80) {
                goto chooseAlternateSound;
            }
            optionSound = 0;
            if (D_80197AF8->cursor != D_80197AF8->totalRows) {
                goto playOptionSound;
            }
        chooseAlternateSound:
            optionSound = 0x1B;
        playOptionSound:
            func_0007d064(optionSound);
            if (D_80197AF8->cursor != D_80197AF8->totalRows) {
                goto cycleOption;
            }
            func_0007cb38();
            goto applyOption;
        cycleOption: {
            optionRow->saved =
                optionRow->saved + 1 > optionRow->last ? optionRow->first : optionRow->saved + 1;
        }
            goto applyOption;
        closeOptionPanels:
            func_8017C384(func_8017F334(0x400U));
            func_8017C384(func_8017F334(5U));
            D_80197AF8->phase = 3;
            goto applyOption;
        refreshOptionRow:
            if (previousOption == D_80197AF8->cursor)
                goto adjustOption;
            {
                skipped = 0;
                optionIndex = 0;
                if (D_80197AF8->cursor >= 0) {
                    listRow = D_801A76B8;
                    do {
                        skipped += !listRow[optionIndex].enabled;
                        optionIndex++;
                    } while (optionIndex <= D_80197AF8->cursor);
                }
                skippedRows = skipped;
            }
            optionRow = &D_801A76B8[D_80197AF8->cursor + skippedRows];
            previousValue = optionRow->saved;
            func_0007d3a4(optionRow->pad0D[0] | 0x5C000);
        adjustOption:
            if (D_80197AF8->cursor == D_80197AF8->totalRows) {
                goto applyOption;
            }
            if (!(optionRow->flags & 0x80)) {
                if (D_800C4B28 & 0x200) {
                    if (optionRow->saved > optionRow->first)
                        optionRow->saved--;
                    else
                        optionRow->saved = optionRow->last;
                } else if (D_800C4B28 & 0x100) {
                    if (optionRow->saved < optionRow->last)
                        optionRow->saved++;
                    else
                        optionRow->saved = optionRow->first;
                }
            } else {
                if (D_800C4B28 & 0x200) {
                    if (optionRow->saved > optionRow->first)
                        optionRow->saved--;
                } else if (D_800C4B28 & 0x100) {
                    if (optionRow->saved < optionRow->last)
                        optionRow->saved++;
                }
            }
            if (optionRow->saved == previousValue) {
                goto returnResult;
            }
            if (optionRow->flags & 0x80)
                func_0007d064(27);
            else
                func_0007d064(0);
        applyOption:
            if (optionRow->saved == previousValue) {
                goto finishFrame;
            }
            switch (optionRowIndex) {
                case 0:
                    D_800E9C0A.h2 = D_801A69BC[optionRow->saved];
                    break;
                case 1:
                    D_800E9C0A.h0 = ((4 - optionRow->saved) << 7) + 0x100;
                    break;
                case 2:
                    D_800E9C0A.b6 = optionRow->saved;
                    break;
                case 3:
                    D_800E9C0A.b4 = optionRow->saved;
                    break;
                case 4:
                    D_800E9C0A.b9 = optionRow->saved;
                    break;
                case 5:
                    D_800E9C0A.bA = optionRow->saved;
                    break;
                case 6:
                    D_800E9C0A.bB = optionRow->saved;
                    break;
                case 7:
                    D_800E9C0A.bC = optionRow->saved;
                    break;
                case 8:
                    D_800E9C0A.b5 = optionRow->saved;
                    break;
                case 9:
                    D_800E9C0A.b8 = optionRow->saved;
                    break;
                case 10:
                    D_800E9C0A.bD = optionRow->saved;
                    break;
                case 11:
                    D_800E9C0A.bE = optionRow->saved;
                    break;
                case 12:
                    savedOption = optionRow->saved;
                    D_800E9C0A.b7 = savedOption;
                    D_800EA8CC(savedOption == 0);
                    break;
                default:
                    goto finishFrame;
            }
            return result;
        case 0xB:
            nextSquadPhase = (u16)D_80197AF8->phase + 1;
            D_80197AF8->phase = nextSquadPhase;
            if (D_800E9C0A.b6 == 0) {
                goto waitForSquadPanel;
            }
            func_0007d2a4(0x17083, 0U);
            D_80197AF8->history[D_80197AF8->depth].phase = D_80197AF8->phase;
            D_80197AF8->phase = 0x50;
            D_80197AF8->depth++;
            goto finishFrame;
        waitForSquadPanel:
            D_80197AF8->history[D_80197AF8->depth].phase = nextSquadPhase;
            D_80197AF8->phase = 0x51;
            D_80197AF8->depth++;
            goto finishFrame;
        case 0xC:
            squadInput = func_0007d0a0((LoaderSelection *)&D_80197AF8->field31A) & 0xFFFF;
            if (squadInput == 1) {
                goto readSelectedSquad;
            }
            if (squadInput == 2) {
                goto cancelSquad;
            }
            goto updateSquadDisplay;
        readSelectedSquad:
            squadIndex = D_80197AF8->squads[D_80197AF8->field31A].squad;
            selectedRegion = (ROUTE_MODE & 63) - 1;
            memberIndex = g_squad_records[squadIndex].members[0];
            squadMember = &g_player_character_records[memberIndex];
            if (squadMember->record.hp != 0) {
                goto acceptSquad;
            }
            func_0007d2f8(0x46050, 0U);
            D_80197AF8->history[D_80197AF8->depth].phase = (s16)(u16)D_80197AF8->phase;
            D_80197AF8->phase = 0x50;
            D_80197AF8->depth = (u16)D_80197AF8->depth + 1;
            goto updateSquadDisplay;
        acceptSquad:
            func_0007d064(6);
            if (D_80196AA6 != 4) {
                goto rememberSquadPrice;
            }
            if ((u32)(squadMember->record.primary_class_id - 0x51) >= 3U) {
                goto rememberSquadPrice;
            }
            regionValues = D_801A7AF4[selectedRegion];
            regionValue = *regionValues;
            if (regionValue == 0) {
                goto rememberSquadPrice;
            }
            if ((s32)regionValue < 0x3E8) {
                goto rememberSquadPrice;
            }
            if (func_8016FEF4(
                    (s16)(D_801A69A2[((regionValue % 1000) * 4) + squadMember->record.element] -
                          0x1D8)) != 0) {
                goto rememberSquadPrice;
            }
            g_battle_clash_descriptor.flags |= 0x80;
        rememberSquadPrice:
            D_801939DC[0] = D_80197AF8->squads[D_80197AF8->field31A].value;
            D_80197AF8->radiusScale = 0;
            D_80197AF8->phase = (u16)D_80197AF8->phase + 1;
            goto updateSquadDisplay;
        cancelSquad:
            func_0007d064(8);
            func_8017C384(func_8017F334(0x400U));
            func_8017C384(func_8017F334(5U));
            nextMenuPhase = 3;
            D_80197AF8->phase = nextMenuPhase;
        updateSquadDisplay:
            func_00083970(0, &g_squad_records[D_80197AF8->squads[D_80197AF8->field31A].squad]);
            return result;
        case 0xD:
            squadStage = D_80197AF8->radiusScale;
            if (squadStage == 1) {
                goto readSquadPrompt;
            }
            if (squadStage < 2) {
                goto checkSquadPromptStart;
            }
            goto checkSquadPurchase;
        checkSquadPromptStart:
            if (squadStage == 0) {
                goto openSquadPrompt;
            }
            return result;
        checkSquadPurchase:
            if (squadStage == 2) {
                goto checkPurchase;
            }
            return result;
        openSquadPrompt:
            func_0007d1d0(0x1000C, 0U);
        advanceStage:
            phaseMap = D_80197AF8;
        incrementRadius:
            phaseMap->radiusScale++;
            goto finishFrame;
        readSquadPrompt:
            squadPromptResult = (s32)g_panel_list->fieldD4;
            if (squadPromptResult == -1) {
                goto finishFrame;
            }
            if (squadPromptResult != 0) {
                goto previousSquadPhase;
            }
            D_80197AF8->radiusScale = squadStage + 1;
            goto waitForSquadPrompt;
        previousSquadPhase:
            D_80197AF8->phase = (u16)D_80197AF8->phase - 1;
        waitForSquadPrompt:
            D_80197AF8->history[D_80197AF8->depth].phase = D_80197AF8->phase;
            D_80197AF8->phase = 0x51;
            D_80197AF8->depth++;
            goto finishFrame;
        checkPurchase:
            offerIndex = D_80197AF8->field31A;
            if ((u32)D_80197AF8->squads[offerIndex].value <= (u32)g_player_goth[0]) {
                goto readOffer;
            }
            func_0007d2f8(0x4604E, 0U);
            D_80197AF8->phase = 0xC;
            D_80197AF8->history[D_80197AF8->depth].phase = 0xC;
            D_80197AF8->phase = 0x50;
            D_80197AF8->depth++;
            goto finishFrame;
        readOffer: {
            s32 squadOffset, value, member;
            itemSlot = D_80196AA6;
            offeredSquad = D_80197AF8->squads[offerIndex].squad;
            g_battle_clash_descriptor.flags = 8;
            g_battle_side1_source.squad_index = 0;
            g_battle_side0_source.squad_index = offeredSquad;
            squadOffset = (u8)offeredSquad * 25;
            offerRegion = (ROUTE_MODE & 63) - 1;
            value = D_801A7AE0[offerRegion][itemSlot].value;
            member = ((u8 *)g_squad_records)[squadOffset + 2];
            itemIndex = value - 1;
            offeredMember = &g_player_character_records[member];
        }
            if (itemSlot != 4) {
                goto applyOffer;
            }
            if ((u32)(offeredMember->record.primary_class_id - 0x51) >= 3U) {
                goto applyOffer;
            }
            offerValues = D_801A7AF4[offerRegion];
            offeredItem = *offerValues;
            if (offeredItem == 0) {
                goto applyOffer;
            }
            if ((s32)offeredItem < 0x3E8) {
                goto applyOffer;
            }
            offeredItem = D_801A69A2[((offeredItem % 1000) * 4) + offeredMember->record.element];
            if (func_8016FEF4((s16)(offeredItem - 0x1D8)) != 0) {
                goto applyOffer;
            }
            itemSlot = 5;
            itemIndex = offeredItem - 1;
            g_battle_clash_descriptor.flags |= 0x80;
        applyOffer:
            D_80193670 = (u8)(itemIndex >> 8);
            g_player_goth[0] -= D_80197AF8->squads[D_80197AF8->field31A].value;
            D_80196AA6 = (D_80196AA6 + 1) % 5;
            D_80193671[0] = itemIndex;
            D_80193672 = D_801A7AE0[offerRegion][itemSlot].field3;
            func_801707F4();
            D_801936A8 = 0x44;
            func_80172394();
            func_8017223C(8);
            D_80197AF8->result = 0xB;
            D_80197AF8->phase = 0x62;
            goto finishFrame;
        case 0x14:
            targetX = D_801A7510[(ROUTE_MODE & 0x3F) - 1].x - 0x80;
            D_80197AF8->dx = (float)(D_80197AF8->x - targetX) / 16.0f;
            targetY = D_801A7510[(ROUTE_MODE & 0x3F) - 1].y - 0x3E;
            D_80197AF8->dy = (float)(D_80197AF8->y - targetY) / 16.0f;
            D_80197AF8->pathIndex = (ROUTE_MODE & 0x3F) - 1;
            D_80197AF8->radiusScale = 0;
            D_80197AF8->phase = (u16)D_80197AF8->phase + 1;
            goto finishFrame;
        case 0x15:
            animationFrame = (u16)D_80197AF8->radiusScale;
            D_80197AF8->radiusScale = animationFrame + 1;
            if ((s16)animationFrame >= 0x10) {
                goto finishMapAnimation;
            }
            {
                Loader79730State *map, *cursorMap;
                s32 negative;
                s32 nx, x, y, originX, originY, dx, dy, index;
                s16 cursorX, cursorY;
                map = D_80197AF8;
                x = (s32)(map->x - map->dx);
                y = (s32)(map->y - map->dy);
                if (x < 0)
                    x = 0;
                else if (x >= 256)
                    x = 256;
                if (y < 0)
                    y = 0;
                else if (y >= 124)
                    y = 124;
                map = *(Loader79730State *const *)&D_80197AF8;
                map->x = x;
                map->y = y;
                index = (ROUTE_MODE & 63) - 1;
                nx = D_801A7510[index].x;
                originX = map->x - 32;
                cursorX = map->offsetX;
                dx = nx - originX - cursorX;
                originY = y - 32;
                cursorY = map->offsetY;
                dy = D_801A7510[index].y - originY - cursorY;
                if (dx < 0)
                    dx += 3;
                negative = dy < 0;
                y = dy;
                cursorMap = D_80197AF8;
                map->offsetX = cursorX + (dx >> 2);
                if (negative) {
                    y = 3;
                    y += dy;
                }
                cursorMap->offsetY += y >> 2;
            }
            goto finishFrame;
        finishMapAnimation:
            previousDepth = (u16)D_80197AF8->depth;
            D_80197AF8->radiusScale = 0;
            poppedDepth = previousDepth - 1;
            D_80197AF8->depth = poppedDepth;
            D_80197AF8->phase = D_80197AF8->history[poppedDepth].phase;
            goto finishFrame;
        case 0x1E:
            state = D_80197AF8;
            pathStage = state->radiusScale;
            if (pathStage == 0) {
                goto beginPathStep;
            }
            stepChanged = 0;
            if (pathStage == 1) {
                goto advancePathStep;
            }
            return result;
        beginPathStep:
            pathResult = func_0007d9cc();
            if (pathResult < 0) {
                goto restorePanelPhase;
            }
            if (pathResult != 0) {
                goto waitForPathStep;
            }
            D_80197AF8->timer = 5;
            D_80197AF8->history[D_80197AF8->depth].phase = D_80197AF8->phase;
            D_80197AF8->phase = 0x4C;
            D_80197AF8->depth++;
            goto finishFrame;
        waitForPathStep:
            D_80197AF8->timer = 5;
            D_80197AF8->radiusScale = (u16)D_80197AF8->radiusScale + 1;
            D_80197AF8->history[D_80197AF8->depth].phase = D_80197AF8->phase;
            D_80197AF8->phase = 0x4C;
            D_80197AF8->depth++;
            goto finishFrame;
        advancePathStep:
            path = &state->path;
            if (state->path.reverse) {
                routeIndex = state->path.step;
                if (routeIndex == 0)
                    goto checkPathChange;
                state->path.step--;
            } else {
                routeIndex = state->path.step;
                if (routeIndex >= 6)
                    goto checkPathChange;
                state->path.step++;
            }
            stepChanged = 1;
        checkPathChange:
            if (!(stepChanged & 0xFF)) {
                goto finishPathStep;
            }
            func_0007d064(0x2D8);
            path->active = 1;
            D_80197AF8->timer = 5;
            D_80197AF8->history[D_80197AF8->depth].phase = D_80197AF8->phase;
            D_80197AF8->phase = 0x4C;
            D_80197AF8->depth++;
            goto finishFrame;
        finishPathStep:
            func_0007d90c((u8)path->pair, path->visible);
            path->active = 0;
            path->pair = 0;
        previousPathStage:
            D_80197AF8->radiusScale -= 1;
            goto finishFrame;
        case 0x28:
            pathPromptResult = (s32)g_panel_list->fieldD4;
            if (pathPromptResult == -1) {
                goto finishFrame;
            }
            if (pathPromptResult != 0) {
                goto closePathPrompt;
            }
            D_80197AF8->result = 9;
            D_80197AF8->phase = 0x63;
            goto finishFrame;
        closePathPrompt:
            func_801707F4();
            func_80172368();
            func_80172394();
            D_80197AF8->depth--;
            D_80197AF8->phase = D_80197AF8->history[D_80197AF8->depth].phase;
            D_80197AF8->field50 = 1;
            D_80197AF8->history[D_80197AF8->depth].phase = D_80197AF8->phase;
            D_80197AF8->phase = 0x51;
            D_80197AF8->depth++;
            goto finishFrame;
        case 0x4C:
            if (D_80197AF8->timer != 0) {
                goto returnResult;
            }
            previousDepth = (u16)D_80197AF8->depth;
            poppedDepth = previousDepth - 1;
            D_80197AF8->depth = poppedDepth;
            D_80197AF8->phase = D_80197AF8->history[poppedDepth].phase;
            goto finishFrame;
        case 0x4D:
            fadeFrame = (u16)D_80197AF8->radiusScale + 1;
            D_80197AF8->radiusScale = fadeFrame;
            if (fadeFrame != 0x15) {
                goto returnResult;
            }
            D_80197AF8->fade = 0;
            priorPanelDepth = (u16)D_80197AF8->depth;
            D_80197AF8->radiusScale = 0;
            panelDepth = priorPanelDepth - 1;
            D_80197AF8->depth = panelDepth;
            D_80197AF8->phase = D_80197AF8->history[panelDepth].phase;
            goto returnResult;
        case 0x4E:
            panelAnswer = (s32)g_panel_list->fieldD4;
            if (panelAnswer == -1) {
                goto finishFrame;
            }
            if (panelAnswer != 0) {
                goto clearPanelFlags;
            }
            ROUTE_MODE |= 0x80;
            D_80197AF8->result = 0xA;
            D_80197AF8->phase = 0x63;
            goto finishFrame;
        clearPanelFlags:
            D_801936A7[0] = 0;
            D_801936AA[0] = 0;
            restoreDepth = (u16)D_80197AF8->depth - 1;
            D_80197AF8->depth = restoreDepth;
            D_80197AF8->phase = (s16)(u16)D_80197AF8->history[restoreDepth].phase;
            goto finishFrame;
        case 0x50:
            panelStatus = func_8017F334(0x100U);
            goto checkPanelStatus;
        case 0x51:
            currentPanel = func_8017F3C0();
            if (currentPanel == NULL) {
                goto restorePanelPhase;
            }
            panelStatus = (void *)(u32)(u16)currentPanel->field28;
        checkPanelStatus:
            if (panelStatus != NULL) {
                goto returnResult;
            }
        restorePanelPhase:
            priorPanelDepth = (u16)D_80197AF8->depth;
            panelDepth = priorPanelDepth - 1;
            D_80197AF8->depth = panelDepth;
            D_80197AF8->phase = D_80197AF8->history[panelDepth].phase;
            goto returnResult;
        case 0x62:
        advancePhase:
            D_80197AF8->phase++;
            goto finishFrame;
        case 0x63:
            if (D_80197AF8->result == 2) {
                goto leaveMap;
            }
            func_800EA7E4(g_bgm_sound_channel, 0x3C);
        leaveMap:
            func_8017BED4();
            D_80197AF8->radiusScale = 0;
            if (D_80197AF8->result != 0xA) {
                goto beginExitFade;
            }
            func_0007d064(0x285);
            D_80197AF8->history[D_80197AF8->depth].phase = ++D_80197AF8->phase;
            D_80197AF8->phase = 0x14;
            D_80197AF8->depth++;
            goto finishFrame;
        beginExitFade:
            D_80197AF8->buffer3C = func_0007dca0();
            D_80197AF8->phase = 0x66;
            goto finishFrame;
        case 0x64:
            D_80197AF8->buffer3C = func_0007dca0();
            D_80197AF8->phase = (u16)D_80197AF8->phase + 1;
            goto finishFrame;
        case 0x65:
            D_80197AF8->fade = 1;
            func_0007dea8(0xA0, 0x78);
            goto advanceExitFade;
        case 0x66:
            D_80197AF8->fade = 1;
        advanceExitFade:
            finalFrame = (u16)D_80197AF8->radiusScale + 1;
            D_80197AF8->radiusScale = finalFrame;
            if (finalFrame < 0x15) {
                goto returnResult;
            }
            D_80197AF8->phase = 0x6E;
            goto finishFrame;
        case 0x6E:
            result = D_80197AF8->result;
            func_00079d18();
        default:
            break;
    }
finishFrame:
    return result;
returnResult:
    return result;
}

static void func_0007ca04(void) {
    LoaderOption *option = D_801A76B8;
    if (D_800E9C0A.h2 == 0x100) {
        D_801A76B8[0].saved = 0;
    } else if (D_800E9C0A.h2 == 0x200) {
        D_801A76B8[0].saved = 1;
    } else {
        D_801A76B8[0].saved = 2;
    }
    (++option)->saved = 4 - (D_800E9C0A.h0 - 0x100) / 128;
    (++option)->saved = D_800E9C0A.b6;
    (++option)->saved = D_800E9C0A.b4;
    (++option)->saved = D_800E9C0A.b9;
    (++option)->saved = D_800E9C0A.bA;
    (++option)->saved = D_800E9C0A.bB;
    (++option)->saved = D_800E9C0A.bC;
    (++option)->saved = D_800E9C0A.b5;
    (++option)->saved = D_800E9C0A.b8;
    (++option)->saved = D_800E9C0A.bD;
    (++option)->saved = D_800E9C0A.bE;
    option[1].saved = D_800E9C0A.b7;
    D_800EA8CC(D_800E9C0A.b7 == 0);
}

static void func_0007cb38(void) {
    s32 index;
    LoaderOption *option = D_801A76B8;
    for (index = 0; index < 13; index++) {
        option[index].saved = option[index].value;
    }
    D_800E9C0A.h2 = ((2 - D_801A76B8[0].saved) * 256) + 0x100;
    D_800E9C0A.h0 = ((4 - D_801A76B8[1].saved) * 128) + 0x100;
    D_800E9C0A.b6 = D_801A76B8[2].saved;
    D_800E9C0A.b4 = D_801A76B8[3].saved;
    D_800E9C0A.b9 = D_801A76B8[4].saved;
    D_800E9C0A.bA = D_801A76B8[5].saved;
    D_800E9C0A.bB = D_801A76B8[6].saved;
    D_800E9C0A.bC = D_801A76B8[7].saved;
    D_800E9C0A.b5 = D_801A76B8[8].saved;
    D_800E9C0A.b8 = D_801A76B8[9].saved;
    D_800E9C0A.bD = D_801A76B8[10].saved;
    D_800E9C0A.bE = D_801A76B8[11].saved;
    D_800E9C0A.b7 = D_801A76B8[12].saved;
    D_800EA8CC(D_801A76B8[12].saved == 0);
}

static s16 func_0007cc68(void)
{
    float nearest = 9999.0f;
    s16 selected = -1;
    s32 index;

    for (index = 0; index < 40; index++) {
        if (D_801A7510[index].x && (u8)func_0007d994((u8)(index + 1))) {
            s32 originX = D_80197AF8->x - 32;
            s32 pointX = D_801A7510[index].x;
            float dx = pointX - originX - D_80197AF8->offsetX;
            s32 originY = D_80197AF8->y - 32;
            s32 pointY = D_801A7510[index].y;
            float dy = pointY - originY - D_80197AF8->offsetY;
            float distance = __builtin_sqrtf(dx * dx + dy * dy);

            if ((distance < 18.0f) & (distance < nearest)) {
                selected = index;
                nearest = distance;
            }
        }
    }
    return selected;
}

static void func_0007cdd4(void)
{
    s32 order, i, level, score;
    CharacterRecord56 *characters;
    s32 table = (D_80196A9A & 63) - 1;
    D_80197AF8->squadCount = 0;
    D_80197AF8->field31E = 5;
    D_80197AF8->field31A = D_80197AF8->field31C = 0;
    order = 0;
    characters = g_player_character_records;
    for (; order < 30; order++) {
        int selected = -1;
        u8 id;
        SquadRecord *squad;
        s32 variant, factor;
        for (i = 0; i < 30; i++) {
            if (g_army_squad_order[i] == order) { selected = i; break; }
        }
        if (selected < 0) continue;
        id = selected;
        if (id >= 30) continue;
        squad = &g_squad_records[id];
        if ((squad->flags & 0x81) != 1) continue;
        D_80197AF8->squads[D_80197AF8->squadCount].squad = id;
        {
            CharacterRecord *leader = (CharacterRecord *)((u32)(squad->members[0] * sizeof(*characters)) + (u32)characters);
            variant = D_80196AA6;
            if (variant == 4 && (u32)(leader->primary_class_id - 0x51) < 3 &&
                D_801A7AF4[table][0] && !event_flag_test(D_801A7AF4[table][0] - 0x1D8)) {
                variant = 5;
            }
        }
        level = 0;
        for (i = 0; i < 5; i++) {
            u8 member = squad->members[i];
            CharacterRecord *character;
            s32 memberLevel;
            if (!member) continue;
            if ((u32)(u8)member >= 100u) continue;
            character = (CharacterRecord *)((u32)(member * sizeof(*characters)) + (u32)characters);
            if (!character->hp) continue;
            memberLevel = character->level;
            if (level < memberLevel) level = memberLevel;
        }
        {
            s32 offset = variant * 4;
            offset += table * 24;
            factor = D_801A7AE2[offset];
        }
        if (level < 21) score = level * factor * 2;
        else if (level < 41) score = (level + 20) * factor;
        else score = (level - 20) * factor * 3;
        D_80197AF8->squads[D_80197AF8->squadCount].value = score;
        D_80197AF8->squadCount++;
    }
    D_80197AF8->lastSquad = D_80197AF8->squadCount ? D_80197AF8->squadCount - 1 : 0;
}

static void func_0007d064(s32 request)
{
    if (request == 0) {
        func_0003fb94(&D_800EB290, 0);
    } else {
        func_0003fb94(&D_800EB240, request);
    }
}

s32 func_0007d0a0(LoaderSelection *list)
{
    u32 previous = (u16)list->selection;
    u16 next;
    s32 action = 0;

    if (D_800E8100 & 0x1000) {
        action = 3;
    } else if (D_800E8100 & 0x8000) {
        action = 1;
    } else if (D_800E8100 & 0x4000) {
        func_0003fb94(&D_800EB240, 1);
        action = 2;
    } else if (D_800E8700 & 0x800) {
        next = previous ? previous - 1 : 0;
        goto update_selection;
    } else if (D_800E8700 & 0x400) {
        next = ((s16)previous < list->last) + previous;
update_selection:
        list->selection = next;
    }

    if (list->selection < list->first && list->selection >= 0) {
        list->first = list->selection;
    } else if (list->selection >= list->first + list->visible) {
        list->first++;
    }
    if (list->selection != (s16)previous) {
        func_0003fb94(&D_800EB240, 2);
    }
    return action;
}
