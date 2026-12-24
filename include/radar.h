#ifndef RADAR_H
#define RADAR_H
#include "types.h"
/* the round map of each player: src/h/radar.c */

/* 104 bytes, one for each player */
typedef struct Radar {
    int   flags;                /* 0x00 1: round, 2: on a picture of its own */
    int   unk04;
    int   x, y;                 /* 0x08 */
    int   width, height;        /* 0x10 */
    int   x2, y2;               /* 0x18 copies of the four */
    int   width2, height2;
    int   x3, y3;               /* 0x28 */
    int   width3, height3;      /* 0x30 as asked for */
    float range;                /* 0x38 */
    int   unk3C;                /* 0x3C sub_349E20 */
    int   state;                /* 0x40 2: off */
    int   texture;              /* 0x44 -1 none */
    float flash;                /* 0x48 three disturbances of the picture that fade: how much is left (guess) */
    float flashSpeed;           /* 0x4C */
    float roll;                 /* 0x50 */
    float rollSpeed;            /* 0x54 */
    float strength;             /* 0x58 0.5 to 1 */
    float jolt;                 /* 0x5C */
    float joltSpeed;            /* 0x60 */
    int   unk64;
} Radar;
ASSERT_SIZE(Radar, 104);

extern Radar unk_778800[4];
void sub_18A730(Radar *map, float scale);   /* the flyers on it, src/f/flyer.c */
#endif
