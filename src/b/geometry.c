/* 0x049200-0x04C55D: lines and balls against polygons. sub_48350 and sub_484D0 are in another file: the original keeps nothing in SSE registers across their calls */
#include <math.h>
#include "types.h"
#include "cpu.h"
#include "maths.h"
#include "rooms.h"
#include "draw.h"
#include "system.h"
#include "boxes.h"

static __forceinline float absf(float f)
{
    int bits = *(int *)&f & 0x7FFFFFFF;
    return *(float *)&bits;
}

static __forceinline float dot(Vec3 *a, Vec3 *b)
{
    return (a->x * b->x) + (a->y * b->y) + (a->z * b->z);
}

#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif

static __inline float distance(Vec3 *a, Vec3 *b)
{
    float x = a->x - b->x, y = a->y - b->y, z = a->z - b->z;
    return (float)sqrt(x * x + y * y + z * z);
}

static __inline void vecCopy(Vec3 *out, Vec3 *in)
{
    out->x = in->x;
    out->y = in->y;
    out->z = in->z;
}

/* two vectors multiplied; the brackets are those of DOT_XYZ in capsule.c */
#define DOT_XYZ(a, b) (((a).x * (b).x) + ((a).y * (b).y) + ((a).z * (b).z))
#define LENGTH(v) ((float)sqrt(DOT_XYZ(*(v), *(v))))

/* the same in the order in which the original adds the three products: another one for each axis of a box, and the last bit can decide which axis is taken */
#define ADD_XYZ(a, b) ((((a).x * (b).x) + ((a).y * (b).y)) + ((a).z * (b).z))
#define ADD_XZY(a, b) ((((a).x * (b).x) + ((a).z * (b).z)) + ((a).y * (b).y))
#define ADD_YZX(a, b) ((((a).y * (b).y) + ((a).z * (b).z)) + ((a).x * (b).x))

/* a line against a ball; square: of the radius. Where it goes in, or out when it starts inside */
int sub_49200(Vec3 *from, Vec3 *dir, Vec3 *centre, float square, Vec3 *pos, Vec3 *normal)
{
    float x = from->x - centre->x, y = from->y - centre->y, z = from->z - centre->z;
    float b = (dir->x * x) + (dir->y * y) + (dir->z * z);
    float c = x * x + y * y + z * z - square;
    float root = b * b - c;
    float best, t[2];
    int found;

    if (root >= 0.0f) {
        best = 3.4028235e38f;
        found = -1;
        root = ((float)sqrt(root));
        t[0] = 0.0f - b - root;
        t[1] = root - b;
        if (t[0] >= 0.0f && t[0] < best) {
            found = 0;
            best = t[0];
        }
        if (t[1] >= 0.0f && t[1] < best) {
            found = 1;
            best = t[1];
        }
        if (found != -1) {
            x = best * dir->x + from->x;
            y = best * dir->y + from->y;
            z = best * dir->z + from->z;
            if (pos) {
                pos->x = x;
                pos->y = y;
                pos->z = z;
            }
            if (normal) {
                normal->x = x - centre->x;
                normal->y = y - centre->y;
                normal->z = z - centre->z;
            }
            return 1;
        } else
            return 0;
    }
    return 0;
}

/* the point of a line that is nearest to another point, and the square of the distance */
float sub_49370(Vec3 *p, Vec3 *a, Vec3 *b, Vec3 *nearest, float *t)
{
    Vec3 d, w;
    float part;

    w.x = p->x - a->x;
    w.y = p->y - a->y;
    w.z = p->z - a->z;
    d.x = b->x - a->x;
    d.y = b->y - a->y;
    d.z = b->z - a->z;
    part = d.x * w.x + d.y * w.y + d.z * w.z;
    if (part <= 0.0f) {
        part = 0.0f;
    } else {
        float square = d.x * d.x + d.y * d.y + d.z * d.z;
        if (part >= square) {
            part = 1.0f;
            w.x -= d.x;
            w.y -= d.y;
            w.z -= d.z;
        } else {
            part /= square;
            w.x -= part * d.x;
            w.y -= part * d.y;
            w.z -= part * d.z;
        }
    }
    if (t)
        *t = part;
    if (nearest) {
        nearest->x = part * d.x + a->x;
        nearest->y = part * d.y + a->y;
        nearest->z = part * d.z + a->z;
    }
    return w.x * w.x + w.y * w.y + w.z * w.z;
}

/* the nearest points of two lines from a0 to a1 and from b0 to b1; returns the square of their distance. The usual way: the least value of a quadratic form of s and t, both from 0 to 1,
   by the region in which the least value of the whole planes lies */
