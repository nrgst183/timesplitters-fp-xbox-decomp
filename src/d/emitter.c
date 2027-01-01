/* Live particle emitters: a pool of Emitter structs on a used and a free list. */
#include <string.h>
#include "maths.h"
#include "particle.h"
#include "actors.h"
#include "system.h"
#include "effects.h"
#include "texture.h"
#include "cpu.h"
#include "game.h"
#include <math.h>
#include "rooms.h"
#include "draw.h"
#include "drawcalls.h"
#include "screen.h"
#include "model.h"
#include "curves.h"
#include "spawn.h"
#include "worldcalls.h"

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))



static Emitter *g_emitterFree;
static Emitter *g_emitterHead;
static Emitter *g_emitterTail;
static int g_numEmitters;
static int g_maxEmitters;
static Emitter *g_emitterPool;

int    sub_6F3E0(int);
void   sub_10D890(Emitter *, float);
void   sub_118C90(int, Vec3 *);
void   sub_1DD30(float, float, float, float, float, float, int);
void   sub_152A10(float *m, float *axis, float angle);
void   emitterFreeParticles(Emitter *);
void   sub_10C220(Emitter *, ParticleDef *);

Emitter *emitterAlloc(void)
{
    Emitter *e = g_emitterFree;

    if (e) {
        g_emitterFree = e->next;
        if (g_emitterFree)
            g_emitterFree->prev = 0;
        memset(e, 0, sizeof(*e));
        e->prev = g_emitterHead;
        if (e->prev)
            e->prev->next = e;
        g_emitterHead = e;
        if (!g_emitterTail)
            g_emitterTail = e;
        g_numEmitters++;
        return e;
    }
    return 0;
}

static void emitterFree(Emitter *e)
{
    Emitter *next;
    emitterFreeParticles(e);
    if (e->handle)
        *e->handle = 0;
    if (e->next)
        e->next->prev = e->prev;
    else
        g_emitterHead = e->prev;
    if (e->prev)
        e->prev->next = e->next;
    else
        g_emitterTail = e->next;
    next = g_emitterFree;
    e->prev = 0;
    e->next = next;
    if (next)
        next->prev = e;
    g_emitterFree = e;
    g_numEmitters--;
    if (e == g_lastEmitter)
        g_lastEmitter = 0;
}

void emitterRelease(Emitter *e)
{
    if (e)
        emitterFree(e);
}

void ownerFreeEmitters(Prop *o)
{
    int i;
    Emitter *e, *next;

    for (i = 0; i < o->numEmitters; i++) {
        e = o->emitters[i];
        if (e->flags2 & 2) {
            e->active = 0;
            e->owner = 0;
        } else
            emitterFree(e);
    }
    o->numEmitters = 0;
    if (o->flags & 0x80000) {
        for (e = g_emitterTail; e; e = next) {
            next = e->next;
            if (e->owner == o && !(e->flags & 0x100000)) {
                if (e->flags2 & 2) {
                    e->active = 0;
                    e->owner = 0;
                } else
                    emitterFree(e);
            }
        }
        o->flags &= ~0x80000;
    }
}

#define playerSeesRoom(p, room) ((p) < g_numViews ? g_views[p].roomVisible[room] : 0)

static int emitterUpdateVisible(Emitter *e)
{
    int i, p;

    if ((e->numRooms == 0 && e->owner == 0) || dword_79094C == 101) {
        e->visibleMask = e->playerMask;
        return 1;
    }
    e->visibleMask = 0;
    for (i = 0; i < e->numRooms; i++)
        for (p = 0; p < g_numViews; p++)
            if (((1 << p) & e->playerMask) && (g_views[p].flags & 0x80000000) && (g_views[p].flags & 1)
                && playerSeesRoom(p, e->rooms[i]))
                e->visibleMask |= 1 << p;
    return e->visibleMask != 0;
}

int emitterCheckVisible(Emitter *e)
{
    if (e->flags & 1) {
        if (!emitterUpdateVisible(e)) {
            emitterFree(g_lastEmitter);
            return 1;
        }
    } else {
        e->flags |= 0x40000000;
        e->visibleMask = 0;
    }
    return 0;
}

void lastEmitterSetPlayerMask(int mask)
{
    if (g_lastEmitter) {
        g_lastEmitter->playerMask = mask;
        g_lastEmitter->visibleMask = mask;
        if (!(g_lastEmitter->flags & 0x1000))
            emitterCheckVisible(g_lastEmitter);
    }
}

static void emitterFindRooms(Emitter *e)
{
    int i;
    float r;
    int rooms[12];

    if (e->owner && (!(e->flags & 0x20000) || !(e->flags & 0x10000000))) {
        Prop *o = e->owner;
        e->numRooms = o->numRooms;
        for (i = 0; i < e->numRooms; i++)
            e->rooms[i] = ((Prop *)e->owner)->rooms[i];
    } else {
        if (e->flags & 0x20000)
            r = e->radius;
        else
            r = 4.0f;
        e->worldMin.x = e->boxMin.x + e->pos.x - r;
        e->worldMin.y = e->boxMin.y + e->pos.y - r;
        e->worldMin.z = e->boxMin.z + e->pos.z - r;
        e->worldMax.x = e->boxMax.x + e->pos.x + r;
        e->worldMax.y = e->boxMax.y + e->pos.y + r;
        e->worldMax.z = e->boxMax.z + e->pos.z + r;
        e->numRooms = bgFindRooms(0, &e->worldMin, rooms, 12);
        for (i = 0; i < e->numRooms; i++)
            e->rooms[i] = rooms[i];
    }
}

void emitterSetPos(Emitter *e, Vec3 *pos)
{
    if (e) {
        e->pos.x = pos->x;
        e->pos.y = pos->y;
        e->pos.z = pos->z;
        if (!(e->flags & 0x1000))
            emitterFindRooms(e);
    }
}

int emitterCornersOnScreen(Emitter *e)
{
    int n = 8;
    int i;
    float v[3];

    if (e->flags & 0x10)
        return 1;
    for (i = 0; i < 8; i++) {
        v[0] = (i & 1) ? e->worldMin.x : e->worldMax.x;
        v[1] = (i & 2) ? e->worldMin.y : e->worldMax.y;
        v[2] = (i & 4) ? e->worldMin.z : e->worldMax.z;
        if (worldToScreenI(v, 0, 0, 0, 1))
            n--;
    }
    return n;
}

void emitterMoveToTail(Emitter *e)
{
    if (e != g_emitterTail) {
        Emitter *tail = g_emitterTail;
        if (e->next)
            e->next->prev = e->prev;
        else
            g_emitterHead = e->prev;
        if (e->prev)
            e->prev->next = e->next;
        if (tail)
            tail->prev = e;
        e->next = tail;
        g_emitterTail = e;
        e->prev = 0;
    }
}

