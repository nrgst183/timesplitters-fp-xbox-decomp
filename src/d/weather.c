/* Rain and snow. */
#include <string.h>
#include <math.h>
#include "fx.h"
#include "draw.h"
#include "system.h"
#include "actors.h"
#include "level.h"
#include "rooms.h"
#include "texture.h"
#include "game.h"
#include "sound.h"
#include "maths.h"
#include "effects.h"
#include "cpu.h"
#include "chrcalls.h"
#include "curves.h"
#include "drawcalls.h"
#include "nearby.h"
#include "drawstate.h"

typedef struct {            /* 40 bytes: one weather definition */
    int   type;             /* 1 rain, 2 rain with splashes, 3 snow, 5 other (docs/REFERENCES.md) */
    int   unk04[9];
} WeatherDef;

extern int   dword_7AC800, dword_7AC808, dword_7AC80C;
extern float dword_7AC810;
extern WeatherDef *dword_7AC804;
typedef struct {            /* 40 bytes: a drop or splash on the screen of one player */
    float x, y;             /* 00 0..1 */
    float age;              /* 08 0..1 */
    float unk0C;            /* 0C added to the age each second */
    float w, h;             /* 10 */
    float w2, h2;           /* 18 */
    float unk20;            /* 20 seconds until it starts to run, sub_11A100 */
    int   active;           /* 24 */
} ScreenDrop;

typedef struct {            /* 36 bytes, 60 at dword_7AC874 */
    Vec3  pos;
    Vec3  vel;              /* 0C */
    float angle, turn;      /* 18 radians */
    float unk20;            /* 20 seconds, below 0: not used */
} WeatherRec36;

typedef struct {            /* 68 bytes, 4 at unk_4E62E8 */
    int   rooms[4];         /* 00 */
    int   model;            /* 10 -1 = none */
    int   count;            /* 14 pieces for each tick */
    Vec3  base;             /* 18 the wind at full strength */
    Vec3  unk24;            /* 24 wind */
    float unk30;            /* 30 how well its drops can be seen, sub_11A600 */
    Prop *prop;             /* 34 */
    float unk38;
    int   unk3C;            /* 3C tick when it was last seen, sub_11ACF0 */
    float total;            /* 40 sum of the weights of the rooms */
} WeatherRec68;

typedef struct { float start, length; } CellSpan;      /* the part of a cell that lies in the box */

typedef struct {            /* 52 bytes: a box in which it rains or snows, cut into cells */
    int   unk00[6];
    int   count[3];         /* 18 cells along x, y and z */
    CellSpan *x, *y, *z;    /* 24 one block of memory */
    Vec3 *cells;            /* 30 corner of each */
} WeatherBox;
ASSERT_SIZE(WeatherBox, 52);

typedef struct {            /* 60 bytes for each room */
    int   unk00[12];
    int   unk30;
    int   numBoxes;         /* 34 */
    WeatherBox *boxes;      /* 38 */
} RoomWeather;

typedef struct {            /* 28 bytes: a rain drop or snow flake in the box that is repeated around the player */
    Vec3  pos;
    Vec3  vel;              /* 0C its own movement */
    float wind;             /* 18 how much the wind moves it */
} Flake;

typedef struct {            /* 48 bytes, 8 for each player */
    float x, y, z;          /* 00 */
    int   unk0C;
    float age;              /* 10 0..1 */
    float speed;            /* 14 */
    float wind;             /* 18 */
    float unk1C, unk20, unk24;
    float unk28;
    float alpha;            /* 2C */
} ViewDrop;


typedef struct {            /* 48 bytes */
    Vec3  pos;
    unsigned int colour;    /* 0C */
    float uv[4][2];         /* 10 for four textures at once */
} ScreenVertex;
typedef struct { ScreenVertex v[4]; } ScreenQuad;

extern ScreenDrop *dword_7AC828;
extern ViewDrop *dword_7AC824;
extern WeatherRec36 *dword_7AC874;
extern WeatherRec68 unk_4E62E8[4];
extern int   dword_7AC878;
typedef struct {            /* for each player */
    int   started[6];       /* the drops have their places */
    float snow[6];          /* 18 how well the drops close to the eyes can be seen, 0..1 */
    float rain[6];          /* 30 the same of those on the screen */
} ScreenWeather;
extern ScreenWeather dword_7AC82C;
extern Flake *dword_73D9B4;
extern Vec3  dword_73D988;
extern int   dword_73D9A0;
extern float dword_73D998, flt_73D984, flt_73D978, flt_73D9A8, flt_7AC7E4;
extern WeatherDef unk_4E63F8[];
static int   g_rainOn, g_snowOn, g_weather5On;
extern RoomWeather *dword_73D9B8;
extern int   dword_73D974;
extern float dword_73D9A4, flt_73D99C;
static float dword_73D9B0;
extern short word_4E62E0, word_4E62E4;

int   sub_3381D0(Player *player);
int   sparksMax(void);
void  sub_F90D0(int);
float sub_187D50(float x);
void  sub_11B110(void);
static int   dword_73D980;
void  sub_11ACF0(void);
void  sub_1166D0(void);
int   sub_1E5B0(int);
unsigned char sub_1E630(unsigned char);
int   sub_1E650(int);
void  sub_1E6C0(int *, int);
float sub_1E660(float);
float sub_217020(void);
void  sub_1FFE0(int *);
void  sub_1D900(float, float, float, float, float);
void  sub_1E1A0(float, float, float, float, float, float);

/* the colour of the push buffer: bytes reversed, alpha at half scale */
#define SWAP_COLOUR(c, alpha) (((alpha) << 24) | (((c) & 0xFF00) << 8) | (((c) & 0xFF0000) >> 8) | ((c) >> 24))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

static __inline float sineOf(float x)
{
    x *= 325.94931f;
    return dword_7A38A0[(int)(x + 0.5f) & 0x7FF];
}

static __inline float cosineOf(float x)
{
    x *= 325.94931f;
    return dword_7A38A0[((int)(x + 0.5f) + 512) & 0x7FF];
}

#define DEG2RAD 0.017453292f

/* the sides of what a view shows, as directions that point out of it, and last the direction in which it looks */
static void sub_1167A0(PlayerView *view, Vec3 *sides)
{
    float half = view->fov * DEG2RAD;
    Vec3 out[4];
    float m[16];

    half *= 0.5f;
    out[0].x = 0.0f - view->unk370.x;
    out[0].y = 0.0f - view->unk370.y;
    out[0].z = 0.0f - view->unk370.z;
    out[1].x = 0.0f - view->unk364.x;
    out[1].y = 0.0f - view->unk364.y;
    out[1].z = 0.0f - view->unk364.z;
    out[2].x = view->unk370.x;
    out[2].y = view->unk370.y;
    out[2].z = view->unk370.z;
    out[3].x = view->unk364.x;
    out[3].y = view->unk364.y;
    out[3].z = view->unk364.z;
    matFromAxisAngle(m, &view->unk364.x, -half);
    matRotateVec(m, &out[2]);
    matFromAxisAngle(m, &view->unk364.x, half);
    matRotateVec(m, &out[0]);
    matFromAxisAngle(m, &view->unk370.x, -half);
    matRotateVec(m, &out[1]);
    matFromAxisAngle(m, &view->unk370.x, half);
    matRotateVec(m, &out[3]);
    sides[0].x = out[0].x;
    sides[0].y = out[0].y;
    sides[0].z = out[0].z;
    sides[1].x = out[1].x;
    sides[1].y = out[1].y;
    sides[1].z = out[1].z;
    sides[2].x = out[2].x;
    sides[2].y = out[2].y;
    sides[2].z = out[2].z;
    sides[3].x = out[3].x;
    sides[3].y = out[3].y;
    sides[3].z = out[3].z;
    sides[4].x = view->unk334.x;
    sides[4].y = view->unk334.y;
    sides[4].z = view->unk334.z;
}

/* makes a box larger, so that a point lies in it */
#define BOX_ADD(low, high, p) \
    if ((low)->x > (p).x) (low)->x = (p).x; \
    if ((low)->y > (p).y) (low)->y = (p).y; \
    if ((low)->z > (p).z) (low)->z = (p).z; \
    if ((p).x > (high)->x) (high)->x = (p).x; \
    if ((p).y > (high)->y) (high)->y = (p).y; \
    if ((p).z > (high)->z) (high)->z = (p).z

/* the box round the eye and the four corners of the picture at a distance */
static void sub_1169C0(PlayerView *view, Vec3 *low, Vec3 *high, float reach)
{
    Vec3 far, right, up, p;
    float half;

    far.x = view->unk334.x * reach + view->unk27C.x;
    far.y = view->unk334.y * reach + view->unk27C.y;
    far.z = view->unk334.z * reach + view->unk27C.z;
    half = view->fov * DEG2RAD;
    half *= 0.5f;
    half = (float)atan(half) * reach;     /* atan, where tan would be right, is the original's */
    right.x = view->unk370.x * half;
    right.y = view->unk370.y * half;
    right.z = view->unk370.z * half;
    up.x = view->unk364.x * half;
    up.y = view->unk364.y * half;
    up.z = view->unk364.z * half;
    p.x = far.x - right.x - up.x;
    p.y = far.y - right.y - up.y;
    p.z = far.z - right.z - up.z;
    low->x = MIN(p.x, view->unk27C.x);
    low->y = MIN(p.y, view->unk27C.y);
    low->z = MIN(p.z, view->unk27C.z);
    high->x = MAX(p.x, view->unk27C.x);
    high->y = MAX(p.y, view->unk27C.y);
    high->z = MAX(p.z, view->unk27C.z);
    p.x = far.x + right.x - up.x;
    p.y = far.y + right.y - up.y;
    p.z = far.z + right.z - up.z;
    BOX_ADD(low, high, p);
    p.x = far.x - right.x + up.x;
    p.y = far.y - right.y + up.y;
    p.z = far.z - right.z + up.z;
    BOX_ADD(low, high, p);
    p.x = far.x + right.x + up.x;
    p.y = far.y + right.y + up.y;
    p.z = far.z + right.z + up.z;
    BOX_ADD(low, high, p);
}

