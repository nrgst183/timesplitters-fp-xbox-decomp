/* 0x048590-0x0491F5: a line against a cylinder */
#include <math.h>
#include "types.h"
#include "cpu.h"
#include "maths.h"

void sub_1512B0(Vec4 *a, Vec4 *b, Vec4 *axis, int hasLength1);  /* two directions across an axis */

static __forceinline float absf(float f)
{
    int bits = *(int *)&f & 0x7FFFFFFF;
    return *(float *)&bits;
}

/* two vectors multiplied; a macro with these brackets, as in capsule.c */
#define DOT_XYZ(a, b) (((a).x * (b).x) + ((a).y * (b).y) + ((a).z * (b).z))

/* the direction from the axis of a cylinder to a point on its side; u and v lie across the axis */
static void sub_48590(Vec3 *normal, Vec3 *u, Vec3 *point, Vec3 *centre, Vec3 *v)
{
    Vec3 d;
    float a, b, square;

    d.x = point->x - centre->x;
    d.y = point->y - centre->y;
    d.z = point->z - centre->z;
    a = DOT_XYZ(*u, d);
    b = DOT_XYZ(*v, d);
    normal->x = u->x * a + v->x * b;
    normal->y = u->y * a + v->y * b;
    normal->z = u->z * a + v->z * b;
    square = DOT_XYZ(*normal, *normal);
    if (square > 0.0000001f) {
        float scale = divSqrt(1.0f, square);
        normal->x *= scale;
        normal->y *= scale;
        normal->z *= scale;
    }
}

/* one more point on the side, at t. A macro is a guess: the original has the step in each arm (48E53, 48F07, 48F58: the last test of the first arm jumps into the second one's; with one test for both
   the parameter dir comes in a register and 183 instructions differ) */
#define HIT_SIDE(t) { \
    times[n] = (t) * scale; \
    points[n].x = times[n] * dir->x + from->x; \
    points[n].y = times[n] * dir->y + from->y; \
    points[n].z = times[n] * dir->z + from->z; \
    sub_48590(&normals[n], &u, &points[n], centre, &v); \
    n++; \
}

/* where a line meets a cylinder: up to two points, their distances along dir and the directions of the surface there; returns how many.
   NONMATCHING: 12 instructions, none besides stack words and registers: inside, root and the pointer to a point lie in the word of length instead of that of radiusSquare, and `from` is read
   back last behind the first call (48ED0). Orders of all sums and products are the original's. c in two steps is seen by what it does: in one line it is carried into the product and the y
   of the points n takes dir first (48D71, 48E82, 48F84). Differential test: SAME with seeds 1, 77 and 5303 (98% executed); 400 valid records the same (all of the code) */
