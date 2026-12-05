#ifndef OB64_GAME_STAGE_MAP_DIALOG_CALLS_H
#define OB64_GAME_STAGE_MAP_DIALOG_CALLS_H

/* This entry returns the slot from the allocation call at ROM 0xEC8A0. */
int func_000ec838(int channel, int message, int x, int y, int width,
                  int height, int value, int option, int flags);
int func_8019FAD8(int channel, int message, int x, int y, int width,
                  int height, int value, int option, int flags);
int func_000ec9ec(unsigned char channel);
int func_8019FC8C(unsigned char channel);
int D_8019FC8C(unsigned char channel);

#endif
