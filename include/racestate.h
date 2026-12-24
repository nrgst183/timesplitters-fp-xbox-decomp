#ifndef RACESTATE_H
#define RACESTATE_H
/* the game with ball and pins, src/i/gamemode.c; src/k/chrscript2B.c rolls the ball */
#include "actors.h"

typedef struct RaceState {      /* the use of the fields is not known */
    int   unk00, unk04, unk08, unk0C, unk10, unk14;
    Vec3  dir;                  /* 0x18 the ball goes this way */
    float angle;                /* 0x24 degrees, -20 to 20 */
    int   laps;                 /* 0x28 */
    int   unk2C, unk30;
    Prop *balls[3];             /* 0x34 the first is the one to roll next, sub_22B450 */
    int   numPins;              /* 0x40 */
    Prop *props44[6];           /* 0x44 the pins */
    Prop *marker;               /* 0x5C */
    Vec3  ballPos;              /* 0x60 */
    int   unk6C, unk70;
    CameraDef camera;           /* 0x74 */
} RaceState;
extern RaceState *dword_75CC98;
#endif
