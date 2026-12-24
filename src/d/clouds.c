/* Sky clouds. */
#include <math.h>
#include <string.h>
#include "actors.h"
#include "draw.h"
#include "game.h"
#include "hud.h"
#include "level.h"
#include "loadList.h"
#include "effects.h"
#include "maths.h"
#include "model.h"
#include "random.h"
#include "sound.h"
#include "system.h"
#include "gamecalls.h"

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) > (b) ? (b) : (a))

typedef struct {
    float x, y, z, u, v;
    unsigned int colour;
} CloudVertex;

typedef struct {                /* one of nine parts of the sky */
    CloudVertex vertex[3][3];
    int   width, height;        /* D8 */
    float u0, v0, u1, v1, u2, v2;   /* E0 its corners, 0 to 1 of the whole sky */
    float size, rise, base;     /* F8 */
    int   texture;              /* 104 */
    unsigned int middle, edge;  /* 108 colours */
} CloudTile;

typedef struct {
    float u, v;
} Uv;

static float dword_73D9C0;
static CloudTile unk_73D9C8[3][3];
static float dword_73E358[5];
static int dword_73E36C[5];
static float dword_73E380;
static unsigned int dword_73E384;
static int dword_73E388;
static int dword_73E38C;
static int dword_73E390[5];
static int dword_73E3A4;
static int unk_73E3A8[10][4];
static int dword_73E448[256];
static int dword_73E848, dword_73E84C, dword_73E850;
static int dword_73E854[10];
static float dword_73E87C[5];
static unsigned int dword_73E890;
static float dword_73E894[5];
static float dword_73E8A8;
static int dword_73E8AC;
static float dword_73E8B0, dword_73E8B4, dword_73E8B8, dword_73E8BC, dword_73E8C0, dword_73E8C4;

extern int dword_7AC7DC;        /* clouds enabled */
extern int dword_7AC750, dword_7AC74C, dword_7AC7E0;
extern StageSetB unk_7AC760, unk_7AC7A0;    /* of the stage, and what stands for it at the moment */
extern int dword_4E6420;        /* texture */
extern const float dword_47D8E0[], dword_47D8F8[][5];

int  sub_6A610(void);
void debugNull();
void sub_22A20(unsigned char on, int colour, float near_, float far_, float least, float most);
void sub_2262C0(void);


#define SINE(a) dword_7A38A0[(int)((a) * 325.94931f + 0.5f) & 0x7FF]
#define BYTE(c, n) (((unsigned char *)&(c))[n])

/* the nine corners of a part: a bowl over the player, the colour goes from the middle to the edge */
static __forceinline float flat(float a, float b)
{
    float square = a * a + b * b;

    return (float)sqrt(square);
}

/* NONMATCHING: 6 of 190 instructions: the product for z begins with the sum in the original, with the size here. difftest INCOMPLETE (seeds 1, 77, 5303: 15, 19 and 16
   runs the same, none different, limits hit). 200 made-up tiles (97% of the code run) are the same, 40 planted mistakes all seen */
static void sub_11BCD0(CloudTile *t)
{
    Uv a, b;
    Uv d1, d2, row, at;
    int i, j;

    a.u = t->u1 - t->u0;
    a.v = t->v1 - t->v0;
    b.u = t->u2 - t->u0;
    b.v = t->v2 - t->v0;
    d1.u = 1.0f / t->width * a.u;
    d1.v = 1.0f / t->width * a.v;
    d2.u = 1.0f / t->height * b.u;
    d2.v = 1.0f / t->height * b.v;
    row.u = 0.0f;
    row.v = 0.0f;
    for (j = 0; j < t->height + 1; j++) {
        at.u = 0.0f;
        at.v = 0.0f;
        for (i = 0; i < t->width + 1; i++) {
            CloudVertex *vertex = &t->vertex[j][i];
            float u = (t->u0 + at.u) + row.u;
            float v = t->v0 + (at.v + row.v);
            float far_, blend;

            vertex->x = u * t->size * 2.0f - t->size;
            vertex->z = v * t->size * 2.0f - t->size;
            far_ = flat(vertex->z, vertex->x) / t->size;
            vertex->y = SINE(0.017453292f * ((1.0f - far_) * 90.0f)) * t->rise + t->base;
            blend = MIN(far_ * far_ * far_, 1.0f);
            vertex->colour = ((((((unsigned int)(BYTE(t->middle, 3) * (1.0f - blend) + BYTE(t->edge, 3) * blend) << 8)
                | (unsigned int)(BYTE(t->edge, 2) * blend + BYTE(t->middle, 2) * (1.0f - blend))) << 8)
                | (unsigned int)(BYTE(t->edge, 1) * blend + BYTE(t->middle, 1) * (1.0f - blend))) << 8)
                | (unsigned int)((t->edge & 0xFF) * blend + (t->middle & 0xFF) * (1.0f - blend));
            at.u += d1.u;
            at.v += d1.v;
        }
        row.u += d2.u;
        row.v += d2.v;
    }
}

