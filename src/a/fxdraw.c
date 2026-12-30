/* Drawing of the effects of src/d/fx.c that are made of squares which face us. */
#include <math.h>
#include "effects.h"
#include "../d/fx.h"
#include "actors.h"
#include "draw.h"
#include "screen.h"
#include "system.h"
#include "sound.h"
#include "maths.h"
#include "prims.h"
#include "drawcalls.h"
#include "texture.h"
#include "drawstate.h"



static __inline void putPoint(float x, float y, float z)
{
    PUT(x);
    PUT(y);
    PUT(z);
}

#define PUT_POINT(p) putPoint((p)->x, (p)->y, (p)->z)


typedef struct { unsigned int colour; int picture; } FxTint;
extern FxTint unk_4E5E30[];

int  fxVisible(Fx *fx, int mask);

void sub_12060(float x, float y, float z, unsigned int colour, float width, float height, float angle);   /* a square that faces us */

#define COSINE(angle) dword_7A38A0[((int)((angle) * 325.94931f + 0.5f) + 512) & 0x7FF]
#define SINE(angle)   dword_7A38A0[(int)((angle) * 325.94931f + 0.5f) & 0x7FF]
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

static __inline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

/* the two edges of a ribbon at one of its points. The order of the parameters is a guess, the function is always written in */
static __forceinline void putPair(Vec3 *p, Vec3 *side, float c, Vec3 *up, float s, unsigned int colour)
{
    Vec3 a, b;

    a.x = p->x + side->x * c + (up->x * s);
    a.y = p->y + side->y * c + (up->y * s);
    a.z = p->z + side->z * c + (up->z * s);
    b.x = p->x - side->x * c - up->x * s;
    b.y = p->y - side->y * c - up->y * s;
    b.z = p->z - side->z * c - up->z * s;
    PUT(a.x); PUT(a.y); PUT(a.z); PUT_COLOUR(colour); PUT(0.0f); PUT(0.0f);
    PUT(b.x); PUT(b.y); PUT(b.z); PUT_COLOUR(colour); PUT(0.0f); PUT(1.0f);
}

/* the 14 squares of a blast: the first half at once, the other half a little later and in grey */
void sub_13030(Fx *fx)
{
    FxFlash *d = fx->data;
    int texture = texGetId(819);
    int half = fx->time / 2;
    unsigned int rgb = d->colour & 0xFFFFFF;
    unsigned int alpha = d->colour >> 24;
    int i;

    sub_1ED50(texture);
    for (i = 0; i < half; i++) {
        float t = (fx->unk0C - d->start[i]) * (1.0f / 0.6f);

        if (t > 0.0f && t < 1.0f) {
            float size = (t + 0.5f) * d->unkEC[i] * 0.8f;
            float angle, depth, scale;
            unsigned int a;
            Vec3 p;

            size *= 1.0f / 360.0f;
            angle = (d->angle[i] * d->start[i]);
            a = (unsigned int)((1.0f - t) * alpha);
            p.x = d->v[i].x * t + d->p[i].x;
            p.y = d->v[i].y * t + d->p[i].y;
            p.z = d->v[i].z * t + d->p[i].z;
            depth = dword_7B0CC0->mtx20C[3] * p.x + dword_7B0CC0->mtx20C[7] * p.y + dword_7B0CC0->mtx20C[11] * p.z + dword_7B0CC0->mtx20C[15];
            if (depth <= 0.0f)
                depth = 1.0f;
            scale = size / depth > 0.6f ? 0.6f / size : 1.0f;
            sub_18EA0(6, 45, 0x1006, 4);
            sub_12060(p.x, p.y, p.z, a << 24 | rgb, size * scale, size * scale, angle);
            sub_459D0();
        }
    }
    sub_1ED50(texGetId(806));
    for (i = fx->time / 2; i < half + fx->time / 2; i++) {
        float t = (fx->unk0C - d->start[i]) * (1.0f / 1.2f);

        if (t > 0.0f && t < 1.0f) {
            float size = (t + 0.5f) * d->unkEC[i] * 0.8f;
            float angle, depth, scale;
            unsigned int a;
            Vec3 p;

            size *= 1.0f / 360.0f;
            a = (unsigned int)((1.0f - t) * 127.0f);
            angle = d->start[i] * d->angle[i];
            p.x = d->v[i].x * t + d->p[i].x;
            p.y = d->v[i].y * t + d->p[i].y;
            p.z = d->v[i].z * t + d->p[i].z;
            depth = dword_7B0CC0->mtx20C[3] * p.x + dword_7B0CC0->mtx20C[7] * p.y + dword_7B0CC0->mtx20C[11] * p.z + dword_7B0CC0->mtx20C[15];
            if (depth <= 0.0f)
                depth = 1.0f;
            scale = size / depth > 0.6f ? 0.6f / size : 1.0f;
            sub_18EA0(6, 45, 0x1006, 4);
            sub_12060(p.x, p.y, p.z, a << 24 | 0x7F7F7F, size * scale, size * scale, angle);
            sub_459D0();
        }
    }
}

