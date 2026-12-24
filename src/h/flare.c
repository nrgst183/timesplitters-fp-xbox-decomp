/* the three arms of light that turn between two places on the screen of a player, one at a time; 0x347FE0 - 0x349560 */
#include <math.h>
#include <string.h>
#include "actors.h"
#include "animcalls.h"
#include "cpu.h"
#include "draw.h"
#include "game.h"
#include "maths.h"
#include "screen.h"
#include "system.h"
#include "texture.h"
#include "uicalls.h"
#include "drawstate.h"
#include "worldcalls.h"

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

typedef struct Flare {          /* 60 bytes */
    struct Flare **handle;      /* 0x00 cleared when it ends */
    int   player;               /* 0x04 Player.controller */
    int   on;                   /* 0x08 */
    Vec3  pos, dir;             /* 0x0C two places in the world, sub_347FE0 */
    float x0, y0, x1, y1;       /* 0x24 where they are on the screen */
    float age;                  /* 0x34 seconds */
    float idle;                 /* 0x38 seconds since it was last set */
} Flare;
ASSERT_SIZE(Flare, 60);

extern Flare unk_7789A0[1];
static int dword_767680;        /* how many */

/* how the arms look */
extern float dword_5353C0;      /* length */
extern float dword_5353C4;      /* width, as a part of the screen */
extern float dword_5353C8;      /* waves along an arm */
extern float dword_5353CC;      /* how far the picture is pushed outwards */
extern float dword_5353D0;      /* brightness */

#define SINE(x)   dword_7A38A0[(int)((x) * 325.94931f + 0.5f) & 0x7FF]
#define COSINE(x) dword_7A38A0[((int)((x) * 325.94931f + 0.5f) + 0x200) & 0x7FF]
#define PULSE(x)  ((SINE(x) + 1.0f) * 0.5f)      /* 0 to 1 and back */

typedef struct FlarePoint { float x, y; } FlarePoint;
typedef struct FlareVertex { float x, y, u, v; } FlareVertex;

static __inline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

static __inline float wrapAngle(float a)
{
    while (a <= -3.1415927f)
        a += 6.2831855f;
    while (a > 3.1415927f)
        a -= 6.2831855f;
    return a;
}

static __inline void pushVertex(float x, float y, float z, unsigned int colour, float u, float v)
{
    *g_vtxOut = x;
    g_vtxOut++;
    *g_vtxOut = y;
    g_vtxOut++;
    *g_vtxOut = z;
    g_vtxOut++;
    *(unsigned int *)g_vtxOut = colour;
    g_vtxOut++;
    *g_vtxOut = u;
    g_vtxOut++;
    *g_vtxOut = v;
    g_vtxOut++;
}

static __inline void putVertex(FlareVertex *a, unsigned int colour)
{
    pushVertex(a->x, a->y, 0.0f, colour, a->u, a->v);
}

/* the picture behind the arms is pushed outwards and lit up.
   NONMATCHING: 6 instructions: `width`, `t` and `u` are loaded again one or two places too early behind calls. Differential test, seeds 1, 77, 5303: INCOMPLETE, 0% of the code reached.
   98% of the code run with stubs for the calls: calls, arguments and stores equal bit for bit */
