/* 0x294730 - 0x29CCA7, boss of level 81. C++ */
#include <math.h>
#include <string.h>
extern "C" {
#include "k.h"
#include "boss81.h"
#include "game.h"
#include "system.h"
#include "effects.h"
#include "maths.h"
#include "sqrt.h"
#include "menu.h"
#include "level.h"
#include "sound.h"
#include "weapons.h"
#include "draw.h"
#include "embers.h"
#include "random.h"
#include "model.h"
#include "rooms.h"
#include "blast.h"
#include "state.h"
#include "vertexPut.h"

void sub_12B960(unsigned int colour);
void sub_2A8E00(Vec3 *offset, float *matrix, int colour, int count);
void sub_2BD620(int texture, int colour, Vec3 *pos, float size, float, void *sphere);
void sub_E8B30(Prop *prop, Vec3 *pos, Vec3 *normal, Vec3 *dir, int type, int);
void matInvTransformPoint(float *m, float *p);
int sub_111AE0(Emitter **handle, ParticleDef *def, int flags, Vec3 *pos, Vec3 *rot);


static __forceinline float sinTurn(float x)
{
    x *= 325.94931f;
    return dword_7A38A0[(int)(x + 0.5f) & 0x7FF];
}

#define SINE(x) dword_7A38A0[(int)((x) * 325.94931f + 0.5f) & 0x7FF]

static __forceinline float absFloat(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

static __forceinline float wrapDegrees(float x)
{
    while (x <= -180.0f)
        x += 360.0f;
    while (x > 180.0f)
        x -= 360.0f;
    return x;
}

void sub_2971D0(void);
void sub_296770(Glow *glow);
void sub_296000(void);
void debugNull(...);
void sub_296BD0(void);
int  sub_297800(Arm *);
void sub_297D60(Arm *arm, Prop *prop, int, int);

void sub_294730(Arm *arm, Vec3 *out)
{
    Vec3 v;
    float a = arm->yaw * 0.017453292f;
    v.x = -0.3f;
    v.y = (float)cos(a);
    v.z = (float)sin(a) * -1.0f;
    matRotateVec((float *)&dword_78B1E8->mtx, &v);
    out->x = dword_78B1E8->unk574.x + v.x;
    out->y = dword_78B1E8->unk574.y + v.y;
    out->z = dword_78B1E8->unk574.z + v.z;
}

/* a point at a distance from the boss, in the direction of an arm */
void sub_2947C0(Arm *arm, float distance, float up, Vec3 *out)
{
    Vec3 v, flat;
    float a = arm->yaw * 0.017453292f, b;
    flat.x = (float)cos(a) * distance;
    flat.z = -((float)sin(a) * distance);
    b = arm->pitch * 0.017453292f;
    v.x = flat.x;
    v.y = -((float)sin(b) * flat.z);
    v.z = (float)cos(b) * flat.z;
    if (dword_78B1E8->prop) {
        out->x = dword_78B1E8->prop->pos.x + v.x;
        out->y = dword_78B1E8->unk5C0 + v.y + up;
        out->z = dword_78B1E8->prop->pos.z + v.z;
    }
}

/* move an arm; 1 when it has arrived */
int sub_294870(Arm *arm, int unused, float speed)
{
    Vec3 v;
    float dx, dy, dz;
    sub_294730(arm, &v);
    dx = v.x - arm->pos.x;
    dy = v.y - arm->pos.y;
    dz = v.z - arm->pos.z;
    if ((dx * dx) + (dy * dy) + (dz * dz) < speed * speed) {
        arm->pos.x = v.x;
        arm->pos.y = v.y;
        arm->pos.z = v.z;
        return 1;
    }
    arm->pos.x += dx * speed;
    arm->pos.y += dy * speed;
    arm->pos.z += dz * speed;
    return 0;
}

/* move a pod out, forward, back and in again; 1 at the end */
int sub_294930(Pod *pod)
{
    Glow *glow = pod->glow;
    Vec3 v, pos;
    float a;
    float step = (1.0f / dword_4E8CEC) * (3.0f / glow->length) * dword_78B1E8->unk6498 * dword_4E7948;
    pod->unk3C += step * 360.0f;
    if (pod->unk3C > 360.0f)
        pod->unk3C -= 360.0f;
    if (pod->unk44 == 0) {
        pod->unk38 += step * 0.5f;
        if (pod->unk38 > 1.0f) {
            pod->unk38 = 1.0f;
            pod->unk44 = 1;
        }
    } else if (pod->unk44 == 1) {
        pod->unk40 -= step * 0.25f;
        if (pod->unk40 < -1.0f)
            pod->unk44 = 2;
    } else if (pod->unk44 == 2) {
        pod->unk40 += step * 0.25f;
        if (pod->unk40 > 0.0f) {
            pod->unk40 = 0.0f;
            pod->unk44 = 3;
        }
    } else {
        pod->unk38 -= step * 0.5f;
        glow->time = (1.0f - pod->unk38) * glow->length;
        if (pod->unk38 < 0.0f) {
            pod->unk38 = 0.0f;
            pod->unk44 = 0;
            return 1;
        }
    }
    a = pod->unk3C * 0.017453292f;
    v.x = cosf(a) * pod->unk38 * 0.5f;
    v.y = sinf(a) * pod->unk38 * 0.5f;
    v.z = pod->unk40;
    pos.x = glow->unk00.x * v.x + glow->unk0C.x * v.y + glow->unk18.x * v.z + glow->pos.x;
    pos.y = glow->unk00.y * v.x + glow->unk0C.y * v.y + glow->unk18.y * v.z + glow->pos.y;
    pos.z = glow->unk00.z * v.x + glow->unk0C.z * v.y + glow->unk18.z * v.z + glow->pos.z;
    sub_12B840(&pod->glow->pos, &pos, 0.5f);
    sub_12B960(0x461905);
    sub_2A8E00(&v, (float *)glow, 0x461905, 1);
    return 0;
}

/* move a pod: 0 waits, 1 comes out in a spiral, 2 and 5 circle, 3 beside the boss, 4 goes to its circle, 6 goes to a glow, 7 repairs it */
void sub_294CF0(Pod *pod, Vec3 *target)
{
    pod->unk18.x = pod->pos.x;
    pod->unk18.y = pod->pos.y;
    pod->unk18.z = pod->pos.z;
    if (pod->state != 1) {
        if (pod->unk30 == 1) {
            pod->unk24 += 2.0f;
            if (pod->unk24 > 360.0f)
                pod->unk24 -= 360.0f;
        } else {
            pod->unk24 -= 2.0f;
            if (pod->unk24 < 0.0f)
                pod->unk24 += 360.0f;
        }
    }
    if (pod->state == 2 || pod->state == 5)
        sub_294730((Arm *)pod, &pod->pos);
    else if (pod->state == 3) {
        pod->unk34 += (1.0f / dword_4E8CEC) * dword_4E7948;
        pod->pos.x = dword_78B1E8->unk09C.x + pod->offset.x;
        pod->pos.y = dword_78B1E8->unk09C.y + pod->offset.y;
        pod->pos.z = dword_78B1E8->unk09C.z + pod->offset.z;
        if (pod->unk34 > 0.75f) {
            pod->unk34 = 0.0f;
            pod->state = 4;
        }
    } else if (pod->state == 4) {
        if (sub_294870((Arm *)pod, (int)target, 0.2f))
            pod->state = 2;
    } else if (pod->state == 6) {
        Vec3 v;
        float d;
        v.x = pod->glow->pos.x - pod->pos.x;
        v.y = pod->glow->pos.y - pod->pos.y;
        v.z = pod->glow->pos.z - pod->pos.z;
        d = (float)sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
        if (d < 0.1f) {
            pod->pos.x = pod->glow->pos.x;
            pod->pos.y = pod->glow->pos.y;
            pod->pos.z = pod->glow->pos.z;
            pod->state = 7;
        } else {
            d = 0.1f / d;
            pod->pos.x += d * v.x;
            pod->pos.y += d * v.y;
            pod->pos.z += d * v.z;
        }
    } else if (pod->state == 7) {
        if (sub_294930(pod)) {
            pod->unk34 = 0.0f;
            pod->state = 8;
            pod->glow->time = pod->glow->length;
            pod->glow->ended = 1;
            pod->glow->unk3C = 0;
        }
        pod->pos.x = pod->glow->pos.x;
        pod->pos.y = pod->glow->pos.y;
        pod->pos.z = pod->glow->pos.z;
    } else if (pod->state == 8)
        pod->state = 4;
    else if (pod->state == 0) {
        pod->unk34 += (1.0f / dword_4E8CEC) * dword_4E7948;
        if (dword_78B1E8->state > 1 && pod->unk34 > 6.0f) {
            pod->state = 1;
            pod->unk34 = 0.0f;
        }
    } else if (pod->state == 1) {
        pod->unk34 += (1.0f / dword_4E8CEC) * dword_4E7948 * 0.75f;
        if (pod->unk30 == 1) {
            pod->unk24 += (1.0f - pod->unk34) * 20.0f + 4.0f;
            if (pod->unk24 > 360.0f)
                pod->unk24 -= 360.0f;
        } else {
            pod->unk24 -= (1.0f - pod->unk34) * 20.0f + 4.0f;
            if (pod->unk24 < 0.0f)
                pod->unk24 += 360.0f;
        }
        sub_2947C0((Arm *)pod, pod->unk34 * pod->unk34 * 2.0f, (float)sqrt(pod->unk34) * 4.0f - 0.5f, &pod->pos);
        if (pod->unk34 > 1.0f) {
            pod->unk34 = 0.0f;
            pod->state = 4;
        }
    }
    if (pod->state == 5) {
        Vec3 v;
        float yaw;
        v.x = pod->glow->pos.x - dword_78B1E8->unk09C.x;
        v.y = pod->glow->pos.y - dword_78B1E8->unk09C.y;
        v.z = pod->glow->pos.z - dword_78B1E8->unk09C.z;
        sub_153CD0(&v, 0, &yaw);
        if (yaw < 0.0f)
            yaw += 360.0f;
        if (absFloat(pod->unk24 - yaw) < 20.0f)
            pod->state = 6;
    }
}

void sub_294B90(void)
{
    int i;
    for (i = 0; i < 3; i++) {
        dword_78B1E8->pods[i].unk38 = 0.0f;
        dword_78B1E8->pods[i].unk34 = 0.0f;
        dword_78B1E8->pods[i].state = 8;
    }
    for (i = 0; i < 3; i++) {
        dword_78B1E8->arm[i].glow.ended = 1;
        dword_78B1E8->arm[i].glow.unk3C = 0;
        dword_78B1E8->arm[i].glow.time = 3.0f;
    }
    for (i = 0; i < 2; i++) {
        dword_78B1E8->glow[i].ended = 1;
        dword_78B1E8->glow[i].unk3C = 0;
        dword_78B1E8->glow[i].time = 5.0f;
    }
}

/* is a point behind the boss */
int sub_295150(Vec3 *p)
{
    Vec3 d;
    float inv;
    d.x = p->x - dword_78B1E8->pos.x;
    d.y = p->y - dword_78B1E8->pos.y;
    d.z = p->z - dword_78B1E8->pos.z;
    inv = 1.0f / (float)sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
    d.x = inv * d.x;
    d.y = inv * d.y;
    d.z = inv * d.z;
    if (d.x * dword_78B1E8->dir.x + d.y * dword_78B1E8->dir.y + d.z * dword_78B1E8->dir.z < -0.75f)
        return 1;
    return 0;
}

static __forceinline void shapeInit(float *shape, float last)
{
    shape[1] = 1.0f;
    shape[2] = 1.0f;
    shape[3] = 0.5f;
    shape[0] = 0.0f;
    shape[4] = 0.0f;
    shape[5] = 0.0f;
    shape[6] = 0.0f;
    shape[7] = last;
}

static __forceinline void glowInit(Glow *glow, float length)
{
    glow->unk00.x = 0.0f;
    glow->unk00.y = 0.0f;
    glow->unk00.z = 0.0f;
    glow->unk0C.x = 0.0f;
    glow->unk0C.y = 0.0f;
    glow->unk0C.z = 0.0f;
    glow->unk18.x = 0.0f;
    glow->unk18.y = 0.0f;
    glow->unk18.z = 0.0f;
    glow->pos.x = 0.0f;
    glow->pos.y = 0.0f;
    glow->pos.z = 0.0f;
    glow->time = length;
    glow->length = length;
    glow->ended = 1;
    glow->unk3C = 0;
    shapeInit(glow->unk40, 0.55f);
}

static __forceinline void gunInit(ArmGun *gun, float rate, float onTime, float offTime, int maxShots, int a, int b, int type)
{
    gun->rate = rate;
    gun->shots = 0;
    gun->type = type;
    gun->unk20 = b;
    gun->unk1C = a;
    gun->maxShots = maxShots;
    gun->onTime = onTime;
    gun->offTime = offTime;
    gun->time = 0.0f;
    gun->phase = 0;
}

void sub_296F30(int i)
{
    dword_78B1E8->arm[i].angle = 0.0f;
    dword_78B1E8->arm[i].yaw = 0.0f;
    gunInit(&dword_78B1E8->arm[i].gun[0], 0.1f, 5.0f, 6.0f, 10000, 2, 2, 4);
    gunInit(&dword_78B1E8->arm[i].gun[1], 0.2f, 0.0f, 0.0f, 0, 0, 0, 24);
    gunInit(&dword_78B1E8->arm[i].gun[2], 0.05f, 0.0f, 0.0f, 0, -1, 0, 12);
    dword_78B1E8->arm[i].unk4C = 0;
    dword_78B1E8->arm[i].unk40 = 0.0f;
    dword_78B1E8->arm[i].unk44 = 0.0f;
    dword_78B1E8->arm[i].unk48 = 0.0f;
    dword_78B1E8->arm[i].current = 0;
    glowInit(&dword_78B1E8->arm[i].glow, 3.0f);
    dword_78B1E8->arm[i].glow.unk40[7] = 0.1f;
    dword_78B1E8->arm[i].pos.x = 0.0f;
    dword_78B1E8->arm[i].pos.y = 0.0f;
    dword_78B1E8->arm[i].pos.z = 0.0f;
}

void sub_2971D0(void)
{
    int i;
    dword_78B1E8->unk09C.x = 0.0f;
    dword_78B1E8->unk09C.y = 0.0f;
    dword_78B1E8->unk09C.z = 0.0f;
    dword_78B1E8->unk0C0.x = 0.0f;
    dword_78B1E8->unk0C0.y = 0.0f;
    dword_78B1E8->unk0C0.z = 0.0f;
    dword_78B1E8->pos.x = 0.0f;
    dword_78B1E8->pos.y = 0.0f;
    dword_78B1E8->pos.z = 0.0f;
    dword_78B1E8->unk0CC.x = 0.0f;
    dword_78B1E8->unk0CC.y = 0.0f;
    dword_78B1E8->unk0CC.z = 0.0f;
    dword_78B1E8->unk0D8.x = 0.0f;
    dword_78B1E8->unk0D8.y = 0.0f;
    dword_78B1E8->unk0D8.z = 0.0f;
    dword_78B1E8->unk574.x = 0.0f;
    dword_78B1E8->unk574.y = 0.0f;
    dword_78B1E8->unk574.z = 0.0f;
    glowInit(&dword_78B1E8->glow[0], 5.0f);
    glowInit(&dword_78B1E8->glow[1], 5.0f);
    shapeInit(dword_78B1E8->unk554, 0.15f);
    for (i = 0; i < 3; i++)
        sub_296F30(i);
    dword_78B1E8->arm[0].maxAngle = 80.0f;
    dword_78B1E8->arm[0].minAngle = 0.0f;
    dword_78B1E8->arm[1].maxAngle = 0.0f;
    dword_78B1E8->arm[1].minAngle = -80.0f;
    dword_78B1E8->arm[2].minAngle = -180.0f;
    dword_78B1E8->arm[2].maxAngle = 180.0f;
    dword_78B1E8->unk0E4 = 0.0f;
    dword_78B1E8->unk0E8 = 0.0f;
    dword_78B1E8->unk0EC = 0.0f;
    dword_78B1E8->unk0F0 = 0.0f;
    dword_78B1E8->unk0F8 = 0.0f;
    dword_78B1E8->unk0FC = 0.0f;
    dword_78B1E8->unk100 = 0.0f;
    dword_78B1E8->unk590 = 0;
    dword_78B1E8->unk5AC = 0;
    dword_78B1E8->unk5B0 = 0.0f;
    dword_78B1E8->unk5B4 = 0;
    dword_78B1E8->unk5B8 = 0.0f;
    dword_78B1E8->unk5A8 = 1.0f;
    if (!dword_78B1E8->mode) {
        if (byte_7DE457 == 0) {
            dword_78B1E8->unk580 = 50.0f;
            dword_78B1E8->unk584 = 35.0f;
        } else {
            dword_78B1E8->unk580 = 60.0f;
            dword_78B1E8->unk584 = 40.0f;
        }
    }
    dword_78B1E8->unk588 = 0;
    dword_78B1E8->unk594 = 1;
    dword_78B1E8->unk59C = 0;
    dword_78B1E8->unk5A4 = 1.0f;
    sub_296000();
    dword_78B1E8->pods[0].unk30 = 1;
    dword_78B1E8->pods[1].unk30 = 1;
    dword_78B1E8->pods[2].unk30 = 1;
    dword_78B1E8->unk6494 = 0.0f;
    if (byte_7DE457 == 0)
        dword_78B1E8->unk6498 = 0.6f;
    else if (byte_7DE457 == 1)
        dword_78B1E8->unk6498 = 0.9f;
    else
        dword_78B1E8->unk6498 = 1.1f;
    memset(&dword_78B1E8->light, 0, sizeof(dword_78B1E8->light));
}

/* divide the circle into ranges for the stages */
void sub_296BD0(void)
{
    int angle = 40;
    int n = 0;
    int i;
    dword_78B1E8->unk084.x = 54.5f;
    dword_78B1E8->unk084.y = -13.04f;
    dword_78B1E8->unk084.z = -0.55f;
    dword_78B1E8->stage = 0;
    dword_78B1E8->unk094 = 0;
    for (i = 0; i < 10; i++) {
        if (angle > 360) {
            angle -= 360;
            dword_78B1E8->range[n].lo = 360;
        } else {
            dword_78B1E8->range[n].lo = angle;
            if (!(i & 1)) {
                dword_78B1E8->wide[n] = 0;
                angle += 30;
            } else {
                dword_78B1E8->wide[n] = 1;
                angle += 42;
            }
        }
        if (angle > 360) {
            dword_78B1E8->range[n].hi = 360;
            angle -= 360;
            n++;
            dword_78B1E8->range[n].lo = 0;
            dword_78B1E8->range[n].hi = angle;
            dword_78B1E8->wide[n] = dword_78B1E8->wide[n - 1];
        } else
            dword_78B1E8->range[n].hi = angle;
        n++;
    }
}

void sub_297690(void)
{
    dword_78B1E8->mode = 0;
    sub_2971D0();
    sub_296BD0();
    dword_78B1E8->unk5A0 = 0.0f;
    sub_2A8380(texGetId(771));
    sub_2A62F0(0.0f, 0.0f, 0.0f, texGetId(771), 1.0f);
}

void sub_2976F0(void)
{
    if (byte_7DE455 == 10 && g_numPlayers > 1)
        sub_2A8300(1);
    else
        sub_2A8300(0);
    sub_2A62C0();
    dword_78B1E8 = (Boss81 *)memAlloc(sizeof(Boss81), 1);
    sub_2BD480(8, 8, 1.0f, dword_78B1E8->sphere);
    sub_297690();
}

#define RANDOM_01 (syncRand() * 2.3283064e-10f)    /* randomFloat() of random.h, but written out: the products are formed in another order */

static __forceinline float length3(float x, float y, float z)
{
    float d = y * y;
    d += z * z;
    d += x * x;
    return (float)sqrt(d);
}

/* how far the arms may turn, as a factor of their limits: a guess */
static __inline float reachScale(void)
{
    Boss81 *boss = dword_78B1E8;
    return boss->unk5A4;
}

/* load an arm, turn it towards its target and work its gun; 1 when the target is in reach */
int sub_297800(Arm *arm)
{
    int result = 0;
    float ticks = (1.0f / dword_4E8CEC) * dword_4E7948 * 50.0f;
    ArmGun *gun = &arm->gun[arm->current];
    if (arm->glow.time > 0.0f)
        arm->glow.unk40[0] += 0.03f;
    if (arm->unk4C == 1) {
        arm->yaw += ticks * 0.01f;
        if (arm->yaw > 1.0f) {
            arm->yaw = 0.0f;
            arm->unk4C = 2;
        }
    } else if (arm->unk4C == 2) {
        if (arm->unk48 < 5.0f)
            arm->unk48 += 1.0f;
        arm->unk40 += arm->unk48 * ticks;
        if (arm->unk40 > 60.0f)
            arm->unk4C = 3;
    } else if (arm->unk4C == 3) {
        if (arm->unk48 > -10.0f)
            arm->unk48 -= 4.0f;
        arm->unk40 += arm->unk48 * ticks;
        if (arm->unk40 < 50.0f)
            arm->unk4C = 4;
    } else if (arm->unk4C == 4) {
        if (arm->unk48 < 10.0f)
            arm->unk48 += 4.0f;
        arm->unk40 += arm->unk48 * ticks;
        if (arm->unk40 > 65.0f)
            arm->unk4C = 5;
    } else if (arm->unk4C == 5) {
        if (arm->unk48 > -5.0f)
            arm->unk48 -= 4.0f;
        arm->unk40 += arm->unk48 * ticks;
        if (arm->unk40 < 0.0f)
            arm->unk4C = 6;
    } else if (arm->unk4C == 6) {
        arm->yaw += ticks * 0.03f;
        if (arm->yaw > 1.0f) {
            arm->unk40 = 0.0f;
            gun->shots = gun->maxShots;
            arm->unk4C = 0;
            arm->yaw = 0.0f;
        }
    } else if (arm->unk4C != 7) {
        float angle, length, inv;
        if (gun->maxShots > 0 && gun->shots < 1) {
            arm->yaw = 0.0f;
            arm->unk4C = 1;
            arm->unk40 = 0.0f;
        }
        if (reachScale() * 120.0f > absFloat(dword_78B1E8->unk0E4)) {
            arm->pos.x = dword_78B1E8->unk0CC.x - arm->glow.pos.x;
            arm->pos.y = dword_78B1E8->unk0CC.y - arm->glow.pos.y;
            arm->pos.z = dword_78B1E8->unk0CC.z - arm->glow.pos.z;
            length = length3(arm->pos.x, arm->pos.y, arm->pos.z);
            inv = 1.0f / length;
            arm->pos.x = inv * arm->pos.x;
            arm->pos.y = inv * arm->pos.y;
            arm->pos.z = inv * arm->pos.z;
            if (arm->unk4C == 0) {
                sub_153CD0(&arm->pos, 0, &angle);
                if (angle < 0.0f)
                    angle += 360.0f;
                angle = mathAngleDiffDeg(dword_78B1E8->unk0F4, angle);
            } else
                angle = 0.0f;
            dword_78B1E8->unk59C = 1;
            result = 1;
        } else {
            if (gun->unk20 == 1)
                arm->yaw += gun->rate * ticks * reachScale();
            dword_78B1E8->unk59C = 0;
            angle = 0.0f;
        }
        if (angle > arm->angle) {
            arm->angle += 1.0f;
            if (arm->angle > angle)
                arm->angle = angle;
        } else if (arm->angle > angle) {
            arm->angle -= 1.0f;
            if (angle > arm->angle)
                arm->angle = angle;
        }
        if (arm->minAngle * reachScale() > arm->angle)
            arm->angle = arm->minAngle * reachScale();
        else if (arm->angle > arm->maxAngle * reachScale())
            arm->angle = arm->maxAngle * reachScale();
        if (gun->unk20 == 2) {
            if (gun->phase == 0 && dword_78B1E8->unk59C && absFloat(arm->angle - angle) < 10.0f)
                gun->phase = 1;
            if (gun->phase == 1) {
                arm->yaw += dword_78B1E8->unk5A8 * gun->rate * dword_4E7948;
                gun->time += dword_4E7948 * 0.05f;
                if (gun->time > gun->onTime) {
                    gun->phase = 2;
                    gun->time = 0.0f;
                }
            } else {
                arm->yaw -= gun->rate * ticks * 0.25f;
                if (arm->yaw < 0.0f)
                    arm->yaw = 0.0f;
                if (gun->phase == 2) {
                    gun->time += dword_4E7948 * 0.1f;
                    if (gun->time > gun->offTime) {
                        gun->phase = 0;
                        gun->time = 0.0f;
                    }
                }
            }
        } else if (gun->unk20 == 1)
            arm->yaw += gun->rate * dword_4E7948;
    }
    if (!arm->glow.ended) {
        arm->yaw = 0.0f;
        if (!arm->glow.unk3C)
            sub_296770(&arm->glow);
    }
    return result;
}

/* fire the gun of an arm; until then it flashes. The third argument is not used */
void sub_297D60(Arm *arm, Prop *prop, int unused, int middle)
{
    ArmGun *gun = &arm->gun[arm->current];
    if (arm->unk4C)
        return;
    if (arm->yaw > 1.0f) {
        Chr *chr = prop->chr;
        Vec3 dir;
        SoundRequest request;
        Vec3 *pos;
        if (middle) {
            dir.x = RANDOM_01 * 0.1f + (arm->pos.x + arm->unk00.x) * 0.5f - 0.05f;
            dir.y = RANDOM_01 * 0.04f + (arm->pos.y + arm->unk00.y) * 0.5f - 0.01f;
            dir.z = RANDOM_01 * 0.1f + (arm->pos.z + arm->unk00.z) * 0.5f - 0.05f;
        } else {
            dir.x = RANDOM_01 * 0.1f + arm->unk00.x - 0.05f;
            dir.y = RANDOM_01 * 0.04f + arm->unk00.y - 0.01f;
            dir.z = RANDOM_01 * 0.1f + arm->unk00.z - 0.05f;
        }
        if (gun->unk20 == gun->unk1C)
            sub_DFEC0(0, 0, 2.0f, -1, &arm->glow.pos, &dir, -1);
        pos = &arm->glow.pos;
        sub_45390(&request);
        request.volume = 1.5f;
        request.pos.x = pos->x;
        request.pos.y = pos->y;
        request.hasPos = 1;
        request.id = 910;
        request.pos.z = pos->z;
        sub_45820(&request);
        sub_EA9C0(gun->type, pos, &dir, 0.8f, prop, chr, 6, 0, prop->roomNum, 0x10000A, 2, 0.1f);
        arm->yaw = 0.0f;
        gun->shots--;
    } else if (!gun->unk1C && !gun->unk20) {
        Vec3 dir;
        dir.x = RANDOM_01 * 0.1f + arm->unk00.x - 0.05f;
        dir.y = RANDOM_01 * 0.1f + arm->unk00.y - 0.05f;
        dir.z = RANDOM_01 * 0.1f + arm->unk00.z - 0.05f;
        sub_DFEC0(0, 0, 2.0f, -1, &arm->glow.pos, &dir, -1);
    }
}

void sub_298070(Prop *prop)
{
    if (dword_78B1E8->state == 17 || dword_78B1E8->state == 18 || dword_78B1E8->state == 20)
        return;
    sub_297D60(&dword_78B1E8->arm[0], prop, 4, sub_297800(&dword_78B1E8->arm[0]));
    sub_297D60(&dword_78B1E8->arm[1], prop, 8, sub_297800(&dword_78B1E8->arm[1]));
}

void sub_2980E0(void)
{
    Vec3 v;
    float scale = (float)sqrt(131.0);
    sub_153C60(&v, 0.0f, (dword_78B1E8->range[dword_78B1E8->stage].lo + dword_78B1E8->range[dword_78B1E8->stage].hi) * 0.5f);
    dword_78B1E8->unk0D8.x = 54.5f - v.x * scale;
    dword_78B1E8->unk0D8.y = -13.04f - v.y * scale;
    dword_78B1E8->unk0D8.z = -0.55f - v.z * scale;
}

/* closer than about 1.1 */
int sub_298450(Vec3 *a, Vec3 *b)
{
    float dx = b->x - a->x;
    float dy = b->y - a->y;
    float dz = b->z - a->z;
    if ((dx * dx) + (dy * dy) + (dz * dz) < 1.2f)
        return 1;
    return 0;
}

void sub_2984B0(void)
{
    int i;
    for (i = 0; i < 2; i++) {
        if (dword_78B1E8->arm[i].glow.ended == 1) {
            dword_78B1E8->arm[i].glow.time = 0.0f;
            dword_78B1E8->arm[i].glow.ended = 0;
            sub_EFBD0(1, 23, &dword_78B1E8->arm[i].glow.pos, 0, 0, 0, 0.0f, 1);
        }
        if (dword_78B1E8->glow[i].ended == 1) {
            dword_78B1E8->glow[i].time = 0.0f;
            dword_78B1E8->glow[i].ended = 0;
            sub_EFBD0(32, 23, &dword_78B1E8->glow[i].pos, 0, 0, 0, 0.0f, 1);
        }
    }
}

int sub_29CBF0(Prop *prop, int event)
{
    Chr *chr;
    int result = 0;
    switch (event) {
    case 2:
        chr = prop->chr;
        if (chr->state != 20) {
            sub_217B0(5092, &prop->pos);
            sub_5F460(prop, 1785, 0.0f, 1.0f);
            if (chr->state != 20)
                chr->nextState = 20;
            dword_78B1E8->unk5A0 = 0.0f;
        }
        result = -1;
        break;
    case 1:
        result = -1;
        break;
    case 6:
        result = -1;
        break;
    }
    return result;
}

void sub_29CC60(Glow *glow)
{
    sub_2AE400(glow->unk40, &glow->pos, ((1.0f / glow->length) * glow->time) * dword_78B1E8->unk5A0, dword_7B0CC0->mtx208);
}

/* a flat round grid of 32 by 32 points; the corners are drawn in to the edge of the circle */
void sub_295220(void)
{
    int i, j;
    Vec3 (*grid)[32] = dword_78B1E8->grid;
    float (*last)[32] = dword_78B1E8->unk443C;
    int (*colours)[32] = dword_78B1E8->colours;
    float y = -1.0f, z;
    for (i = 0; i < 32; i++) {
        z = -1.0f;
        for (j = 0; j < 32; j++) {
            last[i][j] = 0.0f;
            colours[i][j] = 0;
            grid[i][j].x = -0.3f;
            grid[i][j].y = y;
            grid[i][j].z = z;
            z += 0.064516127f;
        }
        y += 0.064516127f;
    }
    for (i = 0; i < 32; i++) {
        for (j = 0; j < 32; j++) {
            float d = grid[i][j].z * grid[i][j].z + grid[i][j].y * grid[i][j].y;
            if (d > 1.0f) {
                d = 1.0f / (float)sqrt(d);
                grid[i][j].z = d * grid[i][j].z;
                grid[i][j].y = d * grid[i][j].y;
            }
        }
    }
}

/* the shield swings like the surface of water, and is coloured by its height.
   The pair (quarter + last) groups all ten copies of the middle loop alike; the original groups otherwise at copies 0, 5 and 9. It stays for now: every text without it that is known turns copies that are right here (most of them 2 and 6).
   NONMATCHING: in the middle loop some of the 28 additions of last[i][j] stand one instruction earlier, and three of the ten copies the compiler makes of its one line add in another order:
   places 0, 5 and 9 (0x29570E, 0x295844, 0x295940) are (mean + grid) + last in the original, (mean + last) + grid here. All of 40 made-up valid records differ, by 1.2e-7 at most in a height and 4.2e-7 in the value handed to
   the colours; the wave is damped, and nothing is decided by it. Known deviation (docs/KNOWN_DEVIATIONS.md)
   Differential test: INCOMPLETE (seeds 1, 77 and 5303), no run conclusive (instruction limit) */
void sub_295530(void)
{
    float (*last)[32] = dword_78B1E8->unk443C;
    Vec3 (*grid)[32] = dword_78B1E8->grid;
    unsigned int (*colours)[32] = (unsigned int (*)[32])dword_78B1E8->colours;
    int alpha = (int)(dword_78B1E8->charge * 32.0f);
    int i, j;
    for (i = 0; i < 32; i++) {
        for (j = 0; j < 32; j++) {
            float x;
            grid[i][j].x += 0.3f;
            x = last[i][j];
            last[i][j] = grid[i][j].x;
            grid[i][j].x = 0.0f - x;
        }
    }
    for (i = 1; i < 31; i++) {
        for (j = 1; j < 31; j++) {
            grid[i][j].x = ((last[i - 1][j] + last[i + 1][j] + last[i][j - 1] + last[i][j + 1]) * 0.25f + last[i][j]) + grid[i][j].x;
            grid[i][j].x -= (grid[i][j].x - last[i][j]) * 0.025f;
        }
    }
    for (i = 0; i < 32; i++) {
        for (j = 0; j < 32; j++) {
            float t = grid[i][j].x * 14.0f;
            if (t > 1.0f)
                t = 1.0f;
            else if (t < 0.0f)
                t = 0.0f;
            colours[i][j] = ((alpha - (unsigned int)(t * -95.0f)) << 24) | 0xF3205;
            colours[i][j] = sub_154D50(0x7F0F6060, colours[i][j], t);
            grid[i][j].x -= 0.3f;
        }
    }
}

/* draw the shield in 31 strips */
void sub_295A30(Mtx *matrix)
{
    Mtx *m = (Mtx *)sub_151640();
    Vec3 (*grid)[32] = dword_78B1E8->grid;
    int (*colours)[32] = dword_78B1E8->colours;
    int i, j;
    matrix->m[3][0] = dword_78B1E8->unk574.x;
    matrix->m[3][1] = dword_78B1E8->unk574.y;
    matrix->m[3][2] = dword_78B1E8->unk574.z;
    matMul(m, matrix, dword_7B0CC0->mtx208);
    sub_1C6F0(m);
    for (i = 0; i < 31; i++) {
        sub_1CD90(2, 129, 0, 64, -1);
        for (j = 0; j < 32; j++) {
            putPos(grid[i][j].x, grid[i][j].y, grid[i][j].z);
            *(int *)g_vtxOut++ = colours[i][j];
            putPos(grid[i + 1][j].x, grid[i + 1][j].y, grid[i + 1][j].z);
            *(int *)g_vtxOut++ = colours[i + 1][j];
        }
        sub_1D380();
    }
    sub_1C6F0((Mtx *)dword_7B0CC0->mtx208);
}

static __inline float vecDot(Vec3 *a, Vec3 *b)
{
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

static __inline float distanceSq(Vec3 *a, Vec3 *b)
{
    float dx = a->x - b->x, dy = a->y - b->y, dz = a->z - b->z;
    return dx * dx + dy * dy + dz * dz;
}

/* the point moved along the normal of the shield by its distance from the plane (added, so not a projection: that would subtract it);
   1 when the result is less than 1 from the centre */
int sub_2964A0(Vec3 *in, Vec3 *out)
{
    Vec3 v, n;
    float d;
    n.x = dword_78B1E8->mtx.m[0][0];
    n.y = dword_78B1E8->mtx.m[0][1];
    n.z = dword_78B1E8->mtx.m[0][2];
    v.x = in->x - dword_78B1E8->unk1428.x;
    v.y = in->y - dword_78B1E8->unk1428.y;
    v.z = in->z - dword_78B1E8->unk1428.z;
    d = vecDot(&v, &n);
    out->x = d * n.x + in->x;
    out->y = d * n.y + in->y;
    out->z = d * n.z + in->z;
    return distanceSq(out, &dword_78B1E8->unk1428) < 1.0f;
}

/* give a glow to the nearest pod that is in a state below 5 */
void sub_296770(Glow *glow)
{
    float best = 3.4028235e38f;
    int nearest = -1;
    int i;
    for (i = 0; i < 3; i++) {
        if (dword_78B1E8->pods[i].state < 5) {
            float dx = glow->pos.x - dword_78B1E8->pods[i].pos.x;
            float dy = glow->pos.y - dword_78B1E8->pods[i].pos.y;
            float dz = glow->pos.z - dword_78B1E8->pods[i].pos.z;
            float d = dx * dx + dy * dy + dz * dz;
            if (d < best) {
                best = d;
                nearest = i;
            }
        }
    }
    if (nearest > -1) {
        Pod *pod = &dword_78B1E8->pods[nearest];
        pod->state = 5;
        pod->unk34 = 0.0f;
        pod->glow = glow;
        glow->unk3C = 1;
    }
}

/* move the pods, the shield and the place where it was hit; the shield is as strong as the number of pods on their circle */
void sub_296120(void)
{
    float strength = 0.0f;
    int i;
    dword_78B1E8->unk1428.x = dword_78B1E8->unk574.x - dword_78B1E8->mtx.m[0][0] * 0.3f;
    dword_78B1E8->unk1428.y = dword_78B1E8->unk574.y - dword_78B1E8->mtx.m[1][0] * 0.3f;
    dword_78B1E8->unk1428.z = dword_78B1E8->unk574.z - dword_78B1E8->mtx.m[2][0] * 0.3f;
    for (i = 0; i < 3; i++)
        sub_294CF0(&dword_78B1E8->pods[i], &dword_78B1E8->unk09C);
    if (dword_78B1E8->hitState == 0) {
        dword_78B1E8->hitPos.x = dword_78B1E8->unk1428.x;
        dword_78B1E8->hitPos.y = dword_78B1E8->unk1428.y;
        dword_78B1E8->hitPos.z = dword_78B1E8->unk1428.z;
    } else if (dword_78B1E8->hitState == 1) {
        float x = dword_78B1E8->unk1428.x - dword_78B1E8->hitPos.x;
        float y = dword_78B1E8->unk1428.y - dword_78B1E8->hitPos.y;
        float z = dword_78B1E8->unk1428.z - dword_78B1E8->hitPos.z;
        if (z * z + y * y + x * x < 0.010000001f) {
            dword_78B1E8->hitPos.x = dword_78B1E8->unk1428.x;
            dword_78B1E8->hitPos.y = dword_78B1E8->unk1428.y;
            dword_78B1E8->hitPos.z = dword_78B1E8->unk1428.z;
            dword_78B1E8->hitState = 0;
        } else {
            dword_78B1E8->hitPos.x += x * 0.1f;
            dword_78B1E8->hitPos.y += y * 0.1f;
            dword_78B1E8->hitPos.z += z * 0.1f;
        }
    } else {
        dword_78B1E8->hitFade -= (1.0f / dword_4E8CEC) * dword_4E7948;
        dword_78B1E8->hitPos.x = dword_78B1E8->hitOffset.x + dword_78B1E8->unk09C.x;
        dword_78B1E8->hitPos.y = dword_78B1E8->hitOffset.y + dword_78B1E8->unk09C.y;
        dword_78B1E8->hitPos.z = dword_78B1E8->hitOffset.z + dword_78B1E8->unk09C.z;
        if (dword_78B1E8->hitFade < 0.0f) {
            dword_78B1E8->hitState = 1;
            dword_78B1E8->hitFade = 0.0f;
        }
    }
    if (dword_78B1E8->state > 0) {
        for (i = 0; i < 3; i++) {
            if (dword_78B1E8->pods[i].state == 2) {
                sub_12B840(&dword_78B1E8->hitPos, &dword_78B1E8->pods[i].pos, 0.5f);
                sub_12B960(0xF3205);
                strength += 1.0f / 3.0f;
            }
        }
    }
    if (dword_78B1E8->charge < strength) {
        dword_78B1E8->charge += 0.01f;
        if (dword_78B1E8->charge > strength)
            dword_78B1E8->charge = strength;
    } else if (dword_78B1E8->charge > strength) {
        dword_78B1E8->charge -= 0.01f;
        if (dword_78B1E8->charge < strength)
            dword_78B1E8->charge = strength;
    }
    sub_295530();
}

/* push a point of the shield in where it was hit */
void sub_295310(Vec3 *hit)
{
    Vec3 v;
    int row, column, i, j;
    v.x = hit->x;
    v.y = hit->y;
    v.z = hit->z;
    matInvTransformPoint((float *)&dword_78B1E8->mtx, (float *)&v);
    row = 1 - (int)((v.y + 1.0f) * -15.5f);
    column = 1 - (int)((v.z + 1.0f) * -15.5f);
    if (row >= 0 && row < 32 && column >= 0 && column < 32) {
        int firstRow = row - 2;
        int lastRow = row + 2;
        int firstColumn = column - 2;
        int lastColumn = column + 2;
        for (i = firstRow; i < lastRow; i++) {
            if (i > 0 && i < 31) {
                for (j = firstColumn; j < lastColumn; j++) {
                    if (j > 0 && j < 31)
                        dword_78B1E8->grid[i][j].x += 0.05f;
                }
            }
        }
    }
}

void sub_296000(void)
{
    int i;
    for (i = 0; i < 3; i++) {
        Pod *pod = &dword_78B1E8->pods[i];
        pod->unk24 = i * 120.0f;
        pod->unk28 = i * 20.0f - 20.0f;
        pod->unk30 = 1;
        pod->state = 0;
        pod->unk34 = 0.0f;
        pod->unk38 = 0.0f;
        pod->unk40 = 0.0f;
        pod->unk3C = 0.0f;
        pod->unk44 = 0;
        pod->pos.x = 0.0f;
        pod->pos.y = 0.0f;
        pod->pos.z = 0.0f;
        pod->unk18.x = 0.0f;
        pod->unk18.y = 0.0f;
        pod->unk18.z = 0.0f;
    }
    sub_295220();
    dword_78B1E8->hitPos.x = 0.0f;
    dword_78B1E8->hitPos.y = 0.0f;
    dword_78B1E8->hitPos.z = 0.0f;
    dword_78B1E8->unk1428.x = 0.0f;
    dword_78B1E8->unk1428.y = 0.0f;
    dword_78B1E8->unk1428.z = 0.0f;
    dword_78B1E8->charge = 0.0f;
    dword_78B1E8->hitState = 0;
    dword_78B1E8->hitFade = 0.0f;
}

/* a hit on the shield; 1 when it stops it */
int sub_296590(Vec3 *pos, Vec3 *dir)
{
    Vec3 hit, d;
    float inv;
    int mode = sub_D6A80();
    if (mode == 0 || mode == 1 || mode == 8) {
        if (dword_78B1E8->charge > 0.0f && sub_2964A0(pos, &hit)) {
            sub_295310(&hit);
            dword_78B1E8->hitPos.x = hit.x;
            dword_78B1E8->hitPos.y = hit.y;
            dword_78B1E8->hitPos.z = hit.z;
            dword_78B1E8->hitOffset.x = dword_78B1E8->hitPos.x - dword_78B1E8->unk09C.x;
            dword_78B1E8->hitOffset.y = dword_78B1E8->hitPos.y - dword_78B1E8->unk09C.y;
            dword_78B1E8->hitOffset.z = dword_78B1E8->hitPos.z - dword_78B1E8->unk09C.z;
            dword_78B1E8->hitState = 2;
            dword_78B1E8->hitFade = 1.0f;
            d.x = pos->x - dword_78B1E8->unk09C.x;
            d.y = pos->y - dword_78B1E8->unk09C.y;
            d.z = pos->z - dword_78B1E8->unk09C.z;
            d.y *= 0.5f;
            inv = 1.0f / (float)sqrt((d.x * d.x) + (d.y * d.y) + (d.z * d.z));
            d.x = inv * d.x;
            d.y = inv * d.y;
            d.z = inv * d.z;
            sub_FF550(0, &hit, &d);
            return 1;
        }
    }
    return 0;
}

/* draw a pod */
void sub_2968C0(Pod *pod)
{
    Vec3 v;
    v.x = pod->pos.x - pod->unk18.x + pod->pos.x;
    v.y = pod->pos.y - pod->unk18.y + pod->pos.y;
    v.z = pod->pos.z - pod->unk18.z + pod->pos.z;
    emitterSetPos(pod->emitter, &v);
    sub_10EB90(pod->emitter, 1.0f - pod->unk38);
    sub_19D70(1);
    if (pod->state == 3) {
        float t = pod->unk34 * 1.3333334f;
        pod->colours[0] = sub_154D50(0x640000, 0x64000000, t);
        pod->colours[3] = sub_154D50(0, 0, t);
        pod->colours[4] = sub_154D50(0x0A281400, 0x28140A00, t);
        pod->colours[1] = sub_154D50(0x0A321400, 0x32140A00, t);
        sub_2BD620(texGetId(0), sub_154D50(0x7F000000, 0x7F050F32, t), &pod->pos, 0.1f, 1.0f, dword_78B1E8->sphere);
    } else {
        pod->colours[0] = 0x640000;
        pod->colours[3] = 0;
        pod->colours[4] = 0x0A281400;
        pod->colours[1] = 0x0A321400;
        sub_2BD620(texGetId(0), 0x7F000000, &pod->pos, 0.1f, 1.0f, dword_78B1E8->sphere);
    }
}

/* draw the shield, the place where it was hit, and the pods */
void sub_296A50(void)
{
    int i;
    sub_19650(2);
    if (dword_78B1E8->charge > 0.0f) {
        sub_19D70(2);
        sub_295A30(&dword_78B1E8->mtx);
        sub_19D70(1);
        if (dword_78B1E8->hitState == 2) {
            float fade = dword_78B1E8->hitFade;
            sub_2BD620(texGetId(0), sub_154D50(0x7F050F32, 0x7F000000, fade), &dword_78B1E8->hitPos,
                       fade * 0.05f + 0.05, 1.0f, dword_78B1E8->sphere);
        } else
            sub_2BD620(texGetId(0), 0x7F000000, &dword_78B1E8->hitPos, 0.05f, 1.0f, dword_78B1E8->sphere);
    }
    for (i = 0; i < 3; i++)
        sub_2968C0(&dword_78B1E8->pods[i]);
}

void sub_296B50(void)
{
    Glow *g = &dword_78B1E8->glow[1];
    if (g->time > 0.0f)
        g->unk40[0] += 0.03f;
    else if (!g->unk3C)
        sub_296770(g);
    g = &dword_78B1E8->glow[0];
    if (g->time > 0.0f)
        g->unk40[0] += 0.03f;
    else if (!g->unk3C)
        sub_296770(g);
}

/* which stretch of the way the boss is in, and whether it is near its middle */
void sub_297750(void)
{
    int i;
    dword_78B1E8->unk094 = 0;
    for (i = 0; i < 11; i++) {
        if (dword_78B1E8->unk0F0 >= dword_78B1E8->range[i].lo && dword_78B1E8->unk0F0 < dword_78B1E8->range[i].hi) {
            if (absFloat((dword_78B1E8->range[i].lo + dword_78B1E8->range[i].hi) * 0.5f - dword_78B1E8->unk0F0) < 15.0f)
                dword_78B1E8->unk094 = 1;
            dword_78B1E8->stage = i;
            return;
        }
    }
    dword_78B1E8->stage = -1;
}

/* turn an angle by up to a degree towards unk0D8; 1 when it was closer than the limit */
int sub_298180(float *angle, float limit)
{
    float a = (float)atan2(dword_78B1E8->unk0D8.x - dword_78B1E8->unk09C.x, dword_78B1E8->unk0D8.z - dword_78B1E8->unk09C.z) * 57.295776f;
    float d;
    if (a < 0.0f)
        a += 360.0f;
    d = wrapDegrees(a - *angle);
    if (d > 1.0f)
        *angle += 1.0f;
    else if (d < -1.0f)
        *angle -= 1.0f;
    else
        *angle += d;
    return absFloat(d) < limit;
}

/* work out distances and angles to unk084 */
void sub_298270(Chr *chr)
{
    Vec3 a, b;
    float yaw;
    float dy = dword_78B1E8->unk09C.y - dword_78B1E8->unk0C0.y;
    a.x = dword_78B1E8->unk084.x - dword_78B1E8->unk09C.x;
    a.y = dword_78B1E8->unk084.y - dword_78B1E8->unk09C.y;
    a.z = dword_78B1E8->unk084.z - dword_78B1E8->unk09C.z;
    b.x = dword_78B1E8->unk084.x - dword_78B1E8->unk0C0.x;
    b.y = dword_78B1E8->unk084.y - dword_78B1E8->unk0C0.y;
    b.z = dword_78B1E8->unk084.z - dword_78B1E8->unk0C0.z;
    dword_78B1E8->unk108 = a.x * a.x + a.z * a.z;
    dword_78B1E8->unk10C = b.x * b.x + b.z * b.z;
    dword_78B1E8->unk104 = chr->unkAF4 - dy * dy;
    sub_153CD0(&a, 0, &yaw);
    if (yaw < 0.0f)
        yaw += 360.0f;
    dword_78B1E8->unk0EC = yaw;
    dword_78B1E8->unk0E8 = wrapDegrees(yaw - dword_78B1E8->unk0F4);
    sub_153CD0(&b, 0, &yaw);
    if (yaw < 0.0f)
        dword_78B1E8->unk0F0 = yaw + 360.0f;
    else
        dword_78B1E8->unk0F0 = yaw;
}

/* one of the parts that glow takes damage; it ends when nothing is left */
#define HURT_GLOW(part, amount, kind, how) { \
    (part).time -= (amount); \
    if ((part).time < 0.0f) { \
        (part).time = 0.0f; \
        (part).ended = 0; \
        sub_EFBD0(kind, how, &(part).pos, 0, hit->target, 0, 0.0f, 1); \
    } \
}

/* damage that gets past the shield: an explosion (type 23) works on all that is near, other hits on one part, and on the boss itself once
   the shield is down */
void sub_298570(Damage *hit)
{
    int part = sub_D6A80();
    int hurt = 0;
    float amount = hit->amount;
    int i;
    if (dword_78B1E8->mode == 2 || dword_78B1E8->state == 17)
        return;
    if (hit->type == 23) {
        float reach = hit->unk54 * hit->unk54;
        float d;
        if (dword_78B1E8->charge == 0.0f) {
            d = distanceSq(&dword_78B1E8->unk574, hit->position);
            if (d < reach) {
                hurt = 1;
                amount = mathSqrt(d) / hit->unk54 * amount * 1.3f;
            }
        }
        for (i = 0; i < 2; i++) {
            if (dword_78B1E8->arm[i].glow.ended == 1) {
                d = distanceSq(&dword_78B1E8->arm[i].glow.pos, hit->position);
                if (d < reach)
                    HURT_GLOW(dword_78B1E8->arm[i].glow, mathSqrt(d) / hit->unk54 * hit->amount * 0.7f, 1, 23)
            }
            if (dword_78B1E8->glow[i].ended == 1) {
                d = distanceSq(&dword_78B1E8->glow[i].pos, hit->position);
                if (d < reach)
                    HURT_GLOW(dword_78B1E8->glow[i], mathSqrt(d) / hit->unk54 * hit->amount * 0.7f, 32, 23)
            }
        }
    } else if (part == 22 && dword_78B1E8->arm[0].glow.ended == 1) {
        HURT_GLOW(dword_78B1E8->arm[0].glow, hit->amount, 1, -1)
    } else if (part == 18 && dword_78B1E8->arm[1].glow.ended == 1) {
        HURT_GLOW(dword_78B1E8->arm[1].glow, hit->amount, 1, -1)
    } else if (dword_78B1E8->glow[0].ended == 1 && (part == 7 || sub_298450(hit->position, &dword_78B1E8->glow[0].pos))) {
        HURT_GLOW(dword_78B1E8->glow[0], hit->amount, 32, -1)
    } else if (dword_78B1E8->glow[1].ended == 1 && (part == 14 || sub_298450(hit->position, &dword_78B1E8->glow[1].pos))) {
        HURT_GLOW(dword_78B1E8->glow[1], hit->amount, 32, -1)
    } else if (part == 0 && dword_78B1E8->charge == 0.0f)
        hurt = sub_295150(hit->position);
    if (hurt) {
        Chr *chr = hit->target->chr;
        dword_78B1E8->unk580 -= amount;
        hit->target->health = dword_78B1E8->unk580;
        dword_78B1E8->unk6494 = 1.0f;
        if (!sub_2273C0(1)) {
            if (dword_78B1E8->unk580 <= F32(dword_78B1E8, 0x584)) {
                if (chr->state != 18)
                    chr->nextState = 18;
                sub_5F460(hit->target, 1782, 0.3f, 1.0f);
                dword_78B1E8->mode = 2;
                F32(dword_78B1E8, 0x5B0) = 5.0f;
            }
        } else {
            if (dword_78B1E8->unk580 < 0.0f) {
                Chr *chr = hit->target->chr;
                if (chr->state != 20) {
                    sub_217B0(5092, &dword_78B1E8->unk09C);
                    sub_5F460(hit->target, 1785, 0.0f, 1.0f);
                    if (chr->state != 20)
                        chr->nextState = 20;
                }
                dword_78B1E8->unk580 = 0.0f;
            }
        }
        sub_E8B30(hit->target, hit->position, hit->unk2C, hit->direction, hit->type, 1);
    }
}

/* handler for damage: the shield throws projectiles back */
void sub_298BA0(Damage *hit)
{
    if (dword_78B1E8->unk5AC && hit->weapon == dword_78B1E8->unk5AC)
        dword_78B1E8->unk5B0 += 0.2f;
    else if (dword_78B1E8->unk5B4 && hit->weapon == dword_78B1E8->unk5B4)
        dword_78B1E8->unk5B8 += 0.2f;
    if (hit->weapon == hit->target)
        return;
    if (hit->type == 23) {
        if (!sub_296590(hit->position, 0))
            sub_298570(hit);
    } else if (!sub_296590(hit->position, hit->direction))
        sub_298570(hit);
    else {
        Vec3 n, dir, pos;
        float d;
        n.x = 0.0f;
        n.y = 0.0f;
        n.z = -1.0f;
        matRotateVec(&dword_78B1E8->mtx, &n);
        d = ((hit->direction->x * n.x) + (hit->direction->y * n.y) + (hit->direction->z * n.z)) * 2.0f;
        dir.x = d * n.x - hit->direction->x;
        dir.y = d * n.y + hit->direction->y;
        dir.z = d * n.z - hit->direction->z;
        pos.x = dir.x + hit->position->x;
        pos.y = dir.y + hit->position->y;
        pos.z = dir.z + hit->position->z;
        sub_EA9C0(hit->type, &pos, &dir, 2.0f, hit->weapon, 0, 6, 0, 1, hit->unk3C, hit->unk24, 0.1f);
    }
}

/* the colours of the boss, which pulse while its shield is down: a guess */
void sub_298F60(Prop *prop)
{
    if (dword_78B1E8->charge == 0.0f && dword_78B1E8->state > 2 && dword_78B1E8->state != 20 && dword_78B1E8->state != 17
        && dword_78B1E8->state != 18) {
        float a = (sinTurn((1.0f / dword_4E8CEC) * dword_7497A8 * 6.2831855f) + 1.0f) * 0.2f + 0.5f;
        if (a > 0.9f)
            a = 0.9f;
        else if (a < 0.0f)
            a = 0.0f;
        memset(&dword_78B1E8->light, 0, sizeof(dword_78B1E8->light));
        dword_78B1E8->light.ambient.x = 1.0f - (1.0f - dword_78B1E8->unk6494) * a;
        dword_78B1E8->light.ambient.y = 1.0f - (1.0f - dword_78B1E8->unk6494 * 0.2f) * a;
        dword_78B1E8->light.ambient.z = 1.0f - a;
        dword_78B1E8->light.strength[2] = 0.1f;
        dword_78B1E8->light.yaw[2] = dword_78B1E8->light.pitch[2] = 6.2831855f;
        prop->light = &dword_78B1E8->light;
        prop->obj->unk1F6 |= 0x10;
        if (dword_78B1E8->unk6494 > 0.0f) {
            dword_78B1E8->unk6494 -= 0.05f;
            if (dword_78B1E8->unk6494 < 0.0f)
                dword_78B1E8->unk6494 = 0.0f;
        }
    } else {
        prop->light = 0;
        prop->obj->unk1F6 &= ~0x10;
    }
}

static __forceinline void turnPart(Mtx *part, Mtx *turn)
{
    Mtx old = *part;
    sub_286380(part->m[0], old.m[0], turn->m[0]);
}

/* aims the two parts of an arm */
static void sub_298D50(int upper, Mtx *parts, Arm *arm, int lower, float back)
{
    Mtx turnX, turnY;
    Vec3 centre;
    float yaw = arm->yaw * 10.0f;
    if (yaw > 0.0f)
        yaw = randomFloat() * 0.8f + yaw;
    yaw = yaw * 0.017453292f;
    sub_1533E0(&turnX, yaw);
    sub_153440(&turnY, (arm->angle * 0.4f) * 0.017453292f);
    matMul(&turnY, &turnY, &turnX);
    turnPart(&parts[upper], &turnY);
    centre.x = parts[upper].m[3][0];
    centre.y = parts[upper].m[3][1];
    centre.z = parts[upper].m[3][2];
    parts[lower].m[3][0] -= centre.x;
    parts[lower].m[3][1] -= centre.y;
    parts[lower].m[3][2] -= centre.z;
    matMul(&parts[lower], &parts[lower], &turnX);
    parts[lower].m[3][0] += centre.x;
    parts[lower].m[3][1] += centre.y;
    parts[lower].m[3][2] += centre.z;
    sub_153440(&turnY, (arm->angle - back) * 0.017453292f);
    sub_1533E0(&turnX, 0.0f - yaw);
    matMul(&turnY, &turnY, &turnX);
    turnPart(&parts[lower], &turnY);
}

/* turn a part of the model round a point, and raise it */
#define TURN_ABOUT(part, turn, up) { \
    (part).m[3][0] -= centre.x; \
    (part).m[3][1] -= centre.y; \
    (part).m[3][2] -= centre.z; \
    matMul(&(part), &(part), &(turn)); \
    (part).m[3][0] += centre.x; \
    (part).m[3][1] = (part).m[3][1] + up + centre.y; \
    (part).m[3][2] += centre.z; \
}

/* handler for animation: turns the parts of the body after the arms */
void sub_299140(Prop *prop)
{
    Mtx turn, bend;
    Vec3 centre;
    float back = 0.0f, raise = 0.0f;
    float limit1 = dword_78B1E8->arm[1].minAngle * dword_78B1E8->unk5A4 * 0.5f;
    float limit0 = dword_78B1E8->arm[0].maxAngle * dword_78B1E8->unk5A4 * 0.5f;
    Mtx *parts = (Mtx *)prop->obj->mtx;
    float most, some, dx, dz;
    int i;
    sub_5CEF0(prop);
    centre.x = parts[0].m[3][0];
    centre.y = parts[0].m[3][1];
    centre.z = parts[0].m[3][2];
    dx = dword_78B1E8->glow[0].pos.x - 54.5f;
    dz = dword_78B1E8->glow[0].pos.z - -0.55f;
    if ((dz * dz) + dx * dx < 1.8f)
        raise = 0.35f;
    sub_1533E0(&turn, (0.0f - dword_78B1E8->unk0FC) * 0.017453292f);
    if (limit1 > dword_78B1E8->arm[1].angle)
        back = dword_78B1E8->arm[1].angle - limit1;
    else if (dword_78B1E8->arm[0].angle > limit0)
        back = dword_78B1E8->arm[0].angle - limit0;
    most = (back * 0.95f) * 0.017453292f;
    sub_153440(&bend, most);
    TURN_ABOUT(parts[2], bend, raise * 0.33f)
    some = (back * 0.8f) * 0.017453292f;
    sub_153440(&bend, some);
    TURN_ABOUT(parts[3], bend, raise * 0.66f)
    TURN_ABOUT(parts[4], bend, raise)
    if (limit1 > dword_78B1E8->arm[1].angle) {
        sub_153440(&bend, back * 0.017453292f);
        matMul(&turn, &turn, &bend);
    }
    dx = dword_78B1E8->glow[1].pos.x - 54.5f;
    dz = dword_78B1E8->glow[1].pos.z - -0.55f;
    raise = dx * dx + dz * dz < 1.8f ? 0.35f : 0.0f;
    sub_153440(&bend, most);
    TURN_ABOUT(parts[6], bend, raise * 0.33f)
    sub_153440(&bend, some);
    TURN_ABOUT(parts[7], bend, raise * 0.66f)
    TURN_ABOUT(parts[8], bend, raise)
    if (dword_78B1E8->arm[0].angle > limit0) {
        sub_153440(&bend, back * 0.017453292f);
        matMul(&turn, &turn, &bend);
    }
    sub_298D50(9, parts, &dword_78B1E8->arm[1], 11, back);
    sub_298D50(12, parts, &dword_78B1E8->arm[0], 14, back);
    turnPart(&parts[1], &turn);
    turnPart(&parts[5], &turn);
    turnPart(&parts[0], &turn);
    for (i = 9; i < 30; i++) {
        Mtx *part = &parts[i];
        part->m[3][0] = (part->m[3][0] - centre.x);
        part->m[3][1] = (part->m[3][1] - centre.y);
        part->m[3][2] = (part->m[3][2] - centre.z);
        matMul(part, part, &turn);
        part->m[3][0] = (part->m[3][0] + centre.x);
        part->m[3][1] = (part->m[3][1] + centre.y);
        part->m[3][2] = (part->m[3][2] + centre.z);
    }
}

#define SET_STATE(next) { \
    if ((next) != chr->state) { \
        chr->prevState = chr->state; \
        chr->state = (next); \
        chr->stateTime = 0.0f; \
        chr->nextState = chr->state; \
    } \
}

