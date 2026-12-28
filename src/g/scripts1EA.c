#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "scripts.h"
#include "actors.h"
#include "level.h"
#include "maths.h"
#include "sound.h"
#include "game.h"
#include "physics.h"
#include "draw.h"
#include "texture.h"
#include "effects.h"
#include "model.h"
#include "weapons.h"
#include "rooms.h"
#include "menu.h"
#include "../d/projectile.h"
#include "cpu.h"
#include "system.h"
#include "random.h"
#include "loadList.h"
#include "text.h"
#include "shots.h"
#include "spawn.h"
#include "drawcalls.h"
#include "blast.h"
#include "pak.h"
#include "chrcalls.h"
#include "propcalls.h"
#include "soundcalls.h"
#include "hits.h"
#include "gamecalls.h"
#include "worldcalls.h"


/* level scripts, 0x1EA640 to 0x1F7400. sub_1EDB90, dword_500078, dword_75BF0C, dword_75BFF4, dword_75BFF8 and the tables of the
   scenery are private to one file, so scripts1EC.c, scripts1F0.c and most of levelScripts2.c were the same file as this one */

static int   dword_75BF0C, dword_75BFF4;
static float dword_75BFF8;

/* a point that wanders about at random, 60 bytes */
typedef struct Sway {
    float min, max;             /* 0x00 seconds a move takes */
    float bias;                 /* 0x08 share of the range that shrinks with flt_75BC28 */
    float time, length;         /* 0x0C */
    float size;                 /* 0x14 */
    Vec3  from, to;             /* 0x18, 0x24 */
    Vec3  pos;                  /* 0x30 */
} Sway;
ASSERT_SIZE(Sway, 60);

/* one kind of the scenery that passes by, 16 bytes; a guess from sub_1EACB0 and sub_1F2810 */
typedef struct SceneryDef {
    int   unk00;
    int   count;                /* 0x04 places on it for something from the two lists of threes */
    unsigned char flags;        /* 0x08 1 never chosen, 2 has the pattern in dword_75BDA0 or dword_75BD40 */
    char  pad09[3];
    struct ObjModel *model;     /* 0x0C set by sub_1EB110 */
} SceneryDef;
ASSERT_SIZE(SceneryDef, 16);

extern Sway  dword_75BC30[3];
extern float dword_4FFD5C, dword_75BFEC;
extern float flt_75BC28;
extern float dword_75BD98;

void  sub_10E9A0(Emitter *, Vec3 *);
void  igcsSetSeen(int igcs);
static Vec3  dword_75BFC8;
static int   dword_75C000, dword_75C004, dword_75C00C, dword_75C010;
extern int   dword_5000CC, dword_5000D0, dword_5000D4, dword_5000D8, dword_5000DC, dword_5000E0, dword_5000E4, dword_5000E8,
             dword_5000EC, dword_5000F0, dword_5000F4, dword_5000F8, dword_5000FC, dword_500100, dword_500104;

extern SceneryDef dword_4FFD60[10];
static short word_75BCEC[20], word_75BD14[20];          /* kinds on the two sides, a ring of 20 */
static short word_75BE70[20][3], word_75BDF8[20][3];    /* what stands on them, -1 nothing */
static int   dword_75BDA0[20], dword_75BD40[20];
static short word_75BC20[4], word_75BFD4[4];            /* the next four kinds, when they are fixed */
static short word_75BF10;                               /* which of those is next, 4: none */
static int   dword_75BD9C, dword_75BDF0, dword_75BFF0;
extern int   dword_4FFE54;
static int   dword_75BEEC[8], dword_75BF14[8];
static unsigned int dword_75BD90[2];                    /* ids of props that go with it */
void sub_C5B90(Vec3 *v);
void sub_C5BE0(Vec3 *v);
extern Emitter *dword_78DF50, *dword_78E464, *dword_78F14C;
extern float dword_500080, dword_500084, dword_75C008;
static int   dword_500078 = -1;
extern int   dword_50007C;                /* the second a texture */
extern int   dword_4FFB98[];
void  emitterSetBounds(Emitter *e, int room, Vec3 *box);
void  sub_366000();
void sub_AE790(Damage *hit);
void  sub_246EB0(Prop *p), sub_247640(), sub_246F50();
void  sub_1EB340(Damage *hit), sub_1EB4F0(Prop *prop), sub_1ECC70(Prop *prop), sub_1ECDE0(Prop *prop), sub_1ECE80(Prop *prop), sub_1ECF10(void);
void  sub_1ECF60(Prop *prop), sub_1ED0D0(int a, Prop *who), sub_1ED340(Damage *hit), sub_1ED7C0(Prop *prop), sub_1EE2A0(Prop *prop), sub_1EE2E0(Prop *prop);
void  sub_1EE580(Prop *prop), sub_1EE5A0(Prop *prop), sub_1EE680(Prop *prop), sub_1EE6B0(Prop *prop), sub_1EE9E0(int unused, Vec3 *dst, Vec3 *src);
void  sub_1EEBD0(Prop *prop), sub_1EF840(Damage *hit), sub_1EFBA0(Prop *prop), sub_1F0700(Damage *hit), sub_1F0850(Damage *hit), sub_1F08C0(Prop *prop);
void  sub_1F0A60(Prop *prop), sub_1F0AB0(Prop *prop), sub_1F0E10(Prop *prop), sub_1F0F30(), sub_1F0F40(Prop *prop), sub_1F2C40(Prop *prop), sub_1F3400(Prop *prop);
void  sub_1F41E0(Damage *hit), sub_1F4520(Prop *prop);
void  sub_1EB880(Prop *prop), sub_1EBB50(Prop *prop), sub_1EBC70(Prop *prop);
extern float flt_4FFE68;
int   sub_246D10(void);
int   sub_246D20(Prop *);
void  sub_247190(Prop *, Prop *);
extern EmitterDef dword_78E040;
extern ParticleDef dword_78E860;
extern int   dword_78E208;
extern EmitterDef unk_78E9A0;
extern EmitterDef dword_78DF60, dword_78E120, dword_78E480, dword_78E6A0, dword_78E780, dword_78EB20, dword_78F080, dword_78F160;
extern ParticleDef dword_78E340, dword_78E3E0, dword_78E600, dword_78E900, dword_78ED40, dword_78EDE0, dword_78EE80, dword_78EF60;
extern FieldDef dword_78E300;
extern Emitter *dword_78E84C, *dword_78E8E4;
extern ParticleDef unk_78EA80;
extern FieldDef unk_78EF20;
extern int   dword_78E210, dword_78E214, dword_78E218, dword_78E21C;
extern float dword_78E220, dword_78E224, dword_78E228, dword_78E22C;
extern int   dword_75BCE4, dword_75BFDC, dword_75BFE8;
extern Prop *dword_75BFE0;
extern int   dword_4FFE58[];
extern CsPak dword_4FFA18[7], dword_4FFAC0[7];
extern int dword_4FFE64, dword_500260;      /* sounds */
extern int   dword_75BFE4;
extern Emitter *dword_78E468;
void  sub_1EA640(void);
void  sub_1EAB10(void);
void  sub_1EC300(void);
void  sub_1ECA60(void);
void  sub_1EFE30(void);
void  sub_1EFE90(void);
void  sub_1F1EC0(void);
void  sub_1F1F70(void);
void  sub_1F2810(void);
void  sub_1F48A0(void);
void  sub_119C40(int a);
void  sub_1EA9E0(void);
void  sub_1EAE30(void);
void  sub_365980(void);
void  sub_1F2380(int unused, int event);
void  sub_1F0460(Prop *prop);
void  sub_1EB240(Prop *prop);
void  sub_1EBF90(Prop *prop);
void  sub_1EC250(Prop *);
int   sub_24D290(int stage);
int   sub_24D360(int a);
void  sub_1EB9F0(Prop *);
void  sub_24C920(void);
extern float dword_78DD90;
extern int dword_78E20C;
extern int dword_75BEE8;
void  sub_365500(Vec3 *);
extern int dword_78E3C4;        /* pictures of the slides (guess) */
int   sub_1EE3B0(int body, Contact *contact, float friction, float speed, Vec3 *v, float impulse);
void  sub_1FBAC0();
extern Emitter *dword_78DF54, *dword_78DF58;
extern float dword_4FFE74, dword_4FFE78, dword_75BFFC, dword_4FFE6C, dword_4FFE70;
extern float dword_5000C0, dword_5000C4, dword_5000C8;

/* the prop with this id; the id is cleared when it is gone */
static __forceinline Prop *propFromId(unsigned int *id)
{
    if (*id) {
        Prop *prop = &g_props[*id >> 22];

        if (prop->id == *id)
            return prop;
        *id = 0;
    }
    return 0;
}

extern struct { int model; unsigned int id; } dword_4FFE00[10];

void  sub_363B20(void);
extern float dword_500088, dword_50008C, dword_500090, dword_500094, dword_500098, dword_50009C, dword_5000A0, dword_5000A4, dword_5000A8,
             dword_5000AC, dword_5000B0, dword_5000B4, dword_5000B8, dword_5000BC;
#define DIFFERENCE(a, b) ((a) - (b))
#define WRAP(a) ((a) - (((float)floor(((a) - -180.0f) * (1.0f / 360.0f))) * 360.0f))
#define LIMIT(x, lo, hi) (MIN(hi, x) < (lo) ? (lo) : (x) > (hi) ? (hi) : (x))
#define HANGER unk_78F000

/* two values that follow what the players hold (the numbers of their weapons) */
void sub_1EA640(void)
{
    int best = 0, second = 0;
    int i, value;

    if (!(g_gameFlags & 0x200)) {
        for (i = 0; i < g_numPlayers; i++) {
            switch (g_players[i].unkF54) {
            case 18: case 19: case 20: case 21: case 22: case 23: case 24: case 25: case 26: case 27: case 28:
            case 29: case 30: case 49: case 50: case 51: case 52: case 53: case 54: case 55: case 56: case 57:
            case 58: case 59: case 60: case 61: case 62: case 70: case 71: case 72: case 73: case 74: case 78:
            case 79: case 82: case 83: case 84: case 85: case 86: case 88: case 95: case 96:
                value = 50;
                break;
            case 17: case 63: case 68: case 87:
                value = 75;
                break;
            case 5: case 40: case 41: case 42: case 43: case 44: case 45: case 75: case 76: case 77: case 80: case 81:
                value = 35;
                break;
            case 9: case 10: case 11: case 12: case 13: case 14:
                value = 50;
                second = 100;
                break;
            case 1: case 2: case 3: case 4: case 6: case 8: case 15: case 32: case 35: case 36: case 37: case 38:
            case 39: case 46: case 48: case 67: case 69: case 89: case 91: case 92: case 93: case 97:
                value = 100;
                break;
            default:
                value = 100;
                break;
            }
            if (value > best)
                best = value;
        }
    }
    approachValue(&dword_4FFD5C, (float)best, (float)dword_4E7944);
    approachValue(&dword_75BFEC, (float)second, (float)dword_4E7944);
}

/* choose the next move */
void sub_1EA7D0(int index)
{
    Sway *sway = &dword_75BC30[index];
    float range = sway->max - sway->min;
    float part = sway->bias * range;

    sway->length = (syncRand() * 2.3283064e-10f) * ((1.0f - flt_75BC28) * part + (range - part)) + sway->min;
    sway->from.x = sway->to.x;
    sway->from.y = sway->to.y;
    sway->from.z = sway->to.z;
    sway->to.x = (randf() - 0.5f) * sway->size;
    sway->to.y = (randf() - 0.5f) * sway->size;
    sway->to.z = (randf() - 0.5f) * sway->size;
}

void sub_1EA8D0(int index, float size)
{
    Sway *sway = &dword_75BC30[index];
    float dt = 1.0f / dword_4E8CEC;
    float t;

    sway->size = size;
    sway->time += dt * dword_4E794C;
    while (sway->time > sway->length) {
        sway->time -= sway->length;
        sub_1EA7D0(index);
    }
    t = (sineOf(sway->time / sway->length * 3.1415927f - 1.5707964f) + 1.0f) * 0.5f;
    sway->pos.x = (sway->to.x - sway->from.x) * t + sway->from.x;
    sway->pos.y = (sway->to.y - sway->from.y) * t + sway->from.y;
    sway->pos.z = (sway->to.z - sway->from.z) * t + sway->from.z;
}

static __inline void swayInit(int index, float min, float max, float bias)
{
    Sway *sway = &dword_75BC30[index];

    sway->time = 0.0f;
    sway->size = 0.0f;
    sway->min = min;
    sway->max = max;
    sway->bias = bias;
    vecSet(&sway->to, 0.0f, 0.0f, 0.0f);
    sub_1EA7D0(index);
}

void sub_1EA9E0(void)
{
    dword_75BD98 = 0.0f;
    swayInit(0, 0.5f, 0.7f, 0.0f);
    swayInit(1, 0.06f, 0.26f, 0.9f);
    swayInit(2, 0.01f, 0.05f, 0.0f);
}

static __inline void vecAdd(Vec3 *out, Vec3 *a, Vec3 *b)
{
    out->x = a->x + b->x;
    out->y = a->y + b->y;
    out->z = a->z + b->z;
}

/* shaking of the view, stronger once in every period */
void sub_1EAB10(void)
{
    float dt = 1.0f / dword_4E8CEC;
    Vec3 sum, back, t;

    dt *= dword_4E794C;
    dword_75BD98 += dt * 1.6666666f;
    if (dword_75BD98 > 2.0f)
        dword_75BD98 -= 2.0f;
    flt_75BC28 = 0.0f;
    if (dword_75BD98 < 1.0f)
        flt_75BC28 = sineOf(dword_75BD98 * 3.1415927f);
    sub_1EA8D0(0, 0.03f);
    sub_1EA8D0(1, flt_75BC28 * 0.01f + 0.005f);
    sub_1EA8D0(2, flt_75BC28 * 0.003f + 0.002f);
    vecAdd(&t, &dword_75BC30[1].pos, &dword_75BC30[0].pos);
    vecAdd(&sum, &dword_75BC30[2].pos, &t);
    back.x = sum.x * -0.15f;
    back.y = sum.y * -0.15f;
    back.z = sum.z * -0.15f;
    sub_C5B90(&sum);
    sub_C5BE0(&back);
}

/* choose the kinds of place i on both sides; not the same as in the place before */
static void sub_1EACB0(short *a, int i, short *b)
{
    if (word_75BF10 >= 0 && word_75BF10 < 4) {
        *a = word_75BC20[word_75BF10];
        *b = word_75BFD4[word_75BF10];
        word_75BF10++;
        return;
    }
    do {
        *a = syncRand() % 5 * 2;
    } while (i && word_75BCEC[i] == word_75BCEC[i - 1] || !i && word_75BCEC[i] == word_75BCEC[19] ||
             dword_4FFD60[word_75BCEC[i]].flags & 1);
    do {
        *b = syncRand() % 5 * 2 + 1;
    } while (i && word_75BD14[i] == word_75BD14[i - 1] || !i && word_75BD14[i] == word_75BD14[19] ||
             dword_4FFD60[word_75BD14[i]].flags & 1);
}

/* the ring of kinds is filled anew. In the two stores with two random numbers the compiler draws the value first, then the place */
void sub_1EAE30(void)
{
    int i;

    dword_4FFE50 = 4.0f;
    word_75BF10 = 4;
    dword_75BD9C = 1;
    dword_75BDF0 = 0;
    memset(word_75BFD4, -1, sizeof(word_75BFD4));
    memset(word_75BC20, -1, sizeof(word_75BC20));
    for (i = 0; i < 20; i++)
        dword_75BD40[i] = 0;
    memset(word_75BE70, -1, sizeof(word_75BE70));
    memset(word_75BDF8, -1, sizeof(word_75BDF8));
    for (i = 0; i < 20; i++)
        dword_75BDA0[i] = 0;
    memset(word_75BD14, -1, sizeof(word_75BD14));
    memset(word_75BCEC, -1, sizeof(word_75BCEC));
    for (i = 0; i < 20; i++) {
        sub_1EACB0(&word_75BCEC[i], i, &word_75BD14[i]);
        if (!(syncRand() & 7))
            word_75BE70[i][syncRand() % dword_4FFD60[word_75BCEC[i]].count] = syncRand() % 7 + 3;
        if (!(syncRand() & 7))
            word_75BDF8[i][syncRand() % dword_4FFD60[word_75BD14[i]].count] = syncRand() % 10;
    }
    memset(dword_75BEEC, 0, sizeof(dword_75BEEC));
    memset(dword_75BF14, 0, sizeof(dword_75BF14));
    dword_75BFF0 = 0;
    dword_75BD90[0] = 0;
    dword_75BD90[1] = 0;
}

/* scenery that passes by: a new place of the ring comes into view */
void sub_1F2810(void)
{
    int i;
    int passed = abs((int)(floor((dword_4E7944 + dword_7DE318) * dword_4FFE50) * 0.003266733560533217)) % 20;

    i = (int)((int)(dword_4DCB0C - 612.23236f) * 0.0065334672f + passed) % 20;
    if (i != dword_4FFE54) {
        int k;

        sub_1EACB0(&word_75BCEC[i], i, &word_75BD14[i]);
        for (k = 0; k < 3; k++) {
            word_75BE70[i][k] = -1;
            word_75BDF8[i][k] = -1;
        }
        dword_4FFE54 = i;
        if (dword_4FFD60[word_75BCEC[i]].count && !(syncRand() & 7)) {
            int what = syncRand() % 7 + 3;

            word_75BE70[i][syncRand() % dword_4FFD60[word_75BCEC[i]].count] = what;
        }
        if (dword_4FFD60[word_75BD14[i]].count && !(syncRand() & 7)) {
            int what = syncRand() % 10;

            word_75BDF8[i][syncRand() % dword_4FFD60[word_75BD14[i]].count] = what;
        }
        if (dword_4FFD60[word_75BCEC[i]].flags & 2) {
            dword_75BDA0[i] = (0x55555555 << (syncRand() & 1)) & syncRand() & 0x7F8;
        } else {
            dword_75BDA0[i] = 0;
        }
        if (dword_4FFD60[word_75BD14[i]].flags & 2) {
            dword_75BD40[i] = (0x55555555 << (syncRand() & 1)) & syncRand() & 0x7F8;
        } else {
            dword_75BD40[i] = 0;
        }
    }
    for (i = 0; i < dword_75BFF0; i++) {
        Prop *prop = propFromId(&dword_75BD90[i]);

        if (prop) {
            Prop *lead;

            if (prop->name == 'ARTS') {
                lead = propFindByName('ARTR');
                if (lead)
                    prop->pos.x = lead->pos.x + 128.0f;
            }
            if (prop->name == 'LPTS') {
                lead = propFindByName('LPTR');
                if (lead)
                    prop->pos.x = prop->unk0A8.x + lead->pos.x;
            }
        }
    }
}

/* where the ring of scenery stands at a time: the place that is furthest ahead, and its position */
static int sub_1EAD90(int ticks, float *x)
{
    float eye = dword_7B0CC0->unk27C.x;
    float way = (dword_7DE318 + ticks) * dword_4FFE50;
    int passed = abs((int)(floor(way) * 0.003266733560533217));
    float at;

    at = way - passed * 306.11618f + eye - 918.34851f + dword_4DCB0C;
    passed %= 20;
    if (x)
        *x = at;
    return passed;
}

/* how much of something is seen at a distance: all of it (1) up to near, nothing from far on */
#define SCENERY_LEVEL(distance, near, far) ((distance) > (near) ? MIN(1.0f, ((far) - (distance)) / ((far) - (near))) : 1.0f)

static __forceinline void sceneryLight(float level, int pass)
{
    if (!pass) {
        if (level < 1.0f)
            sub_19D70(1);
        else
            sub_19D70(0);
    }
    sub_19D40((unsigned char)(level * 127.0f));
}

/* draw the prop of model 778 at every place of the ring, and its reflection where the scenery has one */
static void sub_1F2570(int pass, int count, int place, float x, float eye)
{
    Prop *prop = propFromId((unsigned int *)&dword_75BDF0);
    float far = dword_4DCB0C - 612.23236f;
    float near = far * 0.6f;
    float half = far * 0.5f;

    for (; count; count--) {
        int shown = absf(x - eye) > half ? 4 : 2;
        float level = absf(x - eye);

        level = SCENERY_LEVEL(level, near, far);
        if (level > 0.0f) {
            sceneryLight(level, pass);
            if (prop->obj->model) {
                prop->obj->shownParts = shown;
                prop->flags |= 0x100000;
                sub_A1DC0(prop);
                prop->pos.x = x;
                prop->unk014 = 0;
                prop->pos.z = 0.0f;
                sub_A6530(prop);
                if (!sub_A2430(prop)) {
                    sub_8F950(prop->obj, pass, 0);
                    if ((dword_4FFD60[word_75BCEC[place]].flags & 4) || (dword_4FFD60[word_75BD14[place]].flags & 4)) {
                        int old = stateSet(6, 0);

                        prop->unk014 = 0;
                        sub_153600(prop->matrix, 1.0f, 1.0f, -1.0f);
                        prop->pos.z = -35.0f;
                        sub_8F950(prop->obj, pass, 0);
                        stateSet(6, old);
                        sub_153600(prop->matrix, 1.0f, 1.0f, 1.0f);
                        prop->pos.z = 0.0f;
                    }
                }
            }
        }
        x -= 306.11618f;
        place = (place + 1) % 20;
    }
}

/* the prop that shows a kind of scenery; made when there is none */
static __forceinline Prop *sceneryProp(unsigned int *id, int kind, Vec3 *pos, Vec3 *rot)
{
    Prop *prop = propFromId(id);

    if (!prop) {
        prop = sub_A6880(dword_4FFD60[kind].unk00, pos, rot);
        prop->kind = prop->def->kind;
        prop->flags = prop->flags & ~0x141 | 0x40020420;
        prop->roomNum = 213;
        prop->rooms[0] = 213;
        prop->numRooms = 1;
        prop->unk032 = 1;
        *id = prop->id;
    }
    return prop;
}