/* the place in the texture, which moves with the wind */
static void sub_11C030(CloudTile *t)
{
    float u1 = t->u1 - t->u0;
    float v1 = t->v1 - t->v0;
    float u2 = t->u2 - t->u0;
    float v2 = t->v2 - t->v0;
    Uv d1, d2, s1, s2, k1, k2;
    int i, j;

    d1.u = 1.0f / t->width * u1;
    d1.v = 1.0f / t->width * v1;
    d2.u = 1.0f / t->height * u2;
    d2.v = 1.0f / t->height * v2;
    s1.u = 0.0f;
    s1.v = 0.0f;
    s2.u = 0.0f;
    s2.v = 0.0f;
    if (u1 != 0.0f)
        s1.u = 1.0f / u1;
    if (v1 != 0.0f)
        s1.v = 1.0f / v1;
    if (u2 != 0.0f)
        s2.u = 1.0f / u2;
    if (v2 != 0.0f)
        s2.v = 1.0f / v2;
    k1.u = d1.u * s1.u;
    k1.v = d1.v * s1.v;
    k2.u = d2.u * s2.u;
    k2.v = d2.v * s2.v;
    for (j = 0; j < t->height + 1; j++) {
        for (i = 0; i < t->width + 1; i++) {
            t->vertex[j][i].u = i * k1.u + j * k2.u + dword_73E8BC;
            t->vertex[j][i].v = i * k1.v + j * k2.v + dword_73E8C0;
        }
    }
}

static __forceinline void pushFloat3Inline(float a, float b, float c)
{
    *g_vtxOut = a;
    g_vtxOut++;
    *g_vtxOut = b;
    g_vtxOut++;
    *g_vtxOut = c;
    g_vtxOut++;
}

static __forceinline void pushFloat2Inline(float a, float b)
{
    *g_vtxOut = a;
    g_vtxOut++;
    *g_vtxOut = b;
    g_vtxOut++;
}

static __forceinline void putVertex(CloudVertex *v)
{
    pushFloat3Inline(v->x, v->y, v->z);
    *(unsigned int *)g_vtxOut = v->colour;
    g_vtxOut++;
    pushFloat2Inline(v->u, v->v);
}

static void sub_11C200(CloudTile *t)
{
    int i, j;

    if (t->height && t->width) {
        sub_1C720(t->texture);
        sub_18EA0(3, 13, 22, t->width * t->height * 6);
        for (j = 0; j < t->height; j++) {
            for (i = 0; i < t->width; i++) {
                putVertex(&t->vertex[j][i]);
                putVertex(&t->vertex[j][i + 1]);
                putVertex(&t->vertex[j + 1][i]);
                putVertex(&t->vertex[j][i + 1]);
                putVertex(&t->vertex[j + 1][i]);
                putVertex(&t->vertex[j + 1][i + 1]);
            }
        }
        sub_459D0();
    }
}

/* a corner at n thirds; the inner ones are moved a little when dword_73E388 is set */
static __forceinline float third(int n, float at)
{
    if (dword_73E388) {
        if (n == 1)
            at += 0.033333335f;
        else if (n == 2)
            at -= 0.033333335f;
    }
    return at;
}

