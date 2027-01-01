#include <math.h>
#include <string.h>
#include "scripts.h"
#include "actors.h"
#include "effects.h"
#include "game.h"
#include "level.h"
#include "loadList.h"
#include "maths.h"
#include "model.h"
#include "physics.h"
#include "random.h"
#include "sound.h"
#include "weapons.h"
#include "cpu.h"
#include "draw.h"
#include "rooms.h"
#include "texture.h"
#include "blast.h"
#include "storage.h"
#include "hits.h"
#include "scenes.h"
#include "uicalls.h"
#include "spawn.h"
#include "drawcalls.h"
#include "system.h"
#include "paths.h"
#include "screen.h"
#include "animcalls.h"
#include "chrcalls.h"
#include "curves.h"
#include "propcalls.h"
#include "soundcalls.h"

extern CsPak unk_4FDB00[6], unk_4FDB90[6];
extern float flt_78FBE4, flt_78FBE8, flt_78FBEC, flt_78FBF0, flt_78FBF4, flt_78FBF8;
extern int dword_75B4C4, dword_75B4C8;

/* level scripts, 0x1D5C30 to 0x1DDC90 */

/* what the level of these scripts keeps; a guess from their use, the size is unknown */
typedef struct ShoreState {
    float timer;                /* 0x00 until the next distant sound, sub_1D7920 */
    int   unk04;
    Vec3  from, to;             /* 0x08 a line, sub_1D5EF0 */
    int   state;                /* 0x20 0, 1 and 2 */
    float unk24;                /* 0x24 0-1 */
    Emitter *effects[5];        /* 0x28 sub_1DD420 */
    int   wormsDone;            /* 0x3C worms that were killed, 5 end the task */
    int   sound;                /* 0x40 handle */
    float volume;               /* 0x44 */
    int   unk48;
} ShoreState;

typedef struct Worm {           /* 1104 bytes, 5 of them: 'WRM1' to 'WRM5' */
    Vec3  pos;                  /* 0x000 */
    Vec3  prev;                 /* 0x00C pos at the last tick */
    float speed;                /* 0x018 0-1, loudness of its sound */
    float heading;              /* 0x01C it swims this way, radians */
    int   turns;                /* 0x020 how often it has thrown itself about, state 12 */
    int   state;                /* 0x024 */
    float size;                 /* 0x028 of the ripple, sub_1D9B80 */
    Vec3  place;                /* 0x02C where it comes out */
    float angle;                /* 0x038 towards the player */
    Vec3  trail[64];            /* 0x03C */
    float headings[64];         /* 0x33C heading at the times of trail */
    Emitter *emitter;           /* 0x43C */
    int   node, prevNode;       /* 0x440 path nodes, -1 none */
    int   bitten;               /* 0x448 it hit something */
    int   unk44C;               /* 0x44C the state before it came out; 2: it is at a fixed place, 7: node 9033 */
} Worm;
ASSERT_SIZE(Worm, 1104);

typedef struct Segment { Vec3 from, dir; float length; } Segment;               /* 28 bytes, a path of several pieces */

extern int   dword_75B4BC, dword_78FBE0;
static ShoreState *dword_75B0C4;
static Worm *dword_75B4B4;
extern Segment dword_4FDCC0[];
extern float flt_4FDEB8;        /* length of all of them */
extern Prop *dword_78FAE0[5];
static int   dword_75B4B8;                               /* how many are out of the water */
extern int   dword_4FDC20, dword_4FDC24[6];               /* 0x4FDC24: path nodes, a round */
extern ParticleDef dword_75B0C8, dword_75B180, dword_75B208;
extern float dword_4FDEBC, dword_75B4C0;
extern int   dword_75B14C[12];
extern int   dword_79004C;
extern EmitterDef dword_75AF28;
extern ParticleDef dword_75B360, dword_78F2E0, dword_78F500;
extern EmitterDef dword_78FA00, dword_78FB00, dword_78FC00, dword_78FCE0, dword_78FDC0, dword_78FEA0, dword_78FF80, dword_790060;
extern ParticleDef dword_78F240, dword_78F5A0, dword_790140, dword_7901E0, dword_7907E0, dword_7908C0;
extern FieldDef dword_790880;
extern int   dword_790944, dword_78F624, dword_790640, dword_78F590;     /* kinds of effect, sub_378400 */


void  sub_1D1970(void);
extern Vec4  dword_790280[60], dword_78F640[60];        /* rings about 0, made by sub_1D1BD0 */
extern Vec4  dword_78F380[24], dword_790660[24];        /* half rings: 11 points, 11 nearer ones, two in the middle */
extern int   dword_4FDC58;                              /* dword_4FDC24 still holds the names of the nodes */
extern float dword_78F588, dword_78F58C, dword_78F628, dword_78F62C;    /* the edge of the water on the screen? */
void  sub_1DD510(void);
void  sub_12B7B0(Vec3 *pos, Vec3 *rot);
void  sub_1B560(int x0, int y0, int x1, int y1, int x2, int y2, int u0, int v0, int u1, int v1, int u2, int v2, unsigned int c0, unsigned int c1,
    unsigned int c2);
void  sub_36B7A0(void);

/* from a to b */
static __inline void vecLerp(Vec3 *out, Vec3 *a, Vec3 *b, float t)
{
    Vec3 d;

    d.x = b->x - a->x;
    d.y = b->y - a->y;
    d.z = b->z - a->z;
    out->x = d.x * t + a->x;
    out->y = d.y * t + a->y;
    out->z = d.z * t + a->z;
}

#define RANDS() (((syncRand() * 2.3283064e-10f) - 0.5f) * 2.0f)
int   modelGetAnimFrameInt(Prop *prop);

int   animStateNearEnd(ObjInst *obj, float frames);
#define DISTSQ(a, b) (((a)->x - (b)->x) * ((a)->x - (b)->x) + ((a)->y - (b)->y) * ((a)->y - (b)->y) + ((a)->z - (b)->z) * ((a)->z - (b)->z))


#define COPY3(out, in) ((out).x = (in).x, (out).y = (in).y, (out).z = (in).z)

/* the shapes for the water about a worm: full rings of 20 points and arcs of 11.
   FORM UNCERTAIN: the cast to double in the two functions is needed (39 lines differ without it); cosf and sinf of the C++ library, whose bodies these are, give the same
   bytes. That the depth of an arc is a local set in each arm is a guess: the PS2 demo of the same game reads it from the table again */
static __inline float cosF(float x) { return ((float)cos((double)x)); }
static __inline float sinF(float x) { return ((float)sin((double)x)); }

void sub_1D1BD0(void)
{
    int i;

    for (i = 0; i < 20; i++) {
        dword_790280[i].x = cosF(i * 6.2831855f / 20.0f);
        dword_790280[i].y = 0.0f;
        dword_790280[i].z = sinF(i * 6.2831855f / 20.0f);
        dword_790280[i].w = 1.0f;
        dword_78F640[i].x = dword_790280[i].x;
        dword_78F640[i].y = 0.0f;
        dword_78F640[i].z = dword_790280[i].z;
        dword_78F640[i].w = 1.0f;
        dword_790280[i + 20].x = cosF(i * 6.2831855f / 20.0f) * 0.6f;
        dword_790280[i + 20].y = 1.0f;
        dword_790280[i + 20].z = sinF(i * 6.2831855f / 20.0f) * 0.6f;
        dword_790280[i + 20].w = 1.0f;
        dword_78F640[i + 20].x = dword_790280[i + 20].x;
        dword_78F640[i + 20].y = 0.0f;
        dword_78F640[i + 20].z = dword_790280[i + 20].z;
        dword_78F640[i + 20].w = 1.0f;
        dword_790280[i + 40].x = 0.0f;
        dword_790280[i + 40].y = 0.0f;
        dword_790280[i + 40].z = 0.0f;
        dword_790280[i + 40].w = 1.0f;
        dword_78F640[i + 40].x = dword_790280[i + 20].x;
        dword_78F640[i + 40].y = 0.0f;
        dword_78F640[i + 40].z = dword_790280[i + 20].z;
        dword_78F640[i + 40].w = 1.0f;
    }
    for (i = 0; i <= 10; i++) {
        float n = (float)i;
        float z;

        dword_78F380[i].x = cosF(n * 3.1415927f / 10.0f);
        dword_78F380[i].y = 0.0f;
        if (i > 5)
            z = (10 - i) * 2.0f / 10.0f;
        else
            z = n * 2.0f / 10.0f;
        dword_78F380[i].z = z;
        dword_78F380[i].w = 1.0f;
        dword_790660[i].x = dword_78F380[i].x;
        dword_790660[i].y = 0.0f;
        dword_790660[i].z = z;
        dword_790660[i].w = 1.0f;
        dword_78F380[i + 11].x = cosF(n * 3.1415927f / 10.0f) * 0.6f;
        dword_78F380[i + 11].y = 0.25f;
        dword_78F380[i + 11].z = sinF(n * 3.1415927f / 10.0f) * 0.6f;
        dword_78F380[i + 11].w = 1.0f;
        dword_790660[i + 11].x = dword_78F380[i + 11].x;
        dword_790660[i + 11].y = 0.0f;
        dword_790660[i + 11].z = 0.0f;
        dword_790660[i + 11].w = 1.0f;
    }
    dword_78F380[22].x = 0.0f;
    dword_78F380[22].y = 0.4f;
    dword_78F380[22].z = 0.0f;
    dword_78F380[22].w = 1.0f;
    dword_790660[22].x = 0.0f;
    dword_790660[22].y = 0.0f;
    dword_790660[22].z = -0.6f;
    dword_790660[22].w = 1.0f;
    dword_78F380[23].x = 0.0f;
    dword_78F380[23].y = 0.0f;
    dword_78F380[23].z = -4.0f;
    dword_78F380[23].w = 1.0f;
    dword_790660[23].x = 0.0f;
    dword_790660[23].y = 0.0f;
    dword_790660[23].z = -4.0f;
    dword_790660[23].w = 1.0f;
}

static __forceinline float vecDistance(Vec3 *a, Vec3 *b)
{
    float z = a->z - b->z, y = a->y - b->y, x = a->x - b->x;

    return ((float)sqrt(x * x + y * y + z * z));
}

void sub_1D1E80(void)
{
    dword_75B4B4 = memAllocAligned(32, 5 * sizeof(Worm), 1);
}

/* the room was hit: the worms next to the place turn away */
static void sub_1D1EA0(Damage *hit)
{
    int i;

    if (dword_75B4B4) {
        for (i = 0; i < 5; i++) {
            if (dword_75B4B4[i].state != 4 && dword_75B4B4[i].state != 5 && dword_75B4B4[i].state < 8
                    && vecDistance(hit->position, &dword_75B4B4[i].pos) <= 1.0f)
                dword_75B4B4[i].heading += 1.5707964f;
        }
    }
}

/* one worm less: with the last one the room opens and the next task begins */
static __forceinline void wormDone(void)
{
    if (++dword_75B0C4->wormsDone == 5) {
        bgGetRoomObj(24)->flags &= ~0x10;
        sub_9E720(bgGetRoomObj(24), 0);
        sub_2274C0(1, 19.0f);
        sub_227650(4, 29.0f);
    }
}

/* a worm was hit */
static void sub_1D1F30(Damage *hit)
{
    Vec3 up;
    int i;

    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    if (!hit->weapon || !hit->weapon->player)
        return;
    if (hit->type != 21 && hit->type && hit->position && hit->unk2C)
        sub_111AE0(0, &dword_75B0C8, 1, hit->position, hit->unk2C);
    for (i = 0; i < 5; i++) {
        Worm *worm = &dword_75B4B4[i];

        if (hit->target->name == i + 'WRM1') {
            hit->target->health -= hit->amount;
            if ((worm->state == 10 || worm->state == 11 || worm->state == 9) && worm->unk44C != 2) {
                if (hit->type == 21) {
                    worm->state = 12;
                    wormDone();
                    worm->turns = 0;
                    emitterRelease(worm->emitter);
                    sub_378530((int *)&worm->emitter, 1, &worm->pos, &up, 0, 1, dword_78F590 + i, 10.0f, 1.0f, 1.0f, 0);
                    emitterSetLength(worm->emitter, 9.0f);
                } else if (hit->target->health < 0.0f) {
                    worm->state = 15;
                    wormDone();
                } else {
                    worm->state = 13;
                }
            }
        }
    }
}

/* put the worms into the water */
void sub_1D2350(void)
{
    Vec3 starts[5];
    float headings[5];
    Vec3 up;
    int i, k;

    starts[0].x = -71.67f;
    starts[0].y = -2.4f;
    starts[0].z = 12.97f;
    starts[1].x = -71.44f;
    starts[1].y = -2.4f;
    starts[1].z = 38.99f;
    starts[2].x = -58.68f;
    starts[2].y = -2.4f;
    starts[2].z = 28.4f;
    starts[3].x = -71.0f;
    starts[3].y = -2.4f;
    starts[3].z = 3.3f;
    starts[4].x = -72.44f;
    starts[4].y = -2.4f;
    starts[4].z = 33.48f;
    headings[0] = 0.0f;
    headings[1] = 1.5707964f;
    headings[2] = 3.1415927f;
    headings[3] = 0.0f;
    headings[4] = 2.0245819f;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    dword_75B4B8 = 1;
    sub_1D1BD0();
    sub_1D1970();
    dword_78FAE0[0] = 0;
    dword_78FAE0[1] = 0;
    dword_78FAE0[2] = 0;
    dword_78FAE0[3] = 0;
    dword_78FAE0[4] = 0;
    for (i = 0; i < 5; i++) {
        Worm *worm = &dword_75B4B4[i];

        memset(worm, 0, sizeof(Worm));
        worm->pos.x = starts[i].x;
        worm->pos.y = starts[i].y;
        worm->pos.z = starts[i].z;
        worm->prev.x = starts[i].x;
        worm->prev.y = starts[i].y;
        worm->prev.z = starts[i].z;
        worm->speed = 0.0f;
        worm->heading = headings[i];
        worm->unk44C = 0;
        if (i != 2) {
            worm->state = 1;
        } else {
            worm->state = 8;
            worm->place.x = -62.314f;
            worm->place.y = -2.4f;
            worm->place.z = 16.9f;
            worm->unk44C = 2;
        }
        worm->node = -1;
        worm->prevNode = -1;
        worm->size = 0.0f;
        for (k = 0; k < 64; k++) {
            worm->trail[k].x = worm->pos.x;
            worm->trail[k].y = worm->pos.y;
            worm->trail[k].z = worm->pos.z;
        }
        sub_111AE0(&worm->emitter, &dword_75B180, 0x1000, &worm->pos, &up);
        sub_10EB70(0.0f);
    }
    dword_75B4BC = 0;
    dword_4FDC20 = 1;
    if (dword_4FDC58) {
        for (i = 0; i < 6; i++)
            dword_4FDC24[i] = sub_9CC40(dword_4FDC24[i]);
        dword_4FDC58 = 0;
    }
    bgGetRoomObj(24)->flags |= 0x10;
    sub_9E720(bgGetRoomObj(24), sub_1D1EA0);
}