void emitterHandleInit(Emitter **handle)
{
    *handle = 0;
}

void emitterHandleRelease(Emitter **handle)
{
    if (*handle)
        (*handle)->handle = 0;
    *handle = 0;
}

void emitterHandleMove(Emitter **dst, Emitter **src)
{
    *dst = *src;
    *src = 0;
    if (*dst)
        (*dst)->handle = dst;
}

int emitterValid(Emitter *e)
{
    return e != 0;
}

void emitterSetFlags(Emitter *e, int set, int clear)
{
    if (e) {
        e->flags = (e->flags & ~clear) | set;
        if (set & 0x10000)
            emitterMoveToTail(e);
    }
}

void emitterSetFlags2(Emitter *e, int set, int clear)
{
    if (e)
        e->flags2 = (e->flags2 & ~clear) | set;
}

void lastEmitterSetFlags2(int set, int clear)
{
    if (g_lastEmitter) {
        g_lastEmitter->flags2 &= ~clear;
        g_lastEmitter->flags2 |= set;
    }
}

void lastEmitterSetOwnerNoFollow(void *owner)
{
    if (g_lastEmitter) {
        g_lastEmitter->owner = owner;
        g_lastEmitter->flags |= 0x100000;
    }
}

void lastEmitterSetOwner(void *owner)
{
    if (g_lastEmitter)
        g_lastEmitter->owner = owner;
}

void emitterSetOwnerNoFollow(Emitter *e, void *owner)
{
    if (e) {
        e->owner = owner;
        e->flags |= 0x100000;
    }
}

void sub_10E660(float a)
{
    if (g_lastEmitter)
        g_lastEmitter->unk64 = a;
}

void emitterSetPlayerMask(Emitter *e, int mask)
{
    if (e) {
        e->playerMask = mask;
        e->visibleMask = mask;
    }
}

void emitterEnable(Emitter *e)
{
    if (e)
        e->active = 1;
}

void emitterDisable(Emitter *e)
{
    if (e)
        e->active = 0;
}

void emitterRestart(Emitter *e)
{
    if (e) {
        e->active = 1;
        e->time = 0.0f;
        if (e->state != 3)
            e->state = 2;
    }
}

void emitterSetRot(Emitter *e, Vec3 *rot)
{
    if (e) {
        e->rot.x = rot->x;
        e->rot.y = rot->y;
        e->rot.z = rot->z;
    }
}

void sub_10E780(Emitter *e, int a)
{
    if (e)
        e->unk13 = a;
}

void sub_10E790(unsigned char a)
{
    if (g_lastEmitter)
        g_lastEmitter->unk13 = a;
}

void emitterSetRooms(Emitter *e, int count, int *rooms)
{
    int i;

    if (e) {
        e->numRooms = MAX(MIN(count, 12), 0);
        for (i = 0; i < e->numRooms; i++)
            e->rooms[i] = rooms[i];
    }
}

void emitterSetRoom(Emitter *e, int room)
{
    if (e) {
        e->numRooms = 0;
        if (room > 0) {
            e->numRooms = 1;
            e->rooms[0] = room;
        }
    }
}

void emitterSetBounds(Emitter *e, int room, Vec3 *box)
{
    if (e) {
        if (!box) {
            if (!room) {
                e->flags &= ~0x100;
                return;
            }
            sub_873F0(room, &e->worldMin, &e->worldMax);
            e->flags |= 0x100;
        } else {
            e->worldMin.x = box[0].x;
            e->worldMin.y = box[0].y;
            e->worldMin.z = box[0].z;
            e->worldMax.x = box[1].x;
            e->worldMax.y = box[1].y;
            e->worldMax.z = box[1].z;
            e->flags |= 0x100;
        }
    }
}

void lastEmitterSetBounds(int room, Vec3 *box)
{
    if (g_lastEmitter) {
        if (!box) {
            if (!room) {
                g_lastEmitter->flags &= ~0x100;
                return;
            }
            sub_873F0(room, &g_lastEmitter->worldMin, &g_lastEmitter->worldMax);
            g_lastEmitter->flags |= 0x100;
        } else {
            g_lastEmitter->worldMin.x = box[0].x;
            g_lastEmitter->worldMin.y = box[0].y;
            g_lastEmitter->worldMin.z = box[0].z;
            g_lastEmitter->worldMax.x = box[1].x;
            g_lastEmitter->worldMax.y = box[1].y;
            g_lastEmitter->worldMax.z = box[1].z;
            g_lastEmitter->flags |= 0x100;
        }
    }
}

void lastEmitterSetRadius(float radius)
{
    if (g_lastEmitter) {
        g_lastEmitter->radius = radius;
        g_lastEmitter->flags |= 0x20000;
    }
}

void sub_10E9A0(Emitter *e, Vec3 *v)
{
    if (e) {
        e->unk98.x = v->x;
        e->unk98.y = v->y;
        e->unk98.z = v->z;
        e->flags |= 0x4000;
    }
}

void sub_10E9D0(Vec3 *v)
{
    if (g_lastEmitter) {
        g_lastEmitter->unk98.x = v->x;
        g_lastEmitter->unk98.y = v->y;
        g_lastEmitter->unk98.z = v->z;
        g_lastEmitter->flags |= 0x4000;
    }
}

void lastEmitterSetLength(float length)
{
    if (g_lastEmitter) {
        g_lastEmitter->length = length;
        g_lastEmitter->flags |= 0x400;
    }
}

void emitterSetLength(Emitter *e, float length)
{
    if (e) {
        e->length = length;
        e->flags |= 0x400;
    }
}

float emitterProgress(Emitter *e)
{
    if (e)
        return e->time / e->length;
    return 1.0f;
}

void sub_10EA90(Emitter *e, float a)
{
    if (e) {
        e->unk5C = a;
        e->flags |= 0x400;
    }
}

void emitterSetGround(Emitter *e, float y)
{
    if (e) {
        e->groundY = y;
        e->flags = (e->flags & ~6) | 4;
    }
}

void sub_10EAE0(float a, float b)
{
    if (g_lastEmitter) {
        g_lastEmitter->unk68 = a;
        g_lastEmitter->unk6C = b;
    }
}

void sub_10EB10(Emitter *e, float a, float b)
{
    if (e) {
        e->unk68 = a;
        e->unk6C = b;
    }
}

void sub_10EB30(float a)
{
    if (g_lastEmitter)
        g_lastEmitter->unk70 = a;
}

void sub_10EB50(Emitter *e, float a)
{
    if (e)
        e->unk70 = a;
}