/* what stands on the scenery, at one of the points of its model */
static __forceinline void sceneryThing(short what, Prop *on, int i, int pass)
{
    if (what != -1) {
        Prop *prop = propFromId(&dword_4FFE00[what].id);

        if (prop) {
            Vec3 *point = partPoints(on->obj->model, i >> 16) + (i & 0xFFFF) * 2;

            prop->flags |= 0x100000;
            sub_A1DC0(prop);
            prop->unk014 = 0;
            prop->pos.x = point->x + on->pos.x;
            prop->pos.y = point->y + on->pos.y;
            prop->pos.z = point->z + on->pos.z;
            sub_A6530(prop);
            if (!sub_A2430(prop)) {
                sub_94290(prop->obj, 33);
                sub_8F950(prop->obj, pass, 0);
            }
        }
    }
}

static __forceinline void sceneryHide(unsigned int *id)
{
    Prop *prop = propFromId(id);

    if (prop) {
        prop->flags = prop->flags & ~0x200001 | 0x800000;
        prop->unk00C = 0;
    }
}

/* draw the scenery that passes by; pass 0, 2 and 1 are drawn one after the other */
void sub_1F6660(int pass, int plain)
{
    int oldBlend = sub_19640();
    int oldFilter = sub_19D50();
    unsigned char old = sub_23270(1);
    int handle = sub_22AC0(0, 0, 1);
    Vec3 pos, rot;
    float eye, far, near, half, x;
    int place, count, filter, i;

    pos.x = 0.0f;
    pos.y = -4.603f;
    pos.z = 0.0f;
    rot.x = 0.0f;
    rot.y = 0.0f;
    rot.z = 0.0f;
    eye = dword_7B0CC0->unk27C.x;
    far = dword_4DCB0C - 612.23236f;
    near = far * 0.6f;
    half = far * 0.5f;
    place = sub_1EAD90(0, &x);
    count = (int)((int)(far * 2.0f) * 0.0032667336f + 1.0f);
    if (count >= 8)
        count = 8;
    sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
    sub_1C6F0((Mtx *)dword_7B0CC0->mtx208);
    if (!plain) {
        sub_19650(11);
        sub_1F2570(pass, count, place, x, eye);
        if (pass == 1) {
            sub_19650(11);
            sub_19D70(1);
        } else if (pass == 2) {
            sub_19D70(1);
            sub_19650(5);
        } else if (pass == 0) {
            sub_19D70(0);
            sub_19650(4);
        }
    } else {
        sub_19650(10);
        sub_19D70(0);
    }
    filter = sub_19D50();
    while (count) {
        int shown, shift, a, b, partsA, partsB, hiddenA, hiddenB;
        float level;
        Prop *propA, *propB;

        count--;
        if (absf(x - eye) > half) {
            shown = 4;
            shift = 8;
        } else {
            shown = dword_75BD9C | 2;
            shift = 0;
        }
        a = word_75BCEC[place];
        b = word_75BD14[place];
        propA = sceneryProp((unsigned int *)&dword_75BEEC[count], a, &pos, &rot);
        propB = sceneryProp((unsigned int *)&dword_75BF14[count], b, &pos, &rot);
        level = absf(x - eye);
        level = SCENERY_LEVEL(level, near, far);
        if (level > 0.0f) {
            sceneryLight(level, pass);
            propA->obj->model = dword_4FFD60[a].model;
            partsA = dword_75BDA0[place] << shift | shown;
            propA->obj->shownParts = partsA;
            propA->pos.x = x;
            propA->flags |= 0x100000;
            sub_A1DC0(propA);
            sub_A6530(propA);
            hiddenA = sub_A2430(propA);
            if (propA->obj->model && !hiddenA) {
                propA->unk014 = 0;
                sub_94290(propA->obj, 33);
                sub_8F950(propA->obj, pass, 0);
            }
            propB->obj->model = dword_4FFD60[b].model;
            partsB = dword_75BD40[place] << shift | shown;
            propB->obj->shownParts = partsB;
            propB->pos.x = x;
            propB->flags |= 0x100000;
            sub_A1DC0(propB);
            sub_A6530(propB);
            hiddenB = sub_A2430(propB);
            if (propB->obj->model && !hiddenB) {
                propB->unk014 = 0;
                sub_94290(propB->obj, 33);
                sub_8F950(propB->obj, pass, 0);
            }
            if (!(g_gameFlags & 0x20000200)) {
                level = absf(x - eye);
                level = SCENERY_LEVEL(level, half, near);
                if (level > 0.0f) {
                    sceneryLight(level, pass);
                    for (i = 0; i < 3; i++) {
                        if (!hiddenA)
                            sceneryThing(word_75BE70[place][i], propA, i, pass);
                        if (!hiddenB)
                            sceneryThing(word_75BDF8[place][i], propB, i, pass);
                    }
                }
            }
        }
        x -= 306.11618f;
        place = (place + 1) % 20;
    }
    sub_19D70(filter);
    sub_19650(0);
    for (i = 0; i < 8; i++) {
        {
            Prop *prop = propFromId((unsigned int *)&dword_75BEEC[i]);

            if (prop) {
                prop->flags = prop->flags & ~0x200001 | 0x800000;
                prop->unk00C = 0;
            }
        }
        {
            Prop *prop = propFromId((unsigned int *)&dword_75BF14[i]);

            if (prop) {
                prop->flags = prop->flags & ~0x200001 | 0x800000;
                prop->unk00C = 0;
            }
        }
    }
    for (i = 0; i < dword_75BFF0; i++) {
        Prop *prop = propFromId(&dword_75BD90[i]);

        if (prop) {
            prop->flags |= 0x100000;
            sub_A1DC0(prop);
            prop->unk014 = 0;
            sub_8F950(prop->obj, pass, 0);
        }
    }
    for (i = 0; i < dword_75BFF0; i++) {
        Prop *prop = propFromId(&dword_75BD90[i]);

        if (prop) {
            prop->flags |= 0x100000;
            sub_A1DC0(prop);
            prop->unk014 = 0;
            sub_8F950(prop->obj, pass, 0);
        }
    }
    sub_23270(0);
    if (pass == 1) {
        Vec3 dir;
        float lenSq;

        dir.x = -1.0f;
        dir.y = 0.0f;
        dir.z = 0.0f;
        matRotateVec(dword_7B0CC0->mtx208, &dir);
        dir.z = 0.0f;
        lenSq = dir.x * dir.x + dir.y * dir.y;
        if (lenSq > 0.0f) {
            float s = divSqrt(1.0f, lenSq);

            dir.x *= s;
            dir.y *= s;
            dir.z *= s;
        }
        sub_1ED50(-6);
        sub_19D70(1);
        sub_19650(0);
        for (i = 1; i < 3; i++) {
            float x0 = (i * MIN(0.0f, dir.x)) * 8.0f + dword_7E71C8->x0;
            float y0 = (i * MIN(0.0f, 0.0f - dir.y)) * 2.0f + dword_7E71C8->y0;
            float x1 = (i * MAX(0.0f, dir.x)) * 8.0f + dword_7E71C8->x1;
            float y1 = (i * MAX(0.0f, 0.0f - dir.y)) * 2.0f + dword_7E71C8->y1;

            sub_1FB40(x0, y0, x1, y1, 1.0f, dword_7E71C8->x0 * 16, dword_7E71C8->y0 * 16, dword_7E71C8->x1 * 16, dword_7E71C8->y1 * 16, 0x207F7F7F, 0x207F7F7F, 0x207F7F7F,
                      0x207F7F7F);
        }
    }
    sub_23270(old);
    sub_22AC0(handle, 0, 2);
    sub_19D70(oldFilter);
    sub_19650(oldBlend);
}

/* push a pair of values on a stack that grows down */
void sub_1F2AA0(Action *command)
{
    int b, *args = (int *)command->def;

    b = args[4];
    if (word_75BF10 > 0) {
        short a = args[3];
        word_75BF10--;
        word_75BC20[word_75BF10] = a;
        word_75BFD4[word_75BF10] = b;
    }
}

void sub_1F2AE0(Action *command)
{
    dword_75BD9C = command->def->unk0C != 0;
}

void sub_1EB880(Prop *prop)
{
    int i;

    for (i = 0; i < prop->obj->model->numMatrices; i++)
        sub_153240(prop->obj->mtx + i * 16);
    sub_153490(prop->obj->mtx + 16, prop->unk0D0);
    matSetPosition(prop->obj->mtx + 16, prop->unk0B4, prop->unk0B8, prop->unk0BC);
    sub_153490(prop->obj->mtx + 32, prop->unk0D0);
    sub_153490(prop->obj->mtx + 48, prop->unk0D0);
    matSetPosition(prop->obj->mtx + 48, 0.0f - prop->unk0B4, 0.0f - prop->unk0B8, 0.0f - prop->unk0BC);
    prop->flags |= 0x200000;
}

void sub_1EB9F0(Prop *prop)
{
    float m[16];
    Vec3 axis, centre;
    Vec3 *point;
    int i;

    axis.x = 0.0f;
    axis.y = 0.0f;
    axis.z = -1.0f;
    point = partPoints(prop->obj->model, 0) + 2;
    for (i = 0; i < prop->obj->model->numMatrices; i++)
        sub_153240(prop->obj->mtx + i * 16);
    sub_153440(m, prop->heading - 0.054105207f);
    matRotateVec(m, &axis);
    sub_153440(m, prop->heading);
    centre.x = point->x;
    centre.y = point->y;
    centre.z = point->z;
    matRotateVec(m, &centre);
    sub_1536E0(prop->obj->mtx + 48, prop->unk0D0, &axis, &centre);
    if (prop->health != 1.0f)
        sub_153550(prop->obj->mtx + 64, 0.0f, 0.0f - prop->health, 0.0f);
    prop->flags |= 0x200000;
}

void sub_1EBB50(Prop *prop)
{
    float m[16];
    Vec3 axis;
    Vec3 *point;
    Mover *data = prop->mover;
    int i;

    axis.x = 1.0f;
    axis.y = 0.0f;
    axis.z = 0.0f;
    point = partPoints(prop->obj->model, 0) + 2;
    for (i = 0; i < prop->obj->model->numMatrices; i++)
        sub_153240(prop->obj->mtx + i * 16);
    sub_153440(prop->obj->mtx + 16, F32(data, 0x1C));
    sub_153440(prop->obj->mtx + 32, F32(data, 0x1C));
    sub_1536E0(m, 0.0f - data->target, &axis, point);
    sub_153650(prop->obj->mtx + 32, m);
    sub_153550(m, 0.0f, 0.0f, 0.0f - F32(data, 0x50));
    sub_153650(prop->obj->mtx + 32, m);
    prop->flags |= 0x200000;
}

/* blinking lights: each part blinks a little slower than the one before it */
void sub_1EBC70(Prop *prop)
{
    int off = 0;
    float period = 1.0f;
    int i, count = 0, on = 0;

    switch (prop->modelNum) {
    case 813:
    case 814:
        count = 3;
        break;
    case 812:
        count = 2;
        on = 1;
        break;
    case 837:
    case 838:
    case 840:
        if (prop->obj->shownParts & 8)
            off = 1;
        else
            on = 1;
        count = 2;
        break;
    case 839:
    case 841:
        if (prop->obj->shownParts & 8)
            off = 1;
        count = 1;
        break;
    }
    for (i = 0; i < count; i++) {
        if ((fmod(sub_153890() / dword_4E8CEC, period * 0.5f) < period * 0.25f || on) && !off)
            prop->obj->shownParts |= 1 << i;
        else
            prop->obj->shownParts &= ~(1 << i);
        period *= 1.4f;
    }
}

/* sparks where the prop touches something, and a push away from it */
int sub_1EBDC0(Prop *prop, Contact *contact, int unused)
{
    if (prop->timer >= 0.0f && (syncRand() & 3) < (unsigned int)dword_4E7944) {
        Vec3 push;

        sub_111AE0(0, &unk_78E560, 0, &contact->pos, &contact->normal);
        push.x = ((syncRand() * 2.3283064e-10f) * 40.0f) * contact->normal.x;
        push.y = ((syncRand() * 2.3283064e-10f) * 40.0f) * contact->normal.y;
        push.z = ((syncRand() * 2.3283064e-10f) * 40.0f) * contact->normal.z;
        prop->state = 1;
        prop->unk0E0 = contact->pos.x;
        prop->hitPos.y = contact->pos.y;
        prop->hitPos.z = contact->pos.z;
        prop->unk0D4.x = push.x;
        prop->unk0D4.y = push.y;
        prop->unk0D4.z = push.z;
    }
    return 0;
}

int sub_1EBED0(int body, Contact *contact, int unused, int d)
{
    Prop *prop = sub_1656B0(body);

    if (syncRand() % (unsigned int)((prop->timer / (dword_4E8CEC / 16) + 1.0f) * (dword_4E8CEC * 5)) < (unsigned int)dword_4E7944)
        sub_1EBDC0(prop, contact, d);
    return 0;
}

void sub_1EDE40(void)
{
    int i;

    dword_500078 = dword_4E8CEC * 40;
    for (i = 0; i < 12; i++) {
        if (unk_75BF38[i].prop) {
            Prop *prop = &g_props[unk_75BF38[i].prop >> 22];
            if (prop->id != unk_75BF38[i].prop)
                unk_75BF38[i].prop = 0;
            else if (prop->modelNum != 800)
                unk_75BF38[i].time = randf() * 3.75f + i + 10.0f;
            else
                unk_75BF38[i].time = randf() * 3.75f + i + 10.0f;
        }
    }
}

static __inline int soundPlayNear(int id, Vec3 *pos, float range)
{
    SoundRequest sound;

    sub_45390(&sound);
    sound.range = range;
    sound.hasPos = 1;
    sound.id = id;
    sound.pos.x = pos->x;
    sound.pos.y = pos->y;
    sound.pos.z = pos->z;
    return sub_45820(&sound);
}

void sub_1EC250(Prop *prop)
{
    Vec3 axis;
    Vec3 *point = partPoints(prop->obj->model, 0);
    Mover *data = prop->mover;
    int i;

    axis.x = 0.0f;
    axis.y = 0.0f;
    axis.z = 1.0f;
    for (i = 0; i < prop->obj->model->numMatrices; i++)
        sub_153240(prop->obj->mtx + i * 16);
    sub_1536E0(prop->obj->mtx + 16, data->angle, &axis, point);
    prop->flags |= 0x200000;
}

int sub_1EC7A0(Prop *prop, int event)
{
    int result = 0;

    if (event == 4) {
        Chr *chr = prop->chr;
        if ((chr->def->anim94 && (int)(randf() * 2.0f + 0.5f) + 1 == 1) || sub_2273C0(11)) {
            sub_5F460(prop, chr->def->anim94, 0.0f, 1.0f);
            result = -1;
        } else {
            result = -3;
        }
    }
    return result;
}

/* hurt 'HTIP' a little every tick */
void sub_1ECA60(void)
{
    Damage hit;
    Prop *prop = sub_15BA10('HTIP');

    if (prop && prop->roomNum == 76 && dword_7B0C7C->unkF54 != 76 && dword_75BFF4) {
        sub_B91F0(&hit);
        hit.target = prop;
        hit.weapon = dword_7B0C7C->prop;
        hit.amount = 0.002f;
        prop->health -= hit.amount;
        sub_BB6C0(&hit);
        sub_2274C0(15, 0.0f);
        sub_227710(16, 0.0f);
    }
}

/* thirty upright sheets, more visible further from the camera */
void sub_1ECB00(void)
{
    Vec3 a, b, c, d;
    int i;

    if (dword_75BFF8 > 0.0f) {
        sub_1ED60(1);
        sub_19650(2);
        sub_19D70(1);
        for (i = 0; i < 30; i++) {
            float distance;
            int alpha;
            unsigned int colour, fainter;

            a.y = 4.4f;
            a.z = -3.5f;
            b.y = 4.4f;
            b.z = 3.5f;
            c.y = 0.8f;
            c.z = -3.5f;
            d.y = 0.8f;
            d.z = 3.5f;
            a.x = b.x = c.x = d.x = (i * (1.0f / 29.0f)) * 19.399994f - 454.28f;
            distance = absf(a.x - dword_7B0CC0->unk27C.x);
            alpha = (unsigned char)(((distance * 0.13333334f) * dword_75BFF8) * 31.0f);
            colour = alpha << 24 | 0x3F00;
            fainter = (alpha >> 2) << 24 | 0x3F00;
            sub_1F0F0(texGetId(0), &a, &b, &c, &d, colour, colour, fainter, fainter, 0.0f, 0.0f, 1.0f, 1.0f);
        }
    }
}

/* draw a scrolling texture into a render target and put it on the prop.
   NONMATCHING: half the height of the texture is an int in the original's loop */
void sub_1ECC70(Prop *prop)
{
    Mover *data = prop->mover;
    int *slot = (int *)objMakePartTex(prop->obj);
    int scroll = (int)data->pos;
    int oldFilter = sub_19D70(14);
    int oldIndex = sub_1ED60(2);
    int oldBlend = sub_19650(0);
    float y = (float)(256 - scroll);
    int tex = *slot;
    TexInfo *info = &g_texTable->info[tex];

    sub_1EFB0(0, (int)y, 64, 256, 0x7F000000);
    sub_1ED50(tex);
    while (y > 0.0f) {
        int height = info->unk28;

        sub_1F090(0, (int)(y - height / 2), 64, (int)y, 0, 0, info->unk24 * 16, height * 16, 0x7F7F7F7F);
        y -= info->unk28 >> 1;
    }
    sub_18950(unk_75BCE8);
    sub_1A0D0(15, 0, 0, 64, 256, 0);
    objSetTint(prop->obj, 1, -1, 10, 0);
    sub_19D70(oldFilter);
    sub_1ED60(oldIndex);
    sub_19650(oldBlend);
    *slot = unk_75BCE8;
}

void sub_1ECDE0(Prop *prop)
{
    Mover *data = prop->mover;

    switch (data->state) {
    case 1:
        data->pos = 256.0f;
        prop->flags &= ~0x4000000;
        break;
    case 0:
        data->pos = 0.0f;
        prop->flags &= ~0x4000000;
        break;
    case 2:
        data->pos += dword_4E7944;
        if (data->pos >= 256.0f) {
            data->state = 1;
            data->pos = 256.0f;
        }
        break;
    case 3:
        data->pos -= dword_4E7944;
        if (data->pos <= 0.0f) {
            data->state = 0;
            data->pos = 0.0f;
        }
        break;
    }
}

/* beep once a second while the silo opens. */
void sub_1ECF60(Prop *prop)
{
    float time = sub_1EB980();

    if (time > 0.0f && (float)floor(flt_4FFE68) > (float)floor(time)) {
        flt_4FFE68 = ((float)floor(time));
        soundPlayNear(933, &prop->pos, 20.0f);
    }
    sub_364F20();
}

void sub_1ED030(int unused, Prop *who)
{
    int busy = 0;
    int i;

    for (i = 0; i < g_numPlayers; i++)
        if (g_players[i].state == 0x100 && g_players[i].unk14F8 == 28)
            busy = 1;
    if (who && who->player && !busy && sub_1EB980() > 0.0f) {
        sub_D4B00(who->player, sub_C6100('GCAM'), 0, 2, 28, 0);
        sub_2274C0(25, 0.0f);
    }
}

void sub_1ED0D0(int a, Prop *who)
{
    if (who && who->player) {
        if (who->player->state != 0x100 && sub_246D10()) {
            sub_D4B00(who->player, sub_C6100('FCAM'), 0, 2, 29, 0);
            sub_21780(927);
            sub_2274C0(26, 0.0f);
            sub_246D20(who);
        } else {
            sub_247190((Prop *)a, who);
        }
    }
}

/* the silo starts to open */
void sub_1ED150(void)
{
    int i;
    Prop *prop = propFindByName('NUKE');

    if (prop) {
        if (prop->mover->state == 0 || prop->mover->state == 2) {
            prop->mover->speed = 0.0f;
            prop->mover->state = 1;
            prop->mover->pos = 1.2566371f;
            sub_2274C0(3, 0.0f);
            sub_227650(5, 4.0f);
        }
        for (i = 0; i < g_numPlayers; i++)
            if (g_players[i].state == 0x100 && g_players[i].unk14F8 == 28)
                sub_D4BE0(&g_players[i]);
    }
    sub_46C40(950, 1);
}

/* explode when the time is up */
void sub_1ED220(Prop *prop)
{
    float dt = 1.0f / dword_4E8CEC;

    prop->timer -= dt * dword_4E794C;
    if (prop->timer <= 0.0f) {
        Vec3 pos, dir;

        dir.x = 0.0f - bodyGet(prop->body)->unk000[4];
        dir.y = 0.0f - bodyGet(prop->body)->unk000[5];
        dir.z = 0.0f - bodyGet(prop->body)->unk000[6];
        pos.x = prop->centre.x + prop->pos.x;
        pos.y = prop->centre.y + prop->pos.y;
        pos.z = prop->centre.z + prop->pos.z;
        sub_EFBD0(10, 23, &pos, &dir, prop->unk210, prop, 0.0f, 1);
        sub_AE8E0(13, &pos, &dir, (syncRand() & 3) + 4, prop->unk218);
        propFree(prop);
    }
}

int sub_1ED630(void)
{
    Prop *prop = propFindByName('ARTR');

    if (prop) {
        Mover *data = prop->mover;
        if (absf(10.0f - data->pos) < 0.08f && absf(data->speed) < 0.1f)
            return 1;
    }
    return 0;
}