void sub_11C5C0(void)
{
    float size = stageGetSetA()->size;
    float rise = stageGetSetA()->height;
    float base = stageGetSetA()->base;
    int i, j;

    for (j = 0; j < 3; j++) {
        for (i = 0; i < 3; i++) {
            CloudTile *t = &unk_73D9C8[j][i];

            t->u0 = third(i, i * 0.33333334f);
            t->v0 = third(j, j * 0.33333334f);
            t->u1 = third(i + 1, (i + 1) * 0.33333334f);
            t->v1 = t->v0;
            t->u2 = t->u0;
            t->v2 = third(j + 1, (j + 1) * 0.33333334f);
            t->width = 2;
            t->height = 2;
            t->size = size;
            t->rise = rise;
            t->base = base;
            t->texture = dword_4E6420;
            t->middle = dword_73E384;
            t->edge = dword_73E890;
            sub_11BCD0(t);
        }
    }
}

static void sub_11C7A0(void)
{
    float dt = (1.0f / dword_4E8CEC) * dword_4E794C;
    int i, j;

    dword_73E8BC += dword_73E8B4 * dt;
    if (dword_73E8BC >= 1.0f)
        dword_73E8BC -= 1.0f;
    if (dword_73E8BC < 0.0f)
        dword_73E8BC += 1.0f;
    dword_73E8C0 += dword_73E8B8 * dt;
    if (dword_73E8C0 >= 1.0f)
        dword_73E8C0 -= 1.0f;
    if (dword_73E8C0 < 0.0f)
        dword_73E8C0 += 1.0f;
    dword_73E8C4 += dt;
    if (dword_73E8C4 >= 360.0f)
        dword_73E8C4 -= 360.0f;
    for (j = 0; j < 3; j++)
        for (i = 0; i < 3; i++)
            sub_11C030(&unk_73D9C8[j][i]);
}

/* round the player, or round the model of the sky */
static void sub_11C890(void)
{
    Vec3 at;
    Mtx place, turn, world, m;
    int i, j;

    if (!dword_7B0CC0->sky) {
        at.x = dword_7B0CC0->unk27C.x;
        at.y = dword_7B0CC0->unk27C.y;
        at.z = dword_7B0CC0->unk27C.z;
    } else {
        at.x = dword_7B0CC0->sky->pos.x;
        at.y = dword_7B0CC0->sky->pos.y;
        at.z = dword_7B0CC0->sky->pos.z;
    }
    sub_153550(&place, at.x, at.y, at.z);
    sub_153440(&turn, dword_73E8C4 * 0.017453292f);
    matMul(&world, &turn, &place);
    matMul(&m, &world, dword_7B0CC0->mtx208);
    sub_1C6F0(&m);
    for (j = 0; j < 3; j++)
        for (i = 0; i < 3; i++)
            sub_11C200(&unk_73D9C8[j][i]);
}

void cloudsLoad(void)
{
    int model = sub_6A610();
    if (model >= 0)
        sub_A5E40(model);
    if (dword_7AC7DC && !dword_73E388)
        sub_63B40("textures/misc/clouds256x256.raw", 0);
}

#define SET_COLOUR(n) ((((((stageGetSetA()->colours[n] << 8) | BYTE(stageGetSetA()->colours[n], 1)) << 8) | BYTE(stageGetSetA()->colours[n], 2)) << 8) | BYTE(stageGetSetA()->colours[n], 3))

/* a new stage */
void sub_11C9F0(void)
{
    int i;

    dword_73E8B4 = 0.02f;
    dword_73E8B8 = 0.011f;
    dword_73E8C4 = 0.0f;
    dword_7AC7DC = 1;
    if (!stageGetSetA() || (!stageGetSetA()->colours[0] && !stageGetSetA()->colours[1]))
        dword_7AC7DC = 0;
    dword_73E388 = 0;
    dword_73E850 = 0;
    if (stageGetSetA()) {
        dword_73E384 = SET_COLOUR(0);
        dword_73E890 = SET_COLOUR(1);
    }
    dword_73E84C = -1;
    dword_73E38C = -1;
    for (i = 0; i < 10; i++)
        dword_73E854[i] = -1;
}

