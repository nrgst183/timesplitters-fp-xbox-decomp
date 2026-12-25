/* 0x2498C0 - 0x24C6A0, state of game modes 1 and 60 */
#include <math.h>
#include <string.h>
#include "j.h"
#include "game.h"
#include "level.h"
#include "maths.h"
#include "sound.h"
#include "effects.h"
#include "system.h"
#include "boxes.h"
#include "random.h"
#include "cpu.h"
#include "rooms.h"
#include "draw.h"
#include "texture.h"
#include "weapons.h"
#include "physics.h"
#include "actors.h"
#include "curves.h"
#include "hits.h"
#include "contact.h"

typedef struct Turret {         /* 320 bytes */
    int   state;                /* 0x00 1, 2: destroyed or used up */
    int   rooms[5];             /* 0x04 the size is a guess */
    int   room;                 /* 0x18 one of ModeState.units */
    Vec3  pos;                  /* 0x1C */
    float box[6];               /* 0x28 for sub_4A210; the size is a guess */
    Vec3  unk40;                /* 0x40 */
    float unk4C;                /* 0x4C an angle */
    float unk50;                /* 0x50 */
    Vec3  axis;                 /* 0x54 he turns round it */
    float unk60, unk64, unk68;  /* 0x60 */
    Emitter *light;             /* 0x6C */
    Vec3  trail[2][8];          /* 0x70 where both ends of the model were */
    unsigned char alpha[8];     /* 0x130 how bright they were */
    unsigned short next;        /* 0x138 the entry to be written next */
    unsigned char full;         /* 0x13A all eight are in use */
    char  ticks;                /* 0x13B */
    int   frame;                /* 0x13C dword_7DE318 when they were written */
} Turret;
ASSERT_SIZE(Turret, 320);
typedef struct Goal { float unk0, unk4, unk8; } Goal;

typedef struct ModeState {
    int   units[5];             /* 0x00 0x78B6A0 */
    int   numUnits;             /* 0x14 */
    Vec3  centre;               /* 0x18 the place they fly round */
    Vec3  speed;                /* 0x24 its speed */
    int   unk30;
    int   started;              /* 0x34 */
    float unk38;
    Vec3  goal;                 /* 0x3C where they are to go, when unk48 is set */
    int   unk48;
    float unk4C;
    Vec3  unk50;                /* 0x50 a place they keep away from while unk4C runs */
    int   numTurrets;           /* 0x5C */
    int   unk60;
    int   unk64;
    float volume;               /* 0x68 */
    Vec3  soundPos;             /* 0x6C */
} ModeState;

extern ModeState dword_78B6A0;
extern Turret *dword_78B718;
extern Goal  unk_51AF4C[5];

void  sub_249C00(Goal *);

void sub_2498C0(void)
{
    memset(dword_78B718, 0, 5 * sizeof(Turret));
    memset(&dword_78B6A0, 0, sizeof(ModeState));
    dword_78B6A0.centre.x = 0;
    dword_78B6A0.centre.y = 0.5f;
    dword_78B6A0.centre.z = 6.0f;
    dword_78B6A0.speed.x = 0;
    dword_78B6A0.speed.y = 0;
    dword_78B6A0.speed.z = 0;
    dword_78B6A0.started = 0;
    dword_78B6A0.unk38 = 0;
    dword_78B6A0.unk48 = 0;
    dword_78B6A0.unk64 = -1;
}

void sub_249940(int unit)
{
    dword_78B6A0.units[dword_78B6A0.numUnits] = unit;
    dword_78B6A0.numUnits++;
}

static __forceinline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

/* -1 to 1; not the one of randomSigned.h: without brackets round the product, sub_249C00 does not match with that */
static __forceinline float randomSigned(void)
{
    return (syncRand() * 2.3283064e-10f - 0.5f) * 2.0f;
}

#define T dword_78B718[n]