/* the props placed in the groups 'LPTP' and 'BLKC' */
void sub_1EDDB0(void)
{
    LevelSetup *level = sub_6A850(dword_79094C);
    int i, n = 0;

    for (i = 0; i < level->numProps && n < 12; i++) {
        PropSetup *setup = &level->props[i];
        if (setup->unk04 == 'LPTP' || setup->unk04 == 'BLKC') {
            unk_75BF38[n].prop = sub_6C740(setup, i, 0)->id;
            unk_75BF38[n].pos = &setup->pos;
            unk_75BF38[n].time = 0.0f;
            n++;
        }
    }
}

/* show or hide them, and let go of those that are gone */
static void sub_1EDB90(int hide)
{
    int i;

    if (hide) {
        for (i = 0; i < 12; i++) {
            Prop *prop = propFromId(&unk_75BF38[i].prop);
            if (prop)
                prop->flags |= 0x61;
        }
    } else {
        for (i = 0; i < 12; i++) {
            Prop *prop = propFromId(&unk_75BF38[i].prop);
            if (prop)
                prop->flags &= ~0x61;
        }
    }
}

void sub_1EE2E0(Prop *prop)
{
    Vec3 axis;
    Vec3 *point;
    int i;

    axis.x = 0.0f;
    axis.y = 0.0f;
    axis.z = 1.0f;
    point = partPoints(prop->obj->model, 0);
    for (i = 0; i < prop->obj->model->numMatrices; i++)
        sub_153240(prop->obj->mtx + i * 16);
    prop->flags |= 0x200000;
    sub_1536E0(prop->obj->mtx + 16, prop->unk0D0, &axis, point);
    sub_1536E0(prop->obj->mtx + 32, prop->unk0D0, &axis, partPoints(prop->obj->model, 0) + 2);
}

void sub_1EE5A0(Prop *prop)
{
    float dt;

    if (prop->state == 1) {
        dt = 1.0f / dword_4E8CEC;
        dt *= dword_4E7944;
        prop->unk0D0 += dt * 0.5f;
        if (prop->unk0D0 > 0.2f) {
            prop->state = 0;
            prop->unk0D0 = 0.2f;
        }
    } else if (prop->state == 2) {
        dt = 1.0f / dword_4E8CEC;
        dt *= dword_4E7944;
        prop->unk0D0 -= dt * 0.5f;
        if (prop->unk0D0 < 0.0f) {
            prop->state = 3;
            prop->unk0D0 = 0.0f;
        }
    }
    prop->pos.x = prop->unk0D0 + prop->unk0A8.x;
}

/* the train 'LPTR' is sent off with the props on it */
void sub_1F44C0(Action *action)
{
    Prop *prop = propFindByName('LPTR');

    if (prop && sub_234270(action)) {
        prop->mover->target = action->def->float0C - 5.46f;
        dword_500078 = 0;
        sub_1EDDB0();
        sub_1EDB90(1);
    }
}

#define SQ(x) ((x) * (x))
#define LENGTH_SQ(v) (SQ((v).x) + SQ((v).y) + SQ((v).z))
#define LENGTH(v) ((float)sqrt(LENGTH_SQ(v)))
#define ASIN(x) ((float)asin(x))

/* an angle between -180 and 180 degrees, in radians */
static __inline float angleWrap(float a)
{
    while (a <= -3.1415927f)
        a += 6.2831855f;
    while (a > 3.1415927f)
        a -= 6.2831855f;
    return a;
}

/* the gun turret of the silo: aims at a fixed place, fires one missile from each of its twelve tubes and sinks again.
   NONMATCHING: 14 instructions, 4 without registers: ebx and edi are exchanged for the point and the yaw, and the count of missiles is cleared a little later.
   The place of the tube is copied and moved in loops over the three axes: seen by the operands of the sums at 0x1F3DD7 and 0x1F3DF6 only.
   Differential test INCOMPLETE (instruction limit; no difference with seeds 1, 77 and 5303) */
void sub_1F3400(Prop *prop)
{
    Mover *data = prop->mover;
    Vec3 *point = partPoints(prop->obj->model, 0) + 2;
    Prop *aim = propFindByName('TRCP');
    Vec3 to, axis, at;
    Mtx m;
    float pitch, aimPitch, yaw, oldYaw, aimYaw, oldPitch, length;
    int i;

    to.x = -160.36f;
    to.y = 18.01f;
    to.z = 8.11f;
    axis.x = 1.0f;
    axis.y = 0.0f;
    axis.z = 0.0f;
    sub_24D260(&to);
    to.x -= prop->pos.x;
    to.y -= prop->pos.y;
    to.z -= prop->pos.z;
    aimYaw = (float)atan2(to.x, to.z);
    length = LENGTH(to);
    aimPitch = ASIN(to.y / length);
    oldPitch = pitch = data->target;
    oldYaw = yaw = data->unk1C;
    if (data->state == 0 || data->state == 1) {
        float up = angleWrap(aimPitch - pitch);
        float side = angleWrap(aimYaw - yaw);
        float step = dword_4E7944 * 0.012566371f;

        if (step > absf(up))
            pitch = aimPitch;
        else if (up > 0.0f)
            pitch += step;
        else if (up < 0.0f)
            pitch -= step;
        if (step > absf(side))
            yaw = aimYaw;
        else if (side > 0.0f)
            yaw += step;
        else if (side < 0.0f)
            yaw -= step;
        data->target = pitch;
        data->unk1C = yaw;
    } else if (data->state == 2) {
        float step = dword_4E7944 * 0.00087266468f;

        aimPitch = 0.0f;
        if (step > absf(pitch))
            pitch = 0.0f;
        else if (pitch > 0.0f)
            pitch -= step;
        data->target = pitch;
        if (pitch <= 0.0f)
            data->state = 3;
    }
    sub_153440(prop->obj->mtx + 16, yaw);
    sub_153440(prop->obj->mtx + 32, yaw);
    sub_1536E0(&m, 0.0f - pitch, &axis, point);
    sub_153650(prop->obj->mtx + 32, &m);
    sub_153550(&m, 0.0f, 0.0f, 0.0f - data->unk50);
    sub_153650(prop->obj->mtx + 32, &m);
    if (pitch != oldPitch) {
        if (prop->sound22C < 0)
            prop->sound22C = soundPlayAt(943, &prop->pos);
    } else if (prop->sound22C >= 0) {
        sub_45460(prop->sound22C);
        prop->sound22C = -1;
    }
    if (yaw != oldYaw) {
        if (prop->sound228 < 0)
            prop->sound228 = soundPlayAt(942, &prop->pos);
    } else if (prop->sound228 >= 0) {
        sub_45460(prop->sound228);
        prop->sound228 = -1;
    }
    if (pitch == aimPitch && yaw == aimYaw && (data->state == 0 || data->state == 1)) {
        /* it waits until nothing stands in front of it: the middle and the four corners */
        Vec3 *tube = partPoints(prop->obj->model, 0);
        Vec3 from, dir, side, up, hit;
        Prop *block;

        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 1.0f;
        side.x = 0.6f;
        side.y = 0.0f;
        side.z = 0.0f;
        up.x = 0.0f;
        up.y = 0.4f;
        up.z = 0.0f;
        hit.x = 0.0f;
        hit.y = 0.0f;
        hit.z = 0.0f;
        matRotateVec(prop->obj->mtx + 32, &dir);
        from.x = tube->x;
        from.y = tube->y;
        from.z = tube->z;
        vecAdd(&from, &from, &prop->pos);
        block = sub_88C60(prop->roomNum, &from, &dir, 1, &hit, 0, 0, -4, 0, 0);
        if (!block) {
            matRotateVec(prop->obj->mtx + 32, &side);
            matRotateVec(prop->obj->mtx + 32, &up);
            from.x += side.x;
            from.y += side.y;
            from.z += side.z;
            from.x += up.x;
            from.y += up.y;
            from.z += up.z;
            block = sub_88C60(prop->roomNum, &from, &dir, 1, &hit, 0, 0, -4, 0, 0);
            if (!block) {
                from.x -= side.x * 2.0f;
                from.y -= side.y * 2.0f;
                from.z -= side.z * 2.0f;
                block = sub_88C60(prop->roomNum, &from, &dir, 1, &hit, 0, 0, -4, 0, 0);
                if (!block) {
                    from.x -= up.x * 2.0f;
                    from.y -= up.y * 2.0f;
                    from.z -= up.z * 2.0f;
                    block = sub_88C60(prop->roomNum, &from, &dir, 1, &hit, 0, 0, -4, 0, 0);
                    if (!block) {
                        from.x += side.x * 2.0f;
                        from.y += side.y * 2.0f;
                        from.z += side.z * 2.0f;
                        block = sub_88C60(prop->roomNum, &from, &dir, 1, &hit, 0, 0, -4, 0, 0);
                    }
                }
            }
        }
        if (!block)
            data->pos += (1.0f / dword_4E8CEC) * dword_4E7944;
        else
            data->pos = 0.0f;
        if (data->pos >= 0.3f)
            data->state = 1;
    } else {
        data->pos = 0.0f;
    }
    if (data->unk50 > 0.0f)
        data->unk50 *= 0.952381f;
    if (data->state == 1 && data->pos != 0.0f) {
        Vec3 right;
        int fired;

        right.x = 1.0f;
        right.y = 0.0f;
        right.z = 0.0f;
        data->unk14 += (1.0f / dword_4E8CEC) * dword_4E7944;
        matRotateVec(prop->obj->mtx + 32, &right);
        for (i = 0, fired = 0; i < 12; i++) {
            int bit = 1 << i;

            if (data->unkC8 & bit) {
                fired++;
            } else if (!(syncRand() % 12) && !(data->unk14 < 0.5f)) {
                Vec3 *tube = partPoints(prop->obj->model, (i + 2) >> 16) + ((i + 2) & 0xFFFF) * 2;
                struct Projectile *shot;
                int k;

                for (k = 0; k < 3; k++)
                    (&at.x)[k] = (&tube->x)[k];
                matTransformPoint(prop->obj->mtx + 32, &at);
                for (k = 0; k < 3; k++)
                    (&at.x)[k] += (&prop->pos.x)[k];
                shot = sub_EA9C0(39, &at, &to, 1.0f, prop, 0, 6, 0, prop->roomNum, 0, -1, 0.0f);
                soundPlayAt(3176, &at);
                if (shot && aim) {
                    shot->goal = aim;
                    shot->flags |= 0x2000;
                    if ((int)popCount(data->unkC8) > 2)
                        shot->flags &= ~0x400000;
                }
                data->unkC8 |= bit;
                data->unk14 = 0.0f;
                data->unk50 = 0.1f;
            }
        }
        if (fired == 12) {
            data->state = 2;
            data->unkC8 = 0;
            prop->flags018 |= 2;
            return;
        }
    }
    prop->flags018 |= 2;
}


/* the arm of the missile's cradle: turns the parts, places its effects and the prop 'NKAM' in its middle */
void sub_1F2C40(Prop *prop)
{
    Mover *data = prop->mover;
    Prop *middle = propFindByName('NKAM');
    Vec3 axis, pos, dir, beam, joint;
    Vec3 *point, *base;
    Mtx m, turn;
    Vec3 centre;
    float angle, length;
    int i;

    axis.x = 0.0f;
    axis.y = 0.0f;
    axis.z = 1.0f;
    pos.x = 0.5f;
    pos.y = 1.86f;
    pos.z = 0.0f;
    dir.x = -1.0f;
    dir.y = 0.0f;
    dir.z = 0.0f;
    beam.x = 10.0f;
    beam.y = 1.86f;
    beam.z = 0.0f;
    for (i = 0; i < prop->obj->model->numMatrices; i++)
        sub_153240(prop->obj->mtx + i * 16);
    point = partPoints(prop->obj->model, 1);
    if (data->state != 1) {
        sub_1536E0(prop->obj->mtx + 32, MIN(data->pos * 30.0f, 1.2566371f), &axis, point);
        sub_1536E0(prop->obj->mtx + 16, MIN(data->pos * 30.0f, 1.2566371f), &axis, point);
        sub_1536E0(prop->obj->mtx + 48, MIN(data->pos * 30.0f, 1.2566371f), &axis, point);
    } else {
        sub_1536E0(prop->obj->mtx + 32, data->pos, &axis, point);
        sub_1536E0(prop->obj->mtx + 16, data->pos, &axis, point);
        sub_1536E0(prop->obj->mtx + 48, data->pos, &axis, point);
    }
    if (data->state == 4) {
        Vec3 slide;

        slide.x = 10.0f;
        slide.y = 0.0f;
        slide.z = 0.0f;
        matRotateVec(prop->obj->mtx + 32, &slide);
        sub_153550(&m, slide.x * data->unk1C, slide.y * data->unk1C, slide.z * data->unk1C);
        sub_153650(&m, prop->obj->mtx + 32);
        sub_1531D0(prop->obj->mtx + 32, &m);
    }
    matTransformPoint(prop->obj->mtx + 32, &pos);
    pos.x = 0.0f - pos.x;
    pos.x += prop->pos.x;
    pos.y += prop->pos.y;
    pos.z += prop->pos.z;
    matRotateVec(prop->obj->mtx + 32, &dir);
    dir.x = 0.0f - dir.x;
    emitterSetPos(dword_78DF5C, &pos);
    sub_10EB10(dword_78DF5C, data->pos, data->pos);
    emitterSetRot(dword_78DF5C, &dir);
    if (data->pos > 0.50265485f && data->pos < 0.75398225f && data->state != 4) {
        matTransformPoint(prop->obj->mtx + 32, &beam);
    beam.x = 0.0f - beam.x;
    beam.x += prop->pos.x;
    beam.y += prop->pos.y;
    beam.z += prop->pos.z;
        emitterSetPos(dword_78E464, &beam);
        emitterSetRot(dword_78E464, &dir);
        sub_10EB90(dword_78E464, 0.5f - absf((data->pos - 0.50265485f) * 3.9788735f - 0.5f));
        emitterEnable(dword_78E464);
    } else {
        emitterDisable(dword_78E464);
    }
    if (data->state == 4) {
        sub_10EB10(dword_78F14C, 5.0265484f, 5.0265484f);
        emitterSetPos(dword_78F14C, &pos);
        emitterSetRot(dword_78F14C, &dir);
        emitterDisable(dword_78DF5C);
        emitterEnable(dword_78F14C);
    } else {
        emitterSetPos(dword_78DF5C, &pos);
        sub_10EB10(dword_78DF5C, data->pos, data->pos);
        emitterSetRot(dword_78DF5C, &dir);
        emitterDisable(dword_78F14C);
        emitterEnable(dword_78DF5C);
    }
    point = partPoints(prop->obj->model, 1) + 2;
    joint.x = point->x;
    joint.y = point->y;
    joint.z = point->z;
    matTransformPoint(prop->obj->mtx + 16, &joint);
    base = partPoints(prop->obj->model, 0);
    joint.x -= base->x;
    joint.y -= base->y;
    joint.z -= base->z;
    length = LENGTH(joint);
    angle = -ASIN(joint.y / length);
    joint.x *= 0.5f;
    joint.y *= 0.5f;
    joint.z *= 0.5f;
    centre.x = base->x + joint.x;
    centre.y = base->y + joint.y;
    centre.z = base->z + joint.z;
    centre.x = 0.0f - centre.x;
    centre.x += prop->pos.x;
    centre.y += prop->pos.y;
    centre.z += prop->pos.z;
    middle->pos.y = centre.y;
    middle->pos.x = centre.x;
    middle->pos.z = centre.z;
    middle->unk0B4 = joint.x;
    middle->unk0B8 = joint.y;
    middle->unk0BC = joint.z;
    middle->unk0D0 = angle;
    if (data->pos > 0.62831855f) {
        sub_1536E0(&turn, ((data->pos - 0.62831855f) * 1.5915494f) * -0.62831855f, &axis, partPoints(prop->obj->model, 1) + 2);
        sub_153650(prop->obj->mtx + 48, &turn);
    }
    prop->flags |= 0x200000;
}

/* where something stands on a moving prop */
typedef struct Rider {
    int   id;                   /* a path node, or the name of a prop */
    float x, y;
} Rider;
extern Rider unk_4FFE80[18], unk_4FFF58[12], unk_4FFFE8[12];

/* the lift 'ARTR': speeds up and slows down at the ends, and takes its nodes and props along */
void sub_1ED7C0(Prop *prop)
{
    Mover *data = prop->mover;
    int i;

    for (i = 0; i < dword_4E7944; i++) {
        float old = data->speed;
        float rate = 1.0f / data->state;
        float step = 1.0f / data->state;

        if (data->speed > 1.7f)
            data->speed = 1.7f;
        else if (data->speed < -0.5f)
            data->speed = -0.5f;
        else if (data->pos > data->target)
            data->speed -= (1.0f / dword_4E8CEC) * (rate * 0.3f);
        else if (data->target > data->pos)
            data->speed += (1.0f / dword_4E8CEC) * (rate * 0.8f);
        if (data->speed > 0.0f && data->pos + step > data->target || data->speed < 0.0f && data->target > data->pos - step)
            data->speed *= 0.96f;
        if (absf(data->speed) < 0.01f && absf(data->target - data->pos) < 0.001f) {
            data->speed = 0.0f;
            data->pos = data->target;
        } else if (data->speed < 0.0f && old > 0.0f || data->speed > 0.0f && old < 0.0f) {
            data->state = MIN(data->state + 1, 5);
        }
        data->pos += (1.0f / dword_4E8CEC) * data->speed;
    }
    prop->pos.x = data->pos * 30.0f - 565.9f;
    if (dword_7B0CC0 && absf(prop->pos.x - dword_7B0CC0->unk27C.x) > 400.0f)
        prop->flags &= ~1;
    else
        prop->flags |= 1;
    for (i = 0; i < 18; i++) {
        PathNode *node = sub_9CCA0(unk_4FFE80[i].id);

        node->pos.x = prop->pos.x + unk_4FFE80[i].x + 6.8f;
        node->pos.y = unk_4FFE80[i].y;
        if (i < 12)
            node->room = 37;
        else
            node->room = 68;
    }
    for (i = 0; i < 12; i++) {
        Prop *rider = propFindByName(unk_4FFF58[i].id);

        if (rider) {
            rider->pos.x = prop->pos.x + unk_4FFF58[i].x + 21.2f;
            rider->pos.y = unk_4FFF58[i].y;
            rider->flags |= 0x40020000;
            rider->roomNum = 213;
        }
    }
    if (dword_4E7944)
        prop->flags018 |= 2;
}

/* the props on the train 'LPTR' go along with it, and blow up when their time has come */
void sub_1EDEF0(void)
{
    float dt = (1.0f / dword_4E8CEC) * dword_4E794C;
    Prop *train = propFindByName('LPTR');
    Mtx m;
    Vec3 pos;
    int i;

    if (!train)
        return;
    sub_A14B0(&m, train, 1, 0);
    for (i = 0; i < 12; i++) {
        Prop *prop = propFromId(&unk_75BF38[i].prop);

        if (prop && (prop->flags & 1)) {
            sub_9FBE0(prop);
            prop->roomNum = prop->rooms[0];
            prop->rooms[prop->numRooms] = 213;
            prop->numRooms++;
            if (prop->modelNum == 842) {
                if (!prop->data && prop->body) {
                    pos.x = unk_75BF38[i].pos->x;
                    pos.y = unk_75BF38[i].pos->y;
                    pos.z = unk_75BF38[i].pos->z;
                    matTransformPoint(&m, &pos);
                    prop->pos.x = pos.x;
                    prop->pos.y = pos.y;
                    prop->pos.z = pos.z;
                    pos.x += prop->centre.x;
                    pos.y += prop->centre.y;
                    pos.z += prop->centre.z;
                    sub_167CA0(prop->body, &pos.x);
                    if (dword_500078 && unk_75BF38[i].time > 0.0f) {
                        unk_75BF38[i].time -= dt;
                        if (unk_75BF38[i].time <= 0.0f) {
                            sub_BCD80(prop, 0, 0.0f, 90.0f, -30.0f, 40.0f, 1.0f, 10.0f, 4);
                            unk_75BF38[i].time = 0.0f;
                        }
                    }
                }
            } else if (prop->modelNum == 800) {
                if (!prop->body) {
                    prop->pos.x = unk_75BF38[i].pos->x;
                    prop->pos.y = unk_75BF38[i].pos->y;
                    prop->pos.z = unk_75BF38[i].pos->z;
                    matTransformPoint(&m, &prop->pos);
                    if (dword_500078 && unk_75BF38[i].time > 0.0f) {
                        unk_75BF38[i].time -= dt;
                        if (unk_75BF38[i].time <= 0.0f) {
                            unk_75BF38[i].time = 0.0f;
                            sub_AE4F0(prop, 0);
                        }
                    }
                }
            } else {
                if (prop->body) {
                    if (sub_1679A0(prop->body)) {
                        pos.x = unk_75BF38[i].pos->x;
                        pos.y = unk_75BF38[i].pos->y;
                        pos.z = unk_75BF38[i].pos->z;
                        matTransformPoint(&m, &pos);
                        prop->pos.x = pos.x;
                        prop->pos.y = pos.y;
                        prop->pos.z = pos.z;
                        pos.x += prop->centre.x;
                        pos.y += prop->centre.y;
                        pos.z += prop->centre.z;
                        sub_167CA0(prop->body, &pos.x);
                    }
                } else {
                    prop->pos.x = unk_75BF38[i].pos->x;
                    prop->pos.y = unk_75BF38[i].pos->y;
                    prop->pos.z = unk_75BF38[i].pos->z;
                    matTransformPoint(&m, &prop->pos);
                }
                if (dword_500078 && unk_75BF38[i].time > 0.0f) {
                    unk_75BF38[i].time -= dt;
                    if (unk_75BF38[i].time <= 0.0f) {
                        sub_BCD80(prop, 0, 0.0f, 90.0f, -30.0f, 40.0f, 10.0f, 15.0f, 23);
                        unk_75BF38[i].time = 0.0f;
                    }
                }
            }
        }
    }
}

