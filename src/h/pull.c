/* a player pulls things from a distance; Prop.pull is how strongly (names are guesses). 0x34E130 - 0x350890 */
#include <math.h>
#include "actors.h"
#include "cpu.h"
#include "draw.h"
#include "effects.h"
#include "game.h"
#include "capsule.h"
#include "level.h"
#include "maths.h"
#include "model.h"
#include "physics.h"
#include "rooms.h"
#include "weapons.h"
#include "nearby.h"
#include "scenes.h"
#include "animcalls.h"
#include "chrcalls.h"
#include "propcalls.h"
#include "hits.h"
#include "boxes.h"
#include "worldcalls.h"
#include "contact.h"

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define LIMIT(x, lo, hi) (MAX(x, lo) > (hi) ? (hi) : MAX(x, lo))
#define SINE(x) dword_7A38A0[(int)((x) * 325.94931f + 0.5f) & 0x7FF]
#define COSINE(x) dword_7A38A0[((int)((x) * 325.94931f + 0.5f) + 512) & 0x7FF]

struct Flare;
int   sub_C15B0(Prop *prop);
void  sub_C1850(Prop *prop);

void sub_34EEE0(Prop *prop);
void sub_351AA0(Ragdoll *r, Vec3 *v);
Prop *sub_D7380(void);

int   sub_3519A0(Ragdoll *ragdoll, Vec3 *pos);
void  sub_3516F0(Ragdoll *ragdoll);
void  sub_1B7260(HeldGun *held, int mode);
void  sub_25B770();
int   sub_25B910(float x, float y, float width, float height, float reach, Prop **prop, float *distance, int);
int   sub_25B7B0(Prop *prop, int, int, float reach);
struct Flare *sub_349320(struct Flare **handle, int player, Vec3 *pos, Vec3 *dir);
void  sub_349390(struct Flare *flare, Vec3 *pos, Vec3 *dir);

static __inline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

/* square root: half the exponent, then one step of Newton */
static __inline float quickSqrt(float x)
{
    float copy = x;
    int bits = (*(int *)&copy >> 1) + 0x1FC00000;
    float guess = *(float *)&bits;

    return (guess * guess + x) / (guess * 2.0f);
}

static __inline float length(float x, float y, float z)
{
    return (float)sqrt((x * x) + (y * y) + (z * z));
}

/* how far a prop is from the eye, within limits, and never further than before */
static void sub_34E130(Player *player, Prop *prop, float least, float most)
{
    Vec3 at;
    float x, y, z, distance;

    at.x = prop->centre.x + prop->pos.x;
    at.y = prop->centre.y + prop->pos.y;
    at.z = prop->centre.z + prop->pos.z;
    x = at.x - player->unk0B4.x;
    y = at.y - player->unk0B4.y;
    z = at.z - player->unk0B4.z;
    distance = quickSqrt(x * x + y * y + z * z);

    player->pullDistance = MIN(most, MAX(least, MIN(player->pullDistance, distance)));
}

/* a pick-up that was thrown: it lies down, and is an ordinary one again when it does not move any more */
void sub_34E260(Prop *prop)
{
    Pickup *pickup = prop->pickup;
    int body = prop->body;

    if (!pickup->holder && !(prop->flags & 0x80000000) && body) {
        if (sub_C15B0(prop) >= 0) {
            sub_34EEE0(prop);
            return;
        }
        if (pickup->kind == 2 && dword_7DE318 - sub_168090(body) < 10) {
            float *m = (float *)bodyGet(body);
            float *axis = 0;

            if (absf(m[5]) > 0.97f)
                axis = &m[8];
            else if (absf(m[9]) > 0.97f)
                axis = &m[4];
            if (axis) {
                Vec3 torque;
                float mass = bodyMass(body);

                torque.x = axis[0] * (mass * 1.66f);
                torque.y = axis[1] * (mass * 1.66f);
                torque.z = axis[2] * (mass * 1.66f);
                sub_16C6A0(body, (float *)&torque);
            }
        }
        if (sub_1679A0(body)) {
            pickup->node = sub_9BCF0(&prop->pos, 0.0f);
            pickup->flags = 1;
            sub_34EEE0(prop);
            sub_A5CE0(prop, 6, 0);
            sub_A5CE0(prop, 3, sub_C1850);
            sub_170ED0(prop);
        }
    }
}

void sub_34E3E0(Prop *prop)
{
    if (prop->body)
        sub_167780(prop);
}

