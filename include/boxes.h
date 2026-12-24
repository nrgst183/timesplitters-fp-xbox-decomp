#ifndef BOXES_H
#define BOXES_H
#include "types.h"
#include "rooms.h"
struct Capsule;
/* moving balls and turned boxes against polygons, src/b/geometry.c */

/* a ball and its way, with the box around both: sub_4A800 */
typedef struct MovingBall {
    int   still;                /* 0x00 */
    Vec3  from, way;            /* 0x04 */
    float radius;               /* 0x1C */
    Vec3  box[2];               /* 0x20 */
} MovingBall;
ASSERT_SIZE(MovingBall, 56);

/* a box that is turned: its sides, corners and axes worked out */
typedef struct TurnedBox {
    Vec3  centre;               /* 0x00 */
    Vec3  half;                 /* 0x0C */
    float unk18;
    Vec4  sides[6];             /* 0x1C the last three point along its axes */
    Vec3  corners[8];           /* 0x7C */
    Vec3  box[2];               /* 0xDC (guess) */
    Vec3  axes[3];              /* 0xF4 half as long as the box */
} TurnedBox;
ASSERT_SIZE(TurnedBox, 0x118);

void sub_4A800(MovingBall *ball, Vec3 *from, Vec3 *way, float radius);
int sub_48350(float *pos, void *vertices, PartFaces *faces, float *origin, int packed, Face *face);     /* these two: src/b/facepoint.c */
int sub_484D0(float *pos, Pane *pane);
int sub_4E2F0(TurnedBox *box, Vec4 *points, float *depths, Vec3 *normal, int max, int stride, Pane *pane);
/* src/b/capsule.c; the fifth is never read, its name a guess */
int sub_54730(struct Capsule *box, Vec4 *points, float *depths, Vec3 *normal, int twoSided, unsigned int max, int stride, void *vertices, PartFaces *faces, float *origin, int packed, Face *face);

float sub_494E0(Vec3 *a0, Vec3 *a1, Vec3 *b0, Vec3 *b1, Vec3 *closestA, Vec3 *closestB);/* the square of the distance between two lines */
#endif