void sub_10EB70(float a)
{
    if (g_lastEmitter)
        g_lastEmitter->unk74 = a;
}

void sub_10EB90(Emitter *e, float a)
{
    if (e)
        e->unk74 = a;
}

float emitterTime(Emitter *e)
{
    if (e)
        return e->time;
    return 0.0f;
}

int emitterRunning(Emitter *e)
{
    if (e)
        return e->state == 2;
    return 0;
}

void ownerEnableEmitters(Prop *o)
{
    int i;
    for (i = 0; i < o->numEmitters; i++)
        if (o->emitters[i])
            o->emitters[i]->active = 1;
}

void ownerDisableEmitters(Prop *o)
{
    int i;
    for (i = 0; i < o->numEmitters; i++)
        if (o->emitters[i])
            o->emitters[i]->active = 0;
}

void ownerRandomiseEmitters(Prop *o)
{
    int i;
    float t;

    if (o->emitters) {
        Emitter *e = o->emitters[0];
        if (e) {
            t = sub_153BD0() * e->def->duration;
            for (i = 0; i < o->numEmitters; i++)
                if (o->emitters[i])
                    o->emitters[i]->unk64 = t;
        }
    }
}

void sub_10ECB0(Emitter *e, float a)
{
    if (e)
        e->unk64 = a;
}

/* place an emitter on its owner; matrix 0: that of the owner */
void sub_10ECD0(Prop *owner, Emitter *e, Mtx *m, int usePart)
{
    Mtx tmp;
    Vec3 pos, rot;

    if (!m) {
        m = &tmp;
        sub_A14B0(m, owner, 1, 0);
    }
    pos.x = EMITTER_DEF(e)->pos.x;
    pos.y = EMITTER_DEF(e)->pos.y;
    pos.z = EMITTER_DEF(e)->pos.z;
    rot.x = EMITTER_DEF(e)->rot.x;
    rot.y = EMITTER_DEF(e)->rot.y;
    rot.z = EMITTER_DEF(e)->rot.z;
    if (usePart && !(owner->flags & 0x100)) {
        int part = e->part;
        matTransformPoint(&owner->obj->mtx[part * 16], &pos);
        matRotateVec(&owner->obj->mtx[part * 16], &rot);
    }
    matTransformPoint(m, &pos);
    matRotateVec(m, &rot);
    e->pos.x = pos.x;
    e->pos.y = pos.y;
    e->pos.z = pos.z;
    if (!(e->flags & 0x1000))
        emitterFindRooms(e);
    e->rot.x = rot.x;
    e->rot.y = rot.y;
    e->rot.z = rot.z;
    if (owner->unk031 == 1)
        e->flags |= 0x10;
    else
        e->flags &= ~0x10;
}

static __forceinline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

#define ROOT(a) ((float)sqrt(a))
#define DOT(a, b) (((a).x * (b).x) + ((a).y * (b).y) + ((a).z * (b).z))

/* out = s * v */
#define SCALE_TO(out, s, v) { (out).x = ((s) * (v).x); (out).y = ((s) * (v).y); (out).z = ((s) * (v).z); }

/* one part of the speed of a flying emitter, with its random share */
static __inline float flightSpeed(Emitter *e, float *speed)
{
    return (sub_153BD0() - 0.5f) * e->unkA4[1] + *speed;
}

/* everything about the particles of an emitter that only some emitters need
   FORM UNCERTAIN, accepted by the maintainer for this function alone (docs/STANDARDS.md); first refused. SCALE_TO stands at the two directions that are scaled to length 1 (rot, turn), the way from the emitter and the speed of the owner are scaled by hand:
   SCALE_TO at all four places, or at rot, turn and the way, does not match. That the original was uneven here is a guess; 0x10D070 (emitter_update.c), where ROOT and SCALE_TO come from, scales three directions in three
   notations in our text. flightSpeed (name, pointer, shape) and the brackets round the four casts and the two lower limits are guesses too. The forms were chosen one after the other among ordinary ones; the bytes show the
   whole, not each part, and it is not ruled out that the number of brackets alone decides.
   Shown: the cast of the four fmod stands apart from the difference and sum behind it (0x10EFE8, 0x10F00A, 0x10F049, 0x10F06E); the speed of each axis is a value of its own behind the sum (0x10EEE5, 0x10EEF7).
   The way from the emitter is set and then moved, so that its parts are rounded to floats before they are squared, as in the original.
   The walls of the box are a loop over the three axes (shared slots, unrolled). */
