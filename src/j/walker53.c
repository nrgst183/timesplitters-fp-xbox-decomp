/* flags: /Ob1 */
/* 0x251AA0 - 0x2561A4, the walking machine of level 53.
   /Ob1: sub_255550 calls sub_253DE0 (25 bytes, one caller); without the flag it is inlined */
#include <string.h>
#include <math.h>
#include "walker53.h"
#include "cpu.h"
#include "effects.h"
#include "game.h"
#include "level.h"
#include "maths.h"
#include "rooms.h"
#include "sound.h"
#include "weapons.h"
#include "actors.h"
#include "physics.h"
#include "shots.h"


extern Recoil unk_75F468[4];
extern WalkerEmitter unk_51B920[10];
extern WalkerJet unk_51B998[2];
extern WalkerGun unk_51B9C8[5];
extern int   unk_51BB44[5];
extern Rect  dword_51BB58[3];
extern ParticleDef dword_75F3E0, dword_75F288;
extern int   dword_51BB88, dword_51BB8C;    /* model of the piece that is thrown out, and an argument for its body */

extern EmitterDef unk_75F310, unk_75F4D8;

/* the smoke of the walking machine */
void sub_251850(void)
{
    float times[4] = { 0.0f, 0.3f, 0.7f, 1.0f };
    float values[4] = { 0.0f, 1.0f, 1.0f, 0.0f };
    Vec3 scale = { 2.0f, 0.4f, 2.0f };

    emitterDefInit(&unk_75F310, 0, 0, 1, 2.5f, 0x329, 0, 1.0f);
    sub_111680(0x404040FF, 0x101010FF, 0, 1.0f, 0.0f, 0.0f, 0.6f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(1.4f, 2.273f, 3.0f, 0.0f);
    sub_1117F0(0.5f, 0.04958f, 3.0f, 0.1f, 1.0f, 3.0f);
    sub_111960(50.0f);
    sub_111710(times, values, 4);
    particleDefInit(&dword_75F288, (int)&unk_75F310, 0, 0x2201, 4.0f, 3.0f, 0.5f);
    sub_111510(0.0f, 0.0f, 40.0f, 0.0f);
    sub_1114F0(0.0f, 0.0f);
    sub_1114D0(0.0f, 0.0f);

    emitterDefInit(&unk_75F4D8, 0, 0, 1, 2.0f, 0x329, 0, 1.0f);
    sub_111680(0x404040FF, 0x101010FF, 0, 1.0f, 0.0f, 0.0f, 0.8f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(1.4f, 2.273f, 200.0f, 0.0f);
    sub_1117F0(1.5f, 0.04958f, 3.0f, 0.1f, 1.0f, 3.0f);
    sub_111960(30.0f);
    particleDefInit(&dword_75F3E0, (int)&unk_75F4D8, 4, 0x201, 0.0f, 0.0f, 1.0f);
    sub_111510(0.0f, 0.0f, 75.0f, 0.0f);
    particleDefSetScale(&scale);
}

int  sub_253140(void);
void sub_251850(void);
void sub_253430(void);
void sub_253B70(Prop *);
void sub_253840(Prop *, Prop **);
extern Vec3 dword_78B5E0, dword_78B5EC;                     /* place and angles of the wreck, kept at a checkpoint */
void sub_255FD0(Damage *);

static __inline float absFloat(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

static __inline float wrapOne(float x)
{
    return x - (float)floor(x);
}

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

static __inline float wrapDegrees(float x)
{
    float turns = floor((x - -180.0f) * (1.0f / 360.0f));
    return x - (turns * 360.0f);
}

/* the same for an angle that stays where it is */
static __inline void wrapAngle(float *angle)
{
    *angle = *angle - (float)floor((*angle - -180.0f) * (1.0f / 360.0f)) * 360.0f;
}

static __forceinline void vecNormalise(Vec3 *v)
{
    float len2 = (v->x * v->x) + (v->y * v->y) + (v->z * v->z);
    if (len2 > 0.0000001f) {
        float inv = divSqrt(1.0f, len2);
        v->x = inv * v->x;
        v->y = inv * v->y;
        v->z = inv * v->z;
    }
}

static __forceinline float randomFloat(void)
{
    float value = syncRand() * 2.3283064e-10f;
    return value;
}

/* a guess at the original's helper: it keeps the root on the x87 stack while the operands are dropped */
static __inline float squareRoot(float x)
{
    double root = (float)sqrt(x);
    return (float)root;
}

/* position of an attachment point, relative to the model */
#define POINT(prop, n) (((RoomMesh *)(prop)->obj->model + (((n) >> 16) - (prop)->obj->model->numParts))->points[(n) & 0xFFFF].pos)

void sub_251AA0(Prop *prop)
{
    int i;
    memset(&dword_78B560, 0, sizeof(dword_78B560));
    dword_78B560.unk18 = 0;
    dword_78B560.unk48 = 0;
    unk_51B9C8[4].yaw = 0;
    unk_51B998[1].speed = 0.05f;
    unk_51B998[0].speed = 0.05f;
    dword_78B560.home.x = -9.0f;
    dword_78B560.guns = unk_51B9C8;
    dword_78B560.jets = unk_51B998;
    dword_78B560.emitters = unk_51B920;
    dword_78B560.names = unk_51BB44;
    dword_78B560.started = 0;
    dword_78B560.state = 0;
    dword_78B560.stateTime = 0;
    dword_78B560.delay = 0;
    dword_78B560.prevState = 0;
    dword_78B560.swayTime = 0;
    dword_78B560.unk44 = 0;
    dword_78B560.unk4C = 0;
    unk_51B998[1].mode = 0;
    unk_51B998[0].mode = 0;
    dword_78B560.home.y = prop->pos.y;
    dword_78B560.home.z = -3.2f;
    dword_78B560.wreck = 0;
    dword_78B560.unk5C = 0;
    dword_78B560.unk60 = 0;
    for (i = 0; i < 4; i++)
        sub_E1100(&unk_75F468[i]);
}

/* is the position over one of three rectangles */
static __inline int inRect(Vec3 *pos, Rect *r)
{
    float t, x0 = r->x0, x1 = r->x1, z0 = r->y0, z1 = r->y1;
    if (x0 > x1) {
        t = x0;
        x0 = x1;
        x1 = t;
    }
    if (z0 > z1) {
        t = z0;
        z0 = z1;
        z1 = t;
    }
    return pos->x < x1 && pos->x > x0 && pos->z < z1 && pos->z > z0;
}
static int sub_251CD0(Vec3 *pos)
{
    int i;
    for (i = 0; i < 3; i++) {
        if (inRect(pos, &dword_51BB58[i]))
            return 1;
    }
    return 0;
}

static __inline RoomMesh *partMesh(RoomModel *model, int part)
{
    return (RoomMesh *)model + (part - model->numParts);
}

/* the parts of the machine that are still whole glow, five times a second: the colours of their corners get lighter */
void sub_253B70(Prop *prop)
{
    int period = (int)(dword_4E8CEC * 0.2f);
    float glow = (sineOf((float)(dword_7DE318 % period) / (float)period * 6.2831855f) + 1.0f) * 0.5f;
    int red = (int)(glow * 127.0f);
    int green = (int)(glow * 64.0f);
    int part = 0;
    int i, k, count;

    for (i = 0; i < 3; i++) {
        int buffer;

        if (i == 2) {
            if (prop->obj->shownParts & 5)
                continue;
        } else if (prop->obj->shownParts & 2) {
            continue;
        }
        switch (i) {
        case 0:
            part = 17;
            break;
        case 1:
            part = 15;
            break;
        case 2:
            part = 16;
            break;
        }
        sub_96A40(prop->obj, part, 0, 4);
        buffer = sub_968C0(prop->obj, part, 0, 4, 0, 0, &count);
        if (buffer) {
            unsigned int *in = (unsigned int *)partMesh(prop->obj->model, part)->unk00[0][4] + partMesh(prop->obj->model, part)->unk60[0]->first;
            unsigned int *out = (unsigned int *)buffer;

            for (k = 0; k < count; k++) {
                unsigned int colour = *in++;
                unsigned int x = colour & 0xFF;
                unsigned int y = (colour >> 8) & 0xFF;
                unsigned int z = (colour >> 16) & 0xFF;
                unsigned int r = x + red > 127 ? 127 : x + red;
                unsigned int g = y + green > 127 ? 127 : y + green;
                unsigned int b = z + green > 127 ? 127 : z + green;

                *out++ = (((b << 8) | g) << 8) | (colour & 0xFF000000) | r;
            }
        }
    }
}

static int sub_253DE0(void)
{
    if (!dword_78B560.target)
        return 0;
    return sub_251CD0(&dword_78B560.target->pos) != 0;
}

/* may a gun fire: it points within 2 degrees of the angle and has a target in reach(?) */
int sub_251D40(float yaw, WalkerGun *gun)
{
    if (absFloat(gun->yaw - yaw) < 2.0f && dword_78B560.unk4C > 0)
        return 1;
    return 0;
}

/* the same for one that is less exact: 15 degrees */
int sub_251D90(float yaw, WalkerGun *gun)
{
    if (absFloat(gun->yaw - yaw) < 15.0f)
        return 1;
    return 0;
}

/* aim at the first remaining prop near the player, or at the player */
void sub_251DD0(WalkerGun *gun)
{
    int i;
    for (i = 0; i < 5; i++) {
        Prop *p = propFindByName(dword_78B560.names[i]);
        if (p) {
            int broken = 0;
            if (p == propFindByName('TCV5') && (p->obj->shownParts & 2))
                broken = 1;
            if (p == propFindByName('TCV6') && (p->obj->shownParts & 2))
                broken = 1;
            if (p == propFindByName('TCV7') && (p->obj->shownParts & 2))
                broken = 1;
            if (!broken) {
                float dz = p->pos.z - dword_78B560.target->pos.z;
                float dx = p->pos.x - dword_78B560.target->pos.x;
                if ((float)sqrt(dx * dx + dz * dz) < 5.0f) {
                    gun->target.x = p->pos.x;
                    gun->target.y = p->pos.y;
                    gun->target.z = p->pos.z;
                    goto done;
                }
            }
        }
    }
    if (dword_78B560.target) {
        Chr *c = dword_78B560.target->chr;
        gun->target.x = c->unkBB4.x;
        gun->target.y = c->unkBB4.y;
        gun->target.z = c->unkBB4.z;
    }
done:
    dword_78B560.unk4C--;
    if (dword_78B560.unk4C < 0)
        dword_78B560.unk4C = 0;
}

/* aim at the target: the eyes of a player, what another character aims at */
void sub_251EF0(WalkerGun *gun)
{
    if (dword_78B560.target) {
        Chr *chr = dword_78B560.target->chr;

        if (chr && chr->index < g_numPlayers) {
            gun->target.x = g_players[chr->index].unk0B4.x;
            gun->target.y = g_players[chr->index].unk0B4.y;
            gun->target.z = g_players[chr->index].unk0B4.z;
        } else {
            gun->target.x = chr->unkBB4.x;
            gun->target.y = chr->unkBB4.y;
            gun->target.z = chr->unkBB4.z;
        }
    }
}

/* turn a gun towards the given angles */
void sub_251F80(Prop *prop, WalkerGun *gun, float yaw, float pitch, int left)
{
    float old = gun->yaw;
    float tick = (60.0f / dword_4E8CEC) * dword_4E794C;
    float step = tick * 0.4f;
    Vec3 *pos;
    pitch = MAX(-5.0f, MIN(15.0f, pitch));
    approachValue(&gun->pitch, pitch, tick * 0.5f);
    if (!(absFloat(yaw - gun->yaw) < step))
        gun->yaw += left ? 0.0f - step : step;
    else
        gun->yaw = yaw;
    pos = sub_A5A60(prop);
    pos->y += 1.0f;
    sub_468A0(&prop->sound228, pos, 518, absFloat(old - gun->yaw) / step, 50.0f, 1.0f, 0);
    gun->yaw = (wrapDegrees(gun->yaw));
    dword_78B560.unk44++;
    if (absFloat(yaw - gun->yaw) < 5.0f)
        gun->timer += dword_4E7944;
}

static __inline float clamped(float x, float lo, float hi)
{
    return MAX(lo, MIN(hi, x));
}

/* turn the gun on top: by at most a degree in a tick of a 60th, and within its limits */
void sub_252150(Prop *prop, WalkerGun *gun, float yaw, float pitch, int left)
{
    float step = (60.0f / dword_4E8CEC) * dword_4E794C;

    pitch = MAX(-10.0f, MIN(15.0f, pitch));
    approachValue(&gun->pitch, pitch, step * 0.5f);
    if (!(absFloat(yaw - gun->yaw) < step))
        gun->yaw += left ? 0.0f - step : step;
    else
        gun->yaw = yaw;
    gun->yaw = clamped(gun->yaw, gun->least, gun->most);
    gun->yaw = wrapDegrees(gun->yaw);
    gun->timer += dword_4E7944;
}

static __inline Vec3 *partPoint(struct ObjModel *model, int n)
{
    return &((RoomMesh *)model + ((n >> 16) - model->numParts))->points[n & 0xFFFF].pos;
}

/* aim one gun */
static void sub_2522B0(int i, Prop *prop)
{
    WalkerGun *gun = &dword_78B560.guns[i];
    Vec3 dir, pos, d;
    float m[16], r[16];
    float yaw, pitch;
    dir.x = 0.0f;
    dir.y = 0.0f;
    dir.z = 1.0f;
    if (i != 4)
        gun->aim(gun);
    matFromEuler(m, gun->pitch * 0.017453292f, (prop->heading + gun->yaw) * 0.017453292f, 0.0f);
    matTransformPoint(m, &dir);
    pos.x = POINT(prop, gun->point).x;
    pos.y = POINT(prop, gun->point).y;
    pos.z = POINT(prop, gun->point).z;
    sub_153550(m, prop->pos.x, prop->pos.y, prop->pos.z);
    sub_153440(r, prop->heading * 0.017453292f);
    sub_153650(m, r);
    matTransformPoint(m, &pos);
    if (i != 4)
        pos.y += 0.7f;
    d.x = gun->target.x - pos.x;
    d.y = gun->target.y - pos.y;
    d.z = gun->target.z - pos.z;
    vecNormalise(&d);
    vecNormalise(&dir);
    pitch = (float)atan2(d.y, (float)sqrt(d.z * d.z + d.x * d.x)) * 57.295776f;
    yaw = (float)atan2(d.x, d.z) * 57.295776f - prop->heading + 180.0f;
    yaw = wrapDegrees(yaw);
    gun->turn(prop, gun, yaw, pitch, d.z * dir.x - d.x * dir.z < 0.0f);
}

/* choose the player who is furthest from the front */
/* NONMATCHING: two stores come after the stack adjustment; nothing else differs. difftest INCOMPLETE (seeds 1, 77, 5303: 31, 9 and 11 runs the same, none different, instruction limit).
   On 200 made-up sets of players (97% of the code run) it is the same; 35 of 39 planted mistakes were seen */
void sub_252620(Prop *prop)
{
    float best = 0.0f;
    Vec3 dir;
    int i;
    dir.x = sineOf(prop->heading * 0.017453292f) * 5.0f;
    dir.y = 0.0f;
    dir.z = cosineOf(prop->heading * 0.017453292f) * 5.0f;
    vecNormalise(&dir);
    dword_78B560.target = 0;
    for (i = 0; i < g_numPlayers; i++) {
        Prop *p = g_players[i].prop;
        if (p->health > 0.0f) {
            Vec3 d;
            float angle;
            d.x = prop->pos.x - p->pos.x;
            d.y = prop->pos.y - p->pos.y;
            d.z = prop->pos.z - p->pos.z;
            vecNormalise(&d);
            angle = d.x * dir.x + d.z * dir.z;
            angle = (float)acos(MAX(-1.0f, MIN(1.0f, angle))) * 57.295776f;
            angle = wrapDegrees(angle);
            if (absFloat(angle) > absFloat(best) || !dword_78B560.target) {
                best = angle;
                dword_78B560.target = p;
                dword_78B560.targetAngle = angle;
            }
        }
    }
}

/* turn a part of the model about one of its points */
static void sub_2528B0(Prop *prop, int part, int point, float pitch, float yaw, float roll)
{
    float m[16];
    Vec3 *v = &POINT(prop, point);
    sub_153550(m, v->x, v->y, v->z);
    sub_153650(prop->obj->mtx + part * 16, m);
    matFromEuler(m, pitch, yaw, roll);
    sub_153650(prop->obj->mtx + part * 16, m);
    sub_153550(m, 0.0f - v->x, 0.0f - v->y, 0.0f - v->z);
    sub_153650(prop->obj->mtx + part * 16, m);
}

static void sub_252990(WalkerJet *jet)
{
    float old = jet->speed;
    float d;
    switch (jet->mode) {
    case 0:
        if (jet->speed > 0.0f || jet->speed < 0.0f)
            jet->speed = 0.0f;
        dword_78B560.emitters[jet->emitterB].target = 0.0f;
        dword_78B560.emitters[jet->emitterA].target = 0.0f;
        break;
    case 1:
        if (jet->speed < 0.0f)
            jet->speed = 0.0005f;
        else if (jet->speed < 0.05f) {
            jet->speed += 0.0005f;
            if (jet->speed > 0.05f)
                jet->speed = 0.05f;
        }
        break;
    case 2:
        if (jet->speed > 0.0f)
            jet->speed = -0.0005f;
        else if (jet->speed > -0.05f) {
            jet->speed -= 0.0005f;
            if (jet->speed < -0.05f)
                jet->speed = -0.05f;
        }
        break;
    }
    d = jet->speed - old;
    if (!(absFloat(d) < 0.00005f)) {
        dword_78B560.emitters[jet->emitterB].target = 1.0f;
        dword_78B560.emitters[jet->emitterA].target = 1.0f;
    }
    dword_78B560.unk14 += d * 100.0f;
    if (dword_78B560.unk14 > 1.5f)
        dword_78B560.unk14 = 1.5f;
    else if (dword_78B560.unk14 < -1.5f)
        dword_78B560.unk14 = -1.5f;
}

/* drive: the difference of the two speeds turns it, the sum moves it */
static void sub_252B10(Prop *prop)
{
    WalkerJet *a = &dword_78B560.jets[0], *b = &dword_78B560.jets[1];
    float volume;
    if (dword_78B560.unk1C > 0.0f) {
        dword_78B560.unk1C *= 0.9f;
        if (absFloat(dword_78B560.unk1C) < 0.0005f)
            dword_78B560.unk1C = 0.0f;
    }
    sub_252990(a);
    sub_252990(b);
    volume = (absFloat(a->speed) + absFloat(b->speed)) * 10.0f;
    sub_468A0(&prop->sound22C, sub_A5A60(prop), 418, volume * 1.5f, 50.0f, (volume + 1.0f) * 0.5f, 1);
    if (!(absFloat(a->speed) < 0.0005f) || !(absFloat(b->speed) < 0.0005f)) {
        float sum = b->speed + a->speed;
        float turn = 90.0f - (float)acos((b->speed - a->speed) * (1.0f / 9.0f)) * 57.295776f;
        prop->heading += turn + turn;
        prop->pos.x += sineOf((prop->heading + 180.0f) * 0.017453292f) * sum * 0.5f;
        prop->pos.z += cosineOf((prop->heading + 180.0f) * 0.017453292f) * sum * 0.5f;
    }
    a->angle = wrapOne(dword_4E794C * a->speed + a->angle);
    b->angle = wrapOne(dword_4E794C * b->speed + b->angle);
    if (prop->heading > 180.0f)
        prop->heading -= 360.0f;
    else if (prop->heading < -180.0f)
        prop->heading += 360.0f;
}

static void sub_252DB0(Prop *prop)
{
    int i;
    float m[16];
    for (i = 0; i < 5; i++) {
        WalkerGun *gun = &dword_78B560.guns[i];
        sub_2528B0(prop, gun->part, gun->point, 0.0f, gun->yaw * 0.017453292f, 0.0f);
        sub_2528B0(prop, gun->part2, gun->point, 0.0f, gun->yaw * 0.017453292f, 0.0f);
        sub_2528B0(prop, gun->part2, gun->point2, gun->pitch * 0.017453292f, 0.0f, 0.0f);
        if (i == 4) {
            sub_153550(m, 0.0f, 0.0f, dword_78B560.unk1C);
            sub_153650(prop->obj->mtx + 6 * 16, m);
            sub_2528B0(prop, 5, gun->point, 0.0f, gun->yaw * 0.017453292f, 0.0f);
            sub_2528B0(prop, 5, gun->point2, gun->pitch * 0.017453292f, 0.0f, 0.0f);
        }
    }
}

static void sub_252ED0(Prop *prop)
{
    float m[16], r[16];
    int i;
    Vec3 *v = &((RoomMesh *)prop->obj->model + (3 - prop->obj->model->numParts))->points->pos;
    sub_153550(m, v->x, v->y, v->z);
    sub_1533E0(r, dword_78B560.unk18 * 0.017453292f);
    sub_153650(m, r);
    sub_153550(r, 0.0f - v->x, 0.0f - v->y, 0.0f - v->z);
    sub_153650(m, r);
    sub_153650(prop->obj->mtx + 15 * 16, m);
    sub_153650(prop->obj->mtx + 17 * 16, m);
    sub_153650(prop->obj->mtx + 5 * 16, m);
    for (i = 0; i < 5; i++) {
        WalkerGun *gun = &dword_78B560.guns[i];
        sub_153650(prop->obj->mtx + gun->part * 16, m);
        sub_153650(prop->obj->mtx + gun->part2 * 16, m);
    }
}

static void sub_253020(void)
{
    float speed = MAX(dword_78B560.jets[0].speed, dword_78B560.jets[1].speed);
    dword_78B560.unk14 *= 0.99f;
    dword_78B560.unk14 += ((cosineOf((dword_78B560.swayTime + 1) * 0.10471976f) - cosineOf(dword_78B560.swayTime * 0.10471976f)) * speed) * 30.0f;
    dword_78B560.swayTime++;
    if (absFloat(dword_78B560.unk18 - dword_78B560.unk14) < 0.6f)
        dword_78B560.unk18 = dword_78B560.unk14;
    else if (dword_78B560.unk14 > dword_78B560.unk18)
        dword_78B560.unk18 += 0.5f;
    else
        dword_78B560.unk18 -= 0.5f;
}

/* a piece of the wreck explodes after a while */
void sub_2531B0(Prop *prop)
{
    Vec3 pos, dir;
    prop->timer -= (1.0f / dword_4E8CEC) * dword_4E794C;
    if (prop->timer <= 0.0f) {
        dir.x = 0.0f;
        dir.y = 1.0f;
        dir.z = 0.0f;
        pos.x = prop->centre.x + prop->pos.x;
        pos.y = prop->centre.y + prop->pos.y;
        pos.z = prop->centre.z + prop->pos.z;
        sub_AE8E0(0, &pos, &dir, syncRand() % 6 + 8, prop->unk218);
        sub_EFBD0(18, 23, &pos, &dir, 0, 0, 0.0f, 1);
        pos.y -= 1.0f;
        sub_EFBD0(22, 23, &pos, &dir, 0, 0, 0.4f, 1);
        propFree(prop);
    }
}

/* the objective of the machine: 0 at the start, 1 from a checkpoint, 2 a checkpoint is saved, 3 each tick */
void sub_2532D0(Objective *objective, int event)
{
    switch (event) {
    case 0:
        dword_78B560.started = 0;
        dword_78B560.state = 0;
        dword_78B560.stateTime = 0;
        dword_78B560.delay = 0;
        dword_78B560.prevState = 0;
        break;
    case 1:
        if (objective->unk0A) {
            dword_78B560.state = 10;
            dword_78B560.delay = 0;
            dword_78B560.unk60 = 0;
            dword_7B0C7C->target = 0;
        }
        break;
    case 2:
        if (dword_78B560.state == 10 && dword_78B560.wreck) {
            objective->unk0A = 1;
            dword_78B5E0.x = dword_78B560.wreck->pos.x;
            dword_78B5E0.y = dword_78B560.wreck->pos.y;
            dword_78B5E0.z = dword_78B560.wreck->pos.z;
            dword_78B5EC.x = dword_78B560.wreck->unk0C0;
            dword_78B5EC.y = dword_78B560.wreck->heading;
            dword_78B5EC.z = dword_78B560.wreck->unk0C8;
        }
        break;
    case 3:
        if (dword_78B560.state == 10)
            sub_2274C0(dword_78CED0, 0.0f);
        break;
    }
}

static void sub_2533F0(Vec3 *pos)
{
    Vec3 dir;
    dir.x = 0.0f;
    dir.y = 1.0f;
    dir.z = 0.0f;
    sub_EFBD0(28, 0, pos, &dir, 0, 0, 0.0f, 1);
}

static void sub_2534B0(void)
{
    Vec3 dir, pos;
    pos.x = -1.51f;
    pos.y = 0.4f;
    pos.z = 15.14f;
    dir.x = 0.0f;
    dir.y = 1.0f;
    dir.z = 0.0f;
    sub_111AE0(0, &dword_75F3E0, 0, &pos, &dir);
    sub_EFBD0(19, 0, &pos, &dir, 0, 0, 0.0f, 1);
}

static void sub_253530(void)
{
    Vec3 dir, pos;
    pos.x = -0.81f;
    pos.y = 0.4f;
    pos.z = 1.98f;
    dir.x = 0.0f;
    dir.y = 1.0f;
    dir.z = 0.0f;
    sub_111AE0(0, &dword_75F3E0, 0, &pos, &dir);
    sub_EFBD0(19, 0, &pos, &dir, 0, 0, 0.0f, 1);
}

static void sub_2535B0(void)
{
    Vec3 dir, pos;
    pos.x = -10.2f;
    pos.y = -0.85f;
    pos.z = 17.11f;
    dir.x = 0.0f;
    dir.y = 1.0f;
    dir.z = 0.0f;
    sub_111AE0(0, &dword_75F3E0, 0, &pos, &dir);
    sub_EFBD0(19, 0, &pos, &dir, 0, 0, 0.0f, 1);
}

/* damage to the props around the machine */
void sub_253630(Damage *hit)
{
    Prop *p = hit->target;
    Vec3 pos;
    if (hit->type == 23 && hit->amount > 2.0f) {
        if (p == propFindByName('TCV4')) {
            Prop *q = propFindByName('TCV1');
            if (q) {
                pos.x = q->centre.x + q->pos.x;
                pos.y = q->centre.y + q->pos.y;
                pos.z = q->centre.z + q->pos.z;
                propFree(q);
                sub_2533F0(&pos);
                sub_1129B0(q);
            }
            sub_253430();
            propFree(p);
        } else if (p == propFindByName('TCV1') || p == propFindByName('TCV2') || p == propFindByName('TCV3')) {
            pos.x = p->centre.x + p->pos.x;
            pos.y = p->centre.y + p->pos.y;
            pos.z = p->centre.z + p->pos.z;
            sub_2533F0(&pos);
            propFree(p);
        } else if (p == propFindByName('TCV5')) {
            if (!(p->obj->shownParts & 2)) {
                p->obj->shownParts |= 2;
                p->obj->shownParts &= ~1;
                sub_2534B0();
                sub_1129B0(p);
            }
        } else if (p == propFindByName('TCV6')) {
            if (!(p->obj->shownParts & 2)) {
                p->obj->shownParts |= 2;
                p->obj->shownParts &= ~1;
                sub_253530();
                sub_1129B0(p);
            }
        } else if (p == propFindByName('TCV7')) {
            if (!(p->obj->shownParts & 2)) {
                p->obj->shownParts |= 2;
                p->obj->shownParts &= ~1;
                sub_2535B0();
                sub_1129B0(p);
            }
        }
    }
}

static __inline float dot2(float ax, float az, float bx, float bz)
{
    return ax * bx + az * bz;
}

/* somebody touches the machine: a jet that works on his side burns him, less when he stands to the side of it */
void sub_253840(Prop *prop, Prop **toucher)
{
    Prop *other = *toucher;
    int left = dword_78B560.jets[1].mode;
    int right = dword_78B560.jets[0].mode;
    Vec3 dir, d;
    float angle, amount;
    int side = 0;
    Damage hit;

    dir.x = sineOf(prop->heading * 0.017453292f) * 5.0f;
    dir.y = 0.0f;
    dir.z = cosineOf(prop->heading * 0.017453292f) * 5.0f;
    vecNormalise(&dir);
    d.x = prop->pos.x - other->pos.x;
    d.y = prop->pos.y - other->pos.y;
    d.z = prop->pos.z - other->pos.z;
    vecNormalise(&d);
    angle = dot2(d.x, d.z, dir.x, dir.z);
    angle = (float)acos(MAX(-1.0f, MIN(1.0f, angle))) * 57.295776f;
    angle = wrapDegrees(angle);
    if (d.x * dir.z - d.z * dir.x > 0.0f)
        side = 1;
    if (angle < 45.0f) {
        if (side) {
            if (right == 1)
                amount = 1.0f;
            else
                return;
        } else {
            if (left == 1)
                amount = 1.0f;
            else
                return;
        }
    } else if (angle < 90.0f) {
        if (side) {
            if (right == 2)
                amount = 0.7f;
            else
                return;
        } else {
            if (left == 2)
                amount = 0.7f;
            else
                return;
        }
    } else if (angle < 135.0f) {
        if (side) {
            if (left == 2)
                amount = 0.7f;
            else
                return;
        } else {
            if (right == 2)
                amount = 0.7f;
            else
                return;
        }
    } else {
        if (side) {
            if (right == 2)
                amount = 1.0f;
            else
                return;
        } else {
            if (left == 2)
                amount = 1.0f;
            else
                return;
        }
    }
    sub_B91F0(&hit);
    hit.unk48 = 0;
    hit.unk24 = 0;
    hit.attacker = prop;
    hit.target = other;
    hit.position = 0;
    hit.direction = 0;
    hit.type = 36;
    hit.unk34 = 0.0f;
    hit.unk4C = 0.85f;
    hit.unk50 = 4.0f;
    hit.amount = amount;
    sub_BB6C0(&hit);
}

void sub_253D60(Prop *prop)
{
    int i;
    sub_153200(prop->obj->mtx, prop->obj->model->numMatrices);
    sub_252ED0(prop);
    for (i = 0; i < 2; i++) {
        WalkerJet *jet = &dword_78B560.jets[i];
        void *m = sub_151640();
        sub_153550(m, 0.0f, jet->angle, 0.0f);
        objSetPartAnim(prop->obj, jet->part, m);
    }
    sub_252DB0(prop);
    prop->flags |= 0x200000;
}

static void sub_253E00(Prop *prop)
{
    int i;
    for (i = 0; i < 10; i++) {
        WalkerEmitter *e = &dword_78B560.emitters[i];
        sub_10EB90(e->index < prop->numEmitters ? prop->emitters[e->index] : dword_7AD288, e->level);
        if (i < 8) {
            if (i == 0 || i == 1)
                e->level = e->target;
            else if (absFloat(e->target - e->level) < 0.05f) {
                float t = e->target;
                if (e->target > 0.5f)
                    e->target *= 0.3f;
                else
                    e->target *= 2.0f;
                e->level = t;
            } else if (e->target > e->level)
                e->level += 0.01f;
            else
                e->level -= 0.01f;
        }
    }
}

void sub_253F10(Prop *prop, Vec3 *pos, Vec3 *dir)
{
    SoundRequest s;
    sub_45390(&s);
    s.volume = 2.0f;
    s.hasPos = 1;
    s.id = 3143;
    s.pos.x = pos->x;
    s.pos.y = pos->y;
    s.pos.z = pos->z;
    sub_45820(&s);
    sub_EA9C0(8, pos, dir, 1.0f, prop, 0, 6, 0, prop->roomNum, 0x10000E, 2, 0.1f);
    dword_78B560.unk14 = 1.5f;
    dword_78B560.unk1C = 1.2f;
}

static __inline void playSoundAt(int id, Vec3 *pos)
{
    SoundRequest s;
    sub_45390(&s);
    s.hasPos = 1;
    s.id = id;
    s.pos.x = pos->x;
    s.pos.y = pos->y;
    s.pos.z = pos->z;
    sub_45820(&s);
}

void sub_253FC0(Prop *prop, Vec3 *pos, Vec3 *dir, int gun)
{
    Vec3 kick;
    sub_E12D0(&unk_75F468[gun], 0.015f, 0.005f, &kick);
    dir->x += kick.x;
    dir->y += kick.y;
    dir->z += kick.z;
    playSoundAt(517, &prop->pos);
    sub_DFEC0(0, 0, 1.5f, -1, pos, dir, -1);
    sub_EA9C0(4, pos, dir, 1.0f, prop, 0, 6, 0, prop->roomNum, 388, 22, 0.1f);
}

#define SECONDS(n) (dword_4E8CEC * (n))     /* a guess, as in a/account.cpp: without its brackets heading and yaw are added the other way round */

/* fire one gun if it has been on target long enough. A guess that this was a function of its own: the original reads gun->point once and splits it
   three times (0x25420A to 0x25428A); this compiler does that only when gun is a parameter */
static __forceinline int fireGun(Prop *prop, WalkerGun *gun, int i)
{
    float wait = 0.0f, yaw;
    Vec3 pos, d;
    Vec3 *p0, *p1, *p2, *p3;
    float m[16], r[16];
    switch (gun->kind) {
    case 0:
        wait = SECONDS(0.05f);
        break;
    case 1:
        wait = SECONDS(2.0f);
        break;
    }
    if (gun->timer > wait) {
        Vec3 dir, muzzle;

        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = -1.0f;
        muzzle.x = 0.0f;
        muzzle.y = 0.0f;
        muzzle.z = 0.0f;
        p3 = partPoint(prop->obj->model, gun->muzzle);
        p2 = partPoint(prop->obj->model, gun->point2);
        p1 = partPoint(prop->obj->model, gun->point);
        p0 = partPoint(prop->obj->model, 3 << 16);
        matFromEuler(m, gun->pitch * 0.017453292f, (gun->yaw + prop->heading) * 0.017453292f, 0.0f);
        matTransformPoint(m, &dir);
        pos.x = partPoint(prop->obj->model, gun->point)->x;
        pos.y = partPoint(prop->obj->model, gun->point)->y;
        pos.z = partPoint(prop->obj->model, gun->point)->z;
        sub_153550(m, prop->pos.x, prop->pos.y, prop->pos.z);
        sub_153440(r, prop->heading * 0.017453292f);
        sub_153650(m, r);
        matTransformPoint(m, &pos);
        d.x = gun->target.x - pos.x;
        d.y = gun->target.y - pos.y;
        d.z = gun->target.z - pos.z;
        vecNormalise(&d);
        vecNormalise(&dir);
        yaw = (float)atan2(d.x, d.z) * 57.295776f - prop->heading + 180.0f;
        wrapAngle(&yaw);
        if (!gun->ready(yaw, gun))
            return 0;
        muzzle.x = p3->x - p2->x;
        muzzle.y = p3->y - p2->y;
        muzzle.z = p3->z - p2->z;
        pos.x = p1->x - p0->x;
        pos.y = p1->y - p0->y;
        pos.z = p1->z - p0->z;
        d.x = p2->x - p1->x;
        d.y = p2->y - p1->y;
        d.z = p2->z - p1->z;
        sub_153550(m, d.x, d.y, d.z);
        sub_1533E0(r, gun->pitch * 0.017453292f);
        sub_153650(m, r);
        matTransformPoint(m, &muzzle);
        sub_153550(m, pos.x, pos.y, pos.z);
        sub_153440(r, gun->yaw * 0.017453292f);
        sub_153650(m, r);
        matTransformPoint(m, &muzzle);
        sub_153550(m, p0->x, p0->y, p0->z);
        sub_1533E0(r, dword_78B560.unk18 * 0.017453292f);
        sub_153650(m, r);
        matTransformPoint(m, &muzzle);
        sub_153550(m, prop->pos.x, prop->pos.y, prop->pos.z);
        sub_153440(r, prop->heading * 0.017453292f);
        sub_153650(m, r);
        matTransformPoint(m, &muzzle);
        gun->fire(prop, &muzzle, &dir, i);
        gun->timer = 0;
        return 1;
    }
    return 0;
}

/* NONMATCHING: one instruction: d.x is loaded for the call at 0x2544D5, behind the load of p2->y; ours loads it in front.
   difftest: INCOMPLETE with seeds 1, 77 and 5303 (7% executed, nothing different): gun->ready and gun->fire go to made-up addresses. With real
   functions there that return 1, then 0, all 2,160 runs of the three seeds are the same */
static int sub_2540B0(Prop *prop, int i)
{
    return fireGun(prop, &dword_78B560.guns[i], i);
}

/* choose where to go */
static void sub_254690(Prop *prop)
{
    int tries;
    float best, bestAngle, angle, dist;
    Vec3 centre, pos;
    if (dword_78B560.state == 6) {
        dword_78B560.home.x = dword_78B560.target->pos.x;
        dword_78B560.home.y = dword_78B560.target->pos.y;
        dword_78B560.home.z = dword_78B560.target->pos.z;
    } else if (dword_78B560.state == 8) {
        dword_78B560.home.x = -9.7f;
        dword_78B560.home.y = -0.17f;
        dword_78B560.home.z = 4.3f;
    } else if (dword_78B560.state == 7) {
        pos.x = dword_78B560.guns[4].target.x;
        pos.y = 0.17f;
        pos.z = dword_78B560.guns[4].target.z - 25.0f;
        dword_78B560.home.x = pos.x;
        dword_78B560.home.y = pos.y;
        dword_78B560.home.z = pos.z;
    } else if (dword_78B560.target) {
        tries = 0;
        bestAngle = 0.0f;
        best = 0.0f;
        centre.x = dword_78B560.target->pos.x;
        centre.z = dword_78B560.target->pos.z;
        centre.x = MAX(-19.1f, MIN(-5.0f, centre.x));
        centre.z = MAX(-10.0f, MIN(13.0f, centre.z));
        do {
            if (tries >= 10)
                break;
            angle = randomFloat() * 6.2831855f;
            pos.x = (float)sin(angle) * 15.0f + centre.x;
            pos.y = prop->pos.y;
            pos.z = (float)cos(angle) * 15.0f + centre.z;
            if (sub_251CD0(&pos)) {
                float dz = pos.z - prop->pos.z;
                float dx = pos.x - prop->pos.x;
                dist = squareRoot(dx * dx + dz * dz);
                if (dist > best) {
                    best = dist;
                    bestAngle = angle;
                }
                tries++;
            }
        } while (best < 10.0f);
        pos.x = (float)sin(bestAngle) * 15.0f + centre.x;
        pos.y = prop->pos.y;
        pos.z = (float)cos(bestAngle) * 15.0f + centre.z;
        dword_78B560.home.x = pos.x;
        dword_78B560.home.y = pos.y;
        dword_78B560.home.z = pos.z;
    }
}

/* steer towards the chosen place */
static void sub_2548F0(Prop *prop)
{
    float dx, dz, angle;
    Vec3 dir, d;
    int back, ahead, behind;
    if (!dword_78B560.moving) {
stop:
        dword_78B560.jets[0].mode = 0;
        dword_78B560.jets[1].mode = 0;
        return;
    }
    dz = prop->pos.z - dword_78B560.home.z;
    dx = prop->pos.x - dword_78B560.home.x;
    if ((dx * dx) + (dz * dz) < 4.0f) {
        if (dword_78B560.state == 7) {
            if (!(absFloat(90.0f - prop->heading) < 10.0f)) {
                if (cosineOf(prop->heading * 0.017453292f) > 0.0f) {
                    dword_78B560.jets[0].mode = 2;
                    dword_78B560.jets[1].mode = 1;
                } else {
                    dword_78B560.jets[0].mode = 1;
                    dword_78B560.jets[1].mode = 2;
                }
                return;
            }
            goto stop;
        }
        dword_78B560.jets[0].mode = 0;
        dword_78B560.jets[1].mode = 0;
        sub_254690(prop);
        return;
    }
    back = dword_78B560.state == 8;
    ahead = back ? 2 : 1;
    behind = back ? 1 : 2;
    dir.x = sineOf(prop->heading * 0.017453292f) * 5.0f;
    dir.y = 0.0f;
    dir.z = cosineOf(prop->heading * 0.017453292f) * 5.0f;
    vecNormalise(&dir);
    d.x = prop->pos.x - dword_78B560.home.x;
    d.y = prop->pos.y - dword_78B560.home.y;
    d.z = prop->pos.z - dword_78B560.home.z;
    vecNormalise(&d);
    angle = d.x * dir.x + d.z * dir.z;
    angle = absFloat((float)acos(MAX(-1.0f, MIN(1.0f, angle))) * 57.295776f);
    if (!back ? angle > 45.0f : angle < 135.0f) {
        if (d.x * dir.z - d.z * dir.x > 0.0f) {
            dword_78B560.jets[0].mode = behind;
            dword_78B560.jets[1].mode = ahead;
        } else {
            dword_78B560.jets[0].mode = ahead;
            dword_78B560.jets[1].mode = behind;
        }
    } else if (!back ? angle > 30.0f : angle < 150.0f) {
        if (d.x * dir.z - d.z * dir.x > 0.0f) {
            dword_78B560.jets[0].mode = 0;
            dword_78B560.jets[1].mode = ahead;
        } else {
            dword_78B560.jets[0].mode = ahead;
            dword_78B560.jets[1].mode = 0;
        }
    } else {
        dword_78B560.jets[0].mode = ahead;
        dword_78B560.jets[1].mode = ahead;
    }
}

static void sub_255320(Prop *prop)
{
    int i;
    if (!dword_78B560.delay) {
        for (i = 0; i < 4; i++)
            sub_2522B0(i, prop);
        dword_78B560.unk60 += dword_4E7944;
        if (dword_78B560.unk60 > 0)
            for (i = 0; i < 4; i++)
                sub_2540B0(prop, i);
        if (dword_78B560.unk60 > dword_4E8CEC)
            dword_78B560.unk60 = -(dword_4E8CEC / 2);
    }
}

/* on a change of state */
static void sub_255390(Prop *prop)
{
    WalkerGun *gun;
    if (dword_78B560.prevState != dword_78B560.state) {
        switch (dword_78B560.state) {
        case 7: {
            float x, y, z;
            int i;
            if (dword_78B560.target->pos.x > -10.0f) {
                x = -5.3f;
                y = -1.4f;
                z = 19.9f;
            } else {
                x = -13.0f;
                y = -2.2f;
                z = 25.0f;
            }
            for (i = 0; i < 5; i++) {
                dword_78B560.guns[i].target.x = x;
                dword_78B560.guns[i].target.y = y;
                dword_78B560.guns[i].target.z = z;
            }
            dword_78B560.guns[4].timer = 100;
            sub_254690(prop);
            dword_78B560.moving = 1;
            break;
        }
        case 8:
            sub_254690(prop);
        case 1:
        case 2:
        case 3:
        case 6:
            dword_78B560.moving = 1;
            break;
        case 4:
            gun = &dword_78B560.guns[4];
            gun->aim(gun);
            if (!dword_78B560.unk4C)
                dword_78B560.unk4C = 1;
        case 5:
        case 9:
        case 10:
            dword_78B560.moving = 0;
            break;
        }
        dword_78B560.prevState = dword_78B560.state;
        dword_78B560.stateTime = 0;
    }
}

static __inline void setState(int state, int delay, int unk60)
{
    dword_78B560.state = state;
    dword_78B560.delay = delay;
    dword_78B560.unk60 = unk60;
}

/* the machine has reached the place it was going to */
#define AT_HOME(p) (((p)->pos.x - dword_78B560.home.x) * ((p)->pos.x - dword_78B560.home.x) \
    + ((p)->pos.z - dword_78B560.home.z) * ((p)->pos.z - dword_78B560.home.z) < 4.0f)

void sub_255550(Prop *prop, int unused)
{
    int i, keepSound = 0;
    int time, part;
    if (dword_78B560.state == 10)
        return;
    if (!dword_78B560.started) {
        if (!sub_253140())
            return;
        prop->flags |= 1;
        dword_78B560.started = 1;
        setState(1, 0, 0);
        dword_7B0C7C->target = prop;
        sub_462B0(3);
    }
    if (dword_78B560.state == 9)
        sub_253B70(prop);
    if (!dword_4E7944)
        return;
    for (i = 0; i < 4; i++)
        sub_E1200(&unk_75F468[i], 2.0f);
    sub_252620(prop);
    if (dword_78B560.unk5C > 0)
        dword_78B560.unk5C = dword_78B560.unk5C - dword_4E7944 < 0 ? 0 : dword_78B560.unk5C - dword_4E7944;
    if (dword_78B560.delay > 0)
        dword_78B560.delay = dword_78B560.delay - dword_4E7944 < 0 ? 0 : dword_78B560.delay - dword_4E7944;
    time = dword_78B560.stateTime;
    if (!dword_78B560.target)
        setState(5, 0, 0);
    else {
        switch (dword_78B560.state) {
        case 1:
        case 4:
        case 6:
        case 9:
            break;
        case 8:
            if (time < (int)(dword_4E8CEC * 4.0f))
                break;
        default:
            if (sub_251CD0(&dword_78B560.target->pos))
                setState(6, 10, 0);
            else if (dword_78B560.target->pos.y < -1.0f)
                setState(7, 0, 0);
            break;
        }
    }
    switch (dword_78B560.state) {
    case 1:
        if (AT_HOME(prop))
            setState(3, 0, 0);
        if (time >= 60.0f / dword_4E8CEC * 45.0f) {
            Prop *p = propFindByName('TKDR');
            if (p) {
                if (F32(p->obj, 264) < 0.5f)
                    sub_46A00(526, 0.1f, 0.95f, 1.05f);
                sub_58670(p->obj, 1.0f);
            }
        }
        break;
    case 3:
        sub_255320(prop);
        if (dword_78B560.stateTime > dword_4E8CEC * 3 + dword_4E8CEC / 2 * 2)
            setState(4, dword_4E8CEC / 2, 0);
        break;
    case 4: {
        WalkerGun *gun = &dword_78B560.guns[4];
        int close = 0;
        if (dword_78B560.target) {
            float dz = prop->pos.z - dword_78B560.target->pos.z;
            float dx = prop->pos.x - dword_78B560.target->pos.x;
            if ((dx * dx) + (dz * dz) < 25.0f)
                close = 1;
        }
        for (i = 0; i < 4; i++) {
            sub_2522B0(i, prop);
            if (close)
                sub_2540B0(prop, i);
        }
        if (!dword_78B560.delay && sub_2540B0(prop, 4))
            gun->aim(gun);
        if (dword_78B560.unk4C > 0)
            sub_2522B0(4, prop);
        if (!dword_78B560.unk4C)
            setState(3, (int)(dword_4E8CEC * 1.5f), 0);
        keepSound = 1;
        break;
    }
    case 5:
        if (dword_78B560.target)
            setState(3, 0, 0);
        break;
    case 7:
        for (i = 0; i < 5; i++)
            sub_2522B0(i, prop);
        if (dword_78B560.target->pos.y > -2.4f)
            setState(3, 0, 0);
        keepSound = 1;
        break;
    case 6:
        sub_255320(prop);
        if (dword_78B560.stateTime % (int)(dword_4E8CEC * 3.0f) > -5 - (int)(dword_4E8CEC * -3.0f)) {
            sub_252620(prop);
            if (!sub_253DE0())
                setState(3, 0, 0);
        }
        if (!sub_251CD0(&prop->pos))
            setState(8, 0, 0);
        sub_254690(prop);
        break;
    case 8:
        for (i = 0; i < 4; i++) {
            sub_2522B0(i, prop);
            sub_2540B0(prop, i);
        }
        if ((sub_251CD0(&prop->pos) && dword_78B560.stateTime > (int)(dword_4E8CEC * 4.0f)) || AT_HOME(prop))
            setState(3, 0, 0);
        keepSound = 1;
        break;
    case 9: {
        float t = MIN(1.0f, time / (dword_4E8CEC * 12.0f));
        dword_78B560.emitters[8].level = 1.0f - t;
        dword_78B560.emitters[9].level = 1.0f - t;
        sub_2274C0(22, 0.0f);
        if (dword_78B560.stateTime >= dword_4E8CEC * 12.0f) {
            ProjectileCounts counts;
            int left = 0;
            part = 0;
            for (i = 0; i < 3; i++) {
                switch (i) {
                case 0:
                    part = 17;
                    break;
                case 1:
                    part = 15;
                    break;
                case 2:
                    part = 16;
                    break;
                }
                projectileCountOwnedPart(prop, part, &counts);
                if (counts.type19 > 0)
                    left = 1;
            }
            if (!left) {
                dword_78B560.emitters[8].level = 0.0f;
                dword_78B560.emitters[9].level = 0.0f;
                dword_78B560.unk5C = dword_4E8CEC * 2;
                if (dword_78B560.target && sub_251CD0(&dword_78B560.target->pos))
                    setState(6, 0, -dword_4E8CEC);
                else
                    setState(3, 0, 0);
            }
        }
        break;
    }
    default:
        break;
    }
    if (prop->sound228 >= 0 && !keepSound) {
        sub_45460(prop->sound228);
        prop->sound228 = -1;
    }
    sub_2548F0(prop);
    sub_252B10(prop);
    sub_253020();
    sub_253E00(prop);
    if (!dword_78B560.delay)
        dword_78B560.stateTime += dword_4E7944;
    sub_255390(prop);
}

/* -1 to 1 */
static __forceinline float randomSigned(void)
{
    float value = randomFloat() - 0.5f;
    return value + value;
}

/* 1 or -1 */
static __forceinline float randomSign(void)
{
    float value = randomFloat() - 0.5f;
    int bits = (*(int *)&value & 0x80000000) | 0x3F800000;
    return *(float *)&bits;
}

/* throw out a piece of the wreck; it explodes later */
static void sub_254D10(int model, Vec3 *pos, Vec3 *push, int arg, float angle)
{
    Vec3 rot, force, r, at;
    Prop *piece;
    float *centre;
    float scale;
    rot.x = 0.0f;
    rot.y = angle * 57.295776f;
    rot.z = 0.0f;
    piece = sub_A6EC0(1, model, pos, &rot, 0, 0);
    piece->flags |= 0x1062;
    piece->flags018 |= 2;
    piece->pos.y += MAX(1.0f, piece->unk1C0.y);
    piece->body = sub_16C170(piece, 1);
    if (!piece->body) {
        piece->timer = (randomFloat() + 1.0f) * 0.4f;
        sub_A5CE0(piece, 3, sub_2531B0);
        return;
    }
    sub_172760(piece->body, piece, 1, arg, 0x202180);
    sub_16E9B0(piece->body, 1500.0f);
    force.x = (pos->x - dword_7B0C7C->unk0B4.x) * -0.4f;
    force.y = 12.5f - (pos->y - dword_7B0C7C->unk0B4.y) * 0.4f;
    force.z = (pos->z - dword_7B0C7C->unk0B4.z) * -0.4f;
    scale = dword_4E8CEC * 1500.0f;
    force.x = scale * force.x;
    force.y = scale * force.y;
    force.z = scale * force.z;
    r.x = randomSigned();
    r.y = randomSigned();
    r.z = randomSigned();
    r.y = 0.0f;
    r.x *= 210000.0f;
    r.y *= 210000.0f;
    r.z *= 210000.0f;
    force.x += r.x;
    force.y += r.y;
    force.z += r.z;
    if (force.x * force.x + force.y * force.y + force.z * force.z > 0.00000011920929f
        && force.y / (float)sqrt(force.x * force.x + force.y * force.y + force.z * force.z) < 0.85f) {
        force.x = randomSigned();
        force.y = randomSigned();
        force.z = randomSigned();
        force.y = (absFloat(force.y) + 1.0f) * 0.5f;
        r.x = force.x * 3000.0f;
        r.y = force.y * 3000.0f;
        r.z = force.z * 3000.0f;
        force.x = push->x + r.x;
        force.y = push->y + r.y;
        force.z = push->z + r.z;
    }
    if (dword_4E7944 > 0 && (float)sqrt((force.x * force.x) + (force.y * force.y) + (force.z * force.z)) > 1125000.0f / dword_4E7944) {
        vecNormalise(&force);
        scale = 1125000.0f / dword_4E7944;
        force.x = scale * force.x;
        force.y = scale * force.y;
        force.z = scale * force.z;
    }
    at.x = randomSign() * ((randomFloat() + 1.0f) * 0.1f) * 0.5f;
    at.y = 0.0f;
    at.z = randomSign() * ((randomFloat() + 1.0f) * 0.1f) * 0.5f;
    centre = sub_1679D0(piece->body);
    at.x += centre[0];
    at.y += centre[1];
    at.z += centre[2];
    sub_16C710(piece->body, &at, &force);
    piece->health = 0.0f;
    piece->timer = randomFloat() * 3.0f + 4.0f;
    sub_A5CE0(piece, 3, sub_2531B0);
}

/* the machine breaks: a wreck takes its place and the machine is moved out of the way */
static void sub_255C20(Prop *prop)
{
    WalkerGun *gun = &dword_78B560.guns[4];
    Vec3 pos, dir, rot, push, *v;
    float m[16];
    int i;
    dir.x = 0.0f;
    dir.y = 1.0f;
    dir.z = 0.0f;
    push.x = 0.0f;
    push.y = 1005000.0f;
    push.z = 0.0f;
    v = partPoint(prop->obj->model, gun->point);
    pos.x = v->x;
    pos.y = v->y;
    pos.z = v->z;
    sub_153440(m, prop->heading * 0.017453292f);
    matRotateVec(m, &pos);
    pos.x += prop->pos.x;
    pos.y += prop->pos.y;
    pos.z += prop->pos.z;
    rot.x = prop->unk0C0;
    rot.y = prop->heading;
    rot.z = prop->unk0C8;
    dword_78B560.wreck = sub_A6EC0(1, 664, &prop->pos, &rot, 0, 0);
    pos.y -= 1.0f;
    sub_EFBD0(22, 0, &pos, &dir, 0, 0, 0.0f, 1);
    sub_EFBD0(18, 0, &prop->pos, &dir, 0, 0, 0.0f, 1);
    pos.y += 1.5f;
    sub_254D10(dword_51BB88, &pos, &push, dword_51BB8C, (prop->heading + gun->yaw) * 0.017453292f);
    prop->pos.x = 0.0f;
    prop->pos.y = 20.0f;
    prop->pos.z = 0.0f;
    for (i = 0; i < 10; i++) {
        int n = dword_78B560.emitters[i].index;
        emitterDisable(n < prop->numEmitters ? prop->emitters[n] : dword_7AD288);
    }
    prop->flags &= ~0x4000001;
    sub_46A00(520, 0.1f, 0.95f, 1.05f);
}

static void sub_255E70(Prop *prop)
{
    sub_255C20(prop);
    setState(10, 0, 0);
    sub_462B0(0);
    dword_7B0C7C->target = 0;
    if (prop->sound22C >= 0) {
        sub_45460(prop->sound22C);
        prop->sound22C = -1;
    }
    if (prop->sound228 >= 0) {
        sub_45460(prop->sound228);
        prop->sound228 = -1;
    }
}

void sub_255EF0(Prop *prop, Prop *attacker, float amount)
{
    prop->health -= amount;
    if (prop->health <= 0.0f) {
        sub_255E70(prop);
        return;
    }
    if (dword_78B560.state != 9 && dword_78B560.state != 1 && !dword_78B560.unk5C) {
        Vec3 dir;
        dir.x = 0.0f;
        dir.y = -1.0f;
        dir.z = 0.0f;
        dword_75F288.unk3C = dword_4E8CEC * 12.0f / dword_4E8CEC * 0.8f;
        sub_111AE0(0, &dword_75F288, 0, &prop->pos, &dir);
        setState(9, 0, 0);
        sub_217B0(519, &prop->pos);
    }
}

/* damage to the machine */
void sub_255FD0(Damage *hit)
{
    if (dword_78B560.state == 10)
        return;
    switch (hit->unk14) {
    case 12:
        if (hit->amount > 5.0f)
            sub_255EF0(hit->target, hit->attacker, hit->amount * 0.3f);
        break;
    case 8:
        if (hit->amount > 0.5f)
            sub_255EF0(hit->target, hit->attacker, hit->amount);
        break;
    }
}

/* explosions in front of the machine and at its middle; shows piece 1 in place of 0 and 2 */
static void sub_251BA0(Prop *prop)
{
    Vec3 pos, dir;
    float m[16];

    dir.x = 0.0f;
    dir.y = 0.0f;
    dir.z = 1.0f;
    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = 2.0f;
    sub_153440(m, prop->heading * 0.017453292f);
    matRotateVec(m, &pos);
    matRotateVec(m, &dir);
    pos.x += prop->pos.x;
    pos.y += prop->pos.y;
    pos.z += prop->pos.z;
    sub_EFBD0(18, 0, &pos, &dir, 0, 0, 0.0f, 1);
    dir.x = 0.0f;
    dir.y = 1.0f;
    dir.z = 0.0f;
    sub_EFBD0(18, 0, &prop->pos, &dir, 0, 0, 0.0f, 1);
    prop->obj->shownParts &= ~1;
    prop->obj->shownParts |= 2;
    prop->obj->shownParts &= ~4;
}

/* a projectile hit the machine: in state 9 parts 15 to 17 can be damaged. The part is at 0x15C of the projectile */
void sub_256040(Prop *prop, void *projectile)
{
    if (dword_78B560.state == 9 && S32(projectile, 0x15C) >= 15 && S32(projectile, 0x15C) <= 17) {
        switch (byte_7DE457) {      /* difficulty */
        case 0:
            prop->health -= 10.1f;
            break;
        case 2:
            prop->health -= 8.1f;
            break;
        default:
            prop->health -= 10.1f;
            break;
        }
        if (prop->health <= 0.0f)
            sub_255E70(prop);
        sub_251BA0(prop);
    }
}

void sub_2560C0(Prop *prop)
{
    sub_A5CE0(prop, 3, sub_255550);
    sub_A5CE0(prop, 7, sub_253840);
    sub_A5CE0(prop, 2, sub_253D60);
    sub_9E720(prop, sub_255FD0);
    sub_251AA0(prop);
    sub_251850();
    if (!prop->unk268)
        prop->unk268 = messageAlloc();
    prop->flags &= ~1;
    prop->flags |= 0x10;
    prop->obj->shownParts |= 1;
    prop->obj->shownParts |= 4;
    dword_78B560.emitters[8].level = 0.0f;
    dword_78B560.emitters[9].level = 0.0f;
    prop->unk032 = 2;
    switch (byte_7DE457) {
    case 0:
        prop->maxHealth = 10.0f;
        break;
    case 2:
        prop->maxHealth = 40.0f;
        break;
    default:
        prop->maxHealth = 20.0f;
        break;
    }
    prop->health = prop->maxHealth;
    sub_12C830(prop->unk268, prop);
}
