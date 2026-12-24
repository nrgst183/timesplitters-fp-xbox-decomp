#include <string.h>
#include <math.h>
#include "actors.h"
#include "game.h"
#include "level.h"
#include "maths.h"
#include "rooms.h"
#include "sound.h"
#include "text.h"
#include "weapons.h"
#include "scenes.h"
#include "nearby.h"
#include "worldcalls.h"
#include "cpu.h"

/* Doors: props of kind 4 whose data is a Door. Most names of functions and fields are guesses. */


#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

int sub_B0550(Chr *c, Prop *door);
Prop *sub_BDBD0(int item);
int  sub_33D430(Prop *who, Prop *door);
void debugNull();

__inline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

/* 1 or -1 */
__inline float signf(float x)
{
    int bits = (*(int *)&x & 0xBF800000) | 0x3F800000;
    return *(float *)&bits;
}

__forceinline Prop *propFromId(unsigned int *id)
{
    Prop *p;
    if (!*id)
        return 0;
    p = &g_props[*id >> 22];
    if (p->id != *id) {
        *id = 0;
        return 0;
    }
    return p;
}

/* makes a door for a level script */
Prop *sub_B05E0(int model, int name, Vec3 *pos, Vec3 *rot, int node, int type, float travel, float speed, int holdTime, int flags,
                float range, int unk44, int portal)
{
    DoorSetup setup;
    Prop *p;
    memset(&setup, 0, sizeof(setup));
    setup.model = model;
    setup.travel = travel;
    setup.node = node;
    setup.speed = dword_4E8CEC * speed;
    setup.type = type;
    setup.holdTime = (float)holdTime;
    setup.flags = flags;
    setup.unk44 = unk44;
    setup.key = name;
    setup.range = range;
    setup.item = -1;
    setup.portal = portal;
    p = propCreate(model, pos, rot, (int)&setup, 0);
    propSetName(name, p);
    return p;
}

/* does the door refuse this character? */
int sub_B06C0(Prop *p, Prop *who)
{
    Door *d = p->door;
    int side;
    if (!who->player) {
        if (d->flags & 0x80)
            return 0;
        if ((d->flags & 0x200) && !d->state)
            return 1;
    }
    if (!(d->flags & 2))
        return 0;
    if (!d->state && sub_B0550(who->chr, p))
        return 0;
    side = d->flags & 0xC;
    switch (side) {
    case 4:
        return sub_161630(p, &who->pos, 0.0f) != 0;
    case 8:
        return sub_161630(p, &who->pos, 0.0f) == 0;
    case 0xC:
        return 0;
    }
    return 1;
}

/* speed of a moving door; it brakes before the end */
float sub_B07A0(Prop *p, float open, float max)
{
    Door *d = p->door;
    float speed, dt, over, brake, left;
    if ((d->state == 3 && (d->flags & 0x2000)) || (d->flags & 0x4000000)) {
        if (d->type == 5 || d->type == 9)
            return (d->speed + 1.0f) * dword_4E794C * 0.2f + d->speed;
        return dword_4E794C * 0.12f + d->speed;
    }
    if (d->getSpeed)
        return d->getSpeed(p, d->open, d->maxSpeed);
    brake = 0.0f;
    speed = d->speed;
    dt = 1.0f / dword_4E8CEC;
    dt *= dword_4E794C;
    over = absf(max - d->minSpeed);
    if (d->decel > 0.0f) {
        brake = d->decel * max - (d->decel * d->decel) * (over / d->decel) * 0.5f;
        brake = MIN(1.0f, MAX(0.0f, brake));
    }
    if (d->state == 1)
        left = open - (d->target - brake);
    else if (d->state == 3)
        left = 0.0f - (open - brake);
    else
        goto accelerate;
    if (left > 0.0f && brake != 0.0f) {
        speed = (1.0f - left / brake) * max;
        if (!(speed > d->minSpeed))
            speed = d->minSpeed;
        return speed;
    }
accelerate:
    if (max > speed) {
        if (d->accel > 0.0f) {
            speed += over / d->accel * dt;
            speed = MIN(MAX(d->minSpeed, speed), max);
        } else
            speed = max;
    }
    return speed;
}

