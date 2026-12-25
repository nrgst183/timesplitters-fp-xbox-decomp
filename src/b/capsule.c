/* 0x4FE00-0x55D19: balls against boxes, and capsules and what they touch, a line with a radius: size.x is the radius, size.y half the length with both ends; the line lies along the y axis of the matrix */
#include <math.h>
#include <string.h>
#include "types.h"
#include "cpu.h"
#include "maths.h"
#include "capsule.h"
#include "rooms.h"
#include "draw.h"
#include "system.h"
#include "boxes.h"


static __forceinline float absf(float f)
{
    int bits = *(int *)&f & 0x7FFFFFFF;
    return *(float *)&bits;
}

static __inline void capsuleEnd(Vec3 *out, Vec3 *at, float *matrix, float way)
{
    out->x = matrix[4] * way + at->x;
    out->y = matrix[5] * way + at->y;
    out->z = matrix[6] * way + at->z;
}

/* a ball against a box with half the size `half`: the point where they touch, the direction from there and how far apart they are (negative). With the
   middle of the ball inside the box, the nearest side */
int sub_4FE00(Vec3 *pos, float radius, Vec3 *at, Vec3 *half, float *matrix, Vec3 *point, Vec3 *normal, float *depth)
{
    Vec3 d;
    float in[3];
    Vec3 v;
    float l;
    int outside = 0, i;

    d.x = pos->x - at->x;
    d.y = pos->y - at->y;
    d.z = pos->z - at->z;
    in[0] = matrix[0] * d.x + matrix[1] * d.y + matrix[2] * d.z;
    in[1] = matrix[4] * d.x + matrix[5] * d.y + matrix[6] * d.z;
    in[2] = matrix[8] * d.x + matrix[9] * d.y + matrix[10] * d.z;
    if (in[0] < 0.0f - half->x) {
        in[0] = 0.0f - half->x;
        outside = 1;
    } else if (in[0] > half->x) {
        in[0] = half->x;
        outside = 1;
    }
    if (in[1] < 0.0f - half->y) {
        in[1] = 0.0f - half->y;
        outside = 1;
    } else if (in[1] > half->y) {
        in[1] = half->y;
        outside = 1;
    }
    if (in[2] < 0.0f - half->z) {
        in[2] = 0.0f - half->z;
        outside = 1;
    } else if (in[2] > half->z) {
        in[2] = half->z;
        outside = 1;
    }
    if (!outside) {
        int axis = 0;
        float most = absf(in[0]);
        for (i = 1; i < 3; i++) {
            float a = absf(in[i]);
            if (a > most) {
                most = a;
                axis = i;
            }
        }
        point->x = pos->x;
        point->y = pos->y;
        point->z = pos->z;
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = 0.0f;
        (&v.x)[axis] = in[axis] > 0.0f ? 1.0f : -1.0f;
        matTransformPoint(matrix, &v);
        normal->x = v.x;
        normal->y = v.y;
        normal->z = v.z;
        *depth = 0.0f - ((&half->x)[axis] - most + radius);
        return 1;
    } else {
        Vec3 way;
        float inv;
        v.x = in[0];
        v.y = in[1];
        v.z = in[2];
        matTransformPoint(matrix, &v);
        way.x = d.x - v.x;
        way.y = d.y - v.y;
        way.z = d.z - v.z;
        l = way.x * way.x + way.y * way.y + way.z * way.z;
        if (radius * radius - l < 0.0f)
            return 0;
        point->x = at->x + v.x;
        point->y = at->y + v.y;
        point->z = at->z + v.z;
        l = ((float)sqrt(l));
        inv = 1.0f / l;
        normal->x = inv * way.x;
        normal->y = inv * way.y;
        normal->z = inv * way.z;
        *depth = l - radius;
        return 1;
    }
}

/* cuts a quadrilateral with a rectangle round the middle, half[2] in size: the corners that are left (at most 8). One side of the rectangle after the other;
   q and r are the polygon before and after the cut */
static int sub_4BA10(float *half, float *corners, float *out)
{
    float buffer[16];
    int nq = 4, nr;
    float *q = corners;
    float *r = out;
    int dir, sign, i;

    for (dir = 0; dir <= 1; dir++) {
        for (sign = -1; sign <= 1; sign += 2) {
            float *pq = q;
            float *pr = r;
            nr = 0;
            for (i = nq; i > 0; i--) {
                float *next;
                if (sign * pq[dir] < half[dir]) {
                    pr[0] = pq[0];
                    pr[1] = pq[1];
                    pr += 2;
                    nr++;
                    if (nr & 8) {
                        q = r;
                        goto done;
                    }
                }
                next = i > 1 ? pq + 2 : q;
                if ((sign * pq[dir] < half[dir]) ^ (sign * next[dir] < half[dir])) {
                    pr[1 - dir] = pq[1 - dir] + (next[1 - dir] - pq[1 - dir]) / (next[dir] - pq[dir]) * (sign * half[dir] - pq[dir]);
                    pr[dir] = sign * half[dir];
                    pr += 2;
                    nr++;
                    if (nr & 8) {
                        q = r;
                        goto done;
                    }
                }
                pq += 2;
            }
            q = r;
            r = q == out ? buffer : out;
            nq = nr;
        }
    }
done:
    if (q != out)
        memcpy(out, q, nr * 2 * sizeof(float));
    return nr;
}

