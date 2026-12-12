#include "common/types.h"
#include "game/army_records.h"
#include "game/cutscene_panel_timestamp.h"
#include "game/story_event.h"

typedef s32 (*EventReadFn)(s32, s32);

typedef void (*EventWriteFn)(s32, s32, s32);

typedef void (*EventIndexedWriteFn)(u16, s16, u16);

struct EventInstruction {
    s8 opcode;
    s8 operand;
};

/* The interpreter's eight opcode words follow the saved cursors in this frame. */
struct EventFrame {
    u16 savedCursor[32];
    u16 words[8];
    struct EventInstruction instruction;
};

union EndMarker {
    struct {
        unsigned int padding : 16;
        unsigned int value : 16;
    } bits;
    u32 whole;
};

#define D_801939D1 (*(u8 *)0x801939D1)
#define FIELD(base, type, offset) (*(type)((u8 *)(base) + (offset)))
/* The world-map selector occupies the byte at 0x80196A9A. */
#define WORLD_MAP_SELECTOR (*(u8 *)0x80196A9A)

extern s32 D_8018F2F4;
extern s32 D_80190F10;
extern u8 D_0275DD2C[];
extern u8 D_8018FAE0;
extern u8 D_8018FBDC;
extern u16 D_8018F1A0;
extern s32 D_80197B14;
extern u8 D_801936AA;
extern u8 D_80196AE9;
extern u8 D_80197B20[];
extern u32 g_player_goth;
extern TimeStamp D_80197810[];
extern volatile u8 D_80197B03;
extern volatile s32 D_80197B0C;
extern s32 D_80197B10;
extern void *volatile D_80197B18;
extern void *volatile D_80197B1C;
extern u16 D_80197B04;
extern u8 D_801936A8;

void func_0005c090(s32 flag, s32 value);
s32 D_8016B738(s32 a);
s32 D_8016B6FC(s32 a);
void character_delete_record(u8 a, u8 b);
void func_00048af0(u8 a, u8 b);
void D_8009DA50(u32 rom_address, u8 *destination, u32 bytes);
void *func_000016C4(void *p);
extern void func_00023780(void *, u32);
extern s32 rand(void);
void *memmove_0002cc00(void *destination, const void *source, unsigned int count);
extern void func_8016FE78(s32, s32);
extern u8 func_0004890C(u8);
extern void func_00048928(s32 mode, s32 kind, s32 value, u8 extra);
extern void character_promote_matching_class(u8, u8, u8);
extern void func_000490ec(void);
extern void func_000491e0(s16);
extern s32 func_000492a0(s32);
extern void func_000493d4(u16 *, u16 *, u8);
extern void func_0028a7b0(s32 unused, s32 index, u8 set);
extern void func_0028a84c(u8, u8);
extern void func_0028a8b8(u8);
extern s32 func_00048024(void);
extern void func_00048294(void);
extern void *resource_free(void *resource);
extern s32 func_0004813C(s32 request);

s32 func_00046694(s32 mask);

void func_000464d0(s32 flag, s32 unused, s32 value)
{
    func_0005c090(flag, value);
}

u16 func_000464ec(s32 a)
{
    return D_8016B738((u16)a);
}

unsigned char func_0004650c(int arg0)
{
    return (*(unsigned char *)((signed char *)(((arg0 * 4) + 0x80190000)) + (0x3AC3)));
}

unsigned short func_00046520(int arg0)
{
    return (*(unsigned short *)((signed char *)(((arg0 * 4) + 0x80190000)) + (0x3AC0)));
}

unsigned char func_00046534(int arg0)
{
    return (*(unsigned char *)((signed char *)(((arg0 * 4) + 0x80190000)) + (0x3AC2)));
}

u16 func_00046548(s32 a)
{
    return D_8016B6FC((u16)a);
}

unsigned char func_00046568(int arg0)
{
    return (*(unsigned char *)((signed char *)(((arg0 * 4) + 0x80190000)) + (0x6B03)));
}

unsigned short func_0004657c(int arg0)
{
    return (*(unsigned short *)((signed char *)(((arg0 * 4) + 0x80190000)) + (0x6B00)));
}

unsigned char func_00046590(int arg0)
{
    return (*(unsigned char *)((signed char *)(((arg0 * 4) + 0x80190000)) + (0x6B02)));
}

unsigned char func_000465a4(int arg0)
{
    return (*(unsigned char *)((signed char *)(((arg0 * 0x38) + 0x80190000)) + (0x3BDA)));
}

void func_000465c0(int mask, int unused, int value)
{
    func_00046694(mask);
}

void func_000465dc(int arg0, int unused_arg1, signed char arg2)
{
    (*(signed char *)((signed char *)(((arg0 * 4) + 0x80190000)) + (0x3AC3))) = arg2;
}

void func_000465f0(int arg0, int unused_arg1, signed short arg2)
{
    (*(signed short *)((signed char *)(((arg0 * 4) + 0x80190000)) + (0x3AC0))) = arg2;
}

void func_00046604(int arg0, int unused_arg1, signed char arg2)
{
    (*(signed char *)((signed char *)(((arg0 * 4) + 0x80190000)) + (0x3AC2))) = arg2;
}

void func_00046618(int arg0, int unused_arg1, signed char arg2)
{
    (*(signed char *)((signed char *)(((arg0 * 4) + 0x80190000)) + (0x6B03))) = arg2;
}

void func_0004662c(int arg0, int unused_arg1, signed short arg2)
{
    (*(signed short *)((signed char *)(((arg0 * 4) + 0x80190000)) + (0x6B00))) = arg2;
}

void func_00046640(int arg0, int unused_arg1, signed char arg2)
{
    (*(signed char *)((signed char *)(((arg0 * 4) + 0x80190000)) + (0x6B02))) = arg2;
}

void func_00046654(s32 a, s32 unused, s32 b)
{
    character_delete_record(b, a);
}

void func_00046674(s32 a, s32 unused, s32 b)
{
    func_00048af0(a, b);
}

s32 func_00046694(s32 mask)
{
    if (!D_8018F2F4) {
        D_8009DA50((u32)D_0275DD2C, (u8 *)&D_80190F10, 4);
        D_8018F2F4 = 1;
    }
    return (u8)mask & D_80190F10;
}

void func_000466f4(void)
{
    void *volatile *p = &D_80197B18;
    func_000016C4(*p);
    func_000016C4(D_80197B1C);
    *p = ((void *)0);
    D_80197B1C = ((void *)0);
}