/* direction from the camera to a place on the screen */
static void sub_34E400(Vec3 *out, Player *player, float x, float y)
{
    float square;

    if (player->view) {
        float side;

        side = ((F32(player->view, 0x380) * F32(player->view, 0x370)) * x) * -1.0f;
        out->x = side + (F32(player->view, 0x37C) * F32(player->view, 0x364)) * y;
        side = ((F32(player->view, 0x380) * F32(player->view, 0x374)) * x) * -1.0f;
        out->y = side + (F32(player->view, 0x37C) * F32(player->view, 0x368)) * y;
        side = ((F32(player->view, 0x380) * F32(player->view, 0x378)) * x) * -1.0f;
        out->z = side + (F32(player->view, 0x37C) * F32(player->view, 0x36C)) * y;
    } else {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = 0.0f;
    }
    out->x = player->unk0C0 + out->x;
    out->y = player->unk0C4 + out->y;
    out->z = player->unk0C8 + out->z;
    square = (out->x * out->x) + (out->y * out->y) + (out->z * out->z);
    if (square > 0.0000001f) {
        float inv = divSqrt(1.0f, square);

        out->x = out->x * inv;
        out->y = out->y * inv;
        out->z = out->z * inv;
    }
}

/* the place he pulls to, and the direction and distance to it */
static float sub_34E590(Player *player, Vec3 *place, Vec3 *dir)
{
    Vec3 way;
    float x, y, z, dx, dy, dz, inv;

    sub_34E400(&way, player, player->unkF6C, player->unkF70);
    x = player->pullDistance * way.x + player->unk0B4.x;
    y = player->pullDistance * way.y + player->unk0B4.y;
    z = player->pullDistance * way.z + player->unk0B4.z;
    dx = x - player->unk0B4.x;
    dy = y - player->unk0B4.y;
    dz = z - player->unk0B4.z;
    inv = divSqrt(1.0f, (dx * dx) + (dy * dy) + (dz * dz));
    if (place) {
        place->x = x;
        place->y = y;
        place->z = z;
    }
    if (dir) {
        dir->x = inv * dx;
        dir->y = inv * dy;
        dir->z = inv * dz;
    }
    return inv > 0.0f ? 1.0f / inv : 0.0f;
}

/* the part of a character that lies closest to the line he aims along, -1 none */
static int sub_34E6B0(Prop *prop, Player *player)
{
    Chr *chr = prop->chr;
    ObjInst *obj = prop->obj;
    int *model = (int *)obj->model;
    RoomMesh *parts = (RoomMesh *)model - model[0];
    float best = 3.4028235e38f;
    int found = -1;
    Vec3 way, from, to;
    Mtx inverse, m;
    int i;

    sub_34E400(&way, player, player->unkF6C, player->unkF70);
    from.x = player->unk0B4.x - prop->pos.x;
    from.y = player->unk0B4.y - prop->pos.y;
    from.z = player->unk0B4.z - prop->pos.z;
    sub_A14B0(&m, prop, 0, 0);
    sub_1530E0(&inverse, &m);
    matTransformPoint(&inverse, &from);
    matTransformPoint(&inverse, &way);
    to.x = way.x * 50.0f + from.x;
    to.y = way.y * 50.0f + from.y;
    to.z = way.z * 50.0f + from.z;
    for (i = 0; i < model[0]; i++) {
        if (FIELD(int *, obj->bones, 0x5C)[i] == 4 && !(chr->limbsOff & 0x40)) {
            char *capsule = (char *)parts[i].box2;

            if (capsule) {
                Vec3 a, b, onLine, onPart;
                float distance;

                a.x = F32(capsule, 0x00);
                a.y = F32(capsule, 0x04);
                a.z = F32(capsule, 0x08);
                b.x = F32(capsule, 0x0C);
                b.y = F32(capsule, 0x10);
                b.z = F32(capsule, 0x14);
                matTransformPoint(&obj->mtx[U16(capsule, 0x1C) * 16], &a);
                matTransformPoint(&obj->mtx[U16(capsule, 0x1E) * 16], &b);
                distance = sub_494E0(&from, &to, &a, &b, &onLine, &onPart);
                if (distance < best) {
                    best = distance;
                    found = i;
                }
            }
        }
    }
    return found;
}