float sub_494E0(Vec3 *a0, Vec3 *a1, Vec3 *b0, Vec3 *b1, Vec3 *closestA, Vec3 *closestB)
{
    Vec3 wayA, wayB, d;
    float a00, a01, a11, m0, m1, c, det, s, t, square, sum;

    d.x = a0->x - b0->x;
    d.y = a0->y - b0->y;
    d.z = a0->z - b0->z;
    wayA.x = a1->x - a0->x;
    wayA.y = a1->y - a0->y;
    wayA.z = a1->z - a0->z;
    wayB.x = b1->x - b0->x;
    wayB.y = b1->y - b0->y;
    wayB.z = b1->z - b0->z;
    a00 = wayA.x * wayA.x + wayA.y * wayA.y + wayA.z * wayA.z;
    a01 = -(wayA.x * wayB.x + wayA.y * wayB.y + wayA.z * wayB.z);
    a11 = wayB.x * wayB.x + wayB.y * wayB.y + wayB.z * wayB.z;
    m0 = d.x * wayA.x + d.y * wayA.y + d.z * wayA.z;
    c = d.x * d.x + d.y * d.y + d.z * d.z;
    det = absf(a00 * a11 - a01 * a01);
    if (det >= 0.00001) {
        m1 = -(d.x * wayB.x + d.y * wayB.y + d.z * wayB.z);
        s = a01 * m1 - a11 * m0;
        t = a01 * m0 - a00 * m1;
        if (s >= 0.0f) {
            if (s <= det) {
                if (t >= 0.0f) {
                    if (t <= det) {
                        float inverse = 1.0f / det;
                        s *= inverse;
                        t *= inverse;
                        square = s * (a00 * s + a01 * t + m0 * 2.0f) + t * (a01 * s + a11 * t + m1 * 2.0f) + c;
                    } else {
                        t = 1.0f;
                        sum = m0 + a01;
                        if (sum >= 0.0f) {
                            s = 0.0f;
                            square = m1 * 2.0f + c + a11;
                        } else if (-sum >= a00) {
                            s = 1.0f;
                            square = (sum + m1) * 2.0f + c + a11 + a00;
                        } else {
                            s = -(sum / a00);
                            square = sum * s + m1 * 2.0f + c + a11;
                        }
                    }
                } else {
                    t = 0.0f;
                    if (m0 >= 0.0f) {
                        s = 0.0f;
                        square = c;
                    } else if (-m0 >= a00) {
                        s = 1.0f;
                        square = m0 * 2.0f + c + a00;
                    } else {
                        s = -(m0 / a00);
                        square = s * m0 + c;
                    }
                }
            } else {
                if (t >= 0.0f) {
                    if (t <= det) {
                        s = 1.0f;
                        sum = m1 + a01;
                        if (sum >= 0.0f) {
                            t = 0.0f;
                            square = m0 * 2.0f + c + a00;
                        } else if (-sum >= a11) {
                            t = 1.0f;
                            square = (sum + m0) * 2.0f + c + a11 + a00;
                        } else {
                            t = -(sum / a11);
                            square = sum * t + m0 * 2.0f + c + a00;
                        }
                    } else {
                        sum = m0 + a01;
                        if (-sum <= a00) {
                            t = 1.0f;
                            if (sum >= 0.0f) {
                                s = 0.0f;
                                square = m1 * 2.0f + c + a11;
                            } else {
                                s = -(sum / a00);
                                square = sum * s + m1 * 2.0f + c + a11;
                            }
                        } else {
                            s = 1.0f;
                            sum = m1 + a01;
                            if (sum >= 0.0f) {
                                t = 0.0f;
                                square = m0 * 2.0f + c + a00;
                            } else if (-sum >= a11) {
                                t = 1.0f;
                                square = (sum + m0) * 2.0f + c + a11 + a00;
                            } else {
                                t = -(sum / a11);
                                square = sum * t + m0 * 2.0f + c + a00;
                            }
                        }
                    }
                } else {
                    if (-m0 < a00) {
                        t = 0.0f;
                        if (m0 >= 0.0f) {
                            s = 0.0f;
                            square = c;
                        } else {
                            s = -(m0 / a00);
                            square = s * m0 + c;
                        }
                    } else {
                        s = 1.0f;
                        sum = m1 + a01;
                        if (sum >= 0.0f) {
                            t = 0.0f;
                            square = m0 * 2.0f + c + a00;
                        } else if (-sum >= a11) {
                            t = 1.0f;
                            square = (sum + m0) * 2.0f + c + a11 + a00;
                        } else {
                            t = -(sum / a11);
                            square = sum * t + m0 * 2.0f + c + a00;
                        }
                    }
                }
            }
        } else {
            if (t >= 0.0f) {
                if (t <= det) {
                    s = 0.0f;
                    if (m1 >= 0.0f) {
                        t = 0.0f;
                        square = c;
                    } else if (-m1 >= a11) {
                        t = 1.0f;
                        square = m1 * 2.0f + c + a11;
                    } else {
                        t = -(m1 / a11);
                        square = t * m1 + c;
                    }
                } else {
                    sum = m0 + a01;
                    if (sum < 0.0f) {
                        t = 1.0f;
                        if (-sum >= a00) {
                            s = 1.0f;
                            square = (sum + m1) * 2.0f + c + a11 + a00;
                        } else {
                            s = -(sum / a00);
                            square = sum * s + m1 * 2.0f + c + a11;
                        }
                    } else {
                        s = 0.0f;
                        if (m1 >= 0.0f) {
                            t = 0.0f;
                            square = c;
                        } else if (-m1 >= a11) {
                            t = 1.0f;
                            square = m1 * 2.0f + c + a11;
                        } else {
                            t = -(m1 / a11);
                            square = t * m1 + c;
                        }
                    }
                }
            } else {
                if (m0 < 0.0f) {
                    t = 0.0f;
                    if (-m0 >= a00) {
                        s = 1.0f;
                        square = m0 * 2.0f + c + a00;
                    } else {
                        s = -(m0 / a00);
                        square = s * m0 + c;
                    }
                } else {
                    s = 0.0f;
                    if (m1 >= 0.0f) {
                        t = 0.0f;
                        square = c;
                    } else if (-m1 >= a11) {
                        t = 1.0f;
                        square = m1 * 2.0f + c + a11;
                    } else {
                        t = -(m1 / a11);
                        square = t * m1 + c;
                    }
                }
            }
        }
    } else if (a01 > 0.0f) {
        /* side by side, in opposite directions */
        if (m0 >= 0.0f) {
            s = 0.0f;
            t = 0.0f;
            square = c;
        } else if (-m0 <= a00) {
            s = -(m0 / a00);
            t = 0.0f;
            square = s * m0 + c;
        } else {
            m1 = -(d.x * wayB.x + d.y * wayB.y + d.z * wayB.z);
            s = 1.0f;
            sum = m0 + a00;
            if (-sum >= a01) {
                t = 1.0f;
                square = (m1 + m0 + a01) * 2.0f + c + a11 + a00;
            } else {
                t = -(sum / a01);
                square = ((m1 + a01) * 2.0f + t * a11) * t + m0 * 2.0f + c + a00;
            }
        }
    } else {
        /* side by side, in the same direction */
        if (-m0 >= a00) {
            s = 1.0f;
            t = 0.0f;
            square = m0 * 2.0f + c + a00;
        } else if (m0 <= 0.0f) {
            s = -(m0 / a00);
            t = 0.0f;
            square = s * m0 + c;
        } else {
            m1 = -(d.x * wayB.x + d.y * wayB.y + d.z * wayB.z);
            s = 0.0f;
            if (m0 >= -a01) {
                t = 1.0f;
                square = m1 * 2.0f + c + a11;
            } else {
                t = -(m0 / a01);
                square = (t * a11 + m1 * 2.0f) * t + c;
            }
        }
    }
    if (closestA) {
        closestA->x = s * wayA.x + a0->x;
        closestA->y = s * wayA.y + a0->y;
        closestA->z = s * wayA.z + a0->z;
    }
    if (closestB) {
        closestB->x = t * wayB.x + b0->x;
        closestB->y = t * wayB.y + b0->y;
        closestB->z = t * wayB.z + b0->z;
    }
    return absf(square);
}

/* a line against a piece of glass: where it goes through, and the square of the distance */
int sub_49C60(Vec3 *from, Vec3 *dir, float length, Pane *pane, Vec3 *pos, float *t)
{
    float along = ((dir->x * pane->normal.x) + (dir->y * pane->normal.y) + (dir->z * pane->normal.z));
    float part, square, x, y;
    int u, v;
    int num, i;
    PaneVertex *last;

    if (along == 0.0f)
        return 0;
    part = (((pane->v[0].pos.x * pane->normal.x) + (pane->v[0].pos.y * pane->normal.y) + (pane->v[0].pos.z * pane->normal.z)) - ((from->x * pane->normal.x) + (from->y * pane->normal.y) + (from->z * pane->normal.z))) / along;
    if (part < 0.0f)
        return 0;
    square = (dir->x * dir->x + dir->y * dir->y + dir->z * dir->z) * part * part;
    if (t)
        *t = square;
    if (square > length)
        return 0;
    u = pane->axis[0];
    v = pane->axis[1];
    x = (&dir->x)[u] * part + (&from->x)[u];
    y = (&dir->x)[v] * part + (&from->x)[v];
    num = pane->numCorners;
    last = &pane->v[num - 1];
    for (i = 0; i < num; i++) {
        PaneVertex *next = &pane->v[i];
        float *a = &last->pos.x, *b = &next->pos.x;
        if (((a[u] - b[u]) * (y - a[v])) + ((b[v] - a[v]) * (x - a[u])) > 0.0f)
            return 0;
        last = next;
    }
    if (pos) {
        int w = pane->axis[2];
        (&pos->x)[u] = x;
        (&pos->x)[v] = y;
        (&pos->x)[w] = (&dir->x)[w] * part + (&from->x)[w];
    }
    return 1;
}

