#include <string.h>
#include <math.h>
#include "actors.h"
#include "effects.h"
#include "game.h"
#include "level.h"
#include "maths.h"
#include "random.h"
#include "cpu.h"
#include "sound.h"
#include "system.h"
#include "weapons.h"
#include "physics.h"
#include "net.h"
#include "rooms.h"
#include "model.h"
#include "nearby.h"
#include "hits.h"
#include "propcalls.h"
#include "soundcalls.h"
#include "worldcalls.h"


#define TO_FLOAT(x) ((float)(x))

/* Props of kind 0x80: things that swing, leak and burst when they are shot. The names are guesses. */

/* prop->data of a prop with a jet (a burning bottle or engine?), 44 bytes, 8 at dword_72F6A8. The names are guesses. */
typedef struct Rec44 {
    Fx   *light;                /* 0x00 */
    int   sound;                /* 0x04 */
    float power;                /* 0x08 */
    Vec3  dir;                  /* 0x0C in the space of the body */
    Vec3  offset;               /* 0x18 where the jet is, in the same space */
    float force;                /* 0x24 for each unit of power */
    float time;                 /* 0x28 left until it goes off; afterwards, while it fades */
} Rec44;
ASSERT_SIZE(Rec44, 44);

extern Prop *dword_72F6B0[30];                  /* props whose model has flag 8 */
static Prop *dword_732688[20];
static int   dword_72F6A4;                      /* how many of those */
static int   dword_7313EC, dword_7327A4;
static int   dword_7327A8;
static int   dword_72F72C;                      /* how many free */
static Rec44 *dword_72F684[8];                  /* free list */
static Rec44 *dword_72F6A8;
static BreakData *dword_72F730;
static BreakData **dword_72F728;                /* 60, made when they are needed */
extern EmitterDef unk_731320, unk_7326D8;
extern ParticleDef unk_732600, unk_72F600;

void sub_A84F0(Prop *p);

/* sub_A5CE0 in place */
static __forceinline void setHandler(Prop *p, int event, PropHandler fn)
{
    p->handlerTime = dword_7DE318;
    p->handler[event] = fn;
}

static __forceinline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

static __forceinline void soundAt(int id, float volume, Vec3 *pos)
{
    SoundRequest request;

    sub_45390(&request);
    request.hasPos = 1;
    request.id = id;
    request.volume = volume;
    request.pos.x = pos->x;
    request.pos.y = pos->y;
    request.pos.z = pos->z;
    sub_45820(&request);
}

#define RANDOM() (syncRand() * 2.3283064e-10f)
int  sub_183F40(Vec3 *pos, float reach);

/* a prop that burns: now and then sparks, damage to itself, to what stands on it and to the players next to it */
void sub_A7FA0(Prop *p)
{
    Damage hit;
    Vec3 at, speed;
    float seconds;
    int i;

    if (dword_4E7944 <= 0)
        return;
    seconds = (1.0f / dword_4E8CEC) * dword_4E794C;
    at.x = (RANDOM() * 2.0f - 1.0f) * p->unk1C0.x * 0.5f + p->centre.x + p->pos.x;
    at.y = (RANDOM() * 2.0f - 1.0f) * p->unk1C0.y * 0.5f + p->centre.y + p->pos.y;
    at.z = (RANDOM() * 2.0f - 1.0f) * p->unk1C0.z * 0.5f + p->centre.z + p->pos.z;
    speed.x = (RANDOM() - 0.5f) * 1.2f;
    speed.y = (RANDOM() - 0.25f) * 3.0f;
    speed.z = (RANDOM() - 0.5f) * 1.2f;
    puffAddInRoom(1, p, &at, &speed, 1.0f, 0.0f, 0.4f);
    if (p->unk20C && !p->unk20C->handler[5]) {
        Vec3 dir, pos;

        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 0.0f;
        pos.x = p->unk20C->centre.x + p->unk20C->pos.x;
        pos.y = p->unk20C->pos.y;
        pos.z = p->unk20C->centre.z + p->unk20C->pos.z;
        sub_B91F0(&hit);
        hit.target = p->unk20C;
        hit.attacker = hit.weapon = p->unk210;
        hit.amount = seconds * 0.17f;
        hit.type = hit.unk14 = 21;
        hit.position = &pos;
        hit.direction = &dir;
        sub_BB6C0(&hit);
    }
    if (dword_7DE318 % (dword_4E8CEC / 5) == 0) {
        Vec3 pos;

        pos.x = p->centre.x + p->pos.x;
        pos.y = p->centre.y + p->pos.y;
        pos.z = p->centre.z + p->pos.z;
        sub_183F40(&pos, (float)sqrt(p->unk1C0.z * p->unk1C0.z + p->unk1C0.x * p->unk1C0.x));
    }
    if (p->health <= 0.0f) {         Vec3 dir, pos;

                           /* it has burnt down */
        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 0.0f;
        pos.x = p->centre.x + p->pos.x;
        pos.y = p->centre.y + p->pos.y + 0.01f;
        pos.z = p->centre.z + p->pos.z;
        p->flags &= ~0x4000000;
        setHandler(p, 5, 0);
        if (p->sound228) {
            sub_45460(p->sound228);
            p->sound228 = -1;
        }
        sub_B91F0(&hit);
        hit.target = p;
        hit.attacker = hit.weapon = p->unk210;
        hit.amount = seconds * 0.17f;
        hit.type = hit.unk14 = 21;
        hit.position = &pos;
        hit.direction = &dir;
        sub_BB6C0(&hit);
    } else {
        sub_B91F0(&hit);
        hit.target = p;
        hit.amount = seconds * 0.17f;
        sub_BB6C0(&hit);
        if (!p->sound228 && p->health > 0.0f)
            p->sound228 = sub_21C80(3067, 20.0f, 1.0f, &at);
    }
    for (i = 0; i < g_numPlayers; i++) {
        Chr *chr = dword_7A3580[i];

        if (chr && sub_3568C0(i) && chr->prop->roomNum == p->roomNum) {
            float x = chr->prop->pos.x - p->pos.x - p->centre.x;
            float y = chr->prop->pos.y - p->pos.y;
            float z = chr->prop->pos.z - p->pos.z - p->centre.z;

            if (z * z + y * y + x * x < 2.5f) {
                sub_B91F0(&hit);
                hit.target = g_players[i].prop;
                hit.amount = 0.2f;
                hit.type = hit.unk14 = 21;
                sub_BB6C0(&hit);
            }
        }
    }
}

/* a fallen thing bounces and wobbles until it lies still. unk220: how high its floor part is; unk224: how fast it goes up */
void sub_A84F0(Prop *p)
{
    Mtx m;
    int i;

    if (absf(p->unk224) <= 0.3f && p->unk0D4.x > -0.999f && p->unk0D4.x < 0.001f && p->unk0D4.z > -0.999f && p->unk0D4.x < 0.001f
            && p->unk220 <= 0.0f) {                     /* x is tested twice in the original, the second time for z (guess) */
        setHandler(p, 6, 0);
        p->flags &= ~0x4000000;
        return;
    }
    for (i = 0; i < dword_4E7944; i++) {
        p->unk220 += (p->unk224 * 0.8333333f - ((1.0f / dword_4E8CEC) * 4.1583328f)) * (1.0f / dword_4E8CEC);
        p->unk224 = p->unk224 - (1.0f / dword_4E8CEC) * 9.98f - (1.0f / dword_4E8CEC) * p->unk224 * 0.99f;
        p->unk0D4.x += p->unk0E0;
        p->unk0D4.z += p->unk0E8;
        if (p->unk0D4.x > 0.45f)
            p->unk0D4.x = 0.45f;
        else if (p->unk0D4.x < -0.45f)
            p->unk0D4.x = -0.45f;
        if (p->unk0D4.z > 0.45f)
            p->unk0D4.z = 0.45f;
        else if (p->unk0D4.z < -0.45f)
            p->unk0D4.z = -0.45f;
        if (p->unk220 < 0.3f) {
            float most = TO_FLOAT(asin(p->unk220 * 2.0f)); /* the floor does not let it lean further */

            if (absf(p->unk0D4.x) > most) {
                if (p->unk0D4.x < 0.0f)
                    p->unk0D4.x = 0.0f - most;
                else
                    p->unk0D4.x = most;
            }
            if (absf(p->unk0D4.z) > most) {
                if (p->unk0D4.z < 0.0f)
                    p->unk0D4.z = 0.0f - most;
                else
                    p->unk0D4.z = most;
            }
            if (p->unk220 <= 0.0f) {
                p->unk220 = 0.0f;
                p->unk224 = 0.0f - (p->unk224 * 0.6f);
                if (absf(p->unk224) > 0.6f) {           /* loud enough to be heard */
                    if (p->flags09C & 0x40)
                        soundAt(3290, p->unk224 * 0.5f, &p->pos);
                    else if (p->flags09C & 0x20)
                        sub_21910(3291, p->unk224 * 0.5f, &p->pos);
                    else if (p->flags09C & 0x200)
                        sub_21910(3292, p->unk224 * 0.5f, &p->pos);
                }
                if (p->unk0D4.x > 0.05f || p->unk0D4.x < -0.05f)
                    p->unk0E0 *= -1.66f;
                else {
                    p->unk0D4.x = 0.0f;
                    p->unk0E0 = 0.0f;
                }
                if (p->unk0D4.z > 0.05f || p->unk0D4.z < -0.05f)
                    p->unk0E8 *= -1.66f;
                else {
                    p->unk0D4.z = 0.0f;
                    p->unk0E8 = 0.0f;
                }
            }
            if (p->unk0D4.x > 0.0f - p->unk0E0 && p->unk0D4.x < p->unk0E0) {
                p->unk0D4.x = 0.0f;
                p->unk0E0 = 0.0f;
            }
            if (p->unk0D4.z > 0.0f - p->unk0E8 && p->unk0D4.z < p->unk0E8) {
                p->unk0D4.z = 0.0f;
                p->unk0E8 = 0.0f;
            }
        }
    }
    sub_153550(&m, p->centre.x, p->unk220, p->centre.z);
    sub_153650(p->obj->mtx + p->node * 16, &m);
    matFromEuler(&m, p->unk0D4.x, 0.0f, p->unk0D4.z);
    sub_153650(p->obj->mtx + p->node * 16, &m);
    sub_153550(&m, 0.0f - p->centre.x, 0.0f - p->unk220, 0.0f - p->centre.z);
    sub_153650(p->obj->mtx + p->node * 16, &m);
    sub_153550(&m, 0.0f, p->unk220, 0.0f);
    sub_153650(p->obj->mtx + p->node * 16, &m);
}