/* puts a new one at a place, or uses one again that is destroyed. */
void sub_249C00(Goal *at)
{
    int i, n = -1;                      /* the last one that is destroyed */
    float len2;
    Turret *t;
    Prop *model;
    for (i = 0; i < dword_78B6A0.numTurrets; i++) {
        if (dword_78B718[i].state == 2)
            n = i;
    }
    if (n == -1) {
        if (dword_78B6A0.numTurrets > 5)
            return;
        n = dword_78B6A0.numTurrets++;
    }
    T.pos.x = randomSigned();
    T.pos.y = randomSigned();
    T.pos.z = randomSigned();
    T.pos.y = 0.0f;
    T.pos.x = at->unk0;
    T.pos.y = at->unk4;
    T.pos.z = at->unk8;
    T.unk40.x = randomSigned();
    T.unk40.y = randomSigned();
    T.unk40.z = randomSigned();
    T.unk40.x *= 0.5f;
    T.unk40.y *= 0.5f;
    T.unk40.z *= 0.5f;
    T.unk40.z = absf(T.unk40.y) - 0.7f;
    len2 = T.unk40.x * T.unk40.x + T.unk40.y * T.unk40.y + T.unk40.z * T.unk40.z;
    if (len2 > 0.0000001f) {
        float inv = divSqrt(1.0f, len2);
        T.unk40.x *= inv;
        T.unk40.y *= inv;
        T.unk40.z *= inv;
    }
    T.unk40.x *= 3.0f;
    T.unk40.y *= 3.0f;
    T.unk40.z *= 3.0f;
    T.unk4C = randomFloat() * 6.2831855f;
    T.unk50 = randomFloat() * 4.0f + 0.25f;
    T.unk60 = 0.0f;
    T.unk64 = 1.0f;
    T.unk68 = 4.0f;
    T.state = 0;
    t = &T;
    model = propFindByName('WRTH');
    t->box[0] = model->centre.x + t->pos.x - model->unk1C0.x;
    t->box[3] = model->centre.x + model->unk1C0.x + t->pos.x;
    t->box[1] = t->pos.y + model->centre.y - model->unk1C0.y;
    t->box[4] = model->unk1C0.y + t->pos.y + model->centre.y;
    t->box[2] = t->pos.z + model->centre.z - model->unk1C0.z;
    t->box[5] = t->pos.z + model->centre.z + model->unk1C0.z;
    model = propFindByName('WRTH');
    t = &T;
    if (model) {
        bgFindRooms(0, (Vec3 *)t->box, t->rooms, 5);
        for (i = 0; i < dword_78B6A0.numUnits; i++) {
            if (t->rooms[0] == dword_78B6A0.units[i]) {
                t->room = t->rooms[0];
                return;
            }
        }
        t->room = dword_78B6A0.units[0];
    }
}

#undef T

void sub_24A0C0(float x, float y, float z)
{
    Goal g;
    g.unk0 = x;
    g.unk4 = y;
    g.unk8 = z;
    sub_249C00(&g);
}

void sub_24A100(void)
{
    int i;
    for (i = 0; i < 5; i++)
        sub_249C00(&unk_51AF4C[i]);
    dword_78B6A0.started = 1;
}

void sub_24A130(void)
{
    if (!dword_78B6A0.started)
        dword_78B6A0.started = 1;
}

int sub_24A150(void)
{
    switch (dword_79094C) {
    case 1:
    case 60:
        return 1;
    }
    return 0;
}

void sub_24A170(int a)
{
    dword_78B6A0.unk60 = a;
}

void sub_24A180(void)
{
    dword_78B718 = memAllocAligned(32, 5 * sizeof(Turret), 1);
    sub_2498C0();
}

#define ASPECT (((float)dword_4E8CF4 / (float)dword_4C045C) / ((float)dword_4E8CF0 / (float)dword_4C0458))
#define PART_POINTS(model, part) FIELD(Vec3 *, (char *)(model) + ((part) - S32(model, 0)) * 200, 120)

static __forceinline void turretNormalise(Vec3 *v)
{
    float square = (v->z * v->z) + (v->y * v->y) + (v->x * v->x);

    if (square > 0.0000001f) {
        float inv = divSqrt(1.0f, square);

        v->x = inv * v->x;
        v->y = inv * v->y;
        v->z = inv * v->z;
    }
}

/* one of the two arms of a turret has moved on: where its end is now */
static __forceinline void turretNext(Turret *t, unsigned char alpha)
{
    t->alpha[t->next++] = alpha;
    if (t->next >= 8) {
        t->next = 0;
        t->full = 1;
    }
    t->frame = dword_7DE318;
}