static void sub_347FE0(Flare *flare)
{
    int blend = sub_19650(0);
    int filter = sub_19D70(1);
    int target = sub_1ED60(1);
    int left = dword_7E71C8->x0, right = dword_7E71C8->x1 + 1;
    int top = dword_7E71C8->y0, bottom = dword_7E71C8->y1 + 1;
    float scaleX = dword_4E8CF0 * 0.001953125f;
    float scaleY = dword_4C0464 * ((float)dword_4C0458 / dword_4C045C * 0.75f);
    float length = byte_7DE455 == 10 && g_numPlayers > 1 ? dword_5353C0 * 0.65f : dword_5353C0;
    float width = dword_4E8CF0 * (byte_7DE455 == 10 && g_numPlayers > 1 ? dword_5353C4 * 0.65f : dword_5353C4);
    float time = (1.0f / dword_4E8CEC) * dword_7DE318;
    float shown = MAX(0.0f, MIN(1.0f, flare->age * 2.0f));
    float gone = MAX(0.0f, MIN(1.0f, flare->idle * 2.0f));
    float amount = (1.0f - gone) * shown;
    float push = dword_5353CC * amount;
    float turn = time * -3.1415927f;
    float dx, dy, inv, angle, x0, y0, x1, y1, at;
    int ix0, ix1, iy0, iy1, arm;

    if (flare->on) {
        int ax, ay, bx, by;

        worldToScreenXY(&flare->pos, &ax, &ay);
        worldToScreenXY(&flare->dir, &bx, &by);
        flare->x0 = (float)ax;
        flare->y0 = (float)ay;
        flare->x1 = (float)bx;
        flare->y1 = (float)by;
    }
    dx = flare->x1 - flare->x0;
    dy = flare->y1 - flare->y0;
    inv = divSqrt(1.0f, dx * dx + dy * dy);
    angle = wrapAngle(turn - (float)atan2(inv * dx, inv * dy));
    if (absf(angle) < 1.0471976f)
        turn += 2.0943952f;
    else if (angle < 0.0f)
        turn -= 2.0943952f;

    x0 = MIN(flare->x0, flare->x1) - (width + length) * scaleX;
    x1 = MAX(flare->x0, flare->x1) + (width + length) * scaleX;
    y0 = MIN(flare->y0, flare->y1) - (width + length) * scaleY;
    y1 = MAX(flare->y0, flare->y1) + (width + length) * scaleY;
    x0 = MAX((float)left, MIN((float)right, x0));
    x1 = MAX((float)left, MIN((float)right, x1));
    y0 = MAX((float)top, MIN((float)bottom, y0));
    y1 = MAX((float)top, MIN((float)bottom, y1));
    ix0 = (int)x0;
    ix1 = (int)x1;
    iy0 = (int)y0;
    iy1 = (int)y1;

    sub_1EDE0(-2, 0);
    sub_1ED60(2);
    sub_1F790(-6, 0, 0, 0, 0);
    sub_1F090(ix0 - 1, iy0 - 1, ix1 - 1, iy1 - 1, ix0 << 4, iy0 << 4, ix1 << 4, iy1 << 4, 0x80808080);
    sub_1EDE0(-6, -1);
    sub_19D70(14);
    sub_1A0D0(8, ix0, iy0, ix1, iy1, 0);
    sub_1F790(-2, 0, 0, 0, 0);
    dword_665408 = 1;
    sub_2A2D0(37);
    sub_2A310(0);

    at = 0.0f;
    for (arm = 0; arm < 3; arm++) {
        FlareVertex vertex[16][8];
        unsigned int colour[16][8];
        FlarePoint point[16];
        float heading[16];
        float way = at * 6.2831855f + turn;
        float s = SINE(way), c = COSINE(way);
        float t = 1.0f;
        int i, j;

        /* the middle line of the arm, from one place to the other */
        for (i = 15; i >= 0; i--) {
            float edge = 1.0f - (float)sqrt(MAX(0.0f, COSINE(t * 1.5707964f)));
            float full = (float)sqrt(MAX(0.0f, SINE(t * 3.1415927f)));
            float bend = (full - edge) * MAX(0.0f, amount - 0.5f) * 2.0f + edge;

            point[i].x = bend * s * length * scaleX + t * dx + flare->x0;
            point[i].y = bend * c * length * scaleY + t * dy + flare->y0;
            t -= 0.06666667f;
        }
        for (i = 14; i >= 0; i--) {
            FlarePoint *a = &point[i], *b = &point[i + 1];
            float stepX = b->x - a->x;
            float stepY = b->y - a->y;
            float scale = divSqrt(1.0f, stepX * stepX + stepY * stepY);

            heading[i] = (float)atan2(scale * stepX, scale * stepY) - 1.5707964f;
        }
        heading[15] = heading[14];

        t = 1.0f;
        for (i = 15; i >= 0; i--) {
            float x = point[i].x, y = point[i].y;
            float wide = (float)sqrt(MAX(0.0f, SINE(t * 3.1415927f))) * width;
            float side = heading[i];
            float glow = PULSE((t - time) * dword_5353C8 * 3.1415927f) * dword_5353D0;
            float radiusX = scaleX * wide, radiusY = wide * scaleY;
            float u = 0.0f;

            for (j = 7; j >= 0; j--) {
                float offX = SINE(u * 3.1415927f + side) * radiusX;
                float offY = COSINE(u * 3.1415927f + side) * radiusY;
                float middle = PULSE(u * 6.2831855f - 1.5707964f);
                float weak = (1.0f - middle) * amount;
                float strong = middle * amount;

                colour[i][j] = (MAX(0, MIN(255, (int)(weak * glow))) << 24) | 0x808080;
                vertex[i][j].x = offX + x;
                vertex[i][j].y = offY + y;
                vertex[i][j].u = sub_560E0(-2, MAX((float)ix0, MIN((float)(ix1 - 2), offX * (strong * push + 1.0f) + x)));
                vertex[i][j].v = sub_56120(-2, MAX((float)iy0, MIN((float)(iy1 - 2), offY * (strong * push + 1.0f) + y)));
                u += 0.14285715f;
            }
            t -= 0.06666667f;
        }

        sub_565D0();
        for (i = 14; i >= 0; i--) {
            sub_1CD90(2, 145, 0, 16, -8);
            for (j = 7; j >= 0; j--) {
                putVertex(&vertex[i + 1][j], colour[i + 1][j]);
                putVertex(&vertex[i][j], colour[i][j]);
            }
            sub_1D380();
        }
        sub_56630();
        at += 0.33333334f;
    }

    sub_2A320();
    sub_2A2D0(-1);
    sub_19D70(8);
    sub_1ED60(1);
    sub_1F790(-6, 0, 0, 0, 0);
    sub_1F090(ix0 - 1, iy0 - 1, ix1 - 1, iy1 - 1, ix0 << 4, iy0 << 4, ix1 << 4, iy1 << 4, 0xFFFFFF00);
    sub_19650(blend);
    sub_19D70(filter);
    sub_1ED60(target);
}