/* a shelf or the like begins to fall after some seconds, and with it, later, what stands on it(?) */
void sub_A8AA0(Prop *p, float seconds)
{
    int shown = p->obj->shownParts;
    if (shown & 2)
        p->node = 1;
    else if (shown & 4)
        p->node = 2;
    else if (shown & 8)
        p->node = 3;
    else
        return;
    if (p->unk0AC != p->pos.y) {
        p->unk220 = p->pos.y + p->unk220 - p->unk0AC;
        p->pos.y = p->unk0AC;
    }
    if (!p->handler[6]) {
        p->unk224 = seconds * 55.0f;
        p->unk032 = 2;
        p->unk0E0 = (randomFloat() + 0.5f - 0.75f) * 0.02f;
        p->unk0E8 = (randomFloat() + 0.5f - 0.75f) * 0.02f;
        p->unk0D4.x = 0.0f;
        p->unk0D4.z = 0.0f;
        setHandler(p, 6, (PropHandler)sub_A84F0);
        if (p->unk20C && p->unk20C->modelNum != 4)
            sub_A8AA0(p->unk20C, seconds);
    } else {
        float half = seconds * 0.5f;
        p->unk224 += half;
        if (p->unk20C && p->unk20C->modelNum != 4)
            sub_A8AA0(p->unk20C, half);
    }
    p->flags |= 0x4000000;
}

/* goes off when its time is up */
void sub_A8EF0(Prop *p)
{
    Damage hit;
    Vec3 dir, pos;
    if (p->unk1A4 > 0) {
        p->unk1A4 -= dword_4E7944;
        return;
    }
    dir.x = 0.0f;
    dir.y = 0.0f;
    dir.z = 0.0f;
    pos.x = p->centre.x + p->pos.x;
    pos.y = p->centre.y + p->pos.y + 0.01f;
    pos.z = p->centre.z + p->pos.z;
    setHandler(p, 3, 0);
    sub_B91F0(&hit);
    hit.target = p;
    hit.weapon = p->unk210;
    hit.attacker = hit.weapon;
    hit.amount = 0.1f;
    if (netIsActive())
        hit.type = hit.unk14 = 3;
    else
        hit.type = hit.unk14 = 21;
    hit.position = &pos;
    hit.direction = &dir;
    sub_BB6C0(&hit);
}

void sub_A9090(void)
{
    int i;
    dword_72F6A4 = 0;
    for (i = 0; i < 20; i++)
        dword_732688[i] = 0;
    for (i = 0; i < 30; i++)
        dword_72F6B0[i] = 0;
    dword_7313EC = 30;
    if (byte_7DE455 != 10) {
        if (sub_1CDAE0() == 2)
            dword_7313EC = 15;
        else if (sub_1CDAE0() > 2)
            dword_7313EC = 7;
        else if (dword_7313EC < 1)
            dword_7313EC = 1;
    }
    dword_7327A4 = 0;
    memset(dword_72F730, 0, 30 * sizeof(BreakData));
    dword_7327A8 = 0;
    dword_72F72C = 8;
    memset(dword_72F6A8, 0, 8 * sizeof(Rec44));
    for (i = 0; i < 8; i++)
        dword_72F684[i] = &dword_72F6A8[i];
}

void sub_A92A0(void)
{
    dword_72F730 = memAlloc(30 * sizeof(BreakData), 1);
    dword_72F6A8 = memAlloc(8 * sizeof(Rec44), 1);
    dword_72F728 = memAlloc(240, 1);
    memset(dword_72F728, 0, 240);
    sub_A9090();
}

Rec44 *sub_A93F0(void)
{
    int n = dword_72F72C;
    Rec44 *r;
    if (!n)
        return 0;
    n--;
    r = dword_72F684[n];
    dword_72F684[n] = 0;
    dword_72F72C = n;
    memset(r, 0, sizeof(Rec44));
    return r;
}

void emitterHandleRelease(Emitter **handle);

/* free handler of kind 0x80 */
/* NONMATCHING: register choice around the emitters */
void sub_A92F0(Prop *p, void *arg)
{
    int i;
    if (!p)
        return;
    if (p->data) {
        BreakData *d = p->data;
        for (i = 0; i < 10; i++)
            if (d->fx[i])
                fxFree(d->fx[i]);
        for (i = 0; i < 10; i++) {
            if (emitterValid(d->emitters[i])) {
                if (d->emitters[i]->flags & 0x8000000) {
                    d->emitters[i]->flags |= 0x800001;
                    sub_10EB90(d->emitters[i], 0.0f);
                    emitterHandleRelease(&d->emitters[i]);
                } else
                    emitterRelease(d->emitters[i]);
            }
        }
        if (d->sound >= 0) {
            sub_45460(d->sound);
            d->sound = -1;
        }
        if (d->unk04)
            d->unk04(d->unk00);
        else if (d->unk00)
            *d->unk00 = 0;
    }
    if (p->def->flags & 8)
        for (i = 0; i < 30; i++)
            if (dword_72F6B0[i] == p)
                dword_72F6B0[i] = 0;
    p->data = 0;
}

/* one angle of a swinging thing, tick by tick */
#define SWING(d, ang, spd) { \
    float old, a, t; \
    if (d->spd > 90.0f) \
        d->spd = 90.0f; \
    if (d->spd < -90.0f) \
        d->spd = -90.0f; \
    old = d->ang; \
    d->ang = a = d->damping * d->spd + old; \
    if (a < 90.0f) \
        t = 90.0f - a - 90.0f; \
    else if (a >= 90.0f && a < 180.0f) \
        t = (a - 90.0f) * 0.9f - 90.0f; \
    else if (a >= 180.0f && a < 270.0f) \
        t = (a - 180.0f) * 0.9f + 9.0f; \
    else \
        t = 360.0f - a; \
    t *= 0.0111111114f; \
    d->ang = t * d->gravity + a; \
    if (d->ang >= 360.0f) { \
        d->ang -= 360.0f; \
        old -= 360.0f; \
    } \
    if (d->ang < 0.0f) { \
        d->ang += 360.0f; \
        old += 360.0f; \
    } \
    if (d->limit != 0.0f && d->ang > d->limit && d->ang < 180.0f) \
        d->ang = d->limit; \
    if (d->limit != 0.0f && d->ang < 360.0f - d->limit && d->ang >= 180.0f) \
        d->ang = 360.0f - d->limit; \
    d->spd = d->ang - old; \
}

/* a thing that swings about two axes */
void sub_AB050(Prop *p)
{
    BreakData *d = p->data;
    SWING(d, unk0E8, unk0F0)
    SWING(d, unk0EC, unk0F4)
}

/* Pieces that fly, bounce and fade; some leave puffs. The prop itself is passed as the list of textures of the puff, as in the original */
void sub_AB6C0(Prop *p)
{
    BreakData *d = p->data;
    d->unkA4 -= (dword_4E794C / dword_4E8CEC);
    if (d->unkA4 < 1.0f) {
        int alpha = ((int)(d->unkA4 * 127.0f));
        if (alpha >= 0)
            objSetTint(p->obj, 15, -1, -1, alpha);
        else {
            propFree(p);
            return;
        }
    }
    if (p->pos.y <= d->unk10 && p->unk0B8 <= 0.0f)
        p->unk0B8 = (0.0f - d->hitSensitivity * p->unk0B8);
    if (p->pos.y <= d->unk10) {
        if (p->unk0B8 <= 0.1f && p->unk0B8 >= -0.1f) {
            p->unk0D4.x = 0.0f;
            p->unk0D4.y = 0.0f;
            p->unk0D4.z = 0.0f;
            p->unk0C0 = 270.0f;
            p->unk0C8 = 0.0f;
            p->pos.y = d->unk10;
            return;
        }
        p->unk0B4 = ((p->unk0B4 - (p->unk0B4 * d->damping)));
        p->unk0BC = p->unk0BC - (p->unk0BC * d->damping);
    }
    p->unk0B8 -= ((0.5f / dword_4E8CEC) * dword_4E794C);
    p->pos.x += p->unk0B4 * dword_4E794C;
    p->pos.y += p->unk0B8 * dword_4E794C;
    p->pos.z += p->unk0BC * dword_4E794C;
    p->unk0B4 *= d->gravity;
    p->unk0B8 *= d->gravity;
    p->unk0BC *= d->gravity;
    p->unk0C0 += p->unk0D4.x * dword_4E794C;
    p->heading += p->unk0D4.y * dword_4E794C;
    p->unk0C8 += p->unk0D4.z * dword_4E794C;
    if ((d->flags & 1) && d->unkA4 > 0.3f && p->numRooms > 0) {
        int i;
        for (i = 0; i < (int)d->unkA4; i++) {
            Vec3 pos, speed;
            struct Puff *puff;
            pos.x = p->pos.x + p->centre.x;
            pos.y = (p->pos.y + p->centre.y);
            pos.z = p->pos.z + p->centre.z;
            speed.x = (randomFloat() - 0.5f) * 0.6f;
            speed.y = randomFloat() * 1.8f + 0.6f;
            speed.z = (randomFloat() - 0.5f) * 0.6f;
            puff = puffAddInRoom(1, p, &pos, &speed, 1.0f, 0.0f, 0.3f);
            F32(puff, 0x38) = 75.0f;
            F32(puff, 0x3C) = -30.0f;
            F32(puff, 0x44) = 10.0f;
        }
    }
}

/* one step of a pendulum */
void sub_AB380(Prop *p)
{
    BreakData *d = p->data;
    float old, a, t;
    if (d->speed > 90.0f)
        d->speed = 90.0f;
    if (d->speed < -90.0f)
        d->speed = -90.0f;
    old = d->angle;
    d->angle = a = d->damping * d->speed + old;
    if (a < 90.0f)
        t = 90.0f - a - 90.0f;
    else if (a >= 90.0f && a < 180.0f)
        t = (a - 90.0f) * 0.9f - 90.0f;
    else if (a >= 180.0f && a < 270.0f)
        t = (a - 180.0f) * 0.9f + 9.0f;
    else
        t = 360.0f - a;
    t *= 0.0111111114f;
    d->angle = t * d->gravity + a;
    if (d->angle >= 360.0f) {
        d->angle -= 360.0f;
        old -= 360.0f;
    }
    if (d->angle < 0.0f) {
        d->angle += 360.0f;
        old += 360.0f;
    }
    if (d->limit != 0.0f && d->angle > d->limit && d->angle < 180.0f)
        d->angle = d->limit;
    if (d->limit != 0.0f && d->angle < 360.0f - d->limit && d->angle >= 180.0f)
        d->angle = 360.0f - d->limit;
    d->speed = d->angle - old;
}

/* 1 for two directions that agree, -1 for opposite ones */
float sub_AB530(Vec3 *a, Vec3 *b)
{
    float angle = (float)acos(a->x * b->x + a->y * b->y + a->z * b->z) * 57.2957764f;
    if (angle < 90.0f)
        return (90.0f - angle) * 0.0111111114f;
    return -((angle - 90.0f) * 0.0111111114f);
}