/* a trail of two crossed ribbons, each point with its own two directions; it begins where the effect is now */
/* NONMATCHING: putPair sums differ in order. With time 1 and extra 1 the last vertex can reuse the preceding directions. Keep both alive throughout the pass. This is a lifetime correction, not an observed frame or a claim about the original spelling.
   Differential test INCOMPLETE with seeds 1, 77 and 5303 (up to 14 percent executed, none different). */
void sub_13450(Fx *fx)
{
    FxRibbon *d = fx->data;
    FxType *look = &g_fxTypes[fx->subType];
    int texture = texGetId(look->picture);
    float life = (float)look->duration / d->rate;
    float level = 1.0f;
    unsigned int colour = d->kind ? d->kind : look->colour;
    unsigned int alpha;
    int first, extra, count, pass, i, j;

    alpha = colour >> 24;
    colour &= 0xFFFFFF;
    if (look->life > 0.0f && fx->unk0C > look->fadeOut)
        level = 1.0f - (fx->unk0C - look->fadeOut) / (look->life - look->fadeOut);
    if (fx->time < 1)
        return;
    extra = 1;
    first = (int)d->head - 1;
    if (first < 0)
        first += look->duration;
    if (fx->pos.x == d->p[first].x && fx->pos.y == d->p[first].y && fx->pos.z == d->p[first].z)
        extra = 0;
    if (fx->time + extra < 2)
        return;
    count = (fx->time + extra) * 4;
    sub_1C720(texture);
    for (pass = 0; pass < 2; pass++) {
        float angle = 0.0f;
        float c, s;
        Vec3 *side = 0, *up = 0;
        Vec3 sideNow, upNow;

        if (pass)
            angle = 1.5707964f;
        c = COSINE(angle) * look->unk34;
        s = SINE(angle) * look->unk34;
        i = first;
        sub_18EA0(2, 13, 22, count >> 1);
        for (j = -extra; j < fx->time; j++) {
            float left = 1.0f - (fx->unk0C - d->time[i]) * (1.0f / life);
            float end = j < fx->time - 2 ? 1.0f : j == fx->time - 2 ? 0.3f : 0.0f;
            unsigned int c2 = (unsigned int)((end * left) * alpha * level) << 24 | colour;
            Vec3 *p;

            if (j == -1) {
                Vec3 v;
                float scale;
                Vec3 *next;

                p = &fx->pos;
                next = &d->p[i];
                v.x = next->x - p->x;
                v.y = next->y - p->y;
                v.z = next->z - p->z;
                scale = 1.0f / (float)sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
                v.x = scale * v.x;
                v.y = 0.0f;
                v.z = scale * v.z;
                side = &sideNow;
                up = &upNow;
                CROSS_AXIS(side, &v, 0.0f, 1.0f, 0.0f);
                CROSS(up, side, &v);
                side->x = absf(side->x);
                side->y = absf(side->y);
                side->z = absf(side->z);
                up->x = absf(up->x);
                up->y = absf(up->y);
                up->z = absf(up->z);
            } else {
                p = &d->p[i];
                if (j != fx->time - 1) {
                    side = &d->side[i];
                    up = &d->up[i];
                }
            }
            putPair(p, side, c, up, s, c2);
            if (j != -1 && --i < 0)
                i += look->duration;
        }
        sub_459D0();
    }
}

/* the same with one pair of directions for the whole trail. Guesses: that the two edges are worked out here and not by putPair (TimeSplitters 2 has two such locals and no helper,
   the original does not show it), and the product with 1.0f / life: a division gives the same code there, only the order of the operands in the sums behind it speaks for the product */
void sub_13A50(Fx *fx)
{
    FxType *look = &g_fxTypes[fx->subType];
    FxTrail *d = fx->data;
    int texture = texGetId(look->picture);
    float life = (float)look->duration / d->rate;
    float level = 1.0f;
    unsigned int alpha = look->colour >> 24;
    unsigned int rgb = look->colour & 0xFFFFFF;
    int first, extra, count, pass, i, j;

    if (look->life > 0.0f && fx->unk0C > look->fadeOut)
        level = 1.0f - (fx->unk0C - look->fadeOut) / (look->life - look->fadeOut);
    if (fx->time < 1)
        return;
    extra = 1;
    first = (int)d->head - 1;
    if (first < 0)
        first += look->duration;
    if (fx->pos.x == d->p[first].x && fx->pos.y == d->p[first].y && fx->pos.z == d->p[first].z)
        extra = 0;
    if (fx->time + extra < 2)
        return;
    count = (fx->time + extra) * 4;
    sub_1C720(texture);
    for (pass = 0; pass < 2; pass++) {
        float angle = 0.0f;
        float c, s;

        if (pass)
            angle = 1.5707964f;
        c = COSINE(angle) * look->unk34;
        s = SINE(angle) * look->unk34;
        i = first;
        sub_18EA0(2, 13, 22, count >> 1);
        for (j = -extra; j < fx->time; j++) {
            float left = 1.0f - (fx->unk0C - d->time[i]) * (1.0f / life);
            float end = j < fx->time - 2 ? 1.0f : j == fx->time - 2 ? 0.3f : 0.0f;
            unsigned int c2 = (unsigned int)((end * left) * alpha * level) << 24 | rgb;
            Vec3 *p;
            Vec3 a, b;

            if (j == -1)
                p = &fx->pos;
            else
                p = &d->p[i];
            a.x = p->x + d->side.x * c + d->up.x * s;
            a.y = p->y + d->side.y * c + d->up.y * s;
            a.z = p->z + d->side.z * c + d->up.z * s;
            b.x = p->x - d->side.x * c - d->up.x * s;
            b.y = p->y - d->side.y * c - d->up.y * s;
            b.z = p->z - d->side.z * c - d->up.z * s;
            PUT(a.x); PUT(a.y); PUT(a.z); PUT_COLOUR(c2); PUT(0.0f); PUT(0.0f);
            PUT(b.x); PUT(b.y); PUT(b.z); PUT_COLOUR(c2); PUT(0.0f); PUT(1.0f);
            if (j != -1 && --i < 0)
                i += look->duration;
        }
        sub_459D0();
    }
}