/* corner `index` of a face; packed: shorts, 1024 to a unit, counted from the origin */
static __inline void faceVertex(Vec3 *out, void *vertices, float *origin, int packed, int index)
{
    if (packed) {
        short (*v)[4] = vertices;
        out->x = v[index][0] * (1.0f / 1024) + origin[0];
        out->y = v[index][1] * (1.0f / 1024) + origin[1];
        out->z = v[index][2] * (1.0f / 1024) + origin[2];
    } else {
        float (*v)[4] = vertices;
        out->x = v[index][0];
        out->y = v[index][1];
        out->z = v[index][2];
    }
}

/* the point on the edge of a face that is nearest to another point, the square of the distance and the two corners of that side */
float sub_49E60(Vec3 *p, void *vertices, PartFaces *faces, float *origin, int packed, Face *face, Vec3 *nearest, int *from, int *to)
{
    float best = 3.4028235e38f;
    signed char *corners = faces->corners + face->corners;
    Vec3 last, next, found;
    int i;

    faceVertex(&last, vertices, origin, packed, corners[face->numCorners - 1]);
    for (i = 0; i < face->numCorners; i++) {
        Vec3 d; Vec3 w; Vec3 at;
        float part, square;

        faceVertex(&next, vertices, origin, packed, corners[i]);
        w.x = p->x - last.x;
        w.y = p->y - last.y;
        w.z = p->z - last.z;
        d.x = next.x - last.x;
        d.y = next.y - last.y;
        d.z = next.z - last.z;
        part = d.x * w.x + d.y * w.y + d.z * w.z;
        if (part <= 0.0f) {
            part = 0.0f;
        } else {
            float square = d.x * d.x + d.y * d.y + d.z * d.z;
            if (part >= square) {
                part = 1.0f;
                w.x -= d.x;
                w.y -= d.y;
                w.z -= d.z;
            } else {
                part /= square;
                w.x -= part * d.x;
                w.y -= part * d.y;
                w.z -= part * d.z;
            }
        }
        at.x = part * d.x + last.x;
        at.y = part * d.y + last.y;
        at.z = part * d.z + last.z;
        square = w.x * w.x + w.y * w.y + w.z * w.z;
        if (square < best) {
            found.x = at.x;
            found.y = at.y;
            found.z = at.z;
            best = square;
            if (from)
                *from = (i ? i : face->numCorners) - 1;
            if (to)
                *to = i;
        }
        last.x = next.x;
        last.y = next.y;
        last.z = next.z;
    }
    if (nearest) {
        nearest->x = found.x;
        nearest->y = found.y;
        nearest->z = found.z;
    }
    return best;
}

/* is a ball on the ground clear of all sides of a polygon? */
int sub_4A140(float x, float z, float radius, float (*points)[2], int count)
{
    int last = 0;
    while (count) {
        float nx, nz, ax, az, inv;
        ax = x - points[last][0];
        count--;
        nx = points[count][1] - points[last][1];
        az = z - points[last][1];
        nz = 0.0f - (points[count][0] - points[last][0]);
        inv = divSqrt(1.0f, nz * nz + nx * nx);
        last = count;
        if ((inv * nz) * az + (inv * nx) * ax >= radius)
            return 0;
    }
    return 1;
}

/* a ball that moves against the edge from a to b: when it touches, if that is before *t, and where */
int sub_4A270(Vec3 *from, Vec3 *dir, float radius, Vec3 *a, Vec3 *b, float *t, Vec3 *pos)
{
    Vec3 edge, w;
    float alongW, dirW, alongDir, square, dirSquare, wSquare;
    float b2, qa, qb, disc, root;

    edge.x = b->x - a->x;
    edge.y = b->y - a->y;
    edge.z = b->z - a->z;
    w.x = from->x - a->x;
    w.y = from->y - a->y;
    w.z = from->z - a->z;
    alongW = w.x * edge.x + w.y * edge.y + w.z * edge.z;
    dirW = (dir->x * w.x) + (dir->y * w.y) + (dir->z * w.z);
    wSquare = w.x * w.x + w.y * w.y + w.z * w.z;
    alongDir = (dir->x * edge.x) + (dir->y * edge.y) + (dir->z * edge.z);
    square = edge.x * edge.x + edge.y * edge.y + edge.z * edge.z;
    dirSquare = ((dir->x * dir->x) + (dir->y * dir->y)) + (dir->z * dir->z);
    qa = (alongDir * alongDir) - dirSquare * square;
    qb = ((alongDir * alongW - square * dirW) * 2.0f);
    if (qa != 0.0f) {
        float first, second, part;
        Vec3 at, way;
        disc = (qb * qb) - ((square * radius * radius) + alongW * alongW - (square * wSquare)) * qa * 4.0f;
        if (!(disc > 0.0f))
            return 0;
        root = ((float)sqrt(disc));
        first = (0.0f - qb - root) / (qa * 2.0f);
        second = (root - qb) / (qa * 2.0f);
        if (first > second)
            first = second;
        if (first < 0.0f || first >= *t)
            return 0;
        at.x = (dir->x * first);
        at.y = dir->y * first;
        at.z = dir->z * first;
        at.x = from->x + at.x;
        at.y = from->y + at.y;
        at.z = from->z + at.z;
        way.x = at.x - a->x;
        way.y = at.y - a->y;
        way.z = (at.z - a->z);
        part = (way.x * edge.x + way.y * edge.y + way.z * edge.z) / square;
        if (part >= 0.0f && part <= 1.0f) {
            *t = first;
            pos->x = part * edge.x;
            pos->y = part * edge.y;
            pos->z = part * edge.z;
            pos->x = pos->x + a->x;
            pos->y = pos->y + a->y;
            pos->z = pos->z + a->z;
            return 1;
        }
    }
    {
        b2 = dirW * 2.0f;
        disc = (b2 * b2) - (wSquare - radius * radius) * dirSquare * 4.0f;
        if (disc > 0.0f) {
            float first, second;
            root = ((float)sqrt(disc));
            first = (((0.0f - b2) - root) / (dirSquare * 2.0f));
            second = ((root - b2) / (dirSquare * 2.0f));
            if (first > second)
                first = second;
            if (first >= 0.0f && first < *t) {
                *t = first;
                pos->x = a->x;
                pos->y = a->y;
                pos->z = a->z;
                return 1;
            }
        }
    }
    return 0;
}

/* two balls: the middle of the ring where they cut, the way to the second and how deep */
int sub_4A670(Vec3 *a, float radiusA, Vec3 *b, float radiusB, Vec3 *pos, Vec3 *normal, float *depth)
{
    float x = b->x - a->x, y = b->y - a->y, z = b->z - a->z;
    float square = x * x + y * y + z * z;
    float inv, part;

    if (square > (radiusA + radiusB) * (radiusA + radiusB))
        return 0;
    inv = 1.0f / square;
    part = ((radiusA * radiusA - radiusB * radiusB) * inv + 1.0f) * 0.5f;
    if (part < 0.0f || part > 1.0f)
        return 0;
    if (radiusA * radiusA - part * part * square < 0.0f)
        return 0;
    if (pos) {
        pos->x = part * x;
        pos->y = part * y;
        pos->z = part * z;
        pos->x += a->x;
        pos->y += a->y;
        pos->z += a->z;
    }
    if (normal) {
        normal->x = (-(float)sqrt(inv)) * x;
        normal->y = (-(float)sqrt(inv)) * y;
        normal->z = (-(float)sqrt(inv)) * z;
    }
    if (depth)
        *depth = -(float)sqrt(radiusA * radiusA - part * part * square);
    return 1;
}

