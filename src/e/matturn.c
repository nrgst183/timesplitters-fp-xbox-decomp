/* Rotations: matrices and angles from directions, and turning about a point. */
#include <math.h>
#include "vec.h"
#include "cpu.h"
#include "maths.h"
#include "curves.h"
#include "worldcalls.h"

extern __declspec(align(16)) float dword_4E7900[16];

static __forceinline float dot3(Vec3 *a, Vec3 *b)
{
    return (a->x * b->x) + (a->z * b->z) + (a->y * b->y);
}

static __forceinline void normalise3(Vec3 *v)
{
    float square = (v->x * v->x) + (v->y * v->y) + (v->z * v->z);
    if (square > 0.0000001f) {
        float inv = divSqrt(1.0f, square);
        v->x = v->x * inv;
        v->y = v->y * inv;
        v->z = v->z * inv;
    }
}

/* which sides of the rectangle with these corners the point lies beyond (x and z): one bit for each side */
int sub_151190(float x, float z, float ax, float az, float bx, float bz, float cx, float cz, float dx, float dz)
{
    int sides = ((ax - dx) * (z - dz) - (x - dx) * (az - dz)) > 0.0f ? 1 : 0;
    sides |= (((dx - cx) * (z - cz) - (x - cx) * (dz - cz)) > 0.0f ? 1 : 0) << 1;
    sides |= (((cx - bx) * (z - bz) - (x - bx) * (cz - bz)) > 0.0f ? 1 : 0) << 2;
    return sides | (((bx - ax) * (z - az) - (x - ax) * (bz - az)) > 0.0f ? 1 : 0) << 3;
}

/* two directions at right angles to an axis and to each other; the axis is given the length 1 unless it has it */
void sub_1512B0(Vec4 *a, Vec4 *b, Vec4 *axis, int hasLength1)
{
    float inv;
    if (!hasLength1)
        normalise3((Vec3 *)axis);
    if (absf(axis->x) >= absf(axis->y)) {
        inv = divSqrt(1.0f, (axis->x * axis->x) + (axis->z * axis->z));
        a->x = 0.0f - (axis->z * inv);
        a->y = 0.0f;
        a->z = axis->x * inv;
    } else {
        inv = divSqrt(1.0f, (axis->y * axis->y) + (axis->z * axis->z));
        a->x = 0.0f;
        a->y = axis->z * inv;
        a->z = 0.0f - axis->y * inv;
    }
    b->x = axis->y * a->z - a->y * axis->z;
    b->y = a->x * axis->z - (axis->x * a->z);
    b->z = a->y * axis->x - axis->y * a->x;
}

/* looks along a direction from a place */
void matLookAlong(float *m, float eyeX, float eyeY, float eyeZ, float dirX, float dirY, float dirZ, float upX, float upY, float upZ)
{
    Vec3 side;
    float length = (dirX * dirX) + (dirY * dirY) + (dirZ * dirZ);
    if (length > 0.0f)
        length = -1.0f / (float)sqrt(length);
    dirX *= length;
    dirY *= length;
    dirZ *= length;
    side.x = upY * dirZ - upZ * dirY;
    side.y = upZ * dirX - upX * dirZ;
    side.z = upX * dirY - upY * dirX;
    length = (side.x * side.x) + (side.y * side.y) + (side.z * side.z);
    if (length > 0.0f)
        length = 1.0f / (float)sqrt(length);
    side.x *= length;
    side.y *= length;
    side.z *= length;
    upX = dirY * side.z - dirZ * side.y;
    upY = dirZ * side.x - dirX * side.z;
    upZ = dirX * side.y - dirY * side.x;
    length = (upX * upX) + (upY * upY) + (upZ * upZ);
    if (length > 0.0f)
        length = 1.0f / (float)sqrt(length);
    upX *= length;
    upY *= length;
    upZ *= length;
    m[0] = side.x;
    m[1] = upX;
    m[2] = dirX;
    m[3] = 0.0f;
    m[4] = side.y;
    m[5] = upY;
    m[6] = dirY;
    m[7] = 0.0f;
    m[8] = side.z;
    m[9] = upZ;
    m[10] = dirZ;
    m[11] = 0.0f;
    m[12] = 0.0f - ((side.x * eyeX) + (side.y * eyeY) + (side.z * eyeZ));
    m[13] = 0.0f - ((upX * eyeX) + (upY * eyeY) + (upZ * eyeZ));
    m[14] = 0.0f - ((dirX * eyeX) + (dirY * eyeY) + (dirZ * eyeZ));
    m[15] = 1.0f;
}

#define MINF(a, b) ((a) > (b) ? (b) : (a))
#define MAXF(a, b) ((a) > (b) ? (a) : (b))

static __forceinline float clampF(float x, float lo, float hi)
{
    return MAXF(lo, MINF(x, hi));
}

/* the three angles of a rotation; each of the places may be 0 */
void sub_1528A0(float *m, float *pitch, float *yaw, float *roll)
{
    float x, y, z, c;
    x = (float)asin(-clampF(m[9], -1.0f, 1.0f));
    c = (float)cos(x);
    if (absf(c) > 0.01f) {
        float inv = 1.0f / c;
        y = (float)atan2(inv * m[8], inv * m[10]);
        z = (float)atan2(inv * m[1], inv * m[5]);
    } else {
        z = 0.0f;
        y = -(float)atan2(-m[4], m[0]);
    }
    if (pitch)
        *pitch = x;
    if (yaw)
        *yaw = y;
    if (roll)
        *roll = z;
}