/* 1 when nothing stands between the camera and a prop */
int sub_34E920(int unused, Prop *prop)
{
    if (prop->kind == 0x40 || prop->kind == 0x800 || prop->kind == 0x20000) {
        Vec3 at, dir;
        int flags = prop->flags & 0x60;

        at.x = prop->centre.x + prop->pos.x;
        at.y = prop->centre.y + prop->pos.y;
        at.z = prop->centre.z + prop->pos.z;
        prop->flags &= ~flags;
        dir.x = at.x - dword_7B0CC0->unk27C.x;
        dir.y = at.y - dword_7B0CC0->unk27C.y;
        dir.z = at.z - dword_7B0CC0->unk27C.z;
        if (sub_88C60(dword_7B0CC0->room, &dword_7B0CC0->unk27C, &dir, 0, 0, 0, 0, 0x2010070, 24, 0)) {
            prop->flags |= flags;
            return 0;
        }
        prop->flags |= flags;
        return 1;
    }
    return prop == sub_88C60(dword_7B0CC0->room, &dword_7B0CC0->unk27C, &dword_7B0CC0->unk334, 1, 0, 0, 0, 0x2010030, 24, 0);
}

/* 1 when a place on the screen lies in the box of a prop; twice as large for small things */
int sub_34EA40(int unused, Prop *prop, float x, float y)
{
    int x0, y0, x1, y1;
    float depth;

    sub_A4D70(prop, &x0, &y0, &x1, &y1, &depth, 0);
    if (prop->kind == 0x40 || prop->kind == 0x800 || prop->kind == 0x20000) {
        int w = (x1 - x0) >> 1;
        int h = (y1 - y0) >> 1;

        x0 -= w;
        x1 += w;
        y0 -= h;
        y1 += h;
    }
    return x >= x0 && x <= x1 && y >= y0 && y <= y1;
}

static __inline int isLoose(Pickup *pickup)
{
    if (pickup->kind == 2 || pickup->kind == 8 || pickup->kind == 16 || pickup->kind == 64)
        return 1;
    return 0;
}

/* 1 when a prop can be pulled by the player who aims */
int sub_34EB00(int unused, Prop *prop)
{
    int can;

    if (dword_7B0C7C && dword_7B0C7C->state == 2 && dword_7B0C7C->prop->chr->unk094 == 56) {
        if (prop->kind != 0x40 && prop->kind != 8) {
            if (!(S32(prop->def, 0x28) & 0x100000) && (!prop->body || !(bodyGetFlags(prop->body) & 0x800000)))
                return 0;
            if ((S32(prop->def, 0x28) & 0x400000) && prop->health <= 0.0f && prop->maxHealth > 0.0f)
                return 0;
        }
        if (prop->body && (bodyGetFlags(prop->body) & 0x400000))
            return 0;
        switch (prop->kind) {
        case 4:
            return 0;
        case 0x40:
            if (!isLoose(prop->pickup))
                return 0;
            can = 1;
            break;
        case 8:
            {
                Chr *chr = prop->chr;

                can = ((unsigned int)(chr->def ? chr->def->flags58 : 0) >> 22) & 1;
                break;
            }
        case 0x20000:
            can = ((unsigned int)S32(prop->data, 0x10) >> 6) & 1;
            break;
        default:
            can = prop->body != 0;
            break;
        case 1:
        case 0x80:
        case 0x200:
        case 0x800:
        case 0x400000:
            can = 1;
            break;
        }
        return can;
    }
    return 0;
}

/* how much a prop counts when several are in reach */
float sub_34ECB0(int unused, Prop *prop)
{
    float value = 0.0f;

    switch (prop->kind) {
    case 0x200:
        value = 0.55f;
        break;
    case 0x40:
        value += 0.4f;
    case 0x800:
        value += 0.35f;
        break;
    case 8:
        value = 0.2f;
        break;
    case 0x400000:
        value = 0.5f;
        break;
    case 0x20000:
        value = 0.45f;
        break;
    }
    return value * 20.0f;
}

static __inline Prop *propOf(unsigned int *id)
{
    Prop *prop;

    if (!*id)
        return 0;
    prop = &g_props[*id >> 22];
    if (prop->id != *id) {
        *id = 0;
        return 0;
    }
    return prop;
}

/* a character that is pulled comes apart, or a piece of one does (guess) */
void sub_34ED70(Prop *prop, struct Contact *contact, float unused)
{
    Vec3 up, at;
    Ragdoll *ragdoll = 0;
    Chr *chr = 0;

    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    if (prop->kind == 8) {
        chr = prop->chr;
        ragdoll = chr->ragdoll;
    } else if (prop->kind == 0x20000000) {
        Prop *owner;

        ragdoll = prop->data;
        owner = propOf(&ragdoll->propId);
        if (owner->kind == 8)
            chr = owner->chr;
    }
    if (ragdoll) {
        int body;

        if (sub_351740(ragdoll))
            return;
        body = sub_3519A0(ragdoll, &at);
        if (!(bodyGetFlags(body) & 0x1000000))
            return;
        if (contact) {
            Vec3 speed;

            sub_166060(body, (Vec3 *)contact, &speed);
            if ((F32(contact, 0x0C) * speed.x) + (F32(contact, 0x10) * speed.y) + (F32(contact, 0x14) * speed.z) < 1.0f)
                return;
            up.x = F32(contact, 0x0C);
            up.y = F32(contact, 0x10);
            up.z = F32(contact, 0x14);
        }
    }
    sub_EFBD0(18, 23, &at, &up, 0, 0, 0.0f, 1);
    if (chr)
        sub_3516F0(ragdoll);
    else
        propFree(prop);
}