/* data of type 31: a ribbon whose points have a colour and a width of their own */
typedef struct {
    Vec3  p[34];                /* 0x000 */
    Vec3  side[34];             /* 0x198 */
    Vec3  up[34];               /* 0x330 */
    int   unk4C8;
    unsigned int colour[34];    /* 0x4CC */
    int   texture;              /* 0x554 */
    float width[34];            /* 0x558 */
} FxBand;

/* putPair for one point of a FxBand. The vectors are reached from the record by their number: with pointers to them the walking pointer of sub_13EB0 starts at
   side.y instead of up.x and the sums add in another order (92 instructions differ instead of 2) */
static __forceinline void putPairBand(FxBand *d, int k, float cosine, float sine, unsigned int colour)
{
    float c = d->width[k] * cosine, s = d->width[k] * sine;
    Vec3 a, b;

    a.x = d->p[k].x + d->side[k].x * c + (d->up[k].x * s);
    a.y = d->p[k].y + d->side[k].y * c + (d->up[k].y * s);
    a.z = d->p[k].z + d->side[k].z * c + (d->up[k].z * s);
    b.x = d->p[k].x - d->side[k].x * c - d->up[k].x * s;
    b.y = d->p[k].y - d->side[k].y * c - d->up[k].y * s;
    b.z = d->p[k].z - d->side[k].z * c - d->up[k].z * s;
    PUT(a.x); PUT(a.y); PUT(a.z); PUT_COLOUR(colour); PUT(0.0f); PUT(0.0f);
    PUT(b.x); PUT(b.y); PUT(b.z); PUT_COLOUR(colour); PUT(0.0f); PUT(1.0f);
}

/* two crossed ribbons again, 17 points at a time */
void sub_13EB0(Fx *fx)
{
    FxBand *d = fx->data;
    int first = 0;

    while (first < fx->time - 1) {
        int n = MIN(fx->time, first + 17) - first;

        if (n >= 2) {
            int count = n * 4;
            int pass, i;

            sub_1C720(d->texture);
            for (pass = 0; pass < 2; pass++) {
                float angle = 0.0f;
                float c, s;

                if (pass)
                    angle = 1.5707964f;
                c = COSINE(angle);
                s = SINE(angle);
                sub_18EA0(2, 13, 22, count >> 1);
                for (i = 0; i < n; i++) {
                    putPairBand(d, first + i, c, s, d->colour[first + i]);
                }
                sub_459D0();
            }
        }
        first += n - 1;
    }
}

/* the strands of a lightning except the first; each fades as it gets older */
void sub_141A0(Fx *fx)
{
    Bolt *d = fx->data;
    int texture = texGetId(829);
    int i, j, pass;

    sub_19D70(2);
    for (i = 1; i < d->count; i++) {
        BoltStrand *strand = &d->strands[i];
        int count = strand->count * 4;
        float t;

        if (i == 0) {
            t = fx->unk0C * (1.0f / 1.2f);
            if (t > 1.0f)
                t = 1.0f;
        } else {
            t = (fx->unk0C - strand->start) * (1.0f / 0.7f);
            if (t < 0.0f)
                t = 0.0f;
            else if (t > 1.0f)
                t = 1.0f;
        }
        sub_1C720(texture);
        for (pass = 0; pass < 2; pass++) {
            float angle = 0.0f;
            float c, s;

            if (pass)
                angle = 1.5707964f;
            c = COSINE(angle) * 0.05f;
            s = SINE(angle) * 0.05f;
            sub_18EA0(2, 13, 22, count >> 1);
            for (j = 0; j < strand->count; j++) {
                BoltJoint *joint = &strand->joints[j];
                Vec3 *up = &d->up, *side = &d->side;
                unsigned int colour = j == 0 ? d->colour[0] : d->colour[1];

                colour = (unsigned int)((unsigned int)joint->alpha * (1.0f - t)) << 24 | (colour & 0xFFFFFF);
                putPair(&joint->pos, side, c, up, s, colour);
            }
            sub_459D0();
        }
    }
}