/* is this character in front of a door that opens by itself? */
static int sub_B0980(Prop *who, Prop *p, Door *d, Chr *chr)
{
    if (d->range >= absf(who->pos.x - p->pos.x)) {
        float y = p->unk1B4.y + p->pos.y;
        if (dword_53A3C8[chr->type48].unk1C + who->pos.y > y - p->unk1C0.y && p->unk1C0.y + y > who->pos.y
            && d->range >= absf(who->pos.z - p->pos.z))
            return 1;
    }
    return 0;
}

__inline float sinDeg(float a)
{
    a *= 0.017453292f;
    return (float)sin(a);
}

__inline float cosDeg(float a)
{
    a *= 0.017453292f;
    return (float)cos(a);
}

/* a revolving door: characters who lean on it turn it, otherwise it swings back (?) */
static void sub_B0A30(Prop *p)
{
    Door *d = p->door;
    float push = 0.0f;
    int i, count = 0;
    float angle = d->travel * d->open + p->heading;
    float sine = sinDeg(angle);
    float s = sine * signf(d->range);
    float c = cosDeg(angle) * signf(d->range);
    float top = p->pos.y + p->centre.y + p->unk1C0.y;
    float bottom = p->pos.y + p->centre.y - p->unk1C0.y;
    for (i = 0; i < dword_74C37C; i++) {
        if (dword_7A3580[i]) {
            Prop *who = dword_7A3580[i]->prop;
            float dx = p->pos.x - who->pos.x, dz = (p->pos.z - who->pos.z);
            float dist = dz * c + dx * s;
            int level = (who->centre.y + who->pos.y - who->unk1C0.y > top) == 0 && who->centre.y + who->unk1C0.y + who->pos.y >= bottom;
            if (dist < 0.0f && dist > -absf(d->range)) {
                if (level) {
                    float away = absf(dz * s - dx * c);
                    float force = (0.7f - away) * absf(dist);
                    force = MIN(force, 0.15f);
                    if (force > 0.0f) {
                        p->hitPos.y = 0.0f;
                        push += signf(dist) * signf(dz * s - dx * c) * force;
                        count++;
                    }
                }
            }
        }
    }
    if (count == 1)
        d->open += push;
    else if (!count) {
        float angle8 = d->open * 8.0f;
        float accel = -(signf(angle8) * angle8 * angle8) - p->hitPos.y * 0.8f;
        float dt = 1.0f / dword_4E8CEC;
        p->hitPos.y += dt * dword_4E794C * accel;
        dt = 1.0f / dword_4E8CEC;
        d->open += dt * p->hitPos.y * dword_4E794C;
        d->unk5C = accel;
    }
    if (d->open < -1.0f)
        d->open = -1.0f;
    if (d->open > 1.0f)
        d->open = 1.0f;
    p->flags018 |= 0x42;
}

/* opens a door at once */
void sub_B0DD0(Prop *p)
{
    if (p) {
        Door *d = p->door;
        if (d && d->state != 2) {
            d->state = 2;
            d->target = 1.0f;
            d->open = 1.0f;
            d->flags &= ~0x4000000;
            d->openTime = 0;
            d->speed = 0.0f;
            p->flags018 |= 0x42;
            p->flags &= ~0x4000000;
        }
    }
}

/* closes a door at once */
void sub_B0E30(Prop *p)
{
    if (p) {
        Door *d = p->door;
        if (d && d->state) {
            d->target = 0.0f;
            d->open = 0.0f;
            d->state = 0;
            d->flags &= ~0x4000000;
            d->openTime = 0;
            d->speed = 0.0f;
            if (d->flags & 0x8000)
                d->flags |= 2;
            p->flags018 |= 0x42;
            p->flags &= ~0x4000000;
        }
    }
}

/* locks or unlocks the doors CPC1 up to CPCn */
int sub_B0EE0(int n)
{
    int i;
    for (i = 0; i < dword_732A08; i++) {
        if ((dword_732A04[i].key & 0xFFFFFF00) == 0x43504300) {
            unsigned char digit = (unsigned char)dword_732A04[i].key;
            if (digit <= n + '0' && digit >= '1') {
                Door *d = &dword_732A04[i];
                if (d->flags & 2)
                    d->flags &= ~2;
                else
                    d->flags |= 2;
            }
        }
    }
    return 0;
}