/* a character that rides along, with its gun */
static __inline void riderShow(int name)
{
    Prop *prop = sub_15BA10(name);

    if (prop) {
        Chr *chr = prop->chr;

        prop->room |= 1;
        prop->flags |= 0x200000;
        prop->roomNum = 97;
        chr->unkB3C = 0.0f;
        if (chr->gun[1].prop) {
            chr->gun[1].prop->room |= 1;
            chr->gun[1].prop->flags |= 0x200000;
            chr->gun[1].prop->roomNum = 97;
        }
    }
}

/* the train 'LPTR' */
void sub_1F4520(Prop *prop)
{
    Mover *data = prop->mover;
    Prop *other;
    int i;

    if (data->speed > 1.0f)
        data->speed = 1.0f;
    else if (data->speed < -0.5f)
        data->speed = -0.5f;
    else if (data->pos > data->target)
        data->speed -= (1.0f / dword_4E8CEC) * dword_4E7944 * 0.1f;
    else if (data->target > data->pos)
        data->speed += (1.0f / dword_4E8CEC) * dword_4E7944 * 0.7f;
    if (data->speed > 0.0f && data->pos > data->target || data->speed < 0.0f && data->target > data->pos)
        data->speed *= 0.98f;
    if (absf(data->speed) < 0.01f && absf(data->target - data->pos) < 0.001f) {
        data->speed = 0.0f;
        data->pos = data->target;
    }
    data->pos += (1.0f / dword_4E8CEC) * dword_4E7944 * data->speed;
    prop->pos.x = data->pos * 30.0f;
    other = propFindByName('FLWG');
    if (other) {
        other->pos.x = prop->pos.x - 230.5224f;
        other->flags |= 0x40000000;
    }
    if (dword_500078 >= 0) {
        dword_500078 = MAX(dword_500078 - dword_4E7944, 0);
        sub_1EDEF0();
    }
    for (i = 0; i < 12; i++) {
        float x = unk_4FFFE8[i].x + prop->pos.x - 265.4f;

        sub_9CCA0(unk_4FFFE8[i].id)->pos.x = x;
        sub_9CCA0(unk_4FFFE8[i].id)->room = 97;
        sub_9CCA0(unk_4FFFE8[i].id)->pos.y = -2.0f;
    }
    sub_9CCA0(1547)->pos.y = 4.0f;
    sub_9CCA0(1548)->pos.y = 4.0f;
    sub_9CCA0(1567)->pos.y = 4.0f;
    sub_9CCA0(1568)->pos.y = 4.0f;
    riderShow('ARF2');
    riderShow('ARB2');
    if (dword_4E7944)
        prop->flags018 |= 2;
}

/* a prop of the scenery on the first side or the second; 778 is something else */
static void sub_1EB110(Prop *prop)
{
    int i;

    prop->flags = prop->flags & ~0x141 | 0x40020420;
    prop->roomNum = 213;
    prop->rooms[0] = 213;
    prop->numRooms = 1;
    prop->unk032 = 1;
    if (prop->modelNum == 778) {
        dword_75BDF0 = prop->id;
        return;
    }
    for (i = 0; i < 10; i++) {
        if (dword_4FFD60[i].unk00 == prop->modelNum) {
            dword_4FFD60[i].model = prop->obj->model;
            if (i >= 8)
                dword_75BF14[i - 8] = prop->id;
            else
                dword_75BEEC[i] = prop->id;
            return;
        }
    }
}

/* what stands on the scenery */
static void sub_1EB1A0(Prop *prop)
{
    int i;

    prop->flags = prop->flags & ~0x141 | 0x40020420;
    prop->roomNum = 213;
    prop->rooms[0] = 213;
    prop->numRooms = 1;
    prop->unk032 = 1;
    for (i = 0; i < 10; i++) {
        if (dword_4FFE00[i].model == prop->modelNum) {
            dword_4FFE00[i].id = prop->id;
            return;
        }
    }
}

/* sets up the prop of model 886: two effects on it and its health on the screen */
static void sub_1EEA30(Prop *prop)
{
    Vec3 down, up, pos;
    int move;

    down.x = 0.0f;
    down.y = -1.0f;
    down.z = 0.0f;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    pos.x = -571.2f;
    pos.y = 3.98f;
    pos.z = 0.0f;
    memset(&unk_78F000, 0, sizeof(unk_78F000));
    unk_78F000.unk4C = 0;
    unk_78F000.pos.x = -576.2f;
    unk_78F000.pos.y = 7.5f;
    unk_78F000.pos.z = 0.0f;
    unk_78F000.prop = prop;
    prop->heading = 90.0f;
    prop->unk0C4 = 90.0f;
    unk_78F000.speed.x = dword_500084;
    unk_78F000.speed.y = 0.0f;
    prop->unk0C0 = dword_75C008;
    sub_378530((int *)&unk_78F000.emitter, 32, &unk_78F000.pos, &down, 0, 0x1000, 0, 1.0f, 0.75f, 0.75f, 0);
    emitterSetLength(unk_78F000.emitter, 3.4028235e38f);
    move = sub_378400((void (*)(void))sub_1EE9E0, 1);
    sub_378530((int *)&dword_78DF50, 7, &pos, &up, 0, 0x1000, move, 2.0f, 3.0f, 3.0f, 0);
    prop->maxHealth = dword_500080;
    prop->health = dword_500080;
    if (!prop->unk268) {
        prop->unk268 = messageAlloc();
        sub_12C830(prop->unk268, prop);
    }
}

/* Prop.data of model 801 */
typedef struct Turner { float unk00, angle; int unk08; } Turner;

static __inline int inCut(void)
{
    return dword_7B0C7C && (dword_7B0C7C->unk1568 == 14 || dword_7B0C7C->unk1568 == 15);
}

