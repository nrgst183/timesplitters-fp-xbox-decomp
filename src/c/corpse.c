#include <string.h>
#include <math.h>
#include "actors.h"
#include "game.h"
#include "random.h"
#include "sound.h"
#include "rooms.h"
#include "level.h"
#include "cpu.h"
#include "level.h"
#include "physics.h"
#include "net.h"
#include "maths.h"
#include "model.h"
#include "chrcalls.h"
#include "hits.h"

/* What stays of a character or a unit after its death: props of kind 0x1000, at most 8, that fall, burn and fade out;
   and copies (kind 0x100000) that follow another prop. The names are guesses. */

/* prop->data of kind 0x1000, 96 bytes */
typedef struct Corpse {
    int   unk00;                /* 0x00 1: not for sub_345CC0 */
    int   kind;                 /* 0x04 kind of the prop it was */
    int   unk08;                /* 0x08 Chr.unk04A, for sub_D6ED0 */
    int   unk0C;
    float age;                  /* 0x10 seconds */
    float burnTime;             /* 0x14 */
    float delay;                /* 0x18 before it fades */
    float fadeTime;             /* 0x1C */
    int   unk20[2];
    int   unk28;                /* 0x28 it touches more than one room */
    int   burning;              /* 0x2C */
    int   unk30;                /* 0x30 */
    int   unk34;                /* 0x34 */
    int   unk38;
    Ragdoll *ragdoll;           /* 0x3C */
    float unk40;                /* 0x40 */
    int   unk44;
    float restTime;             /* 0x48 since something held it */
    int   unk4C[5];
} Corpse;
ASSERT_SIZE(Corpse, 96);

static int    dword_732D18;       /* the next one */
extern Corpse unk_732A18[8];

int  sub_121380(ChrFx *fx, Prop *p);
void sub_351570(Ragdoll *r, int owner);
void sub_9FAA0(Prop *dst, Prop *src);

int  sub_9E790(Prop *p);
int  sub_345CC0(Prop *p);
void sub_9F900(Prop *dst, Prop *src);

void sub_B2CC0(void)
{
    int i;
    for (i = 0; i < 8; i++)
        dword_7B2E20[i] = 0;
    dword_732D18 = 0;
    dword_732A10 = 8;
    if (sub_1CDAE0() > 1)
        dword_732A10 /= sub_1CDAE0();
}

/* a copy takes over the matrices of the prop it follows */
void sub_B2DD0(Prop *p)
{
    Prop *q = p->unk208;
    int i;
    if (q->kind == 8 && sub_121380(&q->chr->fx, p))
        return;
    if (!(p->flags & 0x100) && !(q->flags & 0x100))
        for (i = 0; i < p->obj->model->numMatrices; i++)
            sub_1531D0(p->obj->mtx + i * 16, q->obj->mtx + i * 16);
}

/* gives a corpse a ragdoll, or makes one */
void sub_B2E50(Prop *p, Ragdoll *r, int keep)
{
    Corpse *c = p->data;
    int owner = (c - unk_732A18) + 232;
    if (r) {
        if (keep) {
            c->ragdoll = r;
            r->propId = p->id;
        }
        sub_3515A0(r->unk00);
        sub_351570(r, owner);
        sub_3513C0(p, r);
        sub_5F460(p, r->unk00, 0.1f, 1.0f);
    } else if (keep) {
        c->ragdoll = sub_352200(p, owner, 1);
        sub_5F460(p, c->ragdoll->unk00, 0.1f, 1.0f);
    }
    c->restTime = 0.0f;
}

/* one step of the ragdoll; it is freed once nothing has held it for three seconds and sub_351740 agrees */
static void sub_B2F00(Prop *p)
{
    Corpse *c = p->data;
    int held = sub_16B8C0('tk_j');
    float dt = 1.0f / dword_4E8CEC;
    dt *= dword_4E794C;
    sub_351F30(p, c->ragdoll);
    sub_351AF0(p, c->ragdoll, dt);
    if (held != -1)
        c->restTime = 0.0f;
    else {
        if (c->restTime > 3.0f && sub_351740(c->ragdoll))
            sub_351F60(&c->ragdoll);
        c->restTime += dt;
    }
}


static __forceinline float sinTurn(float x)
{
    x *= 325.94931f;
    return dword_7A38A0[(int)(x + 0.5f) & 0x7FF];
}

static __forceinline float cosTurn(float x)
{
    x *= 325.94931f;
    return dword_7A38A0[((int)(x + 0.5f) + 512) & 0x7FF];
}

static __forceinline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

static __forceinline float wrapDegrees(float a)
{
    while (a <= -180.0f)
        a += 360.0f;
    while (a > 180.0f)
        a -= 360.0f;
    return a;
}