/* moves the drops or flakes; they come back on the other side of their box */
static void sub_116D10(int count, float w, float h, float d)
{
    float dt = (1.0f / (float)dword_4E8CEC) * dword_4E794C;
    int i;

    for (i = 0; i < count; i += sub_1CDAE0()) {
        Flake *p = &dword_73D9B4[i];
        p->pos.x += (p->wind * dword_73D988.x * 12.0f + p->vel.x) * dt;
        p->pos.y += p->vel.y * dt;
        p->pos.z += (p->wind * dword_73D988.z * 12.0f + p->vel.z) * dt;
        while (p->pos.x < 0.0f)
            p->pos.x += w;
        while (p->pos.y < 0.0f)
            p->pos.y += h;
        while (p->pos.z < 0.0f)
            p->pos.z += d;
        while (p->pos.x >= w)
            p->pos.x -= w;
        while (p->pos.y >= h)
            p->pos.y -= h;
        while (p->pos.z >= d)
            p->pos.z -= d;
    }
}

/* n: number of the cell in which a place lies, and of the first one behind it */
static __forceinline int cellOf(float *place, float inv)
{
    float at = *place * inv;
    int n = (int)at;

    if (*place < 0.0f && at - n != 0.0f)
        n--;
    return n;
}

static __forceinline int cellAfter(float *place, float inv)
{
    float at = *place * inv;
    int n = (int)at;

    if (*place > 0.0f && at - n != 0.0f)
        n++;
    return n;
}

static __inline float dot3(Vec3 *n, float x, float y, float z)
{
    return n->x * x + n->y * y + n->z * z;
}

/* draws the drops of each cell that the view can see; the last `fade` metres before the end get paler */
/* NONMATCHING: about 50 of 284 instructions: low.z > cell->z + d loads d first in the original, and with that the registers of the sums behind it
   change; difftest INCOMPLETE (seeds 1, 77, 5303: 28, 16 and 16 runs the same, none different, limits hit, 13 to 22% executed). */
void sub_116EC0(int *record, float w, float h, float d, float reach, float fade, unsigned int colour)
{
    int i = dword_7B0CC0->numRooms;
    float range = fade > 2.5f ? 2.5f : fade;
    float scale = 1.0f / range;
    float alpha = (float)(colour >> 24);
    Vec3 low, high, bounds[2], sides[5];
    int j, k, x, y, z;

    sub_1167A0(dword_7B0CC0, sides);
    sub_1169C0(dword_7B0CC0, &low, &high, reach);
    while (--i >= 0) {
        int room = dword_7B0CC0->rooms[i];
        RoomWeather *weather = &dword_73D9B8[room - 1];
        float **limits = (float **)sub_87880(room);

        for (j = weather->numBoxes - 1; j >= 0; j--) {
            WeatherBox *box = &weather->boxes[j];
            float *limit = limits[j];

            if (low.x > limit[3] || limit[0] > high.x || low.y > limit[4] || limit[1] > high.y
                || low.z > limit[5] || limit[2] > high.z)
                continue;
            for (z = box->count[2] - 1; z >= 0; z--) {
                for (x = box->count[0] - 1; x >= 0; x--) {
                    for (y = box->count[1] - 1; y >= 0; y--) {
                        Vec3 *cell = &box->cells[(z * box->count[1] + y) * box->count[0] + x];
                        float dx, dy, dz, strength;
                        unsigned int fraction;
                        float *m;

                        if (low.x > cell->x + w || cell->x > high.x || low.z > cell->z + d || cell->z > high.z)
                            continue;
                        dx = cell->x - dword_7B0CC0->unk27C.x;
                        dy = cell->y - dword_7B0CC0->unk27C.y;
                        dz = cell->z - dword_7B0CC0->unk27C.z;
                        for (k = 3; k >= 0; k--) {
                            float nearX = dx, nearY = dy, nearZ = dz;       /* the corner that lies deepest inside */

                            if (sides[k].x < 0.0f)
                                nearX += w;
                            if (sides[k].y < 0.0f)
                                nearY += h;
                            if (sides[k].z < 0.0f)
                                nearZ += d;
                            if (dot3(&sides[k], nearX, nearY, nearZ) > 0.0f)
                                goto next;
                        }
                        if (sides[4].x < 0.0f)
                            dx += w;
                        if (sides[4].y < 0.0f)
                            dy += h;
                        if (sides[4].z < 0.0f)
                            dz += d;
                        strength = (fade - (sides[4].y * dy + (sides[4].x * dx + sides[4].z * dz))) * scale;
                        if (strength < 0.0f)
                            continue;
                        if (strength > 1.0f)
                            strength = 1.0f;
                        bounds[0].x = limit[0] - cell->x;
                        bounds[0].y = limit[1] - cell->y;
                        bounds[0].z = limit[2] - cell->z;
                        bounds[1].x = limit[3] - cell->x;
                        bounds[1].y = limit[4] - cell->y;
                        bounds[1].z = limit[5] - cell->z;
                        sub_1E5C0(bounds);
                        m = dbAlloc(64);
                        matLookAlong(m, dword_7B0CC0->unk27C.x - cell->x, dword_7B0CC0->unk27C.y - cell->y, dword_7B0CC0->unk27C.z - cell->z,
                                     dword_7B0CC0->unk334.x, dword_7B0CC0->unk334.y, dword_7B0CC0->unk334.z,
                                     dword_7B0CC0->unk364.x, dword_7B0CC0->unk364.y, dword_7B0CC0->unk364.z);
                        sub_1C6F0((Mtx *)m);
                        fraction = (unsigned int)(strength * alpha);
                        sub_1E680((fraction << 24) | (colour & 0xFFFFFF));
                        sub_20060(record);
                    next:;
                    }
                }
            }
        }
    }
    sub_1C6F0((Mtx *)dword_7B0CC0->mtx208);
}

/* cuts the boxes of all rooms into cells of this size */
void sub_117390(float w, float h, float d)
{
    int room, i, x, y, z;

    for (room = 1; room < g_numRooms + 1; room++) {
        RoomWeather *weather = &dword_73D9B8[room - 1];
        float **limits = (float **)sub_87880(room);

        for (i = 0; i < weather->numBoxes; i++) {
            WeatherBox *box = &weather->boxes[i];
            float *limit = limits[i];
            int total, low, high, spans;
            Vec3 corner, end;

            box->cells = 0;
            box->x = 0;
            box->y = 0;
            box->z = 0;
            box->count[0] = 0;
            box->count[1] = 0;
            box->count[2] = 0;
            low = cellOf(&limit[0], 1.0f / w);
            high = cellAfter(&limit[3], 1.0f / w);
            box->count[0] = high - low;
            low = cellOf(&limit[1], 1.0f / h);
            high = cellAfter(&limit[4], 1.0f / h);
            box->count[1] = high - low;
            low = cellOf(&limit[2], 1.0f / d);
            high = cellAfter(&limit[5], 1.0f / d);
            box->count[2] = high - low;
            total = box->count[0] * box->count[1] * box->count[2];
            if (total > 0) {
                spans = box->count[0] + box->count[1] + box->count[2];
                box->x = heapAlloc((spans * sizeof(CellSpan) + 15) & ~15, 2, 0, 0);
                box->y = box->x + box->count[0];
                box->z = box->y + box->count[1];
                box->cells = heapAlloc((total * sizeof(Vec3) + 15) & ~15, 2, 0, 0);
            }
            for (z = 0; z < box->count[2]; z++) {
                float startZ = 0.0f;
                float lengthZ = d;
                float placeZ = (float)z * d + limit[2];
                int nZ;

                nZ = cellOf(&placeZ, 1.0f / d);
                corner.z = (float)nZ * d;
                end.z = corner.z + d;
                if (limit[2] > corner.z)
                    startZ = limit[2] - corner.z;
                if (end.z > limit[5])
                    lengthZ = limit[5] - corner.z;
                for (x = 0; x < box->count[0]; x++) {
                    float startX = 0.0f;
                    float lengthX = w;
                    float placeX = (float)x * w + limit[0];
                    int nX;

                    nX = cellOf(&placeX, 1.0f / w);
                    corner.x = (float)nX * w;
                    end.x = corner.x + w;
                    if (limit[0] > corner.x)
                        startX = limit[0] - corner.x;
                    if (end.x > limit[3])
                        lengthX = limit[3] - corner.x;
                    for (y = 0; y < box->count[1]; y++) {
                        Vec3 *cell = &box->cells[x + box->count[0] * (y + z * box->count[1])];
                        float startY = 0.0f;
                        float lengthY = h;
                        float placeY = (float)y * h + limit[1];
                        int nY;

                        nY = cellOf(&placeY, 1.0f / h);
                        corner.y = (float)nY * h;
                        end.y = corner.y + h;
                        if (limit[1] > corner.y)
                            startY = limit[1] - corner.y;
                        if (end.y > limit[4])
                            lengthY = limit[4] - corner.y;
                        cell->x = corner.x;
                        cell->y = corner.y;
                        cell->z = corner.z;
                        box->x[x].start = startX;
                        box->y[y].start = startY;
                        box->z[z].start = startZ;
                        box->x[x].length = lengthX;
                        box->y[y].length = lengthY;
                        box->z[z].length = lengthZ;
                    }
                }
            }
        }
    }
}