/* a ball that moves, with the box around its way */
void sub_4A800(MovingBall *ball, Vec3 *from, Vec3 *way, float radius)
{
    ball->from.x = from->x;
    ball->from.y = from->y;
    ball->from.z = from->z;
    ball->radius = radius;
    ball->still = absf(way->x) < 0.0001f && absf(way->y) < 0.0001f && absf(way->z) < 0.0001f;
    if (ball->still) {
        ball->box[0].x = from->x - radius;
        ball->box[1].x = from->x + radius;
        ball->box[0].y = from->y - radius;
        ball->box[1].y = from->y + radius;
        ball->box[0].z = from->z - radius;
        ball->box[1].z = from->z + radius;
    } else {
        ball->way.x = way->x;
        ball->way.y = way->y;
        ball->way.z = way->z;
        if (way->x < 0.0f) {
            ball->box[0].x = from->x + way->x - radius;
            ball->box[1].x = from->x + radius;
        } else {
            ball->box[0].x = from->x - radius;
            ball->box[1].x = from->x + way->x + radius;
        }
        if (way->y < 0.0f) {
            ball->box[0].y = from->y + way->y - radius;
            ball->box[1].y = from->y + radius;
        } else {
            ball->box[0].y = from->y - radius;
            ball->box[1].y = from->y + way->y + radius;
        }
        if (way->z < 0.0f) {
            ball->box[0].z = from->z + way->z - radius;
            ball->box[1].z = from->z + radius;
        } else {
            ball->box[0].z = from->z - radius;
            ball->box[1].z = from->z + way->z + radius;
        }
    }
}

static __inline float faceDot(Face *face, Vec3 *n)
{
    Vec3 o;
    o.x = face->normal[0] * (1.0f / 127.0f);
    o.y = face->normal[1] * (1.0f / 127.0f);
    o.z = face->normal[2] * (1.0f / 127.0f);
    return o.x * n->x + o.y * n->y + o.z * n->z;
}

/* which side of a face joins two corners, -1: none. along: how far the normal of the face behind that side goes with n */
static __forceinline int findSide(Face *all, Face *face, unsigned short *sides, int from, int to, Vec3 *n, float *along)
{
    int i, count = face->numSides;

    for (i = 0; i < count; i++) {
        int a = *(unsigned char *)&sides[i] & 15;
        int b = (a + 1) % face->numCorners;
        if ((a == from && b == to) || (a == to && b == from)) {
            *along = faceDot(&all[i], n);
            return i;
        }
    }
    return -1;
}

/* the ball of sub_4A800, at rest, against a face: where it touches, the direction from there and how deep (negative). all: the faces of the part; onlyInside: not at the edges */
static int sub_4A9D0(MovingBall *ball, void *vertices, PartFaces *faces, float *origin, int packed, Face *all, Face *face, int twoSided, Vec3 *pos, Vec3 *normal, float *depth, int onlyInside)
{
    Vec3 corner, n, out, nearest;
    float side;
    signed char *corners = faces->corners + face->corners;

    faceVertex(&corner, vertices, origin, packed, corners[face->numCorners - 1]);
    n.x = face->normal[0] * (1.0f / 127.0f);
    n.y = face->normal[1] * (1.0f / 127.0f);
    n.z = face->normal[2] * (1.0f / 127.0f);
    side = ((ball->from.x * n.x) + ball->from.y * n.y + ball->from.z * n.z) - (corner.x * n.x + corner.y * n.y + (corner.z * n.z));
    if (!(absf(side) > ball->radius)) {
        if (!twoSided && side < 0.0f) {
            side = 0.0f - side;
            out.x = 0.0f - n.x;
            out.y = 0.0f - n.y;
            out.z = 0.0f - n.z;
        } else {
            out.x = n.x;
            out.y = n.y;
            out.z = n.z;
        }
        *depth = MIN(side - ball->radius, 0.0f);
        pos->x = ball->from.x - out.x * side;
        pos->y = ball->from.y - out.y * side;
        pos->z = ball->from.z - out.z * side;
        if (sub_48350(&pos->x, vertices, faces, origin, packed, face)) {
            normal->x = out.x;
            normal->y = out.y;
            normal->z = out.z;
            return 1;
        }
        if (!onlyInside) {
            unsigned short *sides = faces->sides + face->sides;
            int from, to;
            float square = sub_49E60(&ball->from, vertices, faces, origin, packed, face, &nearest, &from, &to);
            if (!(square >= ball->radius * ball->radius)) {
                float along;
                int i = findSide(all, face, sides, from, to, &n, &along);
                if (i != -1 && !(along < 0.866f)) {
                    normal->x = out.x;
                    normal->y = out.y;
                    normal->z = out.z;
                    return 1;
                }
                {
                    float length, deep;
                    pos->x = nearest.x;
                    pos->y = nearest.y;
                    pos->z = nearest.z;
                    normal->x = ball->from.x - pos->x;
                    normal->y = ball->from.y - pos->y;
                    normal->z = ball->from.z - pos->z;
                    length = ((float)sqrt(normal->x * normal->x + normal->y * normal->y + normal->z * normal->z));
                    deep = (length - ball->radius);
                    if (deep > 0.0f)
                        deep = 0.0f;
                    *depth = deep;
                    if (length > 0.0001f) {
                        float inv = 1.0f / length;
                        normal->x = normal->x * inv;
                        normal->y = normal->y * inv;
                        normal->z = normal->z * inv;
                        return 1;
                    }
                }
                normal->x = out.x;
                normal->y = out.y;
                normal->z = out.z;
                return 1;
            }
        }
    }
    return 0;
}