void sub_11CB20(void)
{
    dword_7AC750 = 0;
}

/* the clouds move; five layers change by a weather that is drawn by lot */
void sub_11CB30(void)
{
    float dt = (1.0f / dword_4E8CEC) * dword_4E794C;
    int i;

    if (dword_7AC7DC) {
        sub_11C7A0();
        if (dword_73E388) {
            float part, speed;

            if (dword_73E850) {
                dword_73D9C0 += dt;
                if (dword_73D9C0 >= dword_73E8A8) {
                    int found = 0;
                    float chance = (float)(syncRand() * 2.3283064e-10f);
                    float sum = 0.0f, next;

                    dword_73E3A4 = dword_73E8AC;
                    for (i = 0; i < 5; i++) {
                        if (found)
                            break;
                        next = dword_47D8F8[dword_73E3A4][i] + sum;
                        if (next > chance) {
                            dword_73E8AC = i;
                            found = 1;
                        }
                        sum = next;
                    }
                    dword_73E8A8 = randomFloat() * 5.0f + 15.0f;
                    dword_73D9C0 = 0.0f;
                }
            }
            part = dword_73D9C0 / dword_73E8A8;
            speed = ((1.0f - part) * dword_47D8E0[dword_73E3A4] + dword_47D8E0[dword_73E8AC] * part) * dt;
            dword_73E87C[0] = speed * 0.15f;
            dword_73E87C[1] = speed * 0.25f;
            dword_73E87C[2] = speed * 0.3f;
            dword_73E87C[3] = speed * 0.15f;
            dword_73E87C[4] = speed * 0.0f;
            for (i = 0; i < 5; i++) {
                int next;

                if (dword_73E358[i] != 0.0f) {
                    dword_73E894[i] += dword_73E87C[i];
                    if (dword_73E894[i] > 1.0f) {
                        do {
                            next = syncRand() % 10;
                        } while (next == dword_73E36C[i] || next == dword_73E390[i]);
                        dword_73E894[i] = 1.0f;
                        dword_73E36C[i] = next;
                        dword_73E358[i] = 0.0f;
                    }
                } else {
                    dword_73E894[i] -= dword_73E87C[i];
                    if (dword_73E894[i] < 0.0f) {
                        do {
                            next = syncRand() % 10;
                        } while (next == dword_73E36C[i] || next == dword_73E390[i]);
                        dword_73E894[i] = 0.0f;
                        dword_73E390[i] = next;
                        dword_73E358[i] = 1.0f;
                    }
                }
            }
        }
    }
}

void cloudsDraw(void)
{
    int a, b;
    if (dword_7AC7DC) {
        a = sub_19D70(1);
        b = sub_19650(0);
        sub_11C890();
        sub_19D70(a);
        sub_19650(b);
    }
}

/* the model of the sky goes with the player */
void sub_11CE00(PlayerView *view)
{
    StageSetA *set = stageGetSetA();

    if (view->sky && ((unsigned char)set->flags & 3)) {
        view->sky->pos.x = view->unk27C.x + set->pos.x;
        if ((unsigned char)set->flags & 1)
            view->sky->pos.y = view->unk27C.y + set->pos.y;
        else if (dword_79094C == 52)
            sub_2262C0();
        view->sky->pos.z = view->unk27C.z + set->pos.z;
    }
}

/* is there fog for this player? */
int sub_11CE80(void)
{
    int mode = -1;

    if (!dword_7B0CC0)
        return 0;
    if (dword_7B0CC0->flags & 2)
        mode = S32(&g_huds[dword_7B0C7C->controller], 0);
    if (dword_79094C == 17 && dword_7B0C7C) {
        int state = dword_7B0C7C->unkF54;

        if (state == 27 || state == 29 || state == 23 || state == 26 || state == 25 || state == 24)
            return 0;
    }
    if (dword_7AC7E0 && !(dword_7B0CC0->flags & 8) && mode != 17 && mode != 15)
        return 1;
    return 0;
}

#define FOG_COLOUR(r, g, b) ((((unsigned char)(unsigned int)(r) << 8 | (unsigned char)(unsigned int)(g)) << 8) | (unsigned char)(unsigned int)(b))