/* a prop of the level was made: its handlers, health and state, by its model */
void sub_1F4E00(Prop *prop, PropSetup *setup)
{
    Mover *data;

    switch (prop->modelNum) {
    case 750:
        sub_246EB0(prop);
        prop->flags |= 4;
        sub_A5CE0(prop, 3, sub_247640);
        sub_A5CE0(prop, 0, sub_1ED0D0);
        sub_A5CE0(prop, 2, sub_246F50);
        break;
    case 768:
    case 769:
    case 770:
    case 771:
    case 772:
    case 773:
    case 774:
    case 775:
    case 776:
    case 777:
    case 778:
        sub_1EB110(prop);
        break;
    case 784:
    case 785:
    case 786:
    case 787:
    case 788:
    case 789:
    case 790:
    case 791:
    case 792:
    case 793:
        sub_1EB1A0(prop);
        break;
    case 782:
    case 783:
        prop->flags |= 0x40000000;
        prop->roomNum = 0;
        dword_75BD90[dword_75BFF0] = prop->id;
        dword_75BFF0++;
        break;
    case 749:
        data = prop->mover;
        data->state = 5;
        data->pos = 0.0f;
        data->speed = 0.0f;
        data->target = 0.0f;
        data->unk1C = 0.0f;
        sub_966E0(prop->obj, 1, 0.0f);
        sub_A5CE0(prop, 3, sub_1EB4F0);
        sub_A5CE0(prop, 2, sub_1F2C40);
        prop->flags |= 0x4000000;
        emitterSetBounds(dword_78DF5C, prop->roomNum, 0);
        break;
    case 809:
        sub_966E0(prop->obj, 1, 0.0f);
        sub_A5CE0(prop, 2, sub_1EB880);
        break;
    case 810:
    case 811:
        sub_966E0(prop->obj, 1, 0.0f);
        break;
    case 820:
        prop->flags |= 0x10;
        prop->health = 1.0f;
        sub_366000(prop, dword_4FFB98, 10);
        prop->obj->shownParts |= 1;
        break;
    case 802:
        prop->obj->shownParts = 1;
        break;
    case 826:
        prop->obj->shownParts = 1;
        break;
    case 812:
    case 813:
        sub_A5CE0(prop, 4, sub_1EBC70);
        /* and on */
    case 817:
    case 818:
    case 819:
        prop->flags |= 0x10;
        prop->unk0D0 = 0.0f;
        prop->health = 1.0f;
        sub_9E720(prop, sub_1EB340);
        if (prop->modelNum == 813) {
            sub_1ECF10();
            sub_A5CE0(prop, 4, sub_1ECF60);
            sub_A5CE0(prop, 8, sub_1EE6B0);
            sub_18680(64, 32, &dword_50007C);
        }
        break;
    case 828:
        data = prop->mover;
        data->state = 4;
        data->pos = 0.0f;
        if (byte_7DE455 == 10 && g_numPlayers > 1)
            data->unkC8 = 2047;
        else
            data->unkC8 = 0;
        data->unkFC = -1;
        data->target = 0.0f;
        data->unk1C = 0.0f;
        data->unk14 = 0.0f;
        data->unk50 = 0.0f;
        sub_966E0(prop->obj, 1, 0.0f);
        sub_A5CE0(prop, 3, sub_1F3400);
        sub_A5CE0(prop, 2, sub_1EBB50);
        prop->flags |= 0x4000000;
        break;
    case 816:
        data = prop->mover;
        data->state = 1;
        prop->flags |= 0x4000000;
        data->unkC8 = 0;
        data->pos = 0.0f;
        sub_A5CE0(prop, 3, sub_1ECDE0);
        sub_A5CE0(prop, 8, sub_1ECC70);
        break;
    case 796:
        data = prop->mover;
        data->pos = 0.0f;
        data->target = 0.0f;
        prop->flags |= 0x40000000;
        prop->roomNum = 213;
        sub_A5CE0(prop, 3, sub_1F4520);
        dword_500078 = -1;
        prop->obj->shownParts = 0;
        break;
    case 881:
        sub_A5CE0(prop, 3, sub_1ECE80);
        break;
    case 797:
        data = prop->mover;
        prop->flags |= 0x40000000;
        prop->roomNum = 213;
        prop->obj->shownParts = 0;
        sub_A5CE0(prop, 3, sub_1ED7C0);
        if (data)
            data->state = 1;
        break;
    case 799:
        prop->body = sub_16C170(prop, 1);
        sub_172760(prop->body, prop, 3, -1, 0x600C80);
        prop->flags |= 0x10;
        sub_9E720(prop, sub_1ED340);
        sub_A5CE0(prop, 7, 0);
        break;
    case 830:
        prop->flags |= 0x14;
        prop->body = sub_16C170(prop, 1);
        sub_172760(prop->body, prop, 1, -1, 0xC80);
        sub_9E720(prop, sub_ABF70);
        prop->maxHealth = 2.0f;
        prop->health = 2.0f;
        break;
    case 842:
        prop->flags |= 0x70;
        prop->body = sub_16C170(prop, 1);
        sub_172760(prop->body, prop, 2, -1, 0x200D00);
        sub_9E720(prop, sub_ABF70);
        sub_A5CE0(prop, 1, sub_ABB50);
        prop->flags09C |= 0x1000000;
        break;
    case 886:
        if (!inCut()) {
            prop->flags |= 0x40000070;
            prop->rooms[0] = 213;
            prop->roomNum = 213;
            prop->state = 0;
            sub_1EEA30(prop);
            prop->unk032 = 2;
            sub_A5CE0(prop, 3, sub_1EEBD0);
            sub_9E720(prop, sub_1EF840);
        } else {
            memset(&unk_78F000, 0, sizeof(unk_78F000));
            unk_78F000.pos.x = -433.44f;
            unk_78F000.pos.y = 2.56f;
            unk_78F000.pos.z = 0.0f;
            prop->unk0B8 = 0.0f;
            prop->roomNum = 213;
            prop->rooms[0] = 213;
            prop->numRooms = 1;
            prop->flags |= 0x40020000;
            prop->state = 0;
            emitterHandleInit(&unk_78F000.emitter);
            sub_A5CE0(prop, 3, sub_1EFBA0);
        }
        break;
    case 814:
        prop->unk0D0 = 0.0f;
        prop->health = 1.0f;
        sub_A5CE0(prop, 4, sub_1EBC70);
        break;
    case 804:
        prop->obj->shownParts = 1;
        break;
    case 801:
        if (g_gameFlags & 0x40) {
            Turner *turner;

            prop->data = sub_A59F0((int)prop, (int)setup, sizeof(Turner));
            prop->unk032 = 2;
            memset(prop->data, 0, sizeof(Turner));
            turner = prop->data;
            turner->unk08 = 0;
            turner->unk00 = 0.0f;
            turner->angle = prop->unk0C8;
        }
        break;
    case 837:
    case 838:
    case 839:
    case 840:
    case 841:
        prop->obj->shownParts = 4;
        prop->health = 0.5f;
        prop->maxHealth = 0.5f;
        prop->flags |= 0x10;
        prop->flags09C |= 0x9000018;
        sub_A5CE0(prop, 4, sub_1EBC70);
        sub_9E720(prop, sub_1F41E0);
        break;
    case 834:
    case 857:
    case 858:
    case 861:
    case 862:
    case 863:
        prop->flags |= 0x10;
        prop->maxHealth = 1.0f;
        prop->health = 1.0f;
        prop->flags09C |= 0x1000000;
        break;
    case 901:
        prop->flags |= 0x10;
        prop->maxHealth = 1000.0f;
        prop->health = 1000.0f;
        prop->unk1DC = 0.0f;
        break;
    case 859:
    case 860:
    case 864:
        prop->flags |= 0x10;
        prop->maxHealth = 10.0f;
        prop->health = 10.0f;
        prop->flags09C |= 0x20;
        break;
    case 890:
        prop->obj->shownParts = 3;
        prop->maxHealth = 6.0f;
        prop->health = 6.0f;
        prop->unk1DC = 3.0f;
        prop->flags09C |= 0x40;
        if (setup->unk04 == 'BLKC') {
            prop->flags &= ~0x10;
        } else {
            prop->flags |= 0x10;
            if (setup->unk04 == 'BLKH') {
                sub_9E720(prop, sub_1F0F30);
                prop->maxHealth = 8.0f;
                prop->health = 8.0f;
                prop->unk1DC = 5.0f;
            } else {
                sub_9E720(prop, sub_BD650);
            }
        }
        break;
    case 894:
        prop->obj->shownParts = 3;
        prop->maxHealth = 3.0f;
        prop->health = 3.0f;
        prop->unk1DC = 1.5f;
        prop->flags09C |= 0x40;
        sub_9E720(prop, sub_BD650);
        if (setup->unk04 == 'BLKC')
            prop->flags &= ~0x10;
        else
            prop->flags |= 0x10;
        break;
    case 895:
        prop->obj->shownParts = 3;
        prop->flags |= 0x10;
        prop->maxHealth = 15.0f;
        prop->health = 15.0f;
        sub_9E720(prop, sub_1F0850);
        break;
    case 779:
        prop->roomNum = 213;
        prop->flags |= 0x40000000;
        break;
    case 896:
        prop->obj->shownParts = 3;
        prop->flags |= 0x10;
        prop->maxHealth = 2.0f;
        prop->health = 2.0f;
        sub_9E720(prop, sub_1F0700);
        break;
    case 800:
        data = prop->mover;
        prop->flags |= 0x10;
        prop->obj->shownParts = 1;
        prop->maxHealth = 15.0f;
        prop->health = 15.0f;
        prop->unk1DC = 9.0f;
        sub_9E720(prop, sub_AE790);
        data->pos = 0.05f;
        data->speed = 0.0f;
        data->state = 15;
        data->unkC8 = sub_1838B0(prop, 7, 0, 32, 10);
        break;
    case 829:
        prop->flags |= 0x10;
        prop->maxHealth = 3.0f;
        prop->health = 3.0f;
        prop->flags09C |= 0x42;
        break;
    case 831:
    case 898:
        prop->flags |= 0x10;
        prop->maxHealth = 3.5f;
        prop->health = 3.5f;
        prop->flags09C |= 0x42;
        break;
    case 836:
    case 868:
        prop->flags |= 0x10;
        prop->maxHealth = 2.5f;
        prop->health = 2.5f;
        prop->flags09C |= 0x42;
        break;
    case 854:
        prop->flags |= 0x10;
        prop->maxHealth = 0.0f;
        prop->health = 0.0f;
        break;
    case 885:
        sub_A5CE0(prop, 4, sub_1EE2A0);
        sub_A5CE0(prop, 2, sub_1EE2E0);
        break;
    case 903:
        data = prop->mover;
        sub_A5CE0(prop, 0, sub_1F08C0);
        prop->flags |= 4;
        data->unkA4 = 10.0f;
        break;
    case 904:
        sub_A5CE0(prop, 0, sub_1F0A60);
        sub_A5CE0(prop, 3, sub_1F0AB0);
        sub_A5CE0(prop, 2, sub_1F0E10);
        prop->flags |= 4;
        break;
    case 851:
        sub_A5CE0(prop, 3, sub_1EE580);
        break;
    case 805:
        sub_A5CE0(prop, 0, sub_1EE680);
        sub_A5CE0(prop, 3, sub_1EE5A0);
        prop->flags |= 4;
        break;
    case 833:
        data = prop->mover;
        prop->flags |= 0x10;
        prop->maxHealth = 15.0f;
        prop->health = 15.0f;
        prop->unk1DC = 9.0f;
        sub_9E720(prop, sub_AD910);
        data->pos = 0.05f;
        data->speed = 0.0f;
        data->state = 20;
        data->unkC8 = 0;
        break;
    case 910:
        sub_A5CE0(prop, 3, sub_1F0F40);
        break;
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

/* the camera shows the missile, which is stopped */
static void sub_1EB1F0(Prop *nuke)
{
    nuke->mover->state = 4;
    sub_CEED0(sub_C6100('NMVW'), 10.0f);
    sub_46D80(950, 0.0f, 1.0f, 1.0f, 0, 1);
}

/* the missile is hit by a player: ten splinters */
void sub_1EB340(Damage *hit)
{
    Prop *nuke = propFindByName('NUKE');
    int i;

    if (nuke && hit->weapon && hit->weapon->kind == 8 && hit->weapon->chr && hit->weapon->chr->index < g_numPlayers &&
        nuke->mover->state == 0) {
        if (hit->position) {
            for (i = 0; i < 10; i++) {
                Vec3 pos;
                float length = syncRand() * (1.0f / 4294967296.0f) + 1.0f;
                float s;

                pos.x = (randomFloat() - 0.5f) * 2.0f;
                pos.y = (randomFloat() - 0.5f) * 2.0f;
                pos.z = (randomFloat() - 0.5f) * 2.0f;
                s = 1.0f / length;
                pos.x *= s;
                pos.y *= s;
                pos.z *= s;
                pos.x += hit->position->x;
                pos.y += hit->position->y;
                pos.z += hit->position->z;
                sub_12B840(hit->position, &pos, 0.4f);
            }
        }
        sub_1EB1F0(nuke);
    }
}

/* the missile: speed is a turn towards the open or the closed place */
void sub_1EB4F0(Prop *prop)
{
    float volume = -1.0f;
    Mover *data = prop->mover;
    Prop *other = propFindByName('NKAM');

    switch (data->state) {
    case 0:
        if (data->pos >= 1.2561371f)
            data->speed -= 0.00001f;
        else
            data->speed += 0.00001f;
        if (data->speed > 0.0001f)
            data->speed = 0.0001f;
        if (data->speed <= 0.0f) {
            data->speed = 0.0f;
            sub_1EB1F0(prop);
        }
        volume = data->speed * 10000.0f;
        break;
    case 1:
        if (data->pos <= 0.00049999997f)
            data->speed += 0.00001f;
        else
            data->speed -= 0.00005f;
        if (data->speed < -0.00049999997f)
            data->speed = -0.00049999997f;
        if (data->speed >= 0.0f) {
            data->speed = 0.0f;
            data->pos = 0.0f;
            data->state = 5;
        }
        volume = data->speed * -2000.0001f;
        break;
    case 2:
        data->target += 0.00050000002f;
        if (data->target >= 1.0471976f) {
            data->target = 1.0471976f;
            data->state = 0;
        }
        break;
    case 3:
        data->target -= 0.00050000002f;
        if (data->target <= 0.0f) {
            data->target = 0.0f;
            data->state = 5;
        }
        break;
    case 4:
        data->unk1C += (1.0f / dword_4E8CEC) * dword_4E7944;
        if (dword_7B0C7C) {
            playerSetShake(dword_7B0C7C, 0.1f, 0.06f, 0.02f);
            dword_7B0C7C->unkFBC = 0.7f;
            dword_7B0C7C->unkFC0 = 0.35f;
        }
        if (data->unk1C > 3.0f && data->pos >= 0.2f || data->unk1C != 0.0f && data->pos < 0.2f) {
            if (data->pos < 0.2f)
                data->unk1C = 0.0f;
            if (!(dword_7DE45C & 0x10000)) {
                dword_7DE45C |= 0x10000;
                sub_67450(0);
            }
        }
        break;
    }
    data->target = 1.0471976f;
    if (data->state != 4 || data->unk1C < 0.2f)
        data->pos += dword_4E7944 * data->speed;
    prop->flags018 |= 2;
    other->flags018 |= 2;
    if ((g_gameFlags & 0x200) && dword_7B0CC0 && dword_7B0CC0->unkFD0 == 5) {
        prop->roomNum = 213;
        prop->flags |= 0x40000000;
    } else {
        prop->flags &= ~0x40000000;
        prop->roomNum = 87;
    }
    if (sub_468A0(&prop->sound22C, &prop->pos, 945, volume, 50.0f, (data->pos * 0.7957747f + 1.0f) * 0.5f, 1))
        prop->flags018 |= 0x40;
}

void sub_1ECE80(Prop *prop)
{
    void *m = sub_151640();
    Prop *other;
    float amount;

    sub_94410(prop->obj);
    S32(prop->obj->partAnim, 0x1C) |= 0x8000;
    other = propFindByName('SHUT');
    if (other && other->mover && other->mover->state != 4)
        amount = other->mover->pos * (1.0f / 256.0f);
    else
        amount = 0.0f;
    sub_153550(m, amount * 0.45f + 0.55f, 0.0f, 0.0f);
    objSetPartAnim(prop->obj, 0, m);
}

void sub_1F0290(void)
{
    AnimSlot *slot;
    Prop *prop = sub_15BA10('PETE');

    if (prop) {
        slot = modelGetAnimSlot(prop);
        if (slot->anim == 3051 || slot->anim == 3052)
            prop->health = 100.0f;
        if (slot->anim == 3053 || slot->anim == 3054) {
            sub_2274C0(40, 0.0f);
            prop->health = 0.2f;
        }
    }
}

void sub_1F0310(void)
{
    Door *door;
    KeyedProp *seat;
    Prop *prop;

    door = sub_B0EA0('GSD1');
    if (door) {
        if (!(door->flags & 2))
            sub_B2330(propFromId(&door->propId));
        door->flags |= 2;
    }
    door = sub_B0EA0('GSD2');
    if (door) {
        if (!(door->flags & 2))
            sub_B2330(propFromId(&door->propId));
        door->flags |= 2;
    }
    sub_2274C0(1, 0.0f);
    sub_227650(2, 4.0f);
    seat = sub_B7600('TRST');
    if (dword_7B0C7C)
        sub_B88D0(seat->prop, dword_7B0C7C->prop);
    else
        sub_B88D0(seat->prop, 0);
    prop = propFindByName('NUKE');
    if (prop)
        prop->mover->state = 0;
    else {
        dword_78ECE0.state = 0;
        dword_78ECE0.pos = 0.0f;
        dword_78ECE0.target = 0.0f;
        off_4FFB68[1].done = 1;
    }
    prop = propFindByName('KHDR');
    if (prop)
        propFree(prop);
    igcsSetSeen(4);
}

/* burning prop: throws flames for a while */
void sub_1F0460(Prop *prop)
{
    float dt;

    dt = 1.0f / dword_4E8CEC;
    prop->timer -= dt * dword_4E794C;
    dt = 1.0f / dword_4E8CEC;
    prop->unk1DC -= dt * dword_4E794C;
    if (prop->timer <= 0.0f) {
        Vec3 dir, pos;
        Projectile *p;

        dir.x = randomFloat() - 0.5f;
        dir.y = 1.0f;
        if (dword_79094C == 4)
            dir.z = randomFloat() - 0.5f + 0.5f;
        else
            dir.z = randomFloat() - 0.5f;
        normalize(&dir);
        pos.x = prop->centre.x + prop->pos.x;
        pos.y = prop->centre.y + prop->pos.y;
        pos.z = prop->centre.z + prop->pos.z;
        prop->timer = (randomFloat() + 1.0f) * 0.2f;
        if (dword_79094C == 4)
            p = sub_EA9C0(41, &pos, &dir, 0.2f, prop, 0, 6, 0, prop->roomNum, 0, -1, 0.0f);
        else
            p = sub_EA9C0(38, &pos, &dir, 0.2f, prop, 0, 6, 0, prop->roomNum, 0, -1, 0.0f);
        S32(p, 4) = 1;
        sub_E10E0(p, randomFloat() - 0.5f + 2.0f);
    }
    if (prop->unk1DC <= 0.0f)
        sub_A5CE0(prop, 3, 0);
}

/* set fire to the prop */
void sub_1F0700(Damage *hit)
{
    Prop *prop = hit->target;

    if (prop->health > 0.001f && !(prop->flags & 0x4000000)) {
        Emitter *emitter;
        Vec3 rot, pos, wind;

        vecSet(&wind, 3.0f, 0.0f, 0.0f);
        vecSet(&rot, 0.0f, 1.0f, 0.0f);
        pos.x = prop->centre.x + prop->pos.x;
        pos.y = prop->centre.y + prop->pos.y;
        pos.z = prop->centre.z + prop->pos.z;
        prop->timer = 5.0f;
        prop->unk1DC = 9.0f;
        prop->flags |= 0x4000000;
        sub_A5CE0(prop, 3, sub_1F0460);
        sub_A5CE0(prop, 5, sub_A7FA0);
        prop->obj->shownParts &= ~2;
        prop->obj->shownParts |= 4;
        sub_111AE0(&emitter, &dword_78E260, 0x1000, &pos, &rot);
        if (dword_79094C == 11)
            sub_10E9A0(emitter, &wind);
        emitterEnable(emitter);
    }
}

void sub_1F0850(Damage *hit)
{
    Prop *prop = hit->target;

    if (prop->health > 0.001f && !(prop->flags & 0x4000000)) {
        prop->flags |= 0x4000000;
        sub_A5CE0(prop, 5, sub_A7FA0);
        prop->obj->shownParts &= ~2;
        prop->obj->shownParts |= 4;
    }
    if (prop->health <= 5.0f) {
        prop->obj->shownParts &= ~4;
        prop->obj->shownParts |= 8;
    }
}

void sub_1F08C0(Prop *prop)
{
    BreakData *data = prop->data;

    if (!data->unk150 || (unsigned int)dword_7DE318 > data->unk150 + (unsigned int)data->unkA4 * dword_4E8CEC) {
        Mtx m;
        Vec3 pos, dir;

        data->unk150 = dword_7DE318;
        sub_A14B0(&m, prop, 1, 0);
        pos.x = partPoints(prop->obj->model, 0)->x;
        pos.y = partPoints(prop->obj->model, 0)->y;
        pos.z = partPoints(prop->obj->model, 0)->z;
        matTransformPoint(&m, &pos);
        dir.x = prop->centre.x + prop->pos.x - pos.x;
        dir.y = 0.0f;
        dir.z = prop->centre.z + prop->pos.z - pos.z;
        normalize(&dir);
        sub_111AE0(&data->emitters[0], &unk_78EA80, 0x801, &pos, &dir);
        emitterSetRooms(data->emitters[0], prop->numRooms, prop->rooms);
    }
}

void sub_1F0E10(Prop *prop)
{
    BreakData *data = prop->data;
    float m[16];
    Vec3 c;
    int i;

    for (i = 0; i < prop->obj->model->numMatrices; i++)
        sub_153240(prop->obj->mtx + i * 16);
    c.x = partPoints(prop->obj->model, 0)->x;
    c.y = partPoints(prop->obj->model, 0)->y;
    c.z = partPoints(prop->obj->model, 0)->z;
    sub_1534E0(prop->obj->mtx + 16, c.x, c.y, c.z, data->angle);
    sub_153550(m, 0.0f - c.x, 0.0f - c.y, 0.0f - c.z);
    sub_153650(prop->obj->mtx + 16, m);
    prop->flags |= 0x200000;
}

void sub_1F0F30(Damage *hit) { sub_BD650(hit); }

/* hurt every player who is past the prop */
void sub_1F0F40(Prop *prop)
{
    int i;

    for (i = 0; i < g_numPlayers; i++) {
        if (g_players[i].unk0A8 - prop->pos.x < 0.5f) {
            Damage hit;
            Vec3 a, b;

            vecSet(&a, 1.0f, 0.0f, 0.0f);
            vecSet(&b, -1.0f, 0.0f, 0.0f);
            sub_B91F0(&hit);
            hit.target = g_players[i].prop;
            hit.amount = 0.2f;
            hit.unk14 = 21;
            hit.type = 21;
            hit.position = (Vec3 *)&g_players[i].unk0A8;
            hit.unk2C = &a;
            hit.direction = &b;
            sub_BB6C0(&hit);
        }
    }
}

void sub_1F1040(void)
{
    Vec3 pos;

    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = 0.0f;
    emitterDefInit(&unk_78E9A0, 0, 1, 1, 0.35f, 817, 0, 1.0f);
    sub_111680(0x3F4A5F00, 0x3F4A5F00, 0x0A0F1E00, 0.9f, 0.0f, 0.1f, 0.1f);
    sub_1117F0(0.02f, 0.0f, 0.0f, 0.0f, 1.0f, 0.5f);
    sub_111860(180.0f, 360.0f, 0.0f, 2.0f);
    sub_111920(0.4f, 0.0f, 1.0f, 0.0f);
    sub_111960(2.0f);
    fieldDefInit(&unk_78EF20, &pos, 0.1f, 656, 0x3C28FFFF, 0x5028FF00, 15.0f, 30.0f, 0.3f, 0.3f);
    sub_111A10(0.1f, 0, 0x1414501E);
    particleDefInit(&unk_78E560, (int)&unk_78E9A0, 0, 1, 1.8f, 1.6f, 0.14f);
    sub_111510(0.0f, 0.0f, 20.0f, 0.0f);
    sub_111550((int)&unk_78EF20);
}

void sub_1F1180(void)
{
    emitterDefInit(&dword_78E040, 0, 0, 17, 2.0f, 849, 0, 1.0f);
    sub_111680(1077960959, 1616933119, 269488383, 1.0f, 0.0f, 0.0f, 0.6f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(0.001f, 0.8f, 9.8f, 0.0f);
    sub_1117F0(0.016f, 0.005f, 0.024f, 0.005f, 1.0f, 0.05f);
    particleDefInit(&dword_78E860, (int)&dword_78E040, 0, 0, 0.5f, 0.0f, 0.01f);
    sub_111510(20.0f, 0.0f, 24.0f, 0.0f);
    sub_1114F0(3.0f, 0.5f);
}

/* the effects of the missile base */
void sub_1F1260(void)
{
    Vec3 dir, pos, scale, origin;

    scale.x = 0.25f;
    scale.y = 0.25f;
    scale.z = 0.25f;
    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = 0.0f;
    dir.x = 0.0f;
    dir.y = -1.0f;
    dir.z = 0.0f;
    origin.x = 0.0f;
    origin.y = 0.0f;
    origin.z = 0.0f;
    emitterHandleInit(&dword_78F14C);
    emitterHandleInit(&dword_78DF5C);
    emitterHandleInit(&dword_78E464);
    emitterHandleInit(&dword_78E8E4);
    emitterDefInit(&dword_78F160, 0, 0, 1, 4.0f, 809, 0, 1.0f);
    sub_111680(0x404040FF, 0x101010FF, 0, 1.0f, 0.0f, 0.0f, 0.3f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(0.01f, 0.75f, 4.0f, 0.0f);
    sub_1117F0(1.5f, 0.04958f, 3.0f, 0.1f, 1.0f, 3.0f);
    sub_111960(50.0f);
    emitterDefInit(&dword_78EB20, 0, 0, 1, 4.0f, 809, 0, 1.0f);
    sub_111680(0xFFFFFFFF, 0x202020FF, 0, 1.0f, 0.0f, 0.0f, 0.3f);
    sub_1117D0(0xFFA00000, 0.2f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(1.4f, 0.75f, 4.0f, 0.0f);
    sub_1117F0(1.5f, 0.04958f, 3.0f, 0.1f, 1.0f, 3.0f);
    sub_111960(50.0f);
    particleDefInit(&dword_78E340, (int)&dword_78F160, 0, 6, 4.0f, 0.0f, 0.7f);
    sub_111510(5.0f, 0.0f, 50.0f, 0.0f);
    sub_1114F0(5.0f, 0.0f);
    particleDefInit(&dword_78E600, (int)&dword_78EB20, 0, 6, 4.0f, 0.0f, 0.7f);
    sub_111510(5.0f, 0.0f, 50.0f, 0.0f);
    sub_1114F0(5.0f, 0.0f);
    emitterDefInit(&dword_78E780, 0, 0, 1, 4.0f, 809, 0, 1.0f);
    sub_111680(0x909090FF, 0x808080FF, 0, 1.0f, 0.0f, 0.0f, 0.3f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(1.4f, 0.75f, 3.0f, 0.0f);
    sub_1117F0(0.5f, 0.04958f, 1.0f, 0.1f, 1.0f, 3.0f);
    sub_111960(10.0f);
    particleDefInit(&dword_78E3E0, (int)&dword_78E780, 2, 0, 0.5f, 0.0f, 1.0f);
    sub_111510(1.0f, 0.0f, 200.0f, 0.0f);
    sub_1114F0(1.0f, 0.0f);
    particleDefSetScale(&scale);
    sub_111AE0(&dword_78DF5C, &dword_78E340, 0, &pos, &dir);
    emitterDisable(dword_78DF5C);
    sub_111AE0(&dword_78E464, &dword_78E3E0, 0, &pos, &dir);
    emitterDisable(dword_78E464);
    sub_111AE0(&dword_78F14C, &dword_78E600, 0, &pos, &dir);
    emitterDisable(dword_78F14C);
    emitterDefInit(&dword_78E480, 0, 0, 1, 10.0f, 809, 0, 1.0f);
    sub_111680(0x003F00FF, 0x003E00FF, 0x002F00FF, 0.6f, 0.0f, 0.1f, 0.3f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(1.4f, 0.75f, -1.0f, 0.0f);
    sub_1117F0(1.0f, 0.04958f, 2.5f, 0.1f, 1.0f, 2.5f);
    sub_111960(30.0f);
    particleDefInit(&dword_78ED40, (int)&dword_78E480, 0, 0x2000, 1.0f, 0.0f, 0.9f);
    sub_111510(500.0f, 0.0f, 10.0f, 0.0f);
    sub_1114F0(500.0f, 0.0f);
    emitterDefInit(&dword_78DF60, 0, 0, 1, 1.0f, 809, 0, 1.0f);
    sub_111680(0xFFFFFFFF, 0x202020FF, 0, 1.0f, 0.0f, 0.0f, 0.3f);
    sub_1117D0(0xFFA00000, 0.2f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(1.4f, 0.75f, -0.4f, 0.0f);
    sub_1117F0(0.25f, 0.03f, 0.5f, 0.1f, 1.0f, 3.0f);
    sub_111960(10.0f);
    particleDefInit(&dword_78EE80, (int)&dword_78DF60, 0, 6, 1.0f, 0.0f, 0.1f);
    sub_111510(5.0f, 0.0f, 50.0f, 0.0f);
    sub_1114F0(5.0f, 0.0f);
    sub_111AE0(&dword_78E84C, &dword_78EE80, 0x1000, &pos, &dir);
    emitterDisable(dword_78E84C);
    emitterDefInit(&dword_78E120, 0, 0, 1, 1.5f, 809, 0, 1.0f);
    sub_111680(0x404040FF, 0x101010FF, 0, 1.0f, 0.0f, 0.0f, 0.6f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(0.001f, 0.75f, 0.8f, 0.0f);
    sub_1117F0(1.0f, 0.04958f, 2.0f, 0.1f, 1.0f, 3.0f);
    sub_111960(30.0f);
    emitterDefInit(&dword_78E6A0, 0, 0, 1, 7.0f, 809, 0, 1.0f);
    sub_111680(0x101010FF, 0x404040FF, 0, 1.0f, 0.0f, 0.0f, 0.4f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(0.001f, 0.75f, 1.2f, 0.0f);
    sub_1117F0(1.0f, 0.04958f, 25.0f, 0.1f, 1.0f, 3.0f);
    sub_111960(30.0f);
    particleDefInit(&dword_78EF60, (int)&dword_78E120, 0, 0x4000, 0.5f, 0.0f, 0.01f);
    sub_111510(5.0f, 0.0f, 3.0f, 0.0f);
    sub_1114F0(5.0f, 0.0f);
    particleDefInit(&dword_78E900, (int)&dword_78E6A0, 0, 0x4000, 3.0f, 0.0f, 0.01f);
    sub_111510(5.0f, 0.0f, 6.0f, 0.0f);
    sub_1114F0(5.0f, 0.0f);
    emitterDefInit(&dword_78EC00, 0, 0, 1, 7.0f, 809, 0, 1.0f);
    sub_111680(0x101010FF, 0x404040FF, 0, 1.0f, 0.0f, 0.0f, 0.4f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(0.001f, 0.75f, 1.2f, 0.0f);
    sub_1117F0(3.0f, 0.04958f, 5.0f, 0.1f, 1.0f, 3.0f);
    sub_111960(30.0f);
    particleDefInit(&dword_78E260, (int)&dword_78EC00, 0, 0x4800, 3.0f, 0.0f, 0.01f);
    sub_111510(20.0f, 0.0f, 13.0f, 0.0f);
    sub_1F1180();
    emitterDefInit(&dword_78F080, 0, 0, 17, 0.33f, 849, 0, 1.0f);
    sub_111680(0x404060FF, 0x606070FF, 0x101010FF, 1.0f, 0.0f, 0.0f, 0.6f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(0.001f, 0.8f, 4.8f, 0.0f);
    sub_1117F0(0.05f, 0.005f, 0.1f, 0.005f, 1.0f, 0.2f);
    particleDefInit(&unk_78EA80, (int)&dword_78F080, 0, 0x800, 0.9f, 0.0f, 0.14f);
    sub_111510(7.0f, 0.0f, 245.0f, 0.0f);
    fieldDefInit(&dword_78E300, &origin, 0.3f, 656, 0xFFFFFFFF, 0, 15.0f, 30.0f, 0.3f, 0.0f);
    particleDefInit(&dword_78EDE0, (int)&unk_78E9A0, 0, 1, 1.8f, 1.6f, 0.14f);
    sub_111510(0.0f, 0.0f, 1.0f, 0.0f);
    sub_111550((int)&dword_78E300);
    sub_1F1040();
}

/* opens the way once; keyed is the switch 'KHLR' */
void sub_1F1D90(void)
{
    KeyedProp *keyed = sub_B7600('KHLR');
    Prop *player = g_players[0].prop;

    if (!dword_75BFE8) {
        Door *door;

        sub_CEED0(sub_C6100('GODC'), 3.0f);
        if (dword_75BF0C) {
            door = sub_B0EA0('GSD1');
            if (door) {
                door->flags &= ~2;
                if (keyed->unk40 == 0.0f && sub_B0F90(objFromId(&door->propId)))
                    sub_B2270(objFromId(&door->propId), 0);
            }
        }
        door = sub_B0EA0('BARD');
        if (door) {
            sub_B2330(propFromId(&door->propId));
            door->flags |= 2;
        }
        dword_75BFE8 = 1;
        sub_B8590(keyed, player);
    }
}

void sub_1F1EC0(void)
{
    if (sub_66560() == 'TRN3' && igcsIsSeen(4)) {
        if (!sub_2273C0(17))
            sub_46CB0(950, 0, 1);
        sub_2274C0(17, 0.0f);
        if (dword_7B0C7C->prop->health <= 7.0f && !sub_2273C0(2) && !dword_75BFDC) {
            sub_164310(4079, 320, 0);
            dword_75BFDC = 1;
        }
    }
}

void sub_1F1F60(KeyedProp *keyed, Prop *user) { sub_B8590(keyed, user); }

/* announcements during the countdown */
void sub_1F1F70(void)
{
    float time = sub_1EB980();

    if (time <= 61.5f && time > 60.0f)
        sub_2274C0(35, 0.0f);
    if (time <= 30.5f && time > 29.5f)
        sub_2274C0(32, 0.0f);
    if (time <= 10.5f && time > 9.0f)
        sub_2274C0(33, 0.0f);
    if (time < 1.0f && time > 0.0f)
        sub_2274C0(34, 0.0f);
}

/* save (1) or restore whether the props of this name are gone */
void sub_1F2020(int event)
{
    Prop *list[16];
    Prop *prop = propGroupFirst('FBRL');
    int n;

    if (event == 1) {
        if (prop && prop->onHit)
            dword_78E208 = 0;
        else
            dword_78E208 = 1;
    } else if (dword_78E208) {
        n = propGroupList('FBRL', list, 16);
        while (n)
            propFree(list[--n]);
    }
}

/* keep (1 at a checkpoint, 2) and restore (0, 3) the state of the missile */
int sub_1F2110(int event)
{
    Prop *prop = propFindByName('NUKE');
    Mover *data;

    if (event == 4) {
        dword_78E210 = dword_78ECE0.state;
        if (!dword_78ECE0.state && !(0.94247782f > dword_78E220))
            dword_78E220 = 0.94247782f;
        return 1;
    }
    if (!prop)
        return 0;
    data = prop->mover;
    if (event == 1) {
        dword_78E210 = data->state;
        dword_78E220 = data->state || 0.94247782f > data->pos ? data->pos : 0.94247782f;
        dword_78E224 = data->target;
    } else if (event == 0) {
        data->state = dword_78E210;
        data->pos = dword_78E220;
        data->target = dword_78E224;
    } else if (event == 2) {
        dword_78ECE0.state = data->state;
        dword_78ECE0.pos = data->pos;
        dword_78ECE0.target = data->target;
    } else if (event == 3) {
        data->state = dword_78ECE0.state;
        data->pos = dword_78ECE0.pos;
        data->target = dword_78ECE0.target;
    }
    return 1;
}

/* the pick-up behind the door */
void sub_1F2240(int event)
{
    if (event == 1) {
        if (dword_75BFE0 && !(dword_75BFE0->flags & 0x80000000) && dword_75BFE0->flags & 1)
            dword_78E214 = 1;
        else
            dword_78E214 = 0;
        dword_78E21C = dword_75BFE8;
    } else {
        if (dword_78E214) {
            Vec3 pos;
            Prop *prop;

            pos.x = -422.8f;
            pos.y = 1.3f;
            pos.z = -2.4f;
            prop = sub_C1950(0, 8, 5, 0, &pos, sub_BDA30(3), 0, 0, 0, 0);
            if (prop) {
                prop->heading = 0.0f;
                dword_75BFE0 = prop;
            }
        }
        dword_75BFE8 = dword_78E21C;
    }
}

/* FORM UNCERTAIN, a named exception of the maintainer against the general rule (docs/STANDARDS.md), no precedent: unk0C = 1 stands in both arms of the loop, and the first holds nothing else. Shown: the original keeps a 1 in ebx (0x1F2395, 0x1F2403) and stores it once in the loop, at 0x1F23B8, where all ways meet.
   In the texts tried our compiler keeps it only when the store is written twice there, and joins the two. That it was written twice is a guess, and so are the arms: if (!run(1) && done) with the store in both of its arms gives the same bytes */
void sub_1F2380(int unused, int event)
{
    int i, save;
    Prop *a, *b;

    switch (event) {
    case 2:
        for (i = 0; i < 3; i++) {
            if (off_4FFB68[i].run(1)) {
                off_4FFB68[i].unk0C = 1;
            } else {
                if (off_4FFB68[i].done)
                    off_4FFB68[i].run(4);
                off_4FFB68[i].unk0C = 1;
            }
        }
        save = 1;
        break;
    case 1:
        for (i = 0; i < 3; i++)
            if (off_4FFB68[i].unk0C)
                off_4FFB68[i].unk04 = 0;
        dword_75BCE4 = 1;
        save = 0;
        break;
    default:
        return;
    }
    a = propFindByName('LPTR');
    b = propFindByName('ARTR');
    if (a && b) {
        Mover *data = b->mover;
        Mover *other = a->mover;

        if (!save) {
            other->target = dword_78E228;
            other->pos = dword_78E228;
            data->target = dword_78E22C;
            data->pos = dword_78E22C;
        } else {
            dword_78E228 = other->target;
            dword_78E22C = data->target;
        }
    }
    sub_1F2020(save);
    sub_1F2240(save);
    if (save == 1)
        dword_78E218 = sub_24D360(sub_25EE80(0));
    else
        sub_24D290(dword_78E218);
}

int sub_1F2300(int event)
{
    Prop *prop;

    switch (event) {
    case 1:
        prop = propFindByName('TRCP');
        if (prop) {
            dword_78ECE0.place.x = prop->pos.x;
            dword_78ECE0.place.y = prop->pos.y;
            dword_78ECE0.place.z = prop->pos.z;
            dword_78ECE0.turn.x = prop->unk0C0;
            dword_78ECE0.turn.y = prop->heading;
            dword_78ECE0.turn.z = prop->unk0C8;
            dword_78ECE0.placed = 1;
        }
        return 1;
    }
    return 0;
}

void sub_1F2B00(Prop *prop)
{
    float m[16];
    Vec3 axis, centre;
    Vec3 *point;
    int i;

    axis.x = 0.0f;
    axis.y = 0.0f;
    axis.z = -1.0f;
    point = partPoints(prop->obj->model, 0);
    sub_153440(m, prop->heading);
    matRotateVec(m, &axis);
    centre.x = point->x;
    centre.y = point->y;
    centre.z = point->z;
    matRotateVec(m, &centre);
    for (i = 0; i < prop->obj->model->numMatrices; i++)
        sub_153240(prop->obj->mtx + i * 16);
    sub_1536E0(prop->obj->mtx + 16, prop->unk0D0, &axis, &centre);
    if (prop->health != 1.0f)
        sub_153550(prop->obj->mtx + 32, 0.0f, 0.0f - prop->health, 0.0f);
    prop->flags |= 0x200000;
}

void sub_1F3360(void)
{
    SoundRequest sound;
    Prop *prop = propFindByName('ROCK');
    KeyedProp *target = sub_B7600('CONS');

    if (prop && prop->mover->state == 4 && target) {
        Prop *other = target->prop;
        if (other) {
            other->health = 0.0f;
            prop->mover->state = 0;
            sub_24C920();
            sub_A5CE0(other, 3, sub_1EB240);
            sub_A5CE0(other, 2, sub_1EB9F0);
            sub_45390(&sound);
            sound.id = 3436;
            sub_45820(&sound);
        }
    }
}

/* a sound at a place, with its volume */
static __forceinline void soundLoud(int id, Vec3 *pos, float volume)
{
    SoundRequest s;
    sub_45390(&s);
    s.volume = volume;
    s.hasPos = 1;
    s.id = id;
    s.pos.x = pos->x;
    s.pos.y = pos->y;
    s.pos.z = pos->z;
    sub_45820(&s);
}

/* handler 3 of a prop that breaks and falls: sparks for as long as its timer runs, then a last sound */
void sub_1F3F20(Prop *prop)
{
    if (prop->state) {
        sub_16C980(prop->body, (Vec3 *)&prop->unk0E0, &prop->unk0D4);
        prop->state = 0;
    }
    if (prop->timer >= 0.0f) {
        prop->timer -= (1.0f / dword_4E8CEC) * dword_4E7944;
        if (syncRand() % (dword_4E8CEC / 16)) {
            Vec3 at;

            /* each coordinate up to 0.1 outside of the prop's box, on either side */
            at.x = ((syncRand() & 1) ? -1 : 1) * ((syncRand() * 2.3283064e-10f) * 0.1f + prop->unk1C0.x) + prop->pos.x;
            at.y = ((syncRand() & 1) ? -1 : 1) * ((syncRand() * 2.3283064e-10f) * 0.1f + prop->unk1C0.y) + prop->pos.y;
            at.z = ((syncRand() & 1) ? -1 : 1) * ((syncRand() * 2.3283064e-10f) * 0.1f + prop->unk1C0.z) + prop->pos.z;
            sub_12B840(&prop->pos, &at, 0.1f);
        }
    } else if (prop->timer > -1.0f) {
        Vec3 *place;
        prop->timer = -1.0f;
        sub_165D50(prop->body, 0, 0);
        sub_A5CE0(prop, 3, 0);
        sub_BC670(prop);
        sub_46570(&prop->sound22C, 1.0f, 0.03f, sub_A5A60(prop));
        place = sub_A5A60(prop);
        soundLoud(syncRand() % 6 + 3123, place, 1.5f);
        return;
    }
    sub_468A0(&prop->sound22C, sub_A5A60(prop), 948, 1.0f, 50.0f, 1.0f, 0);
    prop->flags018 |= 0x40;
}

/* damage of a prop that falls down when it breaks */
void sub_1F41E0(Damage *hit)
{
    Prop *prop = hit->target;
    float speed = 3.4028235e38f;

    if (prop->body)
        speed = sub_168040(prop->body);
    if (hit->unk24 != 23 || speed < 0.2f) {
        prop->health -= hit->amount;
        if (prop->health < 0.0f && !(prop->obj->shownParts & 8)) {
            prop->obj->shownParts &= ~4;
            prop->obj->shownParts |= 8;
            prop->timer = randf() + 4.0f;
            prop->state = 0;
            sub_A5CE0(prop, 3, sub_1F3F20);
            sub_167F90(prop);
            if (!prop->body) {
                prop->body = sub_16C170(prop, 1);
                if (prop->body)
                    sub_172760(prop->body, prop, 1, 26, 0xC00);
            }
            if (prop->body)
                sub_165D50(prop->body, (BodyCallback)sub_1EBED0, (ContactCallback)sub_1EBDC0);
        }
        if (prop->body)
            sub_1711D0(hit, 0);
    }
}

/* the switch of the gas */
void sub_1F4320(void)
{
    KeyedProp *keyed = sub_B7600('TRST');
    Prop *prop;

    sub_966E0(keyed->prop->obj, 1, 0.0f);
    prop = propFindByName('HTIP');
    if (prop && keyed->user == g_players[0].prop && g_players[0].unkF54 != 76 && prop->roomNum == 76) {
        dword_75BFF4 = 0;
        sub_227710(15, 0.0f);
        sub_2274C0(16, 0.0f);
        prop->health = 1.4f;
    }
    if (keyed->prop->timer <= 0.0f) {
        SoundRequest sound;

        sub_A5CE0(keyed->prop, 3, sub_1EBF90);
        sub_A5CE0(keyed->prop, 2, sub_1EC250);
        if (keyed->state == 2 || keyed->state == 1)
            keyed->state = 3;
        else if (keyed->state == 3 || keyed->state == 0)
            keyed->state = 2;
        if (keyed->user->player)
            keyed->prop->timer = 5.0f;
        sub_45390(&sound);
        sound.id = 938;
        sub_45820(&sound);
    } else {
        keyed->flags &= ~0x80;
    }
    keyed->prop->flags |= 0x4000000;
    keyed->prop->flags018 |= 2;
}

/* start of the level: its paks, path nodes, objectives and effects */
void sub_1F5FC0(void)
{
    int i;

    dword_75BFE8 = 0;
    dword_75BFDC = 0;
    sub_365980();
    sub_1EAE30();
    sub_1EA9E0();
    sub_616D0(0, dword_4FFA18, 7);
    sub_616D0(1, dword_4FFAC0, 7);
    sub_61720(dword_4FFA18, dword_4FFAC0);
    sub_45460(dword_4FFE64);
    dword_4FFE64 = -1;
    sub_45460(dword_50025C);
    dword_50025C = -1;
    sub_45460(dword_500260);
    dword_500260 = -1;
    for (i = 0; i < 12; i++)
        unk_75BF38[i].prop = 0;
    memset(&dword_78ECE0, 0, sizeof(dword_78ECE0));
    g_pathNodes[sub_9CC40(1246)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1063)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1065)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1067)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1061)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1241)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1549)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1550)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1466)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1526)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1616)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1619)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1673)].flags |= 0x10000;
    sub_227850(0, 4068, 0, 0, 0);
    sub_227620(dword_78CED0);
    sub_227850(1, 4064, 0, 0, 0);
    sub_227620(dword_78CED0);
    sub_227850(2, 4067, 0, 0, 0);
    sub_227620(dword_78CED0);
    sub_227850(3, 4065, 0, 0, 0);
    sub_227620(dword_78CED0);
    sub_227850(4, 4069, 0, 0, 0);
    sub_227620(dword_78CED0);
    sub_227850(5, 4066, 0, 0, 0);
    sub_227620(dword_78CED0);
    sub_227850(6, 4070, 2, 2, 2);
    sub_227850(7, 4071, 2, 2, 2);
    sub_227A50((int)sub_1F2380);
    sub_227850(8, 4072, 2, 2, 2);
    sub_227850(9, 0, 2, 2, 2);
    sub_2278E0(1057);
    sub_227850(10, 0, 2, 2, 2);
    sub_227850(11, 0, 2, 2, 2);
    sub_227850(12, 0, 2, 2, 2);
    sub_227850(13, 0, 2, 2, 2);
    sub_227850(14, 0, 2, 2, 2);
    sub_227850(15, 0, 2, 2, 2);
    sub_227850(16, 0, 2, 2, 2);
    sub_227850(17, 0, 2, 2, 2);
    sub_227850(18, 0, 2, 2, 2);
    sub_227850(19, 0, 2, 2, 2);
    sub_227850(20, 0, 2, 2, 2);
    sub_227850(21, 0, 2, 2, 2);
    sub_227850(22, 0, 2, 2, 2);
    sub_227850(23, 0, 2, 2, 2);
    sub_227850(24, 0, 2, 2, 2);
    sub_227850(25, 0, 2, 2, 2);
    sub_227850(26, 0, 2, 2, 2);
    sub_227850(27, 0, 2, 2, 2);
    sub_227850(28, 0, 2, 2, 2);
    sub_227850(29, 0, 2, 2, 2);
    sub_227850(30, 0, 2, 2, 2);
    sub_227850(31, 0, 2, 2, 2);
    sub_227850(32, 0, 2, 2, 2);
    sub_227850(33, 0, 2, 2, 2);
    sub_227850(34, 0, 2, 2, 2);
    sub_227850(35, 0, 2, 2, 2);
    sub_227850(36, 0, 2, 2, 2);
    sub_227850(37, 0, 2, 2, 2);
    sub_227850(38, 0, 2, 2, 2);
    sub_227850(39, 0, 2, 2, 2);
    sub_227850(40, 0, 2, 2, 2);
    sub_227850(41, 0, 2, 2, 2);
    sub_227850(42, 0, 2, 2, 2);
    sub_1F1260();
    unk_75BCE8 = -1;
    sub_18680(64, 256, &unk_75BCE8);
    pathDisableLink(sub_9D7C0(1110, 1402));
    pathDisableLink(sub_9D7C0(1399, 1398));
    pathDisableLink(sub_9D7C0(1388, 1387));
    pathDisableLink(sub_9D7C0(1027, 1035));
    pathDisableLink(sub_9D7C0(1028, 1420));
    pathDisableLink(sub_9D7C0(1394, 1393));
    dword_75BFF8 = 0.0f;
    dword_75BF0C = 1;
    dword_75BFF4 = 0;
    dword_75BFE0 = 0;
    dword_75BFE4 = 0;
    dword_75BCE4 = 0;
    if (!sub_25EE60(0)) {
        for (i = 0; i < 3; i++) {
            off_4FFB68[i].unk04 = 1;
            off_4FFB68[i].done = 0;
            off_4FFB68[i].unk0C = 0;
        }
    }
}


