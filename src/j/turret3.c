/* 0x247B70 - 0x2493E0: props of kind 0x10000000 that a player gets on, drives and jumps with (MountedGun; the name is an old guess) */
#include "j.h"
#include "game.h"
#include "physics.h"
#include "pool.h"
#include "actors.h"
#include "level.h"
#include "rooms.h"
#include "sound.h"
#include "draw.h"
#include "maths.h"
#include "system.h"
#include "text.h"
#include <math.h>
#include "sqrt.h"
#include "uicalls.h"
#include "paths.h"
#include "propcalls.h"
#include "rules.h"
#include "gamecalls.h"
#include "contact.h"

extern CameraDef unk_51AE50[1];

/* the three kinds, MountedGun.unk00 */
typedef struct MountKind {
    float maxSpeed;             /* 0x00 */
    float maxBack;              /* 0x04 */
    float accel;                /* 0x08 */
    float friction;             /* 0x0C */
    float turn;                 /* 0x10 */
} MountKind;
ASSERT_SIZE(MountKind, 20);
extern MountKind dword_51AF10[];

#define SECONDS()   ((1.0f / dword_4E8CEC) * dword_4E794C)

void sub_14EF40(int player, int);
int  boxInLevel(float *box);

static __forceinline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

/* 1 or -1 */
static __forceinline float signf(float x)
{
    int bits = (*(int *)&x & 0x80000000) | 0x3F800000;
    return *(float *)&bits;
}

static __forceinline float distance(Vec3 *a, Vec3 *b)
{
    float x = a->x - b->x, y = a->y - b->y, z = a->z - b->z;
    return mathSqrt(x * x + y * y + z * z);
}



static void sub_247B70(Prop *p)
{
    MountedGun *d = p->mount;
    unk_51AE50[d->slot].pos.x = p->pos.x;
    unk_51AE50[d->slot].pos.y = p->pos.y;
    unk_51AE50[d->slot].pos.z = p->pos.z;
    unk_51AE50[d->slot].rot.x = p->pos.x;
    unk_51AE50[d->slot].rot.y = p->pos.y;
    unk_51AE50[d->slot].rot.z = p->pos.z;
    unk_51AE50[d->slot].pos.y += 0.5f;
    unk_51AE50[d->slot].rot.x -= 10.0f;
    unk_51AE50[d->slot].rot.y = 0.0f;
    unk_51AE50[d->slot].rot.z = 0.0f;
}

static __inline int roomSeen(int view, int room)
{
    return view < g_numViews ? g_views[view].roomVisible[room] : 0;
}


/* it stands and is slow: 1, and its speed goes down */
int sub_247C60(int body)
{
    Body *b = bodyGet(body);
    MountedGun *d = sub_1656B0(body)->mount;
    float *v = sub_167A10(body);
    if (b->unk000[5] > 0.34f)
        return 0;
    if ((v[0] * v[0]) + (v[1] * v[1]) + (v[2] * v[2]) > 3.0f)
        return 0;
    if (d->state != 4 && d->state != 6 && d->state != 7 && d->state != 5) {
        d->state = 4;
        challengeStatAdd(9, dword_7B0C7C->num, 1.0f);
        d->fallen += SECONDS();
        return 1;
    }
    if (d->speed > 0.0f && d->speed >= dword_51AF10[d->unk00].accel)
        d->speed -= dword_51AF10[d->unk00].accel;
    else if (d->speed < 0.0f && d->speed <= dword_51AF10[d->unk00].accel)
        d->speed += dword_51AF10[d->unk00].accel;
    else
        d->speed = 0.0f;
    return 1;
}

/* room of the camera of a player who uses the gun: from the nearest visible room the gun is in */
int sub_247DA0(Prop *p, Player *player)
{
    float *pos = sub_1679D0(p->body);
    int room = p->roomNum;
    int i, nearest;
    Vec3 delta;
    if (!player->view)
        return room;
    if (p->numRooms > 1) {
        nearest = 999;
        for (i = 0; i < p->numRooms; i++) {
            int depth = S32((char *)dword_7B0CC0 + p->rooms[i] * 12, 0x3BC);
            if (depth < nearest && depth >= 0 && roomSeen(player->view->num, p->rooms[i])
                && sub_87450(p->rooms[i], pos)) {
                nearest = depth;
                room = p->rooms[i];
            }
        }
    }
    delta.x = player->view->unk27C.x - pos[0];
    delta.y = player->view->unk27C.y - pos[1];
    delta.z = player->view->unk27C.z - pos[2];
    room = sub_888A0((Vec3 *)pos, room, &delta, 0);
    if (room)
        player->view->room = room;
    return player->view->room;
}