/* picks max of num corners of a polygon, spread evenly round its centre, beginning with number `first`: their numbers */
void sub_50170(int num, float *p, int max, int first, int *out)
{
    int i, j;
    float a, cx, cy, q;
    float angle[8];
    int left[8];

    if (num == 1) {
        cx = p[0];
        cy = p[1];
    } else if (num == 2) {
        cx = 0.5f * (p[0] + p[2]);
        cy = 0.5f * (p[1] + p[3]);
    } else {
        a = 0.0f;
        cx = 0.0f;
        cy = 0.0f;
        for (i = 0; i < num - 1; i++) {
            q = p[i * 2] * p[i * 2 + 3] - p[i * 2 + 2] * p[i * 2 + 1];
            a += q;
            cx += q * (p[i * 2] + p[i * 2 + 2]);
            cy += q * (p[i * 2 + 1] + p[i * 2 + 3]);
        }
        q = p[num * 2 - 2] * p[1] - p[0] * p[num * 2 - 1];
        a = (1.0f / (3.0f * (a + q)));
        cx = a * (cx + (q * (p[num * 2 - 2] + p[0])));
        cy = a * (cy + (q * (p[num * 2 - 1] + p[1])));
    }
    for (i = 0; i < num; i++)
        angle[i] = (float)atan2(p[i * 2 + 1] - cy, p[i * 2] - cx);
    for (i = 0; i < num; i++)
        left[i] = 1;
    left[first] = 0;
    out[0] = first;
    out++;
    for (j = 1; j < max; j++) {
        float best = 1000000000.0f, diff;
        a = (float)j * (6.2831855f / max) + angle[first];
        if (a > 3.1415927f)
            a -= 6.2831855f;
        for (i = 0; i < num; i++) {
            if (left[i]) {
                diff = absf(angle[i] - a);
                if (diff > 3.1415927f)
                    diff = 6.2831855f - diff;
                if (diff < best) {
                    best = diff;
                    *out = i;
                }
            }
        }
        left[*out] = 0;
        out++;
    }
}

/* where two lines come closest, as distances along their directions (length 1) */
static __inline void closestOnLines(Vec3 *pa, Vec3 *ua, Vec3 *pb, Vec3 *ub, float *alpha, float *beta)
{
    Vec3 p;
    float uaub, q1, q2, d;
    p.x = pb->x - pa->x;
    p.y = pb->y - pa->y;
    p.z = pb->z - pa->z;
    uaub = ua->x * ub->x + ua->y * ub->y + ua->z * ub->z;
    q1 = ua->x * p.x + ua->y * p.y + ua->z * p.z;
    q2 = 0.0f - (ub->x * p.x + ub->y * p.y + ub->z * p.z);
    d = 1.0f - uaub * uaub;
    if (d <= 0.0f) {
        *alpha = 0.0f;
        *beta = 0.0f;
    } else {
        d = 1.0f / d;
        *alpha = (q1 + uaub * q2) * d;
        *beta = (uaub * q1 + q2) * d;
    }
}

#define DOT(a, b) (((a)[0] * (b)[0]) + ((a)[1] * (b)[1]) + ((a)[2] * (b)[2]))
/* the same in the order in which the original adds the three products; the last bit moves the points of contact */
#define ADD_012(a, b) ((((a)[0] * (b)[0]) + ((a)[1] * (b)[1])) + ((a)[2] * (b)[2]))
#define ADD_021(a, b) ((((a)[0] * (b)[0]) + ((a)[2] * (b)[2])) + ((a)[1] * (b)[1]))
#define ADD_120(a, b) ((((a)[1] * (b)[1]) + ((a)[2] * (b)[2])) + ((a)[0] * (b)[0]))
#define DOTV(m, v) (((m)[0] * v.x) + ((m)[1] * v.y) + ((m)[2] * v.z))

/* an axis of one of the boxes; the axis with the least overlap so far is kept */
#define SIDE(expr1, expr2, axis, number) \
    s2 = absf(expr1) - (expr2); \
    if (s2 > 0.0f) \
        return 0; \
    if (s2 > s) { \
        s = s2; \
        normalR = axis; \
        invert = (expr1) < 0.0f; \
        code = number; \
    }

/* an axis at right angles to an edge of each box; it has to be better by 5%. The original has worked out all but expr2 in front of the first test */
#define EDGES(expr1, expr2, n1, n2, n3, number) { \
        float way = (expr1), x = (n1), y = (n2), z = (n3); \
        s2 = absf(way) - (expr2); \
        if (s2 > 0.0f) \
            return 0; \
        l = x * x + y * y + z * z; \
        if (l > 0.0f) { \
            l = (float)sqrt(l); \
            s2 /= l; \
            if (s2 * 1.05f > s) { \
                s = s2; \
                normalR = 0; \
                p.x = x / l; \
                p.y = y / l; \
                p.z = z / l; \
                invert = way < 0.0f; \
                code = number; \
            } \
        } \
    }

/* NONMATCHING: the order of the loads in the nine products at the start, and with them registers and stack slots, 322 instructions without registers and slots; the frame is 4 bytes smaller; constants, calls and
   stores agree. c1, c2 and the four m add in the order of the original: with DOT and DOTV their last bit differs and so does a point (seed 1, run 260).
   The three ADD macros are a stopgap: in copies where the compiler counts one step more in front of them, one DOT gives all six orders by itself.
   Differential test: SAME with seed 1 (360 runs, 94% of the code executed), INCOMPLETE with 77 and 5303 (89% executed, 360 runs the same each).
   With forced jumps and replaced callees some runs differ (4 of 139, 8 of 345, an earlier text differs in such runs, too): read to the end, no mistake: in all 12 the original
   reads the half sides at 5224C with an index that does not exist. At 519CA, 519E0 and 519F5 ours multiplies by the sign (1 or -1) in another order, which is exact;
   3,000 made-up valid records with the real callees: the same bit for bit */
