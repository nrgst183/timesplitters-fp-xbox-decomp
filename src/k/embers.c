/* 800 embers that rise from up to five points and gather under a ceiling (used in boss fights) */
#include "k.h"
#include "random.h"
#include "system.h"
#include "embers.h"
#include "cpu.h"
#include "maths.h"

#include "maths.h"
#include "draw.h"
#include "screen.h"
#include "drawcalls.h"
#define NUM_EMBERS 800

typedef struct {        /* 40 bytes */
    Vec3  pos;          /* 0x00 */
    Vec3  vel;          /* 0x0C */
    float life;         /* 0x18 */
    float spin;         /* 0x1C */
    unsigned int size;  /* 0x20 */
    float angle;        /* 0x24 */
} Ember;

extern Ember *dword_78B0D0;
extern int    dword_78B0CC;     /* number alive */
extern int    dword_78B0EC;     /* texture */
extern Vec3   dword_78B100[3], dword_78B130, dword_78B140, dword_78B180;
extern Vec3   dword_78B150;     /* the source, turned with the boss */
extern Vec3   dword_78B1A0[3], dword_78B1C4, dword_78B1D0;  /* the points, turned with it: they make three triangles */
extern Vec3   dword_78B0C0, dword_78B0B0, dword_78B0E0;     /* normals of the triangles */
extern float  dword_78B14C, dword_78B13C, dword_78B15C;     /* and their distances from the origin */
extern Vec3   dword_78B0A0, dword_78B160, dword_78B16C;     /* steps of 0.1 along the normals */

/* whether something that moves by vel gets into a triangle, and where */
#define DOT(a, b) (((a)->x * (b)->x) + ((a)->y * (b)->y) + ((a)->z * (b)->z))
int sub_2A6010(Vec3 *pos, Vec3 *vel, Vec3 *a, Vec3 *b, Vec3 *c, Vec3 *normal, float distance, Vec3 *out)
{
    Vec3 hit, e, f, first, next;
    float speed, t;

    speed = DOT(vel, normal);
    if (speed == 0.0f)
        return 0;
    t = (distance - DOT(pos, normal)) / speed;
    if (t < 0.0f)
        return 0;
    hit.x = vel->x * t + pos->x;
    hit.y = vel->y * t + pos->y;
    hit.z = vel->z * t + pos->z;
#define EDGE(n, from, to) { \
    e.x = to->x - from->x; \
    e.y = to->y - from->y; \
    e.z = to->z - from->z; \
    f.x = to->x - hit.x; \
    f.y = to->y - hit.y; \
    f.z = to->z - hit.z; \
    n.x = f.z * e.y - f.y * e.z; \
    n.y = f.x * e.z - f.z * e.x; \
    n.z = f.y * e.x - f.x * e.y; \
}
    EDGE(first, a, b)
    EDGE(next, b, c)
    if (next.x * first.x + next.y * first.y + next.z * first.z < 0.0f)
        return 0;
    EDGE(next, c, a)
    if (next.x * first.x + next.y * first.y + next.z * first.z < 0.0f)
        return 0;
    if (out) {
        out->x = hit.x;
        out->y = hit.y;
        out->z = hit.z;
    }
    return 1;
}

void sub_2A62C0(void)
{
    dword_78B0D0 = memAlloc(NUM_EMBERS * sizeof(Ember), 1);
}

void sub_2A62E0(int texture)
{
    dword_78B0EC = texture;
}