typedef struct {
    Vec3  pos;                  /* 0x00 */
    Vec3  velocity[1];          /* 0x0C */
} FxDrops;

/* drops that fly apart and fall, each a line from where it is to where it was 0.03 seconds ago */
void sub_14540(Fx *list, int mask)
{
    Fx *fx;
    int i;

    sub_1C720(texGetId(817));
    for (fx = list; fx; fx = fx->next)
        if (fxVisible(fx, mask)) {
            FxDrops *d = fx->data;
            float level = (0.4f - fx->unk0C) * 2.5f;
            unsigned int colour = (unsigned char)(level * 127.0f) << 24 | 0xFFFFFF;
            float fall = fx->unk0C * fx->unk0C * -2.5f;
            float before = fx->unk0C - 0.03f;
            float fallBefore = before * before * -2.5f;

            sub_18EA0(3, 45, 0x1006, fx->time * 6);
            for (i = 0; i < fx->time; i++) {
                Vec3 a, b;

                a.x = d->velocity[i].x * fx->unk0C + d->pos.x;
                a.y = ((d->velocity[i].y * fx->unk0C) + fall) + d->pos.y;
                a.z = d->velocity[i].z * fx->unk0C + d->pos.z;
                b.x = d->velocity[i].x * before + d->pos.x;
                b.y = ((d->velocity[i].y * before) + fallBefore) + d->pos.y;
                b.z = d->velocity[i].z * before + d->pos.z;
                PUT_POINT(&a); PUT_COLOUR(colour); PUT(0.0f); PUT(0.0f); PUT(0.0f); PUT(-1.0f / 150.0f);
                PUT_POINT(&a); PUT_COLOUR(colour); PUT(1.0f); PUT(0.0f); PUT(0.0f); PUT(1.0f / 150.0f);
                PUT_POINT(&b); PUT_COLOUR(colour); PUT(0.0f); PUT(1.0f); PUT(0.0f); PUT(-1.0f / 150.0f);
                PUT_POINT(&a); PUT_COLOUR(colour); PUT(1.0f); PUT(0.0f); PUT(0.0f); PUT(1.0f / 150.0f);
                PUT_POINT(&b); PUT_COLOUR(colour); PUT(0.0f); PUT(1.0f); PUT(0.0f); PUT(-1.0f / 150.0f);
                PUT_POINT(&b); PUT_COLOUR(colour); PUT(1.0f); PUT(1.0f); PUT(0.0f); PUT(1.0f / 150.0f);
            }
            sub_459D0();
        }
}

typedef struct {
    int   tint;                 /* 0x00 of unk_4E5E30 */
    Vec3  pos;                  /* 0x04 */
    Vec3  velocity[1];          /* 0x10 */
} FxPuffs;

/* puffs that fly apart and fall, for 0.4 seconds */
void sub_14A60(Fx *fx)
{
    FxPuffs *d = fx->data;
    int texture = texGetId(653);
    float level = (0.4f - fx->unk0C) * 2.5f;
    unsigned int colour;
    float t, fall;
    int i;

    level *= 32.0f;
    colour = (unsigned int)level << 24 | (unk_4E5E30[d->tint].colour & 0xFFFFFF);
    t = fx->unk0C;
    fall = t * t * -2.5f;
    dword_6B7AB0 += fx->time * 4;
    dword_6B7AB4 += fx->time * 2;
    dword_6B7AB8 += fx->time * 2;
    sub_1C720(texture);
    sub_18EA0(6, 45, 0x1006, fx->time * 4);
    for (i = 0; i < fx->time; i++)
        sub_12060(d->velocity[i].x * fx->unk0C + d->pos.x, fx->unk0C * d->velocity[i].y + d->pos.y + fall, d->velocity[i].z * fx->unk0C + d->pos.z, colour,
                  0.31111112f, 0.31111112f, 0.0f);
    sub_459D0();
}

typedef struct {
    int   tint;                 /* 0x00 of unk_4E5E30 */
    Vec3  pos;                  /* 0x04 */
    Vec3  dir;                  /* 0x10 */
    float angle[1];             /* 0x1C degrees */
} FxSquares;

/* squares along a line, each larger than the one before */
void sub_15200(Fx *fx)
{
    FxSquares *d = fx->data;
    unsigned int colour = unk_4E5E30[d->tint].colour | 0xFF000000;
    int i;
    int texture = texGetId(unk_4E5E30[d->tint].picture);

    sub_1ED50(texture);
    if (fx->unk0C > 0.0f || !(fx->playerMask & (fx->playerMask - 1))) {
        sub_18EA0(6, 45, 0x1006, fx->time * 4);
        for (i = 0; i < fx->time; i++) {
            float size = (i + 50.0f) * 0.8f;
            Vec3 p;

            size *= 1.0f / 360.0f;
            p.x = (d->dir.x * i) * 0.05f + d->pos.x;
            p.y = i * d->dir.y * 0.05f + d->pos.y;
            p.z = i * d->dir.z * 0.05f + d->pos.z;
            sub_12060(p.x, p.y, p.z, colour, size, size, d->angle[i] * 0.017453292f);
        }
        sub_459D0();
    }
}