/* draws the turrets, all with the model 'WRTH', and the light that both ends leave behind */
void sub_24A1A0(void)
{
    int i;

    for (i = 0; i < dword_78B6A0.numUnits; i++) {
        if (g_roomVisible[dword_78B6A0.units[i]]) {
            Prop *prop;

            if (!dword_78B6A0.started || !(dword_78B6A0.unk38 > 0.5f))
                return;
            prop = propFindByName('WRTH');
            if (!prop)
                return;
            if (!modelIsPlaying(prop, 318))
                sub_5F460(prop, 318, 0.0f, 1.0f);
            for (i = 0; i < dword_78B6A0.numTurrets; i++) {
                Turret *t = &dword_78B718[i];
                Vec3 side, up, at;
                int moves = t->frame != dword_7DE318 && (t->ticks += dword_4E7944) != 0;
                float size = 1.0f;

                if (t->state != 2) {
                    float light, scale;
                    unsigned char alpha;
                    int count, k, n;

                    side.x = t->unk40.z - t->unk40.y * 0.0f;
                    side.y = t->unk40.x * 0.0f - t->unk40.z * 0.0f;
                    side.z = t->unk40.y * 0.0f - t->unk40.x;
                    turretNormalise(&side);
                    up.x = t->unk40.x;
                    up.y = t->unk40.y;
                    up.z = t->unk40.z;
                    turretNormalise(&up);
                    sub_152CF0(prop->matrix, &side, &up);
                    if (t->state == 1)
                        size = t->unk68 * 0.25f;
                    scale = size * 0.3f;
                    matScaleColumns((float *)prop->matrix, scale, scale, scale);
                    prop->pos.x = t->pos.x;
                    prop->pos.y = t->pos.y;
                    prop->pos.z = t->pos.z;
                    if (t->unk64 > 0.0f) {
                        sub_19D70(1);
                        prop->flags = prop->flags & ~0x1000 | 0x200001;
                        prop->unk014 = 0;
                        sub_19650(4);
                        sub_8F950(prop->obj, 0, 0);
                        sub_19650(10);
                        sub_8F950(prop->obj, 2, 0);
                        sub_19650(2);
                        sub_8F950(prop->obj, 1, 0);
                        prop->flags &= ~0x200001;
                        if (t->unk64 < 1.0f) {
                            prop->flags018 &= ~4;
                            prop->obj->unk1F8 = -1;
                        }
                    }
                    light = 0.0f - (dword_7B0CC0->unk334.z * up.z + dword_7B0CC0->unk334.y * up.y + dword_7B0CC0->unk334.x * up.x);
                    if (!(light > 0.0f))
                        light = 0.0f;
                    alpha = (unsigned char)(light * 127.0f);
                    if (alpha > 0) {
                        unsigned int bright, dim;

                        sub_19650(2);
                        sub_19D70(2);
                        sub_1D3E0(4, texGetId(658), ASPECT, dword_7B0CC0->unk268 * 0.1953125f, 1.0f, 200.0f, 0, 1);
                        at.x = PART_POINTS(prop->obj->model, 0)[0].x;
                        at.y = PART_POINTS(prop->obj->model, 0)[0].y;
                        at.z = PART_POINTS(prop->obj->model, 0)[0].z;
                        matRotateVec(prop->matrix, &at);
                        at.x += prop->pos.x;
                        at.y += prop->pos.y;
                        at.z += prop->pos.z;
                        if (moves) {
                            t->trail[0][t->next].x = at.x;
                            t->trail[0][t->next].y = at.y;
                            t->trail[0][t->next].z = at.z;
                        }
                        bright = alpha << 24 | 0x7F;
                        sub_1D5F0(at.x, at.y, at.z, bright, dword_7B0CC0->unk268 * 0.1f, 0.0f, 0.0f);
                        dim = alpha << 24 | 0x4F4F4F;
                        sub_1D5F0(at.x, at.y, at.z, dim, dword_7B0CC0->unk268 * 0.06f, 0.0f, 0.0f);
                        at.x = PART_POINTS(prop->obj->model, 0)[2].x;
                        at.y = PART_POINTS(prop->obj->model, 0)[2].y;
                        at.z = PART_POINTS(prop->obj->model, 0)[2].z;
                        matRotateVec(prop->matrix, &at);
                        at.x += prop->pos.x;
                        at.y += prop->pos.y;
                        at.z += prop->pos.z;
                        if (moves) {
                            t->trail[1][t->next].x = at.x;
                            t->trail[1][t->next].y = at.y;
                            t->trail[1][t->next].z = at.z;
                            turretNext(t, alpha);
                        }
                        sub_1D5F0(at.x, at.y, at.z, bright, dword_7B0CC0->unk268 * 0.1f, 0.0f, 0.0f);
                        sub_1D5F0(at.x, at.y, at.z, dim, dword_7B0CC0->unk268 * 0.06f, 0.0f, 0.0f);
                        sub_1D380();
                    } else if (moves) {
                        t->trail[0][t->next].x = 0.0f;
                        t->trail[0][t->next].y = 0.0f;
                        t->trail[0][t->next].z = 0.0f;
                        t->trail[1][t->next].x = 0.0f;
                        t->trail[1][t->next].y = 0.0f;
                        t->trail[1][t->next].z = 0.0f;
                        turretNext(t, alpha);
                    }
                    count = t->full ? 8 : t->next;
                    n = t->full ? t->next : 0;
                    if (moves)
                        count--;
                    if (count > 0) {
                        sub_1D3E0(count * 2, texGetId(658), ASPECT, dword_7B0CC0->unk268 * 0.1953125f, 1.0f, 200.0f, 0, 1);
                        for (k = 0; k < count; k++) {
                            float part = (float)(k + 1) * 0.3f / (float)(count + 1);

                            sub_1D5F0(t->trail[0][n].x, t->trail[0][n].y, t->trail[0][n].z, (int)(t->alpha[n] * part) << 24 | 0x7F,
                                      dword_7B0CC0->unk268 * 0.1f, 0.0f, 0.0f);
                            sub_1D5F0(t->trail[1][n].x, t->trail[1][n].y, t->trail[1][n].z, (int)(t->alpha[n] * part) << 24 | 0x7F,
                                      dword_7B0CC0->unk268 * 0.1f, 0.0f, 0.0f);
                            n = (n + 1) % 8;
                        }
                        sub_1D380();
                    }
                }
            }
            return;
        }
    }
}

