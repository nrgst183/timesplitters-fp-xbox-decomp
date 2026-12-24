#ifndef HEAT_H
#define HEAT_H
#include "types.h"

typedef struct HeatPoint {  /* 84 bytes, rows of 11 at 0x7AD2A0: a corner of the cells of 0x739DC8 */
    int   fixed;            /* 00 1: stays where it is */
    int   unk04;
    int   x, y;             /* 08 */
    int   drawnX, drawnY;   /* 10 moved by the heat, sub_F9700 */
    int   unk18;
    int   unk1C[3];
    float unk28;
    int   unk2C;
    float heat;             /* 30 */
    float unk34[4];         /* 34 for each type of puff */
    int   unk44[4];
} HeatPoint;
ASSERT_SIZE(HeatPoint, 84);
extern HeatPoint unk_7AD2A0[9][11];
#endif