Prop *sub_AB590(int model, Vec3 *pos, Vec3 *rot, int a, int b, int c, int setup)
{
    struct { int a, b, c, setup; } args;
    if (!propCanAlloc(1) && (dword_791D4C[word_78B860[model]].flags & 8))
        return 0;
    args.setup = setup;
    args.a = a;
    args.b = b;
    args.c = c;
    return propCreate(model, pos, rot, (int)&args, (void *)setup);
}

void sub_AB610(void) { dword_7327A8--; }

void sub_AB620(Prop *p)
{
    int i = 0, last;
    if (dword_72F6A4 <= 0)
        return;
    last = dword_72F6A4 - 1;
    for (; i < 20; i++)
        if (dword_732688[i] == p)
            break;
    if (i == 20)
        return;
    for (; i < last; i++)
        dword_732688[i] = dword_732688[i + 1];
    dword_732688[i] = 0;
    dword_72F6A4 = i;
}


__inline void recFree(Rec44 *r)
{
    dword_72F684[dword_72F72C] = r;
    dword_72F72C++;
}


/* fades out a prop whose jet is spent, and frees it at the end; 0 when it is gone */
static int sub_ABAA0(Prop *p)
{
    Rec44 *d = p->data;
    float left = d->time -= dword_4E794C / dword_4E8CEC;
    if (left < 1.0f) {
        int alpha = (int)(left * 127.0f);
        if (p->flags & 0x10) {
            p->flags = (p->flags & ~0x470) | 0x400;
            sub_1129B0(p);
        }
        if (alpha >= 0)
            objSetTint(p->obj, 15, -1, -1, alpha);
        else {
            recFree(d);
            p->data = 0;
            sub_A7090(p);
            return 0;
        }
    }
    return 1;
}

/* callback of a prop driven by a jet */
void sub_ABC30(Prop *p)
{
    int body = p->body;
    Rec44 *d = p->data;
    if (dword_4E7944 <= 0)
        return;
    if (d->power <= 0.0f) {
        d->power = 0.0f;
        fxSetConeAngle(d->light, 0.0f);
    } else {
        d->power -= 6.0f / d->power;
        if (d->power <= 0.0f)
            d->time = 6.0f;
        fxSetConeAngle(d->light, d->power);
    }
    if (d->power > 0.0f) {
        Vec3 pos, force;
        float *m = bodyGet(body)->unk000;
        float *c = sub_1679D0(body);
        if (d->light) {
            Fx *light = d->light;
            float f;
            pos.x = d->offset.x * m[0] + d->offset.y * m[4] + d->offset.z * m[8] + c[0];
            pos.y = d->offset.x * m[1] + d->offset.y * m[5] + d->offset.z * m[9] + c[1];
            pos.z = d->offset.x * m[2] + d->offset.y * m[6] + d->offset.z * m[10] + c[2];
            force.x = d->dir.x * m[0] + d->dir.y * m[4] + d->dir.z * m[8];
            force.y = d->dir.x * m[1] + d->dir.y * m[5] + d->dir.z * m[9];
            force.z = d->dir.x * m[2] + d->dir.y * m[6] + d->dir.z * m[10];
            fxSetPos(light, &pos);
            fxSetColour(d->light, &force);
            f = 0.0f - d->force * d->power;
            force.x = f * force.x;
            force.y = f * force.y;
            force.z = f * force.z;
            sub_16C710(body, &pos, &force);
        }
        if (p->modelNum == 1773) {
            float len = force.x * force.x + force.y * force.y + force.z * force.z;
            if (len > 1.0e-7f)
                len = divSqrt(1.0f, len);       /* without effect */
        }
        if (d->time > 0.0f) {
            float dt = 1.0f / dword_4E8CEC;
            d->time -= dt * dword_4E794C;
            if (d->time < 0.0f) {
                if (sub_12E60(p, 1, 0)) {
                    fxSetConeAngle(d->light, 0.0f);
                    d->power = 0.0f;
                }
                d->time = 0.0f;
            }
        }
    } else if (sub_1679A0(body) && !sub_ABAA0(p))
        return;
    sub_468A0(&p->sound228, &p->pos, d->sound, d->power * 0.016666668f, 30.0f, 1.0f, 0);
}

/* a - b. A guess that this was a function: with the three lines written out in 0xABF70 the factors of its last six sums stand in another order;
   one of the two scalings of dir there as a function gives the same code */
static __inline void vecSub(Vec3 *out, Vec3 *a, Vec3 *b)
{
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
}

/* onHit: a prop with a jet is hit, and the jet starts where the shot went in */
void sub_ABF70(Damage *hit)
{
    Prop *p = hit->target;
    int body = p->body;
    Rec44 *d;
    Vec3 dir;
    if (hit->type == 21 || hit->type == 22)
        return;
    if (!p->data && !(p->data = sub_A93F0()))
        return;
    d = p->data;
    sub_167880(body);
    sub_A5CE0(p, 0, 0);
    if (p->health > 0.0f && hit->position && hit->type != 23) {
        Vec3 *c = (Vec3 *)sub_1679D0(body);
        float *m = bodyGet(body)->unk000;
        float force = 0.3f, time = 0.0f;
        Vec3 at;
        int kind;
        p->health = 0.0f;
        p->maxHealth = 0.0f;
        p->unk210 = hit->weapon;
        if (hit->unk2C) {
            dir.x = hit->unk2C->x * 5.0f;
            dir.y = hit->unk2C->y * 5.0f;
            dir.z = hit->unk2C->z * 5.0f;
        } else if (hit->direction) {
            dir.x = hit->direction->x * -5.0f;
            dir.y = hit->direction->y * -5.0f;
            dir.z = hit->direction->z * -5.0f;
        } else {
            dir.x = (randomFloat() - 0.5f) * 2.0f;
            dir.y = (randomFloat() - 0.5f) * 2.0f;
            dir.z = (randomFloat() - 0.5f) * 2.0f;
            dir.x *= 5.0f;
            dir.y *= 5.0f;
            dir.z *= 5.0f;
        }
        if (d->light)
            fxFree(d->light);
        switch (p->modelNum) {
        case 830:
        case 1773:
            d->sound = 911;
            kind = 34;
            break;
        case 842:
        case 2237:
        case 2238:
        case 2239:
        case 2240:
        case 2241:
        case 2242:
            d->sound = 81;
            kind = 35;
            force = 0.6f;
            time = randomFloat() + 4.0f;
            break;
        default:
            goto noLight;
        }
        d->light = sub_1006D0(0, kind, sub_1CDAE0() == 1 ? 0 : 0x80000, hit->position, &dir, 0, 0, p->unk218);
        d->power = 60.0f;
        d->force = force;
        d->time = time;
        fxSetConeAngle(d->light, 60.0f);
noLight:
        vecSub(&at, hit->position, c);
        d->offset.x = m[0] * at.x + m[1] * at.y + m[2] * at.z;
        d->offset.y = m[4] * at.x + m[5] * at.y + m[6] * at.z;
        d->offset.z = m[8] * at.x + m[9] * at.y + m[10] * at.z;
        d->dir.x = m[0] * dir.x + m[1] * dir.y + m[2] * dir.z;
        d->dir.y = m[4] * dir.x + m[5] * dir.y + m[6] * dir.z;
        d->dir.z = m[8] * dir.x + m[9] * dir.y + m[10] * dir.z;
        sub_A5CE0(p, 4, sub_ABC30);
    } else
        sub_1711D0(hit, 0);
}

/* bursts */
void sub_ABB50(Prop *p)
{
    Vec3 pos, dir;
    float *m;
    sub_BC670(p);
    pos.x = sub_1679D0(p->body)[0];
    pos.y = sub_1679D0(p->body)[1];
    pos.z = sub_1679D0(p->body)[2];
    m = p->body ? bodyGet(p->body)->unk000 : p->matrix;
    dir.x = m[4];
    dir.y = m[5];
    dir.z = m[6];
    sub_EFBD0(32, 23, &pos, &dir, p->unk210, p, 0.0f, 1);
    recFree(p->data);
    p->data = 0;
    propFree(p);
}

/* how much is above a hole at height y, less what already ran out */
float sub_AC370(Prop *p, float y)
{
    BreakData *d = p->data;
    float all = p->unk1C0.x * p->unk1C0.z * p->unk1C0.y * 8.0f;
    float above = (p->centre.y + p->pos.y + p->unk1C0.y - y) * p->unk1C0.z * p->unk1C0.x * 4.0f;
    if (above > all)
        above = all;
    if (above > d->unkA8)
        d->unkA8 = above;
    above -= d->unkA4;
    return above;
}

/* stops the leaks */
void sub_AC400(Prop *p)
{
    BreakData *d = p->data;
    int i;
    for (i = 0; i < 10; i++)
        if (emitterValid(d->emitters[i]))
            emitterRelease(d->emitters[i]);
    if (d->sound != -1) {
        sub_45460(d->sound);
        d->sound = -1;
    }
}

/* callback 3 while leaking */
void sub_AC460(Prop *p)
{
    BreakData *d = p->data;
    float step = 1.0f / dword_4E8CEC;
    float limit = d->unkA8;
    d->unkA4 += step * d->unk10 * dword_4E794C;
    if (d->unkA4 > limit) {
        d->unkA4 = limit;
        p->flags &= ~0x4000000;
        sub_A5CE0(p, 3, 0);
        if (d->sound >= 0) {
            sub_45460(d->sound);
            d->sound = -1;
        }
    }
    if (p->handler[1]) {
        if (d->unkA4 > p->unk1DC / p->maxHealth * p->unk1C0.z * p->unk1C0.y * p->unk1C0.x * 8.0f) {
            p->handler[1](p, 0);
            sub_A5CE0(p, 1, 0);
            p->flags &= ~0x4000000;
            sub_45460(d->sound);
            d->sound = -1;
        }
    }
}


/* guess: a piece that has come off, each tick (callback). state 1 it goes after a time, 2 it waits until its body rests, 4 until it is out of sight */
void sub_AC560(Prop *p)
{
    p->flags018 |= 0x40;
    if (p->state & 1) {
        if (p->state & 4) {
            if (p->room & 0xFFFF)
                return;
            p->state &= ~4;
        }
        if (p->body && (p->state & 2)) {
            if (!sub_1679A0(p->body))
                return;
            p->state &= ~2;
            sub_170ED0(p);
        }
    }
    if (!(p->flags & 0x400)) {
        p->flags |= 0x400;
        sub_1129B0(p);
    }
    if (p->unk1A4 > 0) {
        p->unk1A4 -= dword_4E7944 < p->unk1A4 ? dword_4E7944 : p->unk1A4;
        if (p->unk1A4 < 127)
            objSetTint(p->obj, 15, -1, -1, (unsigned char)p->unk1A4);
    }
    if (!(p->state & 1) || p->unk1A4 <= 0)
        propFree(p);
}