/* a door is broken open: it stays open, its portal and its way on the path nodes too, and the door flies off (sub_16F470) away from the hit. */
void sub_B0FB0(Damage *hit, int parts, int effect, float force)
{
    Prop *p = hit->target;
    Vec3 pos, way;
    Mtx turn;

    if (hit->amount > p->health) {
        Door *d = p->door;
        float square;

        p->flags &= ~0x10;
        p->maxHealth = 0.0f;
        p->health = 0.0f;
        p->obj->shownParts = parts;
        p->flags018 |= 0x42;
        sub_1129B0(p);
        p->flags &= ~0xC000;
        d->state = 0;
        d->flags |= 0x1000000;
        if (d->portal != -1 && !sub_879A0(d->portal))
            sub_879E0(d->portal);
        if (d->link > 0 && d->link < g_numPathLinks && dword_79094C != 100) {
            PathLink *link = &g_pathLinks[d->link];
            link->flags &= ~0x80000;
            g_pathNodes[link->nodeA].flags |= 0x800000;
            g_pathNodes[link->nodeB].flags |= 0x800000;
        }
        if (hit->position) {
            pos.x = hit->position->x;
            pos.y = hit->position->y;
            pos.z = hit->position->z;
        } else {
            Vec3 at;

            at.x = p->pos.x;
            at.y = p->pos.y;
            at.z = p->pos.z;
            pos.x = at.x;
            pos.y = at.y;
            pos.z = at.z;
        }
        if (hit->unk2C) {
            way.x = 0.0f - hit->unk2C->x;
            way.y = 0.0f - hit->unk2C->y;
            way.z = 0.0f - hit->unk2C->z;
        } else if (hit->direction) {
            way.x = hit->direction->x;
            way.y = hit->direction->y;
            way.z = hit->direction->z;
        } else {
            float x = p->pos.x - pos.x, y = p->pos.y - pos.y, z = p->pos.z - pos.z;

            way.x = x;
            way.y = y;
            way.z = z;
            square = x * x + y * y + z * z;
            if (square > 0.0000001f) {
                float inv = divSqrt(1.0f, square);
                way.x = inv * way.x;
                way.y = inv * way.y;
                way.z = inv * way.z;
            }
        }
        /* straight out of the door, on the side it was pushed to, and twice as strong as sideways */
        sub_A14B0(&turn, p, 0, 0);
        matInvRotateVec(&turn.m[0][0], &way.x);
        way.z = signf(way.z) * 2.0f;
        square = way.x * way.x + way.y * way.y + way.z * way.z;
        if (square > 0.0000001f) {
            float inv = divSqrt(1.0f, square);
            way.x = inv * way.x;
            way.y = inv * way.y;
            way.z = inv * way.z;
        }
        matRotateVec(&turn, &way);
        sub_16F470(p, effect, 1, 0x400800, &pos, &way, hit->amount * force);
    }
}

/* plays a sound of the door */
int sub_B1310(Prop *p, int sound)
{
    Door *d = p->door;
    float volume = p->modelNum == 1374 ? 2.0f : 1.25f;
    Vec3 *pos = sub_A5A60(p);
    float range = d->soundRange;
    SoundRequest request;
    sub_45390(&request);
    request.range = range;
    request.volume = volume;
    request.pos.x = pos->x;
    request.pos.y = pos->y;
    request.pos.z = pos->z;
    request.hasPos = 1;
    request.id = sound;
    request.unk08 = 0.0f;
    return sub_45820(&request);
}