/* the time of this tick, worked out again at each use */
#define TICK ((1.0f / dword_4E8CEC) * dword_4E7944)
#define FASTER(t, factor) ((t)->state == 1 ? (factor) : 1.0f)

static __forceinline float clamp1(float x, float lo, float hi)
{
    return x > hi ? hi : lo > x ? lo : x > hi ? hi : x;
}

/* one of the rooms where the turrets are */
static __forceinline int turretRoom(int room)
{
    int i;

    for (i = 0; i < dword_78B6A0.numUnits; i++) {
        if (dword_78B6A0.units[i] == room)
            return 1;
    }
    return 0;
}

/* is any player in one of them? */
static __forceinline int turretPlayers(void)
{
    int i, found = 0;

    for (i = 0; i < g_numPlayers; i++) {
        if (turretRoom(g_players[i].unkF54)) {
            found = 1;
            break;
        }
    }
    return found;
}

/* the box of a turret, and the room it is in */
static __forceinline void turretPlace(Turret *t)
{
    Prop *model = propFindByName('WRTH');
    int i;

    t->box[0] = t->pos.x + model->centre.x - model->unk1C0.x;
    t->box[3] = model->unk1C0.x + t->pos.x + model->centre.x;
    t->box[1] = model->centre.y + t->pos.y - model->unk1C0.y;
    t->box[4] = model->centre.y + model->unk1C0.y + t->pos.y;
    t->box[2] = model->centre.z + t->pos.z - model->unk1C0.z;
    t->box[5] = model->centre.z + model->unk1C0.z + t->pos.z;
    bgFindRooms(0, (Vec3 *)t->box, t->rooms, 5);
    for (i = 0; i < dword_78B6A0.numUnits; i++) {
        if (t->rooms[0] == dword_78B6A0.units[i]) {
            t->room = t->rooms[0];
            return;
        }
    }
    t->room = dword_78B6A0.units[0];
}

static __forceinline void turretAway(Vec3 *v, float part)
{
    v->x *= part;
    v->y *= part;
    v->z *= part;
}

/* the light of the ones that were hit, and the sound of all, from their middle */
static __forceinline void turretsSound(void)
{
    Vec3 sum;
    float total;
    int i;

    sum.x = 0.0f;
    sum.y = 0.0f;
    sum.z = 0.0f;
    total = 0.0f;
    for (i = 0; i < dword_78B6A0.numTurrets; i++) {
        Turret *t = &dword_78B718[i];

        switch (t->state) {
        case 0:
            sum.x += t->pos.x;
            sum.y += t->pos.y;
            sum.z += t->pos.z;
            total += 1.0f;
            break;
        case 1:
            t->unk68 -= (1.0f / dword_4E8CEC) * dword_4E794C;
            if (t->unk68 < 2.0f) {
                t->state = 2;
                emitterSetFlags(t->light, 1, 0);
                sub_10EB90(t->light, 0.0f);
                sub_378530(0, 0x200, &t->pos, &t->unk40, 0, 0, 0, 1.0f, 1.0f, 1.0f, 0);
            } else {
                float part = t->unk68 * 0.25f;

                emitterSetPos(t->light, &t->pos);
                sub_10EB10(t->light, part, part);
                sum.x += part * t->pos.x;
                sum.y += t->pos.y * part;
                sum.z += t->pos.z * part;
                total += part;
            }
            break;
        }
    }
    if (total > 0.05f) {
        float part = 1.0f / total;
        Vec3 mean;

        mean.x = part * sum.x;
        mean.y = part * sum.y;
        mean.z = part * sum.z;
        dword_78B6A0.soundPos.x += (mean.x - dword_78B6A0.soundPos.x) * 0.1f;
        dword_78B6A0.soundPos.y += (mean.y - dword_78B6A0.soundPos.y) * 0.1f;
        dword_78B6A0.soundPos.z += (mean.z - dword_78B6A0.soundPos.z) * 0.1f;
    }
    if (dword_78B6A0.started) {
        approachValue(&dword_78B6A0.volume, clamp1(total, 0.0f, 3.0f) * 0.5f, 0.05f);
        sub_468A0(&dword_78B6A0.unk64, &dword_78B6A0.soundPos, 334, dword_78B6A0.volume, 25.0f, 1.0f, 0);
    }
}