/* places the sources around a boss and gives every ember its random motion */
void sub_2A62F0(float x, float y, float z, int texture, float scale)
{
    int i;

    dword_78B180.x = x;
    dword_78B180.y = y;
    dword_78B180.z = z;
    dword_78B100[0].x = x + scale * 2.0f;
    dword_78B100[0].y = y - scale * 0.5f;
    dword_78B100[0].z = z;
    dword_78B100[1].x = x - scale * 4.0f;
    dword_78B100[1].y = y - scale * 0.5f;
    dword_78B100[1].z = z - scale * 2.5f;
    dword_78B100[2].x = x - scale * 4.0f;
    dword_78B100[2].y = y - scale * 0.5f;
    dword_78B100[2].z = z + scale * 2.5f;
    dword_78B130.x = x - scale * 4.0f;
    dword_78B130.y = y - scale * 3.0f;
    dword_78B130.z = z - scale;
    dword_78B140.x = x - scale * 4.5f;
    dword_78B140.y = y - scale * 3.0f;
    dword_78B140.z = z + scale;
    dword_78B0EC = texture;
    dword_78B0CC = 0;
    for (i = 0; i < NUM_EMBERS; i++) {
        dword_78B0D0[i].pos.x = x;
        dword_78B0D0[i].pos.y = y;
        dword_78B0D0[i].pos.z = z;
        dword_78B0D0[i].vel.x = randomFloat() * 0.04f - 0.02f;
        dword_78B0D0[i].vel.y = randomFloat() * 0.05f + 0.04f;
        dword_78B0D0[i].vel.z = randomFloat() * 0.04f - 0.02f;
        dword_78B0D0[i].life = 0.0f;
        dword_78B0D0[i].spin = randomFloat() * 0.02f + 0.01f;
        dword_78B0D0[i].angle = 0.0f;
        dword_78B0D0[i].size = 4 + (int)(randomFloat() * 8.0f);
    }
}

void sub_2A65A0(void)
{
    int i;

    for (i = 0; i < NUM_EMBERS; i++)
        dword_78B0D0[i].size = 8 + (int)(randomFloat() * 16.0f);
}

void sub_2A65F0(int size)
{
    int i;

    for (i = 0; i < NUM_EMBERS; i++)
        dword_78B0D0[i].size = randomInt(size, size * 3);
}

#define COPY(to, from) { \
    to.x = from.x; \
    to.y = from.y; \
    to.z = from.z; \
}

/* the plane of a triangle: its normal and distance */
static __forceinline void planeOf(Vec3 *n, float *d, Vec3 *p, Vec3 *q, Vec3 *r)
{
    Vec3 u, v;
    u.x = q->x - p->x;
    u.y = q->y - p->y;
    u.z = q->z - p->z;
    v.x = r->x - p->x;
    v.y = r->y - p->y;
    v.z = r->z - p->z;
    n->x = v.z * u.y - v.y * u.z;
    n->y = v.x * u.z - v.z * u.x;
    n->z = v.y * u.x - v.x * u.y;
    *d = n->x * p->x + n->y * p->y + n->z * p->z;
}

#define UNIT(to, n) { \
    float length = n.x * n.x + n.y * n.y + n.z * n.z; \
    if (length > 0.0000001f) { \
        float scale = divSqrt(1.0f, length); \
        to.x = scale * n.x; \
        to.y = scale * n.y; \
        to.z = scale * n.z; \
    } \
}

#define SCALE(v, s) { \
    v.x *= s; \
    v.y *= s; \
    v.z *= s; \
}

/* turns the three triangles with the boss and works out their planes */
#define TURN_TRIANGLES \
    planeOf(&dword_78B0C0, &dword_78B14C, &dword_78B1A0[0], &dword_78B1A0[1], &dword_78B1A0[2]); \
    planeOf(&dword_78B0B0, &dword_78B13C, &dword_78B1A0[0], &dword_78B1A0[1], &dword_78B1C4); \
    planeOf(&dword_78B0E0, &dword_78B15C, &dword_78B1A0[0], &dword_78B1A0[2], &dword_78B1D0); \
    UNIT(dword_78B0A0, dword_78B0C0) \
    UNIT(dword_78B160, dword_78B0B0) \
    UNIT(dword_78B16C, dword_78B0E0) \
    SCALE(dword_78B0A0, 0.1f) \
    SCALE(dword_78B160, 0.1f) \
    SCALE(dword_78B16C, 0.1f)

static __inline Ember *emberAt(int i)
{
    Ember *ember = &dword_78B0D0[i];
    return ember;
}