/* wind for the rain, from the clock: a slow wave, gusts and fast ones that take away */
static void sub_117870(float a, float b, float c)
{
    float t = dword_7AC820 * 0.25f;
    float slow[2], gust[2], fast[2];         /* x and z */

    slow[0] = sineOf((t * 6.2831855f) * 0.1f) * a;
    slow[1] = cosineOf((t * 6.2831855f) * 0.12f) * a;
    gust[0] = sineOf((t + 1.0f) * 1.8849558f) * b;
    gust[1] = cosineOf((t + 0.3f) * 1.5079645f) * b;
    fast[0] = sineOf((t + 5.0f) * 5.215044f) * c;
    fast[1] = sineOf((t + 3.0f) * 4.3982296f) * c;
    dword_73D988.y = 0.0f;
    dword_73D988.x = ((MAX(gust[0], 0.0f) + slow[0]) - MAX(fast[0], 0.0f)) * 0.5f - 0.5f;
    dword_73D988.z = ((MAX(gust[1], 0.0f) + slow[1]) - MAX(fast[1], 0.0f)) * 0.5f + 0.25f;
}

void sub_117A30(void)
{
    int i;

    dword_73D9B8 = (RoomWeather *)heapAlloc(g_numRooms * sizeof(RoomWeather), 2, 0, 0);
    for (i = 1; i < g_numRooms + 1; i++) {
        RoomWeather *w = &dword_73D9B8[i - 1];
        int *boxes = (int *)sub_87880(i);
        w->numBoxes = 0;
        while (boxes[w->numBoxes])
            w->numBoxes++;
        w->boxes = heapAlloc(w->numBoxes * sizeof(WeatherBox), 2, 0, 0);
        dword_73D9B8[i - 1].unk30 = 0;
    }
    for (i = 0; i < 6; i++)
        dword_7AC82C.started[i] = 0;
}

#define OUTSIDE(p, size) ((p)->pos.x < 0.0f || (p)->pos.x >= size || (p)->pos.y < 0.0f || (p)->pos.y >= size || (p)->pos.z < 0.0f || (p)->pos.z >= size)

/* snow flakes as points */
static void sub_117AF0(int *state, int texture)
{
    float size = dword_7B0CC0->unk268 * 0.088000007f;
    int i;

    sub_1E6C0(state, 0);
    sub_1E660(size);
    sub_1D3E0(-1, texture, ((float)dword_4E8CF4 / (float)dword_4C045C) / ((float)dword_4E8CF0 / (float)dword_4C0458),
        dword_7B0CC0->unk268 * 8.0f, 2.0f, 0, 0, 1);
    for (i = 0; i < 512; i += sub_1CDAE0()) {
        Flake *p = &dword_73D9B4[i];
        if (OUTSIDE(p, 8.0f))
            continue;
        sub_1D900(p->pos.x, p->pos.y, p->pos.z, size, 0.0f);
    }
    sub_1D380();
    sub_1FFE0(state);
}

/* rain drops as lines */
static void sub_117C20(int *state, int texture)
{
    int i;

    sub_1E6C0(state, 0);
    sub_1DB90(-1, texture, 0.05f, 0.0f);
    for (i = 0; i < 216; i += sub_1CDAE0()) {
        Flake *p = &dword_73D9B4[i];
        float r, wind;
        if (OUTSIDE(p, 6.0f))
            continue;
        r = sub_153BD0() - 0.5f;
        r = r + r;
        wind = p->wind;
        r = r * r * r * 0.1f;
        sub_1E1A0(p->pos.x, p->pos.y, p->pos.z, (dword_73D988.x * wind + r) + p->pos.x, p->pos.y - 0.3f,
            (dword_73D988.z * wind + r) + p->pos.z);
    }
    sub_1D380();
    sub_1FFE0(state);
}

/* a new drop on the screen */
static void sub_118100(PlayerView *view, ScreenDrop *d, float wind)
{
    WeatherDef *def = &dword_7AC804[dword_7AC808];
    float size;

    d->age = 0.0f;
    d->unk0C = (sub_153BD0() + 1.0f) * 0.5f;
    d->active = 0;
    if (dword_7AC82C.snow[view->num] == 1.0f && view->unk334.y > sub_153BD0() - 0.9f && (sub_153BD0() > 0.5f || wind < 0.0f)) {
        if (def->type == 1 || def->type == 2)
            size = 0.01f;
        else
            size = 0.035f;
        d->active = 1;
        d->x = sub_153BD0();
        d->y = sub_153BD0();
        d->unk20 = sub_153BD0() * 0.25f;
        d->w = (sub_153BD0() * 0.8f + 1.1f) * size;
        d->h = (sub_153BD0() * 0.9f + 1.0f) * size;
        d->w2 = (sub_153BD0() * 0.6f + 1.3f) * size;
        d->h2 = (sub_153BD0() * 0.7f + 1.2f) * size;
    }
}

static __inline float square(float x)
{
    return x * x;
}

static void sub_118240(int alpha, int alpha2)
{
    int tex = texGetId(854);
    int w = g_texTable->info[tex].width;
    int h = g_texTable->info[tex].height;
    int i;

    sub_1ED50(tex);
    sub_19D70(10);
    for (i = 0; i < 50; i++) {
        ScreenDrop *d = &dword_7AC828[dword_7B0CC0->num * 50 + i];
        if (d->active) {
            float rx = (float)dword_7E71C8->width;
            float x = d->x * rx;
            float y = (float)dword_7E71C8->height * d->y;
            float dh = d->h * rx;
            float a = (1.0f - square(d->age)) * alpha;
            float dw = d->w * rx;
            sub_1F090((int)(x - dw), (int)(y - dh), (int)(dw + x), (int)(dh + y), 0, 0, w * 16, h * 16,
                      ((int)a & 0xFF) | 0x6E7F7F00);
        }
    }
    sub_19D70(11);
    for (i = 0; i < 50; i++) {
        ScreenDrop *d = &dword_7AC828[dword_7B0CC0->num * 50 + i];
        if (d->active) {
            float x = ((sub_153BD0() - 0.5f) * 0.0080000004f + d->x) * dword_7E71C8->width;
            float y = ((sub_153BD0() - 0.5f) * 0.0080000004f + d->y) * dword_7E71C8->height;
            float a = (1.0f - square(d->age)) * alpha2;
            float rx = (float)dword_7E71C8->width;
            float dh = d->h2 * rx;
            float dw = d->w2 * rx;
            sub_1F090((int)(x - dw), (int)(dh + y), (int)(dw + x), (int)(y - dh), 0, 0, w * 16, h * 16,
                      ((int)a & 0xFF) | 0x6E7F7F00);
        }
    }
}

void sub_118480(unsigned int alpha)
{
    int i, k;

    sub_19D70(1);
    for (k = 0; k < 4; k++) {
        int tex = texGetId(k + 856);
        int w = g_texTable->info[tex].width;
        int h = g_texTable->info[tex].height;
        sub_1ED50(tex);
        for (i = k * 8; i < k * 8 + 8; i++) {
            ScreenDrop *d = &dword_7AC828[dword_7B0CC0->num * 32 + i];
            if (d->active) {
                float rx = (float)dword_7E71C8->width;
                float x = d->x * rx;
                float y = (float)dword_7E71C8->height * d->y;
                float dw = d->w * rx * 0.5f;
                int x0 = (int)(x - dw);
                int x1 = (int)(dw + x);
                float dh = d->h * rx * 0.5f;
                int y0 = (int)(y - dh);
                int y1 = (int)(dh + y);

                if (x1 >= dword_7E71C8->x0 && x0 < dword_7E71C8->x1 && y1 >= dword_7E71C8->y0 && y0 < dword_7E71C8->y1)
                    sub_1F090(x0, y0, x1, y1, 0, 0, w * 16, h * 16,
                              ((unsigned int)((1.0f - d->age * d->age) * alpha) & 0xFF) | 0x6E7F7F00);
            }
        }
    }
}

void sub_1189C0(void)
{
    int i, j;

    WeatherRec68 *r = unk_4E62E8;
    for (i = 0; i < 4; i++) {
        Vec3 v;
        j = 0;
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = 0.0f;
        r->prop = 0;
        if (r->model != -1)
            r->prop = propCreate(r->model, &v, &v, 0, 0);
        r->unk38 = 0.0f;
        r->unk3C = -1;
        r->unk24.x = 0.0f;
        r->unk24.y = 0.0f;
        r->unk24.z = 0.0f;
        r->total = 0.0f;
        while (r->rooms[j] && j < 4) {
            r->total += F32(&g_rooms[r->rooms[j]], 0xAC);
            j++;
        }
        r++;
    }
    memset(dword_7AC824, 0, 0x900);
    for (i = 0; i < 6; i++)
        dword_7AC82C.started[i] = 0;
    for (i = 0; i < 60; i++)
        dword_7AC874[i].unk20 = -1.0f;
    dword_7AC878 = 0;
}