static __forceinline float turretDot(Vec3 *v, float x, float y, float z)
{
    Vec3 w;

    w.x = x;
    w.y = y;
    w.z = z;
    return (w.z * v->z) + (w.y * v->y) + (w.x * v->x);
}
/* the square of a length */
static __forceinline float lengthOf2(float x, float y, float z)
{
    return (x * x) + (y * y) + (z * z);
}

static __forceinline int turretRoomOf(Prop *prop)
{
    int i;

    for (i = 0; i < dword_78B6A0.numUnits; i++) {
        if (prop->roomNum == dword_78B6A0.units[i])
            return 1;
    }
    return 0;
}

static __forceinline void turretCross(Vec3 *out, float x, float y, float z, Vec3 *b)
{
    out->x = y * b->z - z * b->y;
    out->y = z * b->x - x * b->z;
    out->z = x * b->y - y * b->x;
}

#define SQ(x) ((x) * (x))
#define SQ_(x) (x) * (x)            /* only inside a sum: without the parentheses the terms are read in another order */

/* NONMATCHING: 131 instructions, 97 without stack places, 79 without registers too: the pointer to the players stands 4 bytes further on than in the original, the order of loads in the box and in the cross product, slots of
   single floats. All sums add in the original's order, also the first copy of the unrolled loop over the players (0x24AFA0: y, z, x; it decides which of two players equally far away is chosen).
   Differential test INCOMPLETE (seeds 1, 77, 5303: none different, 2% of the code); on made-up valid records, with the 24 bits the game
   sets, 500 of 500 runs the same, 98% of the code, 486 of 518 planted mistakes seen, the 32 others read one by one: they change nothing
   these records can show (evidence, not a verdict) */