/* what the characters of the level hold while their animations run: 'HTIP' throws sparks, 'SAFE' leaves something */
void sub_1F48A0(void)
{
    Prop *prop = sub_15BA10('HTIP');
    Prop *who;

    if (prop) {
        AnimSlot *slot = modelGetAnimSlot(prop);

        if (slot->anim == 3064) {
            int frame, frame2;

            animSlotGetFrames(slot, &frame, &frame2);
            if (frame >= 515 && frame < 578) {
                int i;

                prop->obj->shownParts = 1;
                if (prop->sound22C < 0)
                    prop->sound22C = sub_217B0(932, &prop->pos);
                for (i = 0; i < 10; i++) {
                    int count = 0;
                    ObjModel *model = prop->obj->model;
                    int part = syncRand() % model->numParts;
                    char *mesh = (char *)model + (part - model->numParts) * 200;
                    ModelSurface *run = ((RoomMesh *)mesh)->unk60[0];
                    Mtx m;

                    while (run && run->last >= 0) {
                        count++;
                        run++;
                    }
                    sub_A14B0(&m, prop, 1, 0);
                    if (count) {
                        float pos[4], end[4];

                        pos[3] = 0.0f;
                        end[0] = -499.57f;
                        end[1] = -1.16f;
                        end[2] = -1.67f;
                        end[3] = 0.0f;
                        pos[0] = prop->pos.x;
                        pos[1] = prop->pos.y;
                        pos[2] = prop->pos.z;
                        run = ((RoomMesh *)mesh)->unk60[0] + syncRand() % count;
                        if (run && run->count > 0) {
                            ObjInst *obj = prop->obj;

                            vtxReadPos4(pos, obj->model, mesh, run, syncRand() % run->count);
                            matTransformPoint(obj->mtx + part * 16, (Vec3 *)pos);
                            matTransformPoint(&m, (Vec3 *)pos);
                        }
                        sub_12B840((Vec3 *)pos, (Vec3 *)end, 0.1f);
                    }
                }
            } else {
                prop->sound22C = -1;
                prop->obj->shownParts = 2;
            }
        }
        if (prop->pos.y < -4.0f)
            sub_BD090(prop);
    }
    who = propFindByName('SAFE');
    if (who && modelGetAnimSlot(who)->anim == 3061 && sub_61570(who, 0x2000)) {
        Vec3 pos;
        Prop *item;

        pos.x = -422.8f;
        pos.y = 1.3f;
        pos.z = -2.4f;
        item = sub_C1950(0, 8, 5, 0, &pos, sub_BDA30(0), 0, 0, 0, 0);
        if (item) {
            item->heading = 0.0f;
            dword_75BFE0 = item;
        }
    }
    if (dword_75BCE4 && sub_24D290(dword_78E218))
        dword_75BCE4 = 0;
    if (prop && sub_61570(prop, 1)) {
        AnimSlot *slot = modelGetAnimSlot(prop);

        if (slot->anim == 2972) {
            Chr *chr = prop->chr;

            chr->unk54C[2] = 0;
            chr->unk094 = 0;
        }
        if (slot->anim == 2992) {
            Chr *chr = prop->chr;

            chr->unk54C[2] = 0;
            chr->unk094 = 0;
        }
        if (slot->anim == 2973) {
            Chr *chr = prop->chr;

            chr->unk094 = 2;
            chr->unk54C[0] = 0;
            sub_1BA220(chr, 1, 1000);
        }
    }
    who = sub_163730('OTH3');
    if (who) {
        if (sub_61570(who, 1) && modelGetAnimSlot(who)->anim == 3040) {
            Chr *chr = who->chr;

            chr->unk094 = 0;
            chr->unk54C[22] = 0;
        }
        if (sub_61570(who, 0x2000) && modelGetAnimSlot(who)->anim == 3040) {
            Chr *chr = who->chr;

            chr->unk094 = 22;
            chr->unk54C[0] = 0;
            sub_1BA220(chr, 8, 1000);
        }
    }
    who = sub_163730('GUY2');
    if (who) {
        if (sub_61570(who, 1) && modelGetAnimSlot(who)->anim == 3033) {
            Chr *chr = who->chr;

            chr->unk094 = 0;
            chr->unk54C[51] = 0;
        }
        if (sub_61570(who, 0x2000) && modelGetAnimSlot(who)->anim == 3033) {
            Chr *chr = who->chr;

            chr->unk094 = 51;
            chr->unk54C[0] = 0;
            sub_1BA220(chr, 13, 1000);
        }
    }
    who = sub_163730('GUY3');
    if (who) {
        if (sub_61570(who, 1) && modelGetAnimSlot(who)->anim == 3034) {
            Chr *chr = who->chr;

            chr->unk094 = 0;
            chr->unk54C[51] = 0;
        }
        if (sub_61570(who, 0x2000) && modelGetAnimSlot(who)->anim == 3034) {
            Chr *chr = who->chr;

            chr->unk094 = 51;
            chr->unk54C[0] = 0;
            sub_1BA220(chr, 13, 1000);
        }
    }
    who = sub_163730('CZS1');
    if (who && sub_61570(who, 1) && modelGetAnimSlot(who)->anim == 3031) {
        Chr *chr = who->chr;

        chr->unk094 = 29;
        chr->unk54C[0] = 0;
        sub_1BA220(chr, 20, 1000);
    }
}

/* every tick of the level: the objectives that depend on where the players are, sounds and effects */
void sub_1F5A10(void)
{
    int near = 0;
    int i;
    Prop *prop;

    sub_1EA640();
    for (i = 0; i < g_numPlayers; i++) {
        Player *player = &g_players[i];

        if (player->prop->health > 0.0f) {
            int node = player->prop->chr->node;

            if (node == sub_9CC40(1515))
                sub_227650(1, 9.0f);
            if (node == sub_9CC40(1586))
                dword_75BFE4 = 1;
            if (node == sub_9CC40(1515))
                sub_227650(3, 13.0f);
            if (node == sub_9CC40(1511))
                sub_227650(0, 7.0f);
            if (node == sub_9CC40(1420) && sub_15BA10('OILY'))
                sub_2274C0(23, 0.0f);
            if (!near && (player->unkF54 == 76 || player->unkF54 == 75 || player->unkF54 == 83 || player->unkF54 == 80
                || player->unkF54 == 79 || player->unkF54 == 78))
                near = 1;
        }
    }
    if (near) {
        sub_1EC300();
    } else if (dword_4FFE64 >= 0) {
        sub_45460(dword_4FFE64);
        dword_4FFE64 = -1;
    }
    if (dword_7B0C7C && dword_7B0C7C->unkF54 == 76)
        sub_1F1EC0();
    if (dword_7B0C7C && (dword_7B0C7C->unkF54 == 76 || dword_7B0C7C->unkF54 == 75 || dword_7B0C7C->unkF54 == 83 || dword_7B0C7C->unkF54 == 80
        || dword_7B0C7C->unkF54 == 79 || dword_7B0C7C->unkF54 == 78 || dword_7B0C7C->unkF54 == 85 || dword_7B0C7C->unkF54 == 86
        || dword_7B0C7C->unkF54 == 87 || dword_7B0C7C->unkF54 == 88 || dword_7B0C7C->unkF54 == 89 || dword_7B0C7C->unkF54 == 77
        || dword_7B0C7C->unkF54 == 70 || dword_7B0C7C->unkF54 == 71 || dword_7B0C7C->unkF54 == 72 || dword_7B0C7C->unkF54 == 73
        || dword_7B0C7C->unkF54 == 74)) {
        sub_1ECA60();
        sub_1F1F70();
    }
    if (dword_7B0C7C && dword_7B0C7C->unkF54 == 2) {
        Chr *chr = sub_277FE0();
        Prop *oil = sub_15BA10('OILX');

        if (chr && g_pathNodes[chr->node].id == 1028 && !oil)
            sub_2274C0(27, 0.0f);
    }
    if (dword_75BFE4 == 1 && dword_7B0C7C->unkF54 == 1) {
        if (!sub_15BA10('OILY'))
            sub_2274C0(13, 0.0f);
    }
    if (dword_7B0C7C && dword_7B0C7C->unkF54 == 5) {
        if (!sub_15BA10('MAC1'))
            sub_2274C0(8, 0.0f);
        sub_1EFE90();
    }
    if (dword_7B0C7C && dword_7B0C7C->unkF54 == 75 && dword_75BFE8 == 1) {
        Prop *gas = sub_15BA10('GAS0');

        if (!gas) {
            if (dword_75BF0C)
                sub_2274C0(29, 0.0f);
        } else if (gas->roomNum == 80 && !dword_75BF0C) {
            sub_2274C0(42, 0.0f);
        }
    }
    if (dword_7B0C7C && dword_7B0C7C->unkF54 == 75) {
        Chr *chr = sub_277FE0();

        if (chr && g_pathNodes[chr->node].id == 1368) {
            if (!dword_75BF0C)
                sub_2274C0(31, 0.0f);
            else
                sub_227710(31, 0.0f);
        }
    }
    if (dword_7B0C7C && dword_7B0C7C->unkF54 == 68)
        sub_1EFE30();
    if (dword_7B0C7C && dword_7B0C7C->unkF54 == 43) {
        Prop *a = sub_15BA10('GUY1');
        Prop *b = sub_15BA10('GUY2');
        Prop *c = sub_15BA10('GUY3');

        if (!a && !b && !c)
            sub_2274C0(20, 0.0f);
    }
    if (dword_7B0C7C && (dword_7B0C7C->unkF54 == 2 || dword_7B0C7C->unkF54 == 3)) {
        Prop *a = sub_15BA10('DUMB');
        Prop *b = sub_15BA10('WALK');
        Prop *c = sub_15BA10('WILK');
        Prop *d = sub_15BA10('HIDE');

        if (!a && !b && !c && !d)
            sub_2274C0(21, 0.0f);
    }
    if (dword_7B0C7C && (dword_7B0C7C->unkF54 == 77 || dword_7B0C7C->unkF54 == 74 || dword_7B0C7C->unkF54 == 81))
        sub_1F0290();
    sub_1EAB10();
    sub_1F2810();
    sub_468A0(&dword_50025C, 0, 4, dword_4FFD5C * 0.01f, 50.0f, 1.0f, 0);
    sub_468A0(&dword_500260, 0, 930, dword_75BFEC * 0.01f, 50.0f, 1.0f, 0);
    sub_1F48A0();
    prop = propFindByName('WIND');
    if (prop) {
        prop->pos.x = dword_7B0CC0->unk27C.x;
        prop->pos.z = S32(&g_players[0], 0x1548) == 20 ? -12.5f : 0.0f;
    }
    if (dword_7B0CC0->unk27C.y > 5.2f)
        sub_119C40(1);
    else
        sub_119C40(0);
    if (emitterValid(dword_78E468)) {
        if ((g_roomVisible[91] || g_roomVisible[92] || g_roomVisible[93] || g_roomVisible[94])
            && dword_7B0CC0->room != 88 && dword_7B0CC0->room != 87)
            emitterSetPlayerMask(dword_78E468, 0xFFFF);
        else
            emitterSetPlayerMask(dword_78E468, 0);
    }
}