/* two boxes, by the axes that can part them (15): the points where they touch, at most max, the direction and how far apart they are (negative) */
int sub_50630(Vec3 *p1, Vec3 *side1, float *r1, Vec3 *p2, Vec3 *side2, float *r2, Vec3 *points, Vec3 *normal, float *depths, int max, int stride)
{
    Vec3 p, pp;
    float *normalR = 0;
    float A[3], B[3];
    float R11, R12, R13, R21, R22, R23, R31, R32, R33;
    float Q11, Q12, Q13, Q21, Q22, Q23, Q31, Q32, Q33;
    float s, s2, l;
    int i, j, invert, code;
    float *Ra, *Rb, *Sa, *Sb;
    Vec3 *pa, *pb;
    Vec3 normal2, nr, anr, centre;
    int lanr, a1, a2, codeN, code1, code2;
    float quad[8], rect[2], ret[16], point[24], dep[8];
    float c1, c2, m11, m12, m21, m22, det;
    int n, num = 0;

    p.x = p2->x - p1->x;
    p.y = p2->y - p1->y;
    p.z = p2->z - p1->z;
    pp.x = p.x;
    pp.y = p.y;
    pp.z = p.z;
    matInvRotateVec(r1, &pp.x);
    A[0] = side1->x;
    A[1] = side1->y;
    A[2] = side1->z;
    B[0] = side2->x;
    B[1] = side2->y;
    B[2] = side2->z;
    R11 = DOT(r1, r2);
    R12 = DOT(r1, r2 + 4);
    R13 = DOT(r1, r2 + 8);
    R21 = DOT(r1 + 4, r2);
    R22 = DOT(r1 + 4, r2 + 4);
    R23 = DOT(r1 + 4, r2 + 8);
    R31 = DOT(r1 + 8, r2);
    R32 = DOT(r1 + 8, r2 + 4);
    R33 = DOT(r1 + 8, r2 + 8);
    Q11 = absf(R11);
    Q12 = absf(R12);
    Q13 = absf(R13);
    Q21 = absf(R21);
    Q22 = absf(R22);
    Q23 = absf(R23);
    Q31 = absf(R31);
    Q32 = absf(R32);
    Q33 = absf(R33);
    s = -3.4028235e38f;
    invert = 0;
    code = 0;

    SIDE(pp.x, A[0] + (B[0] * Q11) + (B[1] * Q12) + (B[2] * Q13), r1, 1)
    SIDE(pp.y, A[1] + (B[0] * Q21) + (B[1] * Q22) + (B[2] * Q23), r1 + 4, 2)
    SIDE(pp.z, A[2] + (B[0] * Q31) + (B[1] * Q32) + (B[2] * Q33), r1 + 8, 3)
    SIDE(DOTV(r2, p), (A[0] * Q11) + (A[1] * Q21) + (A[2] * Q31) + B[0], r2, 4)
    SIDE(DOTV(r2 + 4, p), (A[0] * Q12) + (A[1] * Q22) + (A[2] * Q32) + B[1], r2 + 4, 5)
    SIDE(DOTV(r2 + 8, p), (A[0] * Q13) + (A[1] * Q23) + (A[2] * Q33) + B[2], r2 + 8, 6)
    EDGES((pp.z * R21) - (pp.y * R31), (A[1] * Q31) + (A[2] * Q21) + (B[1] * Q13) + (B[2] * Q12), 0.0f, 0.0f - R31, R21, 7)
    EDGES((pp.z * R22) - (pp.y * R32), (A[1] * Q32) + (A[2] * Q22) + (B[0] * Q13) + (B[2] * Q11), 0.0f, 0.0f - R32, R22, 8)
    EDGES((pp.z * R23) - (pp.y * R33), (A[1] * Q33) + (A[2] * Q23) + (B[0] * Q12) + (B[1] * Q11), 0.0f, 0.0f - R33, R23, 9)
    EDGES((pp.x * R31) - (pp.z * R11), (A[0] * Q31) + (A[2] * Q11) + (B[1] * Q23) + (B[2] * Q22), R31, 0.0f, 0.0f - R11, 10)
    EDGES((pp.x * R32) - (pp.z * R12), (A[0] * Q32) + (A[2] * Q12) + (B[0] * Q23) + (B[2] * Q21), R32, 0.0f, 0.0f - R12, 11)
    EDGES((pp.x * R33) - (pp.z * R13), (A[0] * Q33) + (A[2] * Q13) + (B[0] * Q22) + (B[1] * Q21), R33, 0.0f, 0.0f - R13, 12)
    EDGES((pp.y * R11) - (pp.x * R21), (A[0] * Q21) + (A[1] * Q11) + (B[1] * Q33) + (B[2] * Q32), 0.0f - R21, R11, 0.0f, 13)
    EDGES((pp.y * R12) - (pp.x * R22), (A[0] * Q22) + (A[1] * Q12) + (B[0] * Q33) + (B[2] * Q31), 0.0f - R22, R12, 0.0f, 14)
    EDGES((pp.y * R13) - (pp.x * R23), (A[0] * Q23) + (A[1] * Q13) + (B[0] * Q32) + (B[1] * Q31), 0.0f - R23, R13, 0.0f, 15)
    if (!code)
        return 0;
    if (normalR) {
        normal->x = normalR[0];
        normal->y = normalR[1];
        normal->z = normalR[2];
    } else {
        normal->x = p.x;
        normal->y = p.y;
        normal->z = p.z;
        matRotateVec(r1, normal);
    }
    if (invert) {
        normal->x = 0.0f - normal->x;
        normal->y = 0.0f - normal->y;
        normal->z = 0.0f - normal->z;
    }
    *depths = s;

    if (code > 6) {
        /* two edges: the point in the middle between them */
        Vec3 onA, onB, ua, ub;
        float sign, alpha, beta;
        for (i = 0; i < 3; i++)
            (&onA.x)[i] = (&p1->x)[i];
        for (j = 0; j < 3; j++) {
            sign = DOT(&normal->x, r1 + j * 4) > 0.0f ? 1.0f : -1.0f;
            for (i = 0; i < 3; i++)
                (&onA.x)[i] += sign * r1[j * 4 + i] * A[j];
        }
        for (i = 0; i < 3; i++)
            (&onB.x)[i] = (&p2->x)[i];
        for (j = 0; j < 3; j++) {
            sign = DOT(&normal->x, r2 + j * 4) > 0.0f ? -1.0f : 1.0f;
            for (i = 0; i < 3; i++)
                (&onB.x)[i] += B[j] * r2[j * 4 + i] * sign;
        }
        for (i = 0; i < 3; i++)
            (&ua.x)[i] = r1[(code - 7) / 3 * 4 + i];
        for (i = 0; i < 3; i++)
            (&ub.x)[i] = r2[(code - 7) % 3 * 4 + i];
        closestOnLines(&onA, &ua, &onB, &ub, &alpha, &beta);
        for (i = 0; i < 3; i++)
            (&onA.x)[i] += (&ua.x)[i] * alpha;
        for (i = 0; i < 3; i++)
            (&onB.x)[i] += (&ub.x)[i] * beta;
        for (i = 0; i < 3; i++)
            (&points->x)[i] = 0.5f * ((&onA.x)[i] + (&onB.x)[i]);
        return 1;
    }

    /* a side: the nearest side of the other box, cut off at the edges of this one. a is the box the side belongs to */
    if (code <= 3) {
        Ra = r1;
        Rb = r2;
        pa = p1;
        pb = p2;
        Sa = A;
        Sb = B;
        normal2.x = normal->x;
        normal2.y = normal->y;
        normal2.z = normal->z;
    } else {
        Ra = r2;
        Rb = r1;
        pa = p2;
        pb = p1;
        Sa = B;
        Sb = A;
        normal2.x = 0.0f - normal->x;
        normal2.y = 0.0f - normal->y;
        normal2.z = 0.0f - normal->z;
    }
    nr.x = normal2.x;
    nr.y = normal2.y;
    nr.z = normal2.z;
    matInvRotateVec(Rb, &nr.x);
    anr.x = absf(nr.x);
    anr.y = absf(nr.y);
    anr.z = absf(nr.z);
    if (anr.y > anr.x) {
        if (anr.y > anr.z) {
            a1 = 0;
            lanr = 1;
            a2 = 2;
        } else {
            a1 = 0;
            a2 = 1;
            lanr = 2;
        }
    } else {
        if (anr.x > anr.z) {
            lanr = 0;
            a1 = 1;
            a2 = 2;
        } else {
            a1 = 0;
            a2 = 1;
            lanr = 2;
        }
    }
    if ((&nr.x)[lanr] < 0.0f) {
        for (i = 0; i < 3; i++)
            (&centre.x)[i] = ((&pb->x)[i] - (&pa->x)[i]) + (Sb[lanr] * Rb[lanr * 4 + i]);
    } else {
        for (i = 0; i < 3; i++)
            (&centre.x)[i] = ((&pb->x)[i] - (&pa->x)[i]) - (Sb[lanr] * Rb[lanr * 4 + i]);
    }
    if (code <= 3)
        codeN = code - 1;
    else
        codeN = code - 4;
    if (codeN == 0) {
        code1 = 1;
        code2 = 2;
    } else if (codeN == 1) {
        code1 = 0;
        code2 = 2;
    } else {
        code1 = 0;
        code2 = 1;
    }
    c1 = ADD_012(Ra + code1 * 4, &centre.x);
    c2 = ADD_021(Ra + code2 * 4, &centre.x);
    m11 = ADD_012(Ra + code1 * 4, Rb + a1 * 4);
    m12 = ADD_012(Ra + code1 * 4, Rb + a2 * 4);
    m21 = ADD_021(Ra + code2 * 4, Rb + a1 * 4);
    m22 = ADD_120(Ra + code2 * 4, Rb + a2 * 4);
    {
        float k1 = m11 * Sb[a1];
        float k2 = m21 * Sb[a1];
        float k3 = m12 * Sb[a2];
        float k4 = m22 * Sb[a2];
        quad[0] = c1 - k1 - k3;
        quad[1] = c2 - k2 - k4;
        quad[2] = c1 - k1 + k3;
        quad[3] = c2 - k2 + k4;
        quad[4] = c1 + k1 + k3;
        quad[5] = c2 + k2 + k4;
        quad[6] = c1 + k1 - k3;
        quad[7] = c2 + k2 - k4;
    }
    rect[0] = Sa[code1];
    rect[1] = Sa[code2];
    n = sub_4BA10(rect, quad, ret);
    if (n < 1)
        return 0;
    det = 1.0f / (m11 * m22 - m12 * m21);
    m11 *= det;
    m12 *= det;
    m21 *= det;
    m22 *= det;
    for (j = 0; j < n; j++) {
        float k1 = m22 * (ret[j * 2] - c1) - m12 * (ret[j * 2 + 1] - c2);
        float k2 = m11 * (ret[j * 2 + 1] - c2) - m21 * (ret[j * 2] - c1);
        for (i = 0; i < 3; i++)
            point[num * 3 + i] = (&centre.x)[i] + k1 * Rb[a1 * 4 + i] + k2 * Rb[a2 * 4 + i];
        dep[num] = Sa[codeN] - DOTV(point + num * 3, normal2);
        if (dep[num] >= 0.0f) {
            ret[num * 2] = ret[j * 2];
            ret[num * 2 + 1] = ret[j * 2 + 1];
            num++;
        }
    }
    if (num < 1)
        return 0;
    if (max > num)
        max = num;
    if (max < 1)
        max = 1;
    if (num <= max) {
        for (j = 0; j < num; j++) {
            float *out = (float *)points + stride * j;
            for (i = 0; i < 3; i++)
                out[i] = point[j * 3 + i] + (&pa->x)[i];
            depths[j] = 0.0f - dep[j];
        }
    } else {
        /* too many: the deepest and others round it */
        int picked[8];
        int deepest = 0;
        float most = dep[0];
        for (i = 1; i < num; i++) {
            if (dep[i] > most) {
                most = dep[i];
                deepest = i;
            }
        }
        sub_50170(num, ret, max, deepest, picked);
        for (j = 0; j < max; j++) {
            float *out = (float *)points + stride * j;
            for (i = 0; i < 3; i++)
                out[i] = point[picked[j] * 3 + i] + (&pa->x)[i];
            depths[j] = 0.0f - dep[picked[j]];
        }
        num = max;
    }
    return num;
}