typedef struct {
    Vec3  pos[100];             /* 0x000 */
    float spin[100];            /* 0x4B0 */
    Vec3  velocity[100];        /* 0x640 */
    float start[100];           /* 0xAF0 seconds */
} FxCloud;

/* squares that start one after the other, turn and drift */
void sub_15350(Fx *fx)
{
    FxType *look = &g_fxTypes[fx->subType];
    FxCloud *d = fx->data;
    int texture = texGetId(look->picture);
    unsigned int rgb = look->colour & 0xFFFFFF;
    unsigned int alpha = look->colour >> 24;
    int i;

    sub_1ED50(texture);
    for (i = 0; i < fx->time; i++) {
        float t = fx->unk0C - d->start[i];

        if (t >= 0.0f && look->life > t) {
            float size = look->width * 0.8f;
            float w, h, angle, up, level;
            Vec3 p;

            size *= 1.0f / 360.0f;
            angle = d->spin[i] * t;
            up = angle;
            w = (look->growth * t + 1.0f) * size;
            level = 1.0f;
            h = (look->growthY * t + 1.0f) * size;

            if (look->fadeIn > t)
                level = t / look->fadeIn;
            else if (t > look->life - look->fadeOut)
                level = (look->life - t) / look->fadeOut;
            if (angle < 0.0f)
                up = 0.0f - angle;
            p.x = angle * look->sway.x;
            p.x += t * d->velocity[i].x;
            p.x += d->pos[i].x;
            p.y = up * look->sway.y;
            p.y += t * d->velocity[i].y;
            p.y += d->pos[i].y;
            p.z = angle * look->sway.z;
            p.z += t * d->velocity[i].z;
            p.z += d->pos[i].z;
            sub_18EA0(6, 45, 0x1006, 4);
            sub_12060(p.x, p.y, p.z, (unsigned char)(alpha * level) << 24 | rgb, w, h, angle);
            sub_459D0();
        }
    }
}

typedef struct {
    Vec4  pos[175];             /* 0x000 */
    float spin[1];              /* 0xAF0 */
} FxSwarm;

#define PIXELS(x) ((x) * (1.0f / 360.0f))      /* a width in pixels of a screen of 360 lines (guess) */
#define FADE(time, length) ((time) / (length))

/* squares that stay where they are; with a light: in the place that it gives */
void sub_15570(Fx *fx, FxLight *light)
{
    FxType *look = &g_fxTypes[fx->subType];
    FxSwarm *d = fx->data;
    int texture = texGetId(look->picture);
    float t = fx->unk0C;
    unsigned int rgb = look->colour & 0xFFFFFF;
    unsigned int alpha = look->colour >> 24;
    unsigned int colour;
    float level;
    Mtx m;
    int i;

    if (t >= 0.0f && look->life > t && fx->time) {
        level = 1.0f;
        if (look->fadeIn > t)
            level = FADE(t, look->fadeIn);
        else if (t > look->life - look->fadeOut)
            level = FADE(look->life - t, look->fadeOut);
        colour = (unsigned int)(alpha * level) << 24 | rgb;
        sub_1ED50(texture);
        if (!light)
            sub_1C6F0((Mtx *)dword_7B0CC0->mtx208);
        else {
            matMul(&m, (Mtx *)light, (Mtx *)dword_7B0CC0->mtx208);
            sub_1C6F0(&m);
        }
        sub_18EA0(6, 45, 0x1006, fx->time * 4);
        for (i = 0; i < fx->time; i++) {
            float size = PIXELS(look->width * 0.8f);

            sub_12060(d->pos[i].x, d->pos[i].y, d->pos[i].z, colour, (look->growth * t + 1.0f) * size, (look->growthY * t + 1.0f) * size, d->spin[i] * t);
        }
        sub_459D0();
    }
}

typedef struct {
    Vec3  pos;                  /* 0x00 */
    int   unk0C[2];
    float spin[1];              /* 0x14 */
} FxSmoke;

/* smoke that rises, a square every tenth of a second */
void sub_14BB0(Fx *list, int mask)
{
    Fx *fx;
    int i;

    sub_1C720(texGetId(806));
    for (fx = list; fx; fx = fx->next)
        if (fxVisible(fx, mask)) {
            FxSmoke *d = fx->data;

            for (i = 0; i < fx->time; i++) {
                float t = fx->unk0C - i * 0.1f;

                if (t >= 0.0f && t < 1.5f) {
                    float size = (t * 3.0f + 1.0f) * (75.0f / 360.0f);
                    float angle = (d->spin[i] * t);
                    float level = 1.0f;
                    float x, y, z;

                    size *= 0.8f;
                    x = d->pos.x;
                    y = angle * 0.01f + d->pos.y;
                    z = d->pos.z;
                    if (t < 0.5f)
                        level = t * 2.0f;
                    else if (t > 1.0f)
                        level = (1.5f - t) * 2.0f;
                    sub_18EA0(6, 45, 0x1006, 4);
                    sub_12060(x, y, z, (unsigned int)(level * 32.0f) << 24 | 0x2F2F2F, size, size, angle * 0.017453292f);
                    sub_459D0();
                }
            }
        }
}