/* nobody pulls it any more */
void sub_34EEE0(Prop *prop)
{
    int joint = sub_16B8C0('tk_j');

    prop->pull = 0.0f;
    if (prop->puller) {
        Prop *puller = propOf(&prop->puller);

        prop->puller = 0;
        if (puller && puller->player && puller->player->pulled == prop->id) {
            puller->player->pullDistance = 50.0f;
            puller->player->pulled = 0;
            puller->player->pulledPart = -1;
        }
    }
    if (joint != -1)
        jointFree(joint);
    if (prop->kind == 0x40 && !(prop->flags & 0x80000000)) {
        if (prop->pickup->holder)
            sub_A5CE0(prop, 6, 0);
        else
            sub_A5CE0(prop, 6, sub_34E260);
        sub_A5CE0(prop, 3, sub_C1850);
    } else {
        sub_A5CE0(prop, 6, 0);
    }
}

/* the damage that pulling does */
static void sub_34EFF0(Prop *prop)
{
    Vec3 place, dir;
    Damage hit;

    sub_34E590(dword_7B0C7C, &place, &dir);
    sub_B91F0(&hit);
    hit.position = &place;
    hit.unk24 = 23;
    hit.type = 36;
    hit.amount = prop->pull * dword_4E794C * 40.0f;
    hit.unk2C = &dir;
    hit.target = prop;
    hit.weapon = hit.attacker = dword_7B0C7C->prop;
    sub_BB6C0(&hit);
}

/* less with each tick in which it is not pulled */
#define PULL_LESS(prop, rate) \
    if (!(((prop)->flags018 | (prop)->unk008) & 0x10)) \
        (prop)->pull -= MAX(0.001f, (prop)->pull * dword_4E794C * (rate));

/* it trembles */
void sub_34F080(Prop *prop)
{
    float m[16];
    Vec3 at;
    int i;

    PULL_LESS(prop, 0.05f)
    if (prop->pull <= 0.0f) {
        sub_34EEE0(prop);
        return;
    }
    at.x = (SINE((float)dword_7DE318 * 0.2f) * prop->pull * 0.05f) / MAX(prop->unk1C0.x * 2.0f, 1.0f);
    at.y = (COSINE((float)dword_7DE318 * 0.33f) * prop->pull * 0.05f) / MAX(prop->unk1C0.z * 2.0f, 1.0f);
    matFromEuler(m, at.x, 0.0f, at.y);
    at.x = prop->unk1C0.x;
    at.y = 0.0f;
    at.z = prop->unk1C0.z;
    matRotateVec(m, &at);
    matSetPosition(m, 0.0f, absf(at.y), 0.0f);
    for (i = 0; i < S32(prop->obj->model, 4); i++)
        sub_153650(&prop->obj->mtx[i * 16], m);
    sub_167F90(prop);
}

/* a unit shakes */
void sub_34F280(Prop *prop)
{
    Unit *unit = prop->unit;

    PULL_LESS(prop, 0.05f)
    if (prop->pull <= 0.0f) {
        if (unit->state == 12)
            unit->state = 4;
        unit->unk4C = 0.0f;
        unit->unk50 = 0.0f;
        sub_34EEE0(prop);
    } else if (unit->flags & 0x40) {
        unit->unk4C = (SINE((float)dword_7DE318 * 0.5f) * prop->pull * 0.080000006f) * 57.295776f;
        unit->unk50 = (SINE((float)dword_7DE318 * 0.53125f) * prop->pull * 0.080000006f) * 57.295776f;
    } else {
        unit->unk4C = (SINE((float)dword_7DE318 * 0.8f) * prop->pull * 0.05f) * 57.295776f;
        if (absf(unit->unk38) > 0.0f || absf(unit->unk34) > 0.0f)
            unit->unk1C = LIMIT(unit->unk1C, unit->unk34, unit->unk38);
        unit->unk50 = (SINE((float)dword_7DE318 * 0.85f) * prop->pull * 0.05f) * 57.295776f;
        if (absf(unit->unk40) > 0.0f || absf(unit->unk3C) > 0.0f)
            unit->unk24 = LIMIT(unit->unk24, unit->unk3C, unit->unk40);
    }
}