/* handler 0: somebody wants to use the door. Returns 1 if it will move */
int sub_B13C0(Prop *p, Prop *who)
{
    Door *d = p->door;
    int refused;
    if (d->flags & 0x1000000)
        return 0;
    if (who)
        refused = sub_B06C0(p, who);
    else
        refused = 0;
    if (!refused) {
        d->flags |= 0x40000000;
        p->flags |= 0x4000000;
        if ((d->flags & 2) && (who->player || !(d->flags & 0x80))) {
            d->flags &= ~2;
            if (who->player)
                sub_12D350(who->player->controller, 2, sub_3D7B0(6413), 0.0f);
        }
        if (who) {
            if ((d->flags & 0x20000) && sub_B0F90(p)) {
                if (sub_161630(p, &who->pos, 0.0f))
                    d->flags &= ~0x800000;
                else
                    d->flags |= 0x800000;
            }
            if (who->player)
                d->openerId = who->id;
            else if (who->kind == 8 && who->chr->unk044 == 1)
                d->flags |= 0x4000000;
        }
    } else if (!d->state && who->player && who->player->controller > -1 && !(d->flags & 0x80000)) {
        if ((float)d->refusedTime < (float)dword_7DE318 - (float)dword_4E8CEC * 0.25f) {
            if (d->item > 0) {
                Prop *key = sub_BDBD0(d->item);
                GunDef *gun;
                if (key)
                    gun = &dword_4DDAE8[key->pickup->type];
                else
                    gun = &dword_4DDAE8[d->item];
                sub_12D350(who->player->controller, 2, strFormat("%s %s", sub_3D7B0(6415), sub_3D7B0(S32(gun, 0))), 0.0f);
            } else if ((d->flags & 0x20) && (d->flags & 2))
                sub_12D350(who->player->controller, 2, sub_3D7B0(6412), 0.0f);
            else if (!sub_12E60(p, 17, (int)who))
                sub_12D350(who->player->controller, 2, sub_3D7B0(6410), 0.0f);
            if (dword_79094C != 11)
                sub_B1310(p, 3408);
            else
                sub_B1310(p, 934);
        }
        d->refusedTime = dword_7DE318;
    }
    return !refused;
}

void sub_33D630(Prop *p), sub_1E0D40(Prop *p, float), sub_211E10(Prop *p, float);

#define MTX(p, i) ((p)->obj->mtx + (i) * 16)
#define RAD(x)    ((x) * 0.017453292f)

