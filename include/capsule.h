#ifndef CAPSULE_H
#define CAPSULE_H
#include "types.h"
/* balls against boxes, and capsules, src/b/capsule.c */

/* a capsule in the world, with the box around it, see sub_524F0 */
typedef struct Capsule {
    Vec3  a;                    /* 0x00 */
    float radius;               /* 0x0C */
    Vec3  b;                    /* 0x10 */
    Vec3  min, max;             /* 0x1C */
} Capsule;

/* a capsule round a part of a model, from one matrix to another (guess): RoomMesh.box2 */
typedef struct PartCapsule {
    Vec3  a, b;
    float radius;               /* 0x18 */
    unsigned short partA, partB;        /* 0x1C */
} PartCapsule;

int sub_4FE00(Vec3 *pos, float radius, Vec3 *at, Vec3 *half, float *matrix, Vec3 *point, Vec3 *normal, float *depth);
int sub_52550(Vec3 *pos, float radius, Vec3 *at, Vec3 *size, float *matrix, Vec3 *point, Vec3 *normal, float *depth);
int sub_52740(Vec3 *a, Vec3 *sizeA, float *matrixA, Vec3 *b, Vec3 *sizeB, float *matrixB, Vec3 *point, Vec3 *normal, float *depth);
void sub_54500(Capsule *out, Vec3 *at, Vec3 *size, float *matrix);
#endif