/* v without its part along a unit vector */
static __forceinline void removeAlong(Vec3 *v, Vec3 *unit)
{
    Vec3 part;
    part.x = dot3(unit, v) * unit->x;
    part.y = dot3(unit, v) * unit->y;
    part.z = dot3(unit, v) * unit->z;
    v->x -= part.x;
    v->y -= part.y;
    v->z -= part.z;
}

static __forceinline void cross3(Vec3 *out, Vec3 *a, Vec3 *b)
{
    out->x = a->y * b->z - b->y * a->z;
    out->y = b->x * a->z - a->x * b->z;
    out->z = a->x * b->y - a->y * b->x;
}

/* the same as matFromAxes */
static __forceinline void setAxes(float *m, Vec3 *x, Vec3 *y, Vec3 *z)
{
    m[0] = x->x;
    m[1] = x->y;
    m[2] = x->z;
    m[3] = 0.0f;
    m[4] = y->x;
    m[5] = y->y;
    m[6] = y->z;
    m[7] = 0.0f;
    m[8] = z->x;
    m[9] = z->y;
    m[10] = z->z;
    m[11] = 0.0f;
    m[12] = 0.0f;
    m[13] = 0.0f;
    m[14] = 0.0f;
    m[15] = 1.0f;
}

/* a rotation whose y axis is the given direction */
void sub_152B50(void *matrix, Vec3 *up)
{
    float *m = matrix;
    Vec3 side;
    Vec3 v = { 1.0f, 0.0f, 0.0f };
    if (absf(dot3(up, &v)) > 0.999f) {
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = 1.0f;
    }
    removeAlong(&v, up);
    normalise3(&v);
    cross3(&side, up, &v);
    setAxes(m, &side, up, &v);
}

/* a rotation with this x axis whose z axis is as near to `up` as it can be; `up` is changed when both are the same line */
void sub_152CF0(void *matrix, Vec3 *side, Vec3 *up)
{
    float *m = matrix;
    float along = dot3(side, up);
    Vec3 v, third;
    if (absf(along) > 0.9999f) {
        up->x = up->y = 0.0f;
        if (along > 0.0f)
            up->z = -1.0f;
        else
            up->z = 1.0f;
    }
    v.x = up->x;
    v.y = up->y;
    v.z = up->z;
    removeAlong(&v, side);
    normalise3(&v);
    cross3(&third, &v, side);
    setAxes(m, side, &third, &v);
}

static __forceinline float signOf(float x)
{
    int bits = (*(int *)&x & 0xBF800000) | 0x3F800000;
    return *(float *)&bits;
}

/* turn a rotation so that its y axis becomes `up`; its z axis stays as near as it can */
void sub_152EC0(float *m, Vec3 *up)
{
    float along = (m[8] * up->x) + (m[9] * up->y) + (m[10] * up->z);
    Vec3 v, side;
    if (absf(along) > 0.9999f) {
        v.x = m[0] * signOf(along);
        v.y = m[1] * signOf(along);
        v.z = m[2] * signOf(along);
    } else {
        v.x = m[8];
        v.y = m[9];
        v.z = m[10];
    }
    removeAlong(&v, up);
    normalise3(&v);
    cross3(&side, up, &v);
    setAxes(m, &side, up, &v);
}

static __inline float length3(float x, float y, float z)
{
    return (float)sqrt(x * x + (y * y + z * z));
}

/* the angles of a direction in degrees; each of the places may be 0 */
void sub_153CD0(Vec3 *dir, float *pitch, float *yaw)
{
    if (yaw) {
        if (absf(dir->x) < 0.001f) {
            if (dir->z < 0.0f)
                *yaw = 180.0f;
            else
                *yaw = 0.0f;
        } else
            *yaw = (float)atan2(dir->x, dir->z) * 57.2957764f;
    }
    if (pitch) {
        float length = (length3(dir->x, dir->y, dir->z));
        if (absf(length) < 0.00000011920929f)
            *pitch = 0.0f;
        else
            *pitch = (float)asin(dir->y / length) * 57.2957764f;
    }
}

/* turn a direction by `away` radians out of its line, towards the side given by `angle` */
void sub_153DA0(Vec3 *dir, float angle, float away)
{
    Vec3 d, side, other;
    float q[4];
    other.x = d.x = dir->x;
    other.y = d.y = dir->y;
    other.z = d.z = dir->z;
    side.x = absf(d.x);
    side.y = absf(d.y);
    side.z = absf(d.z);
    if (side.y > side.x) {
        if (side.z > side.x)
            other.x += 1.0f;
        else
            other.z += 1.0f;
    } else {
        if (side.z > side.y)
            other.y += 1.0f;
        else
            other.z += 1.0f;
    }
    side.x = other.z * d.y - d.z * other.y;
    side.y = d.z * other.x - other.z * d.x;
    side.z = other.y * d.x - d.y * other.x;
    {
        float square = (side.y * side.y) + (side.z * side.z) + side.x * side.x;
        if (square > 0.0000001f) {
            float inv = divSqrt(1.0f, square);
            side.x = side.x * inv;
            side.y = side.y * inv;
            side.z = side.z * inv;
        }
    }
    quatFromAxisAngle(q, &d.x, angle);
    quatRotateVec(q, &side.x, &side.x);
    quatFromAxisAngle(q, &side.x, away);
    quatRotateVec(q, &d.x, &d.x);
    dir->x = d.x;
    dir->y = d.y;
    dir->z = d.z;
}

/* keep an angle between two limits; without limits, or with a full circle between them, from -180 to 180 */
float sub_153F90(float x, float lo, float hi)
{
    if (!(absf(hi - lo) >= 360.0f || hi == lo))
        return MAXF(lo, MINF(x, hi));
    return x - (float)floor((x - -180.0f) * (1.0f / 360.0f)) * 360.0f;
}