void sub_118CD0(void)
{
    float dt = 1.0f / dword_4E8CEC;

    dt *= dword_4E794C;
    dword_73D998 -= dt;
    if (dword_73D9A4 < 1.0f)
        dword_73D9A4 += dt;
    else if (dword_73D998 < 0.0f) {
        dword_73D998 = sub_153BD0() * 7.5f + 0.5f;
        dword_73D9A4 = 0.0f;
        flt_73D984 = sub_153BD0();
        flt_73D978 = (sub_153BD0() * 0.2f + 0.7f) * 6.2831855f;
        flt_73D9A8 = (sub_153BD0() * 0.05f + 0.1f) * 3.1415927f;
    }
}

#define PUT_FLOAT(v) { *g_vtxOut = (v); g_vtxOut++; }
#define PUT_INT(v)   { *(int *)g_vtxOut = (v); g_vtxOut++; }
#define PUT_CORNER(p, colour, u, v) { \
    PUT_FLOAT((p).x) PUT_FLOAT((p).y) PUT_FLOAT((p).z) \
    PUT_INT(colour) PUT_FLOAT(u) PUT_FLOAT(v) \
}

/* length 1, if it has one */
static __inline void normalise(Vec3 *v)
{
    float square = v->x * v->x + v->y * v->y + v->z * v->z;

    if (square > 0.0000001f) {
        float inv = divSqrt(1.0f, square);
        v->x = inv * v->x;
        v->y = inv * v->y;
        v->z = inv * v->z;
    }
}

static __inline void vecScale(Vec3 *v, float size)
{
    v->x *= size;
    v->y *= size;
    v->z *= size;
}

#define SINE(angle) dword_7A38A0[(int)((angle) * 325.94931f + 0.5f) & 0x7FF]

/* lightning: it flashes three times, less each time, in the clouds round the level, with a bolt down from there and a light over the whole picture */
void sub_118D90(void)
{
    StageSetA *sky = stageGetSetA();
    Vec3 dir, centre, side, up;
    Vec3 corners[4];
    Vec3 points[32];
    float strength, along, first, second, size;
    unsigned int colour;
    int i, blend, filter, old;

    if (dword_73D9A4 >= 1.0f)
        return;
    if (dword_73D9A4 < 0.025f)
        strength = dword_73D9A4 * 20.0f;
    else if (dword_73D9A4 < 0.05f)
        strength = (0.05f - dword_73D9A4) * 20.0f;
    else if (dword_73D9A4 < 0.075f)
        strength = (dword_73D9A4 - 0.05f) * 40.0f;
    else if (dword_73D9A4 < 0.1f)
        strength = (0.1f - dword_73D9A4) * 40.0f;
    else if (dword_73D9A4 < 0.15f)
        strength = (dword_73D9A4 - 0.1f) * 20.0f;
    else
        strength = (1.0f - dword_73D9A4) * 1.1764705f;
    colour = ((unsigned int)(strength * 127.0f) << 24) | 0x7F7F7F;
    dir.x = sineOf(flt_73D978);
    dir.y = sineOf(flt_73D9A8);
    dir.z = cosineOf(flt_73D978);
    normalise(&dir);
    size = sky->size + 1.0f;
    centre.x = size * dir.x + sky->pos.x;
    centre.y = size * dir.y + sky->pos.y;
    centre.z = size * dir.z + sky->pos.z;
    side.x = 0.0f - dir.z;
    side.y = 0.0f;
    side.z = dir.x;
    normalise(&side);
    up.x = side.y * dir.z - side.z * dir.y;
    up.y = side.z * dir.x - side.x * dir.z;
    up.z = side.x * dir.y - side.y * dir.x;
    vecScale(&side, sky->size * 0.5f);
    vecScale(&up, sky->size * 0.25f);
    corners[0].x = centre.x - side.x - up.x;
    corners[0].y = centre.y - side.y - up.y;
    corners[0].z = centre.z - side.z - up.z;
    corners[1].x = centre.x + side.x - up.x;
    corners[1].y = centre.y + side.y - up.y;
    corners[1].z = centre.z + side.z - up.z;
    corners[2].x = centre.x + side.x + up.x;
    corners[2].y = centre.y + side.y + up.y;
    corners[2].z = centre.z + side.z + up.z;
    corners[3].x = centre.x - side.x + up.x;
    corners[3].y = centre.y - side.y + up.y;
    corners[3].z = centre.z - side.z + up.z;
    blend = sub_19650(12);
    filter = sub_19D70(1);
    old = sub_23270(0);
    sub_1CD90(2, 146, 0, 10, texGetId(862));
    PUT_CORNER(corners[0], 0x7F7F7F, 0.0f, 0.0f)
    PUT_CORNER(centre, colour, 0.5f, 0.5f)
    PUT_CORNER(corners[3], 0x7F7F7F, 0.0f, 1.0f)
    PUT_CORNER(centre, colour, 0.5f, 0.5f)
    PUT_CORNER(corners[2], 0x7F7F7F, 1.0f, 1.0f)
    PUT_CORNER(centre, colour, 0.5f, 0.5f)
    PUT_CORNER(corners[1], 0x7F7F7F, 1.0f, 0.0f)
    PUT_CORNER(centre, colour, 0.5f, 0.5f)
    PUT_CORNER(corners[0], 0x7F7F7F, 0.0f, 0.0f)
    PUT_CORNER(centre, colour, 0.5f, 0.5f)
    sub_1D380();
    i = (int)(strength * 255.0f);
    colour = (((((i << 8) | (i & 0xFF)) << 8) | (i & 0xFF)) << 8) | (i & 0xFF);
    sub_19650(12);
    sub_19D70(2);
    sub_1ED60(3);
    along = 0.0f;
    for (i = 31; i >= 0; i--) {
        second = along * 0.25f + flt_73D984;
        first = second;
        second += 0.5f;
        while (first > 1.0f)
            first -= 1.0f;
        while (second > 1.0f)
            second -= 1.0f;
        first = sub_187D50(first) * SINE(dword_73D9A4 * 1.5707964f);
        second = sub_187D50(second) * SINE(dword_73D9A4 * 1.5707964f);
        second *= 37.5f;
        first *= 37.5f;
        points[i].x = first + centre.x;
        points[i].y = centre.y - along * 150.0f;
        points[i].z = second + centre.z;
        along += 0.03125f;
    }
    sub_56660(20.0f, points, 0, 32, texGetId(861), colour, 3);
    sub_19650(12);
    sub_19D70(8);
    sub_1ED60(1);
    sub_1ED50(-5);
    sub_1FB40((float)dword_7E71C8->x0, (float)dword_7E71C8->y0, (float)(dword_7E71C8->x1 + 1), (float)(dword_7E71C8->y1 + 1), 1.0f,
              dword_7E71C8->x0 * 16, dword_7E71C8->y0 * 16, (dword_7E71C8->x1 + 1) * 16, (dword_7E71C8->y1 + 1) * 16, colour, colour, colour, colour);
    sub_1A0D0(8, dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1, 0);
    sub_19650(blend);
    sub_19D70(filter);
    sub_23270(old);
}

void sub_1198C0(void)
{
    int alpha;
    float a;

    if (dword_7B0CC0 && dword_73D9A4 > 0.15f) {
        a = (1.0f - dword_73D9A4) * 2.0f;
        alpha = (int)(a * dword_7AC82C.snow[dword_7B0CC0->num] * 40.0f);
        if (alpha > 0)
            sub_F90D0(alpha);
    }
}

/* turn the rain and the snow on, with their pictures */
void sub_119920(void)
{
    g_rainOn = 1;
    texLoadGroup(0x80000);
}

void sub_119940(void)
{
    g_snowOn = 1;
    texLoadGroup(0x100000);
}

/* which kinds of weather the level has, by its maps, and loads their pictures and models */
void sub_119960(void)
{
    LevelSetup *level = sub_6A850(dword_79094C);
    int i;

    g_rainOn = 0;
    g_snowOn = 0;
    dword_73D974 = 0;
    g_weather5On = 0;
    if (level)
        for (i = 0; i < level->numWeather; i++)
            switch (level->weather[i * 10]) {
            case 1:
                g_rainOn = 1;
                break;
            case 2:
                g_rainOn = 1;
                break;
            case 3:
                g_snowOn = 1;
                break;
            case 5:
                g_weather5On = 1;
                break;
            }
    if (!(g_gameFlags & 0x100000) && byte_7DE455 == 10 && g_numPlayers > 1)
        g_rainOn = 0;
    dword_73D980 = 0;
    if (g_rainOn)
        texLoadGroup(0x80000);
    if (g_snowOn)
        texLoadGroup(0x100000);
    if (g_weather5On) {
        WeatherRec68 *record = unk_4E62E8;
        for (i = 0; i < 4; i++, record++)
            if (record->model != -1)
                sub_A5E40(record->model);
    }
}

void weatherShutdown(void)
{
    if (g_rainOn && !dword_6B7AA8)
        dword_73D9B8 = 0;
    if (g_snowOn && !dword_6B7AA8)
        dword_73D9B8 = 0;
}