/* one of the three corners of the first triangle */
static __inline Vec3 *corner(int i)
{
    return &dword_78B1A0[i];
}

/* puts a point on a plane, a little below it */
static __inline void dropOn(Vec3 *pos, Vec3 *normal, float distance)
{
    pos->y = (distance - (pos->x * normal->x + pos->z * normal->z)) / normal->y - 0.1f;
}

/* moves the embers around a boss: they slide off its three triangles. Up to `how` new ones start from the source */
void sub_2A6650(float *mtx, float *root, Vec3 *pos, int how)
{
    float m[16];
    Vec3 hit;
    int i, count;

    count = 0;
    dword_78B0CC = 0;
    COPY(dword_78B150, dword_78B180)
    COPY(dword_78B1A0[0], dword_78B100[0])
    COPY(dword_78B1A0[1], dword_78B100[1])
    COPY(dword_78B1A0[2], dword_78B100[2])
    COPY(dword_78B1C4, dword_78B130)
    COPY(dword_78B1D0, dword_78B140)
    matMul(m, mtx, root);
    matTransformPoint(m, &dword_78B150);
    matTransformPoint(m, corner(0));
    matTransformPoint(m, corner(1));
    matTransformPoint(m, corner(2));
    matTransformPoint(m, &dword_78B1C4);
    matTransformPoint(m, &dword_78B1D0);
    TURN_TRIANGLES
    for (i = 0; i < NUM_EMBERS; i++) {
        if (emberAt(i)->life > 0.0f) {
            if (sub_2A6010(&emberAt(i)->pos, &emberAt(i)->vel, corner(0), corner(1), corner(2), &dword_78B0C0, dword_78B14C, &hit) == 1) {
                emberAt(i)->pos.x += emberAt(i)->vel.x * 2.0f;
                emberAt(i)->pos.z += emberAt(i)->vel.z * 2.0f;
                dropOn(&emberAt(i)->pos, &dword_78B0C0, dword_78B14C);
            } else if (sub_2A6010(&emberAt(i)->pos, &emberAt(i)->vel, corner(0), corner(1), &dword_78B1C4, &dword_78B0B0, dword_78B13C, &hit) == 1) {
                emberAt(i)->pos.x = hit.x + dword_78B160.x;
                emberAt(i)->pos.y = hit.y + dword_78B160.y;
                emberAt(i)->pos.z = hit.z + dword_78B160.z;
                emberAt(i)->life = -0.005f;
            } else {
                if (sub_2A6010(&emberAt(i)->pos, &emberAt(i)->vel, corner(0), corner(2), &dword_78B1D0, &dword_78B0E0, dword_78B15C, &hit) == 1) {
                    emberAt(i)->pos.x = hit.x + dword_78B16C.x;
                    emberAt(i)->pos.y = hit.y + dword_78B16C.y;
                    emberAt(i)->pos.z = hit.z + dword_78B16C.z;
                } else {
                    emberAt(i)->pos.x += emberAt(i)->vel.x;
                    emberAt(i)->pos.y += emberAt(i)->vel.y;
                    emberAt(i)->pos.z += emberAt(i)->vel.z;
                }
                emberAt(i)->life -= 0.005f;
            }
            emberAt(i)->angle += emberAt(i)->spin;
            if (emberAt(i)->life > 0.0f)
                dword_78B0CC++;
            else
                emberAt(i)->life = 0.0f;
        } else if (how > count) {
            emberAt(i)->pos.x = dword_78B150.x;
            emberAt(i)->pos.y = dword_78B150.y;
            emberAt(i)->pos.z = dword_78B150.z;
            emberAt(i)->life = 1.0f - randomFloat() * 0.1f;
            count++;
            dword_78B0CC++;
        }
    }
}