/* the turrets fly: towards a player, or to the place they are to destroy */
void sub_24ABA0(void)
{
    int i, j;
    Prop *target;
    int away;
    Vec3 lo, hi;        /* here or in the block of the test of `started`, not in the loop: only so they lie below v in the frame, as in the original */

    if (!propFindByName('WRTH')) {
        if (dword_78B6A0.started) {
            dword_78B6A0.started = 0;
            for (i = 0; i < dword_78B6A0.numTurrets; i++) {
                Turret *t = &dword_78B718[i];

                t->state = 2;
                emitterSetFlags(t->light, 1, 0);
                sub_10EB90(t->light, 0.0f);
            }
        }
        return;
    }
    for (i = 0; i < dword_78B6A0.numUnits; i++) {
        if (g_roomVisible[dword_78B6A0.units[i]]) {
            if (dword_78B6A0.started) {
                away = 1;
                target = sub_15BA10('VDMN');
                if (dword_78B6A0.unk4C > 0.0f)
                    dword_78B6A0.unk4C -= (1.0f / dword_4E8CEC) * dword_4E794C;
                if (target) {
                    dword_78B6A0.goal.x = target->pos.x;
                    dword_78B6A0.goal.y = target->pos.y;
                    dword_78B6A0.goal.z = target->pos.z;
                    dword_78B6A0.unk48 = 1;
                } else if (!dword_78B6A0.unk48) {
                    int here = turretPlayers();

                    if (dword_79094C == 1) {
                        if (!here) {
                            target = sub_15BA10('VNMN');
                            away = 0;
                        }
                        if (!target || !turretRoom(target->roomNum))
                            target = g_players->prop;
                        if (!target || !turretRoom(target->roomNum))
                            target = sub_15BA10('JBTH');
                        if (!target)
                            return;
                    } else
                        target = g_players->prop;
                }
                for (i = 0; i < dword_78B6A0.numTurrets; i++) {
                    Turret *t = &dword_78B718[i];
                    if (t->state == 2)
                        continue;
                    turretPlace(t);
                    sub_873F0(t->room, &lo, &hi);
                    if (target && target->player) {
                        float best = 3.4028235e38f;

                        for (j = 0; j < g_numPlayers; j++) {
                            float square = SQ_(g_players[j].unk0A8 - t->pos.x) + SQ(g_players[j].unk0AC - t->pos.y)
                                + SQ_(g_players[j].unk0B0 - t->pos.z);

                            if (g_players[j].unkF54 == t->room && g_players[j].unk0A8 < 13.5f && square < best) {
                                target = g_players[j].prop;
                                best = square;
                            }
                        }
                    }
                    if (dword_78B6A0.started == 1) {
                        dword_78B6A0.unk38 += TICK / dword_78B6A0.numTurrets;
                        if (dword_78B6A0.unk38 > 0.5f) {
                            t->pos.x += (((((t->pos.y * 0.25f) * 0.6f + 0.4f) * (1.0f / dword_4E8CEC)) * FASTER(t, 64.0f)) * dword_4E7944) * t->unk40.x;
                            t->pos.y += (((((t->pos.y * 0.25f) * 0.6f + 0.4f) * (1.0f / dword_4E8CEC)) * dword_4E7944) * FASTER(t, 64.0f)) * t->unk40.y;
                            t->pos.z += (((((t->pos.y * 0.25f) * 0.6f + 0.4f) * (1.0f / dword_4E8CEC)) * dword_4E7944) * FASTER(t, 64.0f)) * t->unk40.z;
                            if (t->pos.y > 4.0f)
                                dword_78B6A0.started = 2;
                            t->unk64 = t->pos.y * 0.25f;
                        }
                    } else if (dword_78B6A0.started == 3) {
                        t->pos.x += (TICK * 1.5f) * t->unk40.x;
                        t->pos.y += (TICK * 1.5f) * t->unk40.y;
                        t->pos.z += (TICK * 1.5f) * t->unk40.z;
                        t->unk40.y -= TICK * 0.5f;
                    } else {
                        float speed = 1.0f;
                        float square = lengthOf2(t->pos.x - dword_78B6A0.centre.x, t->pos.y - dword_78B6A0.centre.y, t->pos.z - dword_78B6A0.centre.z);

                        if (square < 25.0f)
                            speed = ((25.0f - square) * 0.04f) * 0.5f + 1.0f;
                        t->pos.x += (TICK * speed) * t->unk40.x;
                        t->pos.y += (TICK * speed) * t->unk40.y;
                        t->pos.z += (TICK * speed) * t->unk40.z;
                        t->unk40.y -= TICK * 0.5f;
                    }
                    for (j = 0; j < 3; j++) {
                        if ((&lo.x)[j] + 0.1f > (&t->pos.x)[j]) {
                            (&t->pos.x)[j] = (&lo.x)[j] + 0.1f;
                            (&t->unk40.x)[j] = absf((&t->unk40.x)[j]);
                        }
                        if ((&t->pos.x)[j] > (&hi.x)[j] - 0.1f) {
                            (&t->pos.x)[j] = (&hi.x)[j] - 0.1f;
                            (&t->unk40.x)[j] = 0.0f - absf((&t->unk40.x)[j]);
                        }
                    }
                    if ((dword_78B6A0.started == 2 || dword_78B6A0.started == 3)
                            && lengthOf2(t->pos.x - dword_78B6A0.centre.x, t->pos.y - dword_78B6A0.centre.y, t->pos.z - dword_78B6A0.centre.z) > 0.0f) {
                        Vec3 goal;
                        float m[16];
                        int near;

                        if (dword_78B6A0.unk48) {
                            goal.x = dword_78B6A0.goal.x;
                            goal.y = dword_78B6A0.goal.y;
                            goal.z = dword_78B6A0.goal.z;
                        } else if (t->state == 1) {
                            Vec3 v;

                            v.x = randomSigned();
                            v.y = randomSigned();
                            v.z = randomSigned();
                            v.x *= 3.0f;
                            v.y *= 3.0f;
                            v.z *= 3.0f;
                            goal.x = v.x + 0.3f;
                            goal.y = v.y + 5.5f;
                            goal.z = v.z + 5.6f;
                        } else {
                            goal.x = target->pos.x;
                            goal.y = target->pos.y;
                            goal.z = target->pos.z;
                            goal.y += 1.5f;
                            if (dword_78B6A0.unk4C > 0.0f) {
                                Vec3 way;
                                float square;
                                /* z, x, y: the original adds the squares in this order; in plain order they come out as (x + y) + z */
                                square = SQ_(dword_78B6A0.unk50.z - t->pos.z) + SQ_(dword_78B6A0.unk50.x - t->pos.x)
                                    + SQ_(dword_78B6A0.unk50.y - t->pos.y);
                                if (square < 64.0f) {
                                    way.x = t->pos.x - dword_78B6A0.unk50.x;
                                    way.y = t->pos.y - dword_78B6A0.unk50.y;
                                    way.z = t->pos.z - dword_78B6A0.unk50.z;
                                    turretAway(&way, 8.0f / (float)sqrt(square));
                                    goal.x = dword_78B6A0.unk50.x + way.x;
                                    goal.y = dword_78B6A0.unk50.y + way.y;
                                    goal.z = dword_78B6A0.unk50.z + way.z;
                                }
                            }
                        }
                        near = lengthOf2(t->pos.x - goal.x, t->pos.y - goal.y, t->pos.z - goal.z) < 16.0f;
                        t->unk60 -= (1.0f / dword_4E8CEC) * FASTER(t, 4.0f) * dword_4E794C;
                        if (t->unk60 <= 0.0f || (near && t->unk60 > 0.25f) || dword_78B6A0.started == 3) {
                            Vec3 axis;

                            {
                                Vec3 way;

                                way.y = goal.y - t->pos.y;
                                way.z = goal.z - t->pos.z;
                                way.x = goal.x - t->pos.x;
                                turretCross(&axis, way.x, way.y, way.z, &t->unk40);
                            }
                            turretNormalise(&axis);
                            t->axis.x = axis.x;
                            t->axis.y = axis.y;
                            t->axis.z = axis.z;
                            matFromAxisAngle(m, &axis.x, (1.0f / dword_4E8CEC) * t->unk50 * dword_4E7944);
                            if (near)
                                t->unk60 = (randomFloat() + 1.0f) * 0.125f;
                            else
                                t->unk60 = randomFloat() * 0.5f + 0.25f;
                        } else
                            matFromAxisAngle(m, &t->axis.x, (1.0f / dword_4E8CEC) * t->unk50 * dword_4E7944 * FASTER(t, 4.0f));
                        matRotateVec(m, &t->unk40);
                    }
                    if (dword_78B6A0.started == 2 || dword_78B6A0.started == 3) {
                        float before = t->unk64;
                        Vec3 way, at;
                        ContactQuery list;
                        Contact *hit;
                        float ground;

                        way.x = 0.0f;
                        way.y = 0.0f;
                        way.z = 0.0f;
                        list.first = 0;
                        list.unk04 = 1;
                        list.unk05 = 0;
                        contactResetPool();
                        t->unk64 = 1.0f;
                        if (sub_A3050(t->room, &t->pos, &way, 2.0f, 0, &list, -7, 0)) {
                            for (hit = list.first; hit; hit = hit->next)
                                t->unk64 = t->unk64 > 1.0f - absf(hit->unk18) * 0.5f ? 1.0f - absf(hit->unk18) * 0.5f : t->unk64;
                        }
                        at.x = t->pos.x;
                        at.y = t->pos.y;
                        at.z = t->pos.z;
                        at.y += 1.0f;
                        ground = sub_C3E60(&at, 0.01f, 2.0f, 0, 0, 1);
                        ground -= t->pos.y;
                        if (absf(ground) < 1.0f)
                            t->unk64 = t->unk64 > absf(ground) ? absf(ground) : t->unk64;
                        t->unk64 = before * 0.9f + clamp1(t->unk64, 0.0f, 1.0f) * 0.1f;
                    }
                }
                if (dword_78B6A0.started == 2 || dword_78B6A0.started == 3) {
                    float x, y, z, step;

                    if (target) {
                        if (!away) {
                            if (dword_79094C == 1)
                                sub_227710(7, 0.0f);
                            for (i = 0; i < dword_78B6A0.numTurrets; i++) {
                                float dz = dword_78B718[i].pos.z - target->pos.z, dx = dword_78B718[i].pos.x - target->pos.x;

                                if (dx * dx + dz * dz < 9.0f) {
                                    if (turretDot(&dword_78B718[i].unk40, -0.4f, 0.0f, 0.91f) <= 0.0f) {
                                        float m[16];

                                        sub_153440(m, 0.07853982f);
                                        matRotateVec(m, &dword_78B718[i].unk40);
                                    }
                                    if (dword_79094C == 1)
                                        sub_2274C0(7, 0.0f);
                                }
                            }
                        }
                        dword_78B6A0.centre.x = target->pos.x;
                        dword_78B6A0.centre.y = target->pos.y;
                        dword_78B6A0.centre.z = target->pos.z;
                        x = dword_78B6A0.centre.x;
                        y = dword_78B6A0.centre.y + 1.5f;
                        z = dword_78B6A0.centre.z;
                    } else if (dword_78B6A0.unk48) {
                        x = dword_78B6A0.goal.x;
                        y = dword_78B6A0.goal.y;
                        z = dword_78B6A0.goal.z;
                    } else {
                        x = dword_78B6A0.centre.x;
                        y = dword_78B6A0.centre.y;
                        z = dword_78B6A0.centre.z;
                    }
                    step = TICK * 4.0f;
                    dword_78B6A0.centre.x = step * dword_78B6A0.speed.x + x;
                    dword_78B6A0.centre.y = step * dword_78B6A0.speed.y + y;
                    dword_78B6A0.centre.z = step * dword_78B6A0.speed.z + z;
                    if (away) {
                        for (i = 0; i < dword_74C37C; i++) {
                            Chr *chr = dword_7A3580[i];

                            if (!(chr->flags24 & 8) && chr->prop) {
                                Vec3 at;

                                at.x = chr->prop->pos.x;
                                at.y = chr->prop->pos.y;
                                at.z = chr->prop->pos.z;
                                at.y += 1.5f;
                                for (j = 0; j < dword_78B6A0.numTurrets; j++) {
                                    if (dword_78B718[j].state != 2 && turretRoomOf(chr->prop) && chr->prop->name != 'VDMN'
                                        && lengthOf2(at.x - dword_78B718[j].pos.x, at.y - dword_78B718[j].pos.y, at.z - dword_78B718[j].pos.z) < 1.0f
                                        && (((dword_78B6A0.unk60 & 2) && chr->index < g_numPlayers) || !(dword_78B6A0.unk60 & 2))) {
                                        Vec3 way;
                                        Damage damage;

                                        way.x = randomSigned();
                                        way.y = randomSigned();
                                        way.z = randomSigned();
                                        turretNormalise(&way);
                                        sub_B91F0(&damage);
                                        damage.target = chr->prop;
                                        damage.unk14 = 2;
                                        damage.type = 2;
                                        damage.amount = 0.05f;
                                        damage.position = &at;
                                        damage.direction = &way;
                                        sub_BB6C0(&damage);
                                    }
                                }
                            }
                        }
                    }
                }
            }
            turretsSound();
            return;
        }
    }
}