void sub_34F540(Prop *prop)
{
    PULL_LESS(prop, 0.06f)
    if (prop->pull <= 0.0f)
        sub_34EEE0(prop);
}

/* a prop with a body flies to the player, then hangs in front of him on a joint. One of kind 0x40 is taken when it has arrived.
   NONMATCHING: 6 instructions: x of the first difference is loaded before z, in the original last, and x of the last sum begins with the body's place.
   300 made-up valid records the same, 476 of 478 instructions executed, 50 of 51 planted mistakes seen (not: 0.2 for the distance 0.15 at which it has arrived).
   Differential test, seeds 1, 77, 5303: INCOMPLETE (38, 87 and 5% of the code reached), 360 runs each the same, none different */
void sub_34F5B0(Prop *prop)
{
    Prop *puller;
    Player *player;
    float seconds, mass, root, least, most, square;
    float *pos;
    Vec3 way;
    float x, y, z;

    if (prop->pull <= 0.0f || (prop->flags & 0x80000000) || !(puller = propOf(&prop->puller))) {
        sub_34EEE0(prop);
        return;
    }
    player = puller->player;
    seconds = (1.0f / dword_4E8CEC) * dword_4E794C;
    pos = sub_1679D0(prop->body);
    mass = bodyMass(prop->body);
    root = quickSqrt(quickSqrt(mass));
    least = MAX(0.5f, max3(prop->unk1C0.x, prop->unk1C0.y, prop->unk1C0.z) * 2.0f) + 0.5f;
    PULL_LESS(prop, 0.05f)
    x = player->unk0B4.x - pos[0];
    y = player->unk0B4.y - pos[1];
    z = player->unk0B4.z - pos[2];
    way.x = x;
    way.y = y;
    way.z = z;
    square = (x * x) + (y * y) + (z * z);
    if ((g_gameFlags & 0x40) && dword_79094C == 78)
        most = 20.0f;
    else
        most = 7.0f;
    if (square > (most + least) * (most + least)) {
        float inv = divSqrt(1.0f, square);
        float force;

        way.x = inv * x;
        way.y = inv * y;
        way.z = inv * z;
        force = (1.0f - (1.0f / inv - most) / (50.0f - most)) * root * 300.0f;
        way.x *= force;
        way.z *= force;
        way.y = mass * 5.8860006f;
        sub_16C630(prop->body, &way.x);
    } else {
        int joint = sub_16B8C0('tk_j');
        float rate = prop->kind == 0x40 ? 26.0f : 18.0f;
        float span, along, part, force;
        Vec3 place, step;

        player->pullDistance += (least - player->pullDistance) / (most - least) * rate * seconds;
        sub_34E130(player, prop, least, most);
        player->pullDistance = sub_34E590(player, &place, &way);
        if (prop->kind == 0x40) {
            Pickup *pickup = prop->pickup;

            if (absf(least - player->pullDistance) < 0.15f) {
                if (!pickup->holder && sub_C15B0(prop) < 0) {
                    pickup->unk10 |= 0x10;
                    sub_C1360(prop, puller);
                    pickup->unk10 &= ~0x10;
                }
                sub_34EEE0(prop);
                return;
            }
        }
        step.x = place.x - pos[0];
        step.y = place.y - pos[1];
        step.z = place.z - pos[2];
        square = (step.x * step.x) + (step.y * step.y) + (step.z * step.z);
        along = player->unk0C0 * step.x;
        along += player->unk0C4 * step.y;
        along += player->unk0C8 * step.z;
        if (square <= 1.1920929e-7f) {
            step.x = 0.0f;
            step.y = 0.0f;
            step.z = 0.0f;
        } else {
            float speed;
            Vec3 ahead;         /* the part along the view; a vector of its own in the PS2 demo, the name is ours */

            ahead.x = player->unk0C0 * along;
            ahead.y = player->unk0C4 * along;
            ahead.z = player->unk0C8 * along;
            speed = ((1.0f / dword_4E8CEC) * square) * 55.0f;
            speed = 3.0f > speed ? speed : 3.0f;

            step.x = divSqrt(speed, square) * step.x + ahead.x;
            step.y = divSqrt(speed, square) * step.y + ahead.y;
            step.z = divSqrt(speed, square) * step.z + ahead.z;
        }
        sub_167880(prop->body);
        if (joint == -1) {
            joint = sub_16B1C0(prop->body, 0, pos);
            sub_16B850(joint, 'tk_j');
        }
        step.x += pos[0];
        step.y += pos[1];
        step.z += pos[2];
        sub_16B300(joint, 1, &step.x);
        span = MAX(most - least, 0.0f);
        part = (((span * 0.5f - (player->pullDistance - least)) / (span * 0.5f)) * 0.5f) + 0.5f;
        part = MAX(0.0f, MIN(1.0f, part));
        part = part * part;
        force = (1.0f - part) * 0.02f + part * 0.4f;
        if (sub_1656D0(prop->body)) {
            float grip = sub_168040(prop->body);
            float t = (MIN(0.5f, grip) * 2.0f) * force;

            force = MAX(0.001f, t);
        }
        sub_16B830(joint, force);
        sub_16B7E0(joint, 0.05f);
        if (!((prop->unk008 | prop->flags018) & 0x10)) {
            float v = (prop->pull * 4000.0f) / root;

            place.x = v * way.x;
            place.y = v * way.y;
            place.z = v * way.z;
            sub_16C8F0(prop->body, &place);
            bodySetFlags(prop->body, (bodyGetFlags(prop->body) & ~0x4000) | 0x1000000);
            prop->pull = 0.0f;
        } else {
            bodyAddFlags(prop->body, 0x4000);
        }
    }
    if (prop->pull <= 0.0f) {
        sub_34EEE0(prop);
        bodyClearFlags(prop->body, 0x4000);
    }
}