static void sub_10EE10(Emitter *e, float dt)
{
    int n = e->unk48;
    int i, k;
    Vec3 d;

    if (e->flags & 0x20) {      /* the emitter itself flies */
        float len2;
        e->unk98.y -= e->unkA4[0] * dt;
        e->pos.x += flightSpeed(e, &e->unk98.x) * dt;
        e->pos.y += flightSpeed(e, &e->unk98.y) * dt;
        e->pos.z += flightSpeed(e, &e->unk98.z) * dt;
        e->rot.x = 0.0f - e->unk98.x;
        e->rot.y = 0.0f - e->unk98.y;
        e->rot.z = 0.0f - e->unk98.z;
        len2 = (e->rot.x * e->rot.x) + (e->rot.y * e->rot.y) + (e->rot.z * e->rot.z);
        if (len2 > 0.0000001f) {
            float inv = divSqrt(1.0f, len2);
            SCALE_TO(e->rot, inv, e->rot)
        }
    }
    if (e->flags & 0x14A380) {
        for (i = 0; i < e->unk4C; i++) {
            Particle *p;

            if (EMITTER_PARTICLE(e)->shape == 5 || EMITTER_PARTICLE(e)->shape == 6)
                p = (Particle *)((char *)e->particles + n * sizeof(SpinParticle));
            else
                p = (Particle *)((char *)e->particles + n * sizeof(Particle));
            if (e->flags & 0x80) {      /* keep it in a box that moves with the emitter */
                p->pos.x -= e->pos.x;
                if (p->pos.x > EMITTER_DEF(e)->scale.x)
                    p->pos.x = ((float)fmod(p->pos.x, EMITTER_DEF(e)->scale.x)) - EMITTER_DEF(e)->scale.x;
                if (p->pos.x < (0.0f - EMITTER_DEF(e)->scale.x))
                    p->pos.x = ((float)fmod(p->pos.x, EMITTER_DEF(e)->scale.x)) + EMITTER_DEF(e)->scale.x;
                p->pos.x += e->pos.x;
                p->pos.z -= e->pos.z;
                if (p->pos.z > EMITTER_DEF(e)->scale.z)
                    p->pos.z = ((float)fmod(p->pos.z, EMITTER_DEF(e)->scale.z)) - EMITTER_DEF(e)->scale.z;
                if (p->pos.z < (0.0f - EMITTER_DEF(e)->scale.z))
                    p->pos.z = ((float)fmod(p->pos.z, EMITTER_DEF(e)->scale.z)) + EMITTER_DEF(e)->scale.z;
                p->pos.z += e->pos.z;
            }
            if (e->flags & 0x2000) {    /* away from the emitter at a constant speed */
                float len;
                d.x = p->pos.x;
                d.y = p->pos.y;
                d.z = p->pos.z;
                d.x -= e->pos.x;
                d.y -= e->pos.y;
                d.z -= e->pos.z;
                len = ROOT((d.x * d.x) + (d.y * d.y) + (d.z * d.z));
                if (len >= 0.1f) {
                    float step = ((1.0f / (float)dword_4E8CEC) * (float)dword_4E7944) / len;
                    d.x = step * d.x;
                    d.y = step * d.y;
                    d.z = step * d.z;
                }
                p->pos.x += d.x;
                p->pos.y += d.y;
                p->pos.z += d.z;
            }
            if (e->flags & 0x100) {     /* bounce inside worldMin and worldMax */
                EmitterDef *def = EMITTER_PARTICLE(e);
                float a = def->unk64 * p->random + def->unk60;
                float b = def->unk6C * p->random + def->unk68;
                float size = absf(((b - a) * ((1.0f / p->life) * p->age) + a) * e->unk68);
                for (k = 0; k < 3; k++) {       /* x, y and z */
                    float r = (1.0f - absf((&dword_7B0CC0->unk334.x)[k] * 0.8f)) * size;
                    if ((&p->pos.x)[k] - r < (&e->worldMin.x)[k]) {
                        (&p->pos.x)[k] = r + (&e->worldMin.x)[k];
                        (&p->vel.x)[k] = absf((&p->vel.x)[k]) * 0.1f;
                    }
                    if ((&p->pos.x)[k] + r > (&e->worldMax.x)[k]) {
                        (&p->pos.x)[k] = (&e->worldMax.x)[k] - r;
                        (&p->vel.x)[k] = absf((&p->vel.x)[k]) * -0.1f;
                    }
                }
            }
            if (e->flags & 0x200) {
                if (p->pos.y < e->pos.y)
                    p->pos.y = e->pos.y;
                n++;
                if (n >= e->unk44)
                    n -= e->unk44;
            }
            if (e->flags & 0x8000) {    /* the air turns it and slows it down */
                SpinParticle *s = (SpinParticle *)p;
                Vec3 cross;
                CROSS(&cross, &s->axis, &s->p.vel)
                s->turn.x += cross.x;
                s->turn.y += cross.y;
                s->turn.z += cross.z;
                if ((cross.x * cross.x) + (cross.y * cross.y) + (cross.z * cross.z) != 0.0f) {
                    float m[16];
                    float len2 = (s->turn.x * s->turn.x) + (s->turn.y * s->turn.y) + (s->turn.z * s->turn.z);
                    float angle = ROOT(len2) * 0.005f;
                    if (len2 > 0.0000001f) {
                        float inv = divSqrt(1.0f, len2);
                        SCALE_TO(s->turn, inv, s->turn)
                    }
                    matFromAxisAngle(m, &s->turn.x, angle);
                    matRotateVec(m, &s->axis);
                    matRotateVec(m, &s->up);
                }
                s->p.vel.x = (DOT(s->axis, s->p.vel) * -0.05f) * s->axis.x + s->p.vel.x;
                s->p.vel.y = (DOT(s->axis, s->p.vel) * -0.05f) * s->axis.y + s->p.vel.y;
                s->p.vel.z = (DOT(s->axis, s->p.vel) * -0.05f) * s->axis.z + s->p.vel.z;
            }
            if ((e->flags & 0x40000) && p->pos.y > EMITTER_DEF(e)->scale.y + e->pos.y - 0.5f) {    /* a ceiling */
                if (p->vel.y > 0.0f) {
                    p->vel.z -= absf(p->vel.y) * 0.5f;
                    p->vel.y = 0.0f;
                }
                p->pos.y = EMITTER_DEF(e)->scale.y + e->pos.y - 0.5f;
            }
            if (e->flags & 0x100000) {  /* moves with the owner */
                int j;
                Prop *owner = e->owner;
                if (owner->kind == 8) {
                    d.x = owner->velocity.x * dword_4E794C;
                    d.y = owner->velocity.y * dword_4E794C;
                    d.z = owner->velocity.z * dword_4E794C;
                } else if (owner->modelNum == 1208) {
                    d.x = F32(owner->data, 0x2C) - F32(owner->data, 0x20);
                    d.y = F32(owner->data, 0x30) - F32(owner->data, 0x24);
                    d.z = F32(owner->data, 0x34) - F32(owner->data, 0x28);
                } else {
                    d.x = owner->pos.x - owner->prevPos.x;
                    d.y = owner->pos.y - owner->prevPos.y;
                    d.z = owner->pos.z - owner->prevPos.z;
                }
                e->numRooms = owner->numRooms;
                for (j = 0; j < ((Prop *)e->owner)->numRooms; j++)
                    e->rooms[j] = ((Prop *)e->owner)->rooms[j];
                p->pos.x += d.x;
                p->pos.y += d.y;
                p->pos.z += d.z;
            }
            n++;
            if (n >= e->unk44)
                n -= e->unk44;
        }
    }
}

int sub_10F810(Emitter *e, Vec3 *pos)
{
    float v[3];
    v[0] = (sub_153BD0() - 0.5f) * 0.3f + pos->x;
    v[1] = e->groundY + 1.0f;
    v[2] = (sub_153BD0() - 0.5f) * 0.3f + pos->z;
    return sub_1879B0(v, 120, e->unk13);
}

/* a direction near `rot`, turned away from it by up to spread, with a random angle around it */
void sub_111310(Vec3 *rot, float spread, Vec3 *out, float t, float least)
{
    float angle = (spread * t) * 3.1415927f + least;

    out->x = rot->x;
    out->y = rot->y;
    out->z = rot->z;
    sub_153DA0(out, sub_153BD0() * 6.2831855f, angle);
}

/* turn by three angles */
void sub_111370(Vec3 *v, float x, float y, float z)
{
    Mtx turn, all;

    sub_153490(&all, z);
    sub_153440(&turn, y);
    sub_153650(&all, &turn);
    sub_1533E0(&turn, x);
    sub_153650(&all, &turn);
    matTransformPoint(&all, v);
}