#undef DOT
#undef DOTV
#undef SIDE
#undef EDGES

/* a ball against a capsule: the point where they touch, the direction from there and how far apart they are (negative) */
int sub_52550(Vec3 *pos, float radius, Vec3 *at, Vec3 *size, float *matrix, Vec3 *point, Vec3 *normal, float *depth)
{
    Vec3 a, b, closest;
    float x, y, z, l, d, half;

    half = size->y - size->x;
    a.x = matrix[4] * (half) + at->x;
    a.y = matrix[5] * (half) + at->y;
    a.z = matrix[6] * (half) + at->z;
    b.x = matrix[4] * (0.0f - half) + at->x;
    b.y = matrix[5] * (0.0f - half) + at->y;
    b.z = matrix[6] * (0.0f - half) + at->z;
    l = sub_49370(pos, &a, &b, &closest, 0);
    d = (size->x + radius) * (size->x + radius) - l;
    if (d < 0.0f)
        return 0;
    x = pos->x - closest.x;
    y = pos->y - closest.y;
    z = pos->z - closest.z;
    l = x * x + y * y + z * z;
    if (l < 0.00001f) {
        normal->x = matrix[4];
        normal->y = matrix[5];
        normal->z = matrix[6];
    } else if (l > 0.0000001f) {
        float inv = divSqrt(1.0f, l);
        normal->x = inv * x;
        normal->y = inv * y;
        normal->z = inv * z;
    }
    point->x = normal->x * size->x + closest.x;
    point->y = normal->y * size->x + closest.y;
    point->z = normal->z * size->x + closest.z;
    *depth = -(float)sqrt(d);
    return 1;
}