void weatherSetDefs(int count, WeatherDef *defs)
{
    if (!count) {
        dword_7AC800 = 1;
        dword_7AC804 = unk_4E63F8;
    } else {
        dword_7AC800 = count;
        dword_7AC804 = defs;
    }
    dword_7AC814.x = 9.0f;
    dword_7AC814.y = 9.0f;
    dword_7AC814.z = 9.0f;
    dword_7AC820 = 0.0f;
    dword_7AC808 = 0;
    dword_7AC80C = 0;
    dword_7AC810 = 0.0f;
}

void sub_119B20(void)
{
    if (dword_7AC804[dword_7AC808].type == 2 && g_rainOn)
        sub_118D90();
}

/* is a point inside one of the boxes of these rooms? */
int sub_119B50(Vec3 *pos, int count, int *rooms, Player *player)
{
    int i;

    if (dword_79094C == 100 && player && ((g_pathNodes[player->unk155C[0]].flags & 0x20) || !sub_3381D0(player)))
        return 0;
    for (i = 0; i < count; i++) {
        if (rooms[i] > 0 && rooms[i] <= g_numRooms) {
            Vec3 **box = sub_87880(rooms[i]);
            while (*box) {
                if (pos->x >= (*box)[0].x && pos->x <= (*box)[1].x && pos->y >= (*box)[0].y && pos->y <= (*box)[1].y
                    && pos->z >= (*box)[0].z && pos->z <= (*box)[1].z)
                    return 1;
                box++;
            }
        }
    }
    return 0;
}

int weatherType(void)
{
    return dword_7AC804[dword_7AC808].type;
}

void sub_119C40(int a)
{
    dword_73D974 = a;
}

static void sub_119C50(int count, float x, float y, float z, float a, float b, float c, float d)
{
    int i;

    sub_117390(x, y, z);
    dword_73D9B4 = (Flake *)heapAlloc(count * sizeof(Flake), 2, 0, 0);
    for (i = count - 1; i >= 0; i--) {
        dword_73D9B4[i].pos.x = sub_153BD0() * x;
        dword_73D9B4[i].pos.y = sub_153BD0() * y;
        dword_73D9B4[i].pos.z = sub_153BD0() * z;
        dword_73D9B4[i].vel.x = sub_153BD0() * a;
        dword_73D9B4[i].vel.y = (-2.5f - sub_153BD0()) * b;
        dword_73D9B4[i].vel.z = sub_153BD0() * c;
        dword_73D9B4[i].wind = ((sub_153BD0() + 1.0f) * 0.5f) * d;
    }
}

void snowAlloc(void)
{
    dword_7AC828 = memAlloc((g_snowOn ? 32 : 50) * 240, 1);
    dword_7AC824 = memAlloc(0x900, 1);
    memset(dword_7AC824, 0, 0x900);
}

void sub_119D90(void)
{
    memset(dword_7AC824, 0, 0x900);
    sub_117A30();
    sub_119C50(512, 8.0f, 8.0f, 8.0f, 0.2f, 0.5f, 0.2f, 0.5f);
    { float a = (float)sqrt(1152.0), b = (float)sqrt(128.0); flt_73D99C = a + b; }

}

/* covers the screen with the drops close to the eyes, up to four in one quad */
static void sub_11A930(unsigned int colour, int count)
{
    unsigned int rgb = colour & 0xFFFFFF00;
    unsigned int alpha = colour & 0xFF;
    int texture = texGetId(808);
    float x0 = (float)dword_7E71C8->x0;
    float y0 = (float)dword_7E71C8->y0;
    float x1 = (float)dword_7E71C8->x1;
    float y1 = (float)dword_7E71C8->y1;
    float total;
    int used[4];
    int i, n;
    int group;                  /* of four drops, one quad each */
    ScreenQuad *quads;

    sub_19650(11);
    quads = sub_3D6E0(4);
    memset(used, 0, sizeof(used));
    group = 0;
    total = 0.0f;
    for (i = 0; i < count; i++) {
        ViewDrop *d = &dword_7AC824[dword_7B0CC0->num * 8 + i];
        ScreenQuad *q = &quads[group];
        float near2 = 1.0f - d->z;
        float size, x, y, scale, depth;
        float *w;
        float left, right, top, bottom;
        Vec3 pos;
        Vec4 out;
        depth = 0.98f - ((near2 * near2) * near2) * near2 * 0.35f;
        size = (d->z * 6.5f + 0.2f) * 0.15f;
        if (alpha && d->alpha > 1.1920929e-7f)
            used[group]++;
        dword_6652E0[i] = texture;
        pos.x = size;
        pos.y = size;
        pos.z = depth;
        matTransformPoint4(PTR(dword_7B0CC0, 0x204), &pos, &out);
        scale = out.x / out.w;
        w = (float *)q + 4 + i * 2;                         /* i counts on for the next group, but q moves as well: right for the first four only, as in the original */
        x = (d->x + size) * scale;
        left = 1.0f - x;
        right = x + 1.0f;
        y = (d->y + size) * scale;
        top = d->unk28 + 1.0f - y;
        bottom = y + d->unk28 + 1.0f;
        w[0] = left;
        w[1] = top;
        w += sizeof(ScreenVertex) / 4;
        w[0] = right;
        w[1] = top;
        w += sizeof(ScreenVertex) / 4;
        w[0] = right;
        w[1] = bottom;
        w += sizeof(ScreenVertex) / 4;
        w[0] = left;
        w[1] = bottom;
        total = d->alpha * (float)alpha + total;
        if ((i & 3) == 3) {
            ScreenVertex *v = q->v;
            unsigned int c = rgb | (unsigned int)((total + 1.0f) * 0.125f);
            c = SWAP_COLOUR(c, c);
            v->colour = c;
            v++;
            v->colour = c;
            v++;
            v->colour = c;
            v++;
            v->colour = c;
            v = q->v;
            v->pos.x = x0;
            v->pos.y = y0;
            v->pos.z = 0.001f;
            v++;
            v->pos.x = x1;
            v->pos.y = y0;
            v->pos.z = 0.001f;
            v++;
            v->pos.x = x1;
            v->pos.y = y1;
            v->pos.z = 0.001f;
            v++;
            v->pos.x = x0;
            v->pos.y = y1;
            v->pos.z = 0.001f;
            total = 0.0f;
            group++;
        }
    }
    dword_665408 = count;
    sub_2A2D0(54);
    n = sub_2A360();
    for (i = 0; i < n && i < 4; i++) {
        if (used[i]) {
            sub_2A310(i);
            sub_18EA0(6, 3597, 22, 4);
            sub_245C0(g_vtxOut, &quads[i * 4], sizeof(ScreenQuad));
            g_vtxOut += sizeof(ScreenQuad) / sizeof(float);
            sub_459D0();
        }
    }
    sub_2A320();
    sub_2A2D0(-1);
    sub_3D6B0(quads);
}

void sub_119E00(void)
{
    WeatherDef *def = &dword_7AC804[dword_7AC808];

    memset(dword_7AC824, 0, 0x900);
    sub_117A30();
    sub_119C50(216, 6.0f, 6.0f, 6.0f, 0.0f, 1.5f, 0.0f, 0.5f);
    dword_73D9A0 = sparksMax() / (sub_1CDAE0() < 1 ? 1 : sub_1CDAE0());
    word_4E62E0 = -1;
    word_4E62E4 = -1;
    dword_73D9B0 = 0.0f;
    {
        float a = (float)sqrt(1152.0), b = (float)sqrt(128.0);
        flt_7AC7E4 = a + b;
    }
    if (def->type == 2) {
        dword_73D998 = 1.0f;
        dword_73D9A4 = 1.0f;
    }
}

void rainAlloc(void)
{
    dword_7AC828 = memAlloc((g_snowOn ? 32 : 50) * 240, 1);
    dword_7AC824 = memAlloc(0x900, 1);
    memset(dword_7AC824, 0, 0x900);
    word_4E62E0 = -1;
    word_4E62E4 = -1;
    dword_73D9B0 = 0.0f;
}

/* the two values that belong to a view; the names are guesses */
static __inline float viewSnow(PlayerView *view) { return dword_7AC82C.snow[view->num]; }
static __inline float viewRain(PlayerView *view) { return dword_7AC82C.rain[view->num]; }

void sub_119F30(void)
{
    float a;
    int *p;

    if (dword_7AC82C.started[dword_7B0CC0->num] && !(g_gameFlags & 0x20000000))
        sub_118240(112, 64);
    sub_19D70(1);
    S32(overlayCurrent(), 0x48) = 1;
    {
        PlayerView *view = dword_7B0CC0;
        a = (viewSnow(view) * 30.0f) + (viewRain(view) * 40.0f) - ((view->unk3B4 * viewRain(view)) * 15.0f)
            - ((viewSnow(view) * view->unk3B4) * 25.0f);
    }
    if (g_gameFlags & 0x20000000)
        a *= 0.3f;
    p = &S32(overlayCurrent(), 0x10);
    *p = (int)(*p + a);
}