static __inline float clampf(float x, float lo, float hi)
{
    return MAX(lo, MIN(hi, x));
}

static __inline unsigned int swapColour(unsigned int c)
{
    return (((c << 16) | (c & 0xFF00)) << 8) | (((c & 0xFF0000) | (c >> 16)) >> 8);
}

static __inline void vertexPut(Vec4 *pos, unsigned int colour)
{
    *g_vtxOut = pos->x; g_vtxOut++;
    *g_vtxOut = pos->y; g_vtxOut++;
    *g_vtxOut = pos->z; g_vtxOut++;
    *(unsigned int *)g_vtxOut = colour; g_vtxOut++;
}

static __inline void uvPut(float u, float v)
{
    *g_vtxOut = u; g_vtxOut++;
    *g_vtxOut = v; g_vtxOut++;
}

/* the edge of the water, from the left border of the view to the right one */
void sub_1D2690(Vec3 *left, Vec3 *right)
{
    Vec3 a, b, d;

    a.x = -54.4f;
    a.y = -1.749f;
    a.z = 14.66f;
    b.x = -54.4f;
    b.y = -1.749f;
    b.z = 17.82f;
    matTransformPoint(dword_7B0CC0->mtx208, &a);
    matTransformPoint(dword_7B0CC0->mtx208, &b);
    d.x = b.x - a.x;
    d.y = b.y - a.y;
    d.z = b.z - a.z;
    if (d.x != 0.0f) {
        float inv = 1.0f / d.x;
        float t0 = (-1.0f - a.x) * inv;
        float t1 = (1.0f - a.x) * inv;

        left->x = t0 * d.x + a.x;
        left->y = t0 * d.y + a.y;
        left->z = t0 * d.z + a.z;
        right->x = t1 * d.x + a.x;
        right->y = t1 * d.y + a.y;
        right->z = t1 * d.z + a.z;
        matTransformPoint(dword_7B0CC0->mtx210, left);
        matTransformPoint(dword_7B0CC0->mtx210, right);
    }
}


/* where a point under the water is on the screen, not below the edge of the water */
#define TOSCREEN(point, out) { \
    float sx, sy, before; \
    worldToScreenF(&(point).x, &(out)[0], &(out)[1], 0, 1); \
    (out)[0] = sub_560E0(-6, (out)[0]); \
    sx = (out)[0]; \
    before = (out)[1]; \
    sy = sub_56120(-6, before); \
    if (dword_78F588 != dword_78F58C && dword_7B0CC0->unk27C.x > -53.9f) { \
        float limit = ((dword_4E8CF0 * sx - dword_78F588) / (dword_78F58C - dword_78F588) \
            * (dword_78F62C - dword_78F628) + dword_78F628) / dword_4E8CF4 - 0.005f; \
        if (sy > limit) \
            sy = limit; \
    } \
    (out)[1] = sy; \
}

/* the body of a worm in the water: a half ring about its head and 16 more along its trail, each smaller than the one before, drawn with
   the picture that is behind the water */
void sub_1D2800(Worm *worm)
{
    float heading = worm->heading;
    Vec3 at;
    Vec4 points[24], under[24];
    Vec4 shape[85], shapeUnder[85];
    float screen[85][2];
    float m[16];
    Vec3 pos, dir, side, up;
    float scale;
    int i, j, k, n;

    at.x = worm->pos.x;
    at.y = worm->pos.y;
    at.z = worm->pos.z;
    sub_153440(m, heading);
    matSetPosition(m, at.x, at.y, at.z);
    for (i = 0; i < 24; i++) {
        points[i].x = dword_78F380[i].x;
        points[i].y = dword_78F380[i].y;
        points[i].z = dword_78F380[i].z;
        points[i].w = dword_78F380[i].w;
        matTransformPoint(m, (Vec3 *)&points[i]);
        under[i].x = dword_790660[i].x;
        under[i].y = dword_790660[i].y;
        under[i].z = dword_790660[i].z;
        under[i].w = dword_790660[i].w;
        matTransformPoint(m, (Vec3 *)&under[i]);
        TOSCREEN(under[i], screen[i]);
    }
    k = syncRand() % 11;
    dir.x = sineOf(worm->heading);
    dir.y = 0.0f;
    dir.z = cosineOf(worm->heading);
    pos.x = dir.x * 0.5f + points[k].x;
    pos.y = points[k].y;
    pos.z = dir.z * 0.5f + points[k].z;
    emitterSetPos(worm->emitter, &pos);
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    side.x = (dir.y * up.z) - (dir.z * up.y);
    side.y = (dir.z * up.x) - (dir.x * up.z);
    side.z = (dir.x * up.y) - (dir.y * up.x);
    if (k < 5) {
        side.x = 0.0f - side.x;
        side.y = 0.0f - side.y;
        side.z = 0.0f - side.z;
    }
    scale = (float)sqrt(1.0 / 3.0);
    dir.x = (side.x - dir.x) * scale;
    dir.y = scale;
    dir.z = (side.z - dir.z) * scale;
    emitterSetRot(worm->emitter, &dir);
    if (worm->state >= 8)
        sub_10EB10(worm->emitter, 0.01f, 0.01f);
    if (worm->state != 5) {
        sub_10EB90(worm->emitter, 1.0f);
        sub_10EB10(worm->emitter, 1.0f, 1.0f);
    } else {
        float left = 1.0f - worm->size * (1.0f / 1.1f);

        sub_10EB10(worm->emitter, left, left);
    }
    sub_1CD90(2, 146, 0, 22, -8);
    for (i = 0; i <= 10; i++) {
        vertexPut(&points[i], 0x7F7F7F7F);
        uvPut(screen[i][0], screen[i][1]);
        vertexPut(&points[i + 11], 0x7F7F7F7F);
        uvPut(screen[i + 11][0], screen[i + 11][1]);
    }
    sub_1D380();
    sub_1CD90(3, 146, 0, 30, -8);
    for (i = 0; i < 10; i++) {
        vertexPut(&points[i + 11], 0x7F7F7F7F);
        uvPut(screen[i + 11][0], screen[i + 11][1]);
        vertexPut(&points[i + 12], 0x7F7F7F7F);
        uvPut(screen[i + 12][0], screen[i + 12][1]);
        vertexPut(&points[22], 0x7F7F7F7F);
        uvPut(screen[22][0], screen[22][1]);
    }
    sub_1D380();
    COPY3(shape[0], points[0]);
    COPY3(shape[1], points[11]);
    COPY3(shape[2], points[22]);
    COPY3(shape[3], points[21]);
    COPY3(shape[4], points[10]);
    COPY3(shapeUnder[0], under[0]);
    COPY3(shapeUnder[1], under[11]);
    COPY3(shapeUnder[2], under[22]);
    COPY3(shapeUnder[3], under[21]);
    COPY3(shapeUnder[4], under[10]);
    for (i = 0; i < 5; i++)
        TOSCREEN(shapeUnder[i], screen[i]);
    for (i = 1; i < 16; i++) {
        COPY3(shape[i * 5], dword_78F380[0]);
        COPY3(shape[i * 5 + 1], dword_78F380[11]);
        COPY3(shape[i * 5 + 2], dword_78F380[22]);
        COPY3(shape[i * 5 + 3], dword_78F380[21]);
        COPY3(shape[i * 5 + 4], dword_78F380[10]);
        COPY3(shapeUnder[i * 5], dword_790660[0]);
        COPY3(shapeUnder[i * 5 + 1], dword_790660[11]);
        COPY3(shapeUnder[i * 5 + 2], dword_790660[22]);
        COPY3(shapeUnder[i * 5 + 3], dword_790660[21]);
        COPY3(shapeUnder[i * 5 + 4], dword_790660[10]);
        sub_153440(m, worm->headings[i * 4]);
        scale = 1.0f - i * 0.0625f;
        matScaleColumns(m, scale, scale, scale);
        matSetPosition(m, worm->trail[i * 4].x, worm->trail[i * 4].y, worm->trail[i * 4].z);
        for (j = 0; j < 5; j++) {
            matTransformPoint(m, (Vec3 *)&shape[i * 5 + j]);
            matTransformPoint(m, (Vec3 *)&shapeUnder[i * 5 + j]);
            TOSCREEN(shapeUnder[i * 5 + j], screen[i * 5 + j]);
        }
    }
    for (i = 0; i < 15; i++) {
        sub_1CD90(2, 146, 0, 10, -8);
        for (j = 0; j < 5; j++) {
            vertexPut(&shape[i * 5 + j], 0x7F7F7F7F);
            uvPut(screen[i * 5 + j][0], screen[i * 5 + j][1]);
            vertexPut(&shape[i * 5 + j + 5], 0x7F7F7F7F);
            uvPut(screen[i * 5 + j + 5][0], screen[i * 5 + j + 5][1]);
        }
        sub_1D380();
    }
    for (n = 0; n < dword_4E7944; n++) {
        for (j = 63; j > 0; j--) {
            worm->headings[j] = worm->headings[j - 1];
            worm->trail[j].x = worm->trail[j - 1].x;
            worm->trail[j].y = worm->trail[j - 1].y;
            worm->trail[j].z = worm->trail[j - 1].z;
        }
        worm->headings[0] = heading;
        worm->trail[0].x = at.x;
        worm->trail[0].y = at.y;
        worm->trail[0].z = at.z;
    }
}

static __inline void placePut(Vec4 *pos)
{
    *g_vtxOut = pos->x; g_vtxOut++;
    *g_vtxOut = pos->y; g_vtxOut++;
    *g_vtxOut = pos->z; g_vtxOut++;
}

static __inline void colourPut(unsigned int colour)
{
    *(unsigned int *)g_vtxOut = colour; g_vtxOut++;
}

/* the same worm from above: a cross of two strips along its trail. Pass 0 with the picture behind the water, pass 1 with picture 822 */
void sub_1D5380(Worm *worm, int pass)
{
    int texture = texGetId(822);
    unsigned int colour = 0x1713097F;
    Vec4 ring[8];
    float m[16], next[16];
    int i, j, k;

    for (i = 0; i < 4; i++) {
        float a = i * 1.0471976f;
        float x = (cosineOf(a) - 1.0f) * 0.25f + 1.0f;
        float y = sineOf(a) * 0.25f;

        ring[i * 2].x = x;
        ring[i * 2].y = y;
        ring[i * 2].z = 0.0f;
        ring[i * 2].w = 1.0f;
        ring[i * 2 + 1].x = 0.0f - x;
        ring[i * 2 + 1].y = y;
        ring[i * 2 + 1].z = 0.0f;
        ring[i * 2 + 1].w = 1.0f;
    }
    if (!pass)
        colour = 0x7F7F7F7F;
    sub_153440(m, worm->heading);
    matSetPosition(m, worm->pos.x, worm->pos.y + worm->size, worm->pos.z);
    if (!pass) {
        for (j = 0; j < 2; j++) {
            sub_1CD90(2, 146, 0, 8, -8);
            for (k = 0; k < 4; k++) {
                Vec4 at;
                float sx, sy;

                matTransformPoint4(m, (Vec3 *)&ring[k * 2 + j], &at);
                vertexPut(&at, swapColour(colour));
                at.y = m[13];
                worldToScreenF(&at.x, &sx, &sy, 0, 1);
                uvPut(sub_560E0(-6, sx), sub_56120(-6, sy));
                vertexPut(&at, swapColour(colour));
                uvPut(sub_560E0(-6, sx), sub_56120(-6, sy));
            }
            sub_1D380();
        }
    }
    for (i = 0; i < 15; i++) {
        float n, wide, v1;

        sub_153440(next, worm->headings[(i + 1) * 4]);
        n = (float)(i + 1);
        wide = 1.0f - n * 0.03125f;
        v1 = n * 0.0625f;
        matScaleColumns(next, wide, 1.0f - v1, wide);
        matSetPosition(next, worm->trail[(i + 1) * 4].x, worm->trail[(i + 1) * 4].y, worm->trail[(i + 1) * 4].z);
        for (j = 0; j < 2; j++) {
            sub_1CD90(2, 146, 0, 8, pass == 1 ? texture : -8);
            for (k = 0; k < 4; k++) {
                Vec4 at, to;
                float u, alpha;

                matTransformPoint4(m, (Vec3 *)&ring[k * 2 + j], &at);
                placePut(&at);
                u = k * 0.25f;
                alpha = clampf(1.0f - u + (1.0f - i * 0.1875f), 0.0f, 1.0f);
                if (pass == 1)
                    alpha = 1.0f - alpha;
                colour = (colour & 0xFFFFFF00) | (unsigned int)((1.0f - i * 0.0625f) * alpha * 127.0f);
                colourPut(swapColour(colour));
                if (!pass) {
                    float sx, sy;

                    at.y = m[13];
                    worldToScreenF(&at.x, &sx, &sy, 0, 1);
                    uvPut(sub_560E0(-6, sx), sub_56120(-6, sy));
                } else {
                    uvPut(i * 0.0625f + u, (float)(i % 2));
                }
                matTransformPoint4(next, (Vec3 *)&ring[k * 2 + j], &to);
                placePut(&to);
                alpha = clampf(1.0f - u + (1.0f - n * 0.1875f), 0.0f, 1.0f);
                if (pass == 1)
                    alpha = 1.0f - alpha;
                colour = (colour & 0xFFFFFF00) | (unsigned int)((1.0f - v1) * alpha * 127.0f);
                colourPut(swapColour(colour));
                if (!pass) {
                    float sx, sy;

                    to.y = next[13];
                    worldToScreenF(&to.x, &sx, &sy, 0, 1);
                    uvPut(sub_560E0(-6, sx), sub_56120(-6, sy));
                } else {
                    uvPut(v1 + u, (float)(i % 2 + 1));
                }
            }
            sub_1D380();
        }
        sub_1531D0(m, next);
    }
}

/* where the chain of matrices of the prop crosses the height 0 */
int sub_1D5C30(Prop *prop, Vec3 *out)
{
    float m[16];
    Vec3 end;
    int i;

    end.x = 2.970357f;
    end.y = -0.420684f;
    end.z = 0.0f;
    for (i = 0; i < 8; i++) {
        Vec3 *next = (Vec3 *)&prop->obj->mtx[i * 16 + 28];

        if (i == 7) {
            matTransformPoint(prop->obj->mtx + 7 * 16, &end);
            next = &end;
        }
        if (prop->obj->mtx[i * 16 + 13] < 0.0f && next->y >= 0.0f) {
            Vec3 *pos = (Vec3 *)&prop->obj->mtx[i * 16 + 12];
            float t = next->y / (next->y - pos->y);

            vecLerp(out, next, pos, t);
            sub_153440(m, DEG(prop->heading));
            matRotateVec(m, out);
            return 1;
        }
    }
    out->x = 0.0f;
    out->y = 0.0f;
    out->z = 0.0f;
    return 0;
}