void sub_111A30(void)
{
    Emitter *pool = g_emitterPool;
    int n = g_maxEmitters;
    int i;

    memset(pool, 0, n * sizeof(Emitter));
    g_numEmitters = 0;
    for (i = 0; i < n; i++) {
        if (i == 0)
            pool[i].prev = 0;
        else
            pool[i].prev = &pool[i - 1];
        if (i == n - 1)
            pool[i].next = 0;
        else
            pool[i].next = &pool[i + 1];
    }
    g_emitterTail = 0;
    g_emitterHead = 0;
    g_lastEmitter = 0;
    dword_7AD288 = 0;
    g_emitterFree = pool;
}

static void lastEmitterSetGround(float y)
{
    if (g_lastEmitter) {
        g_lastEmitter->groundY = y;
        g_lastEmitter->flags |= 4;
        g_lastEmitter->flags &= ~2;
    }
}

void sub_111E40(float dt)
{
    Emitter *e, *next;

    for (e = g_emitterTail; e; e = next) {
        next = e->next;
        e->unk80 = 0;
        if (EMITTER_DEF(e)->unk54 >= 0 && EMITTER_DEF(e)->unk00 != 7)
            e->active = sub_6F3E0(EMITTER_DEF(e)->unk54);
        e->unk10 = e->active;
        if (!(e->flags & 0x1000) && (e->unk10 || e->state)) {
            int visible = emitterUpdateVisible(e);
            e->unk10 = e->unk10 && visible;
        }
        if ((e->flags & 0x1000) && (e->flags & 0x20000)) {
            int corners = emitterCornersOnScreen(e);
            e->unk10 = e->unk10 && corners;
        }
        if (e->owner && !(e->flags & 0x100000) && !(e->flags2 & 1))
            sub_10ECD0(e->owner, e, 0, 1);
        if (e->unk10 || e->state) {
            sub_10D890(e, e->unk70 * dt);
            if (e->flags & 0x1483A0)
                sub_10EE10(e, dt);
            if (e->flags & 0x20000000) {
                Vec3 v;
                sub_118C90(e->rooms[0], &v);
                e->unk98.x = v.x;
                e->unk98.y = v.y;
                e->unk98.z = v.z;
            }
            if (e->state)
                continue;
        }
        if (e->flags & 1)
            emitterFree(e);
    }
}

int sub_111AE0(Emitter **handle, ParticleDef *def, int flags, Vec3 *pos, Vec3 *rot)
{
    float speed;

    g_lastEmitter = emitterAlloc();
    if (!g_lastEmitter)
        return 0;
    if (pos) {
        g_lastEmitter->pos.x = pos->x;
        g_lastEmitter->pos.y = pos->y;
        g_lastEmitter->pos.z = pos->z;
    }
    if (rot) {
        g_lastEmitter->rot.x = rot->x;
        g_lastEmitter->rot.y = rot->y;
        g_lastEmitter->rot.z = rot->z;
    }
    sub_10C220(g_lastEmitter, def);
    g_lastEmitter->playerMask = -1;
    g_lastEmitter->visibleMask = -1;
    g_lastEmitter->flags |= flags;
    if ((g_lastEmitter->flags & 0x20) && rot) {
        speed = (sub_153BD0() * 2.0f - 1.0f) * def->unk78 + def->unk74;
        g_lastEmitter->unk98.x = speed * rot->x;
        g_lastEmitter->unk98.y = speed * rot->y;
        g_lastEmitter->unk98.z = speed * rot->z;
        g_lastEmitter->rot.x = 0.0f - rot->x;
        g_lastEmitter->rot.y = 0.0f - rot->y;
        g_lastEmitter->rot.z = 0.0f - rot->z;
        g_lastEmitter->unkA4[0] = def->unk70;
        g_lastEmitter->pos.x += g_lastEmitter->unk98.x * 0.040000003f;
        g_lastEmitter->pos.y += g_lastEmitter->unk98.y * 0.040000003f;
        g_lastEmitter->pos.z += g_lastEmitter->unk98.z * 0.040000003f;
    }
    g_lastEmitter->unkA4[1] = (sub_153BD0() * 2.0f - 1.0f) * def->unk80 + def->unk7C;
    if (g_lastEmitter->flags & 2) {
        struct Wall *ground = 0;
        Vec3 v;
        float y;
        v.x = pos->x;
        v.y = pos->y;
        v.z = pos->z;
        v.x += rot->x;
        v.y += rot->y;
        v.z += rot->z;
        g_lastEmitter->flags &= ~2;
        y = sub_C3E60(&v, 0.01f, 0.5f, &ground, 0, 0);
        if (ground)
            lastEmitterSetGround(y);
    }
    if (g_lastEmitter->flags & 0x40) {
        g_lastEmitter->active = 0;
        g_lastEmitter->unk10 = 0;
        g_lastEmitter->flags &= ~0x40;
    }
    if ((def->unk54 >= 0 && def->unk00 != 7) || (g_lastEmitter->flags & 0x10))
        g_lastEmitter->flags |= 0x1000;
    if (!(g_lastEmitter->flags & 0x1000) && pos) {
        emitterFindRooms(g_lastEmitter);
        if (emitterCheckVisible(g_lastEmitter))
            return 0;
    }
    if (handle) {
        g_lastEmitter->handle = handle;
        *handle = g_lastEmitter;
    }
    return 1;
}

/* a new emitter on one part of a prop */
int sub_111DF0(Emitter **handle, void *def, Prop *owner, int part)
{
    Emitter *e;
    int result;

    result = sub_111AE0(handle, def, 0, 0, 0);
    e = *handle;
    if (e) {
        if (EMITTER_DEF(e)->unk54 < 0)
            e->flags |= 0x200000;
        e->owner = owner;
        owner->flags |= 0x80000;
        e->part = part;
    }
    return result;
}

/* the colour of the push buffer: bytes reversed, alpha at half scale */
#define SWAP_COLOUR(c, alpha) (((alpha) << 24) | (((c) & 0xFF00) << 8) | (((c) & 0xFF0000) >> 8) | ((c) >> 24))

#define SINE(angle)   dword_7A38A0[(int)((angle) * 325.94931f + 0.5f) & 0x7FF]
#define COSINE(angle) dword_7A38A0[((int)((angle) * 325.94931f + 0.5f) + 512) & 0x7FF]
#define TWO_PI 6.2831855f

/* size of a particle: it changes from one of its two ranges to the other while the particle gets older */
static __inline float particleSize(Emitter *e, EmitterDef *def, Particle *p, float t)
{
    float from = def->unk64 * p->random + def->unk60;
    float to = def->unk6C * p->random + def->unk68;

    return ((to - from) * t + from) * e->unk68;
}