/* the same with one or two sources of their own, each with a direction; `on` + 1 embers from each */
void sub_2A7090(float *mtx, float *root, Vec3 *hit0, Vec3 *hit1, Vec3 *dir0, Vec3 *dir1, int on)
{
    float m[16];
    Vec3 hit;
    Vec3 *dirs[2], *hits[2];
    int i, next, count;

    hits[0] = hit0;
    hits[1] = hit1;
    dirs[0] = dir0;
    dirs[1] = dir1;
    next = 0;
    count = 0;
    dword_78B0CC = 0;
    COPY(dword_78B1A0[0], dword_78B100[0])
    COPY(dword_78B1A0[1], dword_78B100[1])
    COPY(dword_78B1A0[2], dword_78B100[2])
    COPY(dword_78B1C4, dword_78B130)
    COPY(dword_78B1D0, dword_78B140)
    matMul(m, mtx, root);
    matTransformPoint(m, &dword_78B1A0[0]);
    matTransformPoint(m, &dword_78B1A0[1]);
    matTransformPoint(m, &dword_78B1A0[2]);
    matTransformPoint(m, &dword_78B1C4);
    matTransformPoint(m, &dword_78B1D0);
    TURN_TRIANGLES
    for (i = 0; i < NUM_EMBERS; i++) {
        if (dword_78B0D0[i].life > 0.0f) {
            float life = dword_78B0D0[i].life, slow = life * life;
            if (sub_2A6010(&dword_78B0D0[i].pos, &dword_78B0D0[i].vel, &dword_78B1A0[0], &dword_78B1A0[1], &dword_78B1A0[2], &dword_78B0C0, dword_78B14C, &hit) == 1) {
                dword_78B0D0[i].pos.x += dword_78B0D0[i].vel.x * 2.0f;
                dword_78B0D0[i].pos.z += dword_78B0D0[i].vel.z * 2.0f;
                dword_78B0D0[i].pos.y = (dword_78B14C - (dword_78B0C0.x * dword_78B0D0[i].pos.x + dword_78B0D0[i].pos.z * dword_78B0C0.z)) / dword_78B0C0.y - 0.1f;
            } else {
                if (sub_2A6010(&dword_78B0D0[i].pos, &dword_78B0D0[i].vel, &dword_78B1A0[0], &dword_78B1A0[1], &dword_78B1C4, &dword_78B0B0, dword_78B13C, &hit) == 1) {
                    dword_78B0D0[i].pos.x = hit.x + dword_78B160.x;
                    dword_78B0D0[i].pos.y = hit.y + dword_78B160.y;
                    dword_78B0D0[i].pos.z = hit.z + dword_78B160.z;
                } else if (sub_2A6010(&dword_78B0D0[i].pos, &dword_78B0D0[i].vel, &dword_78B1A0[0], &dword_78B1A0[2], &dword_78B1D0, &dword_78B0E0, dword_78B15C, &hit) == 1) {
                    dword_78B0D0[i].pos.x = hit.x + dword_78B16C.x;
                    dword_78B0D0[i].pos.y = hit.y + dword_78B16C.y;
                    dword_78B0D0[i].pos.z = hit.z + dword_78B16C.z;
                } else {
                    dword_78B0D0[i].pos.x += dword_78B0D0[i].vel.x * slow;
                    dword_78B0D0[i].pos.y += dword_78B0D0[i].vel.y * slow;
                    dword_78B0D0[i].pos.z += dword_78B0D0[i].vel.z * slow;
                }
                dword_78B0D0[i].life -= 0.02f;
            }
            if (dword_78B0D0[i].life > 0.0f) {
                dword_78B0D0[i].angle += dword_78B0D0[i].spin;
                dword_78B0CC++;
            } else
                dword_78B0D0[i].life = 0.0f;
        } else if (next < 2) {
            Vec3 *from = hits[next];
            if (from) {
            Vec3 *dir;
            dword_78B0D0[i].pos.x = from->x;
            dword_78B0D0[i].pos.y = from->y;
            dir = dirs[next];
            dword_78B0D0[i].pos.z = from->z;
            dword_78B0D0[i].vel.x = randomFloat() * 0.02f + dir->x - 0.01f;
            dword_78B0D0[i].vel.y = randomFloat() * 0.05f + dir->y + 0.06f;
            dword_78B0D0[i].vel.z = randomFloat() * 0.02f + dir->z - 0.01f;
            dword_78B0D0[i].life = 0.9f - randomFloat() * 0.1f;
            count++;
            dword_78B0CC++;
            if (count > on) {
                next++;
                count = 0;
            }
            }
        }
    }
}