/* callback 2 of kind 4: the matrices of a door, from how far it is open */
void sub_B1650(Prop *p)
{
    Door *d = p->door;
    float sum = d->swing + d->open;
    float t = MAX(0.0f, MIN(1.0f, sum));
    Mtx m, back;
    switch (d->type) {
    case 1:                     /* slides */
        sub_153550(&m, 0.0f - d->travel * t, 0.0f, 0.0f);
        sub_153190(p->obj->mtx, &m, p->obj->model->numMatrices);
        p->flags |= 0x200000;
        return;
    case 0:
        sub_153550(&m, d->travel * t, 0.0f, 0.0f);
        sub_153190(p->obj->mtx, &m, p->obj->model->numMatrices);
        p->flags |= 0x200000;
        return;
    case 2:
        sub_153550(&m, 0.0f, d->travel * t, 0.0f);
        sub_153190(p->obj->mtx, &m, p->obj->model->numMatrices);
        p->flags |= 0x200000;
        return;
    case 3:
        sub_153550(&m, 0.0f, 0.0f - d->travel * t, 0.0f);
        sub_153190(p->obj->mtx, &m, p->obj->model->numMatrices);
        p->flags |= 0x200000;
        return;
    case 4: {                   /* slides in the direction of heading */
        Vec3 v;
        float dist;
        sub_153440(&m, RAD(d->heading));
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = 1.0f;
        matTransformPoint(&m, &v);
        dist = d->travel * t;
        v.x *= dist;
        v.y *= dist;
        v.z *= dist;
        sub_153550(&m, v.x, v.y, v.z);
        sub_153190(p->obj->mtx, &m, p->obj->model->numMatrices);
        p->flags |= 0x200000;
        return;
    }
    case 5: {                   /* turns */
        float turn = 0.0f - t;
        if (!(d->flags & 0x800000))
            turn = t;
        sub_153440(&m, RAD(d->travel * turn));
        sub_153190(p->obj->mtx, &m, p->obj->model->numMatrices);
        p->flags |= 0x200000;
        return;
    }
    case 6: {                   /* two halves */
        RoomMesh *parts = (RoomMesh *)p->obj->model - p->obj->model->numParts;
        int a = parts->child;
        int b = parts[a].next;
        sub_153240(p->obj->mtx);
        sub_153550(MTX(p, a), 0.0f - t * d->travel, 0.0f, 0.0f);
        sub_153550(MTX(p, b), t * d->travel, 0.0f, 0.0f);
        p->flags |= 0x200000;
        return;
    }
    case 7: {
        RoomMesh *parts = (RoomMesh *)p->obj->model - p->obj->model->numParts;
        int a = parts->child;
        int b = parts[a].next;
        sub_153240(p->obj->mtx);
        sub_153550(MTX(p, a), 0.0f, t * d->travel, 0.0f);
        sub_153550(MTX(p, b), 0.0f, 0.0f - t * d->travel, 0.0f);
        p->flags |= 0x200000;
        return;
    }
    case 8: {
        RoomMesh *parts = (RoomMesh *)p->obj->model - p->obj->model->numParts;
        int a = parts->child;
        int b = parts[a].next;
        sub_153240(p->obj->mtx);
        sub_153550(MTX(p, a), 0.0f - t * d->travel, 0.0f, 0.0f);
        sub_153550(MTX(p, b), 0.0f - (d->travel * 2.0f) * t, 0.0f, 0.0f);
        p->flags |= 0x200000;
        return;
    }
    case 9: {                   /* two leaves that turn round points of the model */
        RoomMesh *parts = (RoomMesh *)p->obj->model - p->obj->model->numParts;
        PartPoint *points = parts->points;
        float turn = (d->flags & 0x800000) ? 0.0f - t : t;

        sub_153240(p->obj->mtx);
        sub_1534E0(MTX(p, 1), points[0].pos.x, points[0].pos.y, points[0].pos.z, RAD(turn * d->travel));
        sub_153550(&back, 0.0f - points[0].pos.x, 0.0f - points[0].pos.y, 0.0f - points[0].pos.z);
        sub_153650(MTX(p, 1), &back);
        sub_1534E0(MTX(p, 2), points[1].pos.x, points[1].pos.y, points[1].pos.z, RAD(0.0f - turn * d->travel));
        sub_153550(&back, 0.0f - points[1].pos.x, 0.0f - points[1].pos.y, 0.0f - points[1].pos.z);
        sub_153650(MTX(p, 2), &back);
        p->flags |= 0x200000;
        return;
    }
    case 10: {
        RoomMesh *parts = (RoomMesh *)p->obj->model - p->obj->model->numParts;
        PartPoint *points = parts->points;
        sub_153240(p->obj->mtx);
        sub_151790(MTX(p, 1), points[0].pos.x, points[0].pos.y, points[0].pos.z, 0.0f, 0.0f, RAD(t * d->travel));
        sub_153550(&back, 0.0f - points[0].pos.x, 0.0f - points[0].pos.y, 0.0f - points[0].pos.z);
        sub_153650(MTX(p, 1), &back);
        sub_151790(MTX(p, 2), points[1].pos.x, points[1].pos.y, points[1].pos.z, 0.0f, 0.0f, RAD(0.0f - t * d->travel));
        sub_153550(&back, 0.0f - points[1].pos.x, 0.0f - points[1].pos.y, 0.0f - points[1].pos.z);
        sub_153650(MTX(p, 2), &back);
        p->flags |= 0x200000;
        return;
    }
    case 12:
        sub_1533E0(&m, RAD(d->travel * t));
        sub_153190(p->obj->mtx, &m, p->obj->model->numMatrices);
        p->flags |= 0x200000;
        return;
    case 13:
        sub_153440(&m, RAD(d->travel * t));
        sub_153190(p->obj->mtx, &m, p->obj->model->numMatrices);
        p->flags |= 0x200000;
        return;
    case 14:
        sub_153490(&m, RAD(d->travel * t));
        sub_153190(p->obj->mtx, &m, p->obj->model->numMatrices);
        p->flags |= 0x200000;
        return;
    case 11:
        sub_153240(p->obj->mtx);
        sub_153550(MTX(p, 1), t * d->travel, 0.0f, 0.0f);
        sub_151790(MTX(p, 2), t * d->travel, 0.0f, 0.0f, 0.0f, 0.0f, RAD(t * -120.0f));
        p->flags |= 0x200000;
        return;
    case 15:
        sub_33D630(p);
        return;
    case 16:
        sub_153240(p->obj->mtx);
        p->flags |= 0x200000;
        return;
    case 17:
        if (dword_79094C == 4)
            sub_1E0D40(p, d->travel * t);
        else if (p->modelNum == 568 || p->modelNum == 569 || p->modelNum == 570)
            sub_211E10(p, d->travel * t);
        return;
    default:
        return;
    }
    p->flags |= 0x200000;
}

/* starts the sound of a moving door */
void sub_B1E60(Door *d)
{
    Prop *p = propFromId(&d->propId);
    int sound = d->openSound;
    if (d->sound != -1) {
        sub_45460(d->sound);
        d->sound = -1;
    }
    if (d->flags & 0x200000)
        sound = d->openSound2;
    if (d->sound == -1)
        d->sound = sub_B1310(p, sound);
}