void sub_3492D0(void)
{
    int i;

    for (i = dword_767680 - 1; i >= 0; i--)
        if (dword_7B0C7C && dword_7B0C7C->controller == unk_7789A0[i].player)
            sub_347FE0(&unk_7789A0[i]);
}

Flare *sub_349320(Flare **handle, int player, Vec3 *pos, Vec3 *dir)
{
    Flare *flare = 0;

    if (dword_767680 < 1) {
        flare = &unk_7789A0[dword_767680];
        memset(flare, 0, sizeof(Flare));
        flare->handle = handle;
        flare->player = player;
        flare->pos.x = pos->x;
        flare->pos.y = pos->y;
        flare->pos.z = pos->z;
        flare->dir.x = dir->x;
        flare->dir.y = dir->y;
        flare->dir.z = dir->z;
        flare->on = 1;
        dword_767680++;
    }
    return flare;
}

void sub_349390(Flare *flare, Vec3 *pos, Vec3 *dir)
{
    flare->pos.x = pos->x;
    flare->pos.y = pos->y;
    flare->pos.z = pos->z;
    flare->dir.x = dir->x;
    flare->dir.y = dir->y;
    flare->dir.z = dir->z;
    flare->idle = 0.0f;
    flare->on = 1;
}

void sub_3493D0(void)
{
    float dt = (1.0f / dword_4E8CEC) * dword_4E794C;
    int i;

    for (i = dword_767680 - 1; i >= 0; i--) {
        Flare *flare = &unk_7789A0[i];

        flare->age += dt;
        flare->idle += dt;
        flare->on = 0;
        if (flare->idle > 0.5f) {
            if (flare->handle) {
                *flare->handle = 0;
                flare->handle = 0;
            }
            dword_767680--;
        }
    }
}

void sub_349560(void)
{
    dword_767680 = 0;
}