/* squares given off one after the other, that grow up to a limit; some turn with the direction they fly in */
void sub_15790(Fx *fx, FxLight *light)
{
    FxType *look = &g_fxTypes[fx->subType];
    FxSpray *d = fx->data;
    int texture = texGetId(look->picture);
    float largest = look->maxSize * 0.8f;
    float width = look->width * 0.8f;
    float height = look->height * 0.8f;
    unsigned int rgb = d->colour & 0xFFFFFF;
    unsigned int alpha = d->colour >> 24;
    Mtx m;
    int i;

    largest *= 1.0f / 512.0f;
    width *= 1.0f / 360.0f;
    height *= 1.0f / 360.0f;
    sub_1ED50(texture);
    if (!light)
        sub_1C6F0((Mtx *)dword_7B0CC0->mtx208);
    else {
        matMul(&m, light, dword_7B0CC0->mtx208);
        sub_1C6F0(&m);
    }
    sub_22FF0();
    for (i = 0; i < fx->time; i++) {
        float t = fx->unk0C - d->time[i];

        if (t >= look->unk1C && look->life > t) {
            float w = (look->growth * t + 1.0f) * width;
            float h = (look->growthY * t + 1.0f) * height;
            float angle = d->spin[i] * t;
            float level = 1.0f;
            unsigned int colour;

            if (look->fadeIn > t)
                level = (t - look->unk1C) / (look->fadeIn - look->unk1C);
            else if (t > look->life - look->fadeOut)
                level = (look->life - t) / look->fadeOut;
            colour = (unsigned char)(alpha * level) << 24 | rgb;
            w = MIN(w, largest);
            h = MIN(h, largest);
            if (fx->flags & 0x800000) {
                Vec3 v;
                float y = d->v[i].speed.y + 6.0f;

                v.x = d->v[i].speed.x;
                v.y = MAX(1.0f, y);
                v.z = d->v[i].speed.z;
                matRotateVec(sub_19610(), &v);
                angle = (float)atan2(v.x, v.y) - 0.7853982f;
            }
            sub_18EA0(6, 45, 0x1006, 4);
            sub_12060(d->p[i].pos.x, d->p[i].pos.y, d->p[i].pos.z, colour, w, h, angle);
            sub_459D0();
        }
    }
}

/* squares of different colours in one place that turns with its light */
void sub_15A70(Fx *fx, FxLight *light)
{
    FxType *look = &g_fxTypes[fx->subType];
    FxGroup *d = fx->data;
    Mtx a, b;
    Mtx *view;
    int i;

    sub_1ED50(texGetId(look->picture));
    if (!light)
        view = (Mtx *)dword_7B0CC0->mtx208;
    else {
        matMul(&a, (Mtx *)light, (Mtx *)dword_7B0CC0->mtx208);
        view = &a;
    }
    matMul(&b, &d->place, view);
    sub_1C6F0(&b);
    for (i = 0; i < fx->time; i++) {
        float t = fx->unk0C;

        if (t >= 0.0f && (look->life == 0.0f || look->life >= t)) {
            float angle = d->spin[i] * t + d->angle;
            float level = 1.0f;
            unsigned int rgb = d->colour[i] & 0xFFFFFF;
            unsigned int alpha = d->colour[i] >> 24;
            float w, h;

            if (look->life > 0.0f) {
                if (look->fadeIn > t)
                    level = t / look->fadeIn;
                else if (t > look->life - look->fadeOut)
                    level = (look->life - t) / look->fadeOut;
            }
            w = (t * look->growth + 1.0f) * look->width * (0.8f / 360.0f);
            h = (t * look->growthY + 1.0f) * look->height * (0.8f / 360.0f);
            sub_18EA0(6, 45, 0x1006, 4);
            sub_12060(d->pos[i].x, d->pos[i].y, d->pos[i].z, (unsigned char)(alpha * level) << 24 | rgb, w, h, angle);
            sub_459D0();
        }
    }
}

/* a line of light, 24 bytes; the second length and width are for more than one player (guess) */
typedef struct {
    unsigned int colour;        /* 0x00 unless the effect brings its own */
    int   picture;              /* 0x04 */
    float length, length2;      /* 0x08 */
    float width, width2;        /* 0x10 */
} FxBeam;
extern FxBeam dword_4E5DE8[];