u16 func_00046738(s32 operand)
{
    u16 request = 0xFFFE;

    switch ((u8)operand) {
    case 1:
        request = 0x8002;
        break;
    case 2:
        request = 0x8003;
        break;
    case 3:
        request = 0x8005;
        break;
    case 4:
        D_801939D1 = 1;
        request = 0x8007;
        break;
    case 11:
        request = 2;
        break;
    case 12:
        request = 3;
        break;
    case 13:
        request = 5;
        break;
    case 14:
        D_801939D1 = 1;
        request = 7;
        break;
    case 18:
        request = 0x13;
        break;
    case 19:
        request = 0x11;
        break;
    case 20:
        D_801939D1 = 2;
        request = 0x8007;
        break;
    case 21:
        D_801939D1 = 0;
        request = 0x8007;
        break;
    case 22:
        D_8018FAE0 = 1;
        request = 0x8016;
        break;
    case 23:
        D_8018FAE0 = 0;
        D_8018FBDC = 0;
        request = 0x8016;
        break;
    case 24:
        request = 0x8016;
        D_8018FAE0 = 0;
        D_8018FBDC = 1;
        break;
    case 25:
        request = 0x8016;
        D_8018FAE0 = 0;
        D_8018FBDC = 2;
        break;
    case 26:
        request = 0xFFFD;
        break;
    case 27:
        D_8018FAE0 = 3;
        request = 0x8016;
        break;
    /* Keep the unused in-range operands on their own switch target. */
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 15:
    case 16:
    case 17:
        request = 0xFFFE;
        break;
    }
    return request;
}