static __forceinline void setState(Chr *chr, int state)
{
    if (chr->state == state)
        return;
    chr->prevState = chr->state;
    chr->state = state;
    chr->stateTime = 0.0f;
    chr->nextState = state;
}

/* the middle of the second box of a part of the model, in the world, as in arena28E.c */
#define PART_MIDDLE(out, part, number) { \
    Vec3 *box; \
    part = (RoomMesh *)prop->obj->model + (number - prop->obj->model->numParts); \
    box = part->box2; \
    (out).x = box[1].x - box[0].x; \
    (out).y = box[1].y - box[0].y; \
    (out).z = box[1].z - box[0].z; \
    (out).x = (((out).x * 0.5f) + box[0].x); \
    (out).y = (((out).y * 0.5f) + box[0].y); \
    (out).z = (((out).z * 0.5f) + box[0].z); \
    matTransformPoint(prop->obj->mtx + part->matrix * 16, &(out)); \
    matTransformPoint(&m, &(out)); \
}

#define PART_NUMBER(number) (((RoomMesh *)prop->obj->model - prop->obj->model->numParts)[number].matrix)

#define COPY_AXIS(out, from) { \
    (out).x = (from)[0]; \
    (out).y = (from)[1]; \
    (out).z = (from)[2]; \
}