/* is a player in this part of the level? */
int sub_1D5D70(void)
{
    int i;

    for (i = 0; i < g_numPlayers; i++) {
        float x = g_players[i].unk0A8;
        float y = g_players[i].unk0AC;
        float z = g_players[i].unk0B0;
        int inside = 1;

        if (x > -55.7f || x < -79.0f)
            inside = 0;
        if (y > 3.4028235e38f || y < -3.4028235e38f)
            inside = 0;
        if (z > 40.3f || z < -7.9f)
            inside = 0;
        if (inside)
            return inside;
    }
    return 0;
}

void sub_1D5E10(void)
{
    dword_75B4BC = 1;
}

void sub_1D5E20(Prop *prop)
{
    dword_75B4B4[prop->name - 'WRM1'].state = 4;
}

int sub_1D5E40(void)
{
    if (dword_78FBE0 != 1) {
        dword_78FBE0 = 1;
        flt_78FBF0 = 0.1f;
    }
    return 1;
}

void sub_1D5E70(int *handle, Vec3 *pos, int c, float size)
{
    Vec3 up;

    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    sub_378530(handle, 3, pos, &up, 0, 1, c, size * 10.0f, size, size, 0);
}

void sub_1D5ED0(void)
{
    if (dword_75B0C4->state == 1)
        dword_75B0C4->state = 2;
}

/* a place on the line; pos is the place of the effect */
void sub_1D5EF0(Emitter *e, Vec3 *out, Vec3 *pos)
{
    float t, time;

    if (dword_75B0C4->state == 1)
        t = randf() * dword_75B0C4->unk24;
    else
        t = randf();
    vecLerp(out, &dword_75B0C4->from, &dword_75B0C4->to, t);
    time = 1.0f / dword_4E8CEC;
    time *= dword_7DE318;
    if (!sub_378510(e))
        out->y = pos->y - ((float)sin(t * 6.2831855f + time) + 1.0f) * 0.25f;
    else
        out->y = pos->y + 0.02f;
    if (dword_75B0C4->state == 2)
        out->y -= 1.0f - dword_75B0C4->unk24;
}

/* random place on the path */
void sub_1D6040(Emitter *e, Vec3 *out)
{
    float left = (syncRand() * (1.0f / 4294967296.0f)) * flt_4FDEB8;
    int i = 0;
    float at = left;

    while (left > dword_4FDCC0[i].length) {
        left -= dword_4FDCC0[i].length;
        i++;
    }
    out->x = (left / dword_4FDCC0[i].length) * dword_4FDCC0[i].dir.x + dword_4FDCC0[i].from.x;
    out->y = (left / dword_4FDCC0[i].length) * dword_4FDCC0[i].dir.y + dword_4FDCC0[i].from.y;
    out->z = (left / dword_4FDCC0[i].length) * dword_4FDCC0[i].dir.z + dword_4FDCC0[i].from.z;
    out->y += cosineOf(sub_153890() * (1.0f / dword_4E8CEC) * 0.25f + at * 4.0f) * 0.2f;
}

void sub_1D6170(Emitter *e, Vec3 *out, Vec3 *pos)
{
    float a, b;

    a = syncRand() * (1.0f / 4294967296.0f) - 0.5f;
    out->x = (randf() - 0.5f) * a * 8.0f;
    b = syncRand() * (1.0f / 4294967296.0f) - 0.5f;
    out->z = (randf() - 0.5f) * b * 8.0f + 6.0f;
    if (!sub_378510(e))
        out->y = pos->y - (out->x * out->x + (out->z - 6.0f) * (out->z - 6.0f)) * 0.25f;
    else
        out->y = pos->y;
}

static __inline void along(Vec3 *out, Vec3 *from, Vec3 *dir, float t)
{
    out->x = dir->x * t + from->x;
    out->y = dir->y * t + from->y;
    out->z = dir->z * t + from->z;
}

#define RANDOM() (syncRand() * 2.3283064e-10f)

/* random place along the body of a worm */
void sub_1D6290(Emitter *e, Vec3 *out, Vec3 *pos, int worm)
{
    Prop *prop = dword_78FAE0[worm];
    float t = RANDOM();
    int part = syncRand() % 9 + 1;
    float m[16];
    Vec3 dir, from;

    dir.x = prop->obj->mtx[part * 16 + 28] - prop->obj->mtx[part * 16 + 12];
    dir.y = prop->obj->mtx[part * 16 + 29] - prop->obj->mtx[part * 16 + 13];
    dir.z = prop->obj->mtx[part * 16 + 30] - prop->obj->mtx[part * 16 + 14];
    sub_153440(m, DEG(prop->heading));
    matRotateVec(m, &dir);
    from.x = prop->obj->mtx[part * 16 + 12];
    from.y = prop->obj->mtx[part * 16 + 13];
    from.z = prop->obj->mtx[part * 16 + 14];
    matRotateVec(m, &from);
    from.x = prop->pos.x + from.x;
    from.y = prop->pos.y + from.y;
    from.z = prop->pos.z + from.z;
    along(out, &from, &dir, t);
}

/* the effects of the water. The curves, which sub_111710 takes, are times and values */
void sub_1D6420(void)
{
    dword_75B0C4->from.x = -31.7f;
    dword_75B0C4->from.y = 0.0f;
    dword_75B0C4->from.z = 16.26f;
    dword_75B0C4->to.x = -45.73f;
    dword_75B0C4->to.y = 0.0f;
    dword_75B0C4->to.z = 21.79f;
    dword_79004C = sub_378400((void (*)(void))sub_1D5EF0, 1);
    dword_790944 = 0;
    dword_78F624 = sub_378400((void (*)(void))sub_1D6040, 1);
    dword_790640 = sub_378400((void (*)(void))sub_1D6170, 1);
    dword_78F590 = sub_378400((void (*)(void))sub_1D6290, 5);
    {
        float values[5] = { 1.0f, 0.0f };
        float times[5] = { 0.186f, 1.0f };

        emitterDefInit(&dword_78FC00, 0, 0, 1, 0.9f, 771, 0, 1.0f);
        sub_111680(0x0E0E0E00, 0x0E0E0E00, 0x1B1B1B00, 1.0f, 0.0f, 0.185714f, 0.185714f);
        sub_111710(times, values, 2);
        sub_111860(0.0f, 360.0f, 2.0f, 1.0f);
        sub_111920(10.0f, 0.0f, -44.462f, 1.24f);
        sub_1117F0(0.8f, 0.0f, 1.4f, 0.5f, 1.0f, 4.5f);
        particleDefInit(&dword_78F5A0, (int)&dword_78FC00, 0, 1, 10.0f, 0.0f, 0.314f);
        sub_111510(0.0f, 0.0f, 10.0f, 0.0f);
    }
    {
        float times[5];
        float values[5];

        values[0] = 0.3f;
        values[1] = 0.68f;
        values[2] = 0.7f;
        values[3] = 0.72f;
        values[4] = 0.0f;
        times[0] = 0.0f;
        times[1] = 0.29f;
        times[2] = 0.5f;
        times[3] = 0.77f;
        times[4] = 1.0f;
        emitterDefInit(&dword_78FF80, 2, 1, 1, 0.18f, 772, 0, 1.0f);
        sub_111680(0x65656500, 0x65656500, 0, 0.0f, 0.0f, 0.0f, 0.0f);
        sub_111710(times, values, 5);
        sub_111860(0.01f, 0.0f, 3.0f, 1.0f);
        sub_111920(0.0f, 0.0f, 100.0f, 1.239f);
        sub_1117F0(0.4f, 0.0f, 0.5f, 0.3f, 0.05f, 4.5f);
        particleDefInit(&dword_78F240, (int)&dword_78FF80, 0, 1, 25.0f, 5.0f, 0.3f);
        sub_111510(0.0f, 0.0f, 20.0f, 0.0f);
    }
    {
        float times[4];
        float values[4];

        times[0] = 0.0f;
        times[1] = 0.56f;
        times[2] = 0.36f;
        times[3] = 0.0f;
        values[0] = 0.0f;
        values[1] = 0.07f;
        values[2] = 0.87f;
        values[3] = 1.0f;
        emitterDefInit(&dword_78FEA0, 0, 1, 1, 0.5f, 773, 0, 1.0f);
        sub_111680(0x65656500, 0x65656500, 0, 0.0f, 0.0f, 0.0f, 0.0f);
        sub_111710(values, times, 4);
        sub_111860(0.0f, 360.0f, 1.0f, 0.6f);
        sub_111920(2.5f, 3.84f, -35.0f, 0.0f);
        sub_1117F0(0.5f, 0.0f, 2.0f, 1.0f, 1.0f, 4.5f);
        particleDefInit(&dword_7907E0, (int)&dword_78FEA0, 0, 1, 45.0f, 1.0f, 0.06f);
        sub_111510(1.0f, 0.0f, 600.0f, 3.0f);
        sub_1114F0(0.0f, 0.0f);
    }
    {
        float times[5];
        float values[5];

        values[0] = 0.0f;
        values[1] = 0.62f;
        values[2] = 0.38f;
        values[3] = 0.38f;
        values[4] = 0.0f;
        times[0] = 0.0f;
        times[1] = 0.16f;
        times[2] = 0.51f;
        times[3] = 0.87f;
        times[4] = 1.0f;
        emitterDefInit(&dword_78FB00, 0, 1, 1, 0.5f, 774, 0, 1.0f);
        sub_111680(0x65656500, 0x65656500, 0, 0.0f, 0.0f, 0.0f, 0.0f);
        sub_111710(times, values, 5);
        sub_111860(0.0f, 360.0f, 1.0f, 0.6f);
        sub_111920(3.5f, 0.0f, -50.0f, 0.0f);
        sub_1117F0(0.5f, 0.0f, 3.0f, 1.0f, 1.0f, 4.5f);
        particleDefInit(&dword_7901E0, (int)&dword_78FB00, 0, 1, 45.0f, 1.0f, 0.08f);
        sub_111510(1.0f, 0.0f, 600.0f, 3.0f);
    }
    {
        float times[4];
        float values[4];

        values[0] = 0.74f;
        values[1] = 0.62f;
        values[2] = 0.44f;
        values[3] = 0.0f;
        times[0] = 0.16f;
        times[1] = 0.32f;
        times[2] = 0.47f;
        times[3] = 1.0f;
        emitterDefInit(&dword_78FA00, 0, 1, 1, 0.32f, 773, 0, 1.0f);
        sub_111680(0x65656500, 0x65656500, 0, 0.0f, 0.0f, 0.0f, 0.0f);
        sub_111710(times, values, 4);
        sub_111860(0.0f, 360.0f, 3.0f, 1.0f);
        sub_111920(10.0f, 0.0f, -44.46f, 1.24f);
        sub_1117F0(0.8f, 0.0f, 0.2f, 0.3f, 1.0f, 4.5f);
        particleDefInit(&dword_7908C0, (int)&dword_78FA00, 0, 1, 10.0f, 0.0f, 0.25f);
        sub_111510(0.0f, 0.0f, 10.0f, 0.0f);
    }
    {
        float times[4];
        float values[4];

        values[0] = 0.74f;
        values[1] = 0.62f;
        values[2] = 0.44f;
        values[3] = 0.0f;
        times[0] = 0.16f;
        times[1] = 0.32f;
        times[2] = 0.47f;
        times[3] = 1.0f;
        emitterDefInit(&dword_78FCE0, 0, 1, 1, 0.29f, 774, 0, 1.0f);
        sub_111680(0x65656500, 0x65656500, 0, 0.0f, 0.0f, 0.0f, 0.0f);
        sub_111710(times, values, 4);
        sub_111860(0.0f, 360.0f, 3.0f, 1.0f);
        sub_111920(10.0f, 0.0f, -44.46f, 1.24f);
        sub_1117F0(0.8f, 0.0f, 0.2f, 0.3f, 1.0f, 4.5f);
        particleDefInit(&dword_790140, (int)&dword_78FCE0, 0, 1, 10.0f, 0.0f, 0.25f);
        sub_111510(0.0f, 0.0f, 10.0f, 0.0f);
    }
}

static __forceinline void normalize(Vec3 *v)
{
    float lenSq = v->x * v->x + v->y * v->y + v->z * v->z;

    if (lenSq > 0.0000001f) {
        float s = divSqrt(1.0f, lenSq);

        v->x *= s;
        v->y *= s;
        v->z *= s;
    }
}

/* the six effects of the water where it comes out, sub_1D6420 */
void sub_1D6C10(void)
{
    Vec3 pos0, dir0, pos1, dir1, pos2, dir2, pos3, dir3, pos4, dir4, pos5, dir5;

    pos0.x = -32.111328f;
    pos0.y = 0.657227f;
    pos0.z = 16.202148f;
    dir0.x = -0.998763f;
    dir0.y = 0.049725f;
    dir0.z = 0.4f;
    pos1.x = -31.983398f;
    pos1.y = 0.657227f;
    pos1.z = 16.202148f;
    dir1.x = -0.960439f;
    dir1.y = 0.278492f;
    dir1.z = 0.4f;
    pos2.x = -31.899414f;
    pos2.y = 0.657227f;
    pos2.z = 16.202148f;
    dir2.x = -0.971546f;
    dir2.y = -0.23685f;
    dir2.z = 0.4f;
    pos3.x = -31.899414f;
    pos3.y = 0.657227f;
    pos3.z = 16.202148f;
    dir3.x = -0.920467f;
    dir3.y = -0.39082f;
    dir3.z = 0.4f;
    pos4.x = -31.983398f;
    pos4.y = 0.657227f;
    pos4.z = 16.202148f;
    dir4.x = -0.998763f;
    dir4.y = 0.049725f;
    dir4.z = 0.4f;
    pos5.x = -31.983398f;
    pos5.y = 0.657227f;
    pos5.z = 16.202148f;
    dir5.x = -0.998763f;
    dir5.y = 0.049725f;
    dir5.z = 0.4f;
    normalize(&dir0);
    normalize(&dir1);
    normalize(&dir2);
    normalize(&dir3);
    normalize(&dir4);
    normalize(&dir5);
    sub_111AE0(0, &dword_78F5A0, 0, &pos0, &dir0);
    sub_10EB30(0.5f);
    sub_111AE0(0, &dword_78F240, 0, &pos1, &dir1);
    sub_10EB30(0.5f);
    sub_111AE0(0, &dword_7907E0, 0, &pos2, &dir2);
    sub_10EB30(0.5f);
    sub_111AE0(0, &dword_7901E0, 0, &pos3, &dir3);
    sub_10EB30(0.5f);
    sub_111AE0(0, &dword_7908C0, 0, &pos4, &dir4);
    sub_10EB30(0.5f);
    sub_111AE0(0, &dword_790140, 0, &pos5, &dir5);
    sub_10EB30(0.5f);
}

/* effect 3 just below a place */
void sub_1D7130(Vec3 *pos)
{
    Vec3 up, at;
    float size;

    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    size = randf() + 1.0f;
    at.x = pos->x - up.x * 0.05f;
    at.y = pos->y - up.y * 0.05f;
    at.z = pos->z - up.z * 0.05f;
    sub_378530(0, 3, &at, &up, 0, 0xA80001, 0, 1.0f, size, size, 0);
}

static __inline void putAt3(float x, float y, float z)
{
    *g_vtxOut = x; g_vtxOut++;
    *g_vtxOut = y; g_vtxOut++;
    *g_vtxOut = z; g_vtxOut++;
}