/* shape 3: flat pictures across the direction of the emitter, turned round it */
/* alpha has a variable of its own as in sub_10FD70, and the corner a is grouped (minus across) less along, as in a/math.c: without the first some instructions stand elsewhere, without the second eight sums are turned */
static void sub_10F880(Emitter *e, int texture)
{
    EmitterDef *def = EMITTER_PARTICLE(e);
    int n = e->unk48;
    int i;
    Vec3 right, up;

    if (absf(e->rot.y) > 0.70710677f) {
        CROSS_AXIS(&right, &e->rot, 1.0f, 0.0f, 0.0f)
    } else {
        CROSS_AXIS(&right, &e->rot, 0.0f, 1.0f, 0.0f)
    }
    up.x = right.y * e->rot.z - right.z * e->rot.y;
    up.y = right.z * e->rot.x - right.x * e->rot.z;
    up.z = right.x * e->rot.y - right.y * e->rot.x;
    for (i = 0; i < e->unk4C; i++) {
        Particle *p = &((Particle *)e->particles)[n];

        if (p->life > p->age) {
            float t = (1.0f / p->life) * p->age;
            float size = particleSize(e, def, p, t);
            float height = def->unk70 * size;
            float angle = 0.0f - (p->spinSpeed * p->age + p->spin);
            unsigned int colour = sub_10C550(e, p);
            float alpha = sub_10C390(t, &def->keys[0].time, def->numKeys);
            int argb = SWAP_COLOUR(colour, (unsigned int)(alpha * 127.0f));
            Vec3 a, b, c, d, along, across;
            float m[16];

            across.x = size * right.x;
            across.y = size * right.y;
            across.z = size * right.z;
            along.x = height * up.x;
            along.y = height * up.y;
            along.z = height * up.z;
            c.x = along.x - across.x;
            c.y = along.y - across.y;
            c.z = along.z - across.z;
            d.x = along.x + across.x;
            d.y = along.y + across.y;
            d.z = along.z + across.z;
            a.x = (0.0f - across.x) - along.x;
            a.y = (0.0f - across.y) - along.y;
            a.z = (0.0f - across.z) - along.z;
            b.x = across.x - along.x;
            b.y = across.y - along.y;
            b.z = across.z - along.z;
            sub_152A10(m, &e->rot.x, angle);
            matTransformPoint(m, &c);
            matTransformPoint(m, &d);
            matTransformPoint(m, &a);
            matTransformPoint(m, &b);
            c.x += p->pos.x;
            c.y += p->pos.y;
            c.z += p->pos.z;
            d.x += p->pos.x;
            d.y += p->pos.y;
            d.z += p->pos.z;
            a.x += p->pos.x;
            a.y += p->pos.y;
            a.z += p->pos.z;
            b.x += p->pos.x;
            b.y += p->pos.y;
            b.z += p->pos.z;
            sub_1D0B0(145, 0, 4, texture);
            sub_F9250(&c, argb, 0.0f, 0.0f, &d, argb, 1.0f, 0.0f,
                      &b, argb, 1.0f, 1.0f, &a, argb, 0.0f, 1.0f);
            sub_1D380();
        }
        n++;
        if (n >= e->unk44)
            n -= e->unk44;
    }
}

