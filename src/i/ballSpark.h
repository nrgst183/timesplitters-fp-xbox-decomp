#ifndef BALLSPARK_H
#define BALLSPARK_H
#include "types.h"

/* a spark that jumps from the ball of sub_2007D0 to a wall and creeps over the face it hit */
typedef struct BallSpark {
    float yaw, pitch;           /* 0x00 where on the ball it starts, radians */
    float time;                 /* 0x08 seconds left */
    Vec3  normal;               /* 0x0C of the face */
    float pos[3];               /* 0x18 */
    Vec3  velocity;             /* 0x24 */
    float length;               /* 0x30 */
    int   numCorners;           /* 0x34 of the face */
    int   u, v;                 /* 0x38 the two axes the face is tested in */
    float corner[10][3];        /* 0x40 */
} BallSpark;
ASSERT_SIZE(BallSpark, 184);
extern BallSpark *dword_75C040;     /* 50 of them, 20 in split screen */
#endif