/* a strip of light along the line of the state: bright in the middle, 0.6 high. State 1 it grows, else it fades out.
   FORM UNCERTAIN: the direction and the side of the strip are one vector, x resting in y while it turns, as in the PS2 demo of the same game; the original does not tell,
   with the old x in a float of its own every byte comes out as well. width is our name; with 0.3f written out it does not match */
void sub_1D7200(void)
{
    unsigned int colour;
    int texture, filter, blend, old;
    Vec3 dir, end;
    float width = 0.3f;

    if (!dword_75B0C4->state)
        return;
    colour = 0xFFFF467F;
    texture = texGetId(0);
    dir.x = dword_75B0C4->to.x - dword_75B0C4->from.x;
    dir.y = dword_75B0C4->to.y - dword_75B0C4->from.y;
    dir.z = dword_75B0C4->to.z - dword_75B0C4->from.z;
    if (dword_75B0C4->state == 1) {
        float t = dword_75B0C4->unk24 * 0.95f;

        vecSet(&end, t * dir.x + dword_75B0C4->from.x, t * dir.y + dword_75B0C4->from.y, t * dir.z + dword_75B0C4->from.z);
    } else {
        vecSet(&end, dword_75B0C4->to.x, dword_75B0C4->to.y, dword_75B0C4->to.z);
    }
    normalize(&dir);
    dir.y = dir.x;
    dir.x = dir.z * width;
    dir.z = -dir.y * width;
    if (dword_75B0C4->state == 1) {
        dir.y = 0.6f;
    } else {
        dir.y = dword_75B0C4->unk24 * 0.6f;
        colour = (unsigned int)(MAX(dword_75B0C4->unk24 * 2.0f - 1.0f, 0.0f) * 127.0f) | 0xFFFF4600;
    }
    filter = sub_19D70(2);
    blend = sub_19650(2);
    old = sub_1CD60(0);
    sub_1CD90(2, 146, 0, 6, texture);
    putAt3(dword_75B0C4->from.x - dir.x, dword_75B0C4->from.y, dword_75B0C4->from.z - dir.z);
    colourPut(swapColour(colour));
    uvPut(0.0f, 0.0f);
    putAt3(end.x - dir.x, end.y, end.z - dir.z);
    colourPut(swapColour(colour));
    uvPut(0.0f, 0.0f);
    putAt3(dword_75B0C4->from.x, dword_75B0C4->from.y + dir.y, dword_75B0C4->from.z);
    colourPut(swapColour(0xFFFF4600));
    uvPut(0.0f, 0.0f);
    putAt3(end.x, end.y + dir.y, end.z);
    colourPut(swapColour(0xFFFF4600));
    uvPut(0.0f, 0.0f);
    putAt3(dword_75B0C4->from.x + dir.x, dword_75B0C4->from.y, dword_75B0C4->from.z + dir.z);
    colourPut(swapColour(colour));
    uvPut(0.0f, 0.0f);
    putAt3(end.x + dir.x, end.y, end.z + dir.z);
    colourPut(swapColour(colour));
    uvPut(0.0f, 0.0f);
    sub_1D380();
    sub_19D70(filter);
    sub_19650(blend);
    sub_1CD60(old);
}

/* swing 'RKHS' to and fro */
void sub_1D7750(void)
{
    Prop *prop = propFindByName('RKHS');
    float dt;

    if (dword_4FDEBC > 0.0f && dword_75B4C0 > 6.0f)
        dword_4FDEBC = 5.0f;
    else if (dword_4FDEBC < 0.0f) {
        if (dword_75B4C0 < -6.0f)
            dword_4FDEBC = -5.0f;
        else
            dword_4FDEBC = -10.0f;
    } else
        dword_4FDEBC = 10.0f;
    if (dword_4FDEBC > 0.0f && dword_75B4C0 > 7.0f || dword_4FDEBC < 0.0f && dword_75B4C0 < -7.0f)
        dword_4FDEBC *= -1.0f;
    dt = 1.0f / dword_4E8CEC;
    dt *= dword_4E7944;
    dword_75B4C0 += dt * dword_4FDEBC;
    prop->unk0C0 = dword_75B4C0;
}

void sub_1D7830(void)
{
    int i;

    dword_75B0C4 = memAlloc(80, 1);
    for (i = 355; i <= 378; i++)
        sub_45590(i);
    if (!(g_gameFlags & 0x40)) {
        sub_A5E40(444);
        sub_A5E40(461);
        sub_A5E40(460);
        sub_A5E40(445);
        sub_A5E40(462);
        sub_A5E40(324);
        sub_A5E40(328);
        sub_A5E40(435);
        sub_A5E40(474);
        sub_A5E40(483);
        sub_45590(384);
        sub_45590(325);
        sub_45590(1383);
        sub_45590(313);
    }
}

void sub_1D7900(void)
{
    memset(dword_75B0C4, 0, sizeof(ShoreState));
}

/* distant sounds from all sides; inside: 0 to 1, a guess */
void sub_1D7920(float inside)
{
    float dt = 1.0f / dword_4E8CEC;

    dword_75B0C4->timer -= dt * dword_4E794C;
    if (dword_75B0C4->timer <= 0.0f) {
        float volume = (randf() + 1.0f) * (0.9f - inside);

        if (volume > 0.0f) {
            float angle = randf() * 6.2831855f;
            Vec3 pos;

            pos.x = (float)sin(angle) * 250.0f;
            pos.y = 0.0f;
            pos.z = (float)cos(angle) * 250.0f;
            sub_21C80((int)((syncRand() * (1.0f / 4294967296.0f)) * 23.0f + 0.5f) + 355, 1000.0f, volume, &pos);
        }
        dword_75B0C4->timer = randf() * 40.0f + 10.0f;
    }
}

/* a sound whose volume depends on the rooms the players are in */
void sub_1D7A70(void)
{
    float sum = 0.0f;
    int count = 0;
    int i;

    for (i = 0; i < g_numPlayers; i++) {
        if (g_players[i].controller > -1) {
            switch (g_players[i].view->room) {
            case 21:
            case 22:
            case 24:
            case 44:
                sum += 1.0f;
                break;
            case 45:
                sum += 0.5f;
                break;
            }
            count++;
        }
    }
    approachValue(&dword_75B0C4->volume, sum / count, dword_4E794C * 0.03f);
    sub_468A0(&dword_75B0C4->sound, 0, 313, dword_75B0C4->volume * 2.0f, 50.0f, 1.0f, 0);
    sub_1D7920(dword_75B0C4->volume);
}

void sub_1D7B80(void)
{
    sub_1D7920(0.0f);
}

/* when his animation is over: one explosion, or ten boxes that are thrown up */
void sub_1D7B90(Prop *prop)
{
    if (prop->state && !animSlotIsFinished(prop->obj)) {
        int anim = modelGetAnimFrameInt(prop);

        switch (anim) {
        case 206:
        case 207:
        case 208:
        case 209:
        case 210: {
            int i;

            for (i = 0; i < 10; i++) {
                Vec3 pos, rot, force;
                Prop *box;

                rot.x = RANDS();
                rot.y = RANDS();
                rot.z = RANDS();
                rot.x *= 180.0f;
                rot.y *= 180.0f;
                rot.z *= 180.0f;
                pos.x = (prop->centre.x + prop->pos.x);
                pos.y = prop->centre.y + prop->pos.y;
                pos.z = prop->centre.z + prop->pos.z;
                pos.x += (((syncRand() * 2.3283064e-10f) - 0.5f) * 1.5f) * prop->unk1C0.x;
                pos.y += (((syncRand() * 2.3283064e-10f) - 0.5f) * 1.5f) * prop->unk1C0.y;
                pos.z += (((syncRand() * 2.3283064e-10f) - 0.5f) * 1.5f) * prop->unk1C0.z;
                pos.x += 1.0f;
                box = propCreate(460, &pos, &rot, 0, 0);
                box->body = sub_16C170(box, 1);
                if (box->body) {
                    sub_172760(box->body, box, 6, -1, 0x800);
                    sub_16B790(box->body, 8, -15);
                    pos.x = RANDS();
                    pos.y = RANDS();
                    pos.z = RANDS();
                    pos.x *= prop->unk1C0.x;
                    pos.y *= prop->unk1C0.y;
                    pos.z *= prop->unk1C0.z;
                    force.x = RANDS();
                    force.y = RANDS();
                    force.z = RANDS();
                    force.y *= 50.0f;
                    force.z *= 50.0f;
                    force.x = MAX(absf(force.x * 50.0f), 250.0f) * 10.0f;
                    sub_171100(box->body, &pos, &force);
                } else {
                    propFree(box);
                }
            }
            prop->state = 0;
            break;
        }
        case 189: {
            Vec3 pos, up;

            up.x = 0.0f;
            up.y = 1.0f;
            up.z = 0.0f;
            pos.x = prop->centre.x + prop->pos.x;
            pos.y = prop->centre.y + prop->pos.y;
            pos.z = prop->centre.z + prop->pos.z;
            sub_EFBD0(28, 0, &pos, &up, 0, 0, 0.0f, 1);
            break;
        }
        }
    }
}

void sub_1D8000(void)
{
    emitterDefInit(&dword_75AF28, 2, 1, 1, 1.0f, 772, 0, 1.0f);
    sub_111680(1701143808, 1701143808, 0, 1.0f, 0.0f, 0.0f, 1.0f);
    sub_111860(0.01f, 0.0f, 3.0f, 1.0f);
    sub_111920(0.0f, 0.0f, 100.0f, 1.239f);
    sub_1117F0(0.4f, 0.0f, 0.5f, 0.3f, 0.05f, 4.5f);
    particleDefInit(&dword_75B360, (int)&dword_75AF28, 0, 1, 30.0f, 5.0f, 0.3f);
    sub_111510(0.0f, 0.0f, 200.0f, 0.0f);
}

/* rays from the generator (guess) push away and hurt who is near the middle of the room */
void sub_1D80D0(Prop *prop)
{
    int i;

    if (prop->state && animStateNearEnd(prop->obj, 2.0f)) {
        Vec3 pos, dir;

        dir.x = 0.0f;
        dir.y = 1.0f;
        dir.z = 0.0f;
        pos.x = 0.0f;
        pos.y = 0.05f;
        pos.z = 6.0f;
        sub_111AE0(0, &dword_75B360, 0, &pos, &dir);
        sub_378530(0, 15, &pos, &dir, 0, 0x200000, dword_790640, 2.5f, 1.0f, 1.0f, 0);
        prop->state = 0;
        if (prop->sound22C < 0)
            prop->sound22C = sub_21800(324, &pos);
    }
    if (!prop->state) {
        if (prop->sound22C >= 0) {
            if (dword_7B0C7C->unkF54 != prop->roomNum) {
                sub_45460(prop->sound22C);
                prop->sound22C = -1;
            }
        } else if (dword_7B0C7C->unkF54 == prop->roomNum) {
            prop->sound22C = sub_21800(324, &prop->pos);
        }
        for (i = 0; i < dword_7B54E0[prop->roomNum]; i++) {
            Prop *other = dword_7B5F00[prop->roomNum][i];

            if (!(other->flags & 0x80000000)) {
                Vec3 middle;
                float square;

                middle.x = 0.0f;
                middle.y = 0.0f;
                middle.z = 6.0f;
                square = DISTSQ(&other->pos, &middle);

                if (square < 6.25f) {
                    float inv;
                    Vec3 push, way;

                    way.x = other->pos.x - prop->pos.x;
                    way.y = other->pos.y - prop->pos.y;
                    way.z = other->pos.z - prop->pos.z;
                    inv = 1.0f / (float)sqrt(square);
                    push.x = inv * way.x;
                    push.y = inv * way.y;
                    push.z = inv * way.z;
                    if (other->kind == 8) {
                        Chr *chr = other->chr;

                        if ((!chr || chr->index >= g_numPlayers) && chr->prop->name != 'ROCK') {
                            sub_1252C0(&FIELD(ChrFx, chr, 0xC68), 1.0f, 0);
                        } else {
                            Damage hit;

                            sub_B91F0(&hit);
                            hit.target = other;
                            hit.amount = 0.2f;
                            hit.unk14 = 21;
                            hit.type = 21;
                            hit.position = &other->pos;
                            hit.direction = &push;
                            sub_BB6C0(&hit);
                        }
                    } else {
                        Damage hit;

                        sub_B91F0(&hit);
                        hit.target = other;
                        hit.amount = 0.2f;
                        hit.unk14 = 21;
                        hit.type = 21;
                        hit.position = &other->pos;
                        hit.direction = &push;
                        sub_BB6C0(&hit);
                    }
                }
            }
        }
    }
}

/* the floor falls to pieces: twelve props with one part each */
void sub_1D83F0(void)
{
    Prop *floor = propFindByName('FLOR');
    Vec3 rot;
    int i;

    if (floor) {
        rot.x = floor->unk0C0;
        rot.y = floor->heading;
        rot.z = floor->unk0C8;
        for (i = 0; i < 12; i++) {
            Prop *prop = sub_A6EC0(floor->kind, floor->modelNum, &floor->pos, &rot, 0, 0);

            prop->obj->shownParts = 1 << (i + 1);
            prop->body = sub_16C170(prop, 2);
            if (prop->body) {
                sub_172760(prop->body, prop, 9, -1, 0);
                sub_16B790(prop->body, 8, -15);
                sub_167880(prop->body);
            }
            sub_AE240(prop, 8.0f, 8);
        }
        propFree(floor);
    }
}

static __inline Vec3 *vecMake(Vec3 *v, float x, float y, float z)
{
    v->x = x;
    v->y = y;
    v->z = z;
    return v;
}

/* the floor 'ATFL' falls to pieces: ten props with one part each, pushed down by a force */
void sub_1D84E0(void)
{
    Vec3 force;
    Prop *floor = propFindByName('ATFL');
    Vec3 rot;
    int i;

    if (floor) {
        rot.x = floor->unk0C0;
        rot.y = floor->heading;
        rot.z = floor->unk0C8;
        for (i = 0; i < 10; i++) {
            Prop *prop = sub_A6EC0(floor->kind, floor->modelNum, &floor->pos, &rot, 0, 0);

            prop->obj->shownParts = 1 << (i + 1);
            prop->body = sub_16C170(prop, 2);
            if (prop->body) {
                sub_172760(prop->body, prop, 9, -1, 0x20040);
                sub_16B790(prop->body, 8, -15);
                sub_16C710(prop->body, (Vec3 *)&dword_7B0C7C->unk0A8, vecMake(&force, 0.0f, -784.80005f, 0.0f));
            }
            sub_AE240(prop, 8.0f, 8);
        }
        propFree(floor);
    }
}

/* random point next to the trees */
void sub_1D8600(int unused, Vec3 *pos)
{
    Prop *tree = propFindByName('TREE');
    float r = randf();

    pos->x = r * 0.0f + tree->pos.x;
    pos->y = r * 4.4f + tree->pos.y;
    pos->z = r * 21.0f + tree->pos.z;
}

