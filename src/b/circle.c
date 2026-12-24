/* 0x047030-0x0475B9: moving a circle on the ground against points, circles and walls. All return how much of the way is free, 0 to 1,
   and can give the direction in which the circle is pushed away. Then two boxes against each other */
#include <math.h>
#include "types.h"
#include "maths.h"

#define FAR_AWAY 3.4028235e38f

/* how far a circle at x, z gets in the direction dx, dz until it touches the point */
float sub_47030(float x, float z, float radius, float dx, float dz, float px, float pz, float *normal)
{
    float ex = px - x, ez = pz - z;
    float side = ez * dx - ex * dz;
    float half, way;

    if (side > radius || 0.0f - side > radius)
        return FAR_AWAY;
    half = (float)sqrt((radius - side) * (side + radius));
    way = ex * dx + ez * dz - half;
    if (way > -1e-5f) {
        if (way < 0.0f)
            way = 0.0f;
    } else if (way < 0.0f) {
        if (normal) {
            normal[0] = 0.0f - dx;
            normal[1] = 0.0f - dz;
        }
        if (way * way + side * side < radius * radius - 1e-5f)
            return 0.0f;
        return FAR_AWAY;
    }
    if (normal) {
        float nx = side * dz - half * dx;
        float nz = 0.0f - side * dx - half * dz;
        half = 1.0f / (float)sqrt(nz * nz + nx * nx);
        nx *= half;
        nz *= half;
        normal[0] = nx;
        normal[1] = nz;
    }
    return way;
}

/* against a wall from a to b */
float sub_471A0(float x, float z, float radius, float dx, float dz, float ax, float az, float bx, float bz, float *normal)
{
    float length = (float)sqrt(dx * dx + dz * dz);
    float n[2];                         /* across the wall, scaled further down */
    float inv, square, along, way;

    if (length == 0.0f)
        return 1.0f;
    inv = 1.0f / length;
    n[1] = bx - ax;
    n[0] = bz - az;
    square = n[0] * n[0] + n[1] * n[1];
    if (square > 0.0f) {
        if (n[0] * dx - n[1] * dz >= 0.0f)
            return 1.0f;
        if ((x - ax) * n[0] - (z - az) * n[1] < 0.0f)
            return 1.0f;
        along = (z - az) * n[0] + (x - ax) * n[1];
        if (along < 0.0f) {
            way = sub_47030(x, z, radius, inv * dx, inv * dz, ax, az, normal);
        } else if (along > square) {
            way = sub_47030(x, z, radius, inv * dx, inv * dz, bx, bz, normal);
        } else {
            float from, to, scale = 1.0f / (float)sqrt(square);
            n[0] = n[0] * scale;
            n[1] = -(n[1] * scale);
            if (normal) {
                normal[0] = n[0];
                normal[1] = n[1];
            }
            from = (z - az) * n[1] + (x - ax) * n[0];
            to = (x + dx - ax) * n[0] + (z + dz - az) * n[1];
            if (from == to)
                return 1.0f;
            if (to > from) {
                if (from >= radius || 0.0f - radius >= to)
                    return 1.0f;
                if (0.0f - radius >= from)
                    way = 0.0f - from - radius;
                else
                    return 0.0f;
            } else {
                if (to >= radius || 0.0f - radius >= from)
                    return 1.0f;
                if (!(from >= radius))
                    return 0.0f;
                way = from - radius;
            }
        }
    } else {
        way = sub_47030(x, z, radius, inv * dx, inv * dz, bx, bz, normal);
    }
    if (way >= length)
        return 1.0f;
    else if (way <= 0.0f)
        return 0.0f;
    else
        return way * inv;
}

/* against another circle */
float sub_47440(float x, float z, float radius, float dx, float dz, float px, float pz, float other, float *normal)
{
    float length = (float)sqrt(dx * dx + dz * dz);
    float inv = 1.0f / length;
    float way = sub_47030(x, z, radius + other, inv * dx, inv * dz, px, pz, normal);

    if (way >= length)
        return 1.0f;
    if (way <= 0.0f)
        return 0.0f;
    return way * inv;
}