#define ADD_AXIS(out, from) { \
    (out).x += (from)[0]; \
    (out).y += (from)[1]; \
    (out).z += (from)[2]; \
}

#define SET_GLOW_AXES(glow) { \
    COPY_AXIS((glow).unk00, turned.m[2]) \
    COPY_AXIS((glow).unk0C, turned.m[1]) \
    COPY_AXIS((glow).unk18, turned.m[0]) \
}

/* an arm: the light at its end, the shoulder and a point behind the light */
#define PLACE_ARM(arm, number) { \
    PART_MIDDLE((arm).glow.pos, part, number) \
    matMul(&turned, prop->obj->mtx + part->matrix * 16, &m); \
    ADD_AXIS((arm).glow.pos, turned.m[0]) \
    SET_GLOW_AXES((arm).glow) \
    (arm).unk00.x = turned.m[0][0]; \
    (arm).unk00.y = turned.m[0][1] + slope; \
    (arm).unk00.z = turned.m[0][2]; \
    (arm).unk34.x = ((arm).glow.pos.x - (turned.m[0][0] * 1.5f)); \
    (arm).unk34.y = ((arm).glow.pos.y - (turned.m[0][1] * 1.5f)); \
    (arm).unk34.z = ((arm).glow.pos.z - (turned.m[0][2] * 1.5f)); \
}