/* the same for a ball that moves; time: the part of its way until it touches */
static int sub_4AE00(MovingBall *ball, void *vertices, PartFaces *faces, float *origin, int packed, Face *face, int twoSided, Vec3 *pos, Vec3 *normal, float *depth, float *time, int onlyInside)
{
    Vec3 n, corner, last, to, at, way;
    float t, side, sideTo, plane, square, length;
    int i, hits;
    signed char *corners = faces->corners + face->corners;

    to.x = ball->from.x + ball->way.x;
    to.y = ball->from.y + ball->way.y;
    to.z = ball->from.z + ball->way.z;
    n.x = face->normal[0] * (1.0f / 127.0f);
    n.y = face->normal[1] * (1.0f / 127.0f);
    n.z = face->normal[2] * (1.0f / 127.0f);
    faceVertex(&corner, vertices, origin, packed, corners[face->numCorners - 1]);
    last.x = corner.x;
    last.y = corner.y;
    last.z = corner.z;
    plane = last.x * n.x + last.y * n.y + last.z * n.z;
    side = (ball->from.x * n.x + ball->from.y * n.y + ball->from.z * n.z) - plane;
    sideTo = (to.x * n.x + to.y * n.y + to.z * n.z) - plane;
    if (!twoSided && side < 0.0f) {
        side = 0.0f - side;
        sideTo = 0.0f - sideTo;
        n.x *= -1.0f;
        n.y *= -1.0f;
        n.z *= -1.0f;
    }
    if (absf(side) < ball->radius) {
        t = 0.0f;
        *depth = side - ball->radius;
    } else if (side > ball->radius && sideTo < ball->radius) {
        t = (side - ball->radius) / (side - sideTo);
        *depth = 0.0f;
    } else {
        return 0;
    }
    if (t > *time)
        return 0;
    pos->x = ball->way.x * t + ball->from.x - (ball->radius + *depth) * n.x;
    pos->y = ball->way.y * t + ball->from.y - ((ball->radius + *depth) * n.y);
    pos->z = ball->way.z * t + ball->from.z - (ball->radius + *depth) * n.z;
    if (!sub_48350(&pos->x, vertices, faces, origin, packed, face)) {
        if (onlyInside)
            return 0;
        t = 1.0f;
        for (i = 0, hits = 0; i < face->numCorners; i++) {
            Vec3 next;

            sub_12D80(&next.x, vertices, origin, packed, corners[i]);
            if (sub_4A270(&ball->from, &ball->way, ball->radius, &last, &next, &t, pos))
                hits++;
            last.x = next.x;
            last.y = next.y;
            last.z = next.z;
        }
        if (!hits)
            return 0;
        way.x = ball->way.x * t;
        way.y = ball->way.y * t;
        way.z = ball->way.z * t;
        at.x = ball->from.x + way.x;
        at.y = ball->from.y + way.y;
        at.z = ball->from.z + way.z;
        normal->x = at.x - pos->x;
        normal->y = at.y - pos->y;
        normal->z = at.z - pos->z;
        square = normal->x * normal->x + normal->y * normal->y + normal->z * normal->z;
        if (square > 0.0000001f) {
            float inv = divSqrt(1.0f, square);
            normal->x *= inv;
            normal->y *= inv;
            normal->z *= inv;
        }
        length = distance(pos, &ball->from) - ball->radius;
        *depth = MIN(0.0f, length);
        *time = t;
        return 1;
    }
    normal->x = n.x;
    normal->y = n.y;
    normal->z = n.z;
    *time = t;
    return 1;
}

/* the ball of sub_4A800 against a face, whether it moves or not */
int sub_4B310(MovingBall *ball, void *vertices, PartFaces *faces, float *origin, int packed, Face *all, Face *face, int twoSided, Vec3 *pos, Vec3 *normal, float *depth, float *time, int onlyInside)
{
    if (ball->still) {
        *time = 0.0f;
        return sub_4A9D0(ball, vertices, faces, origin, packed, all, face, twoSided, pos, normal, depth, onlyInside);
    }
    *time = 1.0f;
    return sub_4AE00(ball, vertices, faces, origin, packed, face, twoSided, pos, normal, depth, time, onlyInside);
}

/* a ball that moves against a piece of glass */
int sub_4B3B0(Vec3 *from, Vec3 *way, float radius, Pane *pane, int twoSided, Vec3 *pos, Vec3 *normal, float *depth, float *time, int onlyInside)
{
    Vec3 n, *last, to, at, step;
    float t, side, sideTo, plane, square, length;
    int i, end, hits;

    to.x = from->x + way->x;
    to.y = from->y + way->y;
    to.z = from->z + way->z;
    n.x = pane->normal.x;
    n.y = pane->normal.y;
    n.z = pane->normal.z;
    end = pane->numCorners - 1;
    last = &pane->v[end].pos;
    plane = (last->x * pane->normal.x) + (last->y * pane->normal.y) + (last->z * pane->normal.z);
    side = ((from->x * pane->normal.x) + (from->y * pane->normal.y) + (from->z * pane->normal.z)) - plane;
    sideTo = ((to.x * pane->normal.x) + (to.y * pane->normal.y) + (to.z * pane->normal.z)) - plane;
    if (!twoSided && side < 0.0f) {
        side = 0.0f - side;
        sideTo = 0.0f - sideTo;
        n.x *= -1.0f;
        n.y *= -1.0f;
        n.z *= -1.0f;
    }
    if (absf(side) < radius) {
        t = 0.0f;
        *depth = side - radius;
    } else if (side > radius && sideTo < radius) {
        t = (side - radius) / (side - sideTo);
        *depth = 0.0f;
    } else {
        return 0;
    }
    if (t > *time)
        return 0;
    pos->x = way->x * t + from->x - (radius + *depth) * n.x;
    pos->y = way->y * t + from->y - (radius + *depth) * n.y;
    pos->z = way->z * t + from->z - (radius + *depth) * n.z;
    if (!sub_484D0(&pos->x, pane)) {
        if (!onlyInside) {
            for (i = 0, hits = 0, t = 1.0f; i < pane->numCorners; i++) {
                if (sub_4A270(from, way, radius, last, &pane->v[i].pos, &t, pos))
                    hits++;
                last = &pane->v[i].pos;
            }
            if (hits) {
                step.x = way->x * t;
                step.y = way->y * t;
                step.z = way->z * t;
                at.x = from->x + step.x;
                at.y = from->y + step.y;
                at.z = from->z + step.z;
                normal->x = at.x - pos->x;
                normal->y = at.y - pos->y;
                normal->z = at.z - pos->z;
                square = normal->x * normal->x + normal->y * normal->y + normal->z * normal->z;
                if (square > 0.0000001f) {
                    float inv = divSqrt(1.0f, square);
                    normal->x *= inv;
                    normal->y *= inv;
                    normal->z *= inv;
                }
                length = distance(pos, from) - radius;
                *depth = MIN(0.0f, length);
                *time = t;
                return 1;
            }
        }
        return 0;
    }
    normal->x = n.x;
    normal->y = n.y;
    normal->z = n.z;
    *time = t;
    return 1;
}

typedef struct Polygon { Vec3 *points; int count; } Polygon;

static __inline void mix(Vec3 *out, Vec3 *a, Vec3 *b, float t)
{
    out->x = (b->x - a->x) * t + a->x;
    out->y = (b->y - a->y) * t + a->y;
    out->z = (b->z - a->z) * t + a->z;
}

/* the point where the edge from one corner to the next cuts the plane; da, db: how far they lie from it */
static __inline void addCut(Polygon *out, Vec3 *a, Vec3 *b, float *da, float *db)
{
    float t = *db / (*db - *da);
    mix(&out->points[out->count], b, a, t);
    out->count++;
}

static __inline void addPoint(Polygon *out, Polygon *in, int i)
{
    out->points[out->count] = in->points[i];
    out->count++;
}

/* cuts off the part of a polygon in front of a plane; 0: nothing is left, or nothing was cut */
/* NONMATCHING: 4 bytes less stack (the original keeps the address of dist[i] there), the copy of a point and addressing, 41 of 152 instructions with registers.
   A guess: the cut goes from the point behind to this one: the original sets up the offset of points[last] in front of that of points[i] (4b892, 4b895). Differential test: INCOMPLETE
   (instruction limit), 11, 35 and 12 runs the same with seeds 1, 77 and 5303, 98 and 99% of the code executed */
int sub_4B7E0(Polygon *out, Vec4 *plane, Polygon *in)
{
    float dist[128];
    int front = 1, behind = 1, i, last;

    for (i = 0; i < in->count; i++) {
        dist[i] = (in->points[i].x * plane->x) + (in->points[i].y * plane->y) + (in->points[i].z * plane->z) + plane->w;
        if (dist[i] >= 0.0f)
            behind = 0;
        else
            front = 0;
    }
    if (front)
        return 0;
    if (behind) {
        in->count = 0;
        return 0;
    }
    out->count = 0;
    last = in->count - 1;
    for (i = 0; i < in->count; i++) {
        if (dist[i] >= 0.0f) {
            if (dist[last] < 0.0f) {
                addCut(out, &in->points[last], &in->points[i], &dist[last], &dist[i]);
            }
            out->points[out->count] = in->points[i];
            out->count++;
        } else if (dist[last] >= 0.0f) {
            addCut(out, &in->points[last], &in->points[i], &dist[last], &dist[i]);
        }
        last = i;
    }
    return 1;
}