/* fog and the planes, from the stage or from what stands for it at the moment */
static void sub_11CF00(int on)
{
    StageSetB *set;
    float r, g, b;

    dword_7AC7E0 = on;
    if (dword_7AC750 && dword_7AC74C) {
        set = &unk_7AC7A0;
    } else if (on) {
        set = &unk_7AC760;
    } else {
        dword_4DCB08 = 0.15f;
        dword_4DCB0C = 1800.0f;
        dword_4D1920 = -32767.0f;
        return;
    }
    r = BYTE(set->colour, 3) * 2.0f;
    g = BYTE(set->colour, 2) * 2.0f;
    b = BYTE(set->colour, 1) * 2.0f;
    if (dword_7AC750)
        sub_22A20(dword_7AC74C, FOG_COLOUR(r, g, b), unk_7AC7A0.fogNear, unk_7AC7A0.fogFar, unk_7AC7A0.fogLeast, (float)unk_7AC7A0.fogMost);
    else if (on)
        sub_22A20(on, FOG_COLOUR(r, g, b), unk_7AC760.fogNear, unk_7AC760.fogFar, unk_7AC760.fogLeast, (float)unk_7AC760.fogMost);
    dword_4DCB08 = set->nearPlane;
    dword_4DCB0C = set->farPlane;
    dword_4D1920 = set->unk38;
}

static void sub_11D090(void)
{
    int i;

    dword_73D9C0 = 0.0f;
    dword_73E8A8 = 10.0f;
    dword_73E8B0 = 125.0f;
    dword_73E3A4 = 2;
    dword_73E8AC = 2;
    dword_73E380 = 0.98f;
    dword_73E848 = 200;
    for (i = 0; i < 256; i++)
        dword_73E448[i] = (i << 23) | 0xAFAFAF;
    for (i = 0; i < 10; i++) {
        if (dword_73E854[i] == -1) {
            void *memory = memAllocAligned(64, 256, 1);

            memset(unk_73E3A8[i], 0, sizeof(unk_73E3A8[i]));
            debugNull(16, 16, 1, 1, unk_73E3A8[i], dword_73E448, memory, &dword_73E854[i]);
        }
    }
    sub_18680(256, 256, &dword_4E6420);
    for (i = 0; i < 5; i++) {
        dword_73E358[i] = 1.0f;
        dword_73E894[i] = 0.0f;
        dword_73E36C[i] = i;
        dword_73E390[i] = i + 5;
    }
}

void sub_11D240(void)
{
    if (dword_7AC7DC) {
        if (dword_73E388)
            sub_11D090();
        else
            dword_4E6420 = sub_63310("textures/misc/clouds256x256.raw")->size;
        sub_11C5C0();
    }
    dword_7AC7E0 = 0;
    dword_7AC750 = 0;
    memcpy(&unk_7AC760, stageGetSetB(), sizeof(unk_7AC760));
    sub_11CF00(stageGetCurrent()->setB != 0);
}

/* makes the model of the sky for a player */
void sub_11D2C0(PlayerView *view)
{
    StageSetA *set = stageGetSetA();

    if (set->unk04 >= 0) {
        Vec3 pos, rot;

        pos.x = set->pos.x;
        pos.y = set->pos.y;
        pos.z = set->pos.z;
        rot.x = 0.0f;
        rot.y = set->angle;
        rot.z = 0.0f;
        view->sky = propCreate(set->unk04, &pos, &rot, 0, 0);
        view->sky->roomNum = view->num + 207;
        view->sky->room = 0;
        view->sky->flags |= 0x40000000;
        sub_18FDC0(view->sky->obj->model, 0, 23, -1, 0);
        if (view->num < 4)
            view->sky->room |= 1 << view->num;
        sub_11CE00(view);
    } else {
        view->sky = 0;
    }
}

void sub_11D3C0(void)
{
    if (dword_7B0CC0 && !(g_gameFlags & 0x20000000))
        dword_7B0CC0->sky = 0;
    sub_11D240();
}

void sub_11D3F0(void)
{
    sub_A5E40(53);
}