/* the effects of the falling tree */
void sub_1D8660(void)
{
    Vec3 zero, one, pos;

    one.x = 1.0f;
    one.y = 1.0f;
    one.z = 1.0f;
    zero.x = 0.0f;
    zero.y = 0.0f;
    zero.z = 0.0f;
    pos.x = 0.0f;
    pos.y = 0.2f;
    pos.z = -0.3f;
    emitterDefInit(&dword_78FDC0, 5, 0, 1, 5.0f, 949, 0, 1.0f);
    sub_111680(0x19200E00, 0x19200E00, 0, 0.5f, 0.0f, 0.0f, 0.7f);
    sub_1117F0(0.3f, 0.0f, 0.35f, 0.0f, 1.0f, 0.5f);
    sub_111920(0.0f, 1.0f, 1.0f, 0.0f);
    sub_111860(0.0f, 6.2831855f, 0.0f, 0.0f);
    sub_1118A0(&zero, &one, &zero, &zero);
    particleDefInit(&dword_78F2E0, (int)&dword_78FDC0, 7, 0x8007, 10.0f, 0.0f, 0.5f);
    sub_111510(0.0f, 0.0f, 250.0f, 0.0f);
    sub_1115D0((int)sub_1D8600);
    emitterDefInit(&dword_790060, 2, 1, 1, 1.0f, 772, 0, 1.0f);
    sub_111680(0x15157F00, 0x65656F00, 0, 1.0f, 0.0f, 0.0f, 1.0f);
    sub_111860(0.01f, 0.0f, 3.0f, 1.0f);
    sub_111920(0.0f, 0.2f, 100.0f, 1.239f);
    sub_1117F0(0.4f, 0.0f, 0.5f, 0.3f, 0.05f, 4.5f);
    fieldDefInit(&dword_790880, &pos, 0.3f, 656, 0xC8C8FFFF, 0x0000A000, 300.0f, 600.0f, 0.3f, 0.3f);
    sub_111A10(0.6f, 0, 0x7F7F7F1E);
    particleDefInit(&dword_78F500, (int)&dword_790060, 0, 7, 20.0f, 20.0f, 0.3f);
    sub_111510(0.0f, 0.0f, 200.0f, 0.0f);
    sub_111550((int)&dword_790880);
}

/* the tree falls: unk0C8 is its angle, state 1 while it does */
void sub_1D88B0(Prop *prop)
{
    float dt, before;
    double angle;

    if (dword_4E7944 && prop->state) {
        before = prop->timer;
        dt = 1.0f / dword_4E8CEC;
        prop->timer = dt * dword_4E794C + before;
        angle = (exp(prop->timer * 1.1785715f) - 1.0) * 0.0064353;
        prop->unk0C8 = (float)(angle * 57.29577791868204);
        if (prop->timer > 1.0f && before <= 1.0f)
            sub_1D7130(&prop->pos);
        if (prop->unk0C8 > 80.0f) {
            Vec3 up;

            up.x = 0.0f;
            up.y = 1.0f;
            up.z = 0.0f;
            sub_111AE0(0, &dword_78F2E0, 0, &prop->pos, &up);
            prop->unk0C8 = 80.0f;
            prop->state = 0;
            prop->unk0E0 *= -0.1f;
        }
    }
}

void sub_1D89E0(void)
{
    Prop *prop = dword_7B0C7C->prop;
    sub_D4B00(prop->player, sub_C6100('TFLC'), 0, 4, 0, 0);
}

void sub_1D8A10(void)
{
    Prop *prop = propFindByName('TREE');
    Vec3 up;

    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    if (prop) {
        sub_1D8660();
        prop->unk0C8 = 0.1f;
        prop->unk0E0 = 0.0f;
        prop->unk032 = 2;
        prop->state = 1;
        prop->timer = 0.0f;
        sub_111AE0(0, &dword_78F500, 0x1000, &prop->pos, &up);
        sub_A5CE0(prop, 3, sub_1D88B0);
    }
}

/* swings on a hinge until it has bounced often enough: unk0E0 is its speed, state counts */
void sub_1D8AB0(Prop *prop)
{
    float dt;

    if (dword_4E7944) {
        prop->unk0C0 += 90.0f;
        dt = 1.0f / dword_4E8CEC;
        prop->timer += dt * dword_4E7944;
        prop->unk0E0 += sineOf(DEG(prop->unk0C0)) * 50.0f;
        dt = 1.0f / dword_4E8CEC;
        dt *= dword_4E7944;
        prop->unk0C0 += dt * prop->unk0E0;
        if (!prop->state && prop->unk0C0 > 15.0f) {
            sub_46A00(379, 0.25f, 0.9f, 1.1f);
            prop->state++;
            sub_462B0(4);
        }
        if (prop->unk0C0 > 90.0f) {
            prop->unk0C0 = 90.0f;
            prop->unk0E0 *= -0.1f;
            prop->state++;
        }
        if (prop->state > 11)
            sub_A5CE0(prop, 3, 0);
        prop->unk0C0 -= 90.0f;
        prop->flags018 |= 2;
    }
}

void sub_1D8C40(void)
{
    Prop *trap = propFindByName('TRAP');

    if (trap) {
        trap->unk0C0 = -88.0f;
        trap->unk0E0 = 0.0f;
        trap->unk032 = 2;
        trap->state = 0;
        sub_A5CE0(trap, 3, sub_1D8AB0);
    }
}

/* something with two doors: state 4 leaves a pick-up in it, which data points to */
void sub_1D8C90(Prop *prop)
{
    switch (prop->state) {
    case 4: {
        Mtx m;
        Vec3 pos;
        Prop *item;
        int kind;

        sub_A14B0(&m, prop, 0, 0);
        pos.x = 0.0f;
        pos.y = 0.0f;
        pos.z = 0.0f;
        if (prop->modelNum == 390) {
            pos.y = 0.5f;
        } else {
            int side = (syncRand() & 1) * 2 - 1;

            pos.y += 0.16f;
            pos.x += 0.15f;
            pos.z += side * 0.7f;
        }
        matRotateVec(&m, &pos);
        pos.x += prop->centre.x + prop->pos.x;
        pos.y += prop->pos.y;
        pos.z += prop->centre.z + prop->pos.z;
        kind = prop->setup->unk04 == 'HLTH' ? 8 : 16;
        item = sub_C1950(0, kind, 5, 0, &pos, sub_BDA30(3), 0, 0, 0, 0);
        item->flags &= ~2;
        prop->data = item;
        item->heading = prop->heading;
    }
    case 2:
    case 3:
        prop->state = 0;
        break;
    default:
        prop->state = 2;
        break;
    }
}

/* its doors: state 0 opening, 1 open, 2 closing, 3 closed */
void sub_1D8E20(Prop *prop)
{
    float dt;

    if (prop->data && ((Prop *)prop->data)->flags & 0x80000000)
        prop->data = 0;
    switch (prop->state) {
    case 0:
        dt = 1.0f / dword_4E8CEC;
        prop->timer += dt * dword_4E7944;
        if (prop->data && prop->timer >= 0.9239978f)
            ((Prop *)prop->data)->flags |= 2;
        if (prop->timer >= 1.8479956f) {
            prop->state = 1;
            prop->timer = 1.8479956f;
        }
        break;
    case 2:
        dt = 1.0f / dword_4E8CEC;
        prop->timer -= dt * dword_4E7944;
        if (prop->data && prop->timer <= 0.9239978f)
            ((Prop *)prop->data)->flags &= ~2;
        if (prop->timer <= 0.0f) {
            prop->state = 3;
            prop->timer = 0.0f;
        }
        break;
    case 3:
        return;
    }
    prop->flags018 |= 2;
}

void sub_1D8F50(Prop *prop)
{
    Vec3 axis;

    axis.x = 0.0f;
    axis.y = 1.0f;
    axis.z = 0.0f;
    if (prop->modelNum == 390) {
        sub_153240(prop->obj->mtx);
        sub_153240(prop->obj->mtx + 16);
        sub_1536E0(prop->obj->mtx + 32, 0.0f - prop->timer, &axis, partPoints(prop->obj->model, 1) + 2);
        sub_1536E0(prop->obj->mtx + 48, prop->timer, &axis, partPoints(prop->obj->model, 1));
    } else {
        sub_153240(prop->obj->mtx);
        sub_153240(prop->obj->mtx + 16);
        sub_1536E0(prop->obj->mtx + 32, prop->timer, &axis, partPoints(prop->obj->model, 1));
        sub_1536E0(prop->obj->mtx + 48, 0.0f - prop->timer, &axis, partPoints(prop->obj->model, 1) + 2);
    }
    prop->flags |= 0x200000;
}

/* these props have flag 1 only in some of their animations */
void sub_1D90D0(void)
{
    Prop *props[12];
    int i;

    props[0] = propFindByName('DZ01');
    props[1] = propFindByName('DZ02');
    props[2] = propFindByName('DZ03');
    props[3] = propFindByName('DZ04');
    props[4] = propFindByName('DZ05');
    props[5] = propFindByName('DZ06');
    props[6] = propFindByName('DZ07');
    props[7] = propFindByName('DZ08');
    props[8] = propFindByName('DZ09');
    props[9] = propFindByName('DZ10');
    props[10] = propFindByName('TBL1');
    props[11] = propFindByName('TBL2');
    for (i = 0; i < 12; i++) {
        if (props[i]) {
            AnimSlot *slot = modelGetAnimSlot(props[i]);

            dword_75B14C[i] = 1;
            if (slot->anim == 346)
                props[i]->flags &= ~1;
            else if (slot->anim == 345 || slot->anim == 347)
                props[i]->flags |= 1;
        } else if (dword_75B14C[i] == 1) {
            dword_75B14C[i] = 2;
        }
    }
}

/* damage of the panels 'PAN1' to 'PAN3', which hang on joints of their own */
void sub_1D91F0(Damage *hit)
{
    int joint, id;

    switch (hit->target->name) {
    case 'PAN1':
        id = 'pan1';
        break;
    case 'PAN2':
        id = 'pan2';
        break;
    case 'PAN3':
        id = 'pan3';
        break;
    default:
        return;
    }
    joint = sub_16B8C0(id);
    if (joint >= 0) {
        if (hit->unk24 == 23 || hit->amount > 0.9f)
            jointFree(joint);
        else
            sub_257760(hit);
    }
    sub_1711D0(hit, 0);
}

/* 'JBTH' takes and drops his weapon in step with his animations */
void sub_1D9270(void)
{
    Prop *prop = sub_15BA10('JBTH');

    if (prop) {
        AnimSlot *slot = modelGetAnimSlot(prop);

        if (sub_61570(prop, 1)) {
            if (slot->anim == 383) {
                Chr *chr = prop->chr;

                chr->unk094 = 62;
                chr->unk54C[0] = 0;
            }
            if (slot->anim == 391) {
                Chr *chr = prop->chr;

                chr->unk54C[62] = 0;
                chr->unk094 = 0;
            }
            if (slot->anim == 319) {
                Chr *chr = prop->chr;

                chr->unk094 = 53;
                chr->unk54C[0] = 0;
                sub_1BA220(chr, 9, 1000);
            }
            if (slot->anim == 320) {
                Chr *chr = prop->chr;

                chr->unk54C[53] = 0;
                chr->unk094 = 0;
            }
            if (slot->anim == 401) {
                Chr *chr = prop->chr;

                chr->unk54C[53] = 0;
                chr->unk094 = 0;
            }
            if (slot->anim == 400) {
                Chr *chr = prop->chr;

                chr->unk094 = 53;
                chr->unk54C[0] = 0;
                sub_1BA220(chr, 9, 1000);
            }
        }
    }
}

/* light from the place of 'TREE' over the whole screen, three shapes between the place and the borders */
void sub_1D9370(void)
{
    Prop *prop = propFindByName('TREE');
    Vec3 pos, rot;
    float t, s, middle, width;
    int start[2], at[2], filter, blend;
    unsigned int colour;

    if (prop && prop->state && prop->unk0C8 < 0.12f) {
        pos.x = -15.2f;
        pos.y = 32.0f;
        pos.z = -36.88f;
        rot.y = -2.08f;
        rot.z = -26.25f;
        s = prop->unk0C8 * 8.333334f;
        start[0] = dword_4E8CF0 / 2;
        start[1] = dword_4E8CF4;
        at[0] = start[0];
        rot.x = 0.0f;
        at[1] = dword_4E8CF4;
        t = s * s;
        if (t >= 0.0f) {
            t = 1.0f - t;
            sub_12B7B0(&pos, &rot);
            casingSetScale(1.2f);
            sub_12B940(6.5f);
        }
        colour = ((unsigned int)(t * 127.0f) << 24) | 0x7F3030;
        worldToScreenI(&rot.x, &at[0], &at[1], 0, 1);
        filter = sub_19D70(2);
        blend = sub_19650(0);
        sub_1ED50(texGetId(0));
        middle = (float)start[0];
        sub_1C140(0.01f, 0.0f, 0.0f, middle, 0.0f, 0.0f, (float)dword_4E8CF4, (float)at[0], (float)at[1], 0, 0, 16, 0, 0, 16, 16, 16,
            0, colour, 0, colour);
        width = (float)dword_4E8CF0;
        sub_1C140(0.01f, middle, 0.0f, width, 0.0f, (float)at[0], (float)at[1], width, (float)dword_4E8CF4, 0, 0, 16, 0, 0, 16, 16, 16,
            colour, 0, colour, 0);
        sub_1B560(0, dword_4E8CF4, at[0], at[1], dword_4E8CF0, dword_4E8CF4, 0, 0, 16, 16, 0, 0, 0, swapColour(colour), 0);
        sub_19D70(filter);
        sub_19650(blend);
    }
}

static __inline float wormSpeed(Worm *worm, float left)
{
    return (((1 - worm->turns) + left) * 0.5f) * 10.0f;
}