s32 func_00046854(s32 program)
{
    struct EventFrame frame;
    u16 *savedCursor;
    volatile u16 *programCursor;
    volatile u8 *requestPending;
    u16 *sceneRequest;
    u32 emptyRecordId;
    EventReadFn readCallback;
    u16 requestCode;
    s16 sceneFlags;
    s32 readArgument;
    s32 readIndexOrSelector;
    s32 immediateWordIndex;
    s32 readSelectorKind;
    s32 writeSelectorKind;
    s32 arithmeticWordIndex;
    s32 arithmeticImmediate;
    s32 arithmeticSourceIndex;
    s32 writeWordIndex;
    s32 recordIndex;
    s32 sceneStatus;
    s32 requestOperand;
    s32 rangeIndex;
    s32 readWordIndex;
    u16 stackDepth;
    u16 *quotientDestination;
    u16 *remainderDestination;
    u16 *immediateRemainderDestination;
    u16 *andDestination;
    u16 *orDestination;
    u16 *addDestination;
    u16 *subtractDestination;
    u16 *multiplyDestination;
    u16 *wordForHighByte;
    u16 *immediateAndDestination;
    u16 *immediateOrDestination;
    u16 *immediateAddDestination;
    u16 *immediateSubtractDestination;
    u16 *immediateMultiplyDestination;
    u16 *immediateQuotientDestination;
    u16 *readObjectWord;
    u16 *writeObjectWord;
    u32 immediateOperation;
    u32 readSelector;
    s16 callbackSelector;
    u32 arithmeticOperation;
    u8 *nextEventByte;
    TimeStamp *recordSlot;

    stackDepth = 0;
    savedCursor = frame.savedCursor;
    /* KMC allocates the cursor and depth before merging the advance paths.
     * Keep the explicit advances in the five handlers that use continue. */
    for (;;) {
        sceneRequest = &D_8018F1A0;
        programCursor = &D_80197B04;
        requestPending = (volatile u8 *)programCursor - 2;
        emptyRecordId = 0xFF;
        frame.instruction = ((struct EventInstruction *)program)[*(s16 *)0x80197B04];
        switch ((u8) ((volatile struct EventInstruction *)&frame.instruction)->opcode) {
        case 0x3:
            savedCursor[stackDepth++] = *programCursor;
            /* fallthrough */
        case 0x2:
            *programCursor = (s16) ((u16) *programCursor + (((u8 *)&frame.words[0])[1] + ((u8) frame.instruction.operand << 8)));
            *programCursor = (u16)(*programCursor + 1);
            continue;
        case 0x4:
            *(u16 *)0x80197B04 = savedCursor[--stackDepth];
            goto next_instruction;
        case 0x5:
            savedCursor[stackDepth++] = FIELD(&savedCursor[(u8)frame.instruction.operand & 7], u16 *, 0x40);
            goto next_instruction;
        case 0x6: {
            u8 operand = (u8)frame.instruction.operand;
            FIELD((u8 *)(((operand & 7) * 2) + (u32)savedCursor), u16 *, 0x40) = savedCursor[--stackDepth];
            goto next_instruction;
        }
        case 0x10: {
            u16 scene = frame.words[0];
            sceneRequest[1] = 0x8002;
            *requestPending = 1;
            sceneRequest[0] = scene;
            sceneFlags = FIELD(((FIELD(requestPending, u8 *, -2) * 2) + 0x80190000), s16 *, -0xD08);
            FIELD(requestPending, s32 *, 0x12) = (s32) sceneFlags;
            if (sceneFlags == 0x10) {
                sceneRequest[0] = scene | 0x4000;
                sceneStatus = func_000492a0(scene);
                if (sceneStatus == 2) {
                    goto check_scene_flags;
                }
                if (sceneStatus != 7) {
                    FIELD(requestPending, s32 *, 0x12) |= 0x800;
                }
    check_scene_flags:
                if ((u8) frame.instruction.operand & 0x80) {
                    s32 *flags = &D_80197B14;
                    *flags |= 0x400;
                }
            }
            {
                s32 *flags = &D_80197B14;
                *flags |= ((s32 *)0x8018F304)[(u8)frame.instruction.operand & 3];
            }
            if ((u8) frame.instruction.operand & 0x40) {
                sceneRequest[0] = (u16) (sceneRequest[0] & 0xBFFF);
            }
            return 1;
        }
        case 0x11:
            requestOperand = ((u8 *)&frame.words[0])[1] + ((u8) frame.instruction.operand << 8);
            if (requestOperand == 1) {
                *(u8 *)0x80197B01 = emptyRecordId;
            case 0x2F:
                return 0;
            }
            sceneRequest[0] = 0U;
            sceneRequest[1] = func_00046738(requestOperand & 0xFF);
            *(s32 *)0x80197B14 = 0;
            return 1;
        case 0x12: {
            u16 range = frame.words[0];
            rangeIndex = range & 0xFF;
            goto test_range;
    process_range:
            func_8016FE78(rangeIndex, 0);
            range = frame.words[0];
            rangeIndex++;
    test_range:
            if (rangeIndex < (s32)(range >> 8)) {
                goto process_range;
            }
            *(u8 *)0x801936A8 = (u8)frame.instruction.operand;
            return 2;
        }
        case 0x13:
            requestCode = func_00046738((u8) frame.instruction.operand);
            *(u16 *)0x8018F1A2 = requestCode;
            if (requestCode & 0xFFFF) {
                *requestPending = 1;
                FIELD(requestPending, s32 *, 0x12) = 0;
                return 1;
            }
            goto next_instruction;
        case 0x15: {
            s16 index = 0;
            u8 id = (u8)frame.instruction.operand;
            u8 found;
            s32 value;

    scan_records:
            found = FIELD(((s16)index * 6 + 0x80190000), u8 *, 0x7810);
            if (found == id) {
                goto after_scan;
            }
            index++;
            if (index < 121) {
                goto scan_records;
            }
    after_scan:
            if (index < 121) {
                goto next_instruction;
            }

            index = 0;
            value = frame.words[2] + frame.words[1] * 40 + frame.words[0] * 600;
            do {
                recordIndex = index;
                recordSlot = &D_80197810[recordIndex];
                if (recordSlot->unk00[0] == emptyRecordId) {
                    goto insert_record;
                }
                if (value < recordSlot->lo + recordSlot->mid * 40 + recordSlot->hi * 600) {
                    goto shift_records;
                }
                index++;
            } while (index < 121);
            goto next_instruction;
        }
        case 0x16: {
            u8 operand = (u8)frame.instruction.operand;
            u32 argument = operand & 0xFF;
            if (argument == 5) {
                func_00048928(0, 0, ((u8)func_0004890C(0) * 4) + 0x1AE, 1);
            } else if (argument == 6) {
                func_00048928(0, 0, ((u8)func_0004890C(1) * 4) + 0x1AF, 1);
            } else if (argument == 7) {
                func_00048928(0, 0, ((u8)func_0004890C(2) * 4) + 0x1B0, 1);
            } else if (argument == 8) {
                func_00048928(0, 0, ((u8)func_0004890C(3) * 4) + 0x1B1, 1);
            } else {
                func_00048928(argument >> 7, operand & 0x3F, frame.words[0], (argument >> 6) & 1);
            }
            goto next_instruction;
        }
        case 0x17:
            func_000491e0((s16) (((u8 *)&frame.words[0])[1] + ((u8) frame.instruction.operand << 8)));
            *programCursor = (u16)(*programCursor + 1);
            continue;
        case 0x18:
            *(u8 *)0x801939D7 = (u8) frame.instruction.operand;
            goto next_instruction;
        case 0x19:
            *(u8 *)0x80196AEA = (u8) frame.instruction.operand;
            *(u8 *)0x80196AEB = (u8) frame.words[0];
            goto next_instruction;
        case 0x1A:
            *(u16 *)0x80196A9C = frame.words[0];
            *(s16 *)0x80196A9E = (s16) (u8) frame.instruction.operand;
            goto next_instruction;
        case 0x1B:
            *(s32 *)0x80193A8C = (s32)D_80197B20;
            nextEventByte = D_80197B20 + frame.words[7];
            frame.words[7] += 1;
            *nextEventByte = (u8) frame.instruction.operand;
            goto next_instruction;
        case 0x1C:
        case 0x1D:
            func_0028a7b0(((u8 *)&frame.words[0])[1], (s16) (((u8 *)&frame.words[1])[1] + ((u8) frame.instruction.operand << 8)), (u8) frame.instruction.opcode == 0x1C);
            goto next_instruction;
        case 0x1E:
            func_0028a84c(((u8 *)&frame.words[0])[1], (u8) frame.instruction.operand);
            *programCursor = (u16)(*programCursor + 1);
            continue;
        case 0x1F:
            func_0028a8b8((u8) frame.instruction.operand);
            *programCursor = (u16)(*programCursor + 1);
            continue;
        case 0x20:
            func_000490ec();
            *programCursor = (u16)(*programCursor + 1);
            continue;
        case 0x21:
            if ((D_80196AE9 = (u8)frame.instruction.operand) == 0) {
                func_00023780(g_legion_records, 0x6E);
            }
            goto next_instruction;
        case 0x22:
            character_promote_matching_class((u8) frame.instruction.operand, frame.words[0] & 0xFF, frame.words[0] >> 8);
            goto next_instruction;
        case 0x28:
            func_000493d4(&frame.words[6], &frame.words[7], ((u8 *)&frame.words[5])[1]);
            goto next_instruction;
        case 0x29: {
            u8 *target = &D_801936AA;
            u32 masked = *(u8 *)0x80196A9A & 0x3F;
            u8 value = masked;
            if (*(u8 *)0x80196AEA == masked) {
                value = *(u8 *)0x80196AEB;
                *target = value;
            } else {
                *target = value;
            }
            goto next_instruction;
        }
        case 0x2D:
            if (*(u32 *)0x80196A6C < frame.words[0]) {
                goto apply_relative_offset;
            }
            goto next_instruction;
        case 0x2E: {
            u32 *value = &g_player_goth;
            s16 decrement = ((u8)frame.instruction.operand << 8) + ((u8 *)&frame.words[0])[1];
            *value -= decrement;
            goto next_instruction;
        }
        case 0x60:
        case 0x61:
        case 0x62:
        case 0x63:
        case 0x64:
        case 0x65:
        case 0x66:
        case 0x67: {
            u16 *words;
            u8 opcode = ((volatile struct EventInstruction *)&frame.instruction)->opcode;
            u8 operand = (u8)frame.instruction.operand;
            readWordIndex = opcode & 7;
            readSelector = operand & 0xFF;
            if (readSelector >= 0xE5U) {
                switch (readSelector) {
                case 0xE4:
                    FIELD((u8 *)((readWordIndex * 2) + (u32)savedCursor), u16 *, 0x40) = (u16) *(u8 *)0x80197B62;
                    goto next_instruction;
                case 0xE5:
                    FIELD((u8 *)((readWordIndex * 2) + (u32)savedCursor), u16 *, 0x40) = (u16) *(u8 *)0x8022A999;
                    goto next_instruction;
                case 0xE6:
                    FIELD((u8 *)((readWordIndex * 2) + (u32)savedCursor), u16 *, 0x40) = *(u16 *)0x80197B60;
                    goto next_instruction;
                case 0xE7:
                    FIELD((u8 *)((readWordIndex * 2) + (u32)savedCursor), u16 *, 0x40) = (u16) *(u8 *)0x8018F481;
                    goto next_instruction;
                case 0xE8:
                    FIELD((u8 *)((readWordIndex * 2) + (u32)savedCursor), u16 *, 0x40) = (u16) *(u8 *)0x801936A8;
                    goto next_instruction;
                case 0xE9:
                    FIELD((u8 *)((readWordIndex * 2) + (u32)savedCursor), u16 *, 0x40) = (u16) *(u8 *)0x801936A7;
                    goto next_instruction;
                case 0xEA:
                    FIELD(&savedCursor[readWordIndex], u16 *, 0x40) = rand();
                    goto next_instruction;
                case 0xEB:
                    FIELD((u8 *)((readWordIndex * 2) + (u32)savedCursor), u16 *, 0x40) = (u16) *(u8 *)0x8023DF10;
                    goto next_instruction;
                case 0xEC:
                    FIELD((u8 *)((readWordIndex * 2) + (u32)savedCursor), u16 *, 0x40) = *(u16 *)0x801936B0;
                    goto next_instruction;
                case 0xED:
                    FIELD((u8 *)((readWordIndex * 2) + (u32)savedCursor), u16 *, 0x40) = (u16) *(u8 *)0x801936AE;
                    goto next_instruction;
                case 0xEE:
                    FIELD((u8 *)((readWordIndex * 2) + (u32)savedCursor), u16 *, 0x40) = *(u16 *)0x80193678;
                    goto next_instruction;
                case 0xEF:
                    FIELD((u8 *)((readWordIndex * 2) + (u32)savedCursor), u16 *, 0x40) = (u16) *(u8 *)0x8019367A;
                    goto next_instruction;
                case 0xF0:
                    FIELD((u8 *)((readWordIndex * 2) + (u32)savedCursor), u16 *, 0x40) = (u16) *(u8 *)0x8019367B;
                    goto next_instruction;
                case 0xF1:
                    FIELD((u8 *)((readWordIndex * 2) + (u32)savedCursor), u16 *, 0x40) = *(u16 *)0x80196A72;
                    goto next_instruction;
                case 0xF2:
                    FIELD((u8 *)((readWordIndex * 2) + (u32)savedCursor), u16 *, 0x40) = (u16) *(u8 *)0x80196A74;
                    goto next_instruction;
                case 0xF3:
                    FIELD((u8 *)((readWordIndex * 2) + (u32)savedCursor), u16 *, 0x40) = (u16) *(u8 *)0x80196A75;
                    goto next_instruction;
                case 0xF4:
                    FIELD((u8 *)((readWordIndex * 2) + (u32)savedCursor), u16 *, 0x40) = *(u16 *)0x80196A30;
                    goto next_instruction;
                case 0xF5:
                    FIELD((u8 *)((readWordIndex * 2) + (u32)savedCursor), u16 *, 0x40) = (u16) *(u8 *)0x80196A32;
                    goto next_instruction;
                case 0xF6:
                    FIELD((u8 *)((readWordIndex * 2) + (u32)savedCursor), u16 *, 0x40) = (u16) *(u8 *)0x80196A33;
                    goto next_instruction;
                case 0xF8:
                    FIELD(&savedCursor[readWordIndex], s16 *, 0x40) = (s16) (*(u8 *)0x801976E8 + 1);
                    break;
                case 0xF9:
                    FIELD((u8 *)((readWordIndex * 2) + (u32)savedCursor), u16 *, 0x40) = (u16) *(u8 *)0x80196A9A;
                    goto next_instruction;
                case 0xFA:
                    FIELD((u8 *)((readWordIndex * 2) + (u32)savedCursor), u16 *, 0x40) = *(u16 *)0x80197B08;
                    goto next_instruction;
                case 0xFB:
                    FIELD((u8 *)((readWordIndex * 2) + (u32)savedCursor), u16 *, 0x40) = (u16) *(u8 *)0x801976D8;
                    goto next_instruction;
                case 0xFC:
                    FIELD((u8 *)((readWordIndex * 2) + (u32)savedCursor), u16 *, 0x40) = (u16) *(u8 *)0x801976D9;
                    goto next_instruction;
                case 0xFD:
                    FIELD((u8 *)((readWordIndex * 2) + (u32)savedCursor), u16 *, 0x40) = (u16) *(u8 *)0x801976E8;
                    goto next_instruction;
                case 0xFE:
                    FIELD((u8 *)((readWordIndex * 2) + (u32)savedCursor), u16 *, 0x40) = (u16) *(u8 *)0x801976DC;
                    goto next_instruction;
                case 0xFF:
                    FIELD((u8 *)((readWordIndex * 2) + (u32)savedCursor), u16 *, 0x40) = (u16) *(u8 *)0x801936A9;
                    goto next_instruction;
                default:
                    break;
                }
                goto next_instruction;
            }
            words = frame.words;
            readObjectWord = &words[operand & 7];
            readSelectorKind = operand & 0xF8;
            switch (readSelectorKind) {
            case 0:
                FIELD((u8 *)((readWordIndex * 2) + (u32)savedCursor), u16 *, 0x40) = (u16) FIELD(readObjectWord, u8 *, 1);
                goto next_instruction;
            case 8:
                readArgument = frame.words[7];
                readIndexOrSelector = (s16) FIELD(readObjectWord, u16 *, 0);
                readCallback = *(EventReadFn *)0x8018F1B4;
                goto invoke_read_callback;
            default:
                readArgument = (s16) FIELD(readObjectWord, u16 *, 0);
                readCallback = FIELD(((((u8) frame.instruction.operand >> 3) * 4) + 0x80190000), EventReadFn *, -0xE50);
                readIndexOrSelector = 0;
                goto invoke_read_callback;
            }
            goto next_instruction;
        }
        case 0x68:
        case 0x69:
        case 0x6A:
        case 0x6B:
        case 0x6C:
        case 0x6D:
        case 0x6E:
        case 0x6F: {
            u16 result = (u8) frame.instruction.operand;
            FIELD(&savedCursor[(u8)frame.instruction.opcode & 7], u16 *, 0x40) = result;
            goto next_instruction;
        }
        case 0x70:
        case 0x71:
        case 0x72:
        case 0x73:
        case 0x74:
        case 0x75:
        case 0x76:
        case 0x77: {
            u32 selector;
            u16 *words;
            u8 opcode = ((volatile struct EventInstruction *)&frame.instruction)->opcode;
            selector = (u8)((volatile struct EventInstruction *)&frame.instruction)->operand;
            writeWordIndex = opcode & 7;
            /* Keep both byte conversions so KMC places the base setup in the
             * taken delay slot and still reloads the packed operand below. */
            if ((u8)selector >= 0xE4U) {
                switch ((u8)selector) {
                case 0xE4:
                    *(u8 *)0x80197B62 = (u8) FIELD(&savedCursor[writeWordIndex], u16 *, 0x40);
                    goto next_instruction;
                case 0xE5:
                    *(u8 *)0x8022A999 = (u8) FIELD(&savedCursor[writeWordIndex], u16 *, 0x40);
                    goto next_instruction;
                case 0xE6:
                    *(u16 *)0x80197B60 = (u16) FIELD(&savedCursor[writeWordIndex], u16 *, 0x40);
                    goto next_instruction;
                case 0xE7:
                    *(u8 *)0x8018F481 = (u8) FIELD(&savedCursor[writeWordIndex], u16 *, 0x40);
                    goto next_instruction;
                case 0xE8:
                    *(u8 *)0x801936A8 = (u8) FIELD(&savedCursor[writeWordIndex], u16 *, 0x40);
                    goto next_instruction;
                case 0xE9:
                    *(u8 *)0x801936A7 = (u8) FIELD(&savedCursor[writeWordIndex], u16 *, 0x40);
                    goto next_instruction;
                case 0xEB:
                    *(u8 *)0x8023DF10 = (u8) FIELD(&savedCursor[writeWordIndex], u16 *, 0x40);
                    goto next_instruction;
                case 0xEC:
                    *(u16 *)0x801936B0 = (u16) FIELD(&savedCursor[writeWordIndex], u16 *, 0x40);
                    goto next_instruction;
                case 0xED:
                    *(u8 *)0x801936AE = (u8) FIELD(&savedCursor[writeWordIndex], u16 *, 0x40);
                    goto next_instruction;
                case 0xEE:
                    *(u16 *)0x80193678 = (u16) FIELD(&savedCursor[writeWordIndex], u16 *, 0x40);
                    goto next_instruction;
                case 0xEF:
                    *(u8 *)0x8019367A = (u8) FIELD(&savedCursor[writeWordIndex], u16 *, 0x40);
                    goto next_instruction;
                case 0xF0:
                    *(u8 *)0x8019367B = (u8) FIELD(&savedCursor[writeWordIndex], u16 *, 0x40);
                    goto next_instruction;
                case 0xF9:
                    *(u8 *)0x80196A9A = (u8) FIELD(&savedCursor[writeWordIndex], u16 *, 0x40);
                    goto next_instruction;
                case 0xFA:
                    *(u16 *)0x80197B08 = (u16) FIELD(&savedCursor[writeWordIndex], u16 *, 0x40);
                    goto next_instruction;
                case 0xFB:
                    *(u8 *)0x801976D8 = (u8) FIELD(&savedCursor[writeWordIndex], u16 *, 0x40);
                    goto next_instruction;
                case 0xFD:
                    *(u8 *)0x801976E8 = (u8) FIELD(&savedCursor[writeWordIndex], u16 *, 0x40);
                    goto next_instruction;
                case 0xFE:
                    *(u8 *)0x801976DC = (u8) FIELD(&savedCursor[writeWordIndex], u16 *, 0x40);
                    goto next_instruction;
                case 0xFF:
                    *(u8 *)0x801936A9 = (u8) FIELD(&savedCursor[writeWordIndex], u16 *, 0x40);
                    goto next_instruction;
                case 0xEA:
                case 0xF1:
                case 0xF2:
                case 0xF3:
                case 0xF4:
                case 0xF5:
                case 0xF6:
                case 0xF7:
                case 0xF8:
                case 0xFC:
                default:
    invalid_write_selector:
                    goto invalid_write_selector;
                }
            }
            words = frame.words;
            {
                u8 operand = frame.instruction.operand;
                writeObjectWord = &words[operand & 7];
                writeSelectorKind = operand & 0xF8;
            }
            switch (writeSelectorKind) {
            case 0:
    invalid_packed_write:
                goto invalid_packed_write;
            case 8:
                (*(EventIndexedWriteFn *)0x8018F224)(frame.words[7], (s16) *writeObjectWord, FIELD(&savedCursor[writeWordIndex], u16 *, 0x40));
                goto next_instruction;
            default: {
                s32 argument = *(s16 *)writeObjectWord;
                u32 selector = (u8)((volatile struct EventInstruction *)&frame.instruction)->operand;
                u32 value = FIELD(&savedCursor[writeWordIndex], u16 *, 0x40);
                EventWriteFn write = ((EventWriteFn *)0x8018F220)[selector >> 3];
                write(argument, 0, value);
                goto next_instruction;
            }
            }
            goto next_instruction;
        }
        case 0x78:
        case 0x79:
        case 0x7A:
        case 0x7B:
        case 0x7C:
        case 0x7D:
        case 0x7E:
        case 0x7F:
            readWordIndex = (u8) frame.instruction.opcode & 7;
            readIndexOrSelector = (u8)frame.instruction.operand;
            callbackSelector = readIndexOrSelector & 0xFF;
            if (callbackSelector >= 0xE5U) {
                if (callbackSelector == 0xFE) {
                    goto read_byte_6A2E;
                }
                if ((s32)callbackSelector >= 0xFF) {
                    goto read_ff;
                }
                if (callbackSelector == 0xFD) {
                    goto read_word_6A2C;
                }
                goto next_instruction;
    read_ff:
                if (callbackSelector == emptyRecordId) {
                    goto read_byte_6A2F;
                }
                goto next_instruction;
    read_word_6A2C:
                    FIELD((u8 *)((readWordIndex * 2) + (u32)savedCursor), u16 *, 0x40) = *(u16 *)0x80196A2C;
                    goto next_instruction;
    read_byte_6A2E:
                    FIELD((u8 *)((readWordIndex * 2) + (u32)savedCursor), u16 *, 0x40) = (u16) *(u8 *)0x80196A2E;
                    goto next_instruction;
    read_byte_6A2F:
                    FIELD((u8 *)((readWordIndex * 2) + (u32)savedCursor), u16 *, 0x40) = *(u8 *)0x80196A2F;
                    goto next_instruction;
            } else {
                readArgument = ((s16 *)frame.words)[readIndexOrSelector & 7];
                readCallback = FIELD(((((u32)readIndexOrSelector >> 3) * 4) + 0x80190000), EventReadFn *, -0xD70);
                readIndexOrSelector = 0;
    invoke_read_callback:
                FIELD(&savedCursor[readWordIndex], u16 *, 0x40) = readCallback(readArgument, readIndexOrSelector);
            }
            goto next_instruction;
        case 0x80:
        case 0x81:
        case 0x82:
        case 0x83:
        case 0x84:
        case 0x85:
        case 0x86:
        case 0x87: {
            u8 opcode = ((volatile struct EventInstruction *)&frame.instruction)->opcode;
            u32 selector = (u8)frame.instruction.operand;
            s32 index = (u32)opcode & 7;
            s32 argument;
            s32 value;
            EventWriteFn writer;
            if (selector < 0xE5U) {
                argument = ((s16 *)frame.words)[selector & 7];
                value = FIELD(&savedCursor[index], u16 *, 0x40);
                writer = ((EventWriteFn *)0x8018F2C0)[selector >> 3];
                writer(argument, 0, value);
                goto next_instruction;
            }
            goto next_instruction;
        }
        case 0x88:
        case 0x89:
        case 0x8A:
        case 0x8B:
        case 0x8C:
        case 0x8D:
        case 0x8E:
        case 0x8F:
            wordForHighByte = (u16 *)((((u8)frame.instruction.opcode & 7) * 2) + (u32)savedCursor);
            FIELD(wordForHighByte, s16 *, 0x40) = (s16) (FIELD(wordForHighByte, u8 *, 0x41) + ((u8) frame.instruction.operand << 8));
            goto next_instruction;
        case 0x90:
        case 0x91:
        case 0x92:
        case 0x93:
        case 0x94:
        case 0x95:
        case 0x96:
        case 0x97:
            arithmeticSourceIndex = (u8) frame.instruction.operand & 7;
            arithmeticWordIndex = (u8) frame.instruction.opcode & 7;
            arithmeticOperation = (u8) frame.instruction.operand >> 3;
            switch (arithmeticOperation) {
            case 0:
                andDestination = (u16 *)((arithmeticWordIndex * 2) + (u32)savedCursor);
                FIELD(andDestination, u16 *, 0x40) = (u16) (FIELD(andDestination, u16 *, 0x40) & FIELD((u16 *)((arithmeticSourceIndex * 2) + (u32)savedCursor), u16 *, 0x40));
                break;
            case 1:
                orDestination = (u16 *)((arithmeticWordIndex * 2) + (u32)savedCursor);
                FIELD(orDestination, u16 *, 0x40) = (u16) (FIELD(orDestination, u16 *, 0x40) | FIELD((u16 *)((arithmeticSourceIndex * 2) + (u32)savedCursor), u16 *, 0x40));
                break;
            case 2:
                addDestination = (u16 *)((arithmeticWordIndex * 2) + (u32)savedCursor);
                FIELD(addDestination, u16 *, 0x40) = (u16) (FIELD(addDestination, u16 *, 0x40) + FIELD((u16 *)((arithmeticSourceIndex * 2) + (u32)savedCursor), u16 *, 0x40));
                break;
            case 3:
                subtractDestination = (u16 *)((arithmeticWordIndex * 2) + (u32)savedCursor);
                FIELD(subtractDestination, u16 *, 0x40) = (u16) (FIELD(subtractDestination, u16 *, 0x40) - FIELD((u16 *)((arithmeticSourceIndex * 2) + (u32)savedCursor), u16 *, 0x40));
                break;
            case 4:
                multiplyDestination = (u16 *)((arithmeticWordIndex * 2) + (u32)savedCursor);
                FIELD(multiplyDestination, u16 *, 0x40) = (u16) (FIELD(multiplyDestination, u16 *, 0x40) * FIELD((u16 *)((arithmeticSourceIndex * 2) + (u32)savedCursor), u16 *, 0x40));
                break;
            case 5: {
                u32 dividend;
                u32 divisor;
                u16 *right;
                quotientDestination = (u16 *)((arithmeticWordIndex * 2) + (u32)savedCursor);
                right = (u16 *)((arithmeticSourceIndex * 2) + (u32)savedCursor);
                dividend = FIELD(quotientDestination, volatile u16 *, 0x40);
                divisor = FIELD(right, volatile u16 *, 0x40);
                dividend = dividend / divisor;
                FIELD(quotientDestination, u16 *, 0x40) = dividend;
                break;
            }
            case 6: {
                u32 dividend;
                u32 divisor;
                u16 *right;
                remainderDestination = (u16 *)((arithmeticWordIndex * 2) + (u32)savedCursor);
                right = (u16 *)((arithmeticSourceIndex * 2) + (u32)savedCursor);
                dividend = FIELD(remainderDestination, volatile u16 *, 0x40);
                divisor = FIELD(right, volatile u16 *, 0x40);
                divisor = dividend % divisor;
                FIELD(remainderDestination, u16 *, 0x40) = divisor;
                break;
            }
            }
            goto next_instruction;
        case 0x98:
        case 0x99:
        case 0x9A:
        case 0x9B:
        case 0x9C:
        case 0x9D:
        case 0x9E:
        case 0x9F:
            arithmeticImmediate = (u8) frame.instruction.operand & 0x1F;
            immediateWordIndex = (u8) frame.instruction.opcode & 7;
            immediateOperation = (u8) frame.instruction.operand >> 5;
            switch (immediateOperation) {
            case 0:
                immediateAndDestination = (u16 *)((immediateWordIndex * 2) + (u32)savedCursor);
                FIELD(immediateAndDestination, u16 *, 0x40) = (u16) (FIELD(immediateAndDestination, u16 *, 0x40) & arithmeticImmediate);
                break;
            case 1:
                immediateOrDestination = (u16 *)((immediateWordIndex * 2) + (u32)savedCursor);
                FIELD(immediateOrDestination, u16 *, 0x40) = (u16) (FIELD(immediateOrDestination, u16 *, 0x40) | arithmeticImmediate);
                break;
            case 2:
                immediateAddDestination = (u16 *)((immediateWordIndex * 2) + (u32)savedCursor);
                FIELD(immediateAddDestination, u16 *, 0x40) = (u16) (FIELD(immediateAddDestination, u16 *, 0x40) + arithmeticImmediate);
                break;
            case 3:
                immediateSubtractDestination = (u16 *)((immediateWordIndex * 2) + (u32)savedCursor);
                FIELD(immediateSubtractDestination, u16 *, 0x40) = (u16) (FIELD(immediateSubtractDestination, u16 *, 0x40) - arithmeticImmediate);
                break;
            case 4:
                immediateMultiplyDestination = (u16 *)((immediateWordIndex * 2) + (u32)savedCursor);
                FIELD(immediateMultiplyDestination, u16 *, 0x40) = (u16) (FIELD(immediateMultiplyDestination, u16 *, 0x40) * arithmeticImmediate);
                break;
            case 5:
                immediateQuotientDestination = (u16 *)((immediateWordIndex * 2) + (u32)savedCursor);
                FIELD(immediateQuotientDestination, u16 *, 0x40) = (u16) ((s32) FIELD(immediateQuotientDestination, u16 *, 0x40) / arithmeticImmediate);
                break;
            case 6:
                immediateRemainderDestination = (u16 *)((immediateWordIndex * 2) + (u32)savedCursor);
                FIELD(immediateRemainderDestination, u16 *, 0x40) = (u16) ((s32) FIELD(immediateRemainderDestination, u16 *, 0x40) % arithmeticImmediate);
                break;
            }
            goto next_instruction;
        case 0xA1:
        case 0xA2:
        case 0xA3:
        case 0xA6:
        case 0xA7:
        case 0xAB:
            if (FIELD(((u8 *)(((u32) ((u8) frame.instruction.opcode & 0xC) >> 1) + (u32)savedCursor)), u16 *, 0x40) != FIELD(&savedCursor[(u8) frame.instruction.opcode & 3], u16 *, 0x40)) {

            } else {
                goto apply_relative_offset;
            }
            goto next_instruction;
        case 0xAC:
        case 0xAD:
        case 0xAE:
        case 0xAF:
            if (FIELD(&savedCursor[(u8) frame.instruction.opcode & 3], u16 *, 0x40) != 0) {

            } else {
                goto apply_relative_offset;
            }
            goto next_instruction;
        case 0xB1:
        case 0xB2:
        case 0xB3:
        case 0xB6:
        case 0xB7:
        case 0xBB:
            if (FIELD(((u8 *)(((u32) ((u8) frame.instruction.opcode & 0xC) >> 1) + (u32)savedCursor)), u16 *, 0x40) != FIELD(&savedCursor[(u8) frame.instruction.opcode & 3], u16 *, 0x40)) {
                goto apply_relative_offset;
            }
            goto next_instruction;
        case 0xBC:
        case 0xBD:
        case 0xBE:
        case 0xBF:
            if (FIELD(&savedCursor[(u8) frame.instruction.opcode & 3], u16 *, 0x40) != 0) {
                goto apply_relative_offset;
            }
            goto next_instruction;
        case 0xC1:
        case 0xC2:
        case 0xC3:
        case 0xC6:
        case 0xC7:
        case 0xCB: {
            u8 opcode = frame.instruction.opcode;
            u32 firstOffset = (opcode & 0xC) >> 1;
            const s16 *first = (const s16 *)(firstOffset + (u32)savedCursor);
            u32 secondOffset = (opcode & 3) * 2;
            const s16 *second = (const s16 *)(secondOffset + (u32)savedCursor);
            s32 left = first[32];
            s32 right = second[32];
            if (right < left) {
                goto apply_relative_offset;
            }
            goto next_instruction;
        }
        case 0xCC:
        case 0xCD:
        case 0xCE:
        case 0xCF:
            if (FIELD(&savedCursor[(u8) frame.instruction.opcode & 3], s16 *, 0x40) > 0) {
                goto apply_relative_offset;
            }
            goto next_instruction;
        case 0xD1:
        case 0xD2:
        case 0xD3:
        case 0xD6:
        case 0xD7:
        case 0xDB: {
            u8 opcode = frame.instruction.opcode;
            u32 firstOffset = (opcode & 0xC) >> 1;
            const s16 *first = (const s16 *)(firstOffset + (u32)savedCursor);
            u32 secondOffset = (opcode & 3) * 2;
            const s16 *second = (const s16 *)(secondOffset + (u32)savedCursor);
            s32 left = first[32];
            s32 right = second[32];
            if (left < right) {
                goto apply_relative_offset;
            }
            goto next_instruction;
        }
        case 0xDC:
        case 0xDD:
        case 0xDE:
        case 0xDF:
            if (FIELD(&savedCursor[(u8) frame.instruction.opcode & 3], s16 *, 0x40) >= 0) {

            } else {
                goto apply_relative_offset;
            }
            goto next_instruction;
        case 0xE1:
        case 0xE2:
        case 0xE3:
        case 0xE6:
        case 0xE7:
        case 0xEB: {
            u8 opcode = frame.instruction.opcode;
            u32 firstOffset = (opcode & 0xC) >> 1;
            const s16 *first = (const s16 *)(firstOffset + (u32)savedCursor);
            u32 secondOffset = (opcode & 3) * 2;
            const s16 *second = (const s16 *)(secondOffset + (u32)savedCursor);
            s32 left = first[32];
            s32 right = second[32];
            if (left >= right) {
                goto apply_relative_offset;
            }
            goto next_instruction;
        }
        case 0xEC:
        case 0xED:
        case 0xEE:
        case 0xEF:
            if (FIELD(&savedCursor[(u8) frame.instruction.opcode & 3], s16 *, 0x40) >= 0) {
                goto apply_relative_offset;
            }
            goto next_instruction;
        case 0xF1:
        case 0xF2:
        case 0xF3:
        case 0xF6:
        case 0xF7:
        case 0xFB: {
            u8 opcode = frame.instruction.opcode;
            u32 firstOffset = (opcode & 0xC) >> 1;
            const s16 *first = (const s16 *)(firstOffset + (u32)savedCursor);
            u32 secondOffset = (opcode & 3) * 2;
            const s16 *second = (const s16 *)(secondOffset + (u32)savedCursor);
            s32 left = first[32];
            s32 right = second[32];
            if (right >= left) {
                goto apply_relative_offset;
            }
            goto next_instruction;
        }
    shift_records:
            memmove_0002cc00((u8 *)recordSlot + 6, recordSlot, (0x78 - recordIndex) * 6);
    insert_record:
            recordSlot->unk00[0] = (u8)frame.instruction.operand;
            recordSlot->hi = frame.words[0];
            recordSlot->mid = (u8) frame.words[1];
            recordSlot->lo = (u8) frame.words[2];
            goto next_instruction;
        case 0xFC:
        case 0xFD:
        case 0xFE:
        case 0xFF:
            if (FIELD(&savedCursor[(u8) frame.instruction.opcode & 3], s16 *, 0x40) <= 0) {
                goto apply_relative_offset;
            }
            goto next_instruction;
        case 0x01:
    apply_relative_offset:
            *programCursor = (u16)(*programCursor + (s8)frame.instruction.operand);
        default:
            break;
        }
    next_instruction:
        *programCursor = (u16)(*programCursor + 1);
    }
}