/* how far the place at lies along the direction of a side */
static __forceinline float sideDot(Vec4 *side, Vec3 *at)
{
    return at->x * side->x + at->y * side->y + at->z * side->z;
}

/* turned box from its place, half its size and the way it is turned: its axes, corners and sides, and the box around it */
/* NONMATCHING: 16 of 392 instructions: which operand stands first in three products and four sums, and one store one place earlier. The brackets in two corners give the original's order of adding.
   Differential test: SAME with seeds 1, 77 and 5303; with NaNs in both operands (--nans) other bits of the NaN can come out */
void sub_4BBD0(TurnedBox *out, Vec3 *pos, Vec3 *half, float *matrix)
{
    Vec3 reach;
    Vec4 *side;

    vecCopy(&out->centre, pos);
    vecCopy(&out->half, half);
    out->unk18 = LENGTH(half);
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
    out->corners[1].x = ((pos->x + out->axes[2].x) + out->axes[1].x) + out->axes[0].x;
    out->corners[1].y = ((pos->y + out->axes[2].y) + out->axes[1].y) + out->axes[0].y;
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
    out->corners[5].x = ((pos->x + out->axes[1].x) + out->axes[0].x) - out->axes[2].x;
    out->corners[5].y = ((pos->y + out->axes[1].y) + out->axes[0].y) - out->axes[2].y;
    out->corners[5].z = pos->z + out->axes[0].z + out->axes[1].z - out->axes[2].z;
    out->corners[6].x = pos->x + out->axes[0].x - out->axes[1].x - out->axes[2].x;
    out->corners[6].y = pos->y + out->axes[0].y - out->axes[1].y - out->axes[2].y;
    out->corners[6].z = pos->z + out->axes[0].z - out->axes[1].z - out->axes[2].z;
    out->corners[7].x = pos->x - out->axes[0].x - out->axes[1].x - out->axes[2].x;
    out->corners[7].y = pos->y - out->axes[0].y - out->axes[1].y - out->axes[2].y;
    out->corners[7].z = pos->z - out->axes[0].z - out->axes[1].z - out->axes[2].z;
    side = &out->sides[0];
    side->x = -matrix[0];
    side->y = -matrix[1];
    side->z = -matrix[2];
    side->w = -sideDot(side, &out->corners[1]);
    side = &out->sides[1];
    side->x = -matrix[4];
    side->y = -matrix[5];
    side->z = -matrix[6];
    side->w = -sideDot(side, &out->corners[1]);
    side = &out->sides[2];
    side->x = -matrix[8];
    side->y = -matrix[9];
    side->z = -matrix[10];
    side->w = -sideDot(side, &out->corners[1]);
    side = &out->sides[3];
    side->x = matrix[0];
    side->y = matrix[1];
    side->z = matrix[2];
    side->w = -sideDot(side, &out->corners[7]);
    side = &out->sides[4];
    side->x = matrix[4];
    side->y = matrix[5];
    side->z = matrix[6];
    side->w = -sideDot(side, &out->corners[7]);
    side = &out->sides[5];
    side->x = matrix[8];
    side->y = matrix[9];
    side->z = matrix[10];
    side->w = -sideDot(side, &out->corners[7]);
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

/* keeps a point that lies behind a plane, or in front of it with `front`, unless a deeper one is within 0.1 of it; how many there are now */
int sub_4C450(int max, Vec4 *points, float *depths, Vec3 *pos, Vec4 *plane, int count, int front)
{
    float d = dot((Vec3 *)plane, pos) + plane->w;
    int place, i;

    if (front)
        d = 0.0f - d;
    if (d <= 0.0f) {
        place = count;
        if (count) {
            for (i = 0; i < count; i++) {
                float x = points[i].x - pos->x, y = points[i].y - pos->y, z = points[i].z - pos->z;
                if (x * x + y * y + z * z < 0.01f) {
                    if (!(depths[i] > d))
                        goto done;
                    place = i;
                    count--;
                    break;
                }
            }
            count++;
        } else {
            count = 1;
        }
        if (place < max) {
            *(Vec3 *)&points[place] = *pos;
            depths[place] = d;
            return count;
        }
        return max;
    }
done:
    return count;
}

extern int dword_4D1860[8][3];  /* the three corners next to each corner */
extern int dword_4D18C0[8][3];

/* the part of a line that lies in front of all side planes; 0: nothing */
static __forceinline int clipLine(Vec3 *a, Vec3 *b, Vec4 *planes, int num)
{
    int i;

    for (i = 0; i < num; i++) {
        Vec4 *p = &planes[i];
        float da = p->x * a->x + p->y * a->y + p->z * a->z + p->w;
        float db = p->x * b->x + p->y * b->y + p->z * b->z + p->w;
        if (da < 0.0f && db < 0.0f)
            break;
        if (da >= 0.0f && db >= 0.0f)
            continue;
        {
            Vec3 *out = da < 0.0f ? a : b;
            Vec3 d;
            float along;
            d.x = b->x - a->x;
            d.y = b->y - a->y;
            d.z = b->z - a->z;
            along = p->x * d.x + p->y * d.y + p->z * d.z;
            if (along == 0.0f)
                break;
            /* the original works the factor out once (0x4F730 to 0x4F73C), which does not show whether it had a name; with a local t ours copies the factor in front of each product in 0x4E2F0 */
            out->x = d.x * ((-1.0f / along) * da) + a->x;
            out->y = d.y * ((-1.0f / along) * da) + a->y;
            out->z = d.z * ((-1.0f / along) * da) + a->z;
        }
    }
    return i == num;
}

static __forceinline void planeThrough(Vec4 *plane, Vec3 *a, Vec3 *b, Vec3 *c)
{
    Vec3 u, v, n;

    v.x = c->x - a->x;
    v.y = c->y - a->y;
    v.z = c->z - a->z;
    u.x = b->x - a->x;
    u.y = b->y - a->y;
    u.z = b->z - a->z;
    n.x = (u.y * v.z) - (u.z * v.y);
    n.y = (u.z * v.x) - (u.x * v.z);
    n.z = (u.x * v.y) - (u.y * v.x);
    plane->x = n.x;
    plane->y = n.y;
    plane->z = n.z;
    plane->w = 0.0f - DOT_XYZ(*a, n);
}

/* a turned box against a face: up to max points, how deep each is and the direction */
/* NONMATCHING: registers, stack slots and the order of two sums, 481 instructions, 258 without registers and slots; frame and blocks agree. cut is one array because in the original its two records lie side by side
   in the words of side; that is no gain in this function: the words have the original's uses, but 12 bytes away from its place, and 719 lines differ with the true stack words (it was 772 before, and 669 with two locals). Differential test: DIFFERENT with seeds 1, 77 and 5303 in 5 of 358, 4 of 359 and 4 of 358 runs: last bits of
   the w of planes in the page of corners; the result is the same
   The compiler unrolls the loops and orders the sum of their one line anew in each pass, and in two places ours comes out otherwise: the first corner of the box against the side (0x4D422) and the w of the plane in pass 2 (0x4D885)
   are (x + z) + y in the original, (y + z) + x here. Of 1,000 made-up valid records 41 differ: 32 only in the page of planes, 8 by 6e-5 at most in a point or depth, and in one a point of contact lies 8 cm elsewhere,
   because a corner on a plane counts as before or behind it. Known deviation (docs/KNOWN_DEVIATIONS.md) */
int sub_4C560(TurnedBox *box, Vec4 *points, float *depths, Vec3 *normal, int twoSided, int max, int stride, void *vertices, PartFaces *faces, float *origin, int packed, Face *face)
{
    Vec3 *corners = sub_3D6E0(1);
    int num = face->numCorners;
    signed char *index = faces->corners + face->corners;
    int count = 0;
    Vec4 *best = 0;
    int axis, flip;
    float most;
    Vec4 plane;
    Vec3 facing;                    /* the normal of the face */
    float dist, deep, reach;
    float reachX, reachY, reachZ;   /* half the length of the box along the direction of the plane, by its axes */
    int i, j;

    faceVertex(&corners[0], vertices, origin, packed, index[0]);
    facing.x = face->normal[0] * (1.0f / 127.0f);
    facing.y = face->normal[1] * (1.0f / 127.0f);
    facing.z = face->normal[2] * (1.0f / 127.0f);
    plane.x = facing.x;
    plane.y = facing.y;
    plane.z = facing.z;
    plane.w = 0.0f - dot(&corners[0], &facing);
    most = -3.4028235e38f;
    axis = 0;
    flip = 0;
    dist = ADD_XYZ(box->centre, plane) + plane.w;
    reachX = absf(DOT_XYZ(box->axes[0], plane));
    reachY = absf(DOT_XYZ(box->axes[1], plane));
    reachZ = absf(DOT_XYZ(box->axes[2], plane));
    reach = reachX + reachY + reachZ;
    deep = absf(dist) - reach;
    if (deep > 0.0f)
        goto none;
    if (deep > most) {
        most = deep;
        best = &plane;
        flip = dist < 0.0f;
        axis = 1;
    }
    if (flip && !twoSided) {
        plane.x = 0.0f - plane.x;
        plane.y = 0.0f - plane.y;
        plane.z = 0.0f - plane.z;
        plane.w = 0.0f - plane.w;
        for (i = 1; i < num; i++) {
            sub_12D80(&corners[i].x, vertices, origin, packed, index[num - i]);
        }
        flip = 0;
    } else {
        for (i = 1; i < num; i++) {
            faceVertex(&corners[i], vertices, origin, packed, index[i]);
        }
    }


#define TRY_AXIS(k, length, dot) \
    { \
        float lo, hi, a, b, m; \
        int n; \
        Vec3 d; \
        d.x = corners[0].x - box->centre.x; \
        d.y = corners[0].y - box->centre.y; \
        d.z = corners[0].z - box->centre.z; \
        lo = dot(box->sides[3 + k], d); \
        hi = lo; \
        for (n = 1; n < num; n++) { \
            Vec3 to; \
            float at; \
            to.x = corners[n].x - box->centre.x; \
            to.y = corners[n].y - box->centre.y; \
            to.z = corners[n].z - box->centre.z; \
            at = dot(box->sides[3 + k], to); \
            lo = lo < at ? lo : at; \
            hi = hi > at ? hi : at; \
        } \
        if (lo > length || 0.0f - length > hi) \
            goto none; \
        a = lo - length; \
        b = 0.0f - length - hi; \
        m = a > b ? a : b; \
        if (m > most) { \
            most = m; \
            best = &box->sides[3 + k]; \
            flip = b > a; \
            axis = 2 + k; \
        } \
    }
    TRY_AXIS(0, box->half.x, ADD_XZY)
    TRY_AXIS(1, box->half.y, ADD_YZX)
    TRY_AXIS(2, box->half.z, ADD_XZY)
#undef TRY_AXIS

    if (axis == 0)
        goto none;
    if (axis == 1) {
        Vec4 side;
        int behind[8];
        int numBehind = 0;
        Vec4 *planes = (Vec4 *)((char *)corners + 2048);
        Vec3 *last;
        if (flip) {
            side.x = 0.0f - best->x;
            side.y = 0.0f - best->y;
            side.z = 0.0f - best->z;
            side.w = 0.0f - best->w;
        } else {
            side.x = best->x;
            side.y = best->y;
            side.z = best->z;
            side.w = best->w;
        }
        for (i = 0; i < 8; i++) {
            Vec3 *p = &box->corners[i];
            if (DOT_XYZ(*p, side) + side.w < 0.0f) {
                behind[i] = 1;
                numBehind++;
            } else {
                behind[i] = 0;
            }
        }
        if (numBehind) {
            last = &corners[num - 1];
            for (i = 0; i < num; i++) {
                Vec3 up;
                up.x = last->x + side.x;
                up.y = last->y + side.y;
                up.z = last->z + side.z;
                planeThrough(&planes[i], last, &up, &corners[i]);
                last = &corners[i];
            }
            for (i = 0; i < 8; i++) {
                if (behind[i]) {
                    Vec3 a, b;
                    a.x = box->corners[i].x;
                    a.y = box->corners[i].y;
                    a.z = box->corners[i].z;
                    for (j = 0; j < 3; j++) {
                        b.x = box->corners[dword_4D1860[i][j]].x;
                        b.y = box->corners[dword_4D1860[i][j]].y;
                        b.z = box->corners[dword_4D1860[i][j]].z;
                        if (clipLine(&a, &b, planes, num)) {
                            count = sub_4C450(max, points, depths, &a, &side, count, 0);
                            count = sub_4C450(max, points, depths, &b, &side, count, 0);
                        }
                    }
                }
            }
            if (count) {
                normal->x = side.x;
                normal->y = side.y;
                normal->z = side.z;
            }
        }
    } else {
        Polygon cut[2], *in = &cut[0], *out = &cut[1];     /* one array: a guess, the two lie side by side in the original */
        cut[0].points = corners;
        cut[0].count = face->numCorners;
        cut[1].points = corners + 170;
        cut[1].count = 0;
        for (i = 0; i < 6; i++) {
            if (!in->count)
                break;
            if (sub_4B7E0(out, &box->sides[i], in)) {
                Polygon *swap = out;
                out = in;
                in = swap;
            }
        }
        if (in->count > 0) {
            Vec4 side;
            Vec3 *p = in->points;
            if (!flip) {
                side.x = 0.0f - best->x;
                side.y = 0.0f - best->y;
                side.z = 0.0f - best->z;
                side.w = (&box->half.x)[axis - 2] * 2.0f - best->w;
            } else {
                side.x = best->x;
                side.y = best->y;
                side.z = best->z;
                side.w = best->w;
            }
            for (i = 0; i < in->count; i++)
                count = sub_4C450(max, points, depths, &p[i], &side, count, 1);
            normal->x = side.x;
            normal->y = side.y;
            normal->z = side.z;
        }
    }
    sub_3D6B0(corners);
    return count;
none:
    sub_3D6B0(corners);
    return 0;
}

static __forceinline void paneCorner(Vec3 *out, Pane *pane, int index)
{
    Vec3 *p = &pane->v[index].pos;

    out->x = p->x;
    out->y = p->y;
    out->z = p->z;
}

/* a turned box against a piece of glass: up to max points, how deep each is and the direction */
/* NONMATCHING: the same as in 0x4C560, 354 instructions, 206 without registers and slots; cut lies in the original's four words; the distance of the middle, the three axes and the lines against the planes add as in the original.
   The w of two of the five planes does not: pass 2 of the unrolled loop (0x4F3C6) is (x + z) + y in the original, (x + y) + z here; pass 3 (0x4F494) is (x + y) + z there, (x + z) + y here.
   Of 1,000 made-up valid records 80 differ: 60 only in the page of planes, 20 by 6e-5 at most in a point or depth; once in 1,400 others ours had four points of contact and the original five.
   Known deviation (docs/KNOWN_DEVIATIONS.md)
   Differential test: INCOMPLETE (instruction limit, at most 27% of the code executed), 13, 13 and 28 runs the same with seeds 1, 77 and 5303 */
int sub_4E2F0(TurnedBox *box, Vec4 *points, float *depths, Vec3 *normal, int max, int stride, Pane *pane)
{
    Vec3 *corners = sub_3D6E0(1);
    int num = pane->numCorners;
    int count = 0;
    Vec4 *best = 0;
    int axis, flip;
    float most;
    Vec4 plane;
    float dist, deep, reach;
    float reachX, reachY, reachZ;   /* half the length of the box along the direction of the plane, by its axes */
    int i, j;

    corners[0].x = pane->v[0].pos.x;
    corners[0].y = pane->v[0].pos.y;
    corners[0].z = pane->v[0].pos.z;
    plane.x = pane->normal.x;
    plane.y = pane->normal.y;
    plane.z = pane->normal.z;
    plane.w = 0.0f - DOT_XYZ(corners[0], plane);
    most = -3.4028235e38f;
    axis = 0;
    flip = 0;
    dist = ADD_XYZ(box->centre, plane) + plane.w;
    reachX = absf(DOT_XYZ(box->axes[0], plane));
    reachY = absf(DOT_XYZ(box->axes[1], plane));
    reachZ = absf(DOT_XYZ(box->axes[2], plane));
    reach = reachX + reachY + reachZ;
    deep = absf(dist) - reach;
    if (deep > 0.0f) {
        sub_3D6B0(corners);
        return 0;
    }
    if (deep > most) {
        most = deep;
        best = &plane;
        flip = dist < 0.0f;
        axis = 1;
    }
    if (flip) {
        plane.x = 0.0f - plane.x;
        plane.y = 0.0f - plane.y;
        plane.z = 0.0f - plane.z;
        plane.w = 0.0f - plane.w;
        for (i = 1; i < num; i++) {
            paneCorner(&corners[i], pane, num - i);
        }
        flip = 0;
    } else {
        for (i = 1; i < num; i++) {
            paneCorner(&corners[i], pane, i);
        }
    }


#define TRY_AXIS(k, length, dot) \
    { \
        float lo, hi, a, b, m; \
        int n; \
        Vec3 d; \
        d.x = corners[0].x - box->centre.x; \
        d.y = corners[0].y - box->centre.y; \
        d.z = corners[0].z - box->centre.z; \
        lo = dot(box->sides[3 + k], d); \
        hi = lo; \
        for (n = 1; n < num; n++) { \
            Vec3 to; \
            to.x = corners[n].x - box->centre.x; \
            to.y = corners[n].y - box->centre.y; \
            to.z = corners[n].z - box->centre.z; \
            lo = MIN(lo, dot(box->sides[3 + k], to)); \
            hi = MAX(hi, dot(box->sides[3 + k], to)); \
        } \
        if (lo > length || 0.0f - length > hi) \
            goto none; \
        a = lo - length; \
        b = 0.0f - length - hi; \
        m = a > b ? a : b; \
        if (m > most) { \
            most = m; \
            best = &box->sides[3 + k]; \
            flip = b > a; \
            axis = 2 + k; \
        } \
    }
    TRY_AXIS(0, box->half.x, ADD_XYZ)
    TRY_AXIS(1, box->half.y, ADD_XZY)
    TRY_AXIS(2, box->half.z, ADD_YZX)
#undef TRY_AXIS

    if (axis == 0)
        goto none;
    if (axis == 1) {
        Vec4 side;
        int behind[8];
        int numBehind = 0;
        Vec4 *planes = (Vec4 *)((char *)corners + 2048);
        Vec3 *last;
        if (flip) {
            side.x = 0.0f - best->x;
            side.y = 0.0f - best->y;
            side.z = 0.0f - best->z;
            side.w = 0.0f - best->w;
        } else {
            side.x = best->x;
            side.y = best->y;
            side.z = best->z;
            side.w = best->w;
        }
        for (i = 0; i < 8; i++) {
            if (DOT_XYZ(box->corners[i], side) + side.w < 0.0f) {
                behind[i] = 1;
                numBehind++;
            } else {
                behind[i] = 0;
            }
        }
        if (numBehind) {
            last = &corners[num - 1];
            for (i = 0; i < num; i++) {
                Vec3 up;
                up.x = last->x + side.x;
                up.y = last->y + side.y;
                up.z = last->z + side.z;
                planeThrough(&planes[i], last, &up, &corners[i]);
                last = &corners[i];
            }
            for (i = 0; i < 8; i++) {
                if (behind[i]) {
                    Vec3 a, b;
                    a.x = box->corners[i].x;
                    a.y = box->corners[i].y;
                    a.z = box->corners[i].z;
                    for (j = 0; j < 3; j++) {
                        b.x = box->corners[dword_4D18C0[i][j]].x;
                        b.y = box->corners[dword_4D18C0[i][j]].y;
                        b.z = box->corners[dword_4D18C0[i][j]].z;
                        if (clipLine(&a, &b, planes, num)) {
                            count = sub_4C450(max, points, depths, &a, &side, count, 0);
                            count = sub_4C450(max, points, depths, &b, &side, count, 0);
                        }
                    }
                }
            }
            if (count) {
                normal->x = side.x;
                normal->y = side.y;
                normal->z = side.z;
            }
        }
    } else {
        Polygon cut[2], *in = &cut[0], *out = &cut[1];     /* one array: a guess, the two lie side by side in the original */
        cut[0].points = corners;
        cut[0].count = pane->numCorners;
        cut[1].points = corners + 170;
        cut[1].count = 0;
        for (i = 0; i < 6; i++) {
            if (!in->count)
                break;
            if (sub_4B7E0(out, &box->sides[i], in)) {
                Polygon *swap = out;
                out = in;
                in = swap;
            }
        }
        if (in->count > 0) {
            Vec4 side;
            Vec3 *p = in->points;
            if (!flip) {
                side.x = 0.0f - best->x;
                side.y = 0.0f - best->y;
                side.z = 0.0f - best->z;
                side.w = (&box->half.x)[axis - 2] * 2.0f - best->w;
            } else {
                side.x = best->x;
                side.y = best->y;
                side.z = best->z;
                side.w = best->w;
            }
            for (i = 0; i < in->count; i++)
                count = sub_4C450(max, points, depths, &p[i], &side, count, 1);
            normal->x = side.x;
            normal->y = side.y;
            normal->z = side.z;
        }
    }
    sub_3D6B0(corners);
    return count;
none:
    sub_3D6B0(corners);
    return 0;
}