/* 'NKLC' is the clock of the missile; its part 812 is the smashed one */
void sub_1F73F0(void)
{
    KeyedProp *keyed = sub_B7600('NKLC');
    Prop *nuke = propFindByName('NUKE');

    if (keyed->prop->modelNum == 812 && keyed->prop->unk0D0 == 0.0f) {
        sub_A5CE0(keyed->prop, 3, sub_1EB240);
        sub_A5CE0(keyed->prop, 2, sub_1F2B00);
    } else if (keyed->prop->modelNum != dword_4FFE58[byte_7DE49A]) {
        if (keyed->prop->modelNum == 812)
            keyed->prop->health = 0.0f;
        sub_1EB1F0(nuke);
    } else if (nuke->mover->state != 4) {
        nuke->mover->speed = 0.0f;
        nuke->mover->state = 1;
    }
}

int sub_1EC840(Prop *prop, int event, Damage *by)
{
    int result = 0;

    switch (event) {
    case 4:
        if (by && by->type == 21) {
            sub_5F460(prop, 3050, 0.0f, 1.0f);
            result = -1;
        }
        break;
    case 1:
        if (by->type == 21)
            result = -1;
        break;
    }
    return result;
}

int sub_1EC890(Prop *prop, int event, Damage *by)
{
    int result = 0;

    switch (event) {
    case 4:
        if (by && by->type == 21) {
            sub_5F460(prop, 3049, 0.0f, 1.0f);
            result = -1;
        }
        break;
    case 1:
        if (by->type == 21)
            result = -1;
        break;
    }
    return result;
}

int sub_1EC8E0(void)
{
    if (!propFindByName('GAS0'))
        return dword_75BF0C == 1;
    return 0;
}

int sub_1EC900(void)
{
    int result = 1;
    Prop *prop = sub_15BA10('GAS0');

    if (prop)
        result = prop->roomNum == 76 && dword_75BF0C == 1 && prop->health > 0.0f;
    return result;
}

int sub_1EC940(void)
{
    int result = 1;
    Prop *prop = sub_15BA10('GAS1');

    if (prop)
        result = prop->roomNum == 76 && dword_75BF0C == 1 && prop->health > 0.0f;
    return result;
}

int sub_1EC980(void)
{
    int result = 1;
    Prop *prop = sub_15BA10('GAS0');

    if (prop) {
        if (prop->roomNum == 76)
            result = dword_75BF0C == 0;
        else
            result = 0;
    }
    return result;
}

int sub_1EC9C0(void)
{
    int result = 1;
    Prop *prop = sub_15BA10('GAS1');

    if (prop) {
        if (prop->roomNum == 76)
            result = dword_75BF0C == 0;
        else
            result = 0;
    }
    return result;
}

int sub_1ECA00(void)
{
    int result = 0;
    Prop *a = sub_15BA10('GAS0');
    Prop *b = sub_15BA10('GAS1');

    if (a && a->roomNum == 76)
        result = 1;
    if (b && b->roomNum == 76)
        result = 1;
    return result;
}

int sub_1ECA50(int unused)
{
    return sub_2273C0(2);
}

void sub_1ECF10(void)
{
    Vec3 pos;

    pos.x = -498.858704f;
    pos.y = -0.634999990f;
    pos.z = -2.33999991f;
    dword_75BEE8 = -1;
    sub_365500(&pos);
}

void sub_1ED6B0(Action *command)
{
    if (sub_234270(command))
        sub_2274C0(10, 0.0f);
}

void sub_1ED6D0(Action *command)
{
    Mover *data;
    Prop *prop = propFindByName('ARTR');

    if (prop && sub_234270(command)) {
        data = prop->mover;
        data->target = 0.0f - command->def->float0C;
        data->state = 1;
    }
}

void sub_1ED720(Action *command)
{
    Prop *prop = propFindByName('ARTR');

    if (prop && sub_234270(command))
        prop->mover->speed = 1.7f;
}

void sub_1ED760(Action *command)
{
    Mover *data;
    Prop *prop = propFindByName('ARTR');

    if (prop && sub_234270(command)) {
        data = prop->mover;
        data->target = data->pos = 0.0f - command->def->float0C;
        data->speed = 0.0f;
        data->state = 1;
    }
}

void sub_1EDAE0(Action *command)
{
    Prop *prop = propFindByName('ARTR');

    if (prop && sub_234270(command))
        prop->obj->shownParts = command->def->unk0C;
}

void sub_1EDB20(Action *command)
{
    Mover *data;
    Prop *prop = propFindByName('LPTR');

    if (prop && sub_234270(command)) {
        data = prop->mover;
        data->pos = command->def->float0C - 5.46f;
        if (command->def->float0C == 0.0f)
            data->pos = 0.0f;
        data->target = data->pos;
        data->speed = 0.0f;
    }
}

void sub_1EE2A0(Prop *prop)
{
    float dt = 1.0f / dword_4E8CEC;
    prop->unk0D0 += dt * dword_4E7944 * 230.399994f;
}

void sub_1EE580(Prop *prop)
{
    if (prop->body)
        sub_165D50(prop->body, sub_1EE3B0, 0);
}

void sub_1EE680(Prop *prop)
{
    if (prop->state == 2 || prop->state == 3)
        prop->state = 1;
    else
        prop->state = 2;
}

/* the counter of the silo: draws four digits that turn like those of a meter */
void sub_1EE6B0(Prop *prop)
{
    ObjPartTex *part = objMakePartTex(prop->obj);
    int div = 10000;
    int oldFilter = sub_19D70(1);
    int oldIndex = sub_1ED60(2);
    int oldBlend = sub_19650(0);
    int tex = S32(part, 144);
    int time, i, x;
    float y, all;
    char text[4];

    sub_1ED50(tex);
    sub_1F090(0, 0, 64, 32, 0, 0, g_texTable->info[tex].width * 16, g_texTable->info[tex].height * 16, 0x7F7F7F7F);
    sub_1ED60(1);
    textSetFont(22);
    time = (int)(sub_1EB980() * 100.0f);
    if (time < 0) {
        time = dword_75C004;
        prop->obj->shownParts &= ~15;
    } else {
        dword_75C004 = time;
        if (dword_7DE318 % dword_4E8CEC < dword_4E8CEC / 2)
            prop->obj->shownParts |= 15;
        else
            prop->obj->shownParts &= ~15;
    }
    i = 0;
    all = (float)time;
    for (x = 8; x < 72; i++, x += 16) {
        int n = time / div;
        unsigned int colour;
        float centre;

        sprintf(text, "%d", n % 10);
        textWidth(text);
        y = (all / div - n) * 22.5f;
        if (x != 56) {
            if (y > 20.25f)
                y = (y - 20.25f) * 10.0f;
            else
                y = 0.0f;
        }
        y += 4.75f;
        centre = (float)x;
        colour = i != 3 ? 0x7F7F7F4F : 0x7F3C3C4F;
        sub_41DC0(centre - textWidth(text) * 0.5f, y, text, colour);
        sprintf(text, "%d", (n - 1) % 10);
        textWidth(text);
        y += 22.5f;
        sub_41DC0(centre - textWidth(text) * 0.5f, y, text, colour);
        sprintf(text, "%d", (n + 1) % 10);
        textWidth(text);
        y -= 45.0f;
        sub_41DC0(centre - textWidth(text) * 0.5f, y, text, colour);
        div /= 10;
    }
    sub_18950(dword_50007C);
    sub_1A0D0(15, 0, 0, 64, 32, 0);
    sub_19D70(oldFilter);
    sub_1ED60(oldIndex);
    sub_19650(oldBlend);
    S32(part, 144) = dword_50007C;
    sub_363B20();
}

/* jitter a position along z */
void sub_1EE9E0(int unused, Vec3 *dst, Vec3 *src)
{
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
    dst->z += (syncRand() * (1.0f / 4294967296.0f) - 0.5f) * 6.5999999f;
}

void sub_1EFE30(void)
{
    Prop *a = sub_15BA10('JUM1');
    Prop *b = sub_15BA10('JUM2');
    Prop *c = sub_15BA10('JUM3');
    Prop *d = sub_15BA10('BJUM');

    if (!a && !b && !c && !d)
        sub_2274C0(7, 5.0f);
}

void sub_1EFE90(void)
{
    Chr *actor = sub_277FE0();
    Prop *a = sub_15BA10('FBN2');
    Prop *b = sub_15BA10('FBNN');

    if (actor) {
        int id = g_pathNodes[actor->node].id;
        if ((id == 1485 || id == 1486) && !a && !b)
            sub_2274C0(36, 0.0f);
    }
}

void sub_1F0300(void)
{
    sub_2274C0(30, 0.0f);
}

void sub_1F0A60(Prop *prop)
{
    Mover *data = prop->mover;

    data->unkE4 = 1.9f;
    data->unkA4 = 1.5f - data->unkA4;
    data->unk150 = data->unk150 <= 1 ? 2 : 1;
}

/* load what the level needs */
void sub_1F1C00(void)
{
    sub_A5E40(803);
    sub_A5E40(806);
    sub_A5E40(807);
    sub_A5E40(801);
    sub_A5E40(808);
    sub_A5E40(876);
    sub_A5E40(1859);
    sub_A5E40(1861);
    sub_A5E40(886);
    sub_A5E40(887);
    sub_A5E40(888);
    sub_A5E40(889);
    sub_A5E40(907);
    sub_A5E40(908);
    sub_A5E40(909);
    sub_A5E40(327);
    sub_A5E40(324);
    sub_A5E40(797);
    sub_A5E40(905);
    sub_A5E40(906);
    sub_A5E40(823);
    sub_A5E40(824);
    sub_A5E40(825);
    sub_A5E40(822);
    dword_78E3C4 = pakOpen("pak/slides.pak", 0, 1);
    sub_F4830(30);
    sub_45590(948);
    sub_45590(3179);
}

void sub_1F1D30(void)
{
    Prop *prop = dword_7B0C7C->prop;
    sub_D4B00(prop->player, sub_C6100('FLYB'), 0, 4, 11, 0);
}

void sub_1F1D60(void)
{
    Prop *prop = dword_7B0C7C->prop;
    sub_D4B00(prop->player, sub_C6100('PDXC'), 0, 2, 11, 0);
}

void sub_1F1E90(void)
{
    Prop *prop = g_players->prop;
    sub_12D350(prop->player->controller, 2, sub_3D7B0(4073), 0.0f);
}

void sub_1F20A0(void)
{
    if (dword_50025C >= 0) {
        sub_45460(dword_50025C);
        dword_50025C = -1;
    }
}

int sub_1F20C0(int event)
{
    Prop *rock = propFindByName('ROCK');
    Door *door;

    if (!rock)
        return 0;
    door = rock->door;
    if (event == 1) {
        dword_78E20C = S32(door, 0xAC);
        return 1;
    }
    if (event == 0)
        S32(door, 0xAC) = dword_78E20C;
    return 1;
}

void sub_1F24D0(void)
{
    int i;

    for (i = 0; i < 3; i++) {
        if (!off_4FFB68[i].unk04 && off_4FFB68[i].run(0)) {
            off_4FFB68[i].unk04 = 1;
            off_4FFB68[i].done = 0;
        }
        if (off_4FFB68[i].done) {
            off_4FFB68[i].run(3);
            off_4FFB68[i].done = 0;
        }
    }
}

void sub_1F2520(void)
{
    int i;

    for (i = 0; i < 3; i++)
        if (off_4FFB68[i].run(2))
            off_4FFB68[i].done = 1;
}

void sub_1F2550(void) { sub_6D0B0(); }

void sub_1F2560(void) { sub_1EAE30(); }

int sub_1F4460(Prop *prop, int event)
{
    int result = 0;

    if (event == 6) {
        prop->flags |= 0x20001;
        prop->maxHealth = prop->health = 50.0f;
        sub_9E720(prop, sub_1EF840);
        sub_17570(prop->chr, (__int64)8 << 32);
        prop->unk032 = 2;
        result = -1;
    }
    return result;
}

void sub_1F6620(void)
{
    Clock *pos;

    if (dword_79094C == 34) {
        pos = sub_98DA0();
        if (pos)
            dword_4FFE50 = pos->frame >= 2527 && pos->frame <= 2709 ? 0.0f : 4.0f;
    }
    sub_1F2810();
}

static __inline float tickLength(void)
{
    float dt = 1.0f / dword_4E8CEC;
    dt *= dword_4E7944;
    return dt;
}

void sub_1EBF90(Prop *prop)
{
    Prop *shut = propFindByName('SHUT');
    Mover *data = prop->mover;
    Door *door;

    FIELD(Prop *, data, 8)->timer -= tickLength();
    if (S32(data, 0x3C) == 2) {
        shut->mover->state = 3;
        shut->flags |= 0x4000000;
        data->angle -= tickLength() * 2.94f;
        FIELD(Prop *, data, 8)->flags018 |= 2;
        if (absf(data->angle) > 0.823) {
            data->angle = -0.823f;
            S32(data, 0x3C) = 1;
            dword_75BF0C = 0;
            dword_75BFF4 = 1;
            prop->flags &= ~0x4000000;
            sub_227710(39, 0.0f);
        }
        if ((door = sub_B0EA0('GSD1')) != 0) {
            if (!(door->flags & 2))
                sub_B2330(objFromId(&door->propId));
            door->flags |= 2;
        }
        if ((door = sub_B0EA0('GSD2')) != 0) {
            if (!(door->flags & 2))
                sub_B2330(objFromId(&door->propId));
            door->flags |= 2;
        }
    } else if (S32(data, 0x3C) == 3) {
        shut->mover->state = 2;
        shut->flags |= 0x4000000;
        data->angle -= tickLength() * -2.94f;
        FIELD(Prop *, data, 8)->flags018 |= 2;
        if (data->angle > 0.0f) {
            data->angle = 0.0f;
            S32(data, 0x3C) = 0;
            dword_75BF0C = 1;
            dword_75BFF4 = 0;
            prop->flags &= ~0x4000000;
            sub_2274C0(2, 0.0f);
            sub_2274C0(39, 0.0f);
        }
        if (dword_75BFE8) {
            door = sub_B0EA0('GSD1');
            if (door) {
                door->flags &= ~2;
                if (data->angle == 0.0f && sub_B0F90(objFromId(&door->propId)))
                    sub_B2270(objFromId(&door->propId), 0);
            }
        }
        door = sub_B0EA0('GSD2');
        if (door) {
            door->flags &= ~2;
            if (data->angle == 0.0f && sub_B0F90(objFromId(&door->propId)))
                sub_B2270(objFromId(&door->propId), 0);
        }
    }
}

void sub_1EC300(void)
{
    Vec3 dir, pos, box[2];
    int i;

    dir.x = 0.0f;
    dir.y = -1.0f;
    dir.z = 0.0f;
    pos.x = -444.4f;
    pos.y = 4.24f;
    pos.z = 0.0f;
    box[0].x = -454.28f;
    box[0].y = 1.16f;
    box[0].z = -3.16f;
    box[1].x = -434.88f;
    box[1].y = 4.25f;
    box[1].z = 3.16f;
    if (!emitterValid(dword_78E8E4)) {
        sub_111AE0(&dword_78E8E4, &dword_78ED40, 0x10000, &pos, &dir);
        emitterEnable(dword_78E8E4);
    }
    if (dword_75BF0C == 1) {
        emitterDisable(dword_78E8E4);
        if (dword_4FFE64 >= 0) {
            sub_45460(dword_4FFE64);
            dword_4FFE64 = -1;
        }
        sub_2274C0(28, 0.0f);
    } else {
        emitterEnable(dword_78E8E4);
        if (dword_4FFE64 < 0) {
            SoundRequest sound;
            sub_45390(&sound);
            sound.id = 920;
            dword_4FFE64 = sub_45820(&sound);
        }
        sub_227710(28, 0.0f);
    }
    emitterSetBounds(dword_78E8E4, 0, box);
    if (!dword_75BF0C)
        dword_75BFF8 += (1.0f / dword_4E8CEC) * 0.2f;
    else
        dword_75BFF8 -= (1.0f / dword_4E8CEC) * 0.2f;
    if (dword_75BFF8 > 1.0f)
        dword_75BFF8 = 1.0f;
    else if (dword_75BFF8 < 0.0f)
        dword_75BFF8 = 0.0f;
    if (dword_75BFF8 > 0.0f) {
        for (i = 0; i < dword_7B54E0[76]; i++) {
            Prop *prop = dword_7B5F00[76][i];
            if (prop->roomNum != 213 && !(prop->flags & 0x80000000) && prop->kind == 8 && prop->name != 'HTIP' &&
                (!prop->chr || prop->chr->index >= g_numPlayers)) {
                Damage hit;

                sub_B91F0(&hit);
                hit.target = prop;
                hit.amount = dword_75BFF8 * 0.01f;
                hit.unk14 = 21;
                hit.type = 21;
                hit.unk3C = 0x200800;
                hit.position = &prop->pos;
                hit.direction = &dir;
                sub_BB6C0(&hit);
            }
        }
    }
    for (i = 0; i < g_numPlayers; i++) {
        Player *player = &g_players[i];
        Prop *mask;

        if (i == 0)
            mask = propFindByName('GTLT');
        else
            mask = propFindByName('SHUT');
        if (mask) {
            if (!mask->unk268 && dword_75BFF8 > 0.0f) {
                mask->health = 15.0f;
                mask->maxHealth = 15.0f;
                mask->unk268 = messageAlloc();
                sub_12C830(mask->unk268, mask);
                player->target = mask;
            } else if (mask->unk268 && dword_75BFF8 > 0.0f && player->unkF54 == 76) {
                Vec3 at, up;

                at.x = 0.0f;
                at.y = 0.0f;
                at.z = 0.0f;
                up.x = 0.0f;
                up.y = -1.0f;
                up.z = 0.0f;
                mask->health -= dword_75BFF8 * 0.01f;
                if (mask->health < 0.0f) {
                    Damage hit;

                    mask->health = 0.0f;
                    sub_B91F0(&hit);
                    hit.target = player->prop;
                    hit.amount = dword_75BFF8 * 0.01f;
                    hit.unk14 = 21;
                    hit.type = 21;
                    hit.unk3C = 0x200800;
                    hit.position = &at;
                    hit.direction = &up;
                    sub_BB6C0(&hit);
                }
                player->target = mask;
            } else if (mask->unk268) {
                mask->health += 0.1f;
                player->target = mask;
                if (mask->health >= 15.0f) {
                    mask->health = 15.0f;
                    player->target = 0;
                }
            }
        }
    }
}