/* a door rattles */
void sub_34FDB0(Prop *prop)
{
    Door *door = prop->door;

    PULL_LESS(prop, 0.05f)
    if (prop->pull <= 0.0f) {
        door->flags &= ~0x2000000;
        sub_34EEE0(prop);
        return;
    }
    door->flags |= 0x2000000;
    F32(door, 0x28) += (1.0f / dword_4E8CEC) * SINE((float)dword_7DE318 * 0.73f) * prop->pull * 0.41f;
    F32(door, 0x28) += (1.0f / dword_4E8CEC) * COSINE((float)dword_7DE318 * 0.81f) * prop->pull * 0.27f;
}

void sub_34FEF0(Prop *prop)
{
    if (!prop->handler[6])
        sub_A5CE0(prop, 6, sub_34F080);
}

void sub_34F5B0(Prop *prop);
void sub_350320(Prop *prop);

void sub_34FF10(Prop *prop)
{
    if (!prop->handler[6])
        sub_A5CE0(prop, 6, sub_34F5B0);
}

/* a pick-up comes loose */
void sub_34FF30(Prop *prop)
{
    if (!prop->handler[6]) {
        Pickup *pickup = prop->pickup;

        if (!(pickup->rule->flags & 0x80) && sub_16C020(1)) {
            if (objFromId(&prop->puller))
                sub_34FF10(prop);
            else
                sub_A5CE0(prop, 6, sub_34E260);
            sub_A5CE0(prop, 3, 0);
            pickup->flags = 1;
            pickup->unkC0 = 3;
            pickup->flightTime = 0;
            pickup->unk10 |= 8;
            if (!prop->body) {
                int shape = -1;

                if (pickup->kind == 2) {
                    int weapon = dword_4FA128[pickup->type].weapons[1];

                    if (!sub_1B56A0(16, weapon, 0, 0, (int)&shape))
                        shape = (U8(&off_4F9BAC[weapon], 0x0C) & 1) ? 5 : 6;
                } else {
                    shape = 7;
                }
                if (!sub_167D20((int *)prop->obj->model, shape) && sub_167D20((int *)prop->obj->model, -1))
                    shape = -1;
                prop->body = sub_16C170(prop, 1);
                if (prop->body) {
                    sub_172760(prop->body, prop, 2, shape, 0x800000);
                    sub_16B790(prop->body, 4, -15);
                }
            }
            sub_A5CE0(prop, 2, sub_34E3E0);
            if (prop->body)
                sub_167880(prop->body);
        }
    }
}

void sub_3500D0(Prop *prop)
{
    if (!prop->handler[6]) {
        Unit *unit = prop->unit;

        if (!(unit->flags & 0x40) && !sub_242EE0(prop) && !sub_242EC0(prop))
            unit->state = 12;
        sub_A5CE0(prop, 6, sub_34F280);
    }
}

void sub_350120(Prop *prop)
{
    if (!prop->handler[6])
        sub_A5CE0(prop, 6, sub_34FDB0);
}