/* a turn by 59.5 degrees has been played: turn the boss itself */
#define APPLY_TURN() { \
    if (dword_78B1E8->unk590 == -1) { \
        prop->heading -= 59.5f; \
        if (prop->heading < 0.0f) \
            prop->heading += 360.0f; \
        prop->unk0C4 = prop->heading; \
        dword_78B1E8->unk590 = 0; \
    } else if (dword_78B1E8->unk590 == 1) { \
        prop->heading += 59.5f; \
        if (prop->heading > 360.0f) \
            prop->heading -= 360.0f; \
        prop->unk0C4 = prop->heading; \
        dword_78B1E8->unk590 = 0; \
    } \
}

/* 0xB2C of Chr, follows a value for each state by 0.015 at a time */
#define APPROACH(low, high) { \
    if (chr->unkB2C < low) \
        chr->unkB2C += 0.015f; \
    else if (chr->unkB2C > high) \
        chr->unkB2C -= 0.015f; \
}

/* the light pulses while the shield is down */
static __forceinline void shapePulse(float *shape, int on)
{
    if (on)
        shape[3] = (SINE((1.0f / dword_4E8CEC) * dword_7497A8 * 6.2831855f) + 1.0f) * 0.25f + 0.6f;
    else
        shape[3] = 0.6f;
    shape[0] += 0.03f;
}