/* moves the embers; a dead one restarts at the next source that is switched on */
void sub_2A7B90(Vec3 *source0, Vec3 *source1, Vec3 *source2, float ceiling, int *on)
{
    Vec3 *sources[3];
    int i, next = 0;

    dword_78B0CC = 0;
    sources[0] = source0;
    sources[1] = source1;
    sources[2] = source2;
    for (i = 0; i < NUM_EMBERS; i++) {
        if (dword_78B0D0[i].life > 0.0f) {
            dword_78B0D0[i].life -= 0.005f;
            if (dword_78B0D0[i].life > 0.0f) {
                dword_78B0D0[i].pos.y += dword_78B0D0[i].vel.y;
                if (dword_78B0D0[i].pos.y > ceiling) {
                    dword_78B0D0[i].pos.x += dword_78B0D0[i].vel.x * 2.0f;
                    dword_78B0D0[i].pos.y = ceiling;
                    dword_78B0D0[i].pos.z += dword_78B0D0[i].vel.z * 2.0f;
                } else {
                    dword_78B0D0[i].pos.x += dword_78B0D0[i].vel.x;
                    dword_78B0D0[i].pos.z += dword_78B0D0[i].vel.z;
                }
                dword_78B0D0[i].angle += dword_78B0D0[i].spin;
                dword_78B0CC++;
            } else {
                dword_78B0D0[i].life = 0.0f;
            }
        } else if (next < 3) {
            if (on[next] == 1) {
                dword_78B0D0[i].pos.x = sources[next]->x;
                dword_78B0D0[i].pos.y = sources[next]->y;
                dword_78B0D0[i].pos.z = sources[next]->z;
                dword_78B0D0[i].life = 1.0f - randomFloat() * 0.1f;
                dword_78B0CC++;
            }
            next++;
        }
    }
}

void sub_2A7D60(Vec3 *source0, Vec3 *source1, Vec3 *source2, Vec3 *source3, Vec3 *source4, float ceiling, int on)
{
    Vec3 *sources[5];
    int i, next = 0;

    dword_78B0CC = 0;
    sources[0] = source0;
    sources[1] = source1;
    sources[2] = source2;
    sources[3] = source3;
    sources[4] = source4;
    for (i = 0; i < NUM_EMBERS; i++) {
        if (dword_78B0D0[i].life > 0.0f) {
            dword_78B0D0[i].life -= 0.005f;
            if (dword_78B0D0[i].life > 0.0f) {
                dword_78B0D0[i].pos.y += dword_78B0D0[i].vel.y;
                if (dword_78B0D0[i].pos.y > ceiling) {
                    dword_78B0D0[i].pos.x += dword_78B0D0[i].vel.x * 2.0f;
                    dword_78B0D0[i].pos.y = ceiling;
                    dword_78B0D0[i].pos.z += dword_78B0D0[i].vel.z * 2.0f;
                } else {
                    dword_78B0D0[i].pos.x += dword_78B0D0[i].vel.x;
                    dword_78B0D0[i].pos.z += dword_78B0D0[i].vel.z;
                }
                dword_78B0D0[i].angle += dword_78B0D0[i].spin;
                dword_78B0CC++;
            } else {
                dword_78B0D0[i].life = 0.0f;
            }
        } else if (next < 5) {
            if (on & (1 << next)) {
                dword_78B0D0[i].pos.x = sources[next]->x;
                dword_78B0D0[i].pos.y = sources[next]->y;
                dword_78B0D0[i].pos.z = sources[next]->z;
                dword_78B0D0[i].life = 1.0f - randomFloat() * 0.1f;
                dword_78B0CC++;
            }
            next++;
        }
    }
}