void sub_247EF0(Prop *p, Prop *user)
{
    MountedGun *d = p->mount;
    if (d->state == 1 || !d->owner) {
        d->prevState = 3;
        d->state = 3;
        d->owner = user;
        playerSetState(user->player, 0x1000);
        sub_247B70(p);
        if (user->player->view)
            sub_CB450(user->player->view, &unk_51AE50[d->slot], p);
        sub_247DA0(p, user->player);
        user->player->unk1574 = 30;
        sub_1B6600(user->chr);
    }
}

void sub_247F90(Prop *p)
{
    MountedGun *d = p->mount;
    Prop *owner;
    d->prevState = d->state;
    owner = d->owner;
    d->state = 1;
    d->speed = 0;
    if (owner) {
        Player *pl = owner->player;
        if (pl && pl->view && pl->state != 0x10) {
            sub_CBCF0(pl->view, 0, owner);
            playerSetState(pl, 2);
            sub_1B6650(pl->prop->chr);
        }
        if (pl->view && (pl->view->flags & 0x10000))
            pl->view->flags &= ~0x10000;
    }
    d->owner = 0;
}

static __forceinline float length(Vec3 *v)
{
    float z = v->z, y = v->y, x = v->x;
    float square = z * z;
    square += x * x;
    square += y * y;
    return mathSqrt(square);
}

/* FORM UNCERTAIN: every byte agrees, but that a block of its own holds the jump and the torque and ends in front of the last step, and that two
   early exits leave the function inside it, are guesses. Shown is only that the torque ends its life earlier than the drive force (0x2480A0, 0x2480D7).
   Drives it, and measures a jump: time, height and distance. */
void sub_248020(Prop *p)
{
    MountedGun *d = p->mount;
    Vec3 force = { 0, 0, 0 };

    {
        Vec3 torque = { 0, 0, 0 };
        float *m = bodyGet(p->body)->unk000;
        float power = 500.0f;
        char time[200];
        char *unit, *text;
        float x;
        int total;
        if (dword_4E8CEC != 50)
            power = 570.0f;
        x = d->unk18 * 3.5f;
        torque.y = 0.0f - x;
        force.x = (0.0f - d->speed * power) * m[0];
        force.y = (0.0f - d->speed * power) * m[1];
        force.z = (0.0f - d->speed * power) * m[2];
        if (force.y > 0.2f)
            force.y *= 1.5f;
        if (!sub_1679A0(p->body) && sub_168090(p->body) < dword_7DE318 - 5) {
            if (g_gameFlags & 0x40) {
                if (!d->jumping) {
                    d->jumping = 1;
                    d->start.x = p->pos.x;
                    d->start.y = p->pos.y;
                    d->start.z = p->pos.z;
                }
                d->height = p->pos.y - d->start.y > d->height ? p->pos.y - d->start.y : d->height;
                x = distance(&p->pos, &d->start);
                d->distance = absf(x);
                d->airTime = dword_7DE318 - sub_168090(p->body);
            }
            if (sub_168090(p->body) < dword_7DE318 - dword_4E8CEC) {
                x = d->unk1C * 3.5f;
                torque.z = 0.0f - x;
                if (absf(torque.y) > 0.0001f)
                    sub_16C6A0(p->body, &torque.x);
            }
            return;
        }
        if (d->airTime > dword_4E8CEC) {
            unit = g_language == 4 ? "m." : sub_3D7B0(6104);
            sub_65040(time, d->airTime);
            text = strFormat("%s %.2f %s, %s %.2f %s, %s %s", sub_3D7B0(5721), d->height, unit, sub_3D7B0(5722), d->distance, unit,
                sub_3D7B0(5720), time);
            sub_12D350(d->owner->player->controller, 2, text, 0.0f);
        }
        if (d->jumping) {
            x = (float)d->airTime;
            if (x > challengeStatGet(7, d->owner->player->controller)) {
                challengeStatSet(7, d->owner->player->controller, x);
                total = (int)challengeStatGet(8, d->owner->player->controller);
                total += d->airTime;
                challengeStatSet(8, d->owner->player->controller, (float)total);
            }
            if (d->distance > challengeStatGet(6, d->owner->player->controller))
                challengeStatSet(6, d->owner->player->controller, d->distance);
            if (d->height > challengeStatGet(5, d->owner->player->controller))
                challengeStatSet(5, d->owner->player->controller, d->height);
        }
        if (!sub_1679A0(p->body))
            sub_168090(p->body);
        d->jumping = 0;
        d->airTime = 0;
        d->height = 0.0f;
        d->distance = 0.0f;
        if (d->state != 3)
            return;
        if (absf(torque.y) > 0.0001f)
            sub_16C6A0(p->body, &torque.x);
    }
    if ((force.z * force.z) + (force.y * force.y) + (force.x * force.x) > 0.0001f)
        sub_16C630(p->body, &force.x);
}

