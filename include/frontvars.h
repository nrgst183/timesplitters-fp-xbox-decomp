#ifndef FRONTVARS_H
#define FRONTVARS_H
/* The variables that the menus keep, one record of 324 bytes at 0x78AD20: 0x2D2520 clears it with one memset. game.h and several files of src/l
   still declare its members one by one, dword_78AD20 to dword_78AE60; new code takes them from here. */
#include "game.h"

typedef struct FrontVars {
    int   back;                 /* 0x00 kind of game to go back to */
    int   changed;              /* 0x04 settings changed, bit 16 */
    int   unk08;
    int   kind;                 /* 0x0C kind of game being set up */
    int   idle;                 /* 0x10 ticks left until the title comes back (guess): 45 seconds at first */
    int   profile;              /* 0x14 player slot being edited */
    int   challengeSet;         /* 0x18 for sub_22E070 */
    int   unk1C;                /* 0x1C line of a menu, src/l/profileScreens.c */
    int   challenge;            /* 0x20 for gameModeGetDef */
    int   unk24;                /* 0x24 line of a menu */
    int   mission;              /* 0x28 index into word_4D1AC0 */
    int   unk2C;
    int   missionStep;          /* 0x30 0 the scene in front of it, 1 play, 2 the scene behind it, 3 all done */
    int   difficulty;           /* 0x34 */
    GameSetup setup;            /* 0x38 the game being set up */
    float unkD8;                /* 0xD8 */
    float titleTime;            /* 0xDC seconds */
    int   titleState;           /* 0xE0 0 running, 1 timed out, 2 finished */
    float waveTime;             /* 0xE4 of the light over the pictures (guess) */
    int   unkE8[22];            /* 0xE8 floats at 0x108 and 0x110 */
    int   unk140;
} FrontVars;
ASSERT_SIZE(FrontVars, 324);
ASSERT_OFFSET(FrontVars, setup, 0x38);
ASSERT_OFFSET(FrontVars, titleState, 0xE0);
extern FrontVars frontVars;
#endif