/* the same for two capsules: their lines go from p0 to p1 and from q0 to q1. The names decide which stack slot a vector gets */
int sub_52740(Vec3 *a, Vec3 *sizeA, float *matrixA, Vec3 *b, Vec3 *sizeB, float *matrixB, Vec3 *point, Vec3 *normal, float *depth)
{
    Vec3 nearB, nearA, q1, q0, p1, p0;
    float half = sizeA->y - sizeA->x, half2;
    float x, y, z, l, d;

    p0.x = matrixA[4] * half + a->x;
    p0.y = matrixA[5] * half + a->y;
    p0.z = matrixA[6] * half + a->z;
    p1.x = matrixA[4] * (0.0f - half) + a->x;
    p1.y = matrixA[5] * (0.0f - half) + a->y;
    p1.z = matrixA[6] * (0.0f - half) + a->z;
    half2 = sizeB->y - sizeB->x;
    q0.x = matrixB[4] * half2 + b->x;
    q0.y = matrixB[5] * half2 + b->y;
    q0.z = matrixB[6] * half2 + b->z;
    q1.x = matrixB[4] * (0.0f - half2) + b->x;
    q1.y = matrixB[5] * (0.0f - half2) + b->y;
    q1.z = matrixB[6] * (0.0f - half2) + b->z;
    d = sub_494E0(&p0, &p1, &q0, &q1, &nearA, &nearB);
    if ((sizeB->x + sizeA->x) * (sizeB->x + sizeA->x) - d < 0.0f)
        return 0;
    x = nearB.x - nearA.x;
    y = nearB.y - nearA.y;
    z = nearB.z - nearA.z;
    l = x * x + y * y + z * z;
    if (l < 0.00001f) {
        normal->x = matrixA[4];
        normal->y = matrixA[5];
        normal->z = matrixA[6];
    } else if (l > 0.0000001f) {
        float inv = divSqrt(1.0f, l);
        normal->x = inv * x;
        normal->y = inv * y;
        normal->z = inv * z;
    }
    point->x = normal->x * sizeA->x + nearA.x;
    point->y = normal->y * sizeA->x + nearA.y;
    point->z = normal->z * sizeA->x + nearA.z;
    *depth = ((float)sqrt(d)) - (sizeB->x + sizeA->x);
    return 1;
}

/* the direction of d with length 1; nothing where d has no length */
static __inline void directionOf(Vec3 *out, Vec3 *d)
{
    float l = d->x * d->x + d->y * d->y + d->z * d->z;

    if (l > 0.0000001f) {
        float inv = divSqrt(1.0f, l);
        out->x = inv * d->x;
        out->y = inv * d->y;
        out->z = inv * d->z;
    }
}

/* an edge of a box against a capsule: the point where they touch, the direction from there and how far apart they are (negative). Parallel lines are divided
   by zero */
int sub_529D0(Vec3 *a, Vec3 *b, Vec3 *at, Vec3 *size, float *matrix, Vec3 *point, Vec3 *normal, float *depth)
{
    Vec3 u, v, w, c0, c1, q, d;
    float half = size->y - size->x;
    float square = size->x * size->x;
    float uu, uv, vv, uw, vw, det, sn, sd, tn, td, s, t, l;

    capsuleEnd(&c0, at, matrix, half);
    capsuleEnd(&c1, at, matrix, 0.0f - half);
    u.x = c1.x - c0.x;
    u.y = c1.y - c0.y;
    u.z = c1.z - c0.z;
    v.x = b->x - a->x;
    v.y = b->y - a->y;
    v.z = b->z - a->z;
    w.x = c0.x - a->x;
    w.y = c0.y - a->y;
    w.z = c0.z - a->z;
    uu = u.x * u.x + u.y * u.y + u.z * u.z;
    uv = u.x * v.x + u.y * v.y + u.z * v.z;
    vv = v.x * v.x + v.y * v.y + v.z * v.z;
    uw = u.x * w.x + u.y * w.y + u.z * w.z;
    vw = v.x * w.x + v.y * w.y + v.z * w.z;
    det = uu * vv - uv * uv;
    if (det <= 0.0f) {
        sn = 0.0f;
        tn = vw;
    } else {
        sn = uv * vw - vv * uw;
        tn = uu * vw - uv * uw;
    }
    sd = det;
    if (sn < 0.0f) {
        sn = 0.0f;
        tn = vw;
        td = vv;
    } else if (sn > det) {
        sn = det;
        tn = vw + uv;
        td = vv;
    } else {
        td = det;
    }
    if (tn < 0.0f) {
        tn = 0.0f;
        sn = 0.0f - uw;
        if (sn < 0.0f) {
            sn = 0.0f;
        } else if (sn > uu) {
            sn = det;
        } else {
            sd = uu;
        }
    } else if (tn > td) {
        tn = td;
        if (uv - uw < 0.0f) {
            sn = 0.0f;
        } else if (uv - uw > uu) {
            sn = det;
        } else {
            sn = uv - uw;
            sd = uu;
        }
    }
    s = sn / sd;
    t = tn / td;
    c0.x = s * u.x + c0.x;
    c0.y = s * u.y + c0.y;
    c0.z = s * u.z + c0.z;
    q.x = t * v.x + a->x;
    q.y = t * v.y + a->y;
    q.z = t * v.z + a->z;
    d.x = c0.x - q.x;
    d.y = c0.y - q.y;
    d.z = c0.z - q.z;
    l = d.x * d.x + d.y * d.y + d.z * d.z;
    if (square > l) {
        directionOf(normal, &d);
        point->x = c0.x - normal->x * size->x;
        point->y = c0.y - normal->y * size->x;
        point->z = c0.z - normal->z * size->x;
        *depth = -(size->x - (float)sqrt(l));
        return 1;
    }
    return 0;
}

static __inline void vecSet(Vec3 *v, float x, float y, float z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}

/* one more point found by the test before */
static __inline void addPoint(float *points, Vec3 *normal, float *depths, int count, int stride, Vec3 *found, Vec3 *way, float depth)
{
    vecSet((Vec3 *)(points + count * stride), found->x, found->y, found->z);
    vecSet(normal, way->x, way->y, way->z);
    depths[count] = depth;
}