/* it lies on its side, its nose or its back: a button throws it over */

void sub_2484F0(Prop *p, int buttons)
{
    int body = p->body;
    MountedGun *d = p->mount;
    float *m = bodyGet(body)->unk000;
    float mass = bodyMass(body);
    float *v, *centre;
    int state;
    int row;
    Vec3 at, push, axis;
    if ((d->state == 4 || d->state == 6 || d->state == 7 || d->state == 5) && m[5] > 0.807f) {
        d->state = d->prevState;
        d->fallen = 0.0f;
    }
    if (d->speed <= 0.1f && d->state == 4 && (buttons & 0x20) && !d->jumping) {
        if (absf(m[1]) > 0.956f)
            d->state = 5;
        else if (m[9] > 0.0f)
            d->state = 6;
        else
            d->state = 7;
        return;
    }
    if (d->state == 5 || d->state == 6 || d->state == 7) {
        v = sub_167A10(p->body);
        d->fallen += SECONDS();
        sub_167880(body);
        if ((v[0] * v[0]) + (v[1] * v[1]) + (v[2] * v[2]) < 4.0f) {
            centre = sub_1679D0(p->body);
            state = d->state;
            row = state == 5 ? 0 : 2;
            axis.x = m[row * 4 + 0];
            axis.y = m[row * 4 + 1];
            axis.z = m[row * 4 + 2];
            at.x = axis.x * 10.0f;
            at.y = axis.y * 10.0f;
            at.z = axis.z * 10.0f;
            at.x += centre[0];
            at.y += centre[1];
            at.z += centre[2];
            if (state == 6) {
                push.x = m[4] * (mass * -0.3f);
                push.y = m[5] * (mass * -0.3f);
                push.z = m[6] * (mass * -0.3f);
            } else if (state == 7) {
                push.x = m[4] * (mass * 0.3f);
                push.y = m[5] * (mass * 0.3f);
                push.z = m[6] * (mass * 0.3f);
            } else {
                push.x = (signf(m[1]) * mass * -0.3f) * m[4];
                push.y = (signf(m[1]) * mass * -0.3f) * m[5];
                push.z = (signf(m[1]) * mass * -0.3f) * m[6];
            }
            sub_16C820(body, &at, &push);
            at.x -= centre[0];
            at.y -= centre[1];
            at.z -= centre[2];
            at.x *= -1.0f;
            at.y *= -1.0f;
            at.z *= -1.0f;
            at.x += centre[0];
            at.y += centre[1];
            at.z += centre[2];
            push.x *= -1.0f;
            push.y *= -1.0f;
            push.z *= -1.0f;
            sub_16C820(body, &at, &push);
        }
    }
}