void sub_1ED340(Damage *hit)
{
    Prop *list[16];
    Vec3 middle, push;
    float share;
    int n, i;

    if ((hit->weapon && hit->weapon->player) || (hit->attacker && hit->attacker->player)) {
        n = propGroupList('FBRL', list, 16);
        if (n) {
            middle.x = 0.0f;
            middle.y = 0.0f;
            middle.z = 0.0f;
            i = n;
            do {
                i--;
                middle.x = middle.x + sub_1679D0(list[i]->body)[0];
                middle.y = sub_1679D0(list[i]->body)[1] + middle.y;
                middle.z = sub_1679D0(list[i]->body)[2] + middle.z;
            } while (i);
            share = 1.0f / n;
            middle.x *= share;
            middle.y *= share;
            middle.z *= share;
            i = n;
            while (i) {
                int body;
                float *pos;
                float scale;

                i--;
                body = list[i]->body;
                pos = sub_1679D0(body);
                bodySetFlags(body, bodyGetFlags(body) & ~0x400000 | 0x100);
                sub_9E720(list[i], sub_172170);
                sub_A5CE0(list[i], 7, sub_168500);
                list[i]->health = 0.0f;
                list[i]->maxHealth = 0.0f;
                sub_2274C0(37, 0.0f);
                if (syncRand() % 3 == 0) {
                    sub_A5CE0(list[i], 3, sub_1ED220);
                    list[i]->timer = (syncRand() * 2.3283064e-10f) * (dword_4FFE78 - dword_4FFE74) + dword_4FFE74;
                }
                push.x = pos[0] - middle.x;
                push.y = pos[1] - middle.y;
                push.z = pos[2] - middle.z;
                push.x = dword_75BFFC * push.x;
                push.y = dword_4FFE6C * push.y;
                push.z = (pos[1] + 2.6100001f) * dword_4FFE70 * absf(push.z);
                scale = (syncRand() * 2.3283064e-10f) * 5.0f + 10.0f;
                push.x *= scale;
                push.y *= scale;
                push.z *= scale;
                sub_167CE0(body, &push);
            }
        }
    }
}

#define DISTSQ(a, b) (((a)->x - (b)->x) * ((a)->x - (b)->x) + ((a)->y - (b)->y) * ((a)->y - (b)->y) + ((a)->z - (b)->z) * ((a)->z - (b)->z))

int sub_1EE3B0(int body, Contact *contact, float friction, float speed, Vec3 *v, float impulse)
{
    if (dword_7DE318 != dword_75C000 && contact) {
        if (&contact->normal && DISTSQ(&dword_75BFC8, &contact->pos) > 0.040000003f) {
            Prop *prop = sub_1656B0(body);

            if (DISTSQ(&contact->pos, &prop->pos) < 0.090000004f) {
                Vec3 from, dir;

                dir.x = 0.0f - contact->normal.x;
                dir.y = 0.0f - contact->normal.y;
                dir.z = 0.0f - contact->normal.z;
                from.x = contact->pos.x - dir.x * 0.1f;
                from.y = contact->pos.y - dir.y * 0.1f;
                from.z = contact->pos.z - dir.z * 0.1f;
                sub_1128C0(texGetId(950), 1, 0x7F3F3F3F, 0, 0.55f, 1, sub_C3C50(&from, 0.0f, 0.0f), &from, &dir);
                dword_75BFC8.x = contact->pos.x;
                dword_75BFC8.y = contact->pos.y;
                dword_75BFC8.z = contact->pos.z;
                dword_75C000 = dword_7DE318;
            }
        }
    }
    return 0;
}

static __forceinline void vecScaleBy(Vec3 *v, float s)
{
    v->x *= s;
    v->y *= s;
    v->z *= s;
}

static __forceinline void vecAddScaled(Vec3 *v, Vec3 *d, float s)
{
    v->x += s * d->x;
    v->y += s * d->y;
    v->z += s * d->z;
}

static __forceinline float limited(float x, float lo, float hi)
{
    return LIMIT(x, lo, hi);
}

/* the helicopter in front of the silo (guess): follows a player, swings and fires from two pods in turn.
   NONMATCHING: 7 instructions, size exact: at 1EF1D7 and 1EF1F5 the time and the thrust (z and x) are multiplied the other way round,
   the same product (only which of two NaNs stays could differ).
   DIFFERENCE, the brackets of WRAP and those round the products of turn and tilt (as nod has them) are guesses: without them instructions at 1EEF95, 1EF04B and 1EF0AE stand
   elsewhere. With the three axes of the thrust written out in place of vecScaleBy, 1EF1D7 and 1EF1F5 come right and the place of x, at 1EF244, is turned.
   Differential test INCOMPLETE (instruction limit; no difference with seeds 1, 77 and 5303); 300 runs on made-up valid records the same, 12 of 12 mistakes planted in the damping and the motion seen */
void sub_1EEBD0(Prop *prop)
{
    Mtx m;
    Vec3 pos, down, goal;
    float thrust, pitch, yaw, roll, nod, turn, tilt, dt, dx, dy, dz;
    int who = 0, i;

    down.x = 0.0f;
    down.y = -0.979796f;
    down.z = -0.2f;
    if (byte_7DE455 == 10 && g_numPlayers > 1 && g_players[0].place.x > g_players[1].place.x)
        who = 1;
    if (!HANGER.unk4C) {
        if (g_players[who].place.x > dword_500088)
            return;
        HANGER.unk4C = 1;
        g_players[0].target = prop;
        sub_2274C0(41, 0.0f);
    }
    sub_A14B0(&m, prop, 0, 0);
    pos.x = prop->obj->mtx[316];
    pos.y = prop->obj->mtx[317];
    pos.z = prop->obj->mtx[318];
    matRotateVec(&m, &pos);
    pos.x += HANGER.pos.x;
    pos.y += HANGER.pos.y;
    pos.z += HANGER.pos.z;
    matRotateVec(&m, &down);
    pos.x -= down.x * 0.3f;
    pos.y -= down.y * 0.3f;
    pos.z -= down.z * 0.3f;
    emitterSetPos(HANGER.emitter, &pos);
    emitterSetRot(HANGER.emitter, &down);
    thrust = randomFloat() * 6.0f - 3.0f + 9.8f;
    if (prop->health < 0.0f) {
        thrust *= 4.0f;
        sub_10EB10(HANGER.emitter, 12.0f, 4.0f);
    }
    vecSet(&HANGER.thrust, (0.0f - thrust) * down.x, (0.0f - thrust) * down.y, (0.0f - thrust) * down.z);
    if (HANGER.pos.y > 10.0f && prop->health > 0.0f) {
        HANGER.thrust.y *= 0.5f;
    } else if (HANGER.pos.y < 7.0f) {
        vecScaleBy(&HANGER.thrust, 3.0f);
    }
    goal.x = g_players[who].unk0B4.x - dword_500094;
    goal.y = 10.0f;
    goal.z = 0.0f;
    dx = goal.x - HANGER.pos.x;
    dy = goal.y - HANGER.pos.y;
    dz = goal.z - HANGER.pos.z;
    yaw = (float)atan2(g_players[who].unk0B4.x - HANGER.pos.x, g_players[who].unk0B4.z - HANGER.pos.z) * 57.295776f;
    pitch = (m.m[2][0] * dx + m.m[2][1] * dy + m.m[2][2] * dz) * dword_500098;
    yaw = limited(yaw, 90.0f - dword_5000B8, dword_5000B8 + 90.0f);
    nod = DIFFERENCE(prop->unk0C0, pitch);
    roll = 0.0f - (m.m[0][0] * dx + m.m[0][1] * dy + m.m[0][2] * dz) * dword_50009C;
    prop->unk0E0 -= (WRAP(nod) * (1.0f / dword_4E8CEC) * dword_4E794C) * dword_5000A0;
    turn = DIFFERENCE(prop->heading, yaw);
    prop->unk0E4 -= (WRAP(turn) * (1.0f / dword_4E8CEC) * dword_5000A4) * dword_4E794C;
    tilt = DIFFERENCE(prop->unk0C8, roll);
    prop->unk0E8 -= (WRAP(tilt) * (1.0f / dword_4E8CEC) * dword_5000A8) * dword_4E794C;
    for (i = 0; i < dword_4E7944; i++) {
        float x = HANGER.speed.x * dword_5000AC;
        float y = HANGER.speed.y * dword_5000AC;
        float z = HANGER.speed.z * dword_5000AC;

        HANGER.speed.x = x;
        HANGER.speed.y = y;
        HANGER.speed.z = z;
    }
    dt = (1.0f / dword_4E8CEC) * dword_4E794C;
    vecAddScaled(&HANGER.speed, &HANGER.thrust, dt);
    HANGER.speed.y -= dt * 9.8f;
    vecSet(&HANGER.pos, HANGER.pos.x + dt * HANGER.speed.x, HANGER.pos.y + dt * HANGER.speed.y, HANGER.pos.z + dt * HANGER.speed.z);
    prop->pos.x = HANGER.pos.x;
    prop->pos.y = HANGER.pos.y;
    prop->pos.z = HANGER.pos.z;
    for (i = 0; i < dword_4E7944; i++) {
        vecScaleBy((Vec3 *)&prop->unk0E0, dword_5000B0);
    }
    prop->unk0C0 += ((1.0f / dword_4E8CEC) * prop->unk0E0) * dword_4E794C;
    prop->unk0C0 = limited(prop->unk0C0, 0.0f - dword_5000B4, dword_5000B4);
    prop->heading += ((1.0f / dword_4E8CEC) * dword_4E794C) * prop->unk0E4;
    prop->unk0C4 = prop->heading;
    prop->unk0C8 += ((1.0f / dword_4E8CEC) * dword_4E794C) * prop->unk0E8;
    prop->unk0C8 = limited(prop->unk0C8, 0.0f - dword_5000BC, dword_5000BC);
    HANGER.reload -= (1.0f / dword_4E8CEC) * dword_4E794C;
    if (HANGER.reload < 0.0f && prop->health >= 0.0f) {
        Mtx turn;
        Vec3 left, right, dir, to;

        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 1.0f;
        left.x = prop->obj->mtx[268];
        left.y = prop->obj->mtx[269];
        left.z = prop->obj->mtx[270];
        matRotateVec(&m, &left);
        left.x += HANGER.pos.x;
        left.y += HANGER.pos.y;
        left.z += HANGER.pos.z;
        right.x = prop->obj->mtx[204];
        right.y = prop->obj->mtx[205];
        right.z = prop->obj->mtx[206];
        matRotateVec(&m, &right);
        right.x += HANGER.pos.x;
        right.y += HANGER.pos.y;
        right.z += HANGER.pos.z;
        matFromEuler(&turn, 0.0f, prop->heading * 0.017453292f, prop->unk0C8 * 0.017453292f);
        matRotateVec(&turn, &dir);
        to.x = g_players[who].unk0B4.x - left.x;
        to.y = g_players[who].unk0B4.y - left.y;
        to.z = g_players[who].unk0B4.z - left.z;
        to.x -= 0.3f;
        normalize(&to);
        if (to.z * dir.z + to.y * dir.y + to.x * dir.x > 0.9f) {
            dir.x = to.x;
            dir.y = to.y;
            dir.z = to.z;
        }
        if (!HANGER.nextPod) {
            sub_DFFA0(2, 2.0f, &left, &dir, prop->id, 0);
            left.x += dir.x * 0.6f;
            left.y += dir.y * 0.6f;
            left.z += dir.z * 0.6f;
            sub_EA9C0(53, &left, &dir, 0.25f, prop, 0, 6, 0, prop->roomNum, 0, 2, 0);
        } else {
            sub_DFFA0(2, 2.0f, &right, &dir, prop->id, 0);
            right.x += dir.x * 0.6f;
            right.y += dir.y * 0.6f;
            right.z += dir.z * 0.6f;
            sub_EA9C0(53, &right, &dir, 0.25f, prop, 0, 6, 0, prop->roomNum, 0, 2, 0);
        }
        soundPlayAt(915, &prop->pos);
        HANGER.nextPod = 1 - HANGER.nextPod;
        HANGER.reload += randomFloat() * dword_50008C + dword_500090;
    }
    sub_468A0(&prop->sound22C, sub_A5A60(prop), 916, 1.2f, 50.0f, 1.0f, 0);
}

void sub_1EF840(Damage *hit)
{
    Prop *prop = unk_78F000.prop;

    if (prop && prop->health >= 0.0f && hit->direction && hit->position && unk_78F000.unk4C == 1) {
        Vec3 turn, centre;
        float x, y, z;

        centre.x = prop->pos.x;
        centre.y = prop->pos.y;
        centre.z = prop->pos.z;
        x = hit->position->x - centre.x;
        y = hit->position->y - centre.y;
        z = hit->position->z - centre.z;

        turn.x = hit->direction->z * y - hit->direction->y * z;
        turn.y = hit->direction->x * z - hit->direction->z * x;
        turn.z = hit->direction->y * x - hit->direction->x * y;
        turn.x = dword_5000C4 * turn.x;
        turn.z = dword_5000C8 * turn.z;
        prop->unk0E0 += hit->amount * dword_5000C0 * turn.x;
        prop->unk0E4 += hit->amount * dword_5000C0 * turn.y;
        prop->unk0E8 += hit->amount * dword_5000C0 * turn.z;
        prop->health -= hit->amount;
        if (prop->health <= 35.0f)
            sub_2274C0(18, 0.0f);
        if (prop->health <= 15.0f)
            sub_2274C0(19, 0.0f);
        if (prop->health < 0.0f) {
            Vec3 at, a, b, c, move, up;
            Prop *other;

            at.x = -622.84f;
            at.y = 3.44f;
            at.z = -1.18f;
            a.x = -585.2f;
            a.y = 4.47f;
            a.z = -2.41f;
            b.x = -589.0f;
            b.y = 4.47f;
            b.z = -2.41f;
            c.x = -593.0f;
            c.y = 4.47f;
            c.z = -2.41f;
            move.x = 10.0f;
            move.y = 0.0f;
            move.z = 0.0f;
            up.x = 0.0f;
            up.y = 1.0f;
            up.z = 0.0f;
            other = propFindByName('FTWL');
            if (other)
                propFree(other);
            sub_10EB90(dword_78DF50, 0.0f);
            sub_10EB90(dword_78DF54, 0.0f);
            sub_10EB90(dword_78DF58, 0.0f);
            g_players[0].target = 0;
            sub_2274C0(4, 0.0f);
            sub_111AE0(&dword_78E468, &dword_78E900, 0x1000, &at, &up);
            sub_10E9A0(dword_78E468, &move);
            emitterEnable(dword_78E468);
            sub_111AE0(0, &dword_78EF60, 0, &a, &up);
            sub_10E9D0(&move);
            sub_111AE0(0, &dword_78EF60, 0, &b, &up);
            sub_10E9D0(&move);
            sub_111AE0(0, &dword_78EF60, 0, &c, &up);
            sub_10E9D0(&move);
        }
    }
}

void sub_1EFBA0(Prop *prop)
{
    Prop *boss = sub_15BA10('BOSS');

    if (boss) {
        Vec3 pos, dir;

        dir.x = 0.0f;
        dir.y = -0.979796f;
        dir.z = -0.2f;
        prop->unk0B8 += tickLength();
        unk_78F000.prop = prop;
        unk_78F000.pos.y += tickLength() * prop->unk0B8;
        pos.x = prop->obj->mtx[316];
        pos.y = prop->obj->mtx[317];
        pos.z = prop->obj->mtx[318];
        matRotateVec(prop->matrix, &pos);
        pos.x += unk_78F000.pos.x;
        pos.y += unk_78F000.pos.y;
        pos.z += unk_78F000.pos.z;
        matRotateVec(prop->obj->mtx + 19 * 16, &dir);
        if (!emitterValid(unk_78F000.emitter)) {
            sub_378530((int *)&unk_78F000.emitter, 32, &pos, &dir, 0, 0x1000, 0, 1.0f, 0.75f, 0.75f, 0);
            emitterSetLength(unk_78F000.emitter, 3.4028235e38f);
        }
        emitterEnable(unk_78F000.emitter);
        emitterSetPos(unk_78F000.emitter, &pos);
        emitterSetRot(unk_78F000.emitter, &dir);
        prop->pos.x = unk_78F000.pos.x;
        prop->pos.y = unk_78F000.pos.y;
        prop->pos.z = unk_78F000.pos.z;
        prop->unk0C0 = 0.0f;
        prop->heading = -90.0f;
        prop->unk0C4 = -90.0f;
        prop->unk0C8 = 0.0f;
        boss->flags |= 1;
        boss->roomNum = 213;
        prop->flags |= 1;
        if (unk_78F000.pos.y > 12.0f) {
            propFree(prop);
            emitterRelease(unk_78F000.emitter);
            unk_78F000.prop = 0;
            sub_17570(boss->chr, 0x400000);
        }
    } else {
        prop->flags &= ~1;
    }
}

#define FADE(FROM, TO, end) \
    { int from = FROM, to = TO; \
    if (frame >= from && frame < to) { \
        data->state = 4; \
        data->pos = (float)(((to - frame) << 8) / (to - from)); \
    } else if (frame >= to && frame <= end) { \
        data->pos = 0.0f; \
    } }

void sub_1EFEF0(float time)
{
    if ((g_players[0].prop && g_players[0].unkF54 == 76) ||
        (g_numPlayers > 1 && g_players[1].prop && g_players[1].unkF54 == 76)) {
        Prop *shut = propFindByName('SHUT');
        Mover *data = shut->mover;
        int frame = (int)(dword_4D1994 * time);
        Prop *prop;
        Door *door;

        shut->flags |= 0x4000000;
        FADE(dword_5000CC, dword_5000D0, dword_5000D4)
        FADE(dword_5000D8, dword_5000DC, dword_5000E0)
        FADE(dword_5000E4, dword_5000E8, dword_5000EC)
        FADE(dword_5000F0, dword_5000F4, dword_5000F8)
        FADE(dword_5000FC, dword_500100, dword_500104)
        if (frame > 92) {
            door = sub_B0EA0('GSD1');
            if (door) {
                if (!(door->flags & 2))
                    sub_B2330(propFromId(&door->propId));
                door->flags |= 2;
            }
            door = sub_B0EA0('GSD2');
            if (door) {
                if (!(door->flags & 2))
                    sub_B2330(propFromId(&door->propId));
                door->flags |= 2;
            }
        }
        if (frame < 3460) {
            dword_75C00C = 0;
            dword_75C010 = 0;
        }
        if (frame > 4270 && !dword_75C00C) {
            KeyedProp *keyed = sub_B7600('TRST');
            if (dword_7B0C7C)
                sub_B88D0(FIELD(Prop *, keyed, 8), dword_7B0C7C->prop);
            else
                sub_B88D0(FIELD(Prop *, keyed, 8), 0);
            dword_75C00C = 1;
        }
        if (frame > 3491 && !dword_75C010) {
            prop = propFindByName('NUKE');
            if (prop) {
                prop->mover->state = 0;
            } else {
                dword_78ECE0.state = 0;
                dword_78ECE0.pos = 0.0f;
                dword_78ECE0.target = 0.0f;
                off_4FFB68[1].done = 1;
            }
            dword_75C010 = 1;
        }
        prop = propFindByName('KHDR');
        if (prop) {
            if (frame >= 871 && frame < 1150)
                prop->pos.y = (prop->unk1C0.y * 2.0f) * (float)(frame - 871) * 0.0035842294f + prop->unk0AC;
            else if (frame >= 1150)
                propFree(prop);
        }
        if (frame == 4325)
            igcsSetSeen(4);
    }
}

void sub_1F0AB0(Prop *prop)
{
    Mover *data = prop->mover;
    float dt = 1.0f / dword_4E8CEC;
    float step;

    dt *= dword_4E794C;
    step = 0.0f;
    if (!emitterValid(FIELD(Emitter *, data, 0x128))) {
        Mtx m;
        Vec3 pos, dir;
        float length;

        sub_A14B0(&m, prop, 1, 0);
        pos.x = partPoints(prop->obj->model, 0)[2].x;
        pos.y = partPoints(prop->obj->model, 0)[2].y;
        pos.z = partPoints(prop->obj->model, 0)[2].z;
        matTransformPoint(&m, &pos);
        dir.x = 0.0f - ((float *)&m)[4];
        dir.y = 0.0f - ((float *)&m)[5];
        dir.z = 0.0f - ((float *)&m)[6];
        length = partPoints(prop->obj->model, 0)[2].y - partPoints(prop->obj->model, 0)[4].y;
        sub_111AE0(&FIELD(Emitter *, data, 0x128), &dword_78E860, 4, &pos, &dir);
        sub_10EB90(FIELD(Emitter *, data, 0x128), 0.05f);
        emitterSetRooms(FIELD(Emitter *, data, 0x128), prop->numRooms, prop->rooms);
        emitterSetGround(FIELD(Emitter *, data, 0x128), pos.y - length);
        sub_10EB10(FIELD(Emitter *, data, 0x128), 0.5f, 0.1f);
    }
    if (data->unkA4 > 0.0f) {
        data->unkA4 -= dt;
        step = (sineOf((data->unkA4 * 0.6666667f) * 15.707964f) + 1.3f) * data->unkE4 * dt;
    }
    switch (data->unk150) {
    case 1:
        FIELD(float, data, 0xE0) -= step;
        sub_10EB90(FIELD(Emitter *, data, 0x128), (data->unkA4 * 0.6666667f));
        sub_10EB10(FIELD(Emitter *, data, 0x128), 1.0f, (data->unkA4 * 0.6666667f));
        if (data->unkA4 <= 0.0f) {
            sub_10EB90(FIELD(Emitter *, data, 0x128), 0.05f);
            sub_10EB10(FIELD(Emitter *, data, 0x128), 0.5f, 0.1f);
            data->unk150 = 0;
            data->unkA4 = 0.0f;
        }
        break;
    case 2:
        FIELD(float, data, 0xE0) += step;
        sub_10EB90(FIELD(Emitter *, data, 0x128), 1.0f - (data->unkA4 * 0.6666667f));
        sub_10EB10(FIELD(Emitter *, data, 0x128), 1.0f, 1.0f - (data->unkA4 * 0.6666667f));
        if (data->unkA4 <= 0.0f) {
            data->unk150 = 3;
            data->unkA4 = 0.0f;
        }
        break;
    }
}
void sub_1EB240(Prop *prop)
{
    prop->unk0D0 += tickLength() * 1.5707964f;
    if (prop->unk0D0 > 1.5707964f)
        prop->unk0D0 = 1.5707964f;
    if (prop->health != 1.0f) {
        prop->health += tickLength() * 0.02f;
        if (prop->health > 0.01f)
            prop->health = 0.01f;
    }
}