/* turrets that are not in state 1 or 2; only on levels 1 and 60, elsewhere 0 */
int sub_24C6A0(void)
{
    int count = 0;
    int i;
    switch (dword_79094C) {
    case 1:
    case 60:
        break;
    default:
        return count;
    }
    for (i = 0; i < dword_78B6A0.numTurrets; i++)
        if (dword_78B718[i].state != 1 && dword_78B718[i].state != 2)
            count++;
    return count;
}

/* -1 to 1 */
void sub_249960(void)
{
    int i;
    for (i = 0; i < dword_78B6A0.numTurrets; i++) {
        Vec3 r, pos;
        r.x = (randomFloat() - 0.5f) * 2.0f;
        r.y = (randomFloat() - 0.5f) * 2.0f;
        r.z = (randomFloat() - 0.5f) * 2.0f;
        pos.x = r.x * 0.5f + 12.89f;
        pos.y = r.y * 0.5f + 7.69f;
        pos.z = r.z * 0.5f + 18.7f;
        dword_78B718[i].pos.x = pos.x;
        dword_78B718[i].pos.y = pos.y;
        dword_78B718[i].pos.z = pos.z;
        dword_78B718[i].unk40.x = -3.0f;
        dword_78B718[i].unk40.y = 0.0f;
        dword_78B718[i].unk40.z = 0.0f;
        dword_78B718[i].unk50 = randomFloat() * 0.25f + 1.0f;
    }
    dword_78B6A0.centre.x = 12.89f;
    dword_78B6A0.centre.y = 7.69f;
    dword_78B6A0.centre.z = 18.7f;
    dword_78B6A0.started = 3;
}