/* does a line from a point meet a box? */
int sub_475C0(float *from, float *way, float *min, float *max)
{
    float x0, x1, y0, y1, z0, z1, dx, dy, dz, a, b, c, d, t, near, scale;

    if (way[0] < 0.0f) {
        x1 = from[0] - max[0];
        x0 = from[0] - min[0];
        dx = 0.0f - way[0];
    } else {
        dx = way[0];
        x1 = max[0] - from[0];
        x0 = min[0] - from[0];
    }
    if (x0 < 0.0f && x1 < 0.0f)
        return 0;
    if (way[1] < 0.0f) {
        y1 = from[1] - max[1];
        y0 = from[1] - min[1];
        dy = 0.0f - way[1];
    } else {
        dy = way[1];
        y1 = max[1] - from[1];
        y0 = min[1] - from[1];
    }
    if (y0 < 0.0f && y1 < 0.0f)
        return 0;
    if (x0 > x1) {
        t = x0;
        x0 = x1;
        x1 = t;
    }
    if (y0 > y1) {
        t = y0;
        y0 = y1;
        y1 = t;
    }
    a = dy * x0;
    c = dy * x1;
    b = y0 * dx;
    d = y1 * dx;
    if (a > b) {
        if (a > d)
            return 0;
        near = x0;
        scale = dx;
    } else {
        if (b > c)
            return 0;
        near = y0;
        scale = dy;
    }
    if (way[2] < 0.0f) {
        z1 = from[2] - max[2];
        z0 = from[2] - min[2];
        dz = 0.0f - way[2];
    } else {
        dz = way[2];
        z1 = max[2] - from[2];
        z0 = min[2] - from[2];
    }
    if (z0 < 0.0f && z1 < 0.0f)
        return 0;
    if (z0 > z1) {
        t = z0;
        z0 = z1;
        z1 = t;
    }
    if (z0 * scale > dz * near) {
        float edge, along;
        if (d > c) {
            edge = x1;
            along = dx;
        } else {
            edge = y1;
            along = dy;
        }
        if (along * z0 > edge * dz)
            return 0;
    } else {
        if (dz * near > z1 * scale)
            return 0;
    }
    return 1;
}

/* do two boxes touch? */
int sub_47560(float *aMin, float *aMax, float *bMin, float *bMax)
{
    if (aMin[0] > bMax[0] || bMin[0] > aMax[0] || aMin[1] > bMax[1] || bMin[1] > aMax[1] || aMin[2] > bMax[2] || bMin[2] > aMax[2])
        return 0;
    return 1;
}

#define SUB(o, a, b) ((o).x = (a).x - (b).x, (o).y = (a).y - (b).y, (o).z = (a).z - (b).z)

static __inline float vecDot(Vec3 *a, Vec3 *b)
{
    return (a->x * b->x) + (a->y * b->y) + (a->z * b->z);
}

/* where a line from a point meets a triangle, and the direction of the triangle; both can be left out */
int sub_477B0(Vec3 *from, Vec3 *way, Vec3 *a, Vec3 *b, Vec3 *c, Vec3 *hit, Vec3 *normal)
{
    Vec3 edge, inside, n, p, d, other;
    float along, t;

    SUB(edge, *b, *a);
    SUB(d, *c, *a);
    CROSS(&n, &edge, &d)
    along = vecDot(&n, way);
    if (along == 0.0f)
        return 0;
    t = (vecDot(a, &n) - vecDot(from, &n)) / along;
    if (t < 0.0f)
        return 0;
    p.x = from->x + way->x * t;
    p.y = from->y + way->y * t;
    p.z = from->z + way->z * t;
    SUB(edge, *b, *a);
    SUB(d, *b, p);
    CROSS(&inside, &edge, &d)
    SUB(edge, *c, *b);
    SUB(d, *c, p);
    CROSS(&other, &edge, &d)
    if (vecDot(&other, &inside) < 0.0f)
        return 0;
    SUB(edge, *a, *c);
    SUB(d, *a, p);
    CROSS(&other, &edge, &d)
    if (vecDot(&other, &inside) < 0.0f)
        return 0;
    if (hit) {
        hit->x = p.x;
        hit->y = p.y;
        hit->z = p.z;
    }
    if (normal) {
        normal->x = n.x;
        normal->y = n.y;
        normal->z = n.z;
    }
    return 1;
}