/* the sound of a door that has closed */
void sub_B1EF0(Door *d, int loud)
{
    Prop *p = propFromId(&d->propId);
    if (loud) {
        int sound = d->closeSound2;
        if (sound < 0 || !(d->flags & 0x4000000))
            sound = d->closeSound;
        sub_B1310(p, sound);
    }
}

/* animated doors, and one with a motor */
static void sub_B1F50(Prop *p)
{
    Door *d = p->door;
    int end = 0, moving;
    switch (d->type) {
    case 17:
        if (p->modelNum == 659 && dword_4E7944) {
            float speed = 0.0f;
            switch (d->state) {
            case 1:
                speed = 0.5f;
                break;
            case 3:
                speed = 1.0f;
                break;
            }
            approachValue(&d->unk5C, speed, 0.2f);
            sub_468A0(&p->sound228, sub_A5A60(p), 524, (float)sqrt(d->unk5C) * 2.0f, 50.0f, d->unk5C + 0.5f, 1);
        }
        break;
    case 18: {
        AnimSlot *slot = p->obj->slot;
        AnimHeader *anim = g_animHeaders[slot->index];
        float dt = 1.0f / dword_4E8CEC;
        dt *= dword_4E794C;
        slot->frame2 = slot->frame;
        slot->frame = d->open * anim->numFrames;
        moving = 0;
        if (d->state == 1) {
            if (slot->frame > anim->numFrames - dt) {
                slot->frame = anim->numFrames;
                slot->unk34 = 0.0f;
            } else
                slot->unk34 = 1.0f;
            if (p->modelNum == 1374) {
                end = slot->frame > 8.5f;
                moving = !end;
            }
        } else if (d->state == 3) {
            if (dt > slot->frame) {
                slot->frame = 0.0f;
                slot->unk34 = 0.0f;
            } else
                slot->unk34 = -1.0f;
            if (p->modelNum == 1374) {
                end = slot->frame < 0.5f;
                moving = !end;
            }
        } else
            slot->unk34 = 0.0f;
        if (p->modelNum == 1374)
            sub_468A0(&p->sound22C, sub_A5A60(p), 851, moving ? 2.5f : -1.0f, 50.0f, 1.0f, 0);
        break;
    }
    }
    if (!end)
        d->flags &= ~0x400000;
    else if (!(d->flags & 0x400000)) {
        sub_B1310(p, 852);
        d->flags |= 0x400000;
    }
}

static void sub_B21C0(Prop *p, float target, int loud)
{
    if (p) {
        Door *d = p->door;
        if (d) {
            int state = d->state;
            if (d->flags & 0x1000000)
                return;
            d->target = target;
            if (state == 1 || state == 2)
                return;
            d->state = 1;
            p->flags018 |= 0x40;
            if (loud && !sub_12E60(p, 13, 0)) {
                if (d->flags & 0x100000)
                    sub_B1E60(d);
                else if (d->closeSound2 >= 0 && (d->flags & 0x4000000))
                    sub_B1310(p, d->closeSound2);
                else if (d->openSound >= 0)
                    sub_B1310(p, d->openSound);
            }
            if (d->portal != -1)
                sub_879E0(d->portal);
        }
    }
}

/* opens a door */
void sub_B2270(Prop *p, int loud)
{
    sub_B21C0(p, 1.0f, loud);
}

static void sub_B2290(Prop *p, float target)
{
    if (p) {
        Door *d = p->door;
        if (d) {
            int state = d->state;
            if (d->flags & 0x1000000)
                return;
            d->target = target;
            if (state == 3 || state == 0)
                return;
            d->state = 3;
            p->flags018 |= 0x40;
            if (d->flags & 0x8000)
                d->flags |= 2;
            if (!sub_12E60(p, 14, 0)) {
                if (d->closeSound2 >= 0 && (d->flags & 0x4002000))
                    sub_B1310(p, d->closeSound2);
                else if (d->flags & 0x300000)
                    sub_B1E60(d);
                else if (d->closeSound >= 0)
                    sub_B1310(p, d->closeSound);
            }
        }
    }
}

/* closes a door */
void sub_B2330(Prop *p)
{
    Door *d = p->door;
    if (!(d->flags & 0x1000) || d->state != 1)
        sub_B2290(p, 0.0f);
}