#define ADD() \
    { \
        addPoint((float *)points, normal, depths, count, stride, &found, &way, depth); \
        count++; \
    }

/* from the middle of the box to one of its corners */
#define TO_CORNER(v, X, Y, Z) \
        v.x += boxMatrix[0] * X; \
        v.y += boxMatrix[1] * X; \
        v.z += boxMatrix[2] * X; \
        v.x += boxMatrix[4] * Y; \
        v.y += boxMatrix[5] * Y; \
        v.z += boxMatrix[6] * Y; \
        v.x += boxMatrix[8] * Z; \
        v.y += boxMatrix[9] * Z; \
        v.z += boxMatrix[10] * Z;

#define EDGE(x0, y0, z0, x1, y1, z1) \
    if (count < (unsigned int)max) { \
        vecSet(&a, boxAt->x, boxAt->y, boxAt->z); \
        vecSet(&b, boxAt->x, boxAt->y, boxAt->z); \
        TO_CORNER(a, x0, y0, z0) \
        TO_CORNER(b, x1, y1, z1) \
        if (sub_529D0(&a, &b, at, size, matrix, &found, &way, &depth)) \
            ADD() \
    }
#define X0 (0.0f - half->x)
#define Y0 (0.0f - half->y)
#define Z0 (0.0f - half->z)
#define X1 half->x
#define Y1 half->y
#define Z1 half->z

/* a box against a capsule: its twelve edges, then the two ends; how many points were found, at most max. The normal always goes to the first place */
/* NONMATCHING: one value kept on the stack in the first edge has another slot (that of `depth`), 2 of 1,420 instructions; differential
   test: SAME with seeds 1, 77 and 5303 (360 runs each, all of the code executed) */
int sub_52DE0(Vec3 *boxAt, Vec3 *half, float *boxMatrix, Vec3 *at, Vec3 *size, float *matrix, Vec3 *points, Vec3 *normal, float *depths, int max, int stride)
{
    unsigned int count = 0;
    float length = size->y - size->x;
    float depth;
    Vec3 a, b, found, way;

    EDGE(X0, Y0, Z0, X0, Y0, Z1)
    EDGE(X0, Y0, Z1, X1, Y0, Z1)
    EDGE(X1, Y0, Z1, X1, Y0, Z0)
    EDGE(X1, Y0, Z0, X0, Y0, Z0)
    EDGE(X0, Y1, Z0, X0, Y1, Z1)
    EDGE(X0, Y1, Z1, X1, Y1, Z1)
    EDGE(X1, Y1, Z1, X1, Y1, Z0)
    EDGE(X1, Y1, Z0, X0, Y1, Z0)
    EDGE(X0, Y0, Z0, X0, Y1, Z0)
    EDGE(X0, Y0, Z1, X0, Y1, Z1)
    EDGE(X1, Y0, Z1, X1, Y1, Z1)
    EDGE(X1, Y0, Z0, X1, Y1, Z0)
    if (count < (unsigned int)max) {
        capsuleEnd(&b, at, matrix, length);
        if (sub_4FE00(&b, size->x, boxAt, half, boxMatrix, &found, &way, &depth))
            ADD()
    }
    if (count < (unsigned int)max) {
        capsuleEnd(&b, at, matrix, 0.0f - length);
        if (sub_4FE00(&b, size->x, boxAt, half, boxMatrix, &found, &way, &depth))
            ADD()
    }
    return count;
}

#undef ADD
#undef TO_CORNER
#undef EDGE
#undef X0
#undef Y0
#undef Z0
#undef X1
#undef Y1
#undef Z1

/* puts a capsule into the world and works out its box */
void sub_54500(Capsule *out, Vec3 *at, Vec3 *size, float *matrix)
{
    float half, x, y, z;
    Vec3 axis[3];

    out->radius = size->x;
    half = size->y - size->x;
    capsuleEnd(&out->a, at, matrix, half);
    capsuleEnd(&out->b, at, matrix, 0.0f - half);
    axis[0].x = matrix[0] * size->x;
    axis[0].y = matrix[1] * size->x;
    axis[0].z = matrix[2] * size->x;
    axis[1].x = matrix[4] * size->y;
    axis[1].y = matrix[5] * size->y;
    axis[1].z = matrix[6] * size->y;
    axis[2].x = matrix[8] * size->x;
    axis[2].y = matrix[9] * size->x;
    axis[2].z = matrix[10] * size->x;
    x = absf(axis[0].x) + absf(axis[1].x) + absf(axis[2].x);
    y = absf(axis[0].y) + absf(axis[1].y) + absf(axis[2].y);
    z = absf(axis[0].z) + absf(axis[1].z) + absf(axis[2].z);
    out->min.x = at->x - x;
    out->min.y = at->y - y;
    out->min.z = at->z - z;
    out->max.x = at->x + x;
    out->max.y = at->y + y;
    out->max.z = at->z + z;
}

/* is a point in the plane of a piece of glass inside its corners? Two of the axes are looked at; prev: the last corner */
/* two vectors multiplied; the brackets are those of DOT */
#define DOT_XYZ(a, b) (((a).x * (b).x) + ((a).y * (b).y) + ((a).z * (b).z))