/* the ripple in the water about a worm, three rings of 20 points: pass 0 the water with what is behind it, pass 1 the foam */
void sub_1D9B80(Worm *worm, int pass)
{
    float screen[60][2];
    Prop *prop = dword_78FAE0[worm - dword_75B4B4];
    float angle = worm->angle;
    Vec4 points[60], under[60];
    float size = worm->size;
    float alpha = size * 3.3333333f;
    unsigned int colour;
    Vec3 pos;
    int i;

    alpha *= 127.0f;
    alpha = 127.0f > alpha ? alpha : 127.0f;
    colour = ((unsigned int)alpha & 0xFF) | 0x110F0C00;
    pos.x = worm->pos.x;
    pos.y = worm->pos.y;
    pos.z = worm->pos.z;
    if (worm->state == 15 || worm->state == 12) {
        if (modelIsPlaying(prop, 409) || modelIsPlaying(prop, 406))
            sub_10EB90(worm->emitter, wormSpeed(worm, 1.0f - modelGetAnimProgress(prop)));
        else
            sub_10EB90(worm->emitter, 0.0f);
    } else {
        sub_10EB90(worm->emitter, 0.1f);
    }
    for (i = 0; i < 60; i++) {
        points[i].x = dword_790280[i].x;
        points[i].z = dword_790280[i].z;
        points[i].y = dword_790280[i].y * size;
        if (i < 20) {
            points[i].x *= size * 0.25f + 1.2f;
            points[i].z *= size * 0.25f + 1.2f;
        }
        points[i].x += pos.x;
        points[i].y += pos.y;
        points[i].z += pos.z;
        if (i < 40) {
            float sx, sy, before;

            if (i < 20) {
                float scale = size * 0.25f + 1.2f;

                under[i].x = dword_78F640[i].x * scale + pos.x;
                under[i].y = dword_78F640[i].y + pos.y;
                under[i].z = dword_78F640[i].z * scale + pos.z;
            } else {
                under[i].x = dword_78F640[i].x + pos.x;
                under[i].y = dword_78F640[i].y + pos.y;
                under[i].z = dword_78F640[i].z + pos.z;
            }
            worldToScreenF(&under[i].x, &screen[i][0], &screen[i][1], 0, 0);
            screen[i][0] = sub_560E0(-6, screen[i][0]);
            sx = screen[i][0];
            before = screen[i][1];
            sy = sub_56120(-6, before);
            if (dword_78F588 != dword_78F58C && dword_7B0CC0->unk27C.x > -53.9f) {
                float limit = ((dword_4E8CF0 * sx - dword_78F588) / (dword_78F58C - dword_78F588)
                    * (dword_78F62C - dword_78F628) + dword_78F628) / dword_4E8CF4 - 0.005f;

                if (sy > limit)
                    sy = limit;
            }
            screen[i][1] = sy;
        } else {
            screen[i][0] = 0.0f;
            screen[i][1] = 0.0f;
        }
    }
    if (!pass) {
        sub_1CD90(2, 146, 0, 42, -8);
        for (i = 0; i < 21; i++) {
            unsigned int k = (unsigned int)i % 20;

            vertexPut(&points[k], 0x7F7F7F7F);
            uvPut(screen[k][0], screen[k][1]);
            vertexPut(&points[k + 20], 0x7F7F7F7F);
            uvPut(screen[k + 20][0], screen[k + 20][1]);
        }
        sub_1D380();
    } else {
        sub_19D70(1);
        sub_1C720(texGetId(822));
        sub_1CD90(2, 146, 0, 42, -8);
        for (i = 0; i <= 20; i++) {
            unsigned int k = (unsigned int)i % 20;
            unsigned int swapped = (((colour << 16) | (colour & 0xFF00)) << 8) | (((colour & 0xFF0000) | (colour >> 16)) >> 8);
            float turn = i * 0.15707964f;

            vertexPut(&points[k + 20], swapped);
            uvPut(cosineOf(turn), sineOf(turn));
            vertexPut(&points[k + 40], swapped);
            uvPut(0.0f, 0.0f);
        }
        sub_1D380();
        if (prop) {
            Vec3 offset;

            sub_1D5C30(prop, &offset);
            if (worm->unk44C != 2) {
                prop->unk032 = 1;
                prop->flags |= 0x1000;
                prop->pos.x = pos.x - offset.x;
                prop->pos.z = pos.z - offset.z;
                prop->pos.y = pos.y - prop->unk1C0.y * 0.019999981f;
                prop->heading = angle * 57.295776f;
                prop->unk0C4 = angle * 57.295776f;
            } else {
                prop->unk032 = 1;
                prop->flags |= 0x1000;
                prop->pos.x = -62.314f;
                prop->pos.y = 0.0f;
                prop->pos.z = 16.9f;
                prop->heading = 0.0f;
                prop->unk0C4 = 0.0f;
            }
        }
    }
}

/* the planks get bodies */
void sub_1D9600(void)
{
    Prop *list[9];
    Vec3 speed;
    int n;

    speed.x = 0.0f;
    speed.y = 0.0f;
    speed.z = 400.0f;
    n = propGroupList('PLNK', list, 9);
    while (n > 0) {
        n--;
        if (!list[n]->body) {
            list[n]->body = sub_16C170(list[n], 1);
            if (list[n]->body) {
                sub_172760(list[n]->body, list[n], 9, -1, 0);
                sub_167880(list[n]->body);
                sub_16C8F0(list[n]->body, &speed);
            }
        }
    }
}

void sub_1D96C0(Prop *prop)
{
    if (sub_468A0(&prop->sound22C, sub_A5A60(prop), 384, 1.3f, 5.0f, 1.0f, 0))
        prop->flags018 |= 0x40;
}

int sub_1D9700(Prop *prop, int event)
{
    if (event == 6) {
        prop->flags09C &= ~2;
        sub_121BF0((char *)prop->mover + 0xC68);
    }
    return 0;
}

/* set up the props of the level as they are made */
void sub_1D9730(Prop *prop, PropSetup *setup)
{
    int joint, point, name;

    switch (prop->modelNum) {
    case 387:
        return;
    case 400:
        sub_A5CE0(prop, 3, sub_1D96C0);
        break;
    case 445:
        prop->state = 1;
        sub_A5CE0(prop, 3, sub_1D7B90);
        break;
    case 458:
        if (!dword_75B4C4) {
            dword_75B4C4 = 1;
            prop->obj->shownParts = 0x3FFE;
            prop->pos.y = 5.999f - prop->centre.y - prop->unk1C0.y;
        }
        break;
    case 459:
        if (!dword_75B4C8) {
            dword_75B4C8 = 1;
            prop->obj->shownParts = 0x1FFE;
        }
        break;
    case 461:
        prop->state = 1;
        sub_A5CE0(prop, 3, sub_1D80D0);
        break;
    case 448: case 449: case 450: case 451:
    case 452: case 453: case 454: case 455:
        prop->flags |= 0x410;
        prop->maxHealth = 0.0f;
        prop->health = 0.0f;
        if (prop->body)
            sub_16B790(prop->body, 8, 1);
        break;
    case 441:
        prop->unk1DC = 3.0f;
        sub_9E720(prop, sub_BD650);
        if (prop->body)
            sub_168160(prop->body, 240);
        break;
    case 439:
        prop->flags09C |= 0x4000;
        break;
    case 392:
        prop->flags09C |= 0x80000;
        prop->unk032 = 2;
        sub_A5CE0(prop, 3, sub_1D7750);
        break;
    case 390:
    case 395:
        sub_966E0(prop->obj, 1, 0.0f);
        prop->flags |= 4;
        if (setup->unk04 == 'HLTH' || setup->unk04 == 'ARMR')
            prop->state = 4;
        else
            prop->state = 3;
        prop->timer = 0.0f;
        prop->data = 0;
        sub_A5CE0(prop, 3, sub_1D8E20);
        sub_A5CE0(prop, 2, sub_1D8F50);
        sub_A5CE0(prop, 0, sub_1D8C90);
        break;
    case 418:
        switch (setup->unk00) {
        case 'MBB1':
            point = 1;
            name = 'ml1j';
            break;
        case 'MBB2':
            point = 2;
            name = 'ml2j';
            break;
        case 'MBB3':
            point = 3;
            name = 'ml3j';
            break;
        case 'MBB4':
            point = 4;
            name = 'ml4j';
            break;
        default:
            return;
        }
        joint = sub_16B1C0(prop->body, 0, &sub_877C0(18, point)->x);
        sub_16B850(joint, name);
        sub_16B7E0(joint, 0.08f);
        break;
    case 446:
        if (prop->body) {
            switch (setup->unk00) {
            case 'PAN1':
                point = 0;
                name = 'pan1';
                break;
            case 'PAN2':
                point = 1;
                name = 'pan2';
                break;
            case 'PAN3':
                point = 2;
                name = 'pan3';
                break;
            default:
                return;
            }
            joint = sub_16B1C0(prop->body, 0, &sub_877C0(16, point)->x);
            sub_16B850(joint, name);
            sub_16B7E0(joint, 0.04f);
            sub_9E720(prop, sub_1D91F0);
            prop->flags09C |= 0x8000000;
        }
        break;
    }
}

/* find the prop of a worm and set it up */
static void sub_1D9AF0(int worm)
{
    Prop *prop = sub_15BA10(worm + 'WRM1');

    if (prop) {
        sub_A5CE0(prop, 3, 0);
        sub_A5CE0(prop, 4, 0);
        sub_A5CE0(prop, 12, sub_1D5E20);
        prop->flags |= 0x70;
        prop->roomNum = 24;
        prop->rooms[0] = 24;
        prop->numRooms = 1;
        prop->pos.y -= 5.0f;
        sub_9E720(prop, sub_1D1F30);
        dword_78FAE0[worm] = prop;
        prop->health = 12.1f;
        prop->maxHealth = 12.1f;
    }
}

#define SQ(x) ((x) * (x))
#define SQ_(x) (x) * (x)                                /* only inside a sum: without the parentheses the terms are read in another order */
#define SECONDS ((1.0f / dword_4E8CEC) * dword_4E7944)
#define PLAYER_POS(i) ((Vec3 *)&g_players[i].unk0A8)
#define DIST_SQ(a, b) ((SQ((a).x - (b).x) + SQ_((a).z - (b).z)) + SQ_((a).y - (b).y))
#define DIST_SQ2(a, b) (SQ((a).x - (b).x) + SQ((a).y - (b).y) + SQ((a).z - (b).z))

static __forceinline float length3(float x, float y, float z)
{
    return ((float)sqrt(x * x + y * y + z * z));
}

static __forceinline float square(float x)
{
    return x * x;
}

static __forceinline float flatSquared(float x, float z)
{
    return x * x + z * z;
}

static __forceinline float flatDistance(Vec3 *a, Vec3 *b)
{
    float z = a->z - b->z, x = a->x - b->x;

    return ((float)sqrt(x * x + z * z));
}

static __inline float vecLength(Vec3 *v) { return (float)sqrt(v->x * v->x + v->y * v->y + v->z * v->z); }
static __inline float vecLengthFlat(Vec3 *v) { return (float)sqrt(v->x * v->x + v->z * v->z); }

/* turned towards one of the players nearby, who looks at it too? */
static int sub_1D2160(Worm *worm)
{
    int i;

    for (i = 0; i < g_numPlayers; i++) {
        float dist = (worm->pos.x - g_players[i].unk0A8) * (worm->pos.x - g_players[i].unk0A8) + SQ(worm->pos.z - g_players[i].unk0B0);

        if (dist < 225.0f && dist > 16.0f) {
            Vec3 d, ahead;
            float dot;

            ahead.x = sineOf(worm->heading);
            ahead.y = 0.0f;
            ahead.z = cosineOf(worm->heading);
            d.x = g_players[i].unk0A8 - worm->pos.x;
            d.y = g_players[i].unk0AC - worm->pos.y;
            d.z = g_players[i].unk0B0 - worm->pos.z;
            dot = ahead.x * d.x + ahead.z * d.z;
            if (dot > 0.0f && dot / vecLength(&d) > 0.5f) {
                Vec3 d, ahead;

                d.x = worm->pos.x - g_players[i].unk0A8;
                d.z = worm->pos.z - g_players[i].unk0B0;
                ahead.x = sineOf(DEG(g_players[i].yaw));
                ahead.y = 0.0f;
                ahead.z = cosineOf(DEG(g_players[i].yaw));
                dot = ahead.x * d.x + ahead.z * d.z;
                if (dot > 0.0f && dot / vecLengthFlat(&d) > 0.9f)
                    return 1;
            }
        }
    }
    return 0;
}

static __forceinline float wrapPi(float a)
{
    while (a <= -3.1415927f)
        a += 6.2831855f;
    while (a > 3.1415927f)
        a -= 6.2831855f;
    return a;
}

static __forceinline void wormAnim(Prop *prop, int anim)
{
    if (!modelIsPlaying(prop, anim))
        sub_5F460(prop, anim, 0.0f, 1.0f);
}

static __forceinline void wormSound(int id, Vec3 *pos)
{
    SoundRequest sound;

    sub_45390(&sound);
    sound.volume = 1.5f;
    sound.hasPos = 1;
    sound.id = id;
    sound.pos.x = pos->x;
    sound.pos.y = pos->y;
    sound.pos.z = pos->z;
    sub_45820(&sound);
}

/* is another one near, out of the water? */
static __forceinline int wormCrowded(Worm *worm)
{
    int i;

    for (i = 0; i < 5; i++) {
        Worm *other = &dword_75B4B4[i];

        if (worm != other && other->state >= 8
                && SQ(other->place.x - worm->pos.x) + SQ_(other->place.z - worm->pos.z) < 4.8f)
            return 1;
    }
    return 0;
}

/* back under the water */
static __forceinline void wormSink(Worm *worm)
{
    int i;

    dword_75B4B8--;
    worm->state = 6;
    worm->size = -1.1f;
    for (i = 0; i < 64; i++) {
        worm->trail[i].x = worm->pos.x;
        worm->trail[i].y = worm->pos.y;
        worm->trail[i].z = worm->pos.z;
        worm->trail[i].y += worm->size;
    }
}

/* shakes the players within 10 */
static __forceinline void wormShake(Worm *worm, float strength)
{
    int i;

    for (i = 0; i < g_numPlayers; i++) {
        float dist = vecDistance(&worm->pos, PLAYER_POS(i));
        float amount = (1.0f - MIN(dist * 0.1f, 1.0f)) * strength;

        playerSetShake(&g_players[i], amount * 0.4f, amount * 0.06f, 1.0f / dword_4E8CEC);
        g_players[i].unkFBC += amount * 0.2f;
        g_players[i].unkFC0 = 0.1f;
    }
}

/* how far the head is out of the water */
static __forceinline float wormHeight(Worm *worm, Prop *prop)
{
    float y = prop->obj->mtx[7 * 16 + 13];

    if (worm->unk44C == 2)
        y = prop->obj->mtx[13] + 4.0f;
    return y * 0.25f;
}

/* what the jaws reach; 1 when that is something */
static __forceinline Prop *wormBite(Prop *prop, Vec3 *hitPos, Vec3 *normal)
{
    float m[16];
    Vec3 dir, from;

    from.x = prop->obj->mtx[6 * 16 + 12];
    from.y = prop->obj->mtx[6 * 16 + 13];
    from.z = prop->obj->mtx[6 * 16 + 14];
    dir.x = prop->obj->mtx[7 * 16 + 12] - from.x;
    dir.y = prop->obj->mtx[7 * 16 + 13] - from.y;
    dir.z = prop->obj->mtx[7 * 16 + 14] - from.z;
    sub_1534E0(m, prop->pos.x, prop->pos.y, prop->pos.z, DEG(prop->heading));
    matTransformPoint(m, &from);
    matRotateVec(m, &dir);
    from.x += dir.x * 2.0f;
    from.y += dir.y * 2.0f;
    from.z += dir.z * 2.0f;
    dir.x *= 4.0f;
    dir.y *= 4.0f;
    dir.z *= 4.0f;
    dir.y *= 0.1f;
    return sub_88C60(prop->roomNum, &from, &dir, 0, hitPos, normal, 0, -9, 0, 0);
}

