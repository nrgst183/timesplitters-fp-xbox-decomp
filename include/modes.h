#ifndef MODES_H
#define MODES_H
/* Game modes and challenges: the 21 modes at off_510788 and the challenges at dword_513D58 share one record. */
#include "level.h"
#include "profile.h"

typedef struct ModeGoal {       /* 20 bytes, win or lose condition of a mode */
    short flags;                /* 0x00 1, 0x20, 0x80, 0x100, 0x200 */
    unsigned short unk02;       /* 0x02 movzx at 0x22D864 */
    int   type;                 /* 0x04 0 and 1 count seconds */
    int   param;                /* 0x08 */
    int   compare;              /* 0x0C see goalCompare */
    int   amount;               /* 0x10 */
} ModeGoal;
ASSERT_SIZE(ModeGoal, 20);

/* where a player starts and with what, one for each controller: sub_CEF30 */
typedef struct ModeStart { int node; int item; short ammo[2]; } ModeStart;

typedef struct ModeItem { int id; float unk04; int unk08[2]; } ModeItem;         /* 0x04 factor of the health, sub_B9A90 */

/* returned by gameModeGetDef; 188 bytes: behind the one at 0x512C70 a list of ModeItems begins at once. Was Challenge (g/unlocks.c) and GameModeDef (l/botSetup.c). */
typedef struct ModeDef {
    short nameId;               /* 0x00 text */
    short unk02;
    int   kind;                 /* 0x04 */
    int   stage;                /* 0x08 */
    int   difficulty;           /* 0x0C */
    int   gameFlags;            /* 0x10 GameSetup.flags */
    int   unk14;                /* 0x14 */
    int   flags;                /* 0x18 */
    ModeGoal *goals;            /* 0x1C */
    int   numGoals;             /* 0x20 */
    int   botSet;               /* 0x24 -1 = own set below */
    IdSet bots;                 /* 0x28 */
    ModeItem *items;            /* 0x6C ends with id -1 */
    ModeStart starts[2];        /* 0x70 */
    int   picture;              /* 0x88 texture beside the line of the challenge, -1 = none: sub_2C9150 */
    int   unk8C;
    int   seconds;              /* 0x90 */
    int   unk94, unk98, unk9C;  /* 0x94 GameSetup.unk68, unk64, unk74 */
    char  padA0[4];
    float best;                 /* 0xA4 best result of the player in this challenge, -1 or FLT_MAX at first: sub_19FF60 */
    Cond  cond;                 /* 0xA8 */
} ModeDef;
ASSERT_OFFSET(ModeDef, goals, 0x1C);
ASSERT_OFFSET(ModeDef, bots, 0x28);
ASSERT_OFFSET(ModeDef, items, 0x6C);
ASSERT_OFFSET(ModeDef, picture, 0x88);
ASSERT_OFFSET(ModeDef, cond, 0xA8);

/* group of challenges, 56 bytes: 7 at 0x5107E0 and more at 0x513B60 */
typedef struct ChallengeSet {
    int   type;                 /* 0x00 */
    int   count;                /* 0x04 */
    int   ids[5];               /* 0x08 for gameModeGetDef */
    int   nameId;               /* 0x1C text */
    int   unk20;
    Cond  cond;                 /* 0x24 */
} ChallengeSet;
ASSERT_SIZE(ChallengeSet, 56);

ModeDef *gameModeGetDef(int id);
ChallengeSet *sub_22E070(int set);

ModeDef *gameModeGetCurrentDef(void);

ModeGoal *sub_230530(int mode);
#endif