/* effects of the leaks */
static void sub_AC650(void)
{
    emitterDefInit(&unk_731320, 0, 0, 1, 2.4f, 809, 0, 1.0f);
    sub_111680(0x1818181F, 0x10101020, 0x04040410, 0.8f, 0.0f, 0.0f, 0.3f);
    sub_111860(0.0f, 360.0f, 0.1f, 0.06f);
    sub_111920(1.5f, 0.75f, 4.0f, 0.0f);
    sub_1117F0(1.4f, 0.08f, 2.4f, 0.1f, 1.0f, 2.0f);
    emitterDefInit(&unk_7326D8, 0, 1, 1, 0.7f, 820, 0, 1.0f);
    sub_111680(0x7346416E, 0x3C221E00, 0x0A00000A, 0.8f, 0.0f, 0.07f, 0.6f);
    sub_111860(0.0f, 360.0f, 0.1f, 0.06f);
    sub_111920(0.0f, 0.75f, 4.0f, 0.0f);
    sub_1117F0(0.7f, 0.1f, 0.3f, 0.05f, 1.0f, 1.0f);
    particleDefInit(&unk_732600, (int)&unk_731320, 0, 1, 2.0f, 0.1f, 0.4f);
    sub_111510(5.0f, 0.5f, 50.0f, 0.0f);
    particleDefInit(&unk_72F600, (int)&unk_7326D8, 0, 1, 1.0f, 0.05f, 0.15f);
    sub_111510(5.0f, 0.5f, 70.0f, 0.1f);
}


/* spins and grows (?) */
void sub_AC800(Prop *p)
{
    BreakData *d = p->data;
    int i;
    for (i = 0; i < *(int *)p->obj->model; i++)
        sub_153600(p->obj->mtx + i * 16, d->unk10, d->unk10, d->unk10);
    p->unk0C0 += dword_4E794C * 8.0f;
    p->heading += dword_4E794C * 8.0f;
    objSetTint(p->obj, 2, 0, 2, 0);
}

/* what the leaks of the breakable things look like: 35 kinds of drops, jets and steam, sub_A9430 */
static EmitterDef unk_72F738[35];
static ParticleDef unk_7313F0[35];