static __forceinline void wormDamage(Prop *prop, Prop *target, Vec3 *hitPos, Vec3 *normal, Vec3 *back)
{
    Damage hit;

    sub_B91F0(&hit);
    hit.position = hitPos;
    hit.attacker = prop;
    hit.weapon = prop;
    hit.unk0C = prop;
    hit.type = 0;
    hit.unk14 = 0;
    hit.direction = back;
    hit.unk2C = normal;
    hit.target = target;
    hit.amount = 0.8f;
    sub_BB6C0(&hit);
}

static __inline int glowLasts(ChrFx *fx, float time)
{
    if (!fx)
        return 0;
    return fx->glowLength - fx->glowTime < time;
}

/* in front of it and within 8? */
static __forceinline int wormReaches(Worm *worm, int player, int biting)
{
    float x = g_players[player].unk0A8 - worm->pos.x;
    float z = g_players[player].unk0B0 - worm->pos.z;
    Vec3 ahead;

    ahead.x = sineOf(worm->angle);
    ahead.y = 0.0f;
    ahead.z = cosineOf(worm->angle);
    if (!(biting && worm->bitten) && (ahead.x * x + ahead.z * z < 0.0f || x * x + z * z > 64.0f))
        return 0;
    return 1;
}

/* draw what belongs to rooms 20 and 24: the beam, and the worms with what is under the water */
void sub_1DA990(void)
{
    Vec3 left, right;
    int i;

    sub_1D9370();
    if (g_roomVisible[20])
        sub_1D7200();
    if (g_roomVisible[24] && dword_75B4BC) {
        sub_1C720(-6);
        sub_19650(4);
        sub_1D2690(&left, &right);
        worldToScreenF(&left.x, &dword_78F588, &dword_78F628, 0, 0);
        worldToScreenF(&right.x, &dword_78F58C, &dword_78F62C, 0, 0);
        for (i = 0; i < 5; i++) {
            Worm *worm = &dword_75B4B4[i];

            if (worm->state < 8 && worm->state != 4 && worm->state != 7)
                sub_1D2800(worm);
            if (worm->state >= 8)
                sub_1D9B80(worm, 0);
        }
        for (i = 0; i < 5; i++) {
            Worm *worm = &dword_75B4B4[i];

            if (worm->state >= 8)
                sub_1D9B80(worm, 1);
            if (worm->state < 8 && worm->state != 4 && worm->state != 7)
                sub_1D5380(worm, 1);
        }
    }
}

/* the five worms: they swim along a round of path nodes, go after the players, come out of the water and bite.
   Worm.state: 0 to a player, 1 to 3 along the nodes, 4 dead, 5 it dives, 6 it comes back, 7 it waits, 8 to 16 out of the water; the meanings are guesses from the code.
   How the distance between two worms is split up (flatSquared and square) is a guess: the original shows the order in which the values are made, not the names.
   Without the two helpers 6 instructions differ, and more in registers only; with normalize() in place of the normalising written out three more (1DB61F, 1DB624, 1DB630). The file's DIST_SQ in this text is no match either */
void sub_1DAAB0(void)
{
    float min[3] = { -77.2f, -3.4028235e38f, -6.0f };
    float max[3] = { -55.7f, 3.4028235e38f, 39.5f };
    int nearest = 0;
    int heard = 0;
    int i, k;
    if (!dword_75B4BC)
        return;
    if (!g_roomVisible[24] && !dword_4FDC20)
        return;
    for (i = 0; i < 5; i++) {
        if (dword_75B4B4[i].state != 4) {
            float dx = dword_75B4B4[i].pos.x - dword_75B4B4[i].prev.x;
            float dy = dword_75B4B4[i].pos.y - dword_75B4B4[i].prev.y;
            float dz = dword_75B4B4[i].pos.z - dword_75B4B4[i].prev.z;
            float speed;

            dword_75B4B4[i].prev.x = dword_75B4B4[i].pos.x;
            dword_75B4B4[i].prev.y = dword_75B4B4[i].pos.y;
            dword_75B4B4[i].prev.z = dword_75B4B4[i].pos.z;
            speed = length3(dx, dy, dz) * dword_4E8CEC / dword_4E7944 * 0.25f;
            if (speed > 1.0f)
                speed = 1.0f;
            approachValue(&dword_75B4B4[i].speed, speed, 0.1f);
            if (!dword_78FAE0[i])
                sub_1D9AF0(i);
            if (dword_78FAE0[i])
                sub_17570(dword_78FAE0[i]->chr, 0x200000000000000);
            if (sub_468A0(&dword_78FAE0[i]->sound22C, &dword_75B4B4[i].pos, 341, dword_75B4B4[i].speed * 1.2f, 25.0f,
                    (dword_75B4B4[i].speed + 1.0f) * 0.5f, 1))
                heard = 1;
        }
    }
    if ((dword_75B4B4[4].state == 0 || dword_75B4B4[4].state == 1) && !heard)
        dword_4FDC20 = 0;
    for (i = 0; i < 5; i++) {
        float best = 3.4028235e38f;
        Worm *worm = &dword_75B4B4[i];

        if (!dword_78FAE0[i] || !dword_78FAE0[i]->obj || dword_78FAE0[i]->flags & 0x80000000)
            continue;
        for (k = 0; k < g_numPlayers; k++) {
            float dist = DISTSQ(PLAYER_POS(k), &worm->pos);

            if (dist < best) {
                best = dist;
                nearest = k;
            }
        }
        switch (worm->state) {
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
        case 16:
            dword_78FAE0[i]->flags |= 0x40;
            break;
        case 0:
        case 1:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 15:
            dword_78FAE0[i]->flags &= ~0x40;
            break;
        }
        if (worm->state == 4) {
            Prop *prop = dword_78FAE0[worm - dword_75B4B4];

            if (prop) {
                if (prop->chr && glowLasts(&prop->chr->fx, (1.0f / dword_4E8CEC) * 10.0f))
                    continue;
                sub_15DDA0(prop);
            }
            dword_78FAE0[worm - dword_75B4B4] = 0;
            continue;
        }
        if (worm->state == 7) {
            int before = worm->state;

            for (k = 0; k < g_numPlayers; k++) {
                if (SQ(g_players[k].unk0B0 - pathGetNode(sub_9CC40(9033))->pos.z)
                        + SQ(g_players[k].unk0A8 - pathGetNode(sub_9CC40(9033))->pos.x) < 100.0f) {
                    worm->state = 5;
                    worm->unk44C = before;
                }
            }
        }
        if ((worm->state == 0 || worm->state == 1 || worm->state == 2 || worm->state == 5 || worm->state == 6 || worm->state == 3)
                && dword_4E7944) {
            int k;

            if (sub_1D5D70()) {
                if (worm->state == 1)
                    worm->state = 0;
            } else if (worm->state == 0 || worm->state == 3) {
                worm->state = 1;
                worm->node = -1;
                worm->prevNode = -1;
            }
            if (worm->state != 1 && worm->state != 2 && worm->state != 3) {
                float turn = wrapPi((float)atan2(g_players[nearest].unk0A8 - worm->pos.x, g_players[nearest].unk0B0 - worm->pos.z)
                    + 3.1415927f - worm->heading);

                if (turn > 0.0f)
                    worm->heading -= SECONDS * 0.62831855f;
                else
                    worm->heading += SECONDS * 0.62831855f;
            } else {
                int found = 0;
                int near = sub_9BCF0(&worm->pos, 0.0f);
                Vec3 *target;
                Vec3 dir;
                float angle, limit, lenSq;
                int next;

                if ((near != worm->node && DIST_SQ(pathGetNode(near)->pos, worm->pos) < 1.5f) || worm->prevNode == -1
                        || worm->node == -1) {
                    worm->prevNode = worm->node;
                    if (worm->prevNode == -1)
                        worm->prevNode = near;
                    worm->node = near;
                }
                if (worm->state != 3) {
                    for (k = 0; k < 6; k++) {
                        if (dword_4FDC24[k] == worm->node) {
                            found = 1;
                            break;
                        }
                    }
                    pathGetNode(worm->prevNode);
                    if (found) {
                        target = &pathGetNode(dword_4FDC24[(k + 1) % 6])->pos;
                        pathGetNode(dword_4FDC24[(k + 2) % 6]);
                    } else {
                        float bestNode = 3.4028235e38f;
                        int n = 0;
                        NodeWalk walk;

                        for (k = 0; k < 6; k++) {
                            float dist = DIST_SQ2(worm->pos, pathGetNode(dword_4FDC24[k])->pos);

                            if (dist < bestNode) {
                                bestNode = dist;
                                n = k;
                            }
                        }
                        walk.node = worm->node;
                        walk.target = dword_4FDC24[n];
                        walk.unk330 = 0;
                        walk.unk334 = 0;
                        next = sub_1596F0(0, &walk.node, 0);
                        if (next > 0)
                            target = &pathGetNode(next)->pos;
                        else
                            target = PLAYER_POS(nearest);
                    }
                } else {
                    NodeWalk walk;

                    walk.node = worm->node;
                    walk.target = g_players[nearest].prop->chr->node;
                    walk.unk330 = 0;
                    walk.unk334 = 0;
                    next = sub_1596F0(0, &walk.node, 0);
                    if (next < 0) {
                        worm->state = 0;
                        target = PLAYER_POS(nearest);
                    } else {
                        target = &pathGetNode(next)->pos;
                    }
                }
                dir.x = target->x - worm->pos.x;
                dir.y = target->y - worm->pos.y;
                dir.z = target->z - worm->pos.z;
                angle = (float)atan2(dir.x, dir.z);
                lenSq = dir.x * dir.x + dir.y * dir.y + dir.z * dir.z;
                if (lenSq > 0.0000001f) {
                    float s = divSqrt(1.0f, lenSq);

                    dir.x *= s;
                    dir.y *= s;
                    dir.z *= s;
                }
                limit = SECONDS * 2.5132742f;
                if (wrapPi(worm->heading - angle) > limit)
                    worm->heading -= limit;
                else if (wrapPi(worm->heading - angle) < -limit)
                    worm->heading += limit;
            }
            worm->pos.x += (1.0f / dword_4E8CEC) * sineOf(worm->heading) * dword_4E7944 * 6.0f;
            worm->pos.z += (1.0f / dword_4E8CEC) * cosineOf(worm->heading) * dword_4E7944 * 6.0f;
            worm->pos.y = -2.399f;
            for (k = 0; k < 3; k++) {
                if ((&worm->pos.x)[k] > max[k]) {
                    worm->heading += 0.3926991f;
                    (&worm->pos.x)[k] = max[k];
                } else if ((&worm->pos.x)[k] < min[k]) {
                    worm->heading += 0.3926991f;
                    (&worm->pos.x)[k] = min[k];
                }
            }
            if ((((worm->state == 0 || worm->state == 3) && sub_1D2160(worm)) || (worm->state == 2 && worm->pos.z < 27.0f))
                    && worm->unk44C != 2) {
                worm->unk44C = worm->state;
                worm->state = 5;
                dword_75B4B8++;
                worm->size = 0.0f;
            } else if (worm->state == 5) {
                float dist = flatDistance(&worm->pos, PLAYER_POS(nearest));

                worm->size = (1.0f - clampf((dist - 3.0f) * 0.083333336f, -1.0f, 1.0f)) * -1.1f;
                if (dist > 15.0f && worm->unk44C != 7)
                    worm->state = 0;
                if (worm->unk44C != 2) {
                    Vec3 dir;

                    wormShake(worm, worm->size * -1.8181818f - 1.0f);
                    worm->place.x = worm->pos.x;
                    worm->place.y = worm->pos.y;
                    worm->place.z = worm->pos.z;
                    dir.x = g_players[nearest].unk0A8 - worm->place.x;
                    dir.z = g_players[nearest].unk0B0 - worm->place.z;
                    worm->angle = (float)atan2(dir.x, dir.z);
                } else {
                    worm->place.x = -62.314f;
                    worm->place.y = 0.0f;
                    worm->place.z = 16.9f;
                }
                if (worm->place.x > -55.7f)
                    worm->place.x = -55.7f;
                else if (worm->place.x < -77.2f)
                    worm->place.x = -77.2f;
                if (worm->place.y > 3.4028235e38f)
                    worm->place.y = 3.4028235e38f;
                else if (worm->place.y < -3.4028235e38f)
                    worm->place.y = -3.4028235e38f;
                if (worm->place.z > 39.5f)
                    worm->place.z = 39.5f;
                else if (worm->place.z < -6.0f)
                    worm->place.z = -6.0f;
                worm->place.y = -2.399f;
                if (worm->size < -1.1f) {
                    if (!wormCrowded(worm)) {
                        if (worm->unk44C == 7)
                            worm->unk44C = 0;
                        worm->state = 8;
                    }
                }
            } else if (worm->state == 6) {
                worm->size += SECONDS * 0.8f;
                if (worm->size > 0.0f) {
                    worm->state = 0;
                    worm->size = 0.0f;
                }
            }
            for (k = i + 1; k < 5; k++) {
                Vec3 d;
                float dist;

                dist = flatSquared(dword_75B4B4[i].pos.x - dword_75B4B4[k].pos.x, dword_75B4B4[i].pos.z - dword_75B4B4[k].pos.z)
                    + square(dword_75B4B4[i].pos.y - dword_75B4B4[k].pos.y);
                if (dist < 4.0f) {
                    float a, b;
                    float len;

                    d.x = dword_75B4B4[i].pos.x - dword_75B4B4[k].pos.x;
                    d.z = dword_75B4B4[i].pos.z - dword_75B4B4[k].pos.z;
                    a = 4.0f;
                    b = 4.0f;
                    len = (float)sqrt(dist);
                    d.x = (1.0f / len) * d.x;
                    d.y = 0.0f;
                    d.z = (1.0f / len) * d.z;
                    if (dword_75B4B4[i].state >= 8) {
                        b = 8.0f;
                        a = 0.0f;
                        dword_75B4B4[k].heading += 0.7853982f;
                    } else if (dword_75B4B4[k].state >= 8) {
                        b = 0.0f;
                        a = 8.0f;
                        dword_75B4B4[i].heading += 0.7853982f;
                    }
                    dword_75B4B4[i].pos.x += SECONDS * a * d.x;
                    dword_75B4B4[i].pos.y += SECONDS * a * d.y;
                    dword_75B4B4[i].pos.z += SECONDS * a * d.z;
                    dword_75B4B4[k].pos.x -= SECONDS * b * d.x;
                    dword_75B4B4[k].pos.y -= SECONDS * b * d.y;
                    dword_75B4B4[k].pos.z -= SECONDS * b * d.z;
                }
            }
        }
        if (worm->state >= 8 && dword_4E7944) {
            Prop *prop = dword_78FAE0[worm - dword_75B4B4];

            if (worm->state == 8) {
                Vec3 up;

                up.x = 0.0f;
                up.y = 1.0f;
                up.z = 0.0f;
                worm->size = 0.0f;
                vecSet(&worm->pos, worm->place.x, worm->place.y, worm->place.z);
                worm->state = 9;
                worm->bitten = 0;
                if (worm->unk44C != 2)
                    sub_111AE0(0, &dword_75B208, 0, &worm->pos, &up);
            }
            if (worm->state == 9) {
                float before = worm->size;

                if (worm->unk44C == 2) {
                    wormAnim(prop, 329);
                    if (sub_59DD0(prop->obj)) {
                        worm->unk44C = -1;
                        wormSink(worm);
                    }
                } else {
                    Vec3 hitPos, normal;
                    Prop *target;

                    if (!modelIsPlaying(prop, 404)) {
                        sub_5F460(prop, 404, 0.0f, 1.0f);
                        wormSound(syncRand() % 3 + 5032, &worm->pos);
                        wormSound(5039, &worm->pos);
                    }
                    target = wormBite(prop, &hitPos, &normal);
                    if (target && target != prop) {
                        Vec3 back;

                        back.x = -normal.x;
                        back.y = -normal.y;
                        back.z = -normal.z;
                        if (target->player)
                            actionStartByName('SFCC');
                        wormDamage(prop, target, &hitPos, &normal, &back);
                        worm->bitten = 1;
                    }
                    if (sub_59DD0(prop->obj)) {
                        if (!wormReaches(worm, nearest, 1))
                            worm->state = 11;
                        else
                            worm->state = 14;
                    }
                }
                worm->size = MAX(MIN(wormHeight(worm, prop), 0.2f), 0.0f);
                if (worm->unk44C == 2 && worm->size > 0.0f && before <= 0.0f && animSlotGetProgress(prop->obj) > 0.1f) {
                    Vec3 pos, up;

                    pos.x = -62.314f;
                    pos.y = -2.399f;
                    pos.z = 16.9f;
                    up.x = 0.0f;
                    up.y = 1.0f;
                    up.z = 0.0f;
                    sub_111AE0(0, &dword_75B208, 0, &pos, &up);
                }
                if (worm->size < 0.3f && (worm->unk44C != 2 || (worm->size > 0.0f && before <= 0.0f)))
                    wormShake(worm, 2.0f);
            } else if (worm->state == 14) {
                wormAnim(prop, 408);
                worm->size = MAX(MIN(wormHeight(worm, prop), 0.2f), 0.0f);
                if (worm->size == 0.0f || sub_59DD0(prop->obj))
                    wormSink(worm);
                else
                    wormShake(worm, 2.0f);
            } else if (worm->state == 10) {
                Vec3 hitPos, normal, back;
                Prop *target = wormBite(prop, &hitPos, &normal);
                float turn, rate, step;

                if (target && target != prop) {
                    back.x = -normal.x;
                    back.y = -normal.y;
                    back.z = -normal.z;
                    wormDamage(prop, target, &hitPos, &normal, &back);
                }
                turn = wrapPi((float)atan2(g_players[nearest].unk0A8 - worm->pos.x, g_players[nearest].unk0B0 - worm->pos.z)
                    - worm->angle);
                rate = SECONDS;
                step = rate * 1.5707964f;
                if (turn > step)
                    worm->angle += step;
                else if (turn < rate * -1.5707964f)
                    worm->angle -= step;
                wormAnim(prop, 407);
                if (sub_59DD0(prop->obj))
                    worm->state = 14;
            } else if (worm->state == 11) {
                wormAnim(prop, 405);
                if (sub_59DD0(prop->obj)) {
                    float x = g_players[nearest].unk0A8 - worm->pos.x;
                    float z = g_players[nearest].unk0B0 - worm->pos.z;
                    Vec3 ahead;

                    ahead.x = sineOf(worm->angle);
                    ahead.y = 0.0f;
                    ahead.z = cosineOf(worm->angle);
                    if (ahead.x * x + ahead.z * z < 0.0f || x * x + z * z > 64.0f)
                        worm->state = 14;
                    else
                        worm->state = 10;
                }
            } else if (worm->state == 15) {
                if (!modelIsPlaying(prop, 411)) {
                    sub_5F460(prop, 411, 0.0f, 1.0f);
                    wormSound(syncRand() % 3 + 5035, &worm->pos);
                }
                if (sub_59DD0(prop->obj)) {
                    emitterRelease(worm->emitter);
                    chrGlowStart(&prop->chr->fx, 10.0f);
                    worm->state = 4;
                    dword_75B4B8--;
                }
                worm->size *= 0.7f;
            } else if (worm->state == 16) {
                wormAnim(prop, 409);
                if (sub_59DD0(prop->obj))
                    worm->state = 13;
            } else if (worm->state == 12) {
                if (sub_59DD0(prop->obj)) {
                    if (modelIsPlaying(prop, 409)) {
                        sub_5F460(prop, 406, 0.0f, 1.0f);
                        worm->turns++;
                    } else if (modelIsPlaying(prop, 406)) {
                        sub_5F460(prop, 409, 0.0f, 1.0f);
                        worm->turns++;
                    } else {
                        wormSound(syncRand() % 3 + 5032, &worm->pos);
                        sub_5F460(prop, 406, 0.0f, 1.0f);
                    }
                }
                if (worm->turns >= 1) {
                    for (k = 0; k < dword_4E7944; k++)
                        worm->size *= 0.99f;
                }
                if (worm->turns >= 2)
                    worm->state = 15;
            } else if (worm->state == 13) {
                wormAnim(prop, 410);
                for (k = 0; k < dword_4E7944; k++)
                    worm->size *= 0.97f;
                if (worm->size < 0.01f)
                    wormSink(worm);
            }
        }
    }
}