/* the door with this name */
Prop *sub_B2350(int key)
{
    int i;
    for (i = 0; i < dword_732A08; i++)
        if (dword_732A04[i].key == key)
            return propFromId(&dword_732A04[i].propId);
    return 0;
}

/* handler of kind 4: a new door */
void sub_B23C0(Prop *p, void *arg)
{
    DoorSetup *setup = arg;
    Door *d;
    int i;
    p->door = &dword_732A04[dword_732A08];
    dword_732A08++;
    memset(p->door, 0, sizeof(Door));
    d = p->door;
    d->setup = setup;
    if (setup->type == 18) {
        sub_5F460(p, setup->anim, 0.0f, 0.0f);
        sub_A5CE0(p, 2, sub_5CEF0);
    } else
        sub_966E0(p->obj, 1, 0.0f);
    p->unk032 = 2;
    p->flags = (p->flags & ~0xC000) | 0x4000 | 4;
    p->flags09C |= 0x800000;
    d->propId = p->id;
    d->key = setup->key;
    d->type = setup->type;
    d->state = 0;
    d->travel = setup->travel;
    d->portal = setup->portal;
    d->unk88 = 0;
    d->anim = setup->anim;
    d->item = setup->item;
    d->heading = setup->heading;
    d->movedTime = 0;
    if (setup->openSound)
        d->openSound = setup->openSound;
    if (setup->openSound2)
        d->openSound2 = setup->openSound2;
    if (setup->closeSound)
        d->closeSound = setup->closeSound;
    if (setup->closeSound2)
        d->closeSound2 = setup->closeSound2;
    d->sound = -1;
    d->soundRange = setup->soundRange;
    d->flags = setup->flags;
    if (!(d->flags & 0xC00))
        sub_A5CE0(p, 0, sub_B13C0);
    if (setup->holdTime != 0.0f)
        d->holdTime = setup->holdTime;
    else
        d->holdTime = 4.0f;
    d->openTime = 0;
    d->speed = 0.0f;
    d->open = 0.0f;
    d->maxSpeed = dword_4E8CEC * setup->speed;
    d->minSpeed = dword_4E8CEC * setup->minSpeed;
    d->accel = setup->accel;
    d->decel = setup->decel;
    if (setup->range != 0.0f && (d->flags & 0xC00))
        d->range = setup->range;
    else
        d->range = 4.0f;
    d->openerId = 0;
    d->unk54 = setup->unk44;
    d->link = -1;
    d->node = setup->node < 0 ? -1 : sub_9CC40(setup->node);
    {
        int node = d->node;
        for (i = 0; i < g_numPathLinks; i++) {
            PathLink *link = &g_pathLinks[i];
            if ((link->flags & 0x10000) && (link->nodeA == node || link->nodeB == node) && (link->flags & 4)) {
                d->link = i;
                g_pathNodes[link->nodeA].flags |= 0x1000000;
                g_pathNodes[link->nodeB].flags |= 0x1000000;
            }
        }
    }
    if (setup->node == -5)
        d->link = -1;
    else if (d->link != -2 && (d->link == -3 || (d->link == -1 && d->node > -1)))
        debugNull();
    if (d->portal != -1 && !(d->flags & 1))
        sub_879C0(d->portal);
    if (d->flags & 1) {
        d->state = 2;
        d->open = 1.0f;
        sub_B21C0(p, 1.0f, 1);
        if (d->portal != -1)
            sub_879E0(d->portal);
    }
    if (d->flags & 0x800)
        d->state = 2;
    p->flags018 |= 0x42;
}