void sub_A9430(void)
{
    emitterDefInit(&unk_72F738[0], 0, 0, 3, 1.5f, 850, 0, 1.0f);
    sub_111680(0x471A1A5F, 0x471A1A5F, 0, 1.0f, 0.0f, 0.0f, 0.4f);
    sub_111860(0.0f, 6.2831855f, 0.0f, 0.0f);
    sub_111920(0.2f, 0.5f, 6.0f, 0.0f);
    sub_1117F0(0.0875f, 0.0f, 0.525f, 0.0f, 1.0f, 0.525f);
    particleDefInit(&unk_7313F0[0], (int)&unk_72F738[0], 0, 7, 0.75f, 0.625f, 0.7f);
    sub_111510(1.0f, 0.0f, 37.5f, 0.0f);
    sub_1114D0(0.0f, 0.0f);

    emitterDefInit(&unk_72F738[1], 0, 0, 3, 1.5f, 850, 0, 1.0f);
    sub_111680(0x471A1A4F, 0x471A1A4F, 0, 1.0f, 0.0f, 0.0f, 0.4f);
    sub_111860(0.0f, 6.2831855f, 0.0f, 0.0f);
    sub_111920(0.2f, 0.5f, 6.0f, 0.0f);
    sub_1117F0(0.0625f, 0.0f, 0.375f, 0.0f, 1.0f, 0.375f);
    particleDefInit(&unk_7313F0[1], (int)&unk_72F738[1], 0, 7, 1.375f, 0.625f, 0.7f);
    sub_111510(1.0f, 0.0f, 37.5f, 0.0f);
    sub_1114D0(0.0f, 0.0f);

    emitterDefInit(&unk_72F738[2], 0, 1, 3, 1.5f, 850, 0, 1.0f);
    sub_111680(0x47221A4F, 0x47221A4F, 0, 1.0f, 0.0f, 0.0f, 0.4f);
    sub_111860(0.0f, 6.2831855f, 0.0f, 0.0f);
    sub_111920(0.2f, 0.5f, 6.0f, 0.0f);
    sub_1117F0(0.06875f, 0.0f, 0.275f, 0.0f, 1.0f, 0.275f);
    particleDefInit(&unk_7313F0[2], (int)&unk_72F738[2], 0, 7, 1.5f, 0.625f, 0.7f);
    sub_111510(1.0f, 0.0f, 37.5f, 0.0f);
    sub_1114D0(0.0f, 0.0f);

    emitterDefInit(&unk_72F738[3], 0, 1, 3, 1.5f, 850, 0, 1.0f);
    sub_111680(0x0712124F, 0x3712124F, 0, 1.0f, 0.0f, 0.0f, 0.4f);
    sub_111860(0.0f, 6.2831855f, 0.0f, 0.0f);
    sub_111920(0.2f, 0.5f, 3.0f, 0.0f);
    sub_1117F0(0.02f, 0.0f, 0.08f, 0.0f, 1.0f, 0.06f);
    particleDefInit(&unk_7313F0[3], (int)&unk_72F738[3], 0, 15, 0.7f, 0.025f, 0.1f);
    sub_111510(1.0f, 0.0f, 75.0f, 0.0f);
    sub_1114D0(0.0f, 0.0f);

    emitterDefInit(&unk_72F738[4], 0, 0, 3, 1.5f, 850, 0, 1.0f);
    sub_111680(0x2F00005F, 0x2F00005F, 0, 1.0f, 0.0f, 0.3f, 0.55f);
    sub_111860(0.0f, 6.2831855f, 0.0f, 0.0f);
    sub_111920(0.2f, 0.5f, 3.0f, 0.0f);
    sub_1117F0(0.02f, 0.0f, 0.08f, 0.0f, 1.0f, 0.06f);
    particleDefInit(&unk_7313F0[4], (int)&unk_72F738[4], 0, 15, 0.7f, 0.025f, 0.1f);
    sub_111510(1.0f, 0.0f, 75.0f, 0.0f);
    sub_1114F0(0.0f, 0.0f);
    sub_1114D0(0.0f, 0.0f);

    emitterDefInit(&unk_72F738[5], 0, 0, 3, 0.47f, 850, 0, 1.0f);
    sub_111680(0x0F0F0F4F, 0x0F0F0F0F, 0, 1.0f, 0.0f, 0.0f, 0.4f);
    sub_111860(0.0f, 6.2831855f, 0.0f, 0.0f);
    sub_111920(0.2f, 0.5f, 6.0f, 0.0f);
    sub_1117F0(0.0875f, 0.0f, 0.525f, 0.0f, 1.0f, 0.525f);
    particleDefInit(&unk_7313F0[5], (int)&unk_72F738[5], 0, 1, 0.75f, 0.625f, 0.7f);
    sub_111510(1.0f, 0.0f, 75.0f, 0.0f);
    sub_1114D0(0.0f, 0.0f);

    emitterDefInit(&unk_72F738[6], 0, 0, 3, 0.55f, 850, 0, 1.0f);
    sub_111680(0x0F0F0F4F, 0x0F0F0F0F, 0, 1.0f, 0.0f, 0.0f, 0.4f);
    sub_111860(0.0f, 6.2831855f, 0.0f, 0.0f);
    sub_111920(0.2f, 0.5f, 6.0f, 0.0f);
    sub_1117F0(0.0625f, 0.0f, 0.375f, 0.0f, 1.0f, 0.375f);
    particleDefInit(&unk_7313F0[6], (int)&unk_72F738[6], 0, 1, 1.375f, 0.625f, 0.7f);
    sub_111510(1.0f, 0.0f, 75.0f, 0.0f);
    sub_1114D0(0.0f, 0.0f);

    emitterDefInit(&unk_72F738[7], 0, 0, 3, 0.7f, 850, 0, 1.0f);
    sub_111680(0x0F0F0F4F, 0x0F0F0F0F, 0, 1.0f, 0.0f, 0.0f, 0.4f);
    sub_111860(0.0f, 6.2831855f, 0.0f, 0.0f);
    sub_111920(0.2f, 0.5f, 6.0f, 0.0f);
    sub_1117F0(0.06875f, 0.0f, 0.275f, 0.0f, 1.0f, 0.275f);
    particleDefInit(&unk_7313F0[7], (int)&unk_72F738[7], 0, 1, 1.5f, 0.625f, 0.7f);
    sub_111510(1.0f, 0.0f, 75.0f, 0.0f);
    sub_1114D0(0.0f, 0.0f);

    emitterDefInit(&unk_72F738[8], 0, 0, 3, 1.5f, 850, 0, 1.0f);
    sub_111680(0x0F0F0F4F, 0x0F0F0F0F, 0, 1.0f, 0.0f, 0.0f, 0.4f);
    sub_111860(0.0f, 6.2831855f, 0.0f, 0.0f);
    sub_111920(0.2f, 0.5f, 3.0f, 0.0f);
    sub_1117F0(0.04f, 0.0f, 0.16f, 0.0f, 1.0f, 0.16f);
    particleDefInit(&unk_7313F0[8], (int)&unk_72F738[8], 0, 15, 0.7f, 0.025f, 0.1f);
    sub_111510(1.0f, 0.0f, 75.0f, 0.0f);
    sub_1114D0(0.0f, 0.0f);

    emitterDefInit(&unk_72F738[9], 0, 0, 3, 1.5f, 813, 0, 1.0f);
    sub_111680(0x0000005F, 0x0000005F, 0, 1.0f, 0.0f, 0.3f, 0.55f);
    sub_111860(0.0f, 6.2831855f, 0.0f, 0.0f);
    sub_111920(0.2f, 0.5f, 3.0f, 0.0f);
    sub_1117F0(0.04f, 0.0f, 0.16f, 0.0f, 1.0f, 0.16f);
    particleDefInit(&unk_7313F0[9], (int)&unk_72F738[9], 0, 15, 0.7f, 0.025f, 0.1f);
    sub_111510(1.0f, 0.0f, 75.0f, 0.0f);
    sub_1114F0(0.0f, 0.0f);
    sub_1114D0(0.0f, 0.0f);

    emitterDefInit(&unk_72F738[10], 0, 0, 3, 0.47f, 850, 0, 1.0f);
    sub_111860(0.0f, 6.2831855f, 0.0f, 0.0f);
    sub_111680(0xC89B504F, 0xC89B500F, 0, 1.0f, 0.0f, 0.0f, 0.4f);
    sub_111920(0.2f, 0.5f, 6.0f, 0.0f);
    sub_1117F0(0.0875f, 0.0f, 0.525f, 0.0f, 1.0f, 0.525f);
    particleDefInit(&unk_7313F0[10], (int)&unk_72F738[10], 0, 1, 0.75f, 0.625f, 0.7f);
    sub_111510(1.0f, 0.0f, 75.0f, 0.0f);
    sub_1114D0(0.0f, 0.0f);

    emitterDefInit(&unk_72F738[11], 0, 0, 3, 0.55f, 850, 0, 1.0f);
    sub_111680(0xC89B504F, 0xC89B500F, 0, 1.0f, 0.0f, 0.0f, 0.4f);
    sub_111860(0.0f, 6.2831855f, 0.0f, 0.0f);
    sub_111920(0.2f, 0.5f, 6.0f, 0.0f);
    sub_1117F0(0.0625f, 0.0f, 0.375f, 0.0f, 1.0f, 0.375f);
    particleDefInit(&unk_7313F0[11], (int)&unk_72F738[11], 0, 1, 1.375f, 0.625f, 0.7f);
    sub_111510(1.0f, 0.0f, 75.0f, 0.0f);
    sub_1114D0(0.0f, 0.0f);

    emitterDefInit(&unk_72F738[12], 0, 1, 3, 0.7f, 850, 0, 1.0f);
    sub_111680(0xC89B504F, 0xC89B500F, 0, 1.0f, 0.0f, 0.0f, 0.4f);
    sub_111860(0.0f, 6.2831855f, 0.0f, 0.0f);
    sub_111920(0.2f, 0.5f, 6.0f, 0.0f);
    sub_1117F0(0.06875f, 0.0f, 0.275f, 0.0f, 1.0f, 0.275f);
    particleDefInit(&unk_7313F0[12], (int)&unk_72F738[12], 0, 1, 1.5f, 0.625f, 0.7f);
    sub_111510(1.0f, 0.0f, 75.0f, 0.0f);
    sub_1114D0(0.0f, 0.0f);

    emitterDefInit(&unk_72F738[13], 0, 0, 3, 1.5f, 850, 0, 1.0f);
    sub_111680(0xB9647D05, 0xB97D3205, 0, 0.1f, 0.0f, 0.0f, 0.4f);
    sub_111860(0.0f, 6.2831855f, 0.0f, 0.0f);
    sub_111920(0.2f, 0.5f, 3.0f, 0.0f);
    sub_1117F0(0.04f, 0.0f, 0.16f, 0.0f, 1.0f, 0.16f);
    particleDefInit(&unk_7313F0[13], (int)&unk_72F738[13], 0, 15, 0.7f, 0.025f, 0.1f);
    sub_111510(1.0f, 0.0f, 75.0f, 0.0f);
    sub_1114D0(0.0f, 0.0f);

    emitterDefInit(&unk_72F738[14], 0, 1, 3, 1.5f, 850, 0, 1.0f);
    sub_111680(0x120D054F, 0x120D054F, 0, 1.0f, 0.0f, 0.3f, 0.55f);
    sub_111860(0.0f, 6.2831855f, 0.0f, 0.0f);
    sub_111920(0.2f, 0.5f, 3.0f, 0.0f);
    sub_1117F0(0.04f, 0.0f, 0.16f, 0.0f, 1.0f, 0.16f);
    particleDefInit(&unk_7313F0[14], (int)&unk_72F738[14], 0, 15, 0.7f, 0.025f, 0.1f);
    sub_111510(1.0f, 0.0f, 1.0f, 0.0f);
    sub_1114F0(0.0f, 0.0f);
    sub_1114D0(0.0f, 0.0f);

    emitterDefInit(&unk_72F738[15], 0, 0, 3, 0.47f, 850, 0, 1.0f);
    sub_111680(0x0F0F0F4F, 0x0F0F0F0F, 0, 0.3f, 0.0f, 0.0f, 0.4f);
    sub_111860(0.0f, 6.2831855f, 0.0f, 0.0f);
    sub_111920(0.2f, 0.5f, 6.0f, 0.0f);
    sub_1117F0(0.0875f, 0.0f, 0.525f, 0.0f, 1.0f, 0.525f);
    particleDefInit(&unk_7313F0[15], (int)&unk_72F738[15], 0, 1, 0.75f, 0.625f, 0.7f);
    sub_111510(1.0f, 0.0f, 75.0f, 0.0f);
    sub_1114D0(0.0f, 0.0f);

    emitterDefInit(&unk_72F738[16], 0, 0, 3, 0.55f, 850, 0, 1.0f);
    sub_111680(0x0F0F0F4F, 0x0F0F0F0F, 0, 0.3f, 0.0f, 0.0f, 0.4f);
    sub_111860(0.0f, 6.2831855f, 0.0f, 0.0f);
    sub_111920(0.2f, 0.5f, 6.0f, 0.0f);
    sub_1117F0(0.0625f, 0.0f, 0.375f, 0.0f, 1.0f, 0.375f);
    particleDefInit(&unk_7313F0[16], (int)&unk_72F738[16], 0, 1, 1.375f, 0.625f, 0.7f);
    sub_111510(1.0f, 0.0f, 75.0f, 0.0f);
    sub_1114D0(0.0f, 0.0f);

    emitterDefInit(&unk_72F738[17], 0, 0, 3, 0.7f, 850, 0, 1.0f);
    sub_111680(0x0F0F0F4F, 0x0F0F0F0F, 0, 0.3f, 0.0f, 0.0f, 0.4f);
    sub_111860(0.0f, 6.2831855f, 0.0f, 0.0f);
    sub_111920(0.2f, 0.5f, 6.0f, 0.0f);
    sub_1117F0(0.06875f, 0.0f, 0.275f, 0.0f, 1.0f, 0.275f);
    particleDefInit(&unk_7313F0[17], (int)&unk_72F738[17], 0, 1, 1.5f, 0.625f, 0.7f);
    sub_111510(1.0f, 0.0f, 75.0f, 0.0f);
    sub_1114D0(0.0f, 0.0f);

    emitterDefInit(&unk_72F738[18], 0, 0, 3, 1.5f, 850, 0, 1.0f);
    sub_111680(0x0F0F0F4F, 0x0F0F0F0F, 0, 0.3f, 0.0f, 0.0f, 0.4f);
    sub_111860(0.0f, 6.2831855f, 0.0f, 0.0f);
    sub_111920(0.2f, 0.5f, 3.0f, 0.0f);
    sub_1117F0(0.04f, 0.0f, 0.16f, 0.0f, 1.0f, 0.16f);
    particleDefInit(&unk_7313F0[18], (int)&unk_72F738[18], 0, 15, 0.7f, 0.025f, 0.1f);
    sub_111510(1.0f, 0.0f, 75.0f, 0.0f);
    sub_1114D0(0.0f, 0.0f);

    emitterDefInit(&unk_72F738[19], 0, 0, 3, 1.5f, 813, 0, 1.0f);
    sub_111680(0x0000005F, 0x0000005F, 0, 0.3f, 0.0f, 0.3f, 0.55f);
    sub_111860(0.0f, 6.2831855f, 0.0f, 0.0f);
    sub_111920(0.2f, 0.5f, 3.0f, 0.0f);
    sub_1117F0(0.04f, 0.0f, 0.16f, 0.0f, 1.0f, 0.16f);
    particleDefInit(&unk_7313F0[19], (int)&unk_72F738[19], 0, 15, 0.7f, 0.025f, 0.1f);
    sub_111510(1.0f, 0.0f, 75.0f, 0.0f);
    sub_1114F0(0.0f, 0.0f);
    sub_1114D0(0.0f, 0.0f);

    emitterDefInit(&unk_72F738[20], 0, 0, 3, 0.47f, 850, 0, 1.0f);
    sub_111680(0x0F0F0F4F, 0x0F0F0F0F, 0, 0.3f, 0.0f, 0.0f, 0.4f);
    sub_111860(0.0f, 6.2831855f, 0.0f, 0.0f);
    sub_111920(0.2f, 0.5f, 6.0f, 0.0f);
    sub_1117F0(0.0875f, 0.0f, 0.525f, 0.0f, 1.0f, 0.525f);
    particleDefInit(&unk_7313F0[20], (int)&unk_72F738[20], 0, 1, 0.75f, 0.625f, 0.7f);
    sub_111510(1.0f, 0.0f, 75.0f, 0.0f);
    sub_1114D0(0.0f, 0.0f);

    emitterDefInit(&unk_72F738[21], 0, 0, 3, 0.47f, 850, 0, 1.0f);
    sub_111680(0x0F0F0F4F, 0x0F0F0F0F, 0, 0.3f, 0.0f, 0.0f, 0.4f);
    sub_111860(0.0f, 6.2831855f, 0.0f, 0.0f);
    sub_111920(0.2f, 0.5f, 6.0f, 0.0f);
    sub_1117F0(0.0875f, 0.0f, 1.525f, 1.0f, 1.0f, 1.525f);
    particleDefInit(&unk_7313F0[21], (int)&unk_72F738[21], 0, 1, 0.75f, 0.625f, 0.7f);
    sub_111510(1.0f, 0.0f, 75.0f, 0.0f);
    sub_1114D0(0.0f, 0.0f);

    emitterDefInit(&unk_72F738[22], 0, 1, 3, 0.47f, 850, 0, 1.0f);
    sub_111680(0x0F0F0F4F, 0x0F0F0F0F, 0, 0.3f, 0.0f, 0.0f, 0.4f);
    sub_111860(0.0f, 6.2831855f, 0.0f, 0.0f);
    sub_111920(0.2f, 0.5f, 6.0f, 0.0f);
    sub_1117F0(0.1875f, 0.0f, 1.025f, 0.0f, 1.0f, 1.025f);
    particleDefInit(&unk_7313F0[22], (int)&unk_72F738[22], 0, 1, 0.75f, 0.625f, 0.7f);
    sub_111510(1.0f, 0.0f, 75.0f, 0.0f);
    sub_1114D0(0.0f, 0.0f);

    emitterDefInit(&unk_72F738[23], 0, 1, 17, 2.0f, 849, 0, 1.0f);
    sub_111680(0x060609FF, 0x09090BFF, 0x101010FF, 1.0f, 0.0f, 0.0f, 0.6f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(0.001f, 0.8f, 3.8f, 0.78f);
    sub_1117F0(0.066f, 0.008f, 0.324f, 0.01f, 1.0f, 0.5f);
    particleDefInit(&unk_7313F0[23], (int)&unk_72F738[23], 0, 7, 0.52f, 0.1f, 0.07f);
    sub_111510(1.0f, 0.0f, 75.0f, 0.0f);
    sub_1114F0(0.0f, 0.0f);
    sub_1114D0(0.0f, 0.0f);

    emitterDefInit(&unk_72F738[24], 0, 0, 17, 2.0f, 849, 0, 1.0f);
    sub_111680(0x404060FF, 0x606070FF, 0x101010FF, 1.0f, 0.0f, 0.0f, 0.6f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(0.001f, 0.8f, 4.8f, 0.78f);
    sub_1117F0(0.02f, 0.008f, 0.228f, 0.01f, 1.0f, 0.5f);
    particleDefInit(&unk_7313F0[24], (int)&unk_72F738[24], 0, 7, 0.5f, 0.12f, 0.07f);
    sub_111510(1.0f, 0.0f, 75.0f, 0.0f);
    sub_1114F0(0.0f, 0.0f);
    sub_1114D0(0.0f, 0.0f);

    emitterDefInit(&unk_72F738[25], 0, 0, 3, 0.47f, 850, 0, 1.0f);
    sub_111680(0x0F0F0F4F, 0x0F0F0F0F, 0, 0.3f, 0.0f, 0.0f, 0.4f);
    sub_111860(0.0f, 6.2831855f, 0.0f, 0.0f);
    sub_111920(0.2f, 0.5f, 6.0f, 0.0f);
    sub_1117F0(0.0875f, 0.0f, 0.525f, 0.0f, 1.0f, 0.525f);
    particleDefInit(&unk_7313F0[25], (int)&unk_72F738[25], 0, 1, 0.75f, 0.625f, 0.7f);
    sub_111510(1.0f, 0.0f, 75.0f, 0.0f);
    sub_1114D0(0.0f, 0.0f);

    emitterDefInit(&unk_72F738[26], 0, 0, 3, 0.47f, 850, 0, 1.0f);
    sub_111680(0x0F0F0F4F, 0x0F0F0F0F, 0, 0.3f, 0.0f, 0.0f, 0.4f);
    sub_111860(0.0f, 6.2831855f, 0.0f, 0.0f);
    sub_111920(0.2f, 0.5f, 6.0f, 0.0f);
    sub_1117F0(0.0875f, 0.0f, 1.525f, 1.0f, 1.0f, 1.525f);
    particleDefInit(&unk_7313F0[26], (int)&unk_72F738[26], 0, 1, 0.75f, 0.625f, 0.7f);
    sub_111510(1.0f, 0.0f, 75.0f, 0.0f);
    sub_1114D0(0.0f, 0.0f);

    emitterDefInit(&unk_72F738[27], 0, 1, 3, 0.47f, 850, 0, 1.0f);
    sub_111680(0x0F0F0F4F, 0x0F0F0F0F, 0, 0.3f, 0.0f, 0.0f, 0.4f);
    sub_111860(0.0f, 6.2831855f, 0.0f, 0.0f);
    sub_111920(0.2f, 0.5f, 6.0f, 0.0f);
    sub_1117F0(0.1875f, 0.0f, 1.025f, 0.0f, 1.0f, 1.025f);
    particleDefInit(&unk_7313F0[27], (int)&unk_72F738[27], 0, 1, 0.75f, 0.625f, 0.7f);
    sub_111510(1.0f, 0.0f, 75.0f, 0.0f);
    sub_1114D0(0.0f, 0.0f);

    emitterDefInit(&unk_72F738[28], 0, 0, 17, 2.0f, 849, 0, 1.0f);
    sub_111680(0x06010140, 0x08010140, 0x10101040, 0.6f, 0.0f, 0.0f, 0.2f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(0.001f, 0.8f, 3.8f, 0.78f);
    sub_1117F0(0.066f, 0.008f, 0.324f, 0.01f, 1.0f, 0.5f);
    particleDefInit(&unk_7313F0[28], (int)&unk_72F738[28], 0, 7, 0.52f, 0.1f, 0.07f);
    sub_111510(1.0f, 0.0f, 75.0f, 0.0f);
    sub_1114F0(0.0f, 0.0f);
    sub_1114D0(0.0f, 0.0f);

    emitterDefInit(&unk_72F738[29], 0, 0, 17, 2.0f, 849, 0, 1.0f);
    sub_111680(0x400F0F40, 0x500F0F40, 0x10101040, 0.6f, 0.0f, 0.0f, 0.2f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(0.001f, 0.8f, 4.8f, 0.78f);
    sub_1117F0(0.02f, 0.008f, 0.228f, 0.01f, 1.0f, 0.5f);
    particleDefInit(&unk_7313F0[29], (int)&unk_72F738[29], 0, 7, 0.5f, 0.12f, 0.07f);
    sub_111510(1.0f, 0.0f, 75.0f, 0.0f);
    sub_1114F0(0.0f, 0.0f);
    sub_1114D0(0.0f, 0.0f);

    emitterDefInit(&unk_72F738[30], 0, 0, 3, 0.47f, 850, 0, 1.0f);
    sub_111680(0x007F0040, 0x007F0040, 0, 0.3f, 0.0f, 0.0f, 0.4f);
    sub_111860(0.0f, 6.2831855f, 0.0f, 0.0f);
    sub_111920(0.2f, 0.5f, 6.0f, 0.0f);
    sub_1117F0(0.0875f, 0.0f, 0.525f, 0.0f, 1.0f, 0.525f);
    particleDefInit(&unk_7313F0[30], (int)&unk_72F738[30], 0, 1, 0.75f, 0.625f, 0.7f);
    sub_111510(1.0f, 0.0f, 75.0f, 0.0f);
    sub_1114D0(0.0f, 0.0f);

    emitterDefInit(&unk_72F738[31], 0, 0, 3, 0.47f, 850, 0, 1.0f);
    sub_111680(0x007F0040, 0x007F0040, 0, 0.3f, 0.0f, 0.0f, 0.4f);
    sub_111860(0.0f, 6.2831855f, 0.0f, 0.0f);
    sub_111920(0.2f, 0.5f, 6.0f, 0.0f);
    sub_1117F0(0.0875f, 0.0f, 1.525f, 1.0f, 1.0f, 1.525f);
    particleDefInit(&unk_7313F0[31], (int)&unk_72F738[31], 0, 1, 0.75f, 0.625f, 0.7f);
    sub_111510(1.0f, 0.0f, 75.0f, 0.0f);
    sub_1114D0(0.0f, 0.0f);

    emitterDefInit(&unk_72F738[32], 0, 1, 3, 0.47f, 850, 0, 1.0f);
    sub_111680(0x007F0040, 0x007F0040, 0, 0.3f, 0.0f, 0.0f, 0.4f);
    sub_111860(0.0f, 6.2831855f, 0.0f, 0.0f);
    sub_111920(0.2f, 0.5f, 6.0f, 0.0f);
    sub_1117F0(0.1875f, 0.0f, 1.025f, 0.0f, 1.0f, 1.025f);
    particleDefInit(&unk_7313F0[32], (int)&unk_72F738[32], 0, 1, 0.75f, 0.625f, 0.7f);
    sub_111510(1.0f, 0.0f, 75.0f, 0.0f);
    sub_1114D0(0.0f, 0.0f);

    emitterDefInit(&unk_72F738[33], 0, 0, 17, 2.0f, 849, 0, 1.0f);
    sub_111680(0x007F0040, 0x00400040, 0x10101040, 0.6f, 0.0f, 0.0f, 0.2f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(0.001f, 0.8f, 3.8f, 0.78f);
    sub_1117F0(0.066f, 0.008f, 0.324f, 0.01f, 1.0f, 0.5f);
    particleDefInit(&unk_7313F0[33], (int)&unk_72F738[33], 0, 7, 0.52f, 0.1f, 0.07f);
    sub_111510(1.0f, 0.0f, 75.0f, 0.0f);
    sub_1114F0(0.0f, 0.0f);
    sub_1114D0(0.0f, 0.0f);

    emitterDefInit(&unk_72F738[34], 0, 0, 17, 2.0f, 849, 0, 1.0f);
    sub_111680(0x007F0040, 0x00400040, 0x10101040, 0.6f, 0.0f, 0.0f, 0.2f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(0.001f, 0.8f, 4.8f, 0.78f);
    sub_1117F0(0.02f, 0.008f, 0.228f, 0.01f, 1.0f, 0.5f);
    particleDefInit(&unk_7313F0[34], (int)&unk_72F738[34], 0, 7, 0.5f, 0.12f, 0.07f);
    sub_111510(1.0f, 0.0f, 75.0f, 0.0f);
    sub_1114F0(0.0f, 0.0f);
    sub_1114D0(0.0f, 0.0f);
}


/* loads what these props need */
void sub_AC8A0(void)
{
    sub_A5E40(23);
    sub_A5E40(24);
    sub_A5E40(25);
    sub_A5E40(26);
    sub_A5E40(27);
    sub_A5E40(28);
    sub_A5E40(29);
    sub_A5E40(30);
    sub_A5E40(31);
    sub_A5E40(32);
    sub_A5E40(33);
    sub_A5E40(34);
    sub_A5E40(41);
    sub_A5E40(42);
    sub_A5E40(43);
    sub_A5E40(661);
    sub_A5E40(20);
    sub_A5E40(21);
    sub_A5E40(22);
    sub_A9430();
    sub_AC650();
}


#define MAX(a, b) ((a) > (b) ? (a) : (b))

extern float dword_4D98AC[3];           /* how strong each of the three kinds of drops is */

static __inline float lengthSquared(float x, float y, float z)
{
    return x * x + y * y + z * z;
}

/* a thing that holds water or the like is hit: it leaks from the place of the hit, or bursts and pours out all of it */
void sub_AD910(Damage *hit)
{
    Prop *p = hit->target;
    BreakData *d = p->data;
    float all = p->unk1C0.z * p->unk1C0.x * p->unk1C0.y * 8.0f;
    float above = 0.0f;
    int i;

    if (hit->type != -1 && (dword_4DEB28[hit->type].flags & 0x80) && hit->position)
        above = sub_AC370(p, hit->position->y);
    else if (hit->type != -1 && (dword_4DEB28[hit->type].flags & 2))
        above = all - d->unkA4;
    if (hit->type == 0) {
        SoundRequest request;

        sub_45390(&request);
        request.pos.x = p->pos.x;
        request.pos.y = p->pos.y;
        request.hasPos = 1;
        request.id = 3485;
        request.pos.z = p->pos.z;
        sub_45820(&request);
        return;
    }
    if (above > 0.0f && hit->type != -1 && (dword_4DEB28[hit->type].flags & 0x80) && p->health > 0.0f && hit->position && hit->unk2C) {
        float strength;

        p->health -= hit->amount * 0.2f;
        if (p->health < 0.05f)
            p->health = 0.05f;
        if (above > all)
            above = all;
        strength = above / d->unk10;
        if (strength > 0.2f) {
            int higher = 0;
            int k;

            for (k = 0; k < 8; k++) {
                if (emitterValid(d->emitters[k])) {
                    Emitter *e = d->emitters[k];

                    if (lengthSquared(e->pos.x - hit->position->x, e->pos.y - hit->position->y, e->pos.z - hit->position->z) < 0.008f)
                        return;
                    if (hit->position->y > d->emitters[k]->pos.y)
                        higher++;
                }
            }
            if (higher < 8) {
                for (i = 0; i < 2; i++) {
                    Wall *surface = 0;
                    float ground;

                    if (emitterValid(d->emitters[d->nextLeak]))
                        emitterRelease(d->emitters[d->nextLeak]);
                    sub_111AE0(&d->emitters[d->nextLeak], &unk_7313F0[d->leakKind + i + 3], 0x1C00, hit->position, hit->unk2C);
                    sub_10E780(d->emitters[d->nextLeak], d->leakByte);
                    ground = sub_C3E60(&p->pos, 0.01f, 0.5f, &surface, 0, 0);
                    emitterSetGround(d->emitters[d->nextLeak], ground);
                    emitterSetLength(d->emitters[d->nextLeak], strength);
                    d->nextLeak = (d->nextLeak + 1) % 8;
                }
            }
        }
        p->flags |= 0x4000000;
        sub_A5CE0(p, 3, sub_AC460);
        if (d->sound == -1) {
            SoundRequest request;

            sub_45390(&request);
            request.id = d->leakKind == 5 ? 841 : 3068;
            request.pos.x = hit->position->x;
            request.pos.y = hit->position->y;
            request.pos.z = hit->position->z;
            request.range = 30.0f;
            request.env4 = 16;
            request.flags |= 0x80;
            request.hasPos = 1;
            d->sound = sub_45820(&request);
        }
    } else if (all - d->unkA4 <= all * 0.35f || p->health < 0.2f || (hit->type != -1 && (dword_4DEB28[hit->type].flags & 2))) {
        if (p->health == 3.4028235e38f)
            return;
        if (p->health > 0.0f) {
            float time = 0.0f;

            for (i = 0; i < 10; i++)
                if (emitterValid(d->emitters[i]))
                    emitterRelease(d->emitters[i]);
            if (above > all * 0.1f) {
                float share = above / all;
                int count = (int)MAX(2.0f, share * 10.0f);

                for (i = 0; i < count; i++) {
                    float strength = (1.0f - (float)i / (float)count) * share;
                    Vec3 pos, way;
                    float square, inv;
                    int kind;

                    pos.x = (RANDOM() - 0.5f) * 0.3f + p->pos.x;
                    pos.y = RANDOM() * p->unk1C0.y * 0.75f + p->centre.y + p->pos.y;
                    pos.z = (RANDOM() - 0.5f) * 0.3f + p->pos.z;
                    way.x = 0.0f;
                    way.y = -1.0f;
                    way.z = 0.0f;
                    square = way.x * way.x + way.y * way.y + way.z * way.z;
                    if (square > 0.0000001f) {
                        inv = divSqrt(1.0f, square);
                        way.x = inv * way.x;
                        way.y = inv * way.y;
                        way.z = inv * way.z;
                    }
                    emitterHandleInit(&d->emitters[i]);
                    kind = i % (sizeof(dword_4D98AC) / sizeof(dword_4D98AC[0]));
                    sub_111AE0(&d->emitters[i], &unk_7313F0[d->leakKind + kind], 0x1C00, &pos, &way);
                    if (emitterValid(d->emitters[i])) {
                        float delay = (float)i * (1.0f / 3.0f);
                        Wall *surface = 0;
                        float ground;

                        delay *= 0.6f;
                        sub_10EB90(d->emitters[i], dword_4D98AC[kind] * strength * 0.013333334f);
                        sub_10ECB0(d->emitters[i], delay);
                        sub_10E780(d->emitters[i], d->leakByte);
                        ground = sub_C3E60(&p->pos, 0.01f, 0.5f, &surface, 0, 0);
                        emitterSetGround(d->emitters[i], ground);
                        time = delay + 1.2f;
                        emitterSetLength(d->emitters[i], time * 4.0f);
                    }
                    if (d->sound == -1) {
                        SoundRequest request;

                        sub_45390(&request);
                        request.id = d->leakKind == 5 ? 841 : 3068;
                        request.pos.x = pos.x;
                        request.pos.y = pos.y;
                        request.pos.z = pos.z;
                        request.range = 30.0f;
                        request.flags |= 0x80;
                        request.hasPos = 1;
                        d->sound = sub_45820(&request);
                    }
                }
            }
            p->obj->shownParts &= ~2;
            p->obj->shownParts |= 4;
            d->unkA8 = all;
            if (time > 0.0f) {
                d->unk10 = (all - d->unkA4) / time;
                p->flags |= 0x4000000;
                sub_A5CE0(p, 3, sub_AC460);
            } else {
                d->unkA4 = all;
            }
            p->health = 0.0f;
            sub_BC670(p);
        } else if (d->unkA4 >= d->unkA8) {
            sub_AC400(p);
            p->obj->shownParts &= ~6;
            p->obj->shownParts |= 8;
            d->unkA8 = all;
            sub_9E720(p, 0);
            p->health = 0.0f;
            sub_BC670(p);
        }
        if (p->handler[1] && p->health <= 0.0f) {
            p->handler[1](p, 0);
            sub_A5CE0(p, 1, 0);
        }
    }
}

/* callback 3 of a burst tank that flies about while it empties */
void sub_AE290(Prop *p)
{
    float *m = bodyGet(p->body)->unk000;
    BreakData *d = p->data;
    Vec3 dir, shake;
    float *size;
    float left, dt;
    int i;
    dir.x = 0.0f - m[4];
    dir.y = 0.0f - m[5];
    dir.z = 0.0f - m[6];
    size = sub_167A70(p->body);
    left = size[0] * size[1] * size[2] * 8.0f - d->unkA4;
    for (i = 0; i < 2; i++) {
        if (emitterValid(d->emitters[i])) {
            emitterSetPos(d->emitters[i], &p->pos);
            emitterSetRot(d->emitters[i], &dir);
        }
    }
    if (left > 0.0f) {
        Vec3 push;

        push.x = (randomFloat() - 0.5f) * 2.0f;
        push.y = (randomFloat() - 0.5f) * 2.0f;
        push.z = (randomFloat() - 0.5f) * 2.0f;
        shake.x = push.x * 800.0f;
        shake.y = push.y * 800.0f;
        shake.z = push.z * 800.0f;
        push.x = m[4] * 1800.0f + shake.x;
        push.y = m[5] * 1800.0f + shake.y;
        push.z = m[6] * 1800.0f + shake.z;
        sub_16C710(p->body, &p->pos, &push);
        dt = 1.0f / dword_4E8CEC;
        d->unkA4 += dt * dword_4E794C * 4.0f;
    } else if (sub_1679A0(p->body)) {
        p->state = 7;
        p->unk1A4 = (int)(dword_4E8CEC * 5.0f);
        sub_A5CE0(p, 3, sub_AC560);
    }
}

/* a tank bursts: it becomes a body driven by two jets */
void sub_AE4F0(Prop *p, int explode)
{
    BreakData *d = p->data;
    Vec3 dir, pos;
    p->obj->shownParts &= ~1;
    p->obj->shownParts |= 2;
    p->health = 0.0f;
    sub_9E720(p, 0);
    p->flags &= ~0x10;
    sub_AC400(p);
    if (p->flags & 0x10000)
        sub_E0520(p);
    sub_BC670(p);
    sub_167F90(p);
    if (!sub_16C020(1)) {
        p->state = 9;
        p->unk1A4 = (int)(dword_4E8CEC * 2.0f);
        sub_A5CE0(p, 3, sub_AC560);
        return;
    }
    if (!p->body) {
        p->body = sub_16C170(p, 1);
        sub_172760(p->body, p, 1, -1, 0x200180);
    }
    dir.x = 0.0f - bodyGet(p->body)->unk000[4];
    dir.y = 0.0f - bodyGet(p->body)->unk000[5];
    dir.z = 0.0f - bodyGet(p->body)->unk000[6];
    sub_111AE0(&d->emitters[0], &unk_72F600, 0x1006, &p->pos, &dir);
    sub_111AE0(&d->emitters[1], &unk_732600, 0x1006, &p->pos, &dir);
    emitterEnable(d->emitters[0]);
    emitterEnable(d->emitters[1]);
    {
        float *size = sub_167A70(p->body);
        float all = size[0] * size[1] * size[2] * 8.0f;
        d->unkA4 = (randomFloat() + all) * 0.2f;
        emitterSetLength(d->emitters[0], (all - d->unkA4) * 0.8f);
        emitterSetLength(d->emitters[1], (all - d->unkA4) * 0.8f);
    }
    if (explode) {
        pos.x = p->centre.x + p->pos.x;
        pos.y = p->centre.y + p->pos.y;
        pos.z = p->centre.z + p->pos.z;
        sub_EFBD0(10, 23, &pos, &dir, p->unk210, p, 0.0f, 1);
    }
    sub_A5CE0(p, 3, sub_AE290);
}

/* damage to a tank */
void sub_AE790(Damage *hit)
{
    Prop *p = hit->target;
    float health;
    if ((p->flags09C & 0x100000) && hit->type != 23 && !(damageTypeGetFlags(hit->type) & 0x800))
        return;
    if (hit->type == 23)
        return;
    p->unk210 = hit->weapon;
    p->health -= hit->amount;
    if (p->health <= 0.0f && (p->obj->shownParts & 1)) {
        sub_AE4F0(p, 1);
        return;
    }
    health = p->health;
    p->health = 3.4028235e38f;
    sub_AD910(hit);
    p->health = health;
}

/* damage to a tank that bursts at once when it is hit by its own kind */
void sub_AE830(Damage *hit)
{
    Prop *p = hit->target;
    if ((p->flags09C & 0x100000) && hit->type != 23 && !(damageTypeGetFlags(hit->type) & 0x800))
        return;
    p->unk210 = hit->weapon;
    if (!hit->attacker || hit->attacker->modelNum != p->modelNum || p->state)
        p->health = 0.0f;
    if (p->health <= 0.0f && (p->obj->shownParts & 1))
        sub_AE4F0(p, 1);
}

void sub_AE240(Prop *p, float seconds, int flags)
{
    if (flags) {
        p->state = flags | 1;
        p->unk1A4 = (int)(dword_4E8CEC * seconds);
        sub_A5CE0(p, 3, sub_AC560);
    }
}

/* what a new thing of kind 0x80 gets from the one who makes it */
typedef struct BreakStart {
    float *speed;               /* 0x00 of a piece: its speed, and the height of the floor */
    int  *unk04;                /* 0x04 for BreakData.unk00 */
    void (*freed)(int *);       /* 0x08 for BreakData.unk04 */
    int   unk0C;                /* 0x0C */
} BreakStart;

/* created */
void sub_AC940(Prop *p, BreakStart *start)
{
    BreakData *d;
    float *speed;
    int *owner;
    void (*freed)(int *);
    if (start) {
        speed = start->speed;
        owner = start->unk04;
        freed = start->freed;
    } else {
        speed = 0;
        owner = 0;
        freed = 0;
    }
    if (p->def->flags & 8) {
        if (dword_72F6B0[dword_7327A4])
            propFree(dword_72F6B0[dword_7327A4]);
        dword_72F6B0[dword_7327A4] = p;
        p->data = &dword_72F730[dword_7327A4];
        dword_7327A4 = (dword_7327A4 + 1) % dword_7313EC;
    } else {
        if (!dword_72F728[dword_7327A8]) {
            dword_72F728[dword_7327A8] = memAlloc(sizeof(BreakData), 1);
            memset(dword_72F728[dword_7327A8], 0, sizeof(BreakData));
        }
        p->data = dword_72F728[dword_7327A8];
        dword_7327A8++;
    }
    d = p->data;
    memset(d, 0, sizeof(BreakData));
    d->unk00 = owner;
    d->unk04 = freed;
    d->unk08 = speed;
    d->sound = -1;
    d->unk158 = -1;
    d->unk10 = 1.0f;
    d->unk14 = 1.0f;
    d->unk18 = 1.0f;
    d->unk1C = 1.0f;
    d->unk15C = start ? start->unk0C : 0;
    switch (p->modelNum) {
    case 53:
        p->flags |= 0x400;
        sub_966E0(p->obj, 1, 0.0f);
        d->unk10 = 0.0f;
        objSetTint(p->obj, 2, 0, -1, 0);
        p->unk032 = 2;
        sub_A5CE0(p, 3, sub_AC800);
        break;
    case 23:
    case 24:
    case 36:
        d->unk00 = (int *)p;
        d->unk04 = freed;
        d->unkA4 = randomRange(5.0f, 10.0f);
        d->unkA8 = 0.0f;
        d->gravity = 0.96f;
        d->hitSensitivity = 0.5f;
        d->damping = 0.5f;
        p->unk0B4 = (randomFloat() - 0.5f) * 0.02f + speed[0] * 0.05f;
        p->unk0B8 = speed[1] * 0.15f;
        p->unk0BC = (randomFloat() - 0.5f) * 0.02f + speed[2] * 0.05f;
        p->unk0C0 = randomFloat() * 360.0f;
        p->heading = randomFloat() * 360.0f;
        p->unk0C8 = randomFloat() * 360.0f;
        p->unk032 = 2;
        p->unk0D4.x = randomRange(10.0f, 20.0f);
        p->unk0D4.y = randomFloat() * 8.0f;
        p->unk0D4.z = randomFloat() * 8.0f;
        d->unk10 = speed[3];
        p->obj->shownParts |= 4;
        sub_A5CE0(p, 3, sub_AB6C0);
        break;
    case 25:
    case 26:
        d->unk00 = (int *)p;
        d->unk04 = freed;
        d->unkA4 = randomRange(5.0f, 10.0f);
        d->unkA8 = 0.0f;
        d->gravity = 0.99f;
        d->hitSensitivity = 0.6f;
        d->damping = 0.65f;
        p->unk0B4 = (randomFloat() - 0.5f) * 0.02f + speed[0] * 0.05f;
        p->unk0B8 = speed[1] * 0.2f;
        p->unk0BC = (randomFloat() - 0.5f) * 0.02f + speed[2] * 0.05f;
        p->unk0C0 = randomFloat() * 360.0f;
        p->heading = randomFloat() * 360.0f;
        p->unk0C8 = randomFloat() * 360.0f;
        p->unk032 = 2;
        p->unk0D4.x = randomRange(10.0f, 20.0f);
        p->unk0D4.y = randomFloat() * 8.0f;
        p->unk0D4.z = randomFloat() * 8.0f;
        d->unk10 = speed[3];
        sub_A5CE0(p, 3, sub_AB6C0);
        break;
    case 27:
    case 28:
    case 33:
    case 34:
    case 41:
    case 42:
    case 43:
        d->unk00 = (int *)p;
        d->unk04 = freed;
        d->unkA4 = randomRange(5.0f, 10.0f);
        d->unkA8 = 0.0f;
        d->gravity = 0.95f;
        d->hitSensitivity = 0.15f;
        d->damping = 0.6f;
        p->unk0B4 = (randomFloat() - 0.5f) * 0.02f + speed[0] * 0.05f;
        p->unk0B8 = speed[1] * 0.1f;
        p->unk0BC = (randomFloat() - 0.5f) * 0.02f + speed[2] * 0.05f;
        p->unk0C0 = randomFloat() * 360.0f;
        p->heading = randomFloat() * 360.0f;
        p->unk0C8 = randomFloat() * 360.0f;
        p->unk032 = 2;
        p->unk0D4.x = randomFloat() * 10.0f;
        p->unk0D4.y = randomRange(8.0f, 16.0f);
        p->unk0D4.z = randomRange(8.0f, 16.0f);
        d->unk10 = speed[3];
        sub_A5CE0(p, 3, sub_AB6C0);
        break;
    case 29:
    case 30:
        d->unk00 = (int *)p;
        d->unk04 = freed;
        d->unkA4 = randomRange(5.0f, 10.0f);
        d->unkA8 = 0.0f;
        d->gravity = 0.38f;
        d->hitSensitivity = 0.01f;
        d->damping = 0.7f;
        p->unk0B4 = (randomFloat() - 0.5f) * 0.2f + speed[0] * 0.5f;
        p->unk0B8 = speed[1] * 0.1f;
        p->unk0BC = (randomFloat() - 0.5f) * 0.2f + speed[2] * 0.5f;
        p->unk0C0 = randomFloat() * 360.0f;
        p->heading = randomFloat() * 360.0f;
        p->unk0C8 = randomFloat() * 360.0f;
        p->unk032 = 2;
        p->unk0D4.x = randomRange(10.0f, 20.0f);
        p->unk0D4.y = randomFloat() * 8.0f;
        p->unk0D4.z = randomFloat() * 8.0f;
        d->unk10 = speed[3];
        sub_A5CE0(p, 3, sub_AB6C0);
        break;
    case 31:
    case 32:
        d->unk00 = (int *)p;
        d->unk04 = freed;
        d->unkA4 = randomRange(5.0f, 10.0f);
        d->unkA8 = 0.0f;
        d->gravity = 0.28f;
        d->hitSensitivity = 0.01f;
        d->damping = 0.8f;
        p->unk0B4 = (randomFloat() - 0.5f) * 0.2f + speed[0] * 0.3f;
        p->unk0B8 = speed[1] * 0.1f;
        p->unk0BC = (randomFloat() - 0.5f) * 0.2f + speed[2] * 0.3f;
        p->unk0C0 = randomFloat() * 360.0f;
        p->heading = randomFloat() * 360.0f;
        p->unk0C8 = randomFloat() * 360.0f;
        p->unk032 = 2;
        p->unk0D4.x = randomRange(10.0f, 20.0f);
        p->unk0D4.y = randomFloat() * 8.0f;
        p->unk0D4.z = randomFloat() * 8.0f;
        d->unk10 = speed[3];
        sub_A5CE0(p, 3, sub_AB6C0);
        break;
    }
}

void sub_AE8B0(void)
{
    propSetHandler(0x80, 0, sub_AC940);
    propSetHandler(0x80, 1, sub_A92F0);
}

/* throws pieces of a kind; flags & 1: about half of them leave puffs. Type 13 is type 0 with a time of its own for each */
void sub_AD510(int type, Vec3 *pos, Vec3 *dir, int count, float floor, int flags)
{
    float speed[4];
    Vec3 rot;
    int first, second, i;
    speed[0] = dir->x;
    speed[1] = dir->y;
    speed[2] = dir->z;
    speed[3] = floor + 0.01f;
    rot.x = 0.0f;
    rot.y = 0.0f;
    rot.z = 0.0f;
    switch (type) {
    case 0:
    case 13: first = 25; second = 26; break;
    case 1: first = 23; second = 24; break;
    case 2: first = 33; second = 34; break;
    case 3: first = 31; second = 32; break;
    case 4: first = 29; second = 30; break;
    case 5: first = 27; second = 28; break;
    case 9: first = 41; second = 41; break;
    case 10: first = 42; second = 42; break;
    case 11: first = 43; second = 43; break;
    case 12: first = 36; second = 36; break;
    default: return;
    }
    if (type == 13) {
        for (i = 0; i < count; i++) {
            Prop *p;
            if (dword_72F6A4 >= 20)
                propFree(dword_732688[0]);
            if (randomFloat() < 0.5f)
                p = sub_AB590(first, pos, &rot, (int)speed, 0, (int)sub_AB620, 0);
            else
                p = sub_AB590(second, pos, &rot, (int)speed, 0, (int)sub_AB620, 0);
            if (p) {
                BreakData *d;
                dword_732688[dword_72F6A4++] = p;
                speed[0] = randomFloat() * 6.0f - 3.0f;
                speed[1] = randomFloat() * 4.0f;
                speed[2] = randomFloat() * 6.0f - 3.0f;
                d = p->data;
                d->unkA4 = randomFloat() + 1.0f;
                d->flags = flags;
                if ((flags & 1) && (syncRand() & 1))
                    d->flags &= ~1;
            }
        }
    } else {
        for (i = 0; i < count; i++) {
            Prop *p;
            if (dword_72F6A4 >= 20)
                propFree(dword_732688[0]);
            if (randomFloat() < 0.5f)
                p = sub_AB590(first, pos, &rot, (int)speed, 0, (int)sub_AB620, 0);
            else
                p = sub_AB590(second, pos, &rot, (int)speed, 0, (int)sub_AB620, 0);
            if (p) {
                BreakData *d;
                dword_732688[dword_72F6A4++] = p;
                speed[0] = randomFloat() * 6.0f - 3.0f;
                speed[1] = randomFloat() * 4.0f;
                speed[2] = randomFloat() * 6.0f - 3.0f;
                d = p->data;
                d->flags = flags;
                if ((flags & 1) && (syncRand() & 1))
                    d->flags &= ~1;
            }
        }
    }
}

void sub_AE8E0(int a, Vec3 *b, Vec3 *c, int d, float e) { sub_AD510(a, b, c, d, e, 0); }

/* data of kind 0x4000000: position, the one before, and the difference; 36 bytes */
typedef struct TrailData { Vec3 pos, prev, delta; } TrailData;

void sub_AE9B0(Prop *p, void *arg)
{
    TrailData *d = p->data;
    d->prev.x = d->pos.x;
    d->prev.y = d->pos.y;
    d->prev.z = d->pos.z;
    d->pos.x = p->obj->mtx[12];
    d->pos.y = p->obj->mtx[13];
    d->pos.z = p->obj->mtx[14];
    d->delta.x = d->pos.x - d->prev.x;
    d->delta.y = d->pos.y - d->prev.y;
    d->delta.z = d->pos.z - d->prev.z;
}