#define SHAKE_DISTANCE(d) { \
    float dx = dword_78B1E8->unk09C.x - g_players[0].unk0A8; \
    float dy = dword_78B1E8->unk09C.y - g_players[0].unk0AC; \
    float dz = dword_78B1E8->unk09C.z - g_players[0].unk0B0; \
    d = (float)sqrt((dy * dy * 5.0f) + dz * dz + dx * dx); \
}

#define SHAKE(d) { \
    playerSetShake(g_players, d * 0.3f, d * 0.7f, d * 0.15f); \
    g_players[0].unkFBC = 2.5f; \
    g_players[0].unkFC0 = d > 0.8f ? 0.8f : d; \
}

/* the pods stop, and the second part of the fight begins */
#define END_PODS() { \
    casingsReset(); \
    for (i = 0; i < 3; i++) \
        sub_10EB90(dword_78B1E8->pods[i].emitter, 0.0f); \
    sub_2274C0(1, 0.0f); \
    dword_78B1E8->mode = 3; \
}

/* the original reads the address of the boss again behind each of these stores */
#define SET_LEAN(value) { \
    boss->unk0FC = value; \
    boss = dword_78B1E8; \
}

/* the boss of level 81 */
void sub_2998E0(Prop *prop)
{
    Chr *chr = prop->chr;
    Mtx m, turned;
    Vec3 dir;
    float yaw, pitch;
    float slope;
    int broken;
    int i;
    sub_15E120(chr, 1);
    takeNextState(chr);
    chr->unkB3C = 0.0f;
    chr->flags28 |= 0x4000;
    dword_78B1E8->state = chr->state;
    dword_78B1E8->unk09C.x = prop->pos.x;
    dword_78B1E8->unk09C.y = prop->pos.y;
    dword_78B1E8->unk09C.z = prop->pos.z;
    dword_78B1E8->pos.x = prop->centre.x + prop->pos.x;
    dword_78B1E8->pos.y = prop->centre.y + prop->pos.y;
    dword_78B1E8->pos.z = prop->centre.z + prop->pos.z;
    broken = 0;
    if (!chr->target) {
        chr->target = sub_15A540(prop, g_players[0].prop, 0);
        if (!chr->target)
            return;
    } else {
        dword_78B1E8->unk0C0.x = chr->target->pos.x;
        dword_78B1E8->unk0C0.y = chr->target->pos.y;
        dword_78B1E8->unk0C0.z = chr->target->pos.z;
        dword_78B1E8->unk0CC.x = chr->target->chr->neckPos.x;
        dword_78B1E8->unk0CC.y = chr->target->chr->neckPos.y;
        dword_78B1E8->unk0CC.z = chr->target->chr->neckPos.z;
    }
    slope = ((dword_78B1E8->unk0C0.y - dword_78B1E8->unk09C.y) * 0.012f);
    if (!dword_78B1E8->unk590 || !dword_78B1E8->glow[0].ended || !dword_78B1E8->glow[1].ended) {
        RoomMesh *part;
        sub_A14B0(&m, prop, 1, 0);
        PLACE_ARM(dword_78B1E8->arm[0], 22)
        PLACE_ARM(dword_78B1E8->arm[1], 18)
        PART_MIDDLE(dword_78B1E8->arm[2].glow.pos, part, 29)
        matMul(&turned, prop->obj->mtx + part->matrix * 16, &m);
        ADD_AXIS(dword_78B1E8->arm[2].glow.pos, turned.m[0])
        PART_MIDDLE(dword_78B1E8->glow[0].pos, part, 7)
        matMul(&turned, prop->obj->mtx + PART_NUMBER(5) * 16, &m);
        SET_GLOW_AXES(dword_78B1E8->glow[0])
        dword_78B1E8->glow[0].pos.y += 0.2f;
        PART_MIDDLE(dword_78B1E8->glow[1].pos, part, 14)
        matMul(&turned, prop->obj->mtx + PART_NUMBER(12) * 16, &m);
        SET_GLOW_AXES(dword_78B1E8->glow[1])
        dword_78B1E8->glow[1].pos.y += 0.2f;
        matMul(&turned, prop->obj->mtx + PART_NUMBER(0) * 16, &m);
        COPY_AXIS(dword_78B1E8->dir, turned.m[0])
        dword_78B1E8->unk574.x = -1.3f;
        dword_78B1E8->unk574.y = -0.75f;
        dword_78B1E8->unk574.z = 0.0f;
        sub_1531D0(&dword_78B1E8->mtx, &turned);
        matRotateVec(&turned, &dword_78B1E8->unk574);
        dword_78B1E8->unk574.x = dword_78B1E8->unk574.x + prop->centre.x + prop->pos.x;
        dword_78B1E8->unk574.y = dword_78B1E8->unk574.y + prop->centre.y + prop->pos.y;
        dword_78B1E8->unk574.z = dword_78B1E8->unk574.z + prop->centre.z + prop->pos.z;
    }
    dir.x = dword_78B1E8->unk0C0.x - dword_78B1E8->unk09C.x;
    dir.y = dword_78B1E8->unk0C0.y - dword_78B1E8->unk09C.y;
    dir.z = dword_78B1E8->unk0C0.z - dword_78B1E8->unk09C.z;
    sub_153CD0(&dword_78B1E8->dir, 0, &dword_78B1E8->unk0F4);
    sub_153CD0(&dir, &pitch, &yaw);
    {
        Boss81 *boss = dword_78B1E8;
        if (boss->unk0F4 < 0.0f) {
            boss->unk0F4 = (boss->unk0F4 + 360.0f);
            boss = dword_78B1E8;
        }
        if (boss->state == 17 || boss->state == 18 || boss->state == 20) {
            if (boss->unk0FC > 1.0f)
                SET_LEAN((boss->unk0FC - 1.0f))
            else if (boss->unk0FC < -1.0f)
                SET_LEAN((boss->unk0FC + 1.0f))
            else
                SET_LEAN(0.0f)
        } else if (boss->unk100 == 0.0f) {
            pitch = mathAngleDiffDeg(boss->unk0FC, pitch);
            if (pitch > 1.0f)
                SET_LEAN((boss->unk0FC + 1.0f))
            else if (pitch < -1.0f)
                SET_LEAN((boss->unk0FC - 1.0f))
            else
                SET_LEAN((boss->unk0FC + pitch))
        } else if (boss->unk100 > boss->unk0FC)
            SET_LEAN((boss->unk0FC + 1.0f))
        if (yaw < 0.0f)
            yaw += 360.0f;
        boss->unk0E4 = wrapDegrees(yaw - boss->unk0F4);
    }
    sub_158DB0(prop, 0);
    dword_78B1E8->unk0F8 = prop->heading;
    if (dword_78B1E8->mode != 3) {
        if (chr->state > 2) {
            if (dword_78B1E8->unk5A0 < 1.0f) {
                dword_78B1E8->unk5A0 += 0.01f;
                if (dword_78B1E8->unk5A0 > 1.0f)
                    dword_78B1E8->unk5A0 = 1.0f;
            }
            sub_298270(chr);
            sub_297750();
            sub_298070(prop);
            sub_296B50();
            sub_2A8760();
            shapePulse(dword_78B1E8->unk554, dword_78B1E8->charge == 0.0f);
        }
        sub_296120();
    }
    prop->flags |= 0x4000001;
    if (sub_61570(prop, 1)) {
        float d;
        SHAKE_DISTANCE(d)
        if (d < 50.0f) {
            d = (50.0f - d) * 0.02f;
            if (modelIsPlaying(prop, 1779) || modelIsPlaying(prop, 1778))
                d *= 1.5f;
            SHAKE(d)
        }
    } else if (sub_61570(prop, 2)) {
        float d;
        SHAKE_DISTANCE(d)
        if (d < 50.0f) {
            d = (50.0f - d) * 0.01f;
            SHAKE(d)
        }
    }
    if (dword_78B1E8->unk594 == 1 && dword_78B1E8->unk580 < 15.0f) {
        if (sub_59DD0(prop->obj)) {
            sub_5F460(prop, 1782, 0.3f, 1.0f);
            SET_STATE(17)
            dword_78B1E8->unk594 = 0;
        }
    }
    if (!dword_78B1E8->arm[0].glow.ended)
        broken |= 1;
    if (!dword_78B1E8->arm[1].glow.ended)
        broken |= 2;
    if (!dword_78B1E8->glow[0].ended)
        broken |= 4;
    if (!dword_78B1E8->glow[1].ended)
        broken |= 8;
    sub_2A7D60(&dword_78B1E8->arm[0].glow.pos, &dword_78B1E8->arm[1].glow.pos, &dword_78B1E8->glow[0].pos, &dword_78B1E8->glow[1].pos,
               &dword_78B1E8->arm[1].glow.pos, 0.0f, broken);
    if (dword_78B1E8->unk5AC) {
        if (chr->target == dword_78B1E8->unk5AC) {
            dword_78B1E8->unk5B0 -= (1.0f / dword_4E8CEC) * dword_4E7948;
            if (dword_78B1E8->unk5B0 < 0.0f) {
                if (dword_78B1E8->mode == 2) {
                    END_PODS()
                    dword_78B1E8->unk5B0 = 0.0f;
                }
                dword_78B1E8->unk5A8 = 1.0f;
                chr->target = g_players[0].prop;
            }
        } else if (dword_78B1E8->unk5B4 && chr->target == dword_78B1E8->unk5B4) {
            dword_78B1E8->unk5B8 -= (1.0f / dword_4E8CEC) * dword_4E7948 * 2.0f;
            if (dword_78B1E8->unk5B8 < 0.0f) {
                if (dword_78B1E8->unk5B0 > 3.0f && randomFloat() < 0.4f)
                    chr->target = dword_78B1E8->unk5AC;
                else {
                    dword_78B1E8->unk5A8 = 1.0f;
                    chr->target = g_players[0].prop;
                }
            }
        } else if (chr->state == 4) {
            if (dword_78B1E8->unk5B0 > 4.8f && randomFloat() < 0.2f) {
                chr->target = dword_78B1E8->unk5AC;
                dword_78B1E8->unk5A8 = 0.7f;
                dword_78B1E8->unk5B8 = 0.0f;
            } else if (dword_78B1E8->unk5B8 > 4.8f && randomFloat() < 0.2f) {
                dword_78B1E8->unk5A8 = 0.7f;
                chr->target = dword_78B1E8->unk5B4;
            }
        }
    } else if (byte_7DE455 == 10 && g_numPlayers > 1 && dword_78B1E8->mode == 2)
        END_PODS()
    if (dword_78B1E8->prop) {
        if (chr->state == 20) {
            if (dword_78B1E8->prop->pos.y < dword_78B1E8->unk5C0) {
                dword_78B1E8->prop->pos.y += 0.005f;
                if (dword_78B1E8->prop->pos.y > dword_78B1E8->unk5C0)
                    dword_78B1E8->prop->pos.y = dword_78B1E8->unk5C0;
            }
        } else if (dword_78B1E8->prop->pos.y > -13.66f && chr->state > 1 && (chr->state != 2 || chr->unk9CC > 4.5f))
            dword_78B1E8->prop->pos.y -= 0.005f;
    }
    if (dword_78B1E8->state == 19)
        dword_78B1E8->unk5A4 = 2.0f;
    else if (dword_78B1E8->unk5A4 > 1.0f) {
        dword_78B1E8->unk5A4 -= 0.02f;
        if (dword_78B1E8->unk5A4 > 1.0f)
            dword_78B1E8->unk5A4 = 1.0f;
    }
    switch (chr->state) {
    case 0: {
        Vec3 pos, up;
        pos.x = 0.0f;
        pos.y = 0.0f;
        pos.z = 0.0f;
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        sub_2971D0();
        chr->unkB2C = 0.0f;
        dword_7B0C7C->target = prop;
        prop->unk268 = messageAlloc();
        sub_12C830(prop->unk268, prop);
        sub_A5CE0(prop, 2, sub_299140);
        chr->flags28 |= 0x4000000;
        sub_9E720(prop, sub_298BA0);
        sub_A5CE0(prop, 3, sub_298F60);
        prop->health = dword_78B1E8->unk580;
        prop->maxHealth = byte_7DE457 == 0 ? 50.0f : 60.0f;
        if (!dword_78B1E8->mode) {
            dword_78B1E8->prop = propFindByName('WELL');
            dword_78B1E8->prop->flags &= ~0x40;
            dword_78B1E8->unk5C0 = dword_78B1E8->prop->pos.y;
            for (i = 0; i < 3; i++) {
                Pod *pod = &dword_78B1E8->pods[i];
                emitterDefInit(&pod->emitterDef, 0, 1, 1, 0.3f, 805, 0, 1.0f);
                sub_111680(0x640000, 0, 0x0A281400, 1.0f, 0.0f, 0.0f, 0.6f);
                sub_1117D0(0x0A321400, 1e-10f);
                sub_111920(0.01f, 0.75f, 0.2f, 1.7f);
                sub_1117F0(0.25f, 0.25f, 0.125f, 0.025f, 1.0f, 1.0f);
                sub_111960(50.0f);
                particleDefInit(&pod->particleDef, (int)&pod->emitterDef, 0, 0x4000, 0.5f, 0.0f, 0.5f);
                sub_111510(4.0f, 0.0f, 40.0f, 0.0f);
                sub_1114F0(4.0f, 0.0f);
                emitterHandleInit(&pod->emitter);
                sub_111AE0(&pod->emitter, &pod->particleDef, 0x1000, &pos, &up);
                sub_10EB70(1.0f);
                sub_10EAE0(1.0f, 1.0f);
            }
            sub_2A8370(texGetId(771));
            sub_2A62E0(texGetId(771));
            dword_78B1E8->unk5AC = sub_15BA10('R11A');
            setState(chr, 1);
        } else {
            dword_78B1E8->pods[0].state = 2;
            dword_78B1E8->pods[1].state = 2;
            dword_78B1E8->pods[2].state = 2;
            dword_78B1E8->hitState = 0;
            dword_78B1E8->unk5AC = sub_15BA10('R11B');
            dword_78B1E8->unk5B4 = sub_15BA10('CRTZ');
            setState(chr, 4);
        }
        dword_53A3C8[chr->type48].unk24 = 2.5f;
        dword_78B1E8->mode = 1;
        break;
    }
    case 1:
        if (sub_59DD0(prop->obj)) {
            Action *second = actionFind('SPC2');
            Action *first = actionFind('SPC1');
            if (sub_234270(second)) {
                sub_5F460(prop, 1787, 0.0f, 1.0f);
                SET_STATE(2)
            } else if (sub_234270(first)) {
                sub_5F460(prop, 1788, 0.0f, 1.0f);
                SET_STATE(2)
            }
        }
        break;
    case 2:
        if (sub_59DD0(prop->obj)) {
            if (modelIsPlaying(prop, 1783))
                SET_STATE(4)
            else
                sub_5F460(prop, 1783, 0.0f, 1.0f);
        }
        break;
    case 3:
        chr->unkB2C = 0.0f;
        sub_59DD0(prop->obj);
        break;
    case 4:
        if (dword_78B1E8->glow[0].ended && dword_78B1E8->glow[1].ended) {
            if (dword_78B1E8->unk10C > 330.0f && (!dword_78B1E8->wide[dword_78B1E8->stage] || !dword_78B1E8->unk094)) {
                if (dword_78B1E8->unk104 > 86.0f && dword_78B1E8->unk104 > absFloat(dword_78B1E8->unk0E4) * 2.0f
                    && (dword_78B1E8->unk108 < 131.0f || absFloat(dword_78B1E8->unk0E8) < 90.0f)
                    && !dword_78B1E8->wide[dword_78B1E8->stage]) {
                    sub_5F460(prop, 1777, 0.0f, 1.0f);
                    SET_STATE(6)
                } else if (chr->unk9CC > 1.0f) {
                    float middle = (dword_78B1E8->range[dword_78B1E8->stage].lo + dword_78B1E8->range[dword_78B1E8->stage].hi) * 0.5f;
                    if (randomFloat() < 0.05f || absFloat(middle - dword_78B1E8->unk0EC) > 12.0f) {
                        if (dword_78B1E8->unk0EC > middle)
                            sub_5F460(prop, 1779, 0.0f, 1.0f);
                        else
                            sub_5F460(prop, 1778, 0.0f, 1.0f);
                    }
                    SET_STATE(10)
                }
            } else if (dword_78B1E8->unk10C > 620.0f && randomFloat() < 0.1f) {
                if (absFloat(dword_78B1E8->unk0E8) < 90.0f || dword_78B1E8->unk108 < 67.0f) {
                    APPLY_TURN()
                    sub_5F460(prop, 1777, 0.0f, 1.0f);
                    SET_STATE(6)
                } else if (dword_78B1E8->wide[dword_78B1E8->stage] == 1) {
                    float dx, dz;
                    sub_2980E0();
                    dx = dword_78B1E8->unk0D8.x - dword_78B1E8->unk09C.x;
                    dz = dword_78B1E8->unk0D8.z - dword_78B1E8->unk09C.z;
                    if (dz * dz + dx * dx > 25.0f) {
                        sub_5F460(prop, 1777, 0.0f, 1.0f);
                        SET_STATE(15)
                    } else if (!sub_298180(&prop->heading, 30.0f))
                        SET_STATE(16)
                    else
                        SET_STATE(13)
                } else if (absFloat(dword_78B1E8->unk0E4) > 60.0f)
                    SET_STATE(8)
                else
                    APPROACH(-0.01f, 0.01f)
            } else if (dword_78B1E8->unk104 > 86.0f && dword_78B1E8->unk104 > absFloat(dword_78B1E8->unk0E4) * 2.0f
                       && (dword_78B1E8->unk108 < 131.0f || absFloat(dword_78B1E8->unk0E8) < 90.0f)) {
                sub_5F460(prop, 1777, 0.0f, 1.0f);
                SET_STATE(6)
            } else if (dword_78B1E8->unk108 < 125.0f && dword_78B1E8->unk104 > 16.0f && absFloat(dword_78B1E8->unk0E4) < 70.0f
                       && randomFloat() < 0.4f) {
                if (dword_78B1E8->unk0E4 > 0.0f) {
                    sub_5F460(prop, 1779, 0.0f, 1.0f);
                    SET_STATE(10)
                } else {
                    sub_5F460(prop, 1778, 0.0f, 1.0f);
                    SET_STATE(10)
                }
            } else if (absFloat(dword_78B1E8->unk0E4) > 100.0f)
                SET_STATE(8)
            else
                SET_STATE(5)
        } else
            SET_STATE(19)
        break;
    case 5:
        chr->unkB2C = 0.0f;
        if (dword_78B1E8->glow[0].ended && dword_78B1E8->glow[1].ended) {
            if (absFloat(dword_78B1E8->unk0E4) > 50.0f) {
                if (absFloat(dword_78B1E8->unk0E8) > 110.0f || dword_78B1E8->unk108 < 144.0f) {
                    sub_5F460(prop, 1776, 0.0f, 1.0f);
                    SET_STATE(7)
                    chr->unkB2C = 0.5f;
                } else if (dword_78B1E8->unk108 < 125.0f) {
                    if (dword_78B1E8->unk0E4 > 0.0f)
                        sub_5F460(prop, 1779, 0.0f, 1.0f);
                    else
                        sub_5F460(prop, 1778, 0.0f, 1.0f);
                    SET_STATE(10)
                    chr->unkB2C = 0.75f;
                } else if (dword_78B1E8->unk0E8 < -50.0f && dword_78B1E8->unk0E4 > 0.0f) {
                    sub_5F460(prop, 1779, 0.0f, 1.0f);
                    SET_STATE(10)
                    chr->unkB2C = 0.75f;
                } else if (dword_78B1E8->unk0E8 > 50.0f && dword_78B1E8->unk0E4 < 0.0f) {
                    sub_5F460(prop, 1778, 0.0f, 1.0f);
                    SET_STATE(10)
                    chr->unkB2C = 0.75f;
                } else
                    SET_STATE(8)
            } else if (chr->unk9CC > 1.0f)
                SET_STATE(4)
        } else
            SET_STATE(19)
        break;
    case 6:
        APPROACH(0.74f, 0.76f)
        APPLY_TURN()
        if (sub_59DD0(prop->obj)) {
            if (dword_78B1E8->glow[0].ended && dword_78B1E8->glow[1].ended) {
                if (modelIsPlaying(prop, 1775)) {
                    if (dword_78B1E8->unk10C > 620.0f && dword_78B1E8->wide[dword_78B1E8->stage] == 1 && dword_78B1E8->unk094 == 1
                        && randomFloat() < 0.3f) {
                        float dx, dz;
                        sub_2980E0();
                        dx = dword_78B1E8->unk0D8.x - dword_78B1E8->unk09C.x;
                        dz = dword_78B1E8->unk0D8.z - dword_78B1E8->unk09C.z;
                        if (dz * dz + dx * dx > 25.0f)
                            SET_STATE(15)
                        else if (!sub_298180(&prop->heading, 30.0f)) {
                            sub_5F460(prop, 1774, 0.0f, 1.0f);
                            SET_STATE(16)
                        } else {
                            sub_5F460(prop, 1774, 0.0f, 1.0f);
                            SET_STATE(13)
                        }
                    } else if (absFloat(dword_78B1E8->unk0E4) > 100.0f || dword_78B1E8->unk104 < 64.0f || dword_78B1E8->unk108 > 131.0f) {
                        dword_78B1E8->unk588 = 4;
                        sub_5F460(prop, 1774, 0.0f, 1.0f);
                    } else
                        sub_5F460(prop, 1775, 0.0f, 1.0f);
                } else if (modelIsPlaying(prop, 1777))
                    sub_5F460(prop, 1775, 0.0f, 1.0f);
                else if (modelIsPlaying(prop, 1774))
                    SET_STATE(dword_78B1E8->unk588)
            } else {
                SET_STATE(19)
                if (modelIsPlaying(prop, 1775) || modelIsPlaying(prop, 1777))
                    sub_5F460(prop, 1774, 0.0f, 1.0f);
            }
        }
        break;
    case 15: {
        int near;
        chr->unkB2C = 0.0f;
        near = sub_298180(&prop->heading, 30.0f);
        prop->unk0C4 = prop->heading;
        dword_78B1E8->arm[0].current = 2;
        dword_78B1E8->arm[0].gun[2].unk20 = 0;
        dword_78B1E8->arm[1].current = 2;
        dword_78B1E8->arm[1].gun[2].unk20 = 0;
        if (sub_59DB0(prop, 1777))
            sub_5F460(prop, 1775, 0.0f, 1.0f);
        else if (sub_59DB0(prop, 1775)) {
            float dx = dword_78B1E8->unk0D8.x - dword_78B1E8->unk09C.x;
            float dz = dword_78B1E8->unk0D8.z - dword_78B1E8->unk09C.z;
            if (dword_78B1E8->unk10C < 620.0f || !dword_78B1E8->wide[dword_78B1E8->stage]) {
                dword_78B1E8->arm[0].current = 0;
                dword_78B1E8->arm[1].current = 0;
                SET_STATE(6)
            } else if (dz * dz + dx * dx < 16.0f)
                sub_5F460(prop, 1774, 0.0f, 1.0f);
            else
                sub_5F460(prop, 1775, 0.0f, 1.0f);
        } else if (sub_59DB0(prop, 1774)) {
            if (near)
                SET_STATE(13)
            else
                SET_STATE(16)
        }
        break;
    }
    case 16:
        chr->unkB2C = 0.0f;
        dword_78B1E8->unk100 = 40.0f;
        dword_78B1E8->arm[0].current = 2;
        dword_78B1E8->arm[1].current = 2;
        if (sub_298180(&prop->heading, 30.0f))
            SET_STATE(13)
        prop->unk0C4 = prop->heading;
        break;
    case 13:
        dword_78B1E8->unk100 = 40.0f;
        dword_78B1E8->arm[0].current = 2;
        dword_78B1E8->arm[1].current = 2;
        dword_78B1E8->arm[0].gun[2].unk20 = 0;
        dword_78B1E8->arm[1].gun[2].unk20 = 0;
        if (sub_61570(prop, 4))
            dword_78B1E8->arm[0].yaw = 1.1f;
        else if (sub_61570(prop, 8))
            dword_78B1E8->arm[1].yaw = 1.1f;
        if (sub_59DD0(prop->obj)) {
            if (!modelIsPlaying(prop, 1784))
                sub_5F460(prop, 1784, 0.0f, 0.6f);
            else {
                SET_STATE(4)
                dword_78B1E8->unk100 = 0.0f;
                dword_78B1E8->arm[0].current = 0;
                dword_78B1E8->arm[1].current = 0;
                dword_78B1E8->arm[0].gun[2].unk20 = 0;
                dword_78B1E8->arm[1].gun[2].unk20 = 0;
            }
        }
        break;
    case 7:
        APPROACH(1.24f, 1.26f)
        APPLY_TURN()
        if (sub_59DD0(prop->obj)) {
            if (dword_78B1E8->glow[0].ended && dword_78B1E8->glow[1].ended) {
                if ((dword_78B1E8->unk108 > 210.0f && absFloat(dword_78B1E8->unk0E8) < 100.0f)
                    || (absFloat(dword_78B1E8->unk0E4) < 60.0f && dword_78B1E8->unk104 > 100.0f))
                    SET_STATE(4)
                else
                    sub_5F460(prop, 1776, 0.0f, 1.0f);
            } else
                SET_STATE(19)
        }
        break;
    case 10:
        APPROACH(1.49f, 1.51f)
        APPLY_TURN()
        if (sub_59DD0(prop->obj))
            SET_STATE(4)
        break;
    case 8:
        chr->unkB2C = 0.0f;
        if (absFloat(dword_78B1E8->unk0E4) > 40.0f) {
            if (dword_78B1E8->unk0E4 > 0.0f) {
                sub_5F460(prop, 1780, 0.0f, 1.2f);
                SET_STATE(9)
            } else {
                sub_5F460(prop, 1781, 0.0f, 1.2f);
                SET_STATE(9)
            }
        } else
            SET_STATE(4)
        break;
    case 9:
        chr->unkB2C = 0.0f;
        APPLY_TURN()
        if (sub_59DD0(prop->obj)) {
            dword_78B1E8->unk590 = modelIsPlaying(prop, 1780) ? 1 : -1;
            SET_STATE(4)
        }
        break;
    case 19:
        chr->unkB2C = 0.0f;
        if (dword_78B1E8->glow[0].ended == 1 && dword_78B1E8->glow[1].ended == 1)
            SET_STATE(4)
        break;
    case 17:
        chr->unkB2C = 0.0f;
        APPLY_TURN()
        if (sub_59DD0(prop->obj)) {
            sub_294B90();
            SET_STATE(4)
        }
        break;
    case 18:
        chr->unkB2C = 0.0f;
        APPLY_TURN()
        if (sub_59DD0(prop->obj)) {
            if (dword_78B1E8->unk5AC)
                chr->target = dword_78B1E8->unk5AC;
            sub_294B90();
            SET_STATE(4)
        }
        break;
    case 20:
        sub_2984B0();
        dword_78B1E8->prop->flags |= 0x40;
        chr->unkB2C = 0.0f;
        dword_78B1E8->arm[0].gun[0].unk20 = 0;
        dword_78B1E8->arm[1].gun[0].unk20 = 0;
        if (sub_59DD0(prop->obj))
            sub_2274C0(2, 0.0f);
        break;
    }
}

void sub_29CCB0(void)
{
    if (dword_78B1E8 && (dword_78B1E8->mode == 1 || dword_78B1E8->mode == 2)) {
        debugNull(1);
        sub_19D70(2);
        sub_2A8FC0(dword_7B0CC0->mtx208);
        sub_19D70(1);
        sub_2A7F30(dword_7B0CC0->mtx208, 2.5f);
        sub_296A50();
        sub_19D70(2);
        sub_2AE400(dword_78B1E8->unk554, &dword_78B1E8->unk574, dword_78B1E8->unk5A0 * (dword_78B1E8->unk580 * 0.016666668f), dword_7B0CC0->mtx208);
        sub_19D70(1);
        if (dword_78B1E8->arm[0].glow.time > 0.0f)
            sub_29CC60(&dword_78B1E8->arm[0].glow);
        if (dword_78B1E8->arm[1].glow.time > 0.0f)
            sub_29CC60(&dword_78B1E8->arm[1].glow);
        if (dword_78B1E8->glow[1].time > 0.0f)
            sub_29CC60(&dword_78B1E8->glow[1]);
        if (dword_78B1E8->glow[0].time > 0.0f)
            sub_29CC60(&dword_78B1E8->glow[0]);
    }
}

}