static __forceinline void vecNormalize(Vec3 *v)
{
    float len = (v->x * v->x) + (v->y * v->y) + (v->z * v->z);
    if (!(absf(len) < 1.1920929e-7f))
        len = divSqrt(1.0f, len);
    v->x = len * v->x;
    v->y = len * v->y;
    v->z = len * v->z;
}

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
static __forceinline float vecDot(Vec3 *a, Vec3 *b)
{
    return (a->x * b->x) + (a->y * b->y) + (a->z * b->z);
}
static __forceinline void vecSub(Vec3 *out, Vec3 *a, Vec3 *b)
{
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
}
static __forceinline void vecCross(Vec3 *out, Vec3 *a, Vec3 *b)
{
    out->x = a->y * b->z - a->z * b->y;
    out->y = a->z * b->x - a->x * b->z;
    out->z = a->x * b->y - a->y * b->x;
}

/* NONMATCHING: two registers are exchanged in the cross product; everything else is the same; differential test INCOMPLETE (11 runs the same, 32% executed) */
/* lays a corpse along the ground below it, at most 1.5 degrees at a time if it is to happen gradually */
void sub_B2FD0(Prop *p, int gradual)
{
    Wall *ground;
    float oldX, oldZ, angle, c;

    if (p->unk032 == 1) {
        p->unk0C0 = 0.0f;
        p->unk0C8 = 0.0f;
        p->unk032 = 2;
    }
    oldX = p->unk0C0;
    oldZ = p->unk0C8;
    sub_C3E60(&p->pos, 0.1f, F32(dword_7B0C7C, 0xA0), &ground, 0, 0);
    if (ground) {
        Vec3 a, b, n;
        vecSub(&b, &ground->points[1].pos, &ground->points[0].pos);
        vecSub(&a, &ground->points[2].pos, &ground->points[1].pos);
        n.x = b.y * a.z - b.z * a.y;
        n.y = b.z * a.x - b.x * a.z;
        n.z = b.x * a.y - b.y * a.x;
        vecNormalize(&n);
        c = (n.x * 0.0f) + (n.y * 1.0f) + (n.z * 0.0f);
        c = MAX(-1.0f, MIN(1.0f, c));
        angle = (float)acos(c);
        angle *= 57.295776f;
        if (c < 1.0f && angle > 5.0f) {
            float turn = wrapDegrees((float)atan2(n.x, n.z) * 57.295776f - p->heading) * 0.017453292f;
            Vec3 v;
            v.z = 0.0f - sinTurn(turn) * angle;
            v.x = cosTurn(turn) * angle;
            p->unk0C0 = v.x;
            p->unk0C8 = v.z;
        } else {
            p->unk0C0 = 0.0f;
            p->unk0C8 = 0.0f;
        }
    } else {
        p->unk0C0 = 0.0f;
        p->unk0C8 = 0.0f;
    }
    if (gradual) {
        if (absf(p->unk0C0 - oldX) > 1.5f)
            p->unk0C0 = p->unk0C0 > oldX ? oldX + 1.5f : oldX - 1.5f;
        if (absf(p->unk0C8 - oldZ) > 1.5f)
            p->unk0C8 = p->unk0C8 > oldZ ? oldZ + 1.5f : oldZ - 1.5f;
    }
}

/* a rate per second as an amount for this frame */
__inline float perFrame(float rate)
{
    float v = rate / dword_4E8CEC;
    v *= dword_4E794C;
    return v;
}

/* callback 3 of a corpse */
void sub_B3340(Prop *p)
{
    Corpse *c = p->data;
    int mode = 4;
    float dt = 1.0f / dword_4E8CEC;
    c->age += dt * dword_4E794C;
    if (c->age >= c->delay) {
        float t = (c->age - c->delay) / c->fadeTime;
        if (t <= 1.0f) {
            unsigned char alpha = (unsigned char)(127.0f - t * 127.0f);
            if (alpha < 44 && c->unk28)
                mode = 2;
            objSetTint(p->obj, 15, -1, mode, alpha);
        }
    } else if (c->age < 1.5f && randomFloat() < perFrame(60.0f) * 0.025f && c->kind == 8 && !(c->unk00 & 1)
               && sub_D6ED0(c->unk08))
        sub_345CC0(p);
    if (c->burning) {
        float t = c->age / c->burnTime;
        float glow = t;
        sub_468A0(&p->sound228, &p->pos, 3067, 1.0f - t, 25.0f, 1.0f, 0);
        if (glow > 1.0f)
            glow = 1.0f;
        else {
            syncRand();
            syncRand();
            syncRand();
            syncRand();
            syncRand();
        }
        objSetFade(p->obj, glow * 0.7f, 10, 10, 10);
    }
    if (sub_3520B0(&c->ragdoll))
        sub_B2F00(p);
    if (c->age >= c->delay + c->fadeTime)
        propFree(p);
    else {
        if (!(p->flags & 0x100))
            p->flags |= 1;
        else
            p->flags &= ~1;
        sub_B2FD0(p, 1);
    }
}