/* a shot from one place to another */
void sub_249B10(Chr *chr, Vec3 *from, Vec3 *to)
{
    MovingBall ball;
    int i;
    if (!(g_gameFlags & 0x40))
        return;
    sub_4A800(&ball, from, to, 0.01f);
    for (i = 0; i < dword_78B6A0.numTurrets; i++) {
        Turret *t = &dword_78B718[i];
        if (t->state != 2 && sub_4A210(&ball, (Vec3 *)t->box)) {
            if ((g_gameFlags & 0x40) && !dword_7DE470) {
                if (!chr || chr->index >= g_numPlayers)
                    continue;
                sub_228C50(&t->pos);
                sub_EFBD0(27, 23, &t->pos, 0, 0, 0, 0.0f, 1);
            } else
                sub_EFBD0(27, 23, &t->pos, 0, 0, 0, 0.0f, 1);
            t->state = 2;
        }
    }
}

void sub_24C510(Vec3 *from, Vec3 *to)
{
    int count = 0;
    Vec3 dir;
    MovingBall ball;
    int i;
    dir.x = 0.0f;
    dir.y = 1.0f;
    dir.z = 0.0f;
    if (!dword_78B6A0.started)
        return;
    dword_78B6A0.unk4C = 1.0f;
    dword_78B6A0.unk50.x = from->x;
    dword_78B6A0.unk50.y = from->y;
    dword_78B6A0.unk50.z = from->z;
    sub_4A800(&ball, from, to, 0.5f);
    for (i = 0; i < dword_78B6A0.numTurrets; i++) {
        Turret *t = &dword_78B718[i];
        if (t->state != 2 && t->state != 1 && sub_4A210(&ball, (Vec3 *)t->box)) {
            SoundRequest s;
            Vec3 *pos = &t->pos;
            sub_45390(&s);
            s.hasPos = 1;
            s.id = 385;
            s.pos.x = pos->x;
            s.pos.y = pos->y;
            s.pos.z = pos->z;
            sub_45820(&s);
            sub_378530((int *)&t->light, 256, pos, &dir, 0, 0, 0, 1.0f, 2.0f, 1.0f, 0);
            t->state = 1;
        }
        if (t->state == 1 || t->state == 2)
            count++;
    }
    if (count == dword_78B6A0.numTurrets)
        sub_2274C0(11, 0.0f);
}