void sub_14D60(Fx *fx)
{
    FxSquares *d = fx->data;

    if (fx->unk0C > 0.0f || !(fx->playerMask & (fx->playerMask - 1))) {
        unsigned int colour = fx->time;
        int tint = d->tint;
        FxBeam *look = &dword_4E5DE8[tint];
        float length, width;
        int several;                /* more than one player */
        Vec3 a, b;

        if (!colour)
            colour = look->colour;
        several = fx->playerMask & (fx->playerMask - 1);
        length = several ? dword_4E5DE8[tint].length2 : dword_4E5DE8[tint].length;
        width = several ? dword_4E5DE8[tint].width2 : dword_4E5DE8[tint].width;
        width *= 1.0f / 360.0f;
        width *= 0.8f;
        sub_1ED50(texGetId(look->picture));
        a.x = d->pos.x;
        a.y = d->pos.y;
        a.z = d->pos.z;
        b.x = d->dir.x * length + a.x;
        b.y = d->dir.y * length + a.y;
        b.z = d->dir.z * length + a.z;
        sub_18EA0(3, 45, 0x1006, 6);
        PUT(a.x); PUT(a.y); PUT(a.z); PUT_COLOUR(colour); PUT(0.0f); PUT(0.0f); PUT(0.0f); PUT(0.0f - width);
        PUT(a.x); PUT(a.y); PUT(a.z); PUT_COLOUR(colour); PUT(0.0f); PUT(1.0f); PUT(0.0f); PUT(width);
        PUT(b.x); PUT(b.y); PUT(b.z); PUT_COLOUR(colour); PUT(1.0f); PUT(0.0f); PUT(0.0f); PUT(0.0f - width);
        PUT(a.x); PUT(a.y); PUT(a.z); PUT_COLOUR(colour); PUT(0.0f); PUT(1.0f); PUT(0.0f); PUT(width);
        PUT(b.x); PUT(b.y); PUT(b.z); PUT_COLOUR(colour); PUT(1.0f); PUT(0.0f); PUT(0.0f); PUT(0.0f - width);
        PUT(b.x); PUT(b.y); PUT(b.z); PUT_COLOUR(colour); PUT(1.0f); PUT(1.0f); PUT(0.0f); PUT(width);
        sub_459D0();
    }
}

/* a place that matTransformPoint4 has brought into clip space */
#define IN_VIEW(p) ((p).x >= 0.0f - (p).w && (p).x <= (p).w && (p).y >= 0.0f - (p).w && (p).y <= (p).w && (p).z >= 0.0f - (p).w && (p).z <= (p).w)

/* a line between two places as a flat picture of the same width at both ends. The width is worked in at each corner: as part of dx and dy it gives other registers in both callers */
static __forceinline void putLine(Vec4 *a, Vec4 *b, float width, unsigned int colour)
{
    float ka = 1.0f / a->w, kb = 1.0f / b->w;
    float x0, y0, x1, y1, dx, dy;
    Vec3 p0, p1, p2, p3;

    a->x *= ka;
    a->y *= ka;
    a->z *= ka;
    b->x *= kb;
    b->y *= kb;
    b->z *= kb;
    x0 = dword_7E71C8->halfWidth * a->x + dword_7E71C8->cx;
    y0 = (a->y * -dword_7E71C8->halfHeight) + dword_7E71C8->cy;
    x1 = dword_7E71C8->halfWidth * b->x + dword_7E71C8->cx;
    y1 = (b->y * -dword_7E71C8->halfHeight) + dword_7E71C8->cy;
    dx = x1 - x0;
    dy = y1 - y0;
    p0.x = x0 + dy * width * 0.5f;
    p0.y = y0 - dx * width * 0.5f;
    p2.x = x1 + dy * width * 0.5f;
    p2.y = y1 - dx * width * 0.5f;
    p1.x = x0 - dy * width * 0.5f;
    p1.y = y0 + dx * width * 0.5f;
    p3.x = x1 - dy * width * 0.5f;
    p3.y = y1 + dx * width * 0.5f;
    sub_18EA0(3, 13, 61, 6);
    pushFloat3(p1.x, p1.y, a->z); PUT_COLOUR(colour); PUT(0.0f); PUT(0.0f);
    pushFloat3(p3.x, p3.y, b->z); PUT_COLOUR(colour); PUT(0.0f); PUT(1.0f);
    pushFloat3(p0.x, p0.y, a->z); PUT_COLOUR(colour); PUT(1.0f); PUT(0.0f);
    pushFloat3(p3.x, p3.y, b->z); PUT_COLOUR(colour); PUT(0.0f); PUT(1.0f);
    pushFloat3(p0.x, p0.y, a->z); PUT_COLOUR(colour); PUT(1.0f); PUT(0.0f);
    pushFloat3(p2.x, p2.y, b->z); PUT_COLOUR(colour); PUT(1.0f); PUT(1.0f);
    sub_459D0();
}

/* lines that fly, all of the same age */
/* streaks: a line for each, all of one colour */
void sub_15C90(Fx *fx, FxLight *light)
{
    Streaks *d = fx->data;
    FxType *look = &g_fxTypes[fx->subType];
    int texture = texGetId(look->picture);
    float width = look->unk34;
    unsigned int rgb = look->colour & 0xFFFFFF;
    unsigned int alpha = look->colour >> 24;
    unsigned int level = (unsigned int)(((look->life - fx->unk0C) / look->life) * alpha);
    unsigned int colour = SWAP_BYTES(level << 24 | rgb);
    Mtx m;
    int i;

    sub_1ED50(texture);
    if (!light)
        light = (FxLight *)dword_7B0CC0->mtx20C;
    else {
        matMul(&m, light, dword_7B0CC0->mtx20C);
        light = (FxLight *)&m;
    }
    for (i = 0; i < fx->time; i++) {
        Vec4 a, b;

        matTransformPoint4(light, &d->p[i].a, &a);
        matTransformPoint4(light, &d->p[i].b, &b);
        if (IN_VIEW(a) && IN_VIEW(b))
            putLine(&a, &b, width, colour);
    }
}

