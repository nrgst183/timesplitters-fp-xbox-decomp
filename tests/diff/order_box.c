/* EXPECT: DIFFERENT sub_4BBD0
   seven sums of 0x4BBD0 without the brackets that give the original's order: the source as it was at first. Only the last bit of a number differs, on ordinary numbers */
#include <math.h>
#include "types.h"
#include "cpu.h"
#include "maths.h"
#include "rooms.h"
#include "draw.h"
#include "system.h"
#include "boxes.h"
static __inline void vecCopy(Vec3 *out, Vec3 *in)
{
    out->x = in->x;
    out->y = in->y;
    out->z = in->z;
}
static __forceinline float dot(Vec3 *a, Vec3 *b)
{
    return (a->x * b->x) + (a->y * b->y) + (a->z * b->z);
}
static __forceinline float absf(float f)
{
    int bits = *(int *)&f & 0x7FFFFFFF;
    return *(float *)&bits;
}
void sub_4BBD0(TurnedBox *out, Vec3 *pos, Vec3 *half, float *matrix)
{
    Vec3 reach;
    vecCopy(&out->centre, pos);
    vecCopy(&out->half, half);
    out->unk18 = (float)sqrt(dot(half, half));
    out->axes[0].x = half->x * matrix[0];
    out->axes[0].y = half->x * matrix[1];
    out->axes[0].z = half->x * matrix[2];
    out->axes[1].x = half->y * matrix[4];
    out->axes[1].y = half->y * matrix[5];
    out->axes[1].z = half->y * matrix[6];
    out->axes[2].x = half->z * matrix[8];
    out->axes[2].y = half->z * matrix[9];
    out->axes[2].z = half->z * matrix[10];
    out->corners[0].x = pos->x - out->axes[0].x + out->axes[1].x + out->axes[2].x;
    out->corners[0].y = pos->y - out->axes[0].y + out->axes[1].y + out->axes[2].y;
    out->corners[0].z = pos->z - out->axes[0].z + out->axes[1].z + out->axes[2].z;
    out->corners[1].x = pos->x + out->axes[0].x + out->axes[1].x + out->axes[2].x;
    out->corners[1].y = pos->y + out->axes[0].y + out->axes[1].y + out->axes[2].y;
    out->corners[1].z = pos->z + out->axes[0].z + out->axes[1].z + out->axes[2].z;
    out->corners[2].x = pos->x + out->axes[0].x - out->axes[1].x + out->axes[2].x;
    out->corners[2].y = pos->y + out->axes[0].y - out->axes[1].y + out->axes[2].y;
    out->corners[2].z = pos->z + out->axes[0].z - out->axes[1].z + out->axes[2].z;
    out->corners[3].x = pos->x - out->axes[0].x - out->axes[1].x + out->axes[2].x;
    out->corners[3].y = pos->y - out->axes[0].y - out->axes[1].y + out->axes[2].y;
    out->corners[3].z = pos->z - out->axes[0].z - out->axes[1].z + out->axes[2].z;
    out->corners[4].x = pos->x - out->axes[0].x + out->axes[1].x - out->axes[2].x;
    out->corners[4].y = pos->y - out->axes[0].y + out->axes[1].y - out->axes[2].y;
    out->corners[4].z = pos->z - out->axes[0].z + out->axes[1].z - out->axes[2].z;
    out->corners[5].x = pos->x + out->axes[0].x + out->axes[1].x - out->axes[2].x;
    out->corners[5].y = pos->y + out->axes[0].y + out->axes[1].y - out->axes[2].y;
    out->corners[5].z = pos->z + out->axes[0].z + out->axes[1].z - out->axes[2].z;
    out->corners[6].x = pos->x + out->axes[0].x - out->axes[1].x - out->axes[2].x;
    out->corners[6].y = pos->y + out->axes[0].y - out->axes[1].y - out->axes[2].y;
    out->corners[6].z = pos->z + out->axes[0].z - out->axes[1].z - out->axes[2].z;
    out->corners[7].x = pos->x - out->axes[0].x - out->axes[1].x - out->axes[2].x;
    out->corners[7].y = pos->y - out->axes[0].y - out->axes[1].y - out->axes[2].y;
    out->corners[7].z = pos->z - out->axes[0].z - out->axes[1].z - out->axes[2].z;
    out->sides[0].x = -matrix[0];
    out->sides[0].y = -matrix[1];
    out->sides[0].z = -matrix[2];
    out->sides[0].w = -(out->sides[0].x * out->corners[1].x + out->sides[0].y * out->corners[1].y + out->sides[0].z * out->corners[1].z);
    out->sides[1].x = -matrix[4];
    out->sides[1].y = -matrix[5];
    out->sides[1].z = -matrix[6];
    out->sides[1].w = -(out->sides[1].x * out->corners[1].x + out->sides[1].y * out->corners[1].y + out->sides[1].z * out->corners[1].z);
    out->sides[2].x = -matrix[8];
    out->sides[2].y = -matrix[9];
    out->sides[2].z = -matrix[10];
    out->sides[2].w = -(out->sides[2].x * out->corners[1].x + out->sides[2].y * out->corners[1].y + out->sides[2].z * out->corners[1].z);
    out->sides[3].x = matrix[0];
    out->sides[3].y = matrix[1];
    out->sides[3].z = matrix[2];
    out->sides[3].w = -(out->sides[3].x * out->corners[7].x + out->sides[3].y * out->corners[7].y + out->sides[3].z * out->corners[7].z);
    out->sides[4].x = matrix[4];
    out->sides[4].y = matrix[5];
    out->sides[4].z = matrix[6];
    out->sides[4].w = -(out->sides[4].x * out->corners[7].x + out->sides[4].y * out->corners[7].y + out->sides[4].z * out->corners[7].z);
    out->sides[5].x = matrix[8];
    out->sides[5].y = matrix[9];
    out->sides[5].z = matrix[10];
    out->sides[5].w = -(out->sides[5].x * out->corners[7].x + out->sides[5].y * out->corners[7].y + out->sides[5].z * out->corners[7].z);
    reach.x = absf(out->axes[0].x) + absf(out->axes[1].x) + absf(out->axes[2].x);
    reach.y = absf(out->axes[0].y) + absf(out->axes[1].y) + absf(out->axes[2].y);
    reach.z = absf(out->axes[0].z) + absf(out->axes[1].z) + absf(out->axes[2].z);
    out->box[0].x = pos->x - reach.x;
    out->box[0].y = pos->y - reach.y;
    out->box[0].z = pos->z - reach.z;
    out->box[1].x = pos->x + reach.x;
    out->box[1].y = pos->y + reach.y;
    out->box[1].z = pos->z + reach.z;
}