/* callback 3 of kind 4: moves the door */
void sub_B26C0(Prop *p)
{
    Door *d = p->door;
    float dt = 1.0f / dword_4E8CEC;
    PathLink *link = 0;
    int i = 0;
    dt *= dword_4E794C;
    if ((d->flags & 0x1000000) || dword_79094C == 102)
        return;
    if (d->link > 0 && d->link < g_numPathLinks && dword_79094C != 100)
        link = &g_pathLinks[d->link];
    if (!(d->flags & 0x800)) {
        if (d->state != 1) {
            for (; i < dword_74C37C; i++) {
                Chr *chr = dword_7A3580[i];
                if (chr) {
                    Prop *who = chr->prop;
                    if (who && (who->player || d->state)) {
                        int close;
                        if (dword_79094C == 100)
                            close = sub_33D430(who, p);
                        else if (d->flags & 0x400)
                            close = sub_B0980(who, p, d, chr);
                        else
                            continue;
                        if (close && sub_B13C0(p, who))
                            i = dword_74C37C;
                    }
                }
            }
        }
    } else if (d->type == 5 && d->state != 1)
        sub_B0A30(p);
    if (d->flags & 0x40000000) {
        switch (d->state) {
        case 0: {
            Prop *opener = objFromId(&d->openerId);
            d->openTime = 0;
            d->speed = 0.0f;
            sub_B2270(p, 1);
            if (byte_7DE455 == 10 && opener) {
                if (opener->health > 0.0f) {
                    sub_15BFB0(p);
                    p->unk114 = d->unk54;
                }
                d->openerId = 0;
            }
            break;
        }
        case 1:
            if (!(d->flags & 0x5400))
                sub_B2330(p);
            break;
        case 2:
            if (d->flags & 0x400)
                d->openTime = 0;
            else if (!(d->flags & 0x4000))
                sub_B2330(p);
            break;
        case 3:
            sub_B2270(p, 1);
            break;
        default:
            sub_B21C0(p, 1.0f, 1);
            break;
        }
        d->movedTime = dword_7DE318;
        d->flags &= ~0x40000000;
    } else
        d->movedTime = 0;
    if (d->state == 0) {
        d->openTime = 0;
        d->speed = 0.0f;
        if (d->portal != -1 && sub_879A0(d->portal))
            sub_879C0(d->portal);
    } else if (d->state == 1) {
        int moved = 0;
        if (d->target > d->open) {
            d->speed = sub_B07A0(p, d->open, d->maxSpeed);
            d->open += d->speed * dt;
            moved = 1;
        }
        if (d->open >= d->target - 0.0001f) {
            sub_12E60(p, 15, 0);
            d->open = d->target;
            d->openTime = 0;
            d->speed = 0.0f;
            if (d->flags & 0x100000)
                propFromId(&d->propId);
            d->state = 2;
            d->flags &= ~0x4000000;
        } else if (!moved && !sub_B0770((Prop *)d) && (d->flags & 0x400)) {
            d->openTime = 0;
            d->speed = 0.0f;
            d->state = 2;
            d->flags &= ~0x4000000;
        }
        p->flags018 |= 0x42;
    } else if (d->state == 2) {
        if (!(d->flags & 0x44800)) {
            d->openTime += dword_4E7944;
            p->flags018 |= 0x40;
        }
        if (!(d->flags & 0x44020) && d->openTime > dword_4E8CEC * d->holdTime)
            sub_B2330(p);
    } else if (d->state == 3) {
        if (d->open > d->target) {
            d->speed = sub_B07A0(p, d->open, d->maxSpeed);
            d->open -= d->speed * dt;
        }
        if (d->target + 0.0001f >= d->open) {
            d->open = d->target;
            sub_12E60(p, 16, 0);
            d->openTime = 0;
            if (d->flags & 0x300000)
                sub_B1EF0(d, 1);
            d->state = 0;
            d->flags &= ~0x4000000;
            p->flags &= ~0x4000000;
            d->speed = 0.0f;
        }
        p->flags018 |= 0x42;
    }
    if (absf(d->swing) > 0.0f) {
        if (d->portal != -1 && !sub_879A0(d->portal))
            sub_879E0(d->portal);
        if (!(d->flags & 0x2000000)) {
            float step = 1.0f / dword_4E8CEC;
            step *= dword_4E794C;
            step *= 0.15f;
            if (step > absf(d->swing))
                d->swing = 0.0f;
            else
                d->swing -= signf(d->swing) * step;
        }
    }
    if (link) {
        if (d->open > 0.5f) {
            g_pathNodes[link->nodeA].flags |= 0x800000;
            g_pathNodes[link->nodeB].flags |= 0x800000;
            link->flags &= ~0x80000;
        } else {
            g_pathNodes[link->nodeA].flags &= ~0x800000;
            g_pathNodes[link->nodeB].flags &= ~0x800000;
            link->flags |= 0x80000;
        }
    }
    sub_B1F50(p);
    d = p->door;
    if (!(d->flags & 0x1000000))
        p->flags = (p->flags & ~0xC000) | (d->target > 0.0f ? 0 : 0x4000);
}