/* a new drop close to the eyes */
static void sub_11A020(ViewDrop *d, int i)
{
    d->age = 0.0f;
    d->x = sub_153BD0();
    d->y = sub_153BD0();
    d->z = sub_153BD0() * 0.05f + i / 8;
    if (dword_7AC804[dword_7AC808].type == 3)
        d->wind = (sub_153BD0() + 1.0f) * 0.02f;
    else
        d->wind = (sub_153BD0() + 1.0f) * 0.015f;
    d->alpha = 1.0f;
    d->speed = sub_153BD0() * 0.04f + 0.03f;
    d->unk1C = (sub_153BD0() - 0.5f) * 0.01f;
    d->unk20 = (sub_153BD0() - 0.5f) * 0.01f;
    d->unk24 = (sub_153BD0() - 0.5f) * 0.01f;
    d->unk28 = 0.0f;
}

static __inline float vecDot(Vec3 *a, Vec3 *b)
{
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

/* moves a drop close to the eyes and works out how well it can be seen */
static void sub_117D60(Vec3 *wind, ViewDrop *d, int player)
{
    PlayerView *view = &g_views[player];

    matRotateVec(view->mtx208, wind);
    d->x -= ((60.0f / (float)dword_4E8CEC) * wind->x) * dword_4E794C;
    d->y -= ((60.0f / (float)dword_4E8CEC) * wind->y) * dword_4E794C;
    d->z -= (((60.0f / (float)dword_4E8CEC) * wind->z) * dword_4E794C) * 0.5f;
    d->alpha = 1.0f;
    if (d->unk28 < 0.0f)
        d->unk28 += 1.0f;
    if (d->unk28 > 1.0f)
        d->unk28 -= 1.0f;
    if (view->flags & 0x400) {
        Vec3 side;
        Mtx turn;
        float same, off;

        side.x = view->unk334.x;
        side.y = view->unk334.y;
        side.z = view->unk334.z;
        sub_153440(&turn, 1.5707964f);
        matRotateVec(&turn, &side);
        same = (view->unk334.x * view->unk340.x) + (view->unk334.y * view->unk340.y) + (view->unk334.z * view->unk340.z);
        same = MAX(-1.0f, MIN(1.0f, same));
        off = 1.0f - ((same * same) * same) * same;
        d->alpha = 1.0f - off * 14.323945f;
        if (d->alpha < 0.0f)
            d->alpha = 0.0f;
        if (view->unk340.x * side.x + view->unk340.y * side.y + view->unk340.z * side.z < 0.0f)
            off = 0.0f - off;
        d->x += off;
    }
    d->alpha = d->alpha * dword_7AC82C.snow[player] * dword_7AC82C.snow[player];
    if (d->x < 0.0f)
        d->x += 1.0f;
    if (d->x >= 1.0f)
        d->x -= 1.0f;
    if (d->y < 0.0f)
        d->y += 1.0f;
    if (d->y >= 1.0f)
        d->y -= 1.0f;
    if (d->z < 0.0f)
        d->z += 1.0f;
    if (d->z >= 1.0f)
        d->z -= 1.0f;
    if (d->z < 0.25f)
        d->alpha = d->alpha * d->z * 4.0f;
    if (d->z > 0.75f)
        d->alpha = (1.0f - d->z) * d->alpha * 4.0f;
    if (d->age < 0.05f)
        d->alpha = d->alpha * d->age * 20.0f;
    if (d->age > 0.95f)
        d->alpha = (1.0f - d->age) * d->alpha * 20.0f;
}

/* drops close to the eyes and on the screen, for every player */
void sub_11A100(void)
{
    float dt = (1.0f / (float)dword_4E8CEC) * dword_4E794C;
    int n = dword_7AC804[dword_7AC808].type == 3 ? 32 : 50;
    int player, i;

    for (player = 0; player < g_numViews; player++) {
        PlayerView *view = &g_views[player];
        if ((view->flags & 0x80000000) && (view->flags & 0x400)) {
            Vec3 wind;
            if (sub_119B50(&view->unk27C, 1, &view->room, dword_7B0C7C)) {
                dword_7AC82C.snow[player] = 1.0f;
                dword_7AC82C.rain[player] = 1.0f;
            } else {
                int near2 = 0;
                int i;
                for (i = 0; i < view->numRooms; i++)
                    if (dword_73D9B8[view->rooms[i] - 1].numBoxes > 0)
                        near2 = 1;
                dword_7AC82C.snow[player] -= dt * 0.5f;
                if (dword_7AC82C.snow[player] < 0.0f)
                    dword_7AC82C.snow[player] = 0.0f;
                if (near2) {
                    dword_7AC82C.rain[player] += dt * 0.5f;
                    if (dword_7AC82C.rain[player] > 1.0f)
                        dword_7AC82C.rain[player] = 1.0f;
                } else {
                    dword_7AC82C.rain[player] -= dt * 0.5f;
                    if (dword_7AC82C.rain[player] < 0.0f)
                        dword_7AC82C.rain[player] = 0.0f;
                }
            }
            wind.x = dword_73D988.x;
            wind.y = dword_73D988.y;
            wind.z = dword_73D988.z;
            matRotateVec(PTR(view, 0x20C), &wind);
            if (!dword_7AC82C.started[player]) {
                for (i = 0; i < 4; i++) {
                    ViewDrop *d = &dword_7AC824[player * 8 + i];
                    sub_11A020(d, i);
                    d->age = sub_153BD0();
                }
                for (i = 0; i < n; i++) {
                    ScreenDrop *d = &dword_7AC828[player * n + i];
                    sub_118100(view, d, wind.z);
                    d->age = sub_153BD0();
                }
                dword_7AC82C.started[player] = 1;
            }
            for (i = 0; i < 4; i++) {
                ViewDrop *d = &dword_7AC824[player * 8 + i];
                d->age = (dt * d->wind) + d->age;
                if (d->age > 1.0f) {
                    sub_11A020(d, i);
                    d->alpha = d->alpha * dword_7AC82C.snow[player] * dword_7AC82C.snow[player];
                } else if (dword_4E7944 > 0) {
                    float dx = 0.0f, dy = 0.0f, dz = 0.0f;
                    Vec3 v;
                    if (view->flags & 0x400) {
                        dx = view->unk27C.x - view->unk288.x;
                        dy = view->unk27C.y - view->unk288.y;
                        dz = view->unk27C.z - view->unk288.z;
                    }
                    v.x = dword_73D988.x * d->wind + d->unk1C - dx * 0.2f;
                    v.y = dword_73D988.y * d->wind + d->unk20 - dy * 0.2f;
                    v.z = dword_73D988.z * d->wind + d->unk24 - dz * 0.2f;
                    d->unk28 -= ((1.0f / (float)dword_4E8CEC) * dword_4E794C) * 0.5f;
                    sub_117D60(&v, d, player);
                }
            }
            for (i = 0; i < n; i++) {
                ScreenDrop *d = &dword_7AC828[player * n + i];
                d->age += d->unk0C * dt;
                if (d->age >= 1.0f)
                    sub_118100(view, d, wind.z);
                else if (dword_4E7944 > 0 && d->active == 1
                    && (dword_7AC804[dword_7AC808].type == 1 || dword_7AC804[dword_7AC808].type == 2)) {
                    d->unk20 -= dt;
                    if (d->unk20 < 0.0f) {
                        float speed = (d->unk20 + 1.0f) * d->unk0C;
                        d->x += speed * wind.x * dt * 0.5f;
                        d->y += speed * dt;
                        if (d->unk20 < -1.0f)
                            d->unk20 = sub_153BD0() * 0.5f;
                    }
                }
            }
        }
    }
}

/* the weather that belongs to this room, or 0 */
static __forceinline WeatherRec68 *weatherOfRoom(int room)
{
    int i, k;

    for (i = 0; i < sizeof(unk_4E62E8) / sizeof(unk_4E62E8[0]); i++) {
        WeatherRec68 *w = &unk_4E62E8[i];

        for (k = 0; k < 4; k++)
            if (w->rooms[k] && room == w->rooms[k])
                return w;
    }
    return 0;
}

/* the weather that belongs to a room; a copy of its own, called only by sub_118C90 */
static WeatherRec68 *sub_1180C0(int room)
{
    return weatherOfRoom(room);
}

/* the wind in a room */
void sub_118C90(int room, Vec3 *wind)
{
    WeatherRec68 *w = sub_1180C0(room);

    wind->x = 0.0f;
    wind->y = 0.0f;
    wind->z = 0.0f;
    if (w) {
        wind->x = w->unk24.x;
        wind->y = w->unk24.y;
        wind->z = w->unk24.z;
    }
}

/* one of the outlines of a room, by their share of the area (guess) */
static Wall *sub_118620(Wall **walls, int count)
{
    float sum = 0.0f;
    float pick = sub_153BD0();
    int i;

    for (i = count - 1; i >= 0; i--) {
        sum += walls[i]->unk10;
        if (sum >= pick)
            return walls[i];
    }
    return walls[0];
}

/* one of the rooms of a weather, by their weight */
static int sub_118670(WeatherRec68 *w)
{
    int i = 0;
    float sum = 0.0f;
    float pick = sub_153BD0();
    float scale = 1.0f / w->total;

    while (w->rooms[i] && i < 4) {
        int room = w->rooms[i];

        sum += F32(&g_rooms[room], 0xAC) * scale;
        if (sum > pick)
            return room;
        i++;
    }
    return w->rooms[0];
}

/* a place on the ground of the rooms of a weather */
static int sub_1186F0(WeatherRec68 *w, Vec3 *pos)
{
    int room = sub_118670(w);
    Wall **walls = (Wall **)sub_87840(room, 1);
    Wall *wall;

    if (walls && sub_87800(room, 1) > 0) {
        wall = sub_118620(walls, sub_87800(room, 1));
        if (wall->unk10 > 0.0f && wall->numPoints >= 3) {
            if (wall->numPoints == 4) {
                float a = sub_153BD0();
                float b = sub_153BD0();

                pos->x = (wall->points[3].pos.x - wall->points[0].pos.x) * b + (wall->points[1].pos.x - wall->points[0].pos.x) * a + wall->points[0].pos.x;
                pos->y = (wall->points[3].pos.y - wall->points[0].pos.y) * b + (wall->points[1].pos.y - wall->points[0].pos.y) * a + wall->points[0].pos.y;
                pos->z = (wall->points[3].pos.z - wall->points[0].pos.z) * b + (wall->points[1].pos.z - wall->points[0].pos.z) * a + wall->points[0].pos.z;
                return 1;
            } else {
                float total = 0.00001f;
                float weight[20];
                int count = wall->numPoints < 20 ? wall->numPoints : 20;
                int i;

                for (i = count - 1; i >= 0; i--) {
                    weight[i] = sub_153BD0();
                    total += weight[i];
                }
                total = 1.0f / total;
                pos->x = 0.0f;
                pos->y = 0.0f;
                pos->z = 0.0f;
                for (i = count - 1; i >= 0; i--) {
                    float share = weight[i] * total;

                    pos->x += wall->points[i].pos.x * share;
                    pos->y += wall->points[i].pos.y * share;
                    pos->z += wall->points[i].pos.z * share;
                }
                return 1;
            }
        }
    }
    return 0;
}

/* the strength of a wind: slow waves, in two levels gusts as well */
static void sub_118AF0(WeatherRec68 *w)
{
    w->unk30 = (cosineOf(dword_7AC820 * 2.0106194f) * 0.3f + sineOf(dword_7AC820 * 1.2566371f) * 0.4f)
        + sineOf(dword_7AC820 * 3.1415927f) * 0.2f + 0.5f;
    if (w->unk30 < 0.0f)
        w->unk30 = 0.0f;
    if (w->unk30 > 1.0f)
        w->unk30 = 1.0f;
    if ((dword_79094C == 2 || dword_79094C == 26) && sub_217020() > 0.0f) {
        w->unk30 = sineOf(sub_217020() * 3.1415927f) * 2.0f + w->unk30;
        w->unk24.x = w->unk30 * 0.93f;
        w->unk24.y = w->unk30 * 0.06f;
        w->unk24.z = w->unk30 * 0.37f;
    } else {
        w->unk24.x = w->base.x * w->unk30;
        w->unk24.y = w->base.y * w->unk30;
        w->unk24.z = w->base.z * w->unk30;
    }
}

/* drops close to the eyes for every player, when the weather belongs to rooms */
void sub_11A600(void)
{
    float dt = (1.0f / (float)dword_4E8CEC) * dword_4E794C;
    int player, i;

    for (player = 0; player < g_numViews; player++) {
        PlayerView *view = &g_views[player];
        WeatherRec68 *weather = weatherOfRoom(view->room);

        if ((view->flags & 0x80000000) && (view->flags & 0x400)) {
            if (sub_119B50(&view->unk27C, 1, &view->room, dword_7B0C7C)) {
                dword_7AC82C.snow[player] = 1.0f;
            } else {
                dword_7AC82C.snow[player] -= dt * 0.5f;
                if (dword_7AC82C.snow[player] < 0.0f)
                    dword_7AC82C.snow[player] = 0.0f;
            }
            if (!dword_7AC82C.started[player]) {
                for (i = 0; i < 8; i++) {
                    ViewDrop *d = &dword_7AC824[player * 8 + i];
                    sub_11A020(d, i);
                    d->age = sub_153BD0();
                }
                dword_7AC82C.started[player] = 1;
            }
            for (i = 0; i < 8; i++) {
                ViewDrop *d = &dword_7AC824[player * 8 + i];
                float seen;
                d->age = (dt * d->wind) + d->age;
                if (d->age > 1.0f) {
                    sub_11A020(d, i);
                    seen = dword_7AC82C.snow[player];
                    d->alpha = d->alpha * seen * seen;
                } else if (dword_4E7944 > 0) {
                    float dx, dy, dz;
                    Vec3 v;
                    v.x = 0.0f;
                    v.y = 0.0f;
                    v.z = 0.0f;
                    dx = 0.0f;
                    dy = 0.0f;
                    dz = 0.0f;
                    if (view->flags & 0x400) {
                        dx = view->unk27C.x - view->unk288.x;
                        dy = view->unk27C.y - view->unk288.y;
                        dz = view->unk27C.z - view->unk288.z;
                    }
                    if (weather) {
                        v.x = weather->unk24.x * d->wind + d->unk1C - dx * 0.1f;
                        v.y = weather->unk24.y * d->wind + d->unk20 - dy * 0.1f;
                        v.z = weather->unk24.z * d->wind + d->unk24 - dz * 0.1f;
                    }
                    d->unk28 += ((1.0f / (float)dword_4E8CEC) * dword_4E794C) * 0.25f;
                    sub_117D60(&v, d, player);
                    d->alpha *= MAX(0.65f, weather ? weather->unk30 : 0.0f);
                }
            }
        }
    }
}

/* the weather of the rooms in view: its strength, new pieces that are blown about, its model; moves the pieces */
void sub_11ACF0(void)
{
    int player, i, k;

    for (player = 0; player < g_numViews; player++) {
        PlayerView *view = &g_views[player];

        if (view->flags & 0x80000000) {
            for (k = 0; k < view->numRooms; k++) {
                WeatherRec68 *w = weatherOfRoom(view->rooms[k]);

                if (w && w->unk3C < dword_7497A8) {
                    w->unk3C = dword_7497A8;
                    sub_118AF0(w);
                    if (w->unk30 > 0.65f) {
                        for (i = 0; i < w->count * dword_4E7944; i++) {
                            Vec3 pos;

                            if (sub_1186F0(w, &pos)) {
                                WeatherRec36 *p = &dword_7AC874[dword_7AC878];
                                float speedX, speedZ;

                                p->pos.x = pos.x;
                                p->pos.z = pos.z;
                                p->pos.y = pos.y + 0.3f;
                                speedX = (((sub_153BD0() + 1.0f) * 0.5f) * w->unk24.x) * 6.0f;
                                p->vel.x = (sub_153BD0() - 0.5f) * 0.25f + speedX;
                                p->vel.y = sub_153BD0() * 1.2f;
                                speedZ = (((sub_153BD0() + 1.0f) * 0.5f) * w->unk24.z) * 6.0f;
                                p->vel.z = (sub_153BD0() - 0.5f) * 0.25f + speedZ;
                                p->unk20 = 0.0f;
                                p->angle = (sub_153BD0() - 0.5f) * 6.2831855f;
                                p->turn = (sub_153BD0() - 0.5f) * 1.5707964f;
                                dword_7AC878 = (dword_7AC878 + 1) % 60;
                            }
                        }
                    }
                    if (w->prop) {
                        void *m = sub_151640();
                        float strength = w->unk30;

                        w->unk38 = (1.0f / dword_4E8CEC) * w->unk30 * dword_4E794C * 2.0f + w->unk38;
                        if (w->unk38 >= 1.0f)
                            w->unk38 -= 1.0f;
                        sub_153550(m, w->unk38, 0.0f, 0.0f);
                        objSetPartAnim(w->prop->obj, 0, m);
                        sub_94290(w->prop->obj, 53);
                        objSetTint(w->prop->obj, -1, -1, -1, (int)(strength * 127.0f));
                        sub_942B0(w->prop->obj, 32);
                    }
                }
            }
        }
    }
    sub_11A600();
    for (i = 0; i < 60; i++) {
        WeatherRec36 *p = &dword_7AC874[i];

        if (p->unk20 >= 0.0f) {
            p->unk20 += (1.0f / dword_4E8CEC) * dword_4E794C;
            p->angle += sub_153BD0() * (1.0f / dword_4E8CEC) * dword_4E794C * 3.1415927f;
            p->pos.x += ((1.0f / dword_4E8CEC) * dword_4E794C) * p->vel.x;
            p->pos.y += ((1.0f / dword_4E8CEC) * dword_4E794C) * p->vel.y;
            p->pos.z += ((1.0f / dword_4E8CEC) * dword_4E794C) * p->vel.z;
            if (p->unk20 > 3.0f)
                p->unk20 = -1.0f;
        }
    }
}

/* the drops on the screen, then the 60 that turn and grow for three seconds in front of it (guess) */
void sub_11B110(void)
{
    int i;

    if (!dword_7AC82C.started[dword_7B0CC0->num])
        return;
    sub_19D70(1);
    sub_11A930(0x7F5A1E05, 8);
    sub_1D3E0(-1, texGetId(771), ((float)dword_4E8CF4 / (float)dword_4C045C) / ((float)dword_4E8CF0 / (float)dword_4C0458), 1.0f, 0.0f, 0.0f, 0, 1);
    for (i = 0; i < 60; i++) {
        WeatherRec36 *rec = &dword_7AC874[i];
        if (rec->unk20 >= 0.0f) {
            float        part = rec->unk20 * 0.33333334f;
            float        left = 1.0f - part;
            float        level = (dword_7A38A0[(int)(((1.0f - left * left) * 6.2831855f - 1.5707964f) * 325.94931f + 0.5f) & 0x7FF] + 1.0f) * 0.5f;
            unsigned int colour = colourScaleAlpha(0x7F643C10, level);
            float        angle;
            colour = ((colour >> 16 | (colour & 0xFF0000)) >> 8) | (((colour & 0xFF00) | colour << 16) << 8);
            angle = (float)fmod(rec->angle + rec->angle * part, 6.2831855f);
            if (angle < -3.1415927f)
                angle = angle + 6.2831855f;
            else if (angle >= 3.1415927f)
                angle = angle - 6.2831855f;
            sub_1D5F0(rec->pos.x, rec->pos.y, rec->pos.z, colour, part + 1.5f, angle, 0.0f);
        }
    }
    sub_1D380();
}

void sub_11B310(void)
{
    int i;

    dword_7AC800 = 1;
    dword_7AC804 = unk_4E63F8;
    dword_7AC814.x = 9.0f;
    dword_7AC814.y = 9.0f;
    dword_7AC814.z = 9.0f;
    dword_7AC820 = 0.0f;
    dword_7AC808 = 0;
    dword_7AC80C = 0;
    dword_7AC810 = 0.0f;
    dword_73D988.x = 0.0f;
    dword_73D988.y = 0.0f;
    dword_73D988.z = 0.0f;
    for (i = 0; i < 6; i++) {
        dword_7AC82C.started[i] = 0;
        dword_7AC82C.snow[i] = 0.0f;
        dword_7AC82C.rain[i] = 0.0f;
    }
    if (g_rainOn)
        sub_119E00();
    if (g_snowOn)
        sub_119D90();
    if (g_weather5On)
        sub_1189C0();
}

void weatherInit(void)
{
    memset(&dword_7AC800, 0, 0x74);
    if (g_rainOn)
        rainAlloc();
    if (g_snowOn)
        snowAlloc();
    if (g_weather5On) {
        dword_7AC874 = memAlloc(2160, 1);
        dword_7AC824 = memAlloc(0x900, 1);
        memset(dword_7AC824, 0, 0x900);
    }
    sub_11B310();
}

extern float flt_73D9BC;

static __forceinline float along(float x, float y, float z, float dx, float dy, float dz)
{
    return (dx * x) + (dy * y) + (dz * z);
}

static __inline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}