/* back to the nearest path node. That the heading is part of a vector follows from its place in the frame, the middle of the space of v. */
void sub_2489D0(Prop *p)
{
    MountedGun *d = p->mount;
    PathNode *node = 0;
    Vec3 angles;            /* only y is used, the heading */
    float m[16];
    int i;
    angles.y = -90.0f;
    if (!(d->flags & 2)) {
        i = sub_9BCF0(&p->pos, 0.0f);
        if (i >= 0) {
            node = pathGetNode(i);
            angles.y = node->heading + 90.0f;
        }
    }
    if (!(d->flags & 2)) {
        Vec3 v;
        float *at;
        if (d->jumping) {
            d->airTime = 0;
            d->distance = 0.0f;
            d->height = 0.0f;
            d->jumping = 0;
        }
        sub_153440(m, angles.y * 0.017453292f);
        sub_165D80(p->body, m, 0);
        sub_165A40(p->body);
        at = sub_1679D0(p->body);
        v.x = node->pos.x - p->pos.x;
        v.y = node->pos.y - p->pos.y;
        v.z = node->pos.z - p->pos.z;
        v.x = at[0] + v.x;
        v.y = at[1] + v.y;
        v.z = at[2] + v.z;
        sub_167CA0(p->body, &v.x);
        sub_165A40(p->body);
        sub_9FBE0(p);
        p->roomNum = node->room;
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = 0.0f;
        sub_167CE0(p->body, &v);
        sub_167BC0(p->body, &v.x);
        sub_16CA00(bodyGet(p->body), 0.0f);
        if (d->owner && d->owner->player) {
            Player *player = d->owner->player;
            sub_247B70(p);
            if (player->view)
                sub_CB450(player->view, &unk_51AE50[d->slot], p);
            sub_247DA0(p, player);
        }
    }
    if (dword_79094C == 11 && (d->flags & 2))
        propFree(p);
}

/* has it left the level? */
void sub_248BE0(Prop *p)
{
    float box[6];
    float x = p->centre.x + p->pos.x, y = p->centre.y + p->pos.y, z = p->centre.z + p->pos.z;
    int i, outside;
    box[3] = x + p->unk1C0.x;
    box[4] = y + p->unk1C0.y;
    box[5] = z + p->unk1C0.z;
    box[0] = x - p->unk1C0.x;
    box[1] = y - p->unk1C0.y;
    box[2] = z - p->unk1C0.z;
    if (dword_79094C == 100) {
        i = 1;
        outside = 1;
        for (; i <= g_numRooms; i++) {
            Room *room = &g_rooms[i];

            if (box[3] > room->least.x && room->most.x > box[0] && box[5] > room->least.z && room->most.z > box[2]) {
                outside = 0;
                break;
            }
        }
        for (i = 0; i < p->numRooms; i++) {
            Room *room = &g_rooms[p->rooms[i]];

            if ((box[0] > room->most.x || room->least.x > box[3])
                && (box[1] > room->most.y || room->least.y > box[4])
                && (box[2] > room->most.z || room->least.z > box[5])) {
                outside = 1;
                break;
            }
        }
        if (outside)
            sub_2489D0(p);
    } else if (dword_79094C == 11 && (!boxInLevel(box) || p->pos.y < -2.97f)) {
        sub_2489D0(p);
    } else if (!boxInLevel(box) && dword_79094C != 101) {
        sub_2489D0(p);
    }
}

/* how far one of the two pedals is pressed; 6 forward, 5 back: a guess */
#define PEDAL(player, which) ((float)(sub_42970((player)->num, which)))