/* start the effect along the line */
void sub_1DD420(void)
{
    Vec3 box[2];
    Vec3 pos, dir;

    if (dword_75B0C4->state == 0) {
        pos.x = -39.44f;
        pos.y = 0.0f;
        pos.z = 15.79f;
        dir.x = 0.0f;
        dir.y = 1.0f;
        dir.z = 0.0f;
        box[0].x = -45.87f;
        box[0].y = -3.4028235e38f;
        box[0].z = -3.4028235e38f;
        box[1].x = -32.01f;
        box[1].y = 3.4028235e38f;
        box[1].z = 3.4028235e38f;
        sub_378530((int *)dword_75B0C4->effects, 31, &pos, &dir, (int)box, 0x200000, dword_79004C, 10.0f, 1.0f, 1.0f, 0);
        sub_1D6C10();
        dword_75B0C4->state = 1;
    }
}

static __inline int chrHasFlag(Chr *chr, __int64 mask)
{
    __int64 flags = byte_7DE455 == 10 ? chr->flags10 : chr->flags18;

    return (flags & mask) != 0;
}

static __inline void holdScientist(void)
{
    Vec3 pos;
    Prop *prop;

    pos.x = -1.95f;
    pos.y = 5.26f;
    pos.z = 2.4f;
    prop = sub_15BA90('SCI2', 2);
    if (prop)
        sub_352120(prop, 'sc1j', 3, S32(prop->obj->bones, 0x30), &pos);
}

static __inline void vecSub(Vec3 *out, Vec3 *a, Vec3 *b)
{
    float x = a->x - b->x;
    float y = a->y - b->y;
    float z = a->z - b->z;

    out->x = x;
    out->y = y;
    out->z = z;
}

/* the beam between two places in the laboratory (guess): grows and fades, hurts who stands in it.
   NONMATCHING: 1 instruction: base and index exchanged in one address (0x1DD785). Same constants, calls, conditions and orders of sums.
   Differential test, seeds 1, 77, 5303: INCOMPLETE (5, 7 and 9 conclusive runs, none different) */
void sub_1DD510(void)
{
    int i;

    if (dword_75B0C4->state == 1) {
        Vec3 way, at;

        dword_75B0C4->unk24 += ((1.0f / dword_4E8CEC) * dword_4E7944);
        if (dword_75B0C4->unk24 > 1.0f)
            dword_75B0C4->unk24 = 1.0f;
        way.x = dword_75B0C4->to.x - dword_75B0C4->from.x;
        way.y = dword_75B0C4->to.y - dword_75B0C4->from.y;
        way.z = dword_75B0C4->to.z - dword_75B0C4->from.z;
        if (syncRand() % (unsigned int)dword_4E8CEC < (unsigned int)dword_4E7944) {
            float part = RANDOM();

            part = dword_75B0C4->unk24 * part;
            at.x = part * way.x + dword_75B0C4->from.x;
            at.y = part * way.y + dword_75B0C4->from.y;
            at.z = part * way.z + dword_75B0C4->from.z;
            sub_1D7130(&at);
        }
    } else if (dword_75B0C4->state == 2) {
        dword_75B0C4->unk24 -= ((1.0f / dword_4E8CEC) * dword_4E7944) * 0.125f;
        if (dword_75B0C4->unk24 < 0.0f) {
            for (i = 0; i < 5; i++)
                emitterRelease(dword_75B0C4->effects[i]);
            dword_75B0C4->unk24 = 0.0f;
            dword_75B0C4->state = 0;
        } else {
            for (i = 0; i < 5; i++) {
                if (i != 0 && i != 3)
                    sub_10EB10(dword_75B0C4->effects[i], dword_75B0C4->unk24, dword_75B0C4->unk24);
                if (i == 0 || i == 3 || i == 1)
                    sub_10EB90(dword_75B0C4->effects[i], 0.0f);
            }
        }
    }
    if (g_players[0].unkF54 == 24 && !(byte_7DE455 == 10 && g_numPlayers > 1 && g_players[1].unkF54 != 24) && !sub_879A0(35)) {
        if (sub_879A0(25)) {
            for (i = 0; i < 5; i++)
                sub_10EB90(dword_75B0C4->effects[i], 2.5f);
        } else {
            for (i = 0; i < 5; i++)
                sub_10EB90(dword_75B0C4->effects[i], 0.01f);
        }
    } else if (dword_75B0C4->state == 1) {
        for (i = 0; i < 5; i++)
            sub_10EB90(dword_75B0C4->effects[i], 10.0f);
    }
    if (dword_75B0C4->state && (dword_75B0C4->state != 2 || !(dword_75B0C4->unk24 < 0.5f))) {
        Vec3 way;

        way.x = dword_75B0C4->to.x - dword_75B0C4->from.x;
        way.y = dword_75B0C4->to.y - dword_75B0C4->from.y;
        way.z = dword_75B0C4->to.z - dword_75B0C4->from.z;
        for (i = 0; i < dword_7B54E0[20]; i++) {
            Prop *prop = dword_7B5F00[20][i];

            if (!(prop->flags & 0x80000000)) {
                Vec3 centre, near, push, away, offset;
                float part, square, inv;

                centre.x = prop->centre.x + prop->pos.x;
                centre.y = prop->centre.y + prop->pos.y;
                centre.z = prop->centre.z + prop->pos.z;
                offset.x = dword_75B0C4->from.x - centre.x;
                offset.y = dword_75B0C4->from.y - centre.y;
                offset.z = dword_75B0C4->from.z - centre.z;
                part = 0.0f - ((offset.x * way.x) + (offset.y * way.y) + (offset.z * way.z)) / ((way.x * way.x) + (way.y * way.y) + (way.z * way.z));
                part = MAX(0.0f, MIN(1.0f, part));
                near.x = part * way.x + dword_75B0C4->from.x;
                near.y = part * way.y + dword_75B0C4->from.y;
                near.z = part * way.z + dword_75B0C4->from.z;
                square = SQ(near.x - centre.x) + SQ_(near.y - centre.y) + SQ_(near.z - centre.z);
                if (square < prop->unk1C0.x * prop->unk1C0.x + prop->unk1C0.z * prop->unk1C0.z + 4.0f) {
                    away.x = centre.x - near.x;
                    away.y = centre.y - near.y;
                    away.z = centre.z - near.z;
                    inv = 1.0f / (float)sqrt(square);
                    push.x = inv * away.x;
                    push.y = inv * away.y;
                    push.z = inv * away.z;
                    if (prop->kind == 8) {
                        Chr *chr = prop->chr;

                        if ((!chr || chr->index >= g_numPlayers) && chr->prop->name != 'ROCK') {
                            sub_1252C0(&chr->fx, 1.0f, 0);
                        } else {
                            Damage hit;

                            sub_B91F0(&hit);
                            hit.target = prop;
                            hit.amount = 0.2f;
                            hit.unk14 = 21;
                            hit.type = 21;
                            hit.position = &near;
                            hit.direction = &push;
                            sub_BB6C0(&hit);
                        }
                    } else {
                        Damage hit;

                        sub_B91F0(&hit);
                        hit.target = prop;
                        hit.amount = 0.2f;
                        hit.unk14 = 21;
                        hit.type = 21;
                        hit.position = &near;
                        hit.direction = &push;
                        sub_BB6C0(&hit);
                    }
                }
            }
        }
    }
    {
        Vec3 place;

        place.x = -39.58f;
        place.y = 0.0f;
        place.z = 19.0f;
        sub_468A0(&dword_75B0C4->unk04, &place, 3067, dword_75B0C4->unk24 * 2.0f, 20.0f, 1.0f, 0);
    }
}

void sub_1DDB50(void)
{
    int i;

    memset(dword_75B0C4, 0, sizeof(ShoreState));
    dword_75B0C4->unk04 = -1;
    dword_75B0C4->sound = -1;
    dword_75B0C4->volume = 1.0f;
    sub_249940(23);
    if (!(g_gameFlags & 0x40)) {
        sub_616D0(0, unk_4FDB00, 6);
        sub_616D0(1, unk_4FDB90, 6);
        sub_61720(unk_4FDB00, unk_4FDB90);
    }
    sub_1D2350();
    sub_36BAB0();
    sub_1D6420();
    flt_78FBE4 = 48.0f;
    flt_78FBE8 = 6.0f;
    flt_78FBEC = 9.2f;
    flt_78FBF0 = 0.1f;
    flt_78FBF4 = 2.792527f;
    flt_78FBF8 = 3.8397245f;
    dword_78FBE0 = 0;
    sub_1D8000();
    for (i = 0; i < 12; i++)
        dword_75B14C[i] = 0;
    dword_75B4C4 = 0;
    dword_75B4C8 = 0;
}

void sub_1DDC90(void)
{
    Prop *prop;
    int i;

    sub_36B7A0();
    sub_1D7A70();
    if (dword_7B0C7C && (dword_7B0C7C->unkF54 == 5 || dword_7B0C7C->unkF54 == 4)) {
        sub_1D90D0();
        prop = propFindByName('DB01');
        if (prop) {
            AnimSlot *slot = modelGetAnimSlot(prop);

            if (slot->anim == 348 || slot->anim == 349)
                prop->flags &= ~0x10;
            else
                prop->flags |= 0x10;
        }
    }
    if (dword_7B0C7C && (dword_7B0C7C->unkF54 == 24 || dword_7B0C7C->unkF54 == 20)) {
        for (i = g_numPlayers; i < dword_74C37C; i++) {
            Chr *chr = &g_chrs[i];

            if (chr->def && chr->def->team == 'GRDN') {
                if (chrHasFlag(chr, 1) && !sub_2273C0(1)) {
                    sub_227650(1, 0.0f);
                    sub_2276E0(1, 0.0f);
                }
                break;
            }
        }
    }
    sub_1D9270();
    sub_1DAAB0();
    sub_1DD510();
    holdScientist();
    sub_24ABA0();
}