/* what the weather does over the view of a player: rain and drops, and the wind of the last kind shakes him and pushes him about */
void sub_11B4A0(void)
{
    WeatherDef *def = &dword_7AC804[dword_7AC808];
    int old = sub_19650(11);

    if (g_rainOn && (def->type == 1 || def->type == 2)) {
        sub_119F30();
        if (def->type == 2)
            sub_1198C0();
    }
    if (g_snowOn && def->type == 3 && dword_7AC82C.started[dword_7B0CC0->num])
        sub_118480(26);
    if (dword_73D974 && !(dword_7B0C7C->view->flags & 0x80)) {
        float facing = along(dword_7B0CC0->unk334.x, dword_7B0CC0->unk334.y, dword_7B0CC0->unk334.z, -1.0f, 0.0f, 0.0f);
        float shake = MAX(facing, 0.0f) * 0.25f + 0.1f;

        playerSetShake(dword_7B0C7C, 0.1f, shake * 0.5f, shake * 0.1f);
        if (dword_7B0C7C->state == 2 && dword_4E7944) {
            Vec3 wind, to;
            Mtx turn;
            float push;

            wind.x = 0.5f;
            wind.y = 0.0f;
            wind.z = 0.0f;
            flt_73D9BC += (sub_153BD0() * (1.0f / dword_4E8CEC) * dword_4E7944) * 0.5f;
            sub_153440(&turn, (flt_73D9BC - (int)flt_73D9BC - 0.5f) * 1.5707964f);
            matRotateVec(&turn, &wind);
            {
 Vec3 moved;
 moved.x = dword_7B0C7C->unk0A8 - dword_7B0C7C->unk14C.x;
 moved.y = dword_7B0C7C->unk0AC - dword_7B0C7C->unk14C.y;
 moved.z = dword_7B0C7C->unk0B0 - dword_7B0C7C->unk14C.z;
 push = vecDot(&moved, &wind) * 0.4f;
}
            to.x = absf(push) * wind.x + dword_7B0C7C->unk0A8;
            to.y = absf(push) * wind.y + dword_7B0C7C->unk0AC;
            to.z = absf(push) * wind.z + dword_7B0C7C->unk0B0;
            sub_C5B50(dword_7B0C7C->num, (Vec3 *)&dword_7B0C7C->unk0A8, &to, dword_7B0C7C->wantedEyeHeight + dword_7B0C7C->eyeDist, dword_7B0C7C->unk0A0, 0, 0, -3);
            if (absf(to.y - dword_7B0C7C->unk0AC) < 0.1f) {
                dword_7B0C7C->unk14C.x = dword_7B0C7C->unk0A8;
                dword_7B0C7C->unk14C.y = dword_7B0C7C->unk0AC;
                dword_7B0C7C->unk14C.z = dword_7B0C7C->unk0B0;
                dword_7B0C7C->unk158.x = dword_7B0C7C->unk0B4.x;
                dword_7B0C7C->unk158.y = dword_7B0C7C->unk0B4.y;
                dword_7B0C7C->unk158.z = dword_7B0C7C->unk0B4.z;
                dword_7B0C7C->unk0A8 = to.x;
                dword_7B0C7C->unk0AC = to.y;
                dword_7B0C7C->unk0B0 = to.z;
                sub_D4EA0(dword_7B0C7C, dword_7B0C7C->unk0A8, dword_7B0C7C->unk0AC + dword_7B0C7C->eyeOffset + dword_7B0C7C->eyeHeight,
                          dword_7B0C7C->unk0B0);
            }
        }
    }
    sub_19650(old);
}