/* the same, given off one after the other */
/* the same with an age for each streak, which gives its alpha */
void sub_161E0(Fx *fx, FxLight *light)
{
    FxType *look = &g_fxTypes[fx->subType];
    FxStreakSpray *d = fx->data;
    int texture = texGetId(look->picture);
    float width = look->unk34;
    unsigned int alpha = look->colour >> 24;
    unsigned int rgb = look->colour & 0xFFFFFF;
    Mtx m;
    int i;

    sub_1ED50(texture);
    if (!light)
        light = (FxLight *)dword_7B0CC0->mtx20C;
    else {
        matMul(&m, light, dword_7B0CC0->mtx20C);
        light = (FxLight *)&m;
    }
    for (i = 0; i < fx->time; i++) {
        float t = fx->unk0C - d->time[i];

        if (t >= 0.0f && look->life > t) {
            Vec4 a, b;

            matTransformPoint4(light, &d->p[i].a, &a);
            matTransformPoint4(light, &d->p[i].b, &b);
            if (IN_VIEW(a) && IN_VIEW(b)) {
                unsigned int level = (unsigned int)((look->life - t) / look->life * alpha);
                unsigned int colour = SWAP_BYTES(level << 24 | rgb);

                putLine(&a, &b, width, colour);
            }
        }
    }
}

/* a whole picture between four points of the world; width and height are not used */
void sub_167B0(int width, int height, unsigned int colour, Vec3 *a, Vec3 *b, Vec3 *c, Vec3 *d)
{
    colour = SWAP_COLOUR(colour);
    sub_18EA0(3, 13, 61, 6);
    PUT_POINT(a); PUT_COLOUR(colour); PUT(0.0f); PUT(0.0f);
    PUT_POINT(b); PUT_COLOUR(colour); PUT(1.0f); PUT(0.0f);
    PUT_POINT(c); PUT_COLOUR(colour); PUT(0.0f); PUT(1.0f);
    PUT_POINT(b); PUT_COLOUR(colour); PUT(1.0f); PUT(0.0f);
    PUT_POINT(c); PUT_COLOUR(colour); PUT(0.0f); PUT(1.0f);
    PUT_POINT(d); PUT_COLOUR(colour); PUT(1.0f); PUT(1.0f);
    sub_459D0();
}

#define PUT_BOTH(i, u) \
    PUT(d->p[(i) * 2].x); PUT(d->p[(i) * 2].y); PUT(d->p[(i) * 2].z); PUT_COLOUR(edge[0] | rgb); PUT(u); PUT(0.0f); \
    PUT(d->p[(i) * 2 + 1].x); PUT(d->p[(i) * 2 + 1].y); PUT(d->p[(i) * 2 + 1].z); PUT_COLOUR(edge[1] | rgb); PUT(u); PUT(1.0f)

/* a ring of four equal quarters round a place; its two edges have an alpha of their own */
void sub_16AD0(Fx *fx)
{
    FxRing *d = fx->data;
    FxType *look = &g_fxTypes[fx->subType];
    float level = 1.0f;
    unsigned int rgb, edge[2];
    float alpha;
    Mtx m, size, turn, all;
    int i;

    if (look->life > 0.0f) {
        if (look->fadeIn > fx->unk0C)
            level = fx->unk0C / look->fadeIn;
        else if (fx->unk0C > look->life - look->fadeOut)
            level = (look->life - fx->unk0C) / look->fadeOut;
    }
    alpha = (float)(look->colour >> 24 & 0x7F);
    edge[0] = (unsigned int)(level * alpha);
    edge[1] = (unsigned int)(alpha * d->unk12C * level);
    edge[0] <<= 24;
    edge[1] <<= 24;
    rgb = look->colour & 0xFFFFFF;
    sub_19D70(look->kind);
    sub_153600(&size, d->size.x, d->size.y, d->size.z);
    for (i = 0; i < 4; i++) {
        sub_1531D0(&m, &d->m);
        sub_153440(&turn, i * 1.5707964f + d->unk124);
        sub_153650(&m, &turn);
        sub_153650(&m, &size);
        matSetPosition((float *)&m, fx->pos.x, fx->pos.y, fx->pos.z);
        matMul(&all, &m, dword_7B0CC0->mtx208);
        sub_1C6F0(&all);
        sub_1C720(texGetId(look->picture));
        sub_18EA0(2, 13, 22, 16);
        PUT_BOTH(0, 0.0f);
        PUT_BOTH(1, 0.125f);
        PUT_BOTH(2, 0.25f);
        PUT_BOTH(3, 0.375f);
        PUT_BOTH(4, 0.5f);
        PUT_BOTH(5, 0.625f);
        PUT_BOTH(6, 0.75f);
        PUT_BOTH(7, 0.875f);
        sub_459D0();
    }
}