s32 func_00047a94(void)
{
    s32 pending_flags;
    volatile s32 *active_flags;
    s32 script_base;
    union EndMarker end_marker;
    s8 *timer_ptr;
    s8 *step_index_ptr;
    s32 one;
    s32 two;
    s8 *state_index;
    s32 group_base;
    s32 step_result;
    s32 current_flags;
    u32 requested_flags;
    u8 next_step;
    s32 state_choice;
    volatile s32 *flags_temp;
    volatile u8 *phase_flag;
    s32 tail_one;
    s32 remaining_flags;
    void *helper_label_address;

    helper_label_address = &&helper_result_one;

loop_1:
    if (D_80197B03 == 0) {
        script_base = *(s32 *)0x80197B1C;
    } else {
        script_base = *(s32 *)0x80197B18;
    }

    flags_temp = &D_80197B0C;
    if (*flags_temp & 0x3F) {
        state_index = (s8 *)flags_temp - 0xC;
        step_index_ptr = (s8 *)flags_temp - 0xB;
        one = 1;
        two = 2;
        timer_ptr = (s8 *)flags_temp - 8;
        active_flags = flags_temp;

loop_6:
        group_base = script_base + *(u16 *)(script_base + (*(u8 *)state_index * 2));
        if (*(u16 *)(group_base + (*(u8 *)(state_index + 1) * 2)) != 0xFFFF) {
            end_marker.bits.padding = 0;
            end_marker.bits.value = 0xFFFF;

loop_8:
            step_result = func_00046854(
                script_base + *(u16 *)(group_base + (*(u8 *)step_index_ptr * 2)));
            if (step_result == one) {
                goto helper_result_one;
            }
            if (step_result == two) {
                goto loop_1;
            }
            goto scanner_continue;

helper_result_one:
            if (*(u8 *)0x801936A8 == 0) {
                goto helper_cleanup;
            }
            goto helper_deferred_return;

helper_cleanup:
            resource_free(D_80197B18);
            resource_free(D_80197B1C);
            D_80197B18 = 0;
            D_80197B1C = 0;
            *(s16 *)(step_index_ptr + 5) = 0;
            func_00048294();
            *(s32 *)(step_index_ptr + 0xB) = one;
            return func_00048024();

scanner_continue:
            *(s16 *)timer_ptr = 0;
            next_step = *(u8 *)(timer_ptr - 3) + 1;
            /* KMC barrier: boosts timer_ptr loop-depth weight so timer_ptr gets $s4 and step_index_ptr gets $s5 */
            do {
                *(u8 *)(timer_ptr - 3) = next_step;
            } while (0);
            if (*(u16 *)(group_base + ((next_step & 0xFF) * 2)) == end_marker.whole) {
                goto block_14;
            }
            goto loop_8;
        } else {
block_14:
            *active_flags &=
                ~*(s16 *)(0x8018F2F8 + (*(u8 *)((s8 *)active_flags - 0xC) * 2));
            current_flags = D_80197B0C;
            if (current_flags & 1) {
                *(s8 *)0x80197B00 = 0;
            } else if (current_flags & 2) {
                *((s8 *)active_flags - 0xC) = one;
            } else if (current_flags & 4) {
                *((s8 *)active_flags - 0xC) = two;
            } else if (current_flags & 8) {
                state_choice = 3;
                *((s8 *)active_flags - 0xC) = state_choice;
            } else if (current_flags & 0x10) {
                state_choice = 4;
                *((s8 *)active_flags - 0xC) = state_choice;
            } else if (current_flags & 0x20) {
                state_choice = 5;
                *((s8 *)active_flags - 0xC) = state_choice;
            }

no_active_state:
            remaining_flags = D_80197B0C;
            *(s8 *)0x80197B01 = 0;
            *(s16 *)0x80197B04 = 0;
            if (!(remaining_flags & 0x3F)) {
                goto block_25;
            }
            goto loop_6;
        }
    } else {
block_25:
        phase_flag = &D_80197B03;
        tail_one = 1;
        if (*phase_flag != 0) {
            goto block_36;
        }

        /* KMC barrier: preserves CSE register split between D_80197B10 copy and 6-way bit scan */
        do {
            pending_flags = D_80197B10;
        } while (0);
        *phase_flag = tail_one;
        D_80197B0C = pending_flags;
        requested_flags = D_80197B10;

        if (requested_flags & 1) {
            *(s8 *)0x80197B00 = 0;
        } else if (requested_flags & 2) {
            *(s8 *)0x80197B00 = tail_one;
        } else if (requested_flags & 4) {
            *(s8 *)0x80197B00 = 2;
        } else if (requested_flags & 8) {
            *(s8 *)0x80197B00 = 3;
        } else if (requested_flags & 0x10) {
            *(s8 *)0x80197B00 = 4;
        } else if (requested_flags & 0x20) {
            *(s8 *)0x80197B00 = 5;
        }

        *(s8 *)0x80197B01 = 0;
        *(s16 *)0x80197B04 = 0;
        goto loop_1;

block_36:
        if (!(D_80197B10 & 8)) {
            goto block_39;
        }
        *(u16 *)0x8018F1A0 = 0x8000;
        *(u16 *)0x8018F1A2 = func_00046738(0xFF);
        return D_80197B10 & 8;

helper_deferred_return:
        return *(s32 *)(step_index_ptr + 0x13);

block_39:
        if (*(u16 *)0x8018F1A0 == 0) {
            *(u16 *)0x8018F1A2 = func_00046738(0xFF);
        }
        return 0;
    }
}

s32 func_00047dd8(void)
{
    s32 request;
    s32 result;
    u8 *program;
    u8 *entry;
    s32 index;

    request = D_80197B0C;
    D_80197B04 = 0;
    if (request == 1) {
        index = WORLD_MAP_SELECTOR & 0x7F;
        program = (u8 *)D_80197B18;
        goto select_entry;
    } else if (request == 0x40) {
        index = WORLD_MAP_SELECTOR & 0x7F;
        program = (u8 *)D_80197B1C;
select_entry:
        entry = program + ((u16 *)program)[index];
        goto invoke_entry;
    } else if (request == 0x80) {
        index = WORLD_MAP_SELECTOR & 0x7F;
        program = (u8 *)D_80197B1C;
        result = func_00046854((s32)(program + ((u16 *)program)[index]));
        D_801936A8 = 0;
        return result;
    } else {
        return 0;
    }

invoke_entry:
    result = func_00046854((s32)entry);
    if (result == 0) {
        return 0;
    }
    resource_free((u8 *)D_80197B18);
    resource_free((u8 *)D_80197B1C);
    D_80197B18 = 0;
    D_80197B1C = 0;
    func_00048294();
    func_0004813C(1);
    return result;
}