/* something that is used from a distance once it is pulled strongly enough */
void sub_350140(Prop *prop)
{
    void *data = prop->data;

    if (!prop->handler[6])
        sub_A5CE0(prop, 6, sub_34F540);
    if (prop->pull >= 0.25f) {
        if (S32(data, 0x10) & 0x100)
            prop->pull = 0.0f;
        if (!(S32(data, 0x10) & 0x80)) {
            if (!(S32(data, 0x10) & 0x100))
                S32(data, 0x10) |= 0x80;
            if (prop->handler[0])
                prop->handler[0](prop, (int)objFromId(&prop->puller));
        }
    } else if (S32(data, 0x10) & 0x400) {
        S32(data, 0x10) &= ~0x80;
    }
}

/* what the player aims at becomes the one he pulls; 0: nothing */
int sub_3501E0(Player *player)
{
    Prop *prop;
    float distance;

    player->pullFlare = 0;
    sub_25B770(sub_34EB00, sub_34EA40, 0, sub_34ECB0, sub_34E920);
    if (sub_25B910(player->unkF6C, player->unkF70, 80.0f, 80.0f, 50.0f, &prop, &distance, 0)) {
        Chr *chr = prop->kind == 8 ? prop->chr : 0;

        if (chr && chr->unk044 == 1)
            player->pulledPart = sub_34E6B0(prop, player);
        else
            player->pulledPart = -1;
        if (!chr || player->pulledPart >= 0 || sub_3520B0(&chr->ragdoll) || ((chr->def ? chr->def->flags58 : 0) & 0x400000)) {
            sub_25B770(0, 0, 0, 0, 0);
            player->pullDistance = distance;
            player->pulled = prop->id;
            return 1;
        }
    }
    sub_25B770(0, 0, 0, 0, 0);
    return 0;
}

void sub_350300(Prop *prop)
{
    sub_34ED70(prop, 0, 0.0f);
}
/* a character, or a piece of one, hangs on a joint that follows the aim; a whole one is made into pieces first */
void sub_350320(Prop *prop)
{
    Chr *chr = prop->chr;
    Prop *puller;
    Player *player;

    if (prop->pull <= 0.0f || (prop->flags & 0x80000000) || !(puller = propOf(&prop->puller))) {
        sub_34EEE0(prop);
        return;
    }
    player = puller->player;
    PULL_LESS(prop, 0.03f)
    if (sub_3520B0(&chr->ragdoll)) {
        int joint = sub_16B8C0('tk_j');
        int body;
        float distance, force;
        Vec3 at, place, dir;

        sub_34E130(player, prop, 4.0f, 50.0f);
        body = sub_3519A0(chr->ragdoll, &at);
        sub_3516A0(chr->ragdoll);
        player->pullDistance = sub_34E590(player, &place, &dir);
        distance = quickSqrt((length(place.x - player->unk0B4.x, place.y - player->unk0B4.y, place.z - player->unk0B4.z)));
        if (joint == -1) {
            joint = sub_16B1C0(body, 0, &at.x);
            sub_16B850(joint, 'tk_j');
        }
        force = (25.0f - player->pullDistance) * 0.125f;
        force = MAX(0.0f, MIN(1.0f, force));
        force = (1.0f - force) * 0.04f + force * 0.12f;
        if (distance - player->pullDistance <= 0.1f && sub_1656D0(body)) {
            float mass = sub_168040(body);

            float t = (MIN(0.5f, mass) * 2.0f) * force;

            force = MAX(0.002f, t);
        }
        sub_16B300(joint, 1, &place.x);
        sub_16B830(joint, force);
        sub_16B7E0(joint, 0.07f);
        if (!((prop->unk008 | prop->flags018) & 0x10)) {
            Vec3 push;

            push.x = (prop->pull * 1300.0f) * dir.x;
            push.y = (prop->pull * 1300.0f) * dir.y;
            push.z = (prop->pull * 1300.0f) * dir.z;
            sub_351AA0(chr->ragdoll, &push);
            bodySetFlags(body, (bodyGetFlags(body) & ~0x4000) | 0x1000000);
            prop->pull = 0.0f;
        } else {
            bodyAddFlags(body, 0x4000);
        }
        if (prop->pull <= 0.0f) {
            sub_34EEE0(prop);
            bodyClearFlags(body, 0x4000);
        }
        return;
    }
    if (chr->unk044 == 1) {
        if (player->pulledPart == -1 || prop->pull <= 0.0f) {
            sub_34EEE0(prop);
            return;
        }
        if (prop->pull >= 0.99f) {
            Prop *piece;

            sub_D6A90(player->pulledPart);
            sub_34EFF0(prop);
            piece = sub_D7380();
            if (piece) {
                Vec3 way;

                sub_34EEE0(prop);
                way.x = piece->pos.x - player->unk0B4.x;
                way.y = piece->pos.y - player->unk0B4.y;
                way.z = piece->pos.z - player->unk0B4.z;
                player->pullDistance = (length(way.x, way.y, way.z));
                player->pulled = piece->id;
                player->pulledPart = -1;
                piece->puller = player->prop->id;
                piece->pull = prop->pull;
            }
        }
        return;
    }
    if (prop->pull <= 0.0f)
        sub_34EEE0(prop);
    if (!(chr->flags24 & 8) && (chr->flags10 & 1) && chr->flags10 != 0x200000000) {
        chr->flagsAB8 = chr->flags10;
        sub_17570(chr, 0x200000000);
    }
    if (prop->pull > 0.5f) {
        int kind = S32(chr->def, 0x80);
        int owner;

        if (kind >= 0 || sub_12E10(S32(chr->prop->obj->skeleton, 4))) {
            if (kind < 0)
                kind = 0;
            owner = sub_351580();
            if (owner != -1) {
                chr->ragdoll = sub_352200(prop, owner, kind);
                if (chr->ragdoll)
                    sub_5BC20(prop, owner, 0.1f, 1.0f, sub_5A180(prop));
                else
                    sub_3515A0(owner);
            }
        }
        if (sub_3520B0(&chr->ragdoll)) {
            if (chr->type48 == 67) {
                Vec3 at;
                int body;

                body = sub_3519A0(chr->ragdoll, &at);
                sub_165D50(body, 0, sub_34ED70);
                sub_A5CE0(prop, 13, sub_350300);
            }
            sub_17570(chr, 1);
        }
    }
}

