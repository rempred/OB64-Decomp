#ifndef OB64_GAME_COLD_BOOT_LOADER_79730_H
#define OB64_GAME_COLD_BOOT_LOADER_79730_H

#include "common/types.h"
#include "game/sprite_sequence.h"

typedef struct {
    s8 pair, reverse, step;
    u8 visible;
    u8 active;
} Loader79730Path;

typedef struct {
    u8 squad;
    u8 pad01[3];
    s32 value;
} Loader79730SquadValue;

typedef struct {
    void *buffer00;
    u8 *buffer04;
    void *buffer08;
    void *buffer0C;
    void *buffer10;
    void *buffer14;
    void *buffer18;
    void *buffer1C;
    void *buffer20;
    void *buffer24;
    void *buffer28;
    void *buffer2C;
    void *palette;
    void *buffer34;
    void *buffer38;
    void *buffer3C;
    s32 x, y;
    u8 pad48[0xA];
    s16 offsetX, offsetY;
    u8 pad56[6];
    s16 referenceX, referenceY;
    u8 pad60[0xA8];
    u32 frame;
    u8 pad10C[0xBA];
    s16 radiusScale;
    u8 pad1C8[4];
    u8 count, pad1CD;
    u16 selection;
    u8 choices[7];
    u8 pad1D7;
    s16 field1D8;
    s16 pathIndex;
    u8 direction;
    u8 nodes[40];
    u8 pad205[0x103];
    s16 saveRowIndex;
    u8 pad30A[8];
    Loader79730Path path;
    u8 pad317;
    u16 squadCount;
    s16 field31A, field31C, field31E, lastSquad;
    u8 pad322[2];
    Loader79730SquadValue squads[30];
    s16 cursor;
    u16 first, visibleRows, totalRows;
    u8 pad41C[4];
    struct LoaderSaveRowTag *saveRows[2];
    u8 alpha;
    s8 alphaStep;
    u8 pad42A[2];
    SpriteSequence frames[2];
} Loader79730State;

typedef struct {
    s16 x, y;
    void *text;
} Loader79730Node;

typedef struct {
    u16 width, height;
    s16 s, t;
} Loader79730Tile;

extern Loader79730Node D_801A7510[];
extern Loader79730Tile D_801A6FB8[];
extern Loader79730State *D_80197AF8;
extern u8 *D_80193A8C;

void func_0007e4f0(void *palette, void *image, u16 width, u16 height, u16 index);
void func_0007e7ac(s32 x, s32 y, u16 index);
void func_000810dc(s32 x, s32 y, s32 number, s32 digits);
void func_00085450(s32 x, s32 y, s32 c);
void func_0007dce8(u16 *dst, const u16 *src);
s8 func_0007dc08(u8 first, u8 second);

void func_0008265c(s32 x, s32 y, s32 number, s32 digits);
void func_0007dc00(u32 highBit);
void func_00079730(void);

#endif