/* handler 3: one tick */
void sub_248D90(Prop *p)
{
    float volume = 0.0f;                /* of the sound */
    float tilt = 0.0f;
    int body = p->body;
    float *v = sub_1679F0(body);
    MountedGun *d;
    int buttons;
    if (!dword_4E7944)
        return;
    d = p->mount;
    if (d->fallen > 3.0f) {
        sub_2489D0(p);
        d->fallen = 0.0f;
    }
    sub_248BE0(p);
    if ((v[0] * v[0]) + (v[1] * v[1]) + (v[2] * v[2]) > 1.0f)
        bodyAddFlags(body, 8);
    else
        bodyClearFlags(body, 8);
    if (d->state >= 3 && d->owner) {
        if (sub_2E4B80(d->owner->player->controller))
            return;
        sub_14EF40(d->owner->player->controller, d->message);
        buttons = padGetButtons(d->owner->player->num);
        if (d->owner->player->state == 16) {
            sub_247F90(p);
            return;
        }
        sub_247C60(body);
        if (d->state > 3)
            sub_2484F0(p, buttons);
        if (!(d->flags & 1) && (padGetButtons(d->owner->player->num) & 0x40)) {
            playerSetState(d->owner->player, 2);
            sub_247F90(p);
        }
        if (d->state == 3) {
            float turn, forward, back, x;
            turn = sub_42970(d->owner->player->num, 1);
            forward = PEDAL(d->owner->player, 6);
            back = PEDAL(d->owner->player, 5);
            if (!(absf(forward) < 0.001f)) {
                d->speed += dword_51AF10[d->unk00].accel * forward;
                if (d->speed > dword_51AF10[d->unk00].maxSpeed)
                    d->speed = dword_51AF10[d->unk00].maxSpeed;
            } else if (!(absf(back) < 0.001f)) {
                x = dword_51AF10[d->unk00].accel * back;
                if (d->speed > 0.0f)
                    d->speed -= x * 0.25f;
                else if (d->speed < 0.0f || sub_1679A0(p->body))
                    d->speed -= x;
                if (d->speed < 0.0f - dword_51AF10[d->unk00].maxBack)
                    d->speed = 0.0f - dword_51AF10[d->unk00].maxBack;
            }
            if (absf(turn) > 0.25f) {
                x = ((absf(turn) - 0.25f) * (1.0f / 0.75f)) * dword_51AF10[d->unk00].turn;
                if (turn < 0.0f)
                    d->unk18 = 0.0f - x;
                else
                    d->unk18 = x;
                tilt = (absf(turn) - 0.25f) * (1.0f / 0.75f);
                if (absf(forward) < 0.001f && !(absf(back) < 0.001f) && d->speed < 0.0f)
                    d->unk18 *= -1.0f;
            } else {
                d->unk18 = 0.0f;
            }
            if (buttons & 0x80)
                sub_21910(946, 20.0f, &p->pos);
            if (d->speed > dword_51AF10[d->unk00].friction)
                d->speed -= dword_51AF10[d->unk00].friction;
            else if (d->speed < 0.0f - dword_51AF10[d->unk00].friction)
                d->speed += dword_51AF10[d->unk00].friction;
            else
                d->speed = 0.0f;
            volume = mathClamp(((length(&p->velocity) * dword_4E8CEC) * 0.1f) * d->lastTick, 0.2f, 1.0f);
            tilt = mathClamp(tilt, 0.0f, (volume - 0.2f) * 1.25f);
        }
        if ((d->state == 3 || d->state == 4) && dword_7DE30C != 5)
            sub_248020(p);
    }
    approachValue(&d->volume, volume, 0.05f);
    d->lastTick = dword_4E7944;
    sub_468A0(&p->sound22C, &p->pos, 3443, d->volume * 1.5f, 50.0f, d->volume * 0.75f + 0.5f, 1);
    if (d->state == 2) {
        float alpha = (d->fade * (1.0f / 3.0f)) * 127.0f;
        if (d->fade >= 3.0f)
            d->state = d->prevState;
        sub_19650(4);
        sub_1ED60(0);
        sub_8F950(p->obj, 0, 0);
        sub_19D40((unsigned int)alpha);
        sub_19D70(15);
        sub_1ED60(1);
        sub_8F950(p->obj, 0, 0);
        d->fade += SECONDS();
        if (d->fade > 3.0f)
            d->fade = 3.0f;
    }
    sub_468A0(&p->sound228, &p->pos, 1535, tilt * 1.5f, 50.0f, 1.0f, 0);
}

void sub_2493E0(Prop *p)
{
    MountedGun *d = poolAlloc(&dword_78B720);
    int type;
    Vec3 v;
    switch (p->modelNum) {
    case 901:
        type = 0;
        break;
    case 2200:
        type = 2;
        break;
    case 2253:
        type = 1;
        break;
    default:
        type = 0;
        break;
    }
    if (!d)
        return;
    d->prop = p;
    d->unk00 = type;
    d->state = 1;
    d->prevState = 1;
    d->owner = 0;
    d->volume = 0.0f;
    d->lastTick = 0;
    p->mount = d;
    d->prop->flags |= 4;
    sub_A5CE0(d->prop, 0, sub_247EF0);
    sub_9FBE0(p);
    if (!p->body)
        p->body = sub_16C170(p, 1);
    switch (type) {
    case 0:
    case 2:
        v.x = 0.0f;
        v.y = -0.268f;
        v.z = 0.0f;
        if (p->body) {
            if (dword_79094C == 68)
                sub_172180(p->body, p, &v, 23, -1, 0x20100800);
            else
                sub_172180(p->body, p, &v, 22, -1, 0x20100800);
        }
        d->message = 3637;
        break;
    case 1:
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = 0.0f;
        if (p->body)
            sub_172180(p->body, p, &v, 22, 26, 0x20100800);
        d->message = 3597;
        break;
    }
    if (p->body && byte_7DE455 == 10) {
        if (dword_79094C != 11)
            return;
        bodyAddFlags(p->body, 0x400000);
    }
    if (dword_79094C == 11)
        S32(d, 0x24) |= 2;
}