#define SINE(a)   dword_7A38A0[(int)((a) * 325.94931f + 0.5f) & 0x7FF]
#define COSINE(a) dword_7A38A0[((int)((a) * 325.94931f + 0.5f) + 512) & 0x7FF]

/* the corners of a square that faces the screen, turned by an angle; size: half of its side. The step is that of turnSquare in smoke.c (0x2A8FC0).
   s - c stands in two locals because the original copies it into a second register (0x2A8098): the y of corner 1 and the x of corner 2; that the other
   coordinates are shared between two corners is a guess. A macro, because with the inline function of smoke.c the terms of the corners are loaded in
   another order; its local for half is a guess too: without it ours loads
   pos.y first in the four sums of y in DRAW_SQUARE, the original the corner (0x2A81F0, 0x2A822C, 0x2A826B, 0x2A82AD) */
#define TURN_SQUARE(m, angle, size) { \
    float half = (size); \
    float s = SINE(angle) * half, c = COSINE(angle) * half; \
    float x0 = c - s, y0 = c + s, y1 = s - c, x2 = s - c, y2 = 0.0f - s - c; \
    corners[0].x = x0 * m[0] + y0 * m[1]; \
    corners[0].y = x0 * m[4] + y0 * m[5]; \
    corners[0].z = x0 * m[8] + y0 * m[9]; \
    corners[1].x = y0 * m[0] + y1 * m[1]; \
    corners[1].y = y0 * m[4] + y1 * m[5]; \
    corners[1].z = y0 * m[8] + y1 * m[9]; \
    corners[2].x = x2 * m[0] + y2 * m[1]; \
    corners[2].y = x2 * m[4] + y2 * m[5]; \
    corners[2].z = x2 * m[8] + y2 * m[9]; \
    corners[3].x = y2 * m[0] + x0 * m[1]; \
    corners[3].y = y2 * m[4] + x0 * m[5]; \
    corners[3].z = y2 * m[8] + x0 * m[9]; \
}

#define DRAW_SQUARE(at) \
    sub_2A5DF0(at.x + corners[0].x, at.y + corners[0].y, at.z + corners[0].z, colour, 1.0f, 1.0f, \
               at.x + corners[1].x, at.y + corners[1].y, at.z + corners[1].z, colour, 1.0f, 0.0f, \
               at.x + corners[2].x, at.y + corners[2].y, at.z + corners[2].z, colour, 0.0f, 0.0f, \
               at.x + corners[3].x, at.y + corners[3].y, at.z + corners[3].z, colour, 0.0f, 1.0f);

#define COLOUR(r, g, b, a) ((((r) & 0xFF) << 16) | (((g) & 0xFF) << 8) | ((b) & 0xFF) | ((a) << 24))

/* draws the embers; they grow and fade, from yellow to red: a guess. The size has no local: the original reads its field twice (0x2A811E, 0x2A8127) */
void sub_2A7F30(float *mtx, float scale)
{
    int i;
    Vec3 corners[4];
    if (dword_78B0CC <= 0)
        return;
    sub_19650(2);
    sub_1D0B0(146, 0, dword_78B0CC * 4, dword_78B0EC);
    for (i = 0; i < NUM_EMBERS; i++) {
        if (dword_78B0D0[i].life > 0.0f) {
            float bright;
            unsigned int colour;
            TURN_SQUARE(mtx, dword_78B0D0[i].angle, (1.0f - dword_78B0D0[i].life) * scale)
            bright = ((float)dword_78B0D0[i].size * dword_78B0D0[i].life) * dword_78B0D0[i].life;
            colour = COLOUR((unsigned int)(0.2f * dword_78B0D0[i].size), dword_78B0D0[i].size - (unsigned int)(bright * -0.6f), (unsigned int)bright - (unsigned int)(dword_78B0D0[i].size * -0.3f), (unsigned int)(dword_78B0D0[i].life * 96.0f));
            DRAW_SQUARE(dword_78B0D0[i].pos)
        }
    }
    sub_1D380();
}