/* how long a corpse stays: less with more players, and very short when the character is held or has a ragdoll already (?) */
void sub_B3560(Prop *p, float *delay, float *fade)
{
    *delay = 7.0f;
    *fade = 5.0f;
    if (byte_7DE455 != 10) {
        *delay = 4.0f;
        *fade = 5.0f;
        if (sub_1CDAE0() == 2) {
            *delay = 1.0f;
            *fade = 2.5f;
        } else if (sub_1CDAE0() > 2) {
            *delay = 0.0f;
            *fade = 1.5f;
        }
    }
    if (p && p->kind == 8) {
        Chr *chr = p->chr;
        if (chr && (objFromId((unsigned int *)&S32(chr, 0xC08)) || sub_3520B0(&chr->ragdoll))) {
            *delay = 0.0f;
            *fade = 1.5f;
        }
    }
}

/* the prop with an id; clears an id that is no longer in use */
static __forceinline Prop *propFromId(unsigned int *id)
{
    if (*id) {
        Prop *p = &g_props[*id >> 22];
        if (p->id == *id)
            return p;
        *id = 0;
    }
    return 0;
}

/* makes the corpse of a character or a unit */
Prop *sub_B3630(Prop *p)
{
    Vec3 rot;
    Corpse *c;
    Prop *q, *from;
    int n = dword_732D18;

    rot.x = p->unk0C0;
    rot.y = p->heading;
    rot.z = p->unk0C8;
    if (dword_7B2E20[n]) {
        propFree(dword_7B2E20[n]);
        dword_7B2E20[n] = 0;
    }
    q = sub_A6EC0(0x1000, p->modelNum, &p->pos, &rot, 0, 0);
    dword_7B2E20[n] = q;
    q->data = &unk_732A18[n];
    c = q->data;
    memset(c, 0, sizeof(Corpse));
    dword_732D18 = (dword_732D18 + 1) % dword_732A10;
    sub_9F900(q, p);
    sub_9FAA0(q, p);
    q->kind = 0x1000;
    c->kind = p->kind;
    c->unk40 = 0.0f;
    c->burning = 0;
    c->burnTime = 0.0f;
    sub_B3560(p, &c->delay, &c->fadeTime);
    c->unk00 = 0;
    if (p->kind == 8) {
        Chr *chr = p->chr;
        if (chr) {
            c->unk40 = chr->size;
            FIELD(float, c, 0x0C) = chr->fullSize;
            c->unk08 = chr->unk04A;
            c->unk34 = S32(chr, 0xBE8);
            if (chr->def->flags58 & 8)
                c->unk00 = 1;
            if (chr->fx.flags & 4) {
                c->burnTime = 7.0f;
                c->delay = 4.0f;
                c->burning = 1;
                c->fadeTime = 3.0f;
                if (byte_7DE456 == 12 && ((1 << chr->index) & dword_7A2BC8))
                    c->unk30 = 16;
                else
                    c->unk30 = 1;
                q->sound228 = p->sound228;
                p->sound228 = -1;
                chr->fx.flags &= ~4;
            }
            from = propFromId(&chr->unkC08);
            if (from) {
                int part = chr->unkC0C;
                sub_17BF70((int *)chr);
                sub_176A40(from, q, part);
                q->unk0C0 = p->unk0C0 = p->prevAngles[0];
                q->heading = p->heading = p->unk0C4 = p->prevAngles[1];
                q->unk0C8 = p->unk0C8 = p->prevAngles[2];
            }
            sub_A5CE0(q, 2, sub_5CEF0);
        }
    }
    c->age = 0.0f;
    c->unk28 = sub_9E790(q);
    q->flags &= ~0x61;
    sub_A5CE0(q, 3, sub_B3340);
    if (c->kind == 8 && sub_D6ED0(c->unk08) && !(c->unk00 & 1))
        sub_345CC0(q);
    if (p->kind == 8)
        sub_15C310(p, 1007, (int)q, 0);
    return q;
}

/* callback 4 of a copy: goes where the other prop is */
void sub_B3910(Prop *p)
{
    Prop *q = p->unk208;
    p->roomNum = q->roomNum;
    p->pos.x = q->pos.x;
    p->pos.y = q->pos.y;
    p->pos.z = q->pos.z;
    p->unk032 = q->unk032;
    p->unk0C0 = q->unk0C0;
    p->heading = q->heading;
    p->unk0C8 = q->unk0C8;
    if (p->obj->shownParts != q->obj->shownParts)
        p->obj->shownParts = q->obj->shownParts;
    sub_B2DD0(p);
}

/* makes a copy of a prop that follows it */
Prop *sub_B3970(Prop *p)
{
    Vec3 rot;
    Prop *q;
    rot.x = p->unk0C0;
    rot.y = p->heading;
    rot.z = p->unk0C8;
    q = sub_A6EC0(0x100000, p->modelNum, &p->pos, &rot, 0, 0);
    sub_9F900(q, p);
    q->kind = 0x100000;
    q->flags &= ~0x61;
    q->unk208 = p;
    sub_A5CE0(q, 4, sub_B3910);
    sub_A5CE0(q, 2, 0);
    return q;
}