/* is a point over the inside of a flat polygon with num corners? Looks at each side, from the corner before to the next; pos is the place in a corner's record */
#define CHECK_INSIDE(at, before, next, pos) \
    inside = 1; \
    last = before; \
    for (i = 0; i < num; i++) { \
        float *p = &last->pos, *v = &(next)->pos; \
        if ((p[axis0] - v[axis0]) * ((&at.x)[axis1] - p[axis1]) + (v[axis1] - p[axis1]) * ((&at.x)[axis0] - p[axis0]) > 0.0f) { \
            inside = 0; \
            break; \
        } \
        last = next; \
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

static __forceinline float signOf(float f)
{
    int bits = (*(int *)&f & 0x80000000) | 0x3F800000;
    return *(float *)&bits;
}

/* a capsule against a face: its edges, then the two ends over the inside, then the place where the line goes through; how many points were found, at most max */
/* NONMATCHING: the two operands of three products at the start and of one product in the second inside test, 12 of 794 instructions; constants, calls and stores agree.
   Differential test: INCOMPLETE (instruction limit; 77, 87 and 62% of the code executed), 102, 200 and 56 runs the same, none different, with seeds 1, 77 and 5303 */
int sub_54730(Capsule *box, Vec4 *points, float *depths, Vec3 *normal, int twoSided, unsigned int max, int stride, void *vertices, PartFaces *faces, float *origin, int packed, Face *face)
{
    Vec3 *page = sub_3D6E0(1);  /* the normal, then the corners */
    unsigned int num = face->numCorners;
    Vec3 *plane = page, *corners = page + 1, *first, *last;
    signed char *index = faces->corners + face->corners;
    unsigned int count, i;
    int axis0, axis1, inside;
    float square, off, da, db;
    Vec3 u;

    plane->x = face->normal[0] * (1.0f / 127.0f);
    plane->y = face->normal[1] * (1.0f / 127.0f);
    plane->z = face->normal[2] * (1.0f / 127.0f);
    last = &corners[num - 1];
    faceVertex(last, vertices, origin, packed, index[num - 1]);
    off = ((plane->x * last->x) + (plane->y * last->y)) + (plane->z * last->z);
    da = (((plane->x * box->a.x) + (plane->z * box->a.z)) + (plane->y * box->a.y)) - off;
    /* the original adds y last here */
    db = (((plane->x * box->b.x) + (plane->z * box->b.z)) + (plane->y * box->b.y)) - off;
    if ((da > box->radius && db > box->radius) || (da < 0.0f && db < 0.0f)) {
        sub_3D6B0(page);
        return 0;
    }
    count = 0;
    square = box->radius * box->radius;
    u.x = box->b.x - box->a.x;
    u.y = box->b.y - box->a.y;
    u.z = box->b.z - box->a.z;
    for (i = 0; i < num; i++) {
        Vec3 *vertex = &corners[i];
        Vec3 v, w, c0, q, d;
        float uu, uv, vv, uw, vw, det, sn, sd, tn, td, s, t, l;

        faceVertex(vertex, vertices, origin, packed, index[i]);
        v.x = vertex->x - last->x;
        v.y = vertex->y - last->y;
        v.z = vertex->z - last->z;
        w.x = box->a.x - last->x;
        w.y = box->a.y - last->y;
        w.z = box->a.z - last->z;
        uu = u.x * u.x + u.y * u.y + u.z * u.z;
        uv = u.x * v.x + u.y * v.y + u.z * v.z;
        vv = v.x * v.x + v.y * v.y + v.z * v.z;
        uw = u.x * w.x + u.y * w.y + u.z * w.z;
        vw = v.x * w.x + v.y * w.y + v.z * w.z;
        det = uu * vv - uv * uv;
        if (det <= 0.0f) {
            sn = 0.0f;
            tn = vw;
        } else {
            sn = uv * vw - vv * uw;
            tn = uu * vw - uv * uw;
        }
        sd = det;
        if (sn < 0.0f) {
            sn = 0.0f;
            tn = vw;
            td = vv;
        } else if (sn > det) {
            sn = det;
            tn = vw + uv;
            td = vv;
        } else {
            td = det;
        }
        if (tn < 0.0f) {
            tn = 0.0f;
            sn = 0.0f - uw;
            if (sn < 0.0f) {
                sn = 0.0f;
            } else if (sn > uu) {
                sn = det;
            } else {
                sd = uu;
            }
        } else if (tn > td) {
            tn = td;
            if (uv - uw < 0.0f) {
                sn = 0.0f;
            } else if (uv - uw > uu) {
                sn = det;
            } else {
                sn = uv - uw;
                sd = uu;
            }
        }
        s = sn / sd;
        t = tn / td;
        c0.x = s * u.x + box->a.x;
        c0.y = s * u.y + box->a.y;
        c0.z = s * u.z + box->a.z;
        q.x = t * v.x + last->x;
        q.y = t * v.y + last->y;
        q.z = t * v.z + last->z;
        d.x = c0.x - q.x;
        d.y = c0.y - q.y;
        d.z = c0.z - q.z;
        l = d.x * d.x + d.y * d.y + d.z * d.z;
        if (square > l && count < max) {
            if (l > 1.1920929e-7f) {
                l = ((float)sqrt(l));
                normal->x = 1.0f / l * d.x;
                normal->y = 1.0f / l * d.y;
                normal->z = 1.0f / l * d.z;
            } else {
                normal->x = v.z * u.y - v.y * u.z;
                normal->y = v.x * u.z - v.z * u.x;
                normal->z = v.y * u.x - v.x * u.y;
                directionOf(normal, normal);
            }
            ((float *)points)[count * stride] = c0.x - normal->x * l;
            ((float *)points)[count * stride + 1] = c0.y - normal->y * l;
            ((float *)points)[count * stride + 2] = c0.z - normal->z * l;
            depths[count] = 0.0f - (box->radius - l);
            count++;
        }
        last = vertex;
    }
    first = &corners[num - 1];
    axis0 = face->unk04 & 3;
    axis1 = (face->unk04 >> 2) & 3;
    if (count < max && da > 0.0f && box->radius >= da) {
        Vec3 at;
        at.x = box->a.x - plane->x * da;
        at.y = box->a.y - plane->y * da;
        at.z = box->a.z - plane->z * da;
        CHECK_INSIDE(at, first, &corners[i], x)
        if (inside) {
            float *to;
            normal->x = plane->x;
            normal->y = plane->y;
            normal->z = plane->z;
            to = &points->x + count * stride;
            to[0] = at.x;
            to[1] = at.y;
            to[2] = at.z;
            depths[count] = 0.0f - (box->radius - da);
            count++;
        }
    }
    if (count < max && db > 0.0f && box->radius >= db) {
        Vec3 at;
        at.x = box->b.x - plane->x * db;
        at.y = box->b.y - plane->y * db;
        at.z = box->b.z - plane->z * db;
        CHECK_INSIDE(at, first, &corners[i], x)
        if (inside) {
            float *to;
            normal->x = plane->x;
            normal->y = plane->y;
            normal->z = plane->z;
            to = &points->x + count * stride;
            to[0] = at.x;
            to[1] = at.y;
            to[2] = at.z;
            depths[count] = 0.0f - (box->radius - db);
            count++;
        }
    }
    if (count < max && signOf(da) != signOf(db)) {
        float t = 0.0f;
        Vec3 at;

        if (da != 0.0f || db != 0.0f)
            t = absf(da) / (absf(da) + absf(db));
        at.x = t * u.x + box->a.x;
        at.y = t * u.y + box->a.y;
        at.z = t * u.z + box->a.z;
        CHECK_INSIDE(at, first, &corners[i], x)
        if (inside) {
            float *to = &points->x + count * stride;
            to[0] = at.x;
            to[1] = at.y;
            to[2] = at.z;
            normal->x = plane->x;
            normal->y = plane->y;
            normal->z = plane->z;
            depths[count] = 0.0f - (box->radius - (da < db ? da : db));
            count++;
        }
    }
    sub_3D6B0(page);
    return count;
}

/* a capsule against a flat piece of glass: its edges, then the two ends over the inside; how many points were found, at most max. depth: how far apart
   they are, the smallest overlap */
int sub_554C0(Vec4 *points, float *depth, Vec3 *normal, int max, int stride, Pane *pane, Capsule *box)
{
    unsigned int num = pane->numCorners;
    PaneVertex *last = &pane->v[(int)num - 1];
    unsigned int count, i;
    int axis0, axis1, inside;
    float square, off, da, db;
    float *to;

    off = DOT_XYZ(last->pos, pane->normal);
    da = DOT_XYZ(box->a, pane->normal) - off;
    db = DOT_XYZ(box->b, pane->normal) - off;
    if ((da > box->radius && db > box->radius) || (da < 0.0f && db < 0.0f))
        return 0;
    *depth = -3.4028235e38f;
    count = 0;
    square = box->radius * box->radius;
    for (i = 0; i < num; i++) {
        PaneVertex *vertex = &pane->v[i];
        Vec3 u, v, w, c0, q, d;
        float uu, uv, vv, uw, vw, det, sn, sd, tn, td, s, t, l;

        u.x = box->b.x - box->a.x;
        u.y = box->b.y - box->a.y;
        u.z = box->b.z - box->a.z;
        v.x = vertex->pos.x - last->pos.x;
        v.y = vertex->pos.y - last->pos.y;
        v.z = vertex->pos.z - last->pos.z;
        w.x = box->a.x - last->pos.x;
        w.y = box->a.y - last->pos.y;
        w.z = box->a.z - last->pos.z;
        uu = u.x * u.x + u.y * u.y + u.z * u.z;
        uv = u.x * v.x + u.y * v.y + u.z * v.z;
        vv = v.x * v.x + v.y * v.y + v.z * v.z;
        uw = u.x * w.x + u.y * w.y + u.z * w.z;
        vw = v.x * w.x + v.y * w.y + v.z * w.z;
        det = uu * vv - uv * uv;
        if (det <= 0.0f) {
            sn = 0.0f;
            tn = vw;
        } else {
            sn = uv * vw - vv * uw;
            tn = uu * vw - uv * uw;
        }
        sd = det;
        if (sn < 0.0f) {
            sn = 0.0f;
            tn = vw;
            td = vv;
        } else if (sn > det) {
            sn = det;
            tn = vw + uv;
            td = vv;
        } else {
            td = det;
        }
        if (tn < 0.0f) {
            tn = 0.0f;
            sn = 0.0f - uw;
            if (sn < 0.0f) {
                sn = 0.0f;
            } else if (sn > uu) {
                sn = det;
            } else {
                sd = uu;
            }
        } else if (tn > td) {
            tn = td;
            if (uv - uw < 0.0f) {
                sn = 0.0f;
            } else if (uv - uw > uu) {
                sn = det;
            } else {
                sn = uv - uw;
                sd = uu;
            }
        }
        s = sn / sd;
        t = tn / td;
        c0.x = s * u.x + box->a.x;
        c0.y = s * u.y + box->a.y;
        c0.z = s * u.z + box->a.z;
        q.x = t * v.x + last->pos.x;
        q.y = t * v.y + last->pos.y;
        q.z = t * v.z + last->pos.z;
        d.x = c0.x - q.x;
        d.y = c0.y - q.y;
        d.z = c0.z - q.z;
        l = d.x * d.x + d.y * d.y + d.z * d.z;
        if (square > l && count < (unsigned int)max) {
            float away;
            normal->x = pane->normal.x;
            normal->y = pane->normal.y;
            normal->z = pane->normal.z;
            directionOf(&d, &d);
            ((float *)points)[count * stride] = c0.x - d.x * box->radius;
            ((float *)points)[count * stride + 1] = c0.y - d.y * box->radius;
            ((float *)points)[count * stride + 2] = c0.z - d.z * box->radius;
            away = -(box->radius - (float)sqrt(l));
            if (away < 0.0f && away > *depth)
                *depth = away;
            count++;
        }
        last = vertex;
    }
    axis0 = pane->axis[0];
    axis1 = pane->axis[1];
    if (count < (unsigned int)max && da > 0.0f && box->radius >= da && db + 0.01f >= da) {
        Vec3 at;
        at.x = box->a.x - box->radius * pane->normal.x;
        at.y = box->a.y - box->radius * pane->normal.y;
        at.z = box->a.z - box->radius * pane->normal.z;
        CHECK_INSIDE(at, &pane->v[(int)num - 1], &pane->v[i], pos.x)
        if (inside) {
            float away;
            normal->x = pane->normal.x;
            normal->y = pane->normal.y;
            normal->z = pane->normal.z;
            to = &points->x + count * stride;
            to[0] = at.x;
            to[1] = at.y;
            to[2] = at.z;
            away = 0.0f - (box->radius - da);
            if (away < 0.0f && away > *depth)
                *depth = away;
            count++;
        }
    }
    if (count < (unsigned int)max && db > 0.0f && box->radius >= db && da + 0.01f >= db) {
        Vec3 at;
        at.x = box->b.x - box->radius * pane->normal.x;
        at.y = box->b.y - box->radius * pane->normal.y;
        at.z = box->b.z - box->radius * pane->normal.z;
        CHECK_INSIDE(at, &pane->v[(int)num - 1], &pane->v[i], pos.x)
        if (inside) {
            float away;
            normal->x = pane->normal.x;
            normal->y = pane->normal.y;
            normal->z = pane->normal.z;
            to = &points->x + count * stride;
            to[0] = at.x;
            to[1] = at.y;
            to[2] = at.z;
            away = 0.0f - (box->radius - db);
            if (away < 0.0f && away > *depth)
                *depth = away;
            count++;
        }
    }
    return count;
}