void sub_350890(Prop *prop)
{
    if (!prop->handler[6])
        sub_A5CE0(prop, 6, sub_350320);
}

/* one tick of the gun that pulls */
void sub_3508B0(Gun *gun, HeldGun *held, int unused, int point)
{
    Player *player = dword_7B0C7C;
    float dt = (1.0f / dword_4E8CEC) * dword_4E794C;
    Prop *who = player->prop;
    Prop *prop;
    float pull;
    Vec3 from;

    if (player->controller >= 0 && player->view && (player->view->flags & 4)) {
        sub_1BB030(gun, point, &from);
        sub_1BB2F0(player, gun, 0);
    } else {
        sub_1B7260(held, 0);
        from.x = F32(held, 0);
        from.y = F32(held, 4);
        from.z = F32(held, 8);
    }
    if (!S32(gun, 0x60) || !(prop = propOf(&player->pulled))) {
        if (!sub_3501E0(player))
            return;
        prop = propOf(&player->pulled);
        if (!prop)
            return;
    }
    if (!sub_25B7B0(prop, S32(player, 0xF6C), S32(player, 0xF70), 50.0f)) {
        player->pulled = 0;
        player->pullDistance = 50.0f;
        return;
    }
    {
        Vec3 to;
        struct Flare *flare = player->pullFlare;

        to.x = prop->centre.x + prop->pos.x;
        to.y = prop->centre.y + prop->pos.y;
        to.z = prop->centre.z + prop->pos.z;
        if (flare)
            sub_349390(flare, &from, &to);
        else
            flare = sub_349320(&player->pullFlare, player->controller, &from, &to);
        player->pullFlare = flare;
    }
    if (!propOf(&prop->puller))
        prop->puller = who->id;
    pull = dt * 1.6666666f + prop->pull;
    prop->pull = MAX(0.0f, MIN(1.0f, pull));
    prop->flags018 |= 0x10;
    if ((prop->flags & 0x10) && (prop->flags09C & 0x8000000))
        sub_34EFF0(prop);
    switch (prop->kind) {
    case 8:
        sub_350890(prop);
        break;
    case 4:
        sub_350120(prop);
        break;
    case 0x40:
        sub_34FF30(prop);
        break;
    case 1:
    case 0x80:
    case 0x400000:
        if (prop->body)
            sub_34FF10(prop);
        else
            sub_34FEF0(prop);
        break;
    case 0x20000:
        if (prop->body)
            sub_34FF10(prop);
        else
            sub_350140(prop);
        break;
    case 0x200:
        sub_3500D0(prop);
        break;
    default:
        if (prop->body)
            sub_34FF10(prop);
        break;
    }
}