/* shape 5: pictures that lie in space with an axis of their own and turn round it */
static void sub_10FD70(Emitter *e, int texture)
{
    EmitterDef *def = EMITTER_PARTICLE(e);
    int n = e->unk48;
    int i;
    Vec3 a, b, c, d;

    for (i = 0; i < e->unk4C; i++) {
        SpinParticle *s = &((SpinParticle *)e->particles)[n];
        Particle *p = &s->p;

        if (p->life > p->age) {
            Vec3 side, up, along, across;
            float t, size, width, angle, sine, cosine, alpha;
            unsigned int colour;
            int argb;

            side.x = (s->axis.z * s->up.y) - (s->axis.y * s->up.z);
            side.y = (s->axis.x * s->up.z) - (s->up.x * s->axis.z);
            side.z = (s->up.x * s->axis.y) - (s->axis.x * s->up.y);
            up.x = s->up.x;
            up.y = s->up.y;
            up.z = s->up.z;
            t = (1.0f / p->life) * p->age;
            size = particleSize(e, def, p, t);
            width = def->unk70 * size;
            angle = (p->spinSpeed * p->age + p->spin) * TWO_PI;
            sine = SINE(angle);
            cosine = COSINE(angle);
            colour = sub_10C550(e, p);
            alpha = sub_10C390(t, &def->keys[0].time, def->numKeys);
            argb = (unsigned int)(alpha * 127.0f);
            argb = SWAP_COLOUR(colour, argb);
            along.x = size * up.x;
            along.y = size * up.y;
            along.z = size * up.z;
            across.x = width * side.x;
            across.y = width * side.y;
            across.z = width * side.z;
            a.x = p->pos.x - along.x * cosine + across.x * sine;
            a.y = p->pos.y - along.y * cosine + across.y * sine;
            a.z = p->pos.z - along.z * cosine + across.z * sine;
            b.x = p->pos.x + along.x * sine + across.x * cosine;
            b.y = p->pos.y + along.y * sine + across.y * cosine;
            b.z = p->pos.z + along.z * sine + across.z * cosine;
            c.x = p->pos.x - along.x * sine - across.x * cosine;
            c.y = p->pos.y - along.y * sine - across.y * cosine;
            c.z = p->pos.z - along.z * sine - across.z * cosine;
            d.x = p->pos.x + along.x * cosine - across.x * sine;
            d.y = p->pos.y + along.y * cosine - across.y * sine;
            d.z = p->pos.z + along.z * cosine - across.z * sine;
            sub_1F0F0(texture, &a, &b, &c, &d, argb, argb, argb, argb, 0.0f, 0.0f, 1.0f, 1.0f);
        }
        n++;
        if (n >= e->unk44)
            n -= e->unk44;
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

/* shape 6: triangles that lie in space; with flag 0x80 their colour depends on the light from the emitter to the eye */
static void sub_1101A0(Emitter *e, int texture)
{
    EmitterDef *def = EMITTER_PARTICLE(e);
    int n = e->unk48;
    int i;

    for (i = 0; i < e->unk4C; i++) {
        SpinParticle *s = &((SpinParticle *)e->particles)[n];
        Particle *p = &s->p;

        if (p->life > p->age) {
            Vec3 side, up, along, across;
            float t, size, width, angle, sine, cosine, alpha;
            unsigned int colour, red, green, blue;
            Vec3 a, b, c;

            side.x = (s->axis.z * s->up.y) - (s->axis.y * s->up.z);
            side.y = (s->axis.x * s->up.z) - (s->up.x * s->axis.z);
            side.z = (s->up.x * s->axis.y) - (s->axis.x * s->up.y);
            up.x = s->up.x;
            up.y = s->up.y;
            up.z = s->up.z;
            t = (1.0f / p->life) * p->age;
            size = particleSize(e, def, p, t);
            width = def->unk70 * size;
            angle = (p->spinSpeed * p->age + p->spin) * TWO_PI;
            sine = SINE(angle);
            cosine = COSINE(angle);
            colour = sub_10C550(e, p);
            red = colour >> 24;
            green = (colour >> 16) & 0xFF;
            blue = (colour >> 8) & 0xFF;
            alpha = sub_10C390(t, &def->keys[0].time, def->numKeys);
            if (def->unk00 & 0x80) {
                Vec3 sight, light;
                float facing, away, level;

                light.x = e->pos.x - p->pos.x;
                light.y = e->pos.y - p->pos.y;
                light.z = e->pos.z - p->pos.z;
                sight.x = p->pos.x - dword_7B0CC0->unk27C.x;
                sight.y = p->pos.y - dword_7B0CC0->unk27C.y;
                sight.z = p->pos.z - dword_7B0CC0->unk27C.z;
                normalise(&sight);
                normalise(&light);
                facing = absf(s->axis.x * light.x + s->axis.y * light.y + s->axis.z * light.z);
                away = 0.0f - (sight.x * light.x + sight.y * light.y + sight.z * light.z);
                away = MAX(away, 0.0f);
                level = away * facing;
                red = (unsigned int)(red * level);
                green = (unsigned int)(green * level);
                blue = (unsigned int)(blue * level);
            }
            colour = ((((((unsigned int)(alpha * 127.0f) << 8) | (blue & 0xFF)) << 8) | (green & 0xFF)) << 8) | (red & 0xFF);
            along.x = size * up.x;
            along.y = size * up.y;
            along.z = size * up.z;
            across.x = width * side.x;
            across.y = width * side.y;
            across.z = width * side.z;
            a.x = p->pos.x + across.x * sine;
            a.y = p->pos.y + across.y * sine;
            a.z = p->pos.z + across.z * sine;
            b.x = p->pos.x - along.x * sine - across.x * cosine;
            b.y = p->pos.y - along.y * sine - across.y * cosine;
            b.z = p->pos.z - along.z * sine - across.z * cosine;
            c.x = p->pos.x + along.x * cosine - across.x * sine;
            c.y = p->pos.y + along.y * cosine - across.y * sine;
            c.z = p->pos.z + along.z * cosine - across.z * sine;
            sub_1CD90(3, 146, 0, 3, texture);
            PUT_CORNER(a, colour, 0.5f, 1.0f)
            PUT_CORNER(b, colour, 0.0f, 0.0f)
            PUT_CORNER(c, colour, 1.0f, 0.0f)
            sub_1D380();
        }
        n++;
        if (n >= e->unk44)
            n -= e->unk44;
    }
}

/* shapes 0 and 4: sprites that face the eye */
static void sub_1108D0(Emitter *e, int texture)
{
    EmitterDef *def = EMITTER_PARTICLE(e);
    int i, n;

    if (sub_1D3E0(-1, texture, def->unk70, def->unk74, 0.0f, 0.0f, def->unk18, 1)) {
        n = e->unk48;
        for (i = 0; i < e->unk4C; i++) {
            Particle *p = &((Particle *)e->particles)[n];

            if (p->life >= p->age) {
                float t = (1.0f / p->life) * p->age;
                unsigned int colour = sub_10C550(e, p);
                float alpha = sub_10C390(t, &def->keys[0].time, def->numKeys);
                float size = particleSize(e, def, p, t);
                int argb = (unsigned int)(alpha * 127.0f);
                float angle;
                Vec4 v;                         /* four numbers: the original keeps 16 bytes for it */
                Vec3 d;

                argb = SWAP_COLOUR(colour, argb);
                if (def->unk00 & 2) {           /* turned the way they move */
                    float y = p->vel.y + 6.0f;

                    v.x = p->vel.x;
                    v.y = MAX(1.0f, y);
                    v.z = p->vel.z;
                    matRotateVec(dword_7B0CC0->mtx208, (Vec3 *)&v);
                    angle = (float)atan2(v.x, v.y) + p->spin * TWO_PI - 0.7853982f;
                } else if (def->unk00 & 4) {    /* turned away from the emitter */
                    d.x = p->pos.x;
                    d.y = p->pos.y;
                    d.z = p->pos.z;
                    d.x -= e->pos.x;
                    d.y -= e->pos.y;
                    d.z -= e->pos.z;
                    angle = (float)atan2(d.z * dword_7B0CC0->unk364.z + d.y * dword_7B0CC0->unk364.y + d.x * dword_7B0CC0->unk364.x,
                                         d.z * dword_7B0CC0->unk370.z + d.y * dword_7B0CC0->unk370.y + d.x * dword_7B0CC0->unk370.x)
                        + p->spin * TWO_PI + 3.1415927f;
                } else
                    angle = p->spinSpeed * p->age + p->spin - 1.5707964f;
                angle = (float)fmod(angle, TWO_PI);
                if (angle < -3.1415927f)
                    angle += TWO_PI;
                else if (angle >= 3.1415927f)
                    angle -= TWO_PI;
                sub_1D5F0(p->pos.x, p->pos.y, p->pos.z, argb, size, angle, def->unk1C * p->age);
            }
            n++;
            if (n >= e->unk44)
                n -= e->unk44;
        }
        sub_1D380();
    }
}

/* particles drawn as lines, two entries for each */
static void sub_110BD0(Emitter *e, int texture)
{
    EmitterDef *def = EMITTER_PARTICLE(e);
    int i, n;

    if (sub_1DB90(-1, texture, ((float)dword_4E8CF4 / (float)dword_4C045C) / ((float)dword_4E8CF0 / (float)dword_4C0458) * def->unk70, 0.0f)) {
        n = e->unk48;
        for (i = 0; i < e->unk4C >> 1; i++) {
            Particle *p = &((Particle *)e->particles)[n];
            Particle *q = &((Particle *)e->particles)[n + 1];
            if (p->life >= p->age) {
                float t = (1.0f / p->life) * p->age;
                unsigned int colour = sub_10C550(e, p);
                int argb = (unsigned int)(sub_10C390(t, &def->keys[0].time, def->numKeys) * 127.0f);
                argb = SWAP_COLOUR(colour, argb);
                sub_1DD30(p->pos.x, p->pos.y, p->pos.z, q->pos.x, q->pos.y, q->pos.z, argb);
            }
            n += 2;
            if (n >= e->unk44)
                n -= e->unk44;
        }
        sub_1D380();
    }
}

#define ASPECT (((float)dword_4E8CF4 / (float)dword_4C045C) / ((float)dword_4E8CF0 / (float)dword_4C0458))

/* glow of an emitter: a sprite on the screen, and a flash over the whole screen while it is new */
static void sub_110D30(Emitter *e, FieldDef *def)
{
    Vec3 pos;
    Vec4 v;
    float t, limit, scale;
    int visible;

    if (e->age >= e->unk64) {
        t = e->age - e->unk64;
        if (def->unk0C > t || def->unk2C > t || (e->flags & 0x400000)) {
            pos.x = e->pos.x + def->pos.x;
            pos.y = e->pos.y + def->pos.y;
            pos.z = e->pos.z + def->pos.z;
            matTransformPoint4(PTR(dword_7B0CC0, 0x20C), &pos, &v);
            limit = v.w * 2.0f;
            if (v.x >= 0.0f - limit && v.x <= limit && v.y >= 0.0f - limit && v.y <= limit
                && v.z >= 0.0f - v.w && v.z <= v.w && v.w > 0.0f) {
                float inv;
                scale = 1.0f;
                if (v.w < 1.0f)
                    scale = v.w;
                inv = 1.0f / v.w;
                v.x = inv * v.x;
                v.y = inv * v.y;
                v.z = inv * v.z;
                pos.x = dword_7E71C8->halfWidth * v.x + dword_7E71C8->cx;
                pos.y = ((float)-dword_7E71C8->halfHeight * v.y) + dword_7E71C8->cy;
                pos.z = v.z;
                if (sub_17A80(dword_7B0CC0->num, def, 0)) {
                    sub_17B50(pos.x, pos.y, pos.z, 100);
                    sub_17B50(pos.x - 80.0f, pos.y - 80.0f, pos.z, 25);
                    sub_17B50(pos.x - 80.0f, pos.y + 80.0f, pos.z, 25);
                    sub_17B50(pos.x + 80.0f, pos.y + 80.0f, pos.z, 25);
                    sub_17B50(pos.x + 80.0f, pos.y - 80.0f, pos.z, 25);
                    sub_17B10();
                    visible = sub_18000(dword_7B0CC0->num, def, 0);
                    e->visible[dword_7B0CC0->num] = visible;
                    if (visible > 0) {
                        if (def->unk2C > e->age || (e->flags & 0x400000)) {
                            float f, fade, near2;
                            unsigned int alpha, alpha2;
                            if (e->flags & 0x400000)
                                f = 0.0f;
                            else
                                f = e->age / def->unk2C;
                            fade = 1.0f - (float)sqrt(f);
                            alpha = def->unk30 & 0xFF;
                            alpha2 = def->unk34 & 0xFF;
                            f = MAX(0.0f, v.z - 0.9f);
                            near2 = 1.0f - f * 10.0f;
                            f = alpha2 * near2 * fade;
                            overlayCurrent()->red += RED(def->unk30);
                            overlayCurrent()->green += GREEN(def->unk30);
                            overlayCurrent()->blue += BLUE(def->unk30);
                            overlayCurrent()->colourAlpha += alpha * near2 * fade;
                            overlayCurrent()->addRed += RED(def->unk34) * f;
                            overlayCurrent()->addGreen += GREEN(def->unk34) * f;
                            overlayCurrent()->addBlue += BLUE(def->unk34) * f;
                        }
                        if (def->unk0C > e->age || (e->flags & 0x400000)) {
                            float t2, w, h, x0, y0, x1, y1;
                            int colour, tex, u, tv;
                            if (e->flags & 0x400000)
                                t2 = 0.0f;
                            else
                                t2 = e->age / def->unk0C;
                            w = (def->unk20 - def->unk1C) * t2 + def->unk1C;
                            h = ASPECT * ((def->unk28 - def->unk24) * t2 + def->unk24) * w;
                            colour = sub_154D50(def->unk14, def->unk18, 1.0f - t2);
                            colour = colourScaleAlpha(colour, (visible * 0.007874016f) * scale);
                            tex = texGetId((int)def->unk10);
                            u = g_texTable->info[tex].width;
                            tv = g_texTable->info[tex].height;
                            x0 = pos.x - w;
                            y0 = pos.y - h;
                            x1 = pos.x + w;
                            y1 = pos.y + h;
                            sub_19D70(2);
                            sub_1ED50(tex);
                            sub_1B7B0(x0, y0, x1, y1, 0, 0, u * 16, tv * 16, colour);
                        }
                    }
                }
            }
        }
    }
}

/* draw one emitter in the current view */
void sub_111FC0(Emitter *e)
{
    Prop *owner = e->owner;

    if (owner && !(owner->flags & 1) && !(e->flags & 0x10000000))
        return;
    if ((e->flags2 & 8) && dword_7B0CC0 && dword_7B0CC0 == sub_C9F50())
        return;
    if (e->unk4C > 0) {
        EmitterDef *def = EMITTER_PARTICLE(e);
        int texture;
        if (def->unk14)
            sub_19D70(2);
        else
            sub_19D70(1);
        if (def->unk00 & 1)
            texture = texGetId(def->unk10);
        else if (e->owner)
            texture = ((Prop *)e->owner)->obj->model->partTex[materialGetTexAt(def->unk10, ((Prop *)e->owner)->obj->model->materials, ((Prop *)e->owner)->obj->model->partTex)].a;
        else
            texture = def->unk10;
        switch (def->shape) {
        case 3: sub_10F880(e, texture); break;
        case 5: sub_10FD70(e, texture); break;
        case 6: sub_1101A0(e, texture); break;
        case 0:
        case 4: sub_1108D0(e, texture); break;
        case 2: sub_110BD0(e, texture); break;
        }
    }
    if (EMITTER_DEF(e)->unk50)
        sub_110D30(e, (FieldDef *)EMITTER_DEF(e)->unk50);
    e->unk80 |= 1 << dword_7B0CC0->num;
}

void sub_112120(void)
{
    Emitter *e = g_emitterTail;
    int fixed = 0;

    sub_1C6F0((Mtx *)dword_7B0CC0->mtx208);
    for (; e; e = e->next) {
        sub_19650(11);
        if (e->visibleMask & (1 << dword_7B0CC0->num)) {
            if (e->flags & 0x10) {
                if (fixed != 1) {
                    sub_1C6F0(&unk_7A5900);
                    fixed = 1;
                }
            } else if (fixed) {
                sub_1C6F0((Mtx *)dword_7B0CC0->mtx208);
                fixed = 0;
            }
            sub_111FC0(e);
        }
    }
}

void emitterPoolInit(void)
{
    g_maxEmitters = 250;
    g_emitterPool = memAlloc(250 * sizeof(Emitter), 1);
    sub_111A30();
}