static int sub_486C0(Vec3 *from, Vec3 *dir, Vec3 *axis, Vec3 *centre, float radiusSquare, float length, float *times, Vec3 *points, Vec3 *normals)
{
    float scale = 0.0f, half = length * 0.5f;
    Vec3 w, v, u, way, d, at;
    float square, inverse, t0, t1, a, b, c, inside, root;
    int n;

    w.x = axis->x;
    w.y = axis->y;
    w.z = axis->z;
    sub_1512B0((Vec4 *)&u, (Vec4 *)&v, (Vec4 *)&w, 0);
    way.x = DOT_XYZ(*dir, u);
    way.y = DOT_XYZ(*dir, v);
    way.z = DOT_XYZ(*dir, w);
    square = DOT_XYZ(way, way);
    if (square > 0.000001f) {
        scale = 1.0f / (float)sqrt(square);
        way.x *= scale;
        way.y *= scale;
        way.z *= scale;
    }
    d.x = from->x - centre->x;
    d.y = from->y - centre->y;
    d.z = from->z - centre->z;
    at.x = DOT_XYZ(d, u);
    at.y = DOT_XYZ(d, v);
    at.z = DOT_XYZ(d, w);
    if (absf(way.z) >= 0.999999f) {
        /* along the axis: only the two ends */
        if (at.x * at.x + at.y * at.y <= radiusSquare) {
            times[0] = (half - at.z) * (scale / way.z);
            times[1] = (-half - at.z) * (scale / way.z);
            normals[0].x = w.x;
            normals[0].y = w.y;
            normals[0].z = w.z;
            normals[1].x = -w.x;
            normals[1].y = -w.y;
            normals[1].z = -w.z;
            points[0].x = times[0] * dir->x + from->x;
            points[0].y = times[0] * dir->y + from->y;
            points[0].z = times[0] * dir->z + from->z;
            points[1].x = times[1] * dir->x + from->x;
            points[1].y = times[1] * dir->y + from->y;
            points[1].z = times[1] * dir->z + from->z;
            return 2;
        }
        return 0;
    }
    if (absf(way.z) <= 0.000001f) {
        /* across the axis: only the side */
        if (absf(at.z) > half)
            return 0;
        a = way.x * way.x + way.y * way.y;
        b = at.x * way.x + at.y * way.y;
        c = at.x * at.x + at.y * at.y;
        c -= radiusSquare;
        inside = b * b - c * a;
        if (inside < 0.0f)
            return 0;
        if (inside > 0.0f) {
            root = (float)sqrt(inside);
            times[0] = (-b - root) * (scale / a);
            times[1] = (root - b) * (scale / a);
            points[0].x = times[0] * dir->x + from->x;
            points[0].y = times[0] * dir->y + from->y;
            points[0].z = times[0] * dir->z + from->z;
            points[1].x = times[1] * dir->x + from->x;
            points[1].y = times[1] * dir->y + from->y;
            points[1].z = times[1] * dir->z + from->z;
            sub_48590(&normals[0], &u, &points[0], centre, &v);
            sub_48590(&normals[1], &u, &points[1], centre, &v);
            return 2;
        }
        times[0] = -(b / a * scale);
        points[0].x = times[0] * dir->x + from->x;
        points[0].y = times[0] * dir->y + from->y;
        points[0].z = times[0] * dir->z + from->z;
        sub_48590(&normals[0], &u, &points[0], centre, &v);
        return 1;
    }
    n = 0;
    inverse = 1.0f / way.z;
    t0 = (half - at.z) * inverse;
    if ((t0 * way.x + at.x) * (t0 * way.x + at.x) + (t0 * way.y + at.y) * (t0 * way.y + at.y) <= radiusSquare) {
        normals[0].x = w.x;
        normals[0].y = w.y;
        normals[0].z = w.z;
        times[0] = t0 * scale;
        points[0].x = times[0] * dir->x + from->x;
        points[0].y = times[0] * dir->y + from->y;
        points[0].z = times[0] * dir->z + from->z;
        n = 1;
    }
    t1 = (-half - at.z) * inverse;
    if ((t1 * way.x + at.x) * (t1 * way.x + at.x) + (t1 * way.y + at.y) * (t1 * way.y + at.y) <= radiusSquare) {
        normals[n].x = -w.x;
        normals[n].y = -w.y;
        normals[n].z = -w.z;
        times[n] = t1 * scale;
        points[n].x = times[n] * dir->x + from->x;
        points[n].y = times[n] * dir->y + from->y;
        points[n].z = times[n] * dir->z + from->z;
        n++;
    }
    if (n == 2)
        return 2;
    a = way.x * way.x + way.y * way.y;
    b = at.x * way.x + at.y * way.y;
    c = at.x * at.x + at.y * at.y;
    c -= radiusSquare;
    inside = b * b - c * a;
    if (inside < 0.0f)
        return 0;
    if (inside > 0.0f) {
        float t;

        root = (float)sqrt(inside);
        inverse = 1.0f / a;     /* the word of 1 / way.z in the original (48E2D) */
        t = (-b - root) * inverse;
        if (t1 >= t0) {
            if (t >= t0 && t <= t1)
                HIT_SIDE(t)
        } else {
            if (t >= t1 && t <= t0)
                HIT_SIDE(t)
        }
        if (n == 2)
            return 2;
        t = (root - b) * inverse;
        if (t1 >= t0) {
            if (t >= t0 && t <= t1)
                HIT_SIDE(t)
        } else {
            if (t >= t1 && t <= t0)
                HIT_SIDE(t)
        }
    } else {
        float t = -(b / a);
        if (t1 >= t0) {
            if (t >= t0 && t <= t1)
                HIT_SIDE(t)
        } else {
            if (t >= t1 && t <= t0)
                HIT_SIDE(t)
        }
    }
    return n;
}

/* the first point ahead where a line meets the cylinder between a and b, and the direction of the surface there */
int sub_48FE0(Vec3 *from, Vec3 *dir, Vec3 *a, Vec3 *b, float radiusSquare, Vec3 *point, Vec3 *normal)
{
    float times[2] = { 1.0f, 1.0f };
    Vec3 points[2], normals[2];
    Vec3 centre, axis;
    float square, least;
    int count, i, nearest;

    if (dir->x * dir->x + dir->y * dir->y + dir->z * dir->z < 0.000001f)
        return 0;
    centre.x = (a->x + b->x) * 0.5f;
    centre.y = (a->y + b->y) * 0.5f;
    centre.z = (a->z + b->z) * 0.5f;
    axis.x = b->x - centre.x;
    axis.y = b->y - centre.y;
    axis.z = b->z - centre.z;
    square = axis.x * axis.x + axis.y * axis.y + axis.z * axis.z;
    if (square < 0.000001f)
        return 0;
    count = sub_486C0(from, dir, &axis, &centre, radiusSquare, (float)sqrt(square) * 2.0f, times, points, normals);
    if (!count)
        return 0;
    least = 3.4028235e38f;
    nearest = -1;
    for (i = 0; i < count; i++) {
        if (times[i] >= 0.0f && least > times[i]) {
            nearest = i;
            least = times[i];
        }
    }
    if (nearest != -1) {
        point->x = points[nearest].x;
        point->y = points[nearest].y;
        point->z = points[nearest].z;
        normal->x = normals[nearest].x;
        normal->y = normals[nearest].y;
        normal->z = normals[nearest].z;
        return 1;
    }
    return 0;
}