/* draw the snow */
void sub_11B8A0(void)
{
    int a = sub_1E5B0(1);
    int b = sub_19D70(2);
    int c = sub_1ED60(1);
    int d = sub_1E630(1);
    int e = sub_1E650(1);
    int texture = texGetId(855);
    int state[7];

    sub_117AF0(state, texture);
    sub_1ED50(texture);
    sub_116EC0(state, 8.0f, 8.0f, 8.0f, flt_73D99C, 8.0f, SWAP_COLOUR(0x7F7F7F1Eu, 0x7F7F7F1Eu));
    sub_1E650(e);
    sub_1E630(d);
    sub_1E5B0(a);
    sub_19D70(b);
    sub_1ED60(c);
    sub_19D70(1);
    sub_11A930(0x60707F05, 4);
}

/* move the snow */
static void sub_11B970(void)
{
    float a = (cosineOf(dword_7AC820 * 1.0053097f) * 0.3f + sineOf(dword_7AC820 * 0.62831855f) * 0.4f)
        + sineOf(dword_7AC820 * 1.5707964f) * 0.2f + 0.6f;

    a = a < 0.2f ? 0.2f : a > 1.0f ? 1.0f : a;
    dword_73D988.x = a * -0.61f;
    dword_73D988.y = a * 0.0f;
    dword_73D988.z = a * -0.78f;
    sub_116D10(512, 8.0f, 8.0f, 8.0f);
    sub_11A100();
}

/* draw the rain */
void sub_11BAA0(void)
{
    unsigned int alpha = (unsigned int)((1.0f - dword_7B0CC0->unk3B4 * 0.25f) * 5.0f);
    int a = sub_19D70(2);
    int b = sub_1E5B0(1);
    int c = sub_1E630(1);
    int texture = texGetId(863);
    int state[7];

    sub_117C20(state, texture);
    sub_1ED50(texture);
    sub_116EC0(state, 6.0f, 6.0f, 6.0f, flt_7AC7E4, 8.0f, SWAP_COLOUR(alpha | 0x7F7F7F00, alpha | 0x7F7F7F00));
    sub_1E630(c);
    sub_1E5B0(b);
    if (dword_7AC82C.started[dword_7B0CC0->num])
        sub_11A930((unsigned int)((1.0f - dword_7B0CC0->unk3B4) * 3.0f) | 0x60707F00, 4);
    sub_19D70(a);
}

/* called every tick */
void sub_11BBC0(void)
{
    WeatherDef *def = &dword_7AC804[dword_7AC808];

    sub_1166D0();
    if (g_rainOn && (def->type == 1 || def->type == 2)) {
        sub_117870(0.4f, 1.2f, 0.3f);
        sub_116D10(216, 6.0f, 6.0f, 6.0f);
        sub_11A100();
        if (def->type == 2)
            sub_118CD0();
    }
    if (g_snowOn && def->type == 3)
        sub_11B970();
    if (g_weather5On && def->type == 5)
        sub_11ACF0();
}

void weatherDraw(void)
{
    WeatherDef *def = &dword_7AC804[dword_7AC808];
    int old = sub_19650(11);
    if (g_rainOn && (def->type == 1 || def->type == 2))
        sub_11BAA0();
    if (g_snowOn && def->type == 3)
        sub_11B8A0();
    if (g_weather5On && def->type == 5)
        sub_11B110();
    sub_19650(old);
}
