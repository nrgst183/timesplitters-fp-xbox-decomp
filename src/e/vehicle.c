#include <stdio.h>
#include <string.h>
#include <math.h>
#include "actors.h"
#include "weapons.h"
#include "game.h"
#include "level.h"
#include "maths.h"
#include "random.h"
#include "physics.h"
#include "rooms.h"
#include "sound.h"
#include "cpu.h"
#include "system.h"
#include "net.h"
#include "effects.h"
#include "text.h"
#include "vehicle.h"
#include "hud.h"
#include "chrcalls.h"
#include "propcalls.h"
#include "worldcalls.h"
#include "contact.h"
#include "nearby.h"
#include "curves.h"


void sub_10E1D0(int *);
char *sub_3F7C0(int number);                                 /* its ending as an ordinal number (guess) */
void sub_17A2E0(Prop *obj, int on);
void sub_21BC00(Prop *prop, Damage *hit);
int *sub_1B5660(WeaponDef *def, int mode);
int  sub_29FE20(Prop *prop);
int sub_179130(Prop *obj, Prop *rider, VehicleInput *input);

static __inline float signOf(float x)
{
    int bits = (*(int *)&x & 0x80000000) | 0x3F800000;
    return *(float *)&bits;
}

static __forceinline float cosTurn(float x)
{
    x *= 325.94931f;
    return dword_7A38A0[((int)(x + 0.5f) + 512) & 0x7FF];
}

static __inline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

#define SQ(x) ((x) * (x))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((b) < (a) ? (a) : (b))
#define HYPOTENUSE(a, b) ((float)sqrt((SQ(a) + SQ(b))))


Seat *sub_17A120(Chr *chr);

/* object handles: the top 10 bits index a 744-byte slot whose +44 must equal the handle */
static __forceinline Prop *resolve(unsigned int *handle)
{
    if (*handle) {
        Prop *slot = &g_props[*handle >> 22];
        if (slot->id == *handle)
            return slot;
        *handle = 0;
    }
    return 0;
}

/* the same as resolve, with an early return: sub_177250, and sub_17CE00 has both */
static __forceinline Prop *findProp(unsigned int *handle)
{
    Prop *slot;

    if (!*handle)
        return 0;
    slot = &g_props[*handle >> 22];
    if (slot->id != *handle) {
        *handle = 0;
        return 0;
    }
    return slot;
}

void sub_172C10(Prop *obj, int i, int value)
{
    ((int *)obj->data)[319 + i] = value;
}

/* not in the middle of anything else: a player in one of these states cannot get in */
static int sub_172C30(int state)
{
    if (state == 0x10 || state == 0x20 || state == 0x40 || state == 0x80 || state == 0x100
        || state == 0x200 || state == 0x400 || state == 0x1000 || state == 0x2000 || state == 0x8000)
        return 0;
    return 1;
}

/* the seats one after another: the seat of *next, which goes on to the one behind it */
Seat *sub_172C80(Prop *obj, int *next)
{
    Vehicle *v = (Vehicle *)obj->data;
    Seat *seat;

    *next = MIN(v->numSeats - 1, MAX(0, *next));
    seat = &v->seat[*next];
    *next = (*next + 1) % v->numSeats;
    return seat;
}

void sub_1764F0(Prop *obj)
{
    int flags = ((int *)obj->data)[91];
    if (flags)
        obj->obj->shownParts |= flags;
}

void sub_176510(Prop *obj)
{
    int flags = ((int *)obj->data)[92];
    if (flags)
        obj->obj->shownParts |= flags;
}

int *sub_177910(Prop *obj)
{
    return &((int *)obj->data)[364];
}

PathState *sub_177920(Prop *obj)
{
    return &((Vehicle *)obj->data)->path;
}

void sub_177930(Prop *obj, float value)
{
    ((float *)obj->data)[575] = value;
}

int sub_177950(Prop *obj)
{
    return ((int *)obj->data)[22];
}

int sub_177E90(Prop *obj)
{
    int *v = (int *)obj->data;
    return v[347] >= 0 && v[350] >= 0 && v[351] >= 0;
}

void sub_177EC0(Prop *obj, int a, int b, int c)
{
    int *v = (int *)obj->data;
    v[346] = 0;
    v[347] = a;
    v[348] = -1;
    v[349] = 1;
    v[350] = b;
    v[351] = c;
    v[352] = 18;
    v[353] = -1;
    v[354] = -1;
}

int sub_1766E0(Prop *obj, int seat)
{
    unsigned int *h = (unsigned int *)((char *)obj->data + seat * 52 + 112);
    if (resolve(h))
        return 0;
    return 1;
}

int sub_17A200(Prop *obj)
{
    int i, n;
    int *v = (int *)obj->data;
    for (i = 0, n = 0; i < v[80]; i++)
        if (resolve((unsigned int *)&v[28 + i * 13]))
            n++;
    return n;
}

/* there is a free seat in a vehicle that can be entered */
int sub_17A260(Prop *obj)
{
    Vehicle *v = (Vehicle *)obj->data;
    int i;

    if (v->state == 1 || v->state == 2 || v->state == 3 || v->state == 4 || (v->flags & 0x10))
        return 0;
    for (i = 0; i < v->numSeats; i++)
        if (!resolve(&v->seat[i].rider))
            return 1;
    return 0;
}

Prop *sub_176A40(Prop *obj, Prop *rider, int seat)
{
    char *data = (char *)obj->data;
    Prop *old = resolve((unsigned int *)(data + seat * 52 + 112));
    if (old)
        return old;
    *(int *)(data + seat * 52 + 112) = rider->id;
    rider->unk032 = 2;
    return rider;
}

/* does the character of a player sit in a vehicle? */
int sub_179F00(Player *player)
{
    Chr *chr = (Chr *)player->prop->data;

    if (chr) {
        Prop *vehicle = resolve(&chr->unkC08);
        if (vehicle) {
            Vehicle *v = (Vehicle *)vehicle->data;
            int i;
            for (i = 0; i < v->numSeats; i++)
                if (v->seat[i].rider == chr->prop->id)
                    return 1;
        }
    }
    return 0;
}

/* somebody sits in a seat of kind 0, the driver's (guess) */
int sub_179F70(Prop *obj, Prop **driver)
{
    Vehicle *v = (Vehicle *)obj->data;
    int i;

    for (i = 0; i < v->numSeats; i++) {
        if (v->seat[i].rider && !v->seat[i].kind) {
            Prop *rider = resolve(&v->seat[i].rider);
            if (rider) {
                if (driver)
                    *driver = rider;
                return 1;
            }
        }
    }
    if (driver)
        *driver = 0;
    return 0;
}

/* the character is getting in or out (guess): one of the two animations of its seat is playing */
int sub_17A000(Chr *chr)
{
    Prop *vehicle = resolve(&chr->unkC08);

    if (vehicle) {
        Vehicle *v = (Vehicle *)vehicle->data;
        int i;
        for (i = 0; i < v->numSeats; i++) {
            Seat *seat = &v->seat[i];
            if (seat->rider == chr->prop->id) {
                if (seat->anim[0] && modelIsPlaying(chr->prop, seat->anim[0]))
                    return 1;
                if (seat->anim[1] && modelIsPlaying(chr->prop, seat->anim[1]))
                    return 1;
                return 0;
            }
        }
    }
    return 0;
}

/* kind of the seat of a character, -1 = none */
int sub_17A0A0(Chr *chr)
{
    Prop *vehicle = resolve(&chr->unkC08);

    if (vehicle) {
        Vehicle *v = (Vehicle *)vehicle->data;
        int i;
        for (i = 0; i < v->numSeats; i++)
            if (v->seat[i].rider == chr->prop->id)
                return v->seat[i].kind;
    }
    return -1;
}

/* the seat of a character */
Seat *sub_17A120(Chr *chr)
{
    Prop *vehicle = resolve(&chr->unkC08);

    if (vehicle) {
        Vehicle *v = (Vehicle *)vehicle->data;
        int i;
        for (i = 0; i < v->numSeats; i++)
            if (v->seat[i].rider == chr->prop->id)
                return &v->seat[i];
    }
    return 0;
}

/* the gun that a character uses from its seat (guess) */
Unit **sub_17A190(Chr *chr)
{
    Prop *vehicle = resolve(&chr->unkC08);

    if (vehicle) {
        Vehicle *v = (Vehicle *)vehicle->data;
        Seat *seat = sub_17A120(chr);
        if (seat && v && seat->gun >= 0 && seat->gun < v->numGuns)
            return &v->gun[seat->gun].target;
    }
    return 0;
}

void sub_17BF70(int *chr)
{
    int *slot = (int *)sub_17A120((Chr *)chr);
    if (slot)
        *slot = 0;
    chr[770] = 0;
    ((char *)chr)[3084] = -1;
    chr[9] &= ~0x100;
}

int sub_17C640(Prop *obj)
{
    char *v = (char *)sub_17A120((Chr *)obj->data);
    if (obj->health <= 0.0f) {
        if (*(int *)(v + 24)) {
            sub_5F460(obj, *(int *)(v + 24), 0.0f, 1.0f);
            return 1;
        }
    } else {
        if (*(int *)(v + 28))
            sub_5F460(obj, *(int *)(v + 28), 0.0f, 1.0f);
    }
    return 0;
}

static __forceinline Vec3 *partPoint(ObjModel *model, int n)
{
    return &((RoomMesh *)model + ((n >> 16) - model->numParts))->points[n & 0xFFFF].pos;
}

/* work out the force of each wheel from what the driver wants, and clear it for the next tick; is it still? does it touch the ground? */
static void sub_174D60(Prop *obj)
{
    Vehicle *v = (Vehicle *)obj->data;
    int touching = 0;
    int i;

    v->flags |= 0x10000;
    for (i = 0; i < v->def->numWheels; i++) {
        VehicleWheel *w = &v->wheel[i];
        float force = 0.0f;

        if (w->place.z > 0.0f)
            touching += (unsigned int)(dword_7DE318 - w->tick) < 10;
        if (w->flags & 1) {
            if (v->gear == 2)
                force = -w->drive;
            else
                force = w->drive;
        }
        if (w->unk58 > 1.0f) {
            force -= w->brake + v->brake;
        } else if (w->unk58 < -1.0f) {
            force = w->brake + v->brake + force;
        } else {
            w->unk58 = 0.0f;
            w->unk54 = 0.0f;
        }
        if (absf(w->drive) > 0.0f || absf(w->unk58) > 1.0f)
            v->flags &= ~0x10000;
        w->unk50 = force;
        w->unk4C = force;
        w->drive = 0.0f;
        w->brake = 0.0f;
    }
    if (touching)
        v->flags &= ~0x80000;
    else
        v->flags |= 0x80000;
}

/* push a vehicle at a place, for its springs only */
void sub_174EC0(Prop *obj, Vec3 *pos, Vec3 *push)
{
    float *matrix = bodyGet(obj->body)->unk000;
    Vehicle *v = (Vehicle *)obj->data;
    Vec3 at, d;
    float x, z, scale, dist;

    d.x = pos->x - obj->pos.x;
    d.y = pos->y - obj->pos.y;
    d.z = pos->z - obj->pos.z;
    matInvRotateVec(matrix, &d.x);
    at.x = d.x;
    at.z = d.z;
    d.x = push->x;
    d.y = push->y;
    d.z = push->z;
    matInvRotateVec(matrix, &d.x);
    scale = 0.25f / bodyMass(obj->body);
    d.x *= scale;
    d.y *= scale;
    d.z *= scale;
    x = at.x;
    z = at.z;
    v->spring[0].speed -= d.z;
    v->spring[1].speed += d.x;
    v->spring[2].speed += d.z;
    v->spring[3].speed -= d.x;
    dist = SQ(x - v->spring[0].x) + SQ(z - v->spring[0].z);
    if (dist < 2.25f)
        v->spring[0].speed += (1.0f - dist * 0.44444445f) * d.y;
    dist = SQ(x - v->spring[1].x) + SQ(z - v->spring[1].z);
    if (dist < 2.25f)
        v->spring[1].speed += (1.0f - dist * 0.44444445f) * d.y;
    dist = SQ(x - v->spring[2].x) + SQ(z - v->spring[2].z);
    if (dist < 2.25f)
        v->spring[2].speed += (1.0f - dist * 0.44444445f) * d.y;
    dist = SQ(x - v->spring[3].x) + SQ(z - v->spring[3].z);
    if (dist < 2.25f)
        v->spring[3].speed += (1.0f - dist * 0.44444445f) * d.y;
}

/* move the springs with the change of the vehicle's speed */
static void sub_175150(Prop *obj)
{
    float *matrix = bodyGet(obj->body)->unk000;
    Vehicle *v = (Vehicle *)obj->data;
    float *velocity = sub_1679F0(obj->body);
    float dt;
    Vec3 *point;
    float slopeX, slopeZ;
    float span[2];                                      /* between the springs: across, along */
    float push[4];
    Vec3 d;
    int i;

    dt = 1.0f / dword_4E8CEC;
    dt *= dword_4E794C;
    d.x = velocity[0] - v->lastVelocity.x;
    d.y = velocity[1] - v->lastVelocity.y;
    d.z = velocity[2] - v->lastVelocity.z;
    matInvRotateVec(matrix, &d.x);
    point = partPoint(obj->obj->model, v->springPoint);
    span[0] = absf(v->spring[3].x - v->spring[1].x);
    span[1] = absf(v->spring[0].z - v->spring[2].z);
    slopeX = point->y / span[0];
    slopeZ = point->y / span[1];
    push[0] = slopeZ * v->def->spring[1].give * d.z;
    push[1] = -(slopeX * v->def->spring[0].give * d.x);
    push[2] = -push[0];
    push[3] = -push[1];
    for (i = 0; i < 4; i++) {
        Spring *s = &v->spring[i];
        int axis = 1 - (i & 1);
        float speed = push[i] - d.y + s->speed - SQ(s->stiff) * s->y * dt;
        float k = s->stiff * dt;

        s->speed = speed / (s->damping * dt + k * k + 1.0f);
        s->y += s->speed * dt;
        if (s->y < v->def->spring[axis].min) {
            s->speed = 0.0f;
            s->y = v->def->spring[axis].min;
            if (v->springEnd)
                v->springEnd(v->prop, 0);
        } else if (s->y > v->def->spring[axis].max) {
            s->speed = 0.0f;
            s->y = v->def->spring[axis].max;
            if (v->springEnd)
                v->springEnd(v->prop, 0);
        }
    }
}

static __inline float square(float x)
{
    return x * x;
}

static __inline float clamp(float x, float lo, float hi)
{
    return MAX(lo, MIN(hi, x));
}

/* an angle between -pi and pi */
static __inline float wrapPi(float x)
{
    float turns = (float)floor((x - -3.1415927f) * 0.15915494f);
    x -= turns * 6.2831855f;
    return x;
}

static __inline void scale(float *value, float factor)
{
    *value = factor * *value;
}

static __inline float lenSq(float *v)
{
    float z = v[2], y = v[1], x = v[0];
    return x * x + y * y + z * z;
}

/* let a vehicle that stands still go to sleep */
static int sub_176530(Prop *obj)
{
    int handle = obj->body;
    Body *body = bodyGet(handle);
    Vehicle *v = (Vehicle *)obj->data;
    float *velocity = sub_1679F0(handle);
    float *spin = sub_167A10(handle);
    float hx, hy, hz;
    float speed, turning;
    Vec3 edge;

    speed = lenSq(velocity);
    hx = body->unk17C[0] * 0.5f;
    hy = body->unk17C[1] * 0.5f;
    hz = body->unk17C[2] * 0.5f;
    edge.x = (spin[1] * hz) - (spin[2] * hy);
    edge.y = (spin[2] * hx) - (spin[0] * hz);
    edge.z = (spin[0] * hy) - (spin[1] * hx);
    turning = SQ(edge.z) + SQ(edge.y) + SQ(edge.x);
    if (speed > 1.0f)
        body->flags |= 8;
    else
        body->flags &= ~8;
    if (!(speed > 0.05f) && !(turning > 0.05f) && (v->flags & 0x10000)) {
        if ((speed < 0.1f && v->throttle < 0.001f) || !v->gear) {
            if (v->state != 1)
                v->brake = v->def->brake;
            if (--body->unk1C8 <= 0) {
                sub_1677E0(handle);
                return 0;
            }
        }
    } else {
        sub_167880(handle);
        if (v->throttle < 0.001f)
            v->brake = MAX(v->def->unk0C * v->def->brake, v->brake);
    }
    return 0;
}

/* the free seat nearest to somebody, -1 none */
static int sub_176720(Prop *rider, Prop *obj, Vec3 *pos)
{
    float *matrix = bodyGet(obj->body)->unk000;
    Vehicle *v = (Vehicle *)obj->data;
    float best = 3.4028235e38f;
    int found = -1;
    float height;
    Vec3 at, seat, d;
    int i;

    if (rider->kind == 8)
        height = dword_53A3C8[rider->chr->type48].unk1C * 0.5f;
    else
        height = rider->unk1C0.y;
    at.x = rider->centre.x + rider->pos.x;
    at.y = rider->centre.y + rider->pos.y;
    at.z = rider->centre.z + rider->pos.z;
    for (i = 0; i < v->numSeats; i++) {
        if (!resolve(&v->seat[i].rider)) {
            float dist;
            seat.x = v->seat[i].pos.x;
            seat.y = v->seat[i].pos.y;
            seat.z = v->seat[i].pos.z;
            matRotateVec(matrix, &seat);
            seat.x += obj->pos.x;
            seat.y += obj->pos.y;
            seat.z += obj->pos.z;
            d.x = seat.x - at.x;
            d.y = seat.y - at.y;
            d.z = seat.z - at.z;
            if (absf(d.y) < height) {
                dist = d.z * d.z + d.x * d.x;
                if (dist < best && dist < 4.0f) {
                    best = dist;
                    found = i;
                    if (pos) {
                        pos->x = seat.x;
                        pos->y = seat.y;
                        pos->z = seat.z;
                    }
                }
            }
        }
    }
    return found;
}

/* the outline of a vehicle has four of them, sub_167A90 */
typedef struct BoxCorner { float x, z; } BoxCorner;

/* is it inside the outline of the vehicle, seen from above? */
int sub_176910(Prop *obj, Prop *other)
{
    float *box = sub_167A90(obj->body);
    return sub_151190(other->pos.x, other->pos.z, box[0], box[1], box[2], box[3], box[4], box[5], box[6], box[7]) == 0;
}

static __inline void seatClear(Chr *chr)
{
    chr->unkC08 = 0;
    chr->unkC0C = -1;
    chr->flags24 &= ~0x100;
}

/* the node of a follower of the path (guess), or the nearest one */
static __inline int pathNode(PathState *path, Vec3 *pos)
{
    if (path && path->walk.node >= 0 && path->walk.node < dword_7B6664)
        return path->walk.node;
    return sub_9BCF0(pos, 0.0f);
}

/* take a character out of its vehicle at once */
void sub_176960(Prop *rider)
{
    Chr *chr = rider->chr;
    Prop *obj = resolve(&chr->unkC08);
    Seat *seat = &((Vehicle *)obj->data)->seat[chr->unkC0C];

    sub_1B6650(chr);
    sub_5F460(rider, 37, 0.0f, 1.0f);
    sub_5FEC0(rider, 0);
    rider->unk032 = 1;
    seat->rider = 0;
    seatClear(chr);
    chr->unkC04 = 0;
    if (rider->player) {
        playerSetState(rider->player, 2);
        rider->player->flags |= 0x80;
        if (rider->player->view)
            sub_CBCF0(rider->player->view, 0, rider);
    }
}

static __inline int roomSeen(int view, int room)
{
    return view < g_numViews ? g_views[view].roomVisible[room] : 0;
}

/* find the room of the eyes of a player that got in */
static int sub_176A90(Player *player, Prop *obj)
{
    Vec3 *pos = (Vec3 *)sub_1679D0(obj->body);
    int room = obj->roomNum;
    Vec3 d;
    int found;

    if (obj->numRooms > 1) {
        int best = 999;
        int i;
        for (i = 0; i < obj->numRooms; i++) {
            int distance = dword_7B0CC0->roomInfo[obj->rooms[i]].distance;
            if (distance < best && distance >= 0
                && (!player->view || roomSeen(player->view->num, obj->rooms[i]))
                && sub_87450(obj->rooms[i], &pos->x)) {
                best = distance;
                room = obj->rooms[i];
            }
        }
    }
    d.x = player->unk0B4.x - pos->x;
    d.y = player->unk0B4.y - pos->y;
    d.z = player->unk0B4.z - pos->z;
    found = sub_888A0(pos, room, &d, 0);
    if (found)
        player->unkF54 = found;
    if (player->view) {
        d.x = player->view->unk27C.x - player->unk0B4.x;
        d.y = player->view->unk27C.y - player->unk0B4.y;
        d.z = player->view->unk27C.z - player->unk0B4.z;
        player->view->room = sub_888A0(&player->unk0B4, player->unkF54, &d, 0);
    }
    return player->unkF54;
}

/* can a rider stand at that place beside the vehicle? 0 yes, -1 no */
static int sub_176C30(Vec3 *pos, Prop *obj, Seat *seat)
{
    float *matrix = bodyGet(obj->body)->unk000;
    Prop *rider = resolve(&seat->rider);
    Chr *chr = rider->chr;
    int objFlags = obj->flags & 0x60;
    int riderFlags = rider->flags & 0x60;
    float width = dword_53A3C8[chr->type48].unk24 * 2.0f;
    Vec3 *point = partPoint(obj->obj->model, seat->point);
    Vec3 from, to;

    from.x = point->x;
    from.y = point->y;
    from.z = point->z;
    matRotateVec(matrix, &from);
    from.x += obj->pos.x;
    from.z += obj->pos.z;
    from.y = pos->y;
    obj->flags &= ~objFlags;
    rider->flags &= ~riderFlags;
    to.x = pos->x;
    to.y = pos->y;
    to.z = pos->z;
    if (!(sub_C5A50(chr->index, &from, &to, dword_53A3C8[chr->type48].unk1C, width, 0, 0, 0, 0) & 0xE)) {
        int room = sub_C3C50(pos, dword_53A3C8[chr->type48].unk1C, dword_53A3C8[chr->type48].unk24);
        if (sub_C3B10(room, pos, 0.0f, 0, 0, 0) > -3.4028235e38f) {
            obj->flags |= objFlags;
            rider->flags |= riderFlags;
            return 0;
        }
    }
    obj->flags |= objFlags;
    rider->flags |= riderFlags;
    return -1;
}

/* does the point lie outside, further than radius from one of the edges? */
static __forceinline int isOutside(BoxCorner *box, Vec3 *pos, float radius)
{
    int i, last;

    for (i = 4, last = 0; i; last = i) {
        BoxCorner *from = &box[last], *to;
        float dx, dz, nx, nz;
        i--;
        to = &box[i];
        nx = -(from->z - to->z);
        nz = from->x - to->x;
        dx = pos->x - from->x;
        dz = pos->z - from->z;
        if (dz * nz + dx * nx > 0.0f) {
            float scale = divSqrt(1.0f, nz * nz + nx * nx);
            nx = scale * nx;
            nz = scale * nz;
            if (nz * dz + nx * dx > radius)
                return 1;
        }
    }
    return 0;
}

/* does a vehicle stand on it? */
static __forceinline int nodeIsBlocked(PathNode *node, float radius)
{
    PlacedProp *placed;

    for (placed = dword_7A20C0; placed; placed = placed->next)
        if (!isOutside((BoxCorner *)sub_167A90(placed->prop->body), &node->pos, radius))
            return 1;
    return 0;
}

/* a path node that no vehicle stands on, near the given one: -1 none */
int sub_176E20(int node, float radius, int depth, int maxDepth)
{
    int list[20];

    if (node >= 0 && node < dword_7B6664) {
        if (!nodeIsBlocked(&g_pathNodes[node], radius))
            return node;
        if (depth < maxDepth) {
            int n = sub_9D9E0(node, list, 20, 0x1C0020, 0);
            while (n) {
                int next = list[--n];
                if (next >= 0) {
                    int result = sub_176E20(next, radius, depth + 1, maxDepth);
                    if (result >= 0)
                        return result;
                }
            }
        }
    }
    return -1;
}

/* a rider leaves its seat; view: a player gets its own camera back */
static void sub_176FB0(Prop *obj, Prop *rider, int view)
{
    Vehicle *v = (Vehicle *)obj->data;
    Player *player = rider->player;
    Chr *chr = rider->chr;
    Seat *seat;
    float y;
    int i;

    if (player && (player->state & 0x10))
        return;
    if (chr && (chr->flags24 & 8))
        return;
    for (i = 0; i < v->numSeats; i++)
        if (rider->id == v->seat[i].rider)
            break;
    if (i == v->numSeats) {
        seatClear(chr);
        if (player && player->view)
            player->view->flags &= ~0x10000;
        return;
    }
    seat = &v->seat[i];
    if (player) {
        player->unkFA0 = 0.0f;
        player->unkFA4 = 0.0f;
        player->unkFA8 = 0.0f;
        if (player->view)
            player->view->flags &= ~0x10000;
        if (view) {
            player->flags |= 0x80;
            playerSetState(player, 2);
            rider->unk0C4 = rider->heading = player->unk100;
            player->unk104 = 0.0f;
            if (player->view && seat->kind != 4 && seat->kind != 3
                && player->view->unk26C && *player->view->unk26C != 26) {
                if (!dword_6D6138)
                    sub_CBCF0(player->view, 0, rider);
                else
                    sub_CB060(player->view, 0, 0.0f, 0.0f, 0.0f, 0.0f);
            }
        }
    } else {
        rider->unk0C4 = rider->heading;
    }
    y = sub_C3E60(&rider->pos, dword_53A3C8[chr->type48].unk1C, dword_53A3C8[chr->type48].unk24, 0, 0, 0);
    if (y == -3.4028235e38f) {
        int node = sub_9BCF0(&rider->pos, 0.0f);
        if (node != -1)
            sub_DA280(chr, node, 0);
    } else {
        chr->unkB70 = y;
        chr->unkBFC = y;
    }
    if (seat->gun >= 0 && seat->gun < v->numGuns && v->gun[seat->gun].target) {
        v->gun[seat->gun].target->holder = 0;
        v->gun[seat->gun].target->unkD8 = 0;
    }
    if (seat->kind != 2)
        sub_1B6650(chr);
    sub_5F460(rider, 37, 0.0f, 1.0f);
    sub_5FEC0(rider, 0);
    rider->unk032 = 1;
    seatClear(chr);
    chr->unkC04 = 0;
    seat->rider = 0;
    if (v->flags & 2)
        rider->flags |= 1;
}

/* where a point of the vehicle is, relative to it, with the springs */
static Vec3 *sub_173630(int n, Vec3 *out, Prop *obj)
{
    float *matrix = bodyGet(obj->body)->unk000;
    Vehicle *v = (Vehicle *)obj->data;
    Vec3 *point = partPoint(obj->obj->model, n);
    Vec3 *centre = partPoint(obj->obj->model, v->springPoint);
    Vec3 d;

    d.x = centre->x;
    d.y = centre->y;
    d.z = centre->z;
    d.y += (v->spring[3].y + v->spring[2].y + v->spring[1].y + v->spring[0].y) * 0.25f;
    matTransformPoint(matrix, &d);
    out->x = d.x;
    out->y = d.y;
    out->z = d.z;
    d.x = point->x - centre->x;
    d.y = point->y - centre->y;
    d.z = point->z - centre->z;
    matTransformPoint(v->matrix, &d);
    out->x += d.x;
    out->y += d.y;
    out->z += d.z;
    return out;
}

static __inline void vecNormalise(Vec3 *v)
{
    float d = (v->z * v->z) + (v->y * v->y) + (v->x * v->x);
    if (d > 0.0000001f) {
        d = divSqrt(1.0f, d);
        v->x = d * v->x;
        v->y = d * v->y;
        v->z = d * v->z;
    }
}

#define ALL_VIEWS (((1 << g_numViews) - 1) & 0xFFFF)

static __inline void vecPlus(Vec3 *out, Vec3 *a, Vec3 *b)
{
    out->x = a->x + b->x;
    out->y = a->y + b->y;
    out->z = a->z + b->z;
}

static __inline void vecTimes(Vec3 *out, Vec3 *a, float s)
{
    out->x = a->x * s;
    out->y = a->y * s;
    out->z = a->z * s;
}

/* the wheel at its place, turned; only some are steered */
static __forceinline void wheelMatrix(float *m, VehicleWheel *w)
{
    if (w->flags & 2)
        sub_151790(m, w->point->x, w->point->y, w->point->z, w->unk18, w->angle, 0.0f);
    else
        sub_151790(m, w->point->x, w->point->y, w->point->z, w->unk18, 0.0f, 0.0f);
}

/* puts the parts of a vehicle where they belong: the body on its springs, the wheels turned, and the guns on top
   NONMATCHING: 6 instructions: the place of the smoke, x and y have exchanged their registers. Orders of all sums, stores, constants and calls agree.
   Differential test: INCOMPLETE with seeds 1, 77 and 5303 (5, 9 and 11 runs the same, none different, 37 to 66% of the code run).
   Own runs with replaced callees (no verdict): 24 runs, none different, 99% of the code run (0x173630 and 0x1528A0 real) */
void sub_173790(Prop *obj)
{
    float *matrix;
    Vehicle *v;
    float m[16];
    Vec3 at, saved;
    Vec3 axis[3];           /* x, y, z of the springs */
    int i, j;

    if (!obj->obj->mtx)
        return;
    matrix = bodyGet(obj->body)->unk000;
    v = (Vehicle *)obj->data;
    obj->obj->shownParts &= ~v->unk168;
    obj->obj->shownParts &= ~v->parts[0];
    obj->obj->shownParts &= ~v->parts[1];
    for (i = 0; i < obj->obj->model->numMatrices; i++) {
        if (i == v->unk4F4) {
            if (v->flags & 4) {
                Vec3 *point = partPoint(obj->obj->model, v->springPoint);
                float height = v->spring[3].y;

                height += v->spring[2].y;
                height += v->spring[1].y;
                height += v->spring[0].y;
                /* the mean goes through the y of `at`, no local of its own: in the original it lies in the middle word of that vector (6 instructions differ, 41 with a local) */
                at.y = height * 0.25f;
                axis[0].x = v->spring[3].x - v->spring[1].x;
                axis[0].y = v->spring[3].y - v->spring[1].y;
                axis[0].z = v->spring[3].z - v->spring[1].z;
                vecNormalise(&axis[0]);
                axis[2].x = v->spring[0].x - v->spring[2].x;
                axis[2].y = v->spring[0].y - v->spring[2].y;
                axis[2].z = v->spring[0].z - v->spring[2].z;
                vecNormalise(&axis[2]);
                axis[1].x = axis[2].y * axis[0].z - axis[2].z * axis[0].y;
                axis[1].y = axis[2].z * axis[0].x - axis[2].x * axis[0].z;
                axis[1].z = axis[2].x * axis[0].y - axis[2].y * axis[0].x;
                sub_153550(m, point->x, at.y + point->y, point->z);
                matMul(obj->obj->mtx + i * 16, m, matrix);
                matFromAxes(m, &axis[0], &axis[1], &axis[2]);
                sub_153650(obj->obj->mtx + i * 16, m);
                sub_153550(m, 0.0f - point->x, 0.0f - point->y, 0.0f - point->z);
                sub_153650(obj->obj->mtx + i * 16, m);
            } else
                sub_1531D0(obj->obj->mtx + i * 16, matrix);
            sub_1531D0(v->matrix, obj->obj->mtx + i * 16);
            saved.x = v->matrix[12];
            saved.y = v->matrix[13];
            saved.z = v->matrix[14];
            v->matrix[12] = 0.0f;
            v->matrix[13] = 0.0f;
            v->matrix[14] = 0.0f;
        } else {
            int found = 0;

            for (j = 0; j < v->def->numWheels; j++) {
                if (i == v->wheel[j].part) {
                    wheelMatrix(m, &v->wheel[j]);
                    matMul(obj->obj->mtx + i * 16, m, matrix);
                    sub_153550(m, 0.0f - v->wheel[j].point->x, 0.0f - v->wheel[j].point->y, 0.0f - v->wheel[j].point->z);
                    sub_153650(obj->obj->mtx + i * 16, m);
                    at.x = v->wheel[j].place.x;
                    at.y = v->wheel[j].place.y;
                    at.z = v->wheel[j].place.z;
                    matRotateVec(matrix, &at);
                    v->wheel[j].turned.x = at.x;
                    v->wheel[j].turned.y = at.y;
                    v->wheel[j].turned.z = at.z;
                    v->wheel[j].pos.x = obj->pos.x + v->wheel[j].turned.x;
                    v->wheel[j].pos.y = obj->pos.y + v->wheel[j].turned.y;
                    v->wheel[j].pos.z = obj->pos.z + v->wheel[j].turned.z;
                    if (emitterValid(v->wheel[j].smoke)) {
                        Vec3 dir;
                        Vec3 up, pos;
                        float down = 0.0f - v->wheel[j].radius;

                        up.x = matrix[4];
                        up.y = matrix[5];
                        up.z = matrix[6];
                        up.x *= down;
                        up.y *= down;
                        up.z *= down;
                        pos.x = v->wheel[j].pos.x + up.x;
                        pos.y = v->wheel[j].pos.y + up.y;
                        pos.z = v->wheel[j].pos.z + up.z;
                        dir.x = matrix[4] - matrix[8];
                        dir.y = matrix[5] - matrix[9];
                        dir.z = matrix[6] - matrix[10];
                        vecNormalise(&dir);
                        emitterSetPos(v->wheel[j].smoke, &pos);
                        emitterSetRot(v->wheel[j].smoke, &dir);
                    }
                    found = 1;
                    break;
                }
            }
            if (!found)
                sub_1531D0(obj->obj->mtx + i * 16, matrix);
        }
    }
    if (v->numGuns) {
        float pitch, yaw, roll;

        sub_1528A0(v->matrix, &pitch, &yaw, &roll);
        pitch *= 57.295776f;
        yaw *= 57.295776f;
        roll *= 57.295776f;
        for (i = 0; i < v->numGuns; i++) {
            Unit *unit = v->gun[i].target;
            Prop *gun;
            Vec3 pos;

            if (!unit)
                continue;
            gun = unit->prop;
            if (!gun)
                continue;
            if (v->gun[i].part != -1) {
                sub_1531D0(obj->obj->mtx + v->gun[i].part * 16, v->matrix);
                (obj->obj->mtx + v->gun[i].part * 16)[12] = saved.x;
                (obj->obj->mtx + v->gun[i].part * 16)[13] = saved.y;
                (obj->obj->mtx + v->gun[i].part * 16)[14] = saved.z;
            }
            sub_173630(v->gun[i].point, &at, obj);
            at.x = obj->pos.x + at.x;
            at.y = obj->pos.y + at.y;
            at.z = obj->pos.z + at.z;
            gun->unk0C0 = pitch;
            gun->heading = yaw;
            gun->unk0C8 = roll;
            gun->unk032 = 2;
            gun->flags018 |= 0x40;
            if (!sub_1679A0(obj->body))
                gun->flags018 |= 2;
            gun->pos.x = at.x;
            gun->pos.y = at.y;
            gun->pos.z = at.z;
            sub_B6140(gun, unit->barrel, 0, &pos, 0);
            unit->room = sub_C3C50(&pos, 0.1f, 0.1f);
            if (unit->room <= 0 || unit->room > 200)
                unit->room = gun->roomNum;
            if (!gun->obj->mtx || !(gun->flags & 0x200000) || !(gun->room & 0x80000000)) {
                gun->room |= ALL_VIEWS;
                sub_A1DC0(gun);
            }
            sub_A6530(gun);
        }
    }
    obj->flags |= 0x200000;
}

static __forceinline float sqrtGuess(float x)
{
    int bits = (*(int *)&x >> 1) + 0x1FC00000;
    return *(float *)&bits;
}

static __inline float sqrtOfAbs(float x)
{
    int bits = ((*(int *)&x >> 1) & 0x3FFFFFFF) + 0x1FC00000;
    return *(float *)&bits;
}

static __inline float fastSqrt(float x)
{
    float r = sqrtGuess(x);
    return (r * r + x) / (r + r);
}

/* out = a * b, part by part */
static __inline void vecMul(Vec3 *out, Vec3 *a, Vec3 *b)
{
    out->x = a->x * b->x;
    out->y = a->y * b->y;
    out->z = a->z * b->z;
}

static __forceinline void randomVector(Vec3 *v)
{
    v->x = (randomFloat() - 0.5f) * 2.0f;
    v->y = (randomFloat() - 0.5f) * 2.0f;
    v->z = (randomFloat() - 0.5f) * 2.0f;
}

static __inline float refinedSqrt(float x)
{
    float r = sqrtGuess(x);
    return (r * r + x) / (r * 2.0f);
}

/* a vehicle of level 5 breaks: seven pieces fly away from its middle, with smoke and an explosion
   NONMATCHING: two products of the place of a piece take their operands the other way round, 6 instructions, same size; constants, calls and offsets
   agree. Differential test: INCOMPLETE with seeds 1, 77 and 5303 (6% of the code run), no difference.
   Own runs with replaced callees: 48 runs the same bit for bit, 96% of the code run */
void sub_174120(Prop *obj)
{
    Vehicle *v = (Vehicle *)obj->data;
    float *centre = sub_1679D0(obj->body);
    float *matrix;
    Vec3 up, offset;
    int models[3], smoke[2];
    int i, kind;
    float late;

    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    if (dword_79094C != 5 || !(v->flags & 1))
        return;
    matrix = bodyGet(obj->body)->unk000;
    models[0] = 1357;
    models[1] = 1358;
    models[2] = 1359;
    for (i = 0; i < 7; i++) {
        Vec3 rot, at, push;
        Prop *piece;
        Body *body;
        int handle;
        float len;

        rot.x = 0.0f;
        rot.y = 0.0f;
        rot.z = 0.0f;
        randomVector(&at);
        vecMul(&offset, &at, &obj->unk1C0);
        vecPlus(&at, (Vec3 *)centre, &offset);
        piece = sub_A6880(models[syncRand() % 3], &at, &rot);
        handle = sub_16C170(piece, 2);
        if (!handle) {
            propFree(piece);
            break;
        }
        obj->flags |= 0x10;
        obj->health = obj->maxHealth = 0.0f;
        piece->body = handle;
        sub_172760(handle, piece, v->def->unkA0, -1, 0);
        sub_165D80(handle, matrix, 0);
        sub_16B790(handle, 8, -15);
        sub_167880(handle);
        body = bodyGet(handle);
        sub_AE240(piece, 5.0f, 8);
        push.x = body->pos[0] - centre[0];
        push.y = body->pos[1] - centre[1];
        push.z = body->pos[2] - centre[2];
        len = push.z * push.z + push.y * push.y + push.x * push.x;
        if (absf(len) < 1.1920929e-7f) {
            randomVector(&push);
        } else {
            len = 1.0f / refinedSqrt(len);
            push.x = len * push.x;
            push.y = len * push.y;
            push.z = len * push.z;
        }
        len = randomRange(26640.0f, 79920.0f);
        push.x *= len;
        push.y *= len;
        push.z *= len;
        randomVector(&at);
        vecMul(&at, &piece->unk1C0, &at);
        vecPlus(&at, &piece->pos, &at);
        vecPlus(&at, &piece->centre, &at);
        sub_16C710(handle, &at, &push);
    }
    smoke[0] = 38;
    smoke[1] = 18;
    for (i = 0; i < 3; i++) {
        Vec3 push;

        randomVector(&push);
        vecMul(&offset, &obj->unk1C0, &push);
        vecTimes(&offset, &offset, 0.5f);
        vecPlus(&push, (Vec3 *)centre, &offset);
        kind = smoke[syncRand() & 1];
        late = (i + (syncRand() * 2.3283064e-10f)) * 0.2f;
        sub_EFBD0(kind, 51, &push, &up, 0, 0, late, 1);
    }
    sub_EFBD0(40, 51, sub_A5A60(obj), &up, 0, 0, 0.0f, 1);
}

/* 0 to 1: how hard to turn or drive for a speed that is wanted, with its sign */
float sub_172CD0(Prop *obj, float wanted)
{
    Vehicle *v = (Vehicle *)obj->data;
    float part;

    if (v->flags & 1)
        part = signOf(wanted);
    else {
        float d = wanted - v->speed;
        part = clamp(refinedSqrt(absf(d)), 0.0f, 1.0f) * signOf(d);
    }
    return part;
}

/* damage to a vehicle goes on to the characters in it */
void sub_1747D0(Prop *obj, Damage *hit)
{
    Vehicle *v = (Vehicle *)obj->data;
    Damage copy = *hit;
    int i;

    for (i = 0; i < v->numSeats; i++) {
        Prop *rider = resolve(&v->seat[i].rider);
        if (rider && rider->kind == 8) {
            copy.target = rider;
            sub_BABA0(&copy);
        }
    }
}

/* 1 for a normal that points up, down to 0 for one 33 degrees off */
static __inline float upright(Vec3 *normal)
{
    float part = 1.0f;

    if (normal->y < 0.833f)
        part = 0.0f;
    else if (normal->y < 0.866f)
        part = 1.0f - (0.866f - normal->y) * 30.303038f;
    return part;
}

/* a wheel slides: dust, and the sound of it louder with the speed across */
void sub_176360(Prop *obj, Contact *contact)
{
    Vehicle *v = (Vehicle *)obj->data;
    Emitter *smoke;
    Vec3 *normal;
    Vec3 slide, back;
    float part, speed;
    int loud;

    if (!contact)
        return;
    normal = &contact->normal;
    if (!(upright(normal) > 0.0f))
        return;
    speed = v->path.contactSpeed * 0.9f;
    back.x = normal->x * speed;
    back.y = contact->normal.y * speed;
    back.z = contact->normal.z * speed;
    slide.x = v->unk948.x - back.x;
    slide.y = v->unk948.y - back.y;
    slide.z = v->unk948.z - back.z;
    smoke = v->wheel[(unsigned short)contact->flags & 0xFF].smoke;
    part = upright(normal);
    loud = (int)((float)sqrt(slide.x * slide.x + slide.y * slide.y + slide.z * slide.z) * part * 8.0f);
    loud = (int)(loud * 0.01f);
    if (loud > v->soundVolume)
        v->soundVolume = loud;
    if (emitterValid(smoke)) {
        emitterSetRot(smoke, normal);
        emitterRestart(smoke);
    }
}

/* a vehicle hits something: sparks along the way it slides, the sound, and the statistic of its driver */
void sub_176150(Prop *obj, Contact *contact)
{
    Vehicle *v = (Vehicle *)obj->data;
    float limit;

    if (!(contact->flags & 0x800)) {
        Vec3 slide, back;
        float speed = v->path.contactSpeed * 0.9f;

        back.x = contact->normal.x * speed;
        back.y = contact->normal.y * speed;
        back.z = contact->normal.z * speed;
        slide.x = v->unk948.x - back.x;
        slide.y = v->unk948.y - back.y;
        slide.z = v->unk948.z - back.z;
        vecNormalise(&slide);
        sub_100AA0(0, 54, sub_1CDAE0() != 1 ? 0x80000 : 0, &contact->pos, &slide, 0);
        limit = -1.5f;
    } else
        limit = 0.0f - (absf(contact->normal.y) + 2.0f);
    if (limit > v->path.contactSpeed) {
        int sound = v->def->sounds[3];
        SoundRequest s;
        Prop *driver;

        sub_45390(&s);
        s.unk14 = 0.5f;
        s.pos.x = contact->pos.x;
        s.pos.y = contact->pos.y;
        s.hasPos = 1;
        s.id = sound;
        s.pos.z = contact->pos.z;
        sub_45820(&s);
        driver = resolve(&v->seat[0].rider);
        if (driver && driver->kind == 8)
            statAdd(86, driver->chr->index, 1.0f);
    }
}

/* the place and the heading of a rider that has got out */
void sub_177250(Prop *obj, Seat *seat, Vec3 *pos, float *heading)
{
    Vehicle *v = (Vehicle *)obj->data;
    Prop *rider = findProp(&seat->rider);

    if (pos) {
        float height, width, y;
        Vec3 point, d;

        if (rider->kind == 8) {
            Chr *chr = rider->chr;

            height = dword_53A3C8[chr->type48].unk1C;
            width = dword_53A3C8[chr->type48].unk24;
        } else {
            height = rider->unk1C0.y;
            width = rider->unk1C0.x;
        }
        sub_173630(seat->point, &point, obj);
        d.x = seat->pos.x;
        d.y = seat->pos.y;
        d.z = seat->pos.z;
        matRotateVec(v->matrix, &d);
        d.x = point.x + d.x;
        d.y = point.y + d.y;
        d.z = point.z + d.z;
        pos->x = obj->pos.x + d.x;
        pos->y = obj->pos.y + d.y;
        pos->z = obj->pos.z + d.z;
        y = sub_C3E60(pos, height, width, 0, 0, 0);
        if (y > -3.4028235e38f)
            pos->y = y;
    }
    if (heading) {
        float pitch = (float)atan2(-v->matrix[9], fastSqrt(SQ(v->matrix[10]) + SQ(v->matrix[8])));
        float c = dword_7A38A0[((int)(pitch * 325.94931f + 0.5f) + 512) & 0x7FF];
        if (absf(c) > 0.0001f) {
            float inv = 1.0f / c;
            *heading = (float)atan2(inv * v->matrix[8], inv * v->matrix[10]) * 57.295776f;
        } else {
            *heading = 0.0f;
        }
    }
}


#define SINE(x) dword_7A38A0[(int)((x) * 325.94931f + 0.5f) & 0x7FF]

static __forceinline float root(float x)
{
    return ((float)sqrt(x));
}

static __forceinline int isZero(float x)
{
    return absf(x) < 1.1920929e-7f;
}

/* a character at a gun of a vehicle turns it to its target and shoots; 10 when it has nothing to aim at (any more) */
int sub_179130(Prop *obj, Prop *rider, VehicleInput *input)
{
    Vehicle *v = (Vehicle *)obj->data;
    Chr *chr = (Chr *)rider->data;
    volatile int result = 0;                    /* volatile: the original always reads it from the stack */
    Seat *seat;
    Unit *unit;
    Prop *prop;
    WeaponDef *def;
    WeaponMode *mode;
    Vec3 from, delta, centre, aim, dir, pos, shot;
    float dt, dist, pitch, yaw, shotPitch, shotYaw, tilt, turn, up, step;
    int driver, seen, before;

    if (!chr->target || (chr->target->flags & 0x80000000) || (chr->target->kind == 8 && (S32(chr->target->data, 0x24) & 8)))
        return 10;
    seat = &v->seat[chr->unkC0C];
    unit = v->gun[seat->gun].target;
    prop = unit->prop;
    getTypeDef(unit->type);
    def = &off_4F9BAC[unit->gun->weapon];
    mode = (WeaponMode *)sub_1B5660(def, 0);
    dt = (1.0f / dword_4E8CEC) * dword_4E794C;
    driver = (v->flags & 1) && !seat->kind;
    sub_242E60(unit->prop, &from);
    centre.x = chr->target->centre.x + chr->target->pos.x;
    centre.y = chr->target->centre.y + chr->target->pos.y;
    centre.z = chr->target->centre.z + chr->target->pos.z;
    delta.x = centre.x - from.x;
    delta.y = centre.y - from.y;
    delta.z = centre.z - from.z;
    aim.x = centre.x;
    aim.y = centre.y;
    aim.z = centre.z;
    dist = root((delta.x * delta.x) + (delta.y * delta.y) + (delta.z * delta.z));
    if (!isZero(dist)) {
        float time = ((float)dword_4E8CEC * F32(mode, 0x1C)) / dist;
        aim.x = chr->target->velocity.x * time;
        aim.y = chr->target->velocity.y * time;
        aim.z = chr->target->velocity.z * time;
        aim.x += centre.x;
        aim.y += centre.y;
        aim.z += centre.z;
    }
    if (chr->target->kind == 8)
        seen = sub_15E120(chr, 0);
    else if ((dist > unit->reach && unit->reach > 0.0f) || unit->nearest > dist)
        seen = 0;
    else {
        int flags = chr->target->flags & 0x60;
        chr->target->flags &= ~flags;
        seen = sub_88C60(obj->roomNum, &from, &delta, 0, 0, 0, 0, 0x410278, 0, 0) == 0;
        chr->target->flags |= flags;
    }
    before = chr->flags28 & 2;
    chr->flags28 &= ~2;
    if (seen || chr->aimed > 0.0f) {
        int wait = (int)((float)((int)(mode->interval * (float)dword_4E8CEC) * (int)dword_4ECA78[unit->gun->weapon].wait[(chr->unkB04 - 1) / 5])
                         + mode->unk0C * (float)dword_4E8CEC);
        if (sub_29FE20(rider) || unit->gun->unkF0 >= wait) {
            chr->flags28 |= 2;
            if (unit->unk1C4 <= 0.0f)
                input->flags |= 0x80;
        }
    }
    if (!before && (chr->flags28 & 2)) {
        sub_B6140(prop, 0, 0, 0, &chr->aim);
        if (!(chr->aimed >= 0.0f && chr->aimed <= 1.0f))
            chr->aimed = 0.0f;
        chr->stateTime = 0.0f;
        chr->scriptAnim = seen ? 0 : 2;
    }
    if (seen) {
        chr->aimed += dt;
        if (chr->aimed > 1.0f)
            chr->aimed = 1.0f;
    } else {
        chr->aimed -= dt * 1.6f;
        if (chr->aimed < 0.0f)
            chr->aimed = 0.0f;
        if (!(chr->aimed > 0.0f)) {
            result = 10;
            goto done;
        }
    }
    sub_B6140(prop, unit->barrel, 0, &pos, &shot);
    dir.x = aim.x - pos.x;
    dir.y = aim.y - pos.y;
    dir.z = aim.z - pos.z;
    {
        float len = (dir.x * dir.x) + (dir.y * dir.y) + (dir.z * dir.z);
        if (len > 0.0000001f) {
            float scale = divSqrt(1.0f, len);
            dir.x *= scale;
            dir.y *= scale;
            dir.z *= scale;
        }
    }
    sub_153CD0(&dir, &pitch, &yaw);
    sub_153CD0(&shot, &shotPitch, &shotYaw);
    chr->unkAE0 = mathWrapDiff(shotYaw, yaw, -180.0f, 180.0f);
    tilt = mathWrapDiff(shotPitch, pitch, -180.0f, 180.0f);
    if (sub_29FE20(rider)) {
        turn = unit->unk5C * clamp(chr->unkAE0, -18.0f, 18.0f) * dt;
        up = 0.0f - unit->unk58 * clamp(tilt, -10.0f, 10.0f) * dt;
    } else {
        turn = unit->unk5C * signOf(chr->unkAE0) * sqrtOfAbs(chr->unkAE0) * dt;
        up = 0.0f - unit->unk58 * signOf(tilt) * sqrtOfAbs(tilt) * dt;
    }
    unit->unk24 += turn;
    unit->unk1C += up;
    if (sub_B3C60(prop)) {
        step = dt * 10.0f;
        unit->unk50 = mathWrapLerp(unit->unk50, (1.0f / sqrtGuess(dist)) * SINE((float)dword_7DE318 * 0.12f) * dt * 110.0f, step, -180.0f, 180.0f);
        unit->unk4C = mathWrapLerp(unit->unk4C, (1.0f / sqrtGuess(dist)) * SINE((float)dword_7DE318 * 0.05f) * dt * 75.0f, step, -180.0f, 180.0f);
    }
    if (unit->unk34 != unit->unk38)
        unit->unk1C = clamp(unit->unk1C, unit->unk34, unit->unk38);
    if (unit->unk3C != unit->unk40)
        unit->unk24 = clamp(unit->unk24, unit->unk3C, unit->unk40);
    if (v->flags & 1)
        unit->unk1CC = mathAngleDiffDeg(unit->prop->unk0C0, 0.0f - pitch);
    switch (chr->scriptAnim) {
    case 2:
        if (seen) {
            chr->scriptAnim = 0;
            chr->stateTime = 0.0f;
        } else if (sub_B3C60(prop)) {
            step = dt * 10.0f;
            unit->unk50 = mathWrapLerp(unit->unk50, (1.0f / sqrtGuess(dist)) * SINE((float)dword_7DE318 * 0.12f) * dt * 220.0f, step, -180.0f, 180.0f);
            unit->unk4C = mathWrapLerp(unit->unk4C, (1.0f / sqrtGuess(dist)) * SINE((float)dword_7DE318 * 0.05f) * dt * 150.0f, step, -180.0f, 180.0f);
        }
        break;
    case 1:
        if (!seen) {
            chr->scriptAnim = 2;
            chr->stateTime = 0.0f;
        }
        break;
    case 0:
        if (chr->stateTime >= 2.0f && absf(chr->unkAE0) < 3.0f && (driver || absf(tilt) < 3.0f))
            chr->scriptAnim = 1;
        break;
    }
done:
    return result;
}

/* the sounds of the engine, of skidding and of rolling */
static void sub_179C30(Prop *obj)
{
    Vehicle *v = (Vehicle *)obj->data;
    float engine = -0.1f, skid = -0.1f;
    float pitch;
    int playing;

    if (v->unk528 > 5.0f) {
        skid = 1.0f;
        if (v->flags & 8) {
            SoundRequest sound;
            int id = v->def->skidSound;
            sub_45390(&sound);
            sound.pos.x = obj->pos.x;
            sound.pos.y = obj->pos.y;
            sound.hasPos = 1;
            sound.id = id;
            sound.pos.z = obj->pos.z;
            sub_45820(&sound);
            v->flags &= ~8;
        }
    } else {
        if (v->skid <= 0.0f)
            v->flags |= 8;
        if (v->driverTime > dword_4E8CEC * 0.6f)
            engine = 1.0f;
    }
    v->skid = (skid * 0.1f + v->skid * 0.9f);
    v->engine = engine * 0.1f + v->engine * 0.9f;
    pitch = ((((5 - v->unk5C) * 0.2f) * 0.1923077f) + (v->unk528 * 0.006521739f) + 0.2173913f) * v->def->pitch;
    playing = sub_468A0(&obj->sound228, &obj->pos, v->def->sounds[1], v->engine, v->def->range, 1.0f, 0);
    playing |= sub_468A0(&obj->sound22C, &obj->pos, v->def->sounds[0], v->skid * 1.8f, v->def->range, pitch, 1);
    playing |= sub_468A0(&v->sound, &obj->pos, v->def->unkCC, v->soundVolume, 50.0f, 1.0f - v->soundVolume * 0.2f, 1);
    if (playing)
        obj->flags018 |= 0x40;
}

/* the weight of a rider on the springs */
static void sub_17BD10(Prop *rider, Prop *obj)
{
    ObjInst *inst = rider->obj;
    Vec3 pos, push;

    push.x = 0.0f;
    push.y = -100.0f;
    push.z = 0.0f;
    pos.x = inst->slot[0].pos.x;
    pos.y = inst->slot[0].pos.y;
    pos.z = inst->slot[0].pos.z;
    matRotateVec(rider->matrix, &pos);
    pos.x = rider->pos.x + pos.x;
    pos.y = rider->pos.y + pos.y;
    pos.z = rider->pos.z + pos.z;
    sub_174EC0(obj, &pos, &push);
}

/* the path node where a rider can be put, -1 none */
static int sub_17BFB0(Prop *obj, Seat *seat)
{
    PathState *path = &((Vehicle *)obj->data)->path;
    float *matrix = bodyGet(obj->body)->unk000;
    Prop *rider = resolve(&seat->rider);
    Vec3 d, pos;
    Vec3 *point;
    int node, result;

    if (!rider)
        return -1;
    point = partPoint(obj->obj->model, seat->point);
    d.x = point->x;
    d.y = point->y;
    d.z = point->z;
    matRotateVec(matrix, &d);
    pos.x = obj->pos.x + d.x;
    pos.y = obj->pos.y + d.y;
    pos.z = obj->pos.z + d.z;
    node = pathNode(path, &pos);
    result = sub_176E20(node, dword_53A3C8[rider->chr->type48].unk24, 0, 4);
    if (result >= 0)
        return result;
    return node;
}

/* the animation of a rider that sits */
static void sub_17C4C0(Prop *rider, Seat *seat, int body)
{
    Vehicle *v = (Vehicle *)sub_1656B0(body)->data;
    AnimSlot *slot = &rider->obj->slot[0];
    AnimHeader *header = g_animHeaders[slot->index];

    switch (seat->kind) {
    case 0:
        if (seat->unk14 && modelIsPlaying(rider, seat->unk14)) {
            if (sub_59DD0(rider->obj)) {
                sub_5F460(rider, seat->idle, 0.0f, 1.0f);
                sub_5FEC0(rider, 0);
                sub_17AEE0(sub_1656B0(body), seat);
            }
        } else if (!modelIsPlaying(rider, seat->idle)) {
            if (sub_59DD0(rider->obj))
                sub_5F460(rider, seat->idle, 0.0f, 1.0f);
        } else {
            if (v->steer > 0.0f)
                slot->frame = v->steer * 0.25f;
            else
                slot->frame = (v->steer * -0.25f) + 0.5f;
            scale(&slot->frame, header->numFrames);
        }
        break;
    case 1:
    case 3:
    case 4:
        if (!modelIsPlaying(rider, seat->idle) && (sub_59DD0(rider->obj) || !seat->anim[0]))
            sub_5F460(rider, seat->idle, 0.0f, 1.0f);
        break;
    }
}

/* a rider gets out: with the animation when there is one and room for it, otherwise at once */
void sub_17C740(Prop *obj, Prop *rider, int anim, int view)
{
    Vehicle *v = (Vehicle *)obj->data;
    Chr *chr = rider->chr;
    Player *player = rider->player;
    float *matrix = bodyGet(obj->body)->unk000;
    Seat *seat;
    Vec3 *point;
    Vec3 d, at;
    int i, node;

    obj->flags018 |= 0x40;
    if (rider->kind != 8 || !chr) {
        if (rider->kind == 0x1000)
            propFree(rider);
        return;
    }
    seat = sub_17A120(chr);
    if (!seat) {
        anim = 0;
        if (netIsActive()) {
            for (i = 0; i < v->numSeats; i++)
                if (resolve(&v->seat[i].rider) == rider)
                    seat = &v->seat[i];
            if (!seat) {
                seatClear(chr);
                return;
            }
        } else {
            seatClear(chr);
            return;
        }
    }
    if (player && (player->state & 0x10))
        return;
    if (chr->flags24 & 8)
        return;
    point = partPoint(obj->obj->model, seat->point);
    d.x = point->x;
    d.y = point->y;
    d.z = point->z;
    matRotateVec(matrix, &d);
    at.x = d.x;
    at.y = d.y;
    at.z = d.z;
    d.x = seat->pos.x;
    d.y = seat->pos.y;
    d.z = seat->pos.z;
    matRotateVec(matrix, &d);
    d.x = at.x + d.x;
    d.y = at.y + d.y;
    d.z = at.z + d.z;
    d.x = obj->pos.x + d.x;
    d.y = obj->pos.y + d.y;
    d.z = obj->pos.z + d.z;
    d.y = dword_53A3C8[chr->type48].unk1C * 0.5f + v->ground;
    if (sub_176C30(&d, obj, seat) || !anim) {
        node = sub_17BFB0(obj, seat);
        if (node >= 0)
            sub_DA280(chr, node, 0);
        if (view && rider->player && rider->player->view && seat->kind != 4 && seat->kind != 3)
            sub_CBCF0(rider->player->view, 0, rider);
        sub_176FB0(obj, rider, view);
        return;
    }
    if (modelIsPlaying(rider, anim))
        return;
    if (v->leaving)
        v->leaving(v->prop, chr);
    sub_5F460(rider, anim, 0.0f, 1.0f);
    sub_5FEC0(rider, 0);
    sub_17AEE0(obj, seat);
    if (view && rider->player && rider->player->view && seat->kind != 4 && seat->kind != 3) {
        int fixed = dword_6D6138;
        sub_CB060(rider->player->view, v->def->camera, 0.0f, 0.0f, 0.0f, 0.0f);
        if (!fixed)
            sub_CBCF0(rider->player->view, 6, rider);
    }
}

/* everybody out of a vehicle that has turned over and lies still; 1 then */
static int sub_17CCD0(int body)
{
    float *spin = sub_167A10(body);
    float *velocity = sub_1679F0(body);
    float *matrix = bodyGet(body)->unk000;
    Vehicle *v = (Vehicle *)sub_1656B0(body)->data;
    int i;

    if (matrix[5] > 0.34f)
        return 0;
    if (lenSq(spin) > 3.0f)
        return 0;
    if (lenSq(velocity) > 11.0f)
        return 0;
    for (i = 0; i < v->numSeats; i++) {
        Prop *rider = resolve(&v->seat[i].rider);
        if (rider)
            sub_17C740(v->prop, rider, 0, 1);
    }
    if (v->state != 1 && v->state != 2 && v->state != 3 && v->state != 4) {
        v->state = 1;
        v->unk5C = 0;
    }
    return 1;
}

/* put a character into a seat at once, as another machine says */
void sub_17CE00(Vehicle *v, Prop *rider, int n)
{
    Chr *chr = rider->chr;
    Seat *seat = &v->seat[n];

    if (chr->unkC0C != 0xFF && resolve(&chr->unkC08)) {
        if (findProp(&chr->unkC08) != v->prop || n != chr->unkC0C)
            sub_176960(rider);
    }
    sub_1B6600(chr);
    seat->rider = rider->id;
    v->state = 0;
    if (v->prop)
        chr->unkC08 = v->prop->id;
    chr->unkC0C = n;
    chr->flags24 |= 0x100;
    chr->unkC04 = 0;
    rider->unk032 = 2;
    if (rider->player) {
        playerSetState(rider->player, 0x400);
        rider->player->flags &= ~0x80;
    }
    sub_17C4C0(rider, seat, v->body);
    if (v->prop)
        sub_17AEE0(v->prop, seat);
}

/* get in */
void sub_17CF30(Prop *obj, Prop *rider, int n)
{
    Player *player = rider->player;
    Chr *chr = rider->chr;
    Vehicle *v = (Vehicle *)obj->data;
    Seat *seat = &v->seat[n];

    if (resolve(&seat->rider))
        return;
    if (seat->kind == 0) {
        SoundRequest sound;
        int id;
        v->state = 0;
        id = v->def->startSound;
        sub_45390(&sound);
        sound.hasPos = 1;
        sound.id = id;
        sound.pos.x = obj->pos.x;
        sound.pos.y = obj->pos.y;
        sound.pos.z = obj->pos.z;
        sub_45820(&sound);
    }
    if (seat->gun >= 0 && seat->gun < v->numGuns)
        v->gun[seat->gun].target->unkD8 = rider;
    if (seat->kind != 2) {
        sub_5C1C0(rider->obj, 1, 0.4f);
        sub_1B6600(chr);
    }
    if (player) {
        player->flags &= ~0x80;
        playerSetState(player, 0x400);
        if (player->view) {
            if (v->flags & 1) {
                if (seat->kind == 0)
                    sub_14EB20(player->controller, v->def->unk00);
                else if (seat->gun >= 0 && seat->gun < v->numGuns)
                    sub_14ECB0(player->controller, v->def->unk00);
            } else {
                if (seat->kind == 0)
                    sub_14E770(player->controller, v->def->unk00);
                else if (seat->gun >= 0 && seat->gun < v->numGuns)
                    sub_14E960(player->controller, v->def->unk00);
            }
            if (seat->kind != 4 && seat->kind != 3) {
                int fixed = dword_6D6138;
                sub_CB060(player->view, v->def->camera, 0.0f, 0.0f, 0.0f, 0.0f);
                if (!fixed)
                    sub_CBCF0(player->view, 5, rider);
            }
        }
    }
    seat->rider = rider->id;
    chr->unkC08 = obj->id;
    chr->unkC0C = n;
    chr->flags24 |= 0x100;
    chr->unkC04 = 0;
    rider->unk032 = 2;
    if (seat->anim[0])
        sub_5F460(rider, seat->anim[0], 0.0f, 1.0f);
    if (v->entered)
        v->entered(v->prop, chr);
    sub_17C4C0(rider, seat, obj->body);
    sub_5FEC0(rider, 0);
    sub_17AEE0(obj, seat);
    if (player)
        sub_176A90(player, obj);
}

/* get into the nearest free seat; 1 when it did */
int sub_17DFB0(Prop *obj, Prop *rider)
{
    int seat;

    if (!sub_17A260(obj))
        return 0;
    if (!rider->player || sub_172C30(rider->player->state)) {
        seat = sub_176720(rider, obj, 0);
        if (seat != -1) {
            sub_17CF30(obj, rider, seat);
            return 1;
        }
    }
    return 0;
}

/* a character stands where the vehicle is: let it get in, or put it beside */
void sub_17E5C0(Prop *obj, Prop *other, int enter)
{
    if (other->player && other->player->controller < 0)
        return;
    if (other->player && enter && sub_17A260(obj) && sub_172C30(other->player->state)) {
        sub_17DFB0(obj, other);
    } else {
        PathState *path = &((Vehicle *)obj->data)->path;
        Chr *chr = other->chr;
        int node = sub_176E20(pathNode(path, &other->pos), dword_53A3C8[chr->type48].unk24, 0, 3);
        if (node >= 0)
            sub_DA280(chr, node, 0);
    }
}

/* the same as resolve, with one return (sub_17D1D0) */
static __forceinline Prop *findRider(unsigned int *handle)
{
    Prop *found = 0;

    if (*handle) {
        Prop *slot = &g_props[*handle >> 22];
        if (slot->id != *handle) {
            *handle = 0;
            found = 0;
        } else {
            found = slot;
        }
    }
    return found;
}

/* a player on foot who looks at a seat near by may get in: the text for it, and the button */
static void sub_17D1D0(Prop *obj)
{
    Vehicle *v = (Vehicle *)obj->data;
    float *matrix;
    unsigned int i;

    if (v->state || (v->flags & 0x10))
        return;
    matrix = bodyGet(obj->body)->unk000;
    for (i = 0; i < (unsigned int)g_numPlayers; i++) {
        Player *player = &g_players[i];
        Prop *prop = player->prop;
        Chr *chr = prop->chr;
        Prop *rider;
        Seat *seat, *s;
        Vec3 way;
        float low, high, feet, head, nearest, lx, lz;
        BoxCorner *box;
        int side, found, j, last, text;
        unsigned int k;

        if (!sub_172C30(player->state))
            continue;
        feet = prop->pos.y;
        low = (obj->centre.y + obj->pos.y) - obj->unk1C0.y;
        high = (obj->centre.y + obj->pos.y) + obj->unk1C0.y;
        head = dword_53A3C8[chr->type48].unk1C + feet;
        if (!((feet > low && high > feet) || (head > low && high > head) || (low > feet && head > high) || (feet > low && high > head)))
            continue;
        box = (BoxCorner *)sub_167A90(obj->body);
        nearest = 3.4028235e38f;
        for (j = 4, last = 0; j; last = j) {
            BoxCorner *from = &box[last], *to;
            float dx, dz, ex, ez, dist;
            j--;
            to = &box[j];
            ex = -(from->z - to->z);
            ez = from->x - to->x;
            dx = prop->pos.x - from->x;
            dz = prop->pos.z - from->z;
            if (dz * ez + dx * ex > 0.0f) {
                float scale = divSqrt(1.0f, ez * ez + ex * ex);
                ex = scale * ex;
                ez = scale * ez;
                dist = dz * ez + dx * ex;
                if (dist >= 0.0f && dist < nearest && dist < 2.0f) {
                    float ax = to->x - from->x, az = to->z - from->z;
                    float along = az * dz + ax * dx;
                    float ox = 0.0f, oz = 0.0f;

                    /* how far beyond the ends of the edge */
                    if (along < 0.0f) {
                        ox = dx;
                        oz = dz;
                    } else if (along > az * az + ax * ax) {
                        ox = dx - ax;
                        oz = dz - az;
                    }
                    if (oz * oz + ox * ox < 4.0f) {
                        nearest = dist;
                        way.x = ex;
                        way.z = ez;
                    }
                }
            }
        }
        if (!(nearest < 3.4028235e38f))
            continue;
        seat = 0;
        found = -1;
        side = sub_151190(prop->pos.x, prop->pos.z, box[0].x, box[0].z, box[1].x, box[1].z, box[2].x, box[2].z, box[3].x, box[3].z);
        for (k = 0; k < (unsigned int)v->numSeats; k++) {
            Vec3 place, at;
            int seatSide;
            s = &v->seat[k];
            place.x = s->pos.x;
            place.y = s->pos.y;
            place.z = s->pos.z;
            matRotateVec(matrix, &place);
            at.x = obj->pos.x + place.x;
            at.z = obj->pos.z + place.z;
            seatSide = sub_151190(at.x, at.z, box[0].x, box[0].z, box[1].x, box[1].z, box[2].x, box[2].z, box[3].x, box[3].z);
            if (!seatSide) {
                float dist = SQ(at.x - prop->pos.x) + SQ(at.z - prop->pos.z);
                if (dist < 4.0f) {
                    float len;
                    seat = s;
                    found = k;
                    divSqrt(1.0f, dist);            /* the result is not used, in the original either */
                    way.x = prop->pos.x - at.x;
                    way.z = prop->pos.z - at.z;
                    len = way.z * way.z + way.x * way.x;
                    if (len > 0.0000001f) {
                        float scale = divSqrt(1.0f, len);
                        way.x = scale * way.x;
                        way.z = scale * way.z;
                    }
                    break;
                }
            } else if (seatSide & side) {
                seat = s;
                found = k;
                break;
            } else if (!seat || !s->kind) {
                rider = resolve(&s->rider);
                if (!rider || rider->kind == 0x1000) {
                    seat = s;
                    found = k;
                }
            }
        }
        if (!seat)
            continue;
        lx = player->unk0C0;
        lz = player->unk0C8;
        if (lz * lz + lx * lx > 0.0000001f) {
            float scale = divSqrt(1.0f, lz * lz + lx * lx);
            lx = scale * lx;
            lz = scale * lz;
        }
        if (!(lz * way.z + lx * way.x < -0.2f))
            continue;
        {
            Vec3 *point = partPoint(obj->obj->model, seat->point);
            Vec3 d, there;

            d.x = point->x;
            d.y = point->y;
            d.z = point->z;
            matRotateVec(matrix, &d);
            vecPlus(&there, &obj->pos, &d);
            d.x = there.x - player->unk0B4.x;
            d.y = there.y - player->unk0B4.y;
            d.z = there.z - player->unk0B4.z;
            sub_17A2E0(obj, 0);
            rider = sub_88C60(player->unkF54, &player->unk0B4, &d, 0, 0, 0, 0, 0x2111078, 0, 0);
            sub_17A2E0(obj, 1);
        }
        if (rider)
            continue;
        rider = findRider(&seat->rider);
        if ((!rider || !rider->player) && (padGetButtons(player->num) & player->controls.button[2])) {
            if (rider && rider->kind == 0x1000) {
                propFree(rider);
                rider = 0;
            }
            if (rider)
                sub_17C740(obj, rider, seat->anim[1], 1);
            else
                sub_17CF30(obj, player->prop, found);
            padConsume(i, player->controls.button[2]);
            continue;
        }
        switch (seat->kind) {
        case 0:
            text = 5655;
            break;
        case 1:
        case 2:
            text = 5656;
            break;
        case 3:
        case 4:
            text = 5657;
            break;
        default:
            continue;
        }
        if (player->controller >= 0)
            sub_1405B0(player->controller, player->controls.button[2], text);
    }
}

/* a value that goes towards another, at most step at once */
static __inline float towards(float *value, float target, float step)
{
    float d = target - *value;
    return MIN(absf(d), step) * signOf(d) + *value;
}

/* a vehicle, each tick. The place of `seat` behind the first test is the original's (the address is loaded only when there are seats) */
void sub_17E680(Prop *obj)
{
    int body = obj->body;
    float *velocity = sub_1679F0(body);
    float *matrix = bodyGet(body)->unk000;
    float mass = bodyMass(body);
    Vehicle *v;
    float dt;
    Vec3 dir;
    int i;

    dt = 1.0f / dword_4E8CEC;
    dt *= dword_4E794C;
    v = (Vehicle *)obj->data;
    if (dword_4E7944) {
        approachValue(&v->soundVolume, 0.0f, 0.1f);
        if (sub_1679A0(body)) {
            v->speed = 0.0f;
            v->path.contactSpeed = 0.0f;
            v->path.contactTime = 0;
        } else {
            float ground, speed, weight;
            Vec3 force;

            obj->flags018 |= 0x40;
            v->flags &= ~0x60000;
            if (v->update)
                v->update(obj);
            weight = v->def->gravity * mass * -9.81f;
            if ((v->flags & 0x20) && (v->flags & 0x80000))
                weight *= 0.25f;
            force.x = 0.0f;
            force.y = weight;
            force.z = 0.0f;
            sub_16C630(obj->body, &force.x);
            sub_174860(obj);
            sub_176530(obj);
            sub_174D60(obj);
            if (v->flags & 0x100000) {
                dir.x = -matrix[8];
                dir.y = -matrix[9];
                dir.z = -matrix[10];
            } else {
                dir.x = matrix[8];
                dir.y = matrix[9];
                dir.z = matrix[10];
            }
            if ((v->state == 1 || v->state == 2 || v->state == 3 || v->state == 4) && matrix[5] > 0.707f)
                v->state = 0;
            ground = sub_C3E60(&obj->pos, 1.0f, 1.0f, &obj->unk21C, 0, 0);
            if (ground != -3.4028235e38f)
                v->ground = ground;
            if (v->flags & 1) {
                speed = velocity[2] * dir.z + velocity[1] * dir.y + velocity[0] * dir.x;
                speed = absf(speed);
            } else {
                speed = velocity[2] * dir.z + velocity[1] * dir.y + velocity[0] * dir.x;
                if (speed < 0.0f)
                    speed = 0.0f;
            }
            v->speed = speed;
        }
        v->brake = 0.0f;
        v->throttle = 0.0f;
        sub_175150(obj);
        sub_17D1D0(obj);
        {
            Prop *driver = 0;
            if (sub_179F70(obj, &driver) && driver && driver->player)
                v->path.walk.node = driver->chr->node;
        }
        switch (v->state) {
        case 0: {
            int used = 0, n = 0;
            if (n < v->numSeats) {
                Seat *seat = v->seat;
                do {
                    Prop *rider = resolve(&seat->rider);
                    Player *player;
                    Chr *chr;

                    if (!rider)
                        continue;
                    player = rider->player;
                    used = used || player;
                    chr = rider->kind == 8 ? rider->chr : 0;
                    if (player && !(player->state & 0x410) && !netIsActive()) {
                        sub_17C740(obj, rider, 0, 0);
                        continue;
                    }
                    sub_17BD10(rider, obj);
                    if (seat->anim[0] && modelIsPlaying(rider, seat->anim[0])) {
                        if (sub_59DD0(rider->obj)) {
                            sub_17C4C0(rider, seat, body);
                            sub_5FEC0(rider, 0);
                            sub_17AEE0(obj, seat);
                            if (v->flags & 2)
                                rider->flags &= ~1;
                        }
                        continue;
                    }
                    if (seat->anim[1] && modelIsPlaying(rider, seat->anim[1])) {
                        if (sub_59DD0(rider->obj) || sub_61570(rider, 1)) {
                            sub_17AEE0(obj, seat);
                            sub_5FEC0(rider, 0);
                            sub_177250(obj, seat, &rider->pos, &rider->heading);
                            sub_176FB0(obj, rider, 1);
                            if (chr)
                                chr->node = sub_9BCF0(&rider->pos, 0.0f);
                            if (sub_176910(obj, rider))
                                sub_17E5C0(obj, rider, 0);
                        }
                        continue;
                    }
                    if (seat->gun >= 0 && seat->gun < v->numGuns && (seat->kind == 4 || seat->kind == 3)
                        && player && player->view && player->view->unk26C && *player->view->unk26C == 0)
                        player->view->flags |= 0x10000;
                    if (player && player->view) {
                        PlayerView *view = player->view;
                        if (view->unkFC8 >= 1.0f && seat->kind != 4 && seat->kind != 3) {
                            if (view->unkFE0 != 0.0f && absf(rider->heading - obj->heading) < 0.01f) {
                                view->unkFE8 = view->unkFE0 - view->unkFE8;
                                sub_CB060(view, v->def->camera, 0.0f, 0.0f, 0.0f, 0.0f);
                            } else {
                                sub_CBCF0(view, 4, player->prop);
                                view->unkFC8 = 0.0f;
                            }
                        }
                    }
                    if (chr && !(chr->flags24 & 0x108)) {
                        sub_17C740(obj, rider, 0, 1);
                    } else if (rider->kind == 8 && (!player || player->state != 0x10) && (!chr || !(chr->flags24 & 8))) {
                        sub_17C4C0(rider, seat, body);
                    }
                } while (n++, seat++, n < v->numSeats);
            }
            if (used)
                v->driverTime += dword_4E7944;
            else
                v->driverTime = 0;
            sub_17CCD0(body);
            break;
        }
        case 1:
            if (v->flags & 0x10)
                break;
            for (i = 0; i < g_numPlayers; i++) {
                Prop *prop = g_chrs[i].prop;
                Player *player = prop->player;

                if ((player->controls.button[2] & padGetButtons(player->num)) && player->state == 2) {
                    float *pos = sub_1679D0(obj->body);
                    Vec3 at;
                    at.x = prop->centre.x + prop->pos.x;
                    at.y = prop->centre.y + prop->pos.y;
                    at.z = prop->centre.z + prop->pos.z;
                    dir.x = at.x - pos[0];
                    dir.y = at.y - pos[1];
                    dir.z = at.z - pos[2];
                    if (absf(dir.x) < obj->unk1C0.x + 1.0f && absf(dir.y) < obj->unk1C0.y + 1.0f && absf(dir.z) < obj->unk1C0.z + 1.0f) {
                        sub_5F460(prop, 46, 0.25f, 3.0f);
                        sub_167880(body);
                        padConsume(i, player->controls.button[2]);
                        if (absf(matrix[9]) > 0.956f)
                            v->state = 4;
                        else if (matrix[2] * dir.z + matrix[1] * dir.y + matrix[0] * dir.x > 0.0f)
                            v->state = 2;
                        else
                            v->state = 3;
                        break;
                    }
                }
            }
            break;
        case 2:
        case 3:
        case 4: {
            float *spin = sub_167A10(obj->body);

            v->brake = v->def->brake;
            sub_167880(body);
            if (lenSq(spin) < 4.0f) {
                float *pos = sub_1679D0(obj->body);
                float *axis = &matrix[(v->state == 4 ? 2 : 0) * 4];
                float push;
                Vec3 at, force;

                at.x = axis[0] * 50.0f;
                at.y = axis[1] * 50.0f;
                at.z = axis[2] * 50.0f;
                at.x = pos[0] + at.x;
                at.y = pos[1] + at.y;
                at.z = pos[2] + at.z;
                if (v->state == 2)
                    push = mass * -0.5f;
                else if (v->state == 3)
                    push = mass * 0.5f;
                else
                    push = mathSign(matrix[9]) * mass * -0.5f;
                force.x = matrix[4] * push;
                force.y = matrix[5] * push;
                force.z = matrix[6] * push;
                sub_16C820(body, &at, &force);
                at.x = at.x - pos[0];
                at.y = at.y - pos[1];
                at.z = at.z - pos[2];
                at.x = at.x * -1.0f;
                at.y = at.y * -1.0f;
                at.z = at.z * -1.0f;
                at.x = pos[0] + at.x;
                at.y = pos[1] + at.y;
                at.z = pos[2] + at.z;
                force.x = force.x * -1.0f;
                force.y = force.y * -1.0f;
                force.z = force.z * -1.0f;
                sub_16C820(body, &at, &force);
            }
            break;
        }
        }
    }
    v->lastVelocity.x = velocity[0];
    v->lastVelocity.y = velocity[1];
    v->lastVelocity.z = velocity[2];
    if (obj->modelNum == 11) {
        float sum[2];
        int part[2];
        float *turn;

        sum[0] = 0.0f;
        sum[1] = 0.0f;
        part[0] = 3;
        part[1] = 4;
        for (i = 0; i < v->def->numWheels; i++)
            sum[v->wheel[i].place.x > 0.0f ? 0 : 1] += v->wheel[i].unk58;
        turn = (float *)dbAlloc(128);
        for (i = 0; i < 2; i++) {
            float share = 1.0f / (v->def->numWheels >> 1);
            float x;
            v->trackSpeed[i] = towards(&v->trackSpeed[i], share * sum[i] * 0.2f, 0.1f);
            x = v->trackSpeed[i] * dt + v->trackPos[i];
            /* worked out in degrees, and back: the product of the two factors is 1 and stays in the code. The 360 is a guess, any number with that product would do */
            v->trackPos[i] = x - (float)floor(x * 360.0f * (1.0f / 360.0f)) * 360.0f * (1.0f / 360.0f);
            sub_153550(turn, v->trackPos[i], 0.0f, 0.0f);
            objSetPartAnim(obj->obj, part[i], turn);
            turn += 16;
        }
    }
    sub_179C30(obj);
}

/* turn the wheels by a time step, and work out how fast the engine turns */
void sub_1753A0(Prop *obj, float dt)
{
    Vehicle *v = (Vehicle *)obj->data;
    int i;

    v->unk528 = v->def->minTurn;
    for (i = 0; i < v->def->numWheels; i++) {
        VehicleWheel *w = &v->wheel[i];
        float limit = (*w->unk00 * v->def->maxTurn) / v->def->ratio[MAX(v->unk5C, 1) - 1];
        float turn;

        w->unk54 = MIN(limit, MAX(-limit, w->unk54));
        w->unk58 = w->unk54 * w->unk20;
        turn = v->def->ratio[v->unk5C - 1] * absf(w->unk58);
        v->unk528 = MAX(turn, v->unk528);
        w->unk18 = dt * w->unk58 + w->unk18;
        w->unk54 = w->unk4C * dt + w->unk54;
        w->unk58 = w->unk54 * w->unk20;
        w->unk4C = w->unk50;
    }
    v->unk528 = MIN(v->def->maxTurn, MAX(v->unk528, v->def->minTurn));
}

/* the place of a seat in the world */
Vec3 *sub_1774A0(Prop *obj, int n, Vec3 *out)
{
    Seat *seat = &((Vehicle *)obj->data)->seat[n];
    Vec3 d;

    d.x = seat->pos.x;
    d.y = seat->pos.y;
    d.z = seat->pos.z;
    matRotateVec(bodyGet(obj->body)->unk000, &d);
    out->x = obj->pos.x + d.x;
    out->y = obj->pos.y + d.y;
    out->z = obj->pos.z + d.z;
    return out;
}

int sub_4A140(float x, float z, float radius, float (*points)[2], int count);
void sub_9DB10(int node, int *nodes, int *numNodes, int *links, int *numLinks, int max, int without);

static __inline float lengthSquared(float x, float y, float z)
{
    return x * x + y * y + z * z;
}

/* one node for sub_177530: is it outside of the vehicle, on the side of the seat and further out than it, and nearer than the best so far? A macro is a guess: the piece stands twice
   in the original, and it reads nodes[i] again at the end (1778D6), which an argument of a function would not; without `do .. while (0)` one jump (177786) lands an instruction earlier */
#define TRY_NODE(index) do { \
    node = &g_pathNodes[index]; \
    if (!sub_4A140(node->pos.x, node->pos.z, radius, box, 4)) { \
        d.x = node->pos.x - centre.x; \
        d.y = node->pos.y - centre.y; \
        d.z = node->pos.z - centre.z; \
        matInvRotateVec(matrix, &d.x); \
        if (signOf(d.x) == signOf(seat->pos.x) && absf(d.x) > absf(seat->pos.x)) { \
            float distance = lengthSquared(node->pos.x - place.x, node->pos.y - place.y, node->pos.z - place.z); \
            if (distance < least) { \
                least = distance; \
                best = index; \
            } \
        } \
    } \
} while (0)

/* the path node from which somebody can get into a seat: outside of the vehicle, on the side of the seat and further out than it. The nearest one, or the
   closest of those around it; -1 none */
int sub_177530(Prop *obj, int n, float radius)
{
    float *matrix = bodyGet(obj->body)->unk000;
    float (*box)[2] = (float (*)[2])sub_167A90(obj->body);
    Seat *seat = &((Vehicle *)obj->data)->seat[n];
    float least = 3.4028235e38f;
    int best = -1;
    Vec3 place, centre, d;
    int nodes[20];
    int nearest;
    PathNode *node;

    sub_1774A0(obj, n, &place);
    nearest = sub_9BCF0(&place, 0.0f);
    centre.x = obj->pos.x + obj->centre.x;
    centre.y = obj->pos.y + obj->centre.y;
    centre.z = obj->pos.z + obj->centre.z;
    TRY_NODE(nearest);
    if (best < 0) {
        int count = 0, i;

        sub_9DB10(nearest, nodes, &count, 0, 0, 20, 0x1C0020);
        for (i = 0; i < count; i++) {
            if (nodes[i] == nearest)
                continue;
            TRY_NODE(nodes[i]);
        }
    }
    return best;
}

static __inline void gearStart(GearState *gears, int gear)
{
    gears->unk00 = 1;
    gears->gear = gear;
}

/* forwards or backwards, from what the driver wants */
void sub_177960(Prop *obj, VehicleInput *input)
{
    Vehicle *v = (Vehicle *)obj->data;
    int old = v->unk5C;
    Prop *driver = 0;
    int way = 0;

    if (v->flags & 1)
        v->flags &= ~0x100000;
    if ((v->flags & 0x10000) || !v->gear) {
        driver = findProp(&input->driver);
        if (v->flags & 1) {
            if (absf(input->drive) > 0.001f)
                way = 1;
            v->flags &= ~0x100000;
        } else if (input->forwards > 0.001f) {
            way = 1;
            v->flags &= ~0x100000;
        } else if (input->backwards > 0.001f) {
            way = 2;
            v->flags |= 0x100000;
        }
        switch (way) {
        case 1:
            gearStart(&v->gears, 1);
            if (v->gearChanged)
                v->gearChanged(v->prop, &old);
            if (driver && driver->player && driver->player->view)
                sub_CB060(driver->player->view, v->def->camera, 0.0f, 0.0f, 0.0f, 0.0f);
            break;
        case 2:
            gearStart(&v->gears, 2);
            if (v->gearChanged)
                v->gearChanged(v->prop, &old);
            if (driver && driver->player && driver->player->view)
                sub_CB060(driver->player->view, v->def->camera, 180.0f, 0.0f, 0.0f, 0.0f);
            break;
        }
    }
}

/* the gears change by themselves */
void sub_177AE0(Prop *prop)
{
    Vehicle *v = (Vehicle *)prop->data;
    float speed = v->speed * 3600.0f;
    int old = v->unk5C;

    speed *= 0.000625f;
    if (v->flags & 0x10000) {
        if (v->gear && v->throttle < 0.01f) {
            v->unk5C = 0;
            v->gear = 0;
            v->flags &= ~0x100000;
        }
    } else {
        switch (v->gear) {
        case 2:
            if (speed > v->def->up[v->unk5C])
                v->unk5C = MIN(v->unk5C + 1, v->def->lowestGear);
            else if (v->def->down[v->unk5C] > speed) {
                if (v->unk5C > 1)
                    v->unk5C = MAX(v->unk5C - 1, 0);
                else if (v->throttle < 0.01f)
                    v->unk5C = 0;
            }
            break;
        case 1:
            if (speed > v->def->up[v->unk5C])
                v->unk5C = MIN(v->unk5C + 1, 5);
            else if (v->def->down[v->unk5C] > speed) {
                if (v->unk5C > 1)
                    v->unk5C = MAX(v->unk5C - 1, 0);
                else if (v->throttle < 0.01f)
                    v->unk5C = 0;
            }
            break;
        }
        if ((!v->unk5C || v->def->down[v->unk5C] > speed) && v->gear && v->throttle < 0.01f) {
            v->unk5C = 0;
            v->gear = 0;
            v->flags &= ~0x100000;
        }
    }
    if (v->unk5C != old && v->gearChanged)
        v->gearChanged(v->prop, &old);
}

/* the text for the gear: backwards, its number with an ending, or none */
char *sub_177C20(Prop *prop, char *text)
{
    Vehicle *v = (Vehicle *)prop->data;

    switch (v->gear) {
    case 0:
        strcpy(text, sub_3D7B0(0x1912));
        break;
    case 1:
        if (v->unk5C) {
            sprintf(text, "%i%s", v->unk5C, sub_3F7C0(v->unk5C));
            break;
        }
        strcpy(text, sub_3D7B0(0x1913));
        break;
    case 2:
        strcpy(text, sub_3D7B0(0x1916));
        break;
    }
    return text;
}

/* does a player of this machine drive it? */
int sub_177CE0(Vehicle *v)
{
    int i;

    for (i = 0; i < v->numSeats; i++) {
        if (v->seat[i].rider && !v->seat[i].kind) {
            Prop *rider = resolve(&v->seat[i].rider);
            if (rider && rider->player && rider->player->controller >= 0)
                return 1;
        }
    }
    return 0;
}

static __inline void pathStart(PathState *path, int id)
{
    path->from = id;
    path->current = id;
}

/* start again from the path node next to the vehicle */
void sub_177F20(Prop *obj)
{
    Vehicle *v = (Vehicle *)obj->data;
    Vec3 pos;
    int id;

    pos.x = obj->centre.x + obj->pos.x;
    pos.y = obj->centre.y + obj->pos.y;
    pos.z = obj->centre.z + obj->pos.z;
    id = g_pathNodes[sub_9BCF0(&pos, 0.0f)].id;
    pathStart(&v->path, id);
    v->path.next = g_pathNodes[v->path.walk.next].id;
}

/* a path node lies ahead of the vehicle, not too near: the angle grows with the distance */
int sub_177FB0(Prop *obj, int node)
{
    float *matrix = bodyGet(obj->body)->unk000;
    PathNode *p = &g_pathNodes[node];
    Vec3 d;
    float dist, inv;

    d.x = p->pos.x - sub_1679D0(obj->body)[0];
    d.y = p->pos.y - sub_1679D0(obj->body)[1];
    d.z = p->pos.z - sub_1679D0(obj->body)[2];
    dist = HYPOTENUSE(d.x, d.z);
    inv = 1.0f / dist;
    d.x = inv * d.x;
    d.z = inv * d.z;
    if (!(dist > 8.0f)) {
        dist = MIN(dist, 8.0f);
        dist = dist * 0.125f;
        if (matrix[10] * d.z + matrix[8] * d.x < -cosTurn(0.017453292f * (60.0f - dist * 55.0f)))
            return 1;
    }
    return 0;
}

/* does the player drive a vehicle? */
int sub_179E70(Player *player)
{
    Chr *chr = player->prop->chr;

    if (chr && player->state == 0x400) {
        Prop *obj = resolve(&chr->unkC08);
        if (obj) {
            Vehicle *v = (Vehicle *)obj->data;
            int i;
            for (i = 0; i < v->numSeats; i++)
                if (v->seat[i].rider == chr->prop->id)
                    return v->seat[i].kind == 0;
        }
    }
    return 0;
}

static Prop *dword_74C4B0[10];                  /* props that take no part in a search for the moment */
static int dword_74C4D8[10];                    /* and the flags taken from them */
static int dword_74C500;                        /* how many */

/* leave a vehicle, its riders and its guns out of searches (0), or put all of them back (1) */
void sub_17A2E0(Prop *obj, int on)
{
    if (on) {
        if (dword_74C500) {
            do {
                if (!dword_74C500--)
                    break;
                dword_74C4B0[dword_74C500]->flags |= dword_74C4D8[dword_74C500];
                dword_74C4B0[dword_74C500] = 0;
            } while (dword_74C500);
        }
    } else if (obj->kind == 0x400000) {
        Vehicle *v = (Vehicle *)obj->data;
        int i;

        dword_74C4B0[dword_74C500] = obj;
        dword_74C4D8[dword_74C500] = obj->flags & 0x60;
        obj->flags &= ~dword_74C4D8[dword_74C500];
        dword_74C500++;
        for (i = 0; i < v->numSeats; i++) {
            Prop *rider = resolve(&v->seat[i].rider);
            Prop *gun;
            Unit *unit;
            if (rider) {
                dword_74C4B0[dword_74C500] = rider;
                dword_74C4D8[dword_74C500] = rider->flags & 0x60;
                rider->flags &= ~dword_74C4D8[dword_74C500];
                dword_74C500++;
            }
            if (v->seat[i].gun >= 0 && v->seat[i].gun < v->numGuns
                && (unit = v->gun[v->seat[i].gun].target) != 0 && (gun = unit->prop) != 0) {
                dword_74C4B0[dword_74C500] = gun;
                dword_74C4D8[dword_74C500] = v->gun[v->seat[i].gun].target->prop->flags & 0x60;
                v->gun[v->seat[i].gun].target->prop->flags &= ~dword_74C4D8[dword_74C500];
                dword_74C500++;
            }
        }
    }
}

/* a vehicle is hit: its springs feel it, too */
void sub_17BB10(Damage *hit)
{
    Vehicle *v = (Vehicle *)hit->target->data;
    Vec3 pos, dir, push;
    float inv, amount;

    if (dword_79094C == 5)
        sub_21BC00(hit->target, hit);
    if (hit->position) {
        pos.x = hit->position->x;
        pos.y = hit->position->y;
        pos.z = hit->position->z;
    } else {
        pos.x = hit->target->pos.x;
        pos.y = hit->target->pos.y;
        pos.z = hit->target->pos.z;
    }
    if (hit->unk2C) {
        dir.x = -hit->unk2C->x;
        dir.y = -hit->unk2C->y;
        dir.z = -hit->unk2C->z;
    } else if (hit->direction) {
        dir.x = hit->direction->x;
        dir.y = hit->direction->y;
        dir.z = hit->direction->z;
    } else {
        dir.x = hit->target->pos.x - pos.x;
        dir.y = hit->target->pos.y - pos.y;
        dir.z = hit->target->pos.z - pos.z;
    }
    inv = 1.0f / sqrtGuess(dir.z * dir.z + dir.y * dir.y + dir.x * dir.x);
    dir.x = inv * dir.x;
    dir.y = inv * dir.y;
    dir.z = inv * dir.z;
    amount = hit->unk34 * hit->amount * 15.0f;
    push.x = amount * dir.x;
    push.y = amount * dir.y;
    push.z = amount * dir.z;
    sub_174EC0(hit->target, &pos, &push);
    sub_172170(hit);
    if (v->hit)
        v->hit(v->prop, hit);
}

/* the vehicle runs into a character: its springs feel it */
void sub_17BC90(Prop *obj, Contact *contact, float speed)
{
    if (contact->kind == 3 && speed < 0.0f) {
        Vec3 push;
        float amount = speed * -40.0f;

        push.x = contact->normal.x * amount;
        push.y = contact->normal.y * amount;
        push.z = contact->normal.z * amount;
        sub_174EC0(obj, &contact->pos, &push);
        sub_179F70(obj, (Prop **)&contact);
    }
}

/* the nearest vehicle with a free seat within the distance */
Prop *sub_17C6A0(Vec3 *pos, float distance)
{
    PlacedProp *placed;
    Prop *found = 0;

    distance *= distance;
    for (placed = dword_7A20C0; placed; placed = placed->next) {
        if (sub_17A260(placed->prop)) {
            Prop *obj = placed->prop;
            Vec3 at;
            float d;

            at.x = obj->centre.x + obj->pos.x;
            at.y = obj->centre.y + obj->pos.y;
            at.z = obj->centre.z + obj->pos.z;
            d = SQ(at.x - pos->x) + SQ(at.y - pos->y) + SQ(at.z - pos->z);
            if (d < distance) {
                distance = d;
                found = placed->prop;
            }
        }
    }
    return found;
}

/* a character pushes a vehicle, or the reverse: a contact made by hand */
void sub_17CAE0(Prop *obj, BodyPush *push)
{
    Contact contact;
    Vec3 pos, normal, at, speed, own;
    Prop *prop = push->prop;
    Chr *chr = prop->chr;

    if (chr && prop->kind == 8) {
        pos.x = prop->centre.x + prop->pos.x;
        pos.y = prop->centre.y + prop->pos.y;
        pos.z = prop->centre.z + prop->pos.z;
        normal.x = push->x;
        normal.y = 0.0f;
        normal.z = push->z;
        at.x = (-dword_53A3C8[chr->type48].unk24) * normal.x + pos.x;
        at.y = (-dword_53A3C8[chr->type48].unk24) * normal.y + pos.y;
        at.z = (-dword_53A3C8[chr->type48].unk24) * normal.z + pos.z;
        if (dword_4E7944 > 0) {
            own.x = prop->velocity.x * ((float)dword_4E8CEC / dword_4E794C);
            own.y = prop->velocity.y * ((float)dword_4E8CEC / dword_4E794C);
            own.z = prop->velocity.z * ((float)dword_4E8CEC / dword_4E794C);
        } else {
            own.x = prop->velocity.x * (float)dword_4E8CEC;
            own.y = prop->velocity.y * (float)dword_4E8CEC;
            own.z = prop->velocity.z * (float)dword_4E8CEC;
        }
        sub_166060(obj->body, &at, &speed);
        own.x = speed.x + own.x;
        own.y = speed.y + own.y;
        own.z = speed.z + own.z;
        sub_1665F0(&contact, &pos, &normal, 0.0f, 0.0f, 0, obj, prop, -1);
        sub_17BC90(obj, &contact, own.z * normal.z + own.y * normal.y + own.x * normal.x);
    }
}

/* the guns of a vehicle keep their direction while it turns, and its riders their seats */
void sub_17C2E0(Prop *obj)
{
    Vehicle *v = (Vehicle *)obj->data;
    int i;

    for (i = 0; i < v->numSeats; i++) {
        Seat *seat = &v->seat[i];
        if (seat->gun >= 0 && seat->gun < v->numGuns) {
            Unit *unit = v->gun[seat->gun].target;
            Prop *user = unit->unkD8;
            if (user) {
                Prop *prop = unit->prop;
                float turnX = mathWrapDiff(prop->prevAngles[0], prop->unk0C0, -180.0f, 180.0f);
                float turnY = mathWrapDiff(prop->prevAngles[1], prop->heading, -180.0f, 180.0f);
                if (user->player) {
                    unit->unk1C -= turnX;
                    unit->unk24 -= turnY;
                    if (unit->unk34 != unit->unk38)
                        unit->unk1C = clamp(unit->unk1C, unit->unk34, unit->unk38);
                    if (unit->unk3C != unit->unk40)
                        unit->unk24 = clamp(unit->unk24, unit->unk3C, unit->unk40);
                } else if (user->kind == 8 && !user->chr->target) {
                    unit->unk4C -= turnX * 0.08f;
                    unit->unk50 -= turnY * 0.025f;
                }
            }
        }
        if (seat->rider)
            sub_17AEE0(obj, seat);
    }
}

int sub_A5070(Prop *other, Vec3 *pos, float radius, int shape, Prop *prop, ContactQuery *query);
int sub_166B60(int mask, int body);
int sub_166B90(int body, Vec3 *pos, float radius, int unused, Prop *other, Contact **list);

/* against what a prop is tested: 0 its own shapes(?), 1 those of its body, 2 the parts of its model */
static __inline int contactKind(Prop *obj, Prop *other)
{
    if (other->body && ((obj->flags & 0x8000) || (other->flags & 0x8000)))
        return 1;
    if ((S32(other->def, 0x28) & 0x1000000) || (other->flags & 0x4000))
        return 0;
    return 2;
}

/* the contacts of the wheels with the props around the vehicle; which shapes were hit, 0 = none */
int sub_175510(Prop *obj, ContactQuery *query)
{
    Vehicle *v = (Vehicle *)obj->data;
    Body *body = bodyGet(obj->body);
    int self = obj->body & 0xFFFF;
    int first = 1;
    int result = 0;
    float box[6], now[6];
    Prop *list[20];
    int count, i, k;

    for (i = 0; i < v->def->numWheels; i++) {
        now[0] = v->wheel[i].pos.x - v->wheel[i].radius;
        now[1] = v->wheel[i].pos.y - v->wheel[i].radius;
        now[2] = v->wheel[i].pos.z - v->wheel[i].radius;
        now[3] = v->wheel[i].pos.x + v->wheel[i].radius;
        now[4] = v->wheel[i].pos.y + v->wheel[i].radius;
        now[5] = v->wheel[i].pos.z + v->wheel[i].radius;
        if (first) {
            first = 0;
            for (k = 0; k < 6; k++)
                box[k] = now[k];
        } else {
            box[0] = box[0] < now[0] ? box[0] : now[0];
            box[1] = box[1] < now[1] ? box[1] : now[1];
            box[2] = box[2] < now[2] ? box[2] : now[2];
            box[3] = box[3] > now[3] ? box[3] : now[3];
            box[4] = box[4] > now[4] ? box[4] : now[4];
            box[5] = box[5] > now[5] ? box[5] : now[5];
        }
    }
    count = 0;
    for (i = 0; i < obj->numRooms; i++)
        count = sub_A2EE0(obj->rooms[i], box, (void **)list, count, 20, 120);
    for (i = 0; i < count; i++) {
        Prop *other = list[i];

        if ((other->body & 0xFFFF) >= self && (!other->body || !sub_1679A0(other->body)))
            continue;
        if (!sub_166B60((unsigned char)body->unk1CA, other->body))
            continue;
        switch (contactKind(obj, other)) {
        default:
            for (k = 0; k < v->def->numWheels; k++)
                result |= sub_929C0(other->obj, &v->wheel[k].pos, v->wheel[k].radius, k | 0x800, obj, query, 1, 0x24000);
            break;
        case 1:
            for (k = 0; k < v->def->numWheels; k++)
                result |= sub_166B90(other->body, &v->wheel[k].pos, v->wheel[k].radius, k, obj, &query->first);
            break;
        case 0:
            for (k = 0; k < v->def->numWheels; k++)
                result |= sub_A5070(other, &v->wheel[k].pos, v->wheel[k].radius, k, obj, query);
            break;
        }
    }
    return result;
}

/* less grip on a slope that is almost too steep, none beyond it */
static float sub_1758C0(Vec3 *normal, float grip)
{
    if (normal->y < 0.833f)
        grip = 0.0f;
    else if (normal->y < 0.866f)
        grip *= 1.0f - (0.866f - normal->y) * 30.303038f;
    return grip;
}

/* friction of a wheel at its contact: against sliding sideways, then along with its turning
   NONMATCHING: float registers and the order of factors (71 instructions besides registers, 27 bytes less); the frame and all its places, the order of the sums, stores, constants, tested bits and calls are the original's.
   Differential test: INCOMPLETE with seeds 1, 77 and 5303 (233, 238 and 244 runs the same, none different, 98% of the code run); on 1,000 made-up valid records the same, all of the code run */
static void sub_175910(int body, VehicleWheel *w, Contact *contact, float speed, Vec3 *velocity)
{
    Prop *prop = sub_1656B0(body);
    Vehicle *v = (Vehicle *)prop->data;
    Body *b = bodyGet(body);
    float mass = bodyMass(body);
    float weight = (1.0f / v->def->numWheels) * mass * -9.81f;
    Vec3 dir, side, way, slide, at, torque, r;
    float t, grip, slipAlong, slipAcross, dist;

    if (w->flags & 2) {
        int angle = (int)(w->angle * 325.94931f + 0.5f);
        dir.x = dword_7A38A0[(angle + 512) & 0x7FF];
        dir.y = 0.0f;
        dir.z = 0.0f - dword_7A38A0[angle & 0x7FF];
        matRotateVec(b, &dir);
    } else {
        dir.x = b->unk000[0];
        dir.y = b->unk000[1];
        dir.z = b->unk000[2];
    }
    side.x = dir.y * b->unk000[6] - dir.z * b->unk000[5];
    side.y = dir.z * b->unk000[4] - dir.x * b->unk000[6];
    side.z = dir.x * b->unk000[5] - dir.y * b->unk000[4];
    way.x = velocity->x - contact->normal.x * speed;
    way.y = velocity->y - contact->normal.y * speed;
    way.z = velocity->z - contact->normal.z * speed;
    t = way.z * side.z + way.y * side.y + way.x * side.x;
    slide.x = way.x - t * side.x;
    slide.y = way.y - t * side.y;
    slide.z = way.z - t * side.z;
    at.x = contact->pos.x - b->pos[0];
    at.y = contact->pos.y - b->pos[1];
    at.z = contact->pos.z - b->pos[2];
    slipAlong = absf(slide.z * dir.z + slide.y * dir.y + slide.x * dir.x);
    if ((v->flags & 0x20000) || w->unk00[1] * slipAlong * mass > absf(weight)) {
        grip = w->unk00[6];
        if (v->skidding)
            v->skidding(v->prop, contact);
        v->flags |= 0x20000;
    } else if (v->flags & 0x10000) {
        grip = w->unk00[3];
    } else {
        grip = w->unk00[4];
    }
    grip = grip * weight * 8.0f;
    slide.x *= grip;
    slide.y *= grip;
    slide.z *= grip;
    torque.x = at.y * slide.z - at.z * slide.y;
    torque.y = at.z * slide.x - at.x * slide.z;
    torque.z = at.x * slide.y - at.y * slide.x;
    b->torque[0] += torque.x;
    b->torque[1] += torque.y;
    b->torque[2] += torque.z;
    b->force[0] += slide.x;
    b->force[1] += slide.y;
    b->force[2] += slide.z;

    t = way.z * dir.z + way.y * dir.y + way.x * dir.x;
    slide.x = way.x - t * dir.x;
    slide.y = way.y - t * dir.y;
    slide.z = way.z - t * dir.z;
    r.x = contact->pos.x - w->pos.x;
    r.y = contact->pos.y - w->pos.y;
    r.z = contact->pos.z - w->pos.z;
    t = 0.0f - (r.z * dir.z + r.y * dir.y + r.x * dir.x);
    at.x = contact->pos.x + dir.x * t;          /* the contact, moved into the plane of the wheel */
    at.y = contact->pos.y + dir.y * t;
    at.z = contact->pos.z + dir.z * t;
    r.x = at.x - w->pos.x;
    r.y = at.y - w->pos.y;
    r.z = at.z - w->pos.z;
    dist = (r.z * r.z + r.y * r.y) + r.x * r.x;
    if (dist < 0.0001f)
        return;
    if (dist > w->radius * w->radius) {
        t = divSqrt(w->radius, dist);
        r.x = t * r.x;
        r.y = t * r.y;
        r.z = t * r.z;
    }
    {
        Vec3 spin, tread;       /* tread: the speed of the wheel's surface there */
        spin.x = w->unk58 * dir.x;
        spin.y = w->unk58 * dir.y;
        spin.z = w->unk58 * dir.z;
        tread.x = spin.y * r.z - spin.z * r.y;
        tread.y = spin.z * r.x - spin.x * r.z;
        tread.z = spin.x * r.y - spin.y * r.x;
        slide.x += tread.x;
        slide.y += tread.y;
        slide.z += tread.z;
    }
    slipAcross = absf(slide.z * side.z + slide.y * side.y + slide.x * side.x);
    if ((v->flags & 0x40000) || w->unk00[2] * slipAcross * mass > absf(weight)) {
        grip = sub_1758C0(&contact->normal, w->unk00[6]);
        v->flags |= 0x60000;
    } else if (v->flags & 0x10000) {
        grip = w->unk00[3];
    } else {
        grip = sub_1758C0(&contact->normal, w->unk00[4]);
    }
    grip = grip * weight * 8.0f;
    slide.x *= grip;
    slide.y *= grip;
    slide.z *= grip;
    if (!(v->flags & 0x10000)) {
        torque.x = r.y * slide.z - r.z * slide.y;
        torque.y = r.z * slide.x - r.x * slide.z;
        torque.z = r.x * slide.y - r.y * slide.x;
        w->unk4C += torque.z * dir.z + torque.y * dir.y + torque.x * dir.x;
        w->tick = dword_7DE318;
    }
    at.x = w->pos.x - b->pos[0];
    at.y = w->pos.y - b->pos[1];
    at.z = w->pos.z - b->pos[2];
    torque.x = at.y * slide.z - at.z * slide.y;
    torque.y = at.z * slide.x - at.x * slide.z;
    torque.z = at.x * slide.y - at.y * slide.x;
    b->torque[0] += torque.x;
    b->torque[1] += torque.y;
    b->torque[2] += torque.z;
    b->force[0] += slide.x;
    b->force[1] += slide.y;
    b->force[2] += slide.z;
}

/* a vehicle touches something: keep the hardest contact, and let the wheels grip. 0: the contact is left out */
int sub_17BDC0(int body, Contact *contact, int unused, float speed, Vec3 *velocity)
{
    Vehicle *v = (Vehicle *)sub_1656B0(body)->data;
    float *matrix = bodyGet(body)->unk000;
    int i;

    if ((bodyGetFlags(body) & 0x4000) || (contact->b && contact->b->body))
        v->flags &= ~0x10000;
    if (dword_7DE318 > v->path.contactTime || v->path.contactSpeed > speed) {
        v->path.contact = *contact;
        v->path.contactSpeed = speed;
        v->path.contactTime = dword_7DE318;
        v->unk948.x = velocity->x;
        v->unk948.y = velocity->y;
        v->unk948.z = velocity->z;
        if (speed < -4.0f) {
            if (v->crashed)
                v->crashed(v->prop, contact);
        } else if (speed < -0.5f) {
            if (v->bumped)
                v->bumped(v->prop, contact);
        }
    }
    if (contact->kind == 4) {
        for (i = 0; i < v->def->numWheels; i++) {
            if (((unsigned short)contact->flags & 0x800) && ((unsigned short)contact->flags & 0xFF) == i) {
                sub_175910(body, &v->wheel[i], contact, speed, velocity);
                return 1;
            }
        }
    }
    if (contact->kind == 1 || contact->normal.y <= 0.866f || matrix[5] <= 0.34f
        || v->state == 1 || v->state == 2 || v->state == 3 || v->state == 4)
        return 0;
    return 1;
}

#define DOT(a, b) (((a)[0] * (b)[0]) + ((a)[1] * (b)[1]) + ((a)[2] * (b)[2]))

/* hold a vehicle with the flag 0x20 to the ground: its two wheels with the greatest load, or its own upright position in the air */
void sub_174860(Prop *obj)
{
    Vehicle *v = (Vehicle *)obj->data;
    float best = -3.4028235e38f, second = -3.4028235e38f;
    int wheel[2];
    int i;

    wheel[0] = -1;
    wheel[1] = -1;
    if (v->state || v->gear == 2 || !(v->flags & 0x20) || v->speed < 1.0f)
        return;
    if (v->flags & 0x80000) {
        int body = obj->body;
        float *matrix = bodyGet(body)->unk000;
        float up;
        Vec3 axis;

        axis.x = 0.0f;
        axis.y = 1.0f;
        axis.z = 0.0f;
        up = SQ(DOT(matrix + 4, &axis.x));
        if (up > 0.0f) {
            Vec3 turn;
            up *= -850.0f;
            turn.x = matrix[0] * up;
            turn.y = matrix[1] * up;
            turn.z = matrix[2] * up;
            sub_16C6A0(body, &turn.x);
        }
        return;
    }
    for (i = 0; i < v->def->numWheels; i++) {
        if (v->wheel[i].place.z > best) {
            wheel[1] = wheel[0];
            second = best;
            wheel[0] = i;
            best = v->wheel[i].place.z;
        } else if (v->wheel[i].place.z > second) {
            wheel[1] = i;
            second = v->wheel[i].place.z;
        }
    }
    for (i = 0; i < 2; i++) {
        int body = obj->body;
        float *matrix = bodyGet(body)->unk000;
        VehicleWheel *w = &v->wheel[wheel[i]];
        float reach = clamp(v->speed, 1.0f, 30.0f) * 0.1f + 1.4f;
        Vec3 d, at, normal, push;

        d.x = 0.0f;
        d.y = 0.0f - w->radius;
        d.z = reach;
        matRotateVec(matrix, &d);
        if (sub_88C60(obj->roomNum, &w->pos, &d, 0, &at, &normal, 0, 0xFBBFFF78, 0, 0)
            && !(normal.y > 0.98f) && !(normal.y < 0.833f)) {
            float dist = SQ(w->pos.x - at.x) + SQ(w->pos.y - at.y) + SQ(w->pos.z - at.z);

            if (!(w->radius * w->radius > dist)) {
                float longest = HYPOTENUSE(w->radius, reach);
                float force, part, mass;

                if (dist > 0.00000011920929f)
                    dist = (float)sqrt(dist);
                force = clamp(((longest - w->radius) - (dist - w->radius)) / (longest - w->radius), 0.0f, 1.0f) * 55.0f;
                force = clamp((normal.y - 0.833f) * 6.8027205f, 0.0f, 1.0f) * force;
                part = mathSqrtApprox((MIN(v->speed, 30.0f) - 1.0f) * 0.034482758f);
                force *= clamp(part, 0.0f, 1.0f);
                mass = bodyMass(body);
                force *= mass;
                push.x = force * matrix[4];
                push.y = force * matrix[5];
                push.z = force * matrix[6];
                sub_16C710(body, &w->pos, &push);
            }
        }
    }
}

/* steer in the air */
static void sub_172DB0(Prop *obj, VehicleInput *input)
{
    int body = obj->body;
    float size = sqrtGuess(bodyMass(body));
    Vec3 turn;

    turn.x = 0.0f;
    turn.y = 0.0f;
    turn.z = 0.0f;
    if (absf(input->steer) > 0.00000011920929f) {
        float force = (input->steer * size * -30.0f);
        turn.x = force * 0.0f;
        turn.y = force;
        turn.z = force * 0.0f;
    }
    if (absf(input->drive) > 0.00000011920929f) {
        float *matrix = bodyGet(body)->unk000;
        float force = (input->drive * size) * 50.0f;
        turn.x += matrix[0] * force;
        turn.y += matrix[1] * force;
        turn.z += matrix[2] * force;
    }
    sub_16C6A0(body, &turn.x);
}

static __inline void brakeSet(Vehicle *v, float brake)
{
    float *to = &v->brake;
    *to = brake;
    if (v->braking)
        v->braking(v->prop, 0);
}

/* drive a vehicle with steered wheels */
static void sub_172EE0(Prop *obj, VehicleInput *input)
{
    Vehicle *v = (Vehicle *)obj->data;
    int i;

    if (input->forwards > 0.01f || input->backwards > 0.01f) {
        switch (v->gear) {
        case 2:
            if (input->backwards > 0.01f) {
                sub_167880(v->body);
                if (v->reversing)
                    v->reversing(v->prop, &input->backwards);
                v->throttle = v->def->ratio[MAX(v->unk5C, 1) - 1] * v->def->power * input->backwards;
            }
            if (input->forwards > 0.01f) {
                brakeSet(v, v->def->brake * input->forwards);
            }
            break;
        case 1:
            if (input->forwards > 0.01f) {
                sub_167880(v->body);
                if (v->driving)
                    v->driving(v->prop, &input->forwards);
                v->throttle = v->def->ratio[MAX(v->unk5C, 1) - 1] * v->def->power * input->forwards;
            }
            if (input->backwards > 0.01f) {
                brakeSet(v, v->def->brake * input->backwards);
            }
            break;
        }
    }
    {
        float slower = v->speed / v->def->maxSpeed;
        slower = MIN(slower, 0.4f);
        v->steer = ((1.0f - slower) * (0.0f - input->steer) - v->steer) * dword_4E794C * 0.07f + v->steer;
    }
    for (i = 0; i < v->def->numWheels; i++) {
        VehicleWheel *w = &v->wheel[i];
        if (w->flags & 2)
            w->angle = v->def->maxAngle * v->steer;
        if (w->flags & 1)
            w->drive = v->throttle;
    }
}

/* drive a vehicle with tracks: a player says in which direction, seen from the camera */
static void sub_1730E0(Prop *obj, VehicleInput *input)
{
    unsigned int *handle = &input->driver;
    Prop *driver = resolve(handle);
    Vehicle *v = (Vehicle *)obj->data;
    float *stick = &input->steer;
    float amount[2], value[2], most;
    int i;

    if (!driver)
        return;
    if (driver->player) {
        Player *player = driver->player;
        float *matrix = bodyGet(obj->body)->unk000;
        float turned[16];
        Vec3 way, look;
        float angle, len, turn;
        int left, right;

        way.x = matrix[8];
        way.z = matrix[10];
        if (player->view) {
            player->view->unkFDC = player->unk104;
            look.x = player->view->unk334.x;
            look.y = player->view->unk334.y;
            look.z = player->view->unk334.z;
        } else {
            look.x = player->unk0C0;
            look.y = player->unk0C4;
            look.z = player->unk0C8;
        }
        look.y = 0.0f;
        len = look.z * look.z + look.x * look.x;
        if (len > 0.0000001f) {
            float scale = divSqrt(1.0f, len);
            look.x = scale * look.x;
            look.y = scale * look.y;
            look.z = scale * look.z;
        }
        len = way.z * way.z + way.x * way.x;
        if (len > 0.0000001f) {
            float scale = divSqrt(1.0f, len);
            way.x = scale * way.x;
            way.z = scale * way.z;
        }
        angle = (float)atan2(-stick[0], stick[1]);
        angle -= (float)floor((angle - -3.1415927f) * 0.15915494f) * 6.2831855f;
        sub_153440(turned, angle);
        matRotateVec(turned, &look);
        angle = look.z * way.z + look.x * way.x;
        angle = clamp(angle, -1.0f, 1.0f);
        angle = wrapPi((float)acos(angle) * signOf(matrix[2] * look.z + look.x * matrix[0]));
        turn = absf(angle);
        if (angle < 0.0f) {
            left = 1;
            right = 3;
        } else {
            right = 1;
            left = 3;
        }
        len = clamp(HYPOTENUSE(stick[0], stick[1]), 0.0f, 1.0f);
        if (turn < 0.12f) {
            stick[left] = len;
            stick[right] = len;
        } else if (turn < 0.6f) {
            stick[left] = len;
            stick[right] = 0.0f;
        } else {
            stick[left] = len * 0.707f;
            stick[right] = len * -0.707f;
        }
    }
    value[0] = stick[1];
    value[1] = stick[3];
    amount[0] = absf(value[0]);
    amount[1] = absf(value[1]);
    v->throttle = 0.0f;
    for (i = 0; i < v->def->numWheels; i++) {
        VehicleWheel *w = &v->wheel[i];
        int side = w->place.x > 0.0f ? 0 : 1;

        if (amount[side] > 0.001f)
            w->drive = v->def->ratio[MAX(v->unk5C, 1) - 1] * value[side] * v->def->power;
        else if (amount[1 - side] > 0.001f)
            w->brake = MAX(w->brake, v->def->brake * 2.0f);
        v->throttle = MAX(v->throttle, absf(w->drive));
    }
    if (amount[0] > 0.001f || amount[1] > 0.001f) {
        sub_167880(v->body);
        most = MAX(amount[0], amount[1]);
        if (v->driving)
            v->driving(v->prop, &most);
    }
}

/* aim and fire the gun of a seat */
static void sub_17A440(Seat *seat, Prop *obj, VehicleInput *input)
{
    Vehicle *v = (Vehicle *)obj->data;
    Unit *gun;
    TypeDef *def;
    Prop *rider;
    float dt, zoom;
    int i;

    if (seat->gun < 0 || seat->gun >= v->numGuns)
        return;
    gun = v->gun[seat->gun].target;
    def = getTypeDef(gun->type);
    if (def->unk0C != 0.0f && gun->unk194 != def->unk0C && gun->state == 8) {
        for (i = 0; i < v->numGuns; i++) {
            Unit *other = v->gun[i].target;
            def = getTypeDef(other->type);
            if (def->unk0C != 0.0f && other->unk194 != def->unk0C && other->state == 8)
                other->state = 13;
        }
        return;
    }
    if (gun->state == 13 || gun->state == 14) {
        gun->unk1C = 0.0f;
        gun->unk24 = 0.0f;
        return;
    }
    rider = objFromId(&input->driver);
    dt = 1.0f / dword_4E8CEC;
    dt *= dword_4E794C;
    zoom = dword_7B0CC0->unk384 / viewGetFov(dword_7B0CC0);
    gun->prop->flags018 |= 2;
    if (seat->kind == 0) {
        if (rider->player && rider->player->view) {
        if (v->flags & 1) {
            PlayerView *view = rider->player->view;
            Vec3 way, d, at, from;
            Vec3 ray;
            float pitch, yaw;
            Prop *prop;

            way.x = view->unk334.x * 100.0f;
            way.y = view->unk334.y * 100.0f;
            way.z = view->unk334.z * 100.0f;
            d.x = way.x;
            d.y = way.y;
            d.z = way.z;
            at.x = view->unk27C.x + way.x;
            at.y = view->unk27C.y + way.y;
            at.z = view->unk27C.z + way.z;
            sub_17A2E0(obj, 0);
            sub_88C60(view->room, &view->unk27C, &d, 0, &at, 0, 0, 0x2110070, 1, 0);
            sub_17A2E0(obj, 1);
            sub_2446F0(gun->prop, &from);
            ray.x = at.x - from.x;
            ray.y = at.y - from.y;
            ray.z = at.z - from.z;
            if (view->unk334.z * ray.z + view->unk334.y * ray.y + view->unk334.x * ray.x <= 0.0f) {
                d.x = way.x;
                d.y = way.y;
                d.z = way.z;
            } else {
                float dist;
                d.x = at.x - view->unk27C.x;
                d.y = at.y - view->unk27C.y;
                d.z = at.z - view->unk27C.z;
                dist = d.z * d.z + d.y * d.y + d.x * d.x;
                if (dist < 225.0f) {
                    float scale = divSqrt(15.0f, dist);
                    d.x = scale * d.x;
                    d.y = scale * d.y;
                    d.z = scale * d.z;
                }
            }
            d.x = view->unk27C.x + d.x;
            d.y = view->unk27C.y + d.y;
            d.z = view->unk27C.z + d.z;
            d.x -= from.x;
            d.y -= from.y;
            d.z -= from.z;
            sub_153CD0(&d, &pitch, &yaw);
            prop = gun->prop;
            gun->unk1CC = mathAngleDiffDeg(prop->unk0C0, 0.0f - pitch);
            yaw = mathAngleDiffDeg(prop->heading, yaw);
            if (!(absf(gun->unk40 - gun->unk3C) < 0.001f))
                yaw = mathClamp(yaw, gun->unk3C, gun->unk40);
            gun->unk24 = mathWrapLerp(gun->unk24, yaw, gun->unk5C * dt, -180.0f, 180.0f);
            gun->unk1C = 0.0f;
        } else {
            gun->unk1C = 0.0f;
            gun->unk24 = 0.0f;
        }
        } else {
            gun->unk24 -= gun->unk5C * input->unk08 * zoom * dt * 10.0f;
            gun->unk1C = 0.0f;
        }
    } else {
        gun->unk24 -= gun->unk5C * input->steer * zoom * dt * 10.0f;
        gun->unk1C += gun->unk58 * input->drive * zoom * dt * 10.0f;
    }
    if (gun->unk34 != gun->unk38)
        gun->unk1C = mathClamp(gun->unk1C, gun->unk34, gun->unk38);
    if (gun->unk3C != gun->unk40)
        gun->unk24 = mathClamp(gun->unk24, gun->unk3C, gun->unk40);
    if (input->flags & 0x80)
        sub_244F30(gun->prop, gun->gun, 0, 0, (rider->player != 0) + 3, rider->chr);
}

/* the seat of somebody */
static __inline Seat *seatFind(Vehicle *v, unsigned int rider)
{
    int i;

    for (i = 0; i < v->numSeats; i++)
        if (v->seat[i].rider == rider)
            return &v->seat[i];
    return 0;
}


/* what somebody in a vehicle wants to do */
void sub_17DA00(Prop *obj, VehicleInput *input)
{
    int leave = 0;
    unsigned int id;
    Prop *rider;
    Vehicle *v;
    Chr *chr;
    Seat *seat;
    int entering, leaving, i;

    if (!dword_4E7944)
        return;
    id = input->driver;
    if (!id)
        return;
    rider = &g_props[id >> 22];
    if (rider->id != id) {
        input->driver = 0;
        return;
    }
    obj->flags018 |= 0x40;
    bodyGet(obj->body);
    v = (Vehicle *)obj->data;
    chr = rider->chr;
    if (chr->flags24 & 8)
        return;
    seat = seatFind(v, input->driver);
    if (!seat) {
        if (netIsActive())
            sub_176960(rider);
        else
            sub_17C740(obj, rider, 0, 0);
        return;
    }
    if ((input->flags & 0x40) && !(v->flags & 0x10))
        leave = 1;
    entering = seat->anim[0] && modelIsPlaying(rider, seat->anim[0]);
    leaving = seat->anim[1] && modelIsPlaying(rider, seat->anim[1]);
    if (!entering && !leaving) {
        switch (seat->kind) {
        case 0:
            if (leave)
                break;
            if (seat->unk14 && modelIsPlaying(rider, seat->unk14))
                return;
            sub_17A440(seat, obj, input);
            if (input->flags & 1)
                input->forwards = 1.0f;
            if (input->flags & 2)
                input->backwards = 1.0f;
            if (input->flags & 0x100)
                sub_217B0(v->def->sounds[2], &obj->pos);
            if (v->steering)
                v->steering(obj, input);
            if (v->flags & 1)
                sub_1730E0(obj, input);
            else
                sub_172EE0(obj, input);
            if (!sub_1679A0(obj->body) && (v->flags & 0x80000))
                sub_172DB0(obj, input);
            return;
        case 1:
        case 2:
            if (leave)
                break;
            sub_17A440(seat, obj, input);
            if (!rider->player && !(input->flags & 0x200))
                return;
            for (i = 0; i < v->numSeats; i++) {
                if (!v->seat[i].kind) {
                    Seat *other = &v->seat[i];
                    if (other && other->unk14 && !modelIsPlaying(rider, other->unk14)) {
                        Prop *driver = objFromId(&other->rider);
                        if (driver) {
                            if (rider->player && !driver->player && !modelIsPlaying(driver, other->anim[1]))
                                sub_17C740(obj, driver, other->anim[1], 1);
                        } else {
                            if (rider->player) {
                                if (v->flags & 1)
                                    sub_14EB20(rider->player->controller, v->def->unk00);
                                else
                                    sub_14E770(rider->player->controller, v->def->unk00);
                            }
                            other->rider = seat->rider;
                            seat->rider = 0;
                            chr->unkC0C = i;
                            sub_5F460(rider, other->unk14, 0.0f, 1.0f);
                            sub_5FEC0(rider, 0);
                            sub_17AEE0(obj, other);
                        }
                    }
                    return;
                }
            }
            return;
        case 3:
        case 4:
            if (leave)
                break;
            sub_17A440(seat, obj, input);
            return;
        }
    } else if (seat->gun >= 0) {
        Unit **target = &v->gun[seat->gun].target;
        if (!leave && *target) {
            Unit *gun = *target;
            float step;

            step = (1.0f / dword_4E8CEC) * gun->unk5C * dword_4E794C * signOf(mathWrapDiff(gun->unk24, 0.0f, -180.0f, 180.0f));
            if (absf(gun->unk24) <= absf(step * 2.0f))
                gun->unk24 = 0.0f;
            else
                gun->unk24 += step;
            step = (1.0f / dword_4E8CEC) * gun->unk58 * signOf(mathWrapDiff(gun->unk1C, 0.0f, -180.0f, 180.0f)) * dword_4E794C;
            if (absf(gun->unk1C) <= absf(step * 2.0f))
                gun->unk1C = 0.0f;
            else
                gun->unk1C += step;
        }
    }
    if (leave || leaving)
        sub_17C740(obj, rider, seat->anim[1], 1);
}

#define DEGREES 57.295776f
#define RADIANS 0.017453292f

static __forceinline float lenSq3(float x, float y, float z)
{
    return x * x + y * y + z * z;
}

/* the camera of a rider looks along the player's direction, upright as the vehicle is */
static __forceinline void viewTurn(Player *player, Vehicle *v)
{
    float len;

    player->view->unk334.x = player->unk0C0;
    player->view->unk334.y = player->unk0C4;
    player->view->unk334.z = player->unk0C8;
    player->view->unk364.x = v->matrix[4];
    player->view->unk364.y = v->matrix[5];
    player->view->unk364.z = v->matrix[6];
    player->view->unk370.x = (player->view->unk364.y * player->view->unk334.z) - (player->view->unk364.z * player->view->unk334.y);
    player->view->unk370.y = player->view->unk364.z * player->view->unk334.x - player->view->unk364.x * player->view->unk334.z;
    player->view->unk370.z = player->view->unk364.x * player->view->unk334.y - player->view->unk364.y * player->view->unk334.x;
    len = lenSq3(player->view->unk370.x, player->view->unk370.y, player->view->unk370.z);
    if (len > 0.0000001f) {
        float scale = divSqrt(1.0f, len);
        player->view->unk370.x *= scale;
        player->view->unk370.y *= scale;
        player->view->unk370.z *= scale;
    }
    player->view->unk364.x = player->view->unk370.z * player->view->unk334.y - player->view->unk370.y * player->view->unk334.z;
    player->view->unk364.y = player->view->unk370.x * player->view->unk334.z - player->view->unk370.z * player->view->unk334.x;
    player->view->unk364.z = player->view->unk370.y * player->view->unk334.x - player->view->unk370.x * player->view->unk334.y;
    len = player->view->unk364.x * player->view->unk364.x + (player->view->unk364.y * player->view->unk364.y) + (player->view->unk364.z * player->view->unk364.z);
    if (len > 0.0000001f) {
        float scale = divSqrt(1.0f, len);
        player->view->unk364.x *= scale;
        player->view->unk364.y *= scale;
        player->view->unk364.z *= scale;
    }
}

static __forceinline void viewTurnB(Player *player, Vehicle *v)
{
    float len;

    player->view->unk334.x = player->unk0C0;
    player->view->unk334.y = player->unk0C4;
    player->view->unk334.z = player->unk0C8;
    player->view->unk364.x = v->matrix[4];
    player->view->unk364.y = v->matrix[5];
    player->view->unk364.z = v->matrix[6];
    player->view->unk370.x = player->view->unk364.y * player->view->unk334.z - player->view->unk364.z * player->view->unk334.y;
    player->view->unk370.y = player->view->unk364.z * player->view->unk334.x - player->view->unk364.x * player->view->unk334.z;
    player->view->unk370.z = player->view->unk364.x * player->view->unk334.y - player->view->unk364.y * player->view->unk334.x;
    len = lenSq3(player->view->unk370.x, player->view->unk370.y, player->view->unk370.z);
    if (len > 0.0000001f) {
        float scale = divSqrt(1.0f, len);
        player->view->unk370.x *= scale;
        player->view->unk370.y *= scale;
        player->view->unk370.z *= scale;
    }
    player->view->unk364.x = player->view->unk370.z * player->view->unk334.y - player->view->unk370.y * player->view->unk334.z;
    player->view->unk364.y = player->view->unk370.x * player->view->unk334.z - player->view->unk370.z * player->view->unk334.x;
    player->view->unk364.z = player->view->unk370.y * player->view->unk334.x - player->view->unk370.x * player->view->unk334.y;
    len = lenSq3(player->view->unk364.x, player->view->unk364.y, player->view->unk364.z);
    if (len > 0.0000001f) {
        float scale = divSqrt(1.0f, len);
        player->view->unk364.x *= scale;
        player->view->unk364.y *= scale;
        player->view->unk364.z *= scale;
    }
}

/* the eyes of a player at a gun of a vehicle, and the direction */
void sub_17AA20(Prop *obj, Prop *rider)
{
    Player *player = rider->player;
    Chr *chr = rider->chr;
    Unit **gun = sub_17A190(chr);
    Seat *seat = sub_17A120(chr);
    Unit *unit = *gun;
    Vehicle *v = (Vehicle *)obj->data;
    TypeDef *def = getTypeDef(unit->type);

    if (seat->kind == 4) {
        sub_244440((*gun)->prop, &FIELD(Vec3, def, 0x40), &player->unk0B4);
        sub_B6140((*gun)->prop, 0, 0, 0, (Vec3 *)&player->unk0C0);
    } else {
        float matrix[16];
        Vec3 at, dir, base;

        at.x = FIELD(Vec3, def, 0x40).x;
        at.y = FIELD(Vec3, def, 0x40).y;
        at.z = FIELD(Vec3, def, 0x40).z;
        matFromEuler(matrix, unit->unk1C * RADIANS, unit->unk24 * RADIANS, unit->unk2C * RADIANS);
        matRotateVec(matrix, &at);
        dir.x = matrix[8];
        dir.y = matrix[9];
        dir.z = matrix[10];
        sub_A14B0((Mtx *)matrix, unit->prop, 0, 0);
        matRotateVec(matrix, &at);
        matRotateVec(matrix, &dir);
        sub_242E60(unit->prop, &base);
        player->unk0B4.x = base.x + at.x;
        player->unk0B4.y = base.y + at.y;
        player->unk0B4.z = base.z + at.z;
        player->unk0C0 = dir.x;
        player->unk0C4 = dir.y;
        player->unk0C8 = dir.z;
    }
    if (player->view && player->view->unk26C && !*player->view->unk26C)
        viewTurn(player, v);
}

#define BONE(prop, bone) (&((Mtx *)(prop)->obj->mtx)[(prop)->obj->bones->bone])

/* put a rider where its seat is, with its animation, and the eyes of its player
   NONMATCHING: the order of the factors in three products of viewTurnB; constants and calls compared.
   Differential test: INCOMPLETE with 3 seeds, no difference */
void sub_17AEE0(Prop *obj, Seat *seat)
{
    Vehicle *v = (Vehicle *)obj->data;
    Chr *chr = 0;
    float size = 1.0f;
    Prop *rider = findRider(&seat->rider);
    Player *player;
    Vec3 *point;
    Vec3 at, place, d;
    AnimFrame frame;
    float matrix[16], turn[16];

    if (!rider)
        return;
    player = rider->player;
    if (rider->kind == 8) {
        chr = rider->chr;
        size = chr->size;
    }
    point = partPoint(obj->obj->model, seat->point);
    sub_173630(seat->point, &place, obj);
    if ((seat->anim[0] && modelIsPlaying(rider, seat->anim[0])) || (seat->anim[1] && modelIsPlaying(rider, seat->anim[1]))) {
        if (modelIsPlaying(rider, seat->anim[0])) {
            AnimHeader *header = g_animHeaders[g_animIndex[seat->anim[0]]];
            sub_59320(header, 0, header->numKeys - 1, &frame, size);
            sub_153440(turn, point->x > 0.0f ? -1.5707964f : 1.5707964f);
        } else {
            sub_59320(g_animHeaders[g_animIndex[seat->anim[1]]], 0, 0, &frame, size);
            sub_153440(turn, point->x < 0.0f ? -1.5707964f : 1.5707964f);
        }
        at.x = 0.0f - frame.pos.x;
        at.y = 0.0f - frame.pos.y;
        at.z = 0.0f - frame.pos.z;
        matMul(matrix, turn, v->matrix);
        matRotateVec(matrix, &at);
        sub_1528A0(matrix, &rider->unk0C0, &rider->heading, &rider->unk0C8);
        at.x = place.x + at.x;
        at.y = place.y + at.y;
        at.z = place.z + at.z;
        rider->pos.x = obj->pos.x + at.x;
        rider->pos.y = obj->pos.y + at.y;
        rider->pos.z = obj->pos.z + at.z;
    } else if (seat->kind == 4 && modelIsPlaying(rider, seat->idle)) {
        Unit *unit = v->gun[seat->gun].target;
        TypeDef *def = getTypeDef(unit->type);

        sub_153440(turn, unit->unk24 * RADIANS);
        matMul(matrix, turn, v->matrix);
        sub_1528A0(matrix, &rider->unk0C0, &rider->heading, &rider->unk0C8);
        if (S32(def, 0x30) >= 0) {
            at.x = partPoint(unit->prop->obj->model, S32(def, 0x30))->x;
            at.y = partPoint(unit->prop->obj->model, S32(def, 0x30))->y;
            at.z = partPoint(unit->prop->obj->model, S32(def, 0x30))->z;
            matRotateVec(matrix, &at);
            rider->pos.x = unit->prop->pos.x + at.x;
            rider->pos.y = unit->prop->pos.y + at.y;
            rider->pos.z = unit->prop->pos.z + at.z;
        } else {
            rider->pos.x = obj->pos.x + place.x;
            rider->pos.y = obj->pos.y + place.y;
            rider->pos.z = obj->pos.z + place.z;
        }
    } else {
        if (seat->unk14 && modelIsPlaying(rider, seat->unk14)) {
            AnimHeader *header = g_animHeaders[g_animIndex[seat->unk14]];
            sub_59320(header, 0, header->numKeys - 1, &frame, size);
        } else {
            sub_59320(g_animHeaders[rider->obj->slot[0].index], 0, 0, &frame, size);
        }
        at.x = 0.0f - frame.pos.x;
        at.y = 0.0f - frame.pos.y;
        at.z = 0.0f - frame.pos.z;
        sub_1531D0(matrix, v->matrix);
        matRotateVec(v->matrix, &at);
        at.x = place.x + at.x;
        at.y = place.y + at.y;
        at.z = place.z + at.z;
        rider->pos.x = obj->pos.x + at.x;
        rider->pos.y = obj->pos.y + at.y;
        rider->pos.z = obj->pos.z + at.z;
        sub_1528A0(v->matrix, &rider->unk0C0, &rider->heading, &rider->unk0C8);
    }
    if (chr) {
        chr->unkC00 = obj->unk21C;
        chr->unkBFC = v->ground;
    }
    rider->unk0C0 *= DEGREES;
    rider->heading = rider->unk0C4 = rider->heading * DEGREES;
    rider->unk0C8 *= DEGREES;
    if (player) {
        int room;

        if (seat->kind == 3 || seat->kind == 4) {
            sub_17AA20(obj, rider);
        } else {
            at.x = BONE(rider, unk54)->m[3][0];
            at.y = BONE(rider, unk54)->m[3][1];
            at.z = BONE(rider, unk54)->m[3][2];
            matRotateVec(matrix, &at);
            player->unk0B4.x = rider->pos.x + at.x;
            player->unk0B4.y = rider->pos.y + at.y;
            player->unk0B4.z = rider->pos.z + at.z;
            if (player->view && player->view->unk26C && !*player->view->unk26C) {
                player->view->flags |= 0x10000;
                viewTurnB(player, v);
            }
        }
        at.x = BONE(rider, part[0])->m[3][0];
        at.y = BONE(rider, part[16])->m[3][1];
        at.z = BONE(rider, part[0])->m[3][2];
        matRotateVec(matrix, &at);
        player->unk0A8 = rider->pos.x + at.x;
        player->unk0AC = rider->pos.y + at.y;
        player->unk0B0 = rider->pos.z + at.z;
        d.x = player->unk0B4.x - player->unk158.x;
        d.y = player->unk0B4.y - player->unk158.y;
        d.z = player->unk0B4.z - player->unk158.z;
        room = sub_888A0(&player->unk158, player->unkF54, &d, 0);
        if (room)
            player->unkF54 = room;
    }
    if (chr) {
        at.x = BONE(rider, part[3])->m[3][0];
        at.y = BONE(rider, part[3])->m[3][1] - (player ? 0.2f : 0.15f);
        at.z = BONE(rider, part[3])->m[3][2];
        matRotateVec(matrix, &at);
        chr->unkBB4.x = rider->pos.x + at.x;
        chr->unkBB4.y = rider->pos.y + at.y;
        chr->unkBB4.z = rider->pos.z + at.z;
        chr->unkBC0 = chr->unkBB4.y;
    }
    if (obj->numRooms) {
        memcpy(rider->rooms, obj->rooms, obj->numRooms * 4);
        rider->numRooms = obj->numRooms;
    }
    if (player)
        rider->roomNum = player->unkF54;
    else
        rider->roomNum = obj->roomNum;
}

/* stuck? *event becomes 5 when it has hardly moved for some time; then 1 */
static int sub_177D60(Prop *obj, int *event)
{
    Vehicle *v = (Vehicle *)obj->data;
    float dt = 1.0f / dword_4E8CEC;

    dt *= dword_4E794C;
    if (*event == 5 || F32(v, 0x904) >= 1.0f) {
        F32(v, 0x904) = 0.0f;
        *event = 5;
        return 1;
    }
    if (*event == 2 || *event == 6 || *event == 3) {
        F32(v, 0x904) = 0.0f;
        return 0;
    }
    if (absf(v->speed) < 0.6f) {
        F32(v, 0x904) += dt * 0.85f;
        if (v->path.contactSpeed < -0.2f)
            F32(v, 0x904) += dt * 0.95f;
        if (F32(v, 0x904) >= 1.0f) {
            F32(v, 0x904) = 0.0f;
            *event = 5;
            return 1;
        }
    } else if (F32(v, 0x904) > 0.0f) {
        F32(v, 0x904) -= dt * 0.5f;
        if (F32(v, 0x904) < 0.0f)
            F32(v, 0x904) = 0.0f;
    }
    return 0;
}

/* has it reached the next node of its walk, or gone past it? */
static int sub_178100(Prop *obj, int *walk)
{
    float t = 0.0f;
    float *size;
    Vec3 *pos, *next;
    float dx, dz, reach;
    PathNode *node;

    if (walk[2] < 0)
        return 0;
    size = sub_167A70(obj->body);
    pos = (Vec3 *)sub_1679D0(obj->body);
    node = &g_pathNodes[walk[2]];
    dx = node->pos.x - pos->x;
    dz = node->pos.z - pos->z;
    next = &node->pos;
    dx = dz * dz + dx * dx;
    reach = size[0] + 1.0f;
    if (dx < reach * reach)
        return 1;
    if (walk[0] >= 0) {
        sub_49370(pos, &g_pathNodes[walk[0]].pos, next, 0, &t);
        if (t >= 1.0f)
            return 1;
    }
    return 0;
}

/* clear in front? the input that steers in a direction, for a vehicle with steered wheels */
static void sub_1781D0(Prop *obj, Vec3 *dir, float speed, VehicleInput *input)
{
    Vehicle *v = (Vehicle *)obj->data;
    Body *b = bodyGet(obj->body);
    float *matrix = b->unk000;
    float *size = sub_167A70(obj->body);
    float amount = MIN(1.0f, MAX(0.0f, absf(speed)));
    float hx = matrix[8], hz = matrix[10];
    float sign = signOf(speed);
    Vec3 side, way, at, end, normal;
    float x, z, len, turn, across;
    int flags, i;

    side.x = matrix[0];
    side.y = matrix[1];
    side.z = matrix[2];
    if (U8(v, 0x8F8) & 1) {
        x = 0.0f - dir->x;
        z = 0.0f - dir->z;
    } else {
        x = dir->x;
        z = dir->z;
    }
    len = z * z + x * x;
    if (len > 0.0000001f) {
        float scale = divSqrt(1.0f, len);
        x = scale * x;
        z = scale * z;
    }
    len = hz * hz + hx * hx;
    if (len > 0.0000001f) {
        float scale = divSqrt(1.0f, len);
        hx = scale * hx;
        hz = scale * hz;
    }
    turn = z * hz + x * hx;
    turn = clamp(turn, -1.0f, 1.0f);
    across = matrix[0] * x + matrix[2] * z;
    turn = (float)acos(turn);
    turn = -turn * signOf(across);
    turn *= sign;
    if (v->def->maxAngle > absf(turn))
        input->steer = turn / v->def->maxAngle;
    else
        input->steer = signOf(turn);
    flags = obj->flags & 0x60;
    obj->flags &= ~flags;
    if (!((obj->id ^ dword_7DE318) & 7)) {
        float reach = MAX(absf(v->speed), 1.0f) * 3.0f;
        int room;

        at.x = ((size[2] - 0.5f) * sign) * matrix[8];
        at.y = ((size[2] - 0.5f) * sign) * matrix[9];
        at.z = ((size[2] - 0.5f) * sign) * matrix[10];
        at.x = obj->centre.x + at.x;
        at.y = obj->centre.y + at.y;
        at.z = obj->centre.z + at.z;
        at.x -= (size[1] * 0.25f) * matrix[4];
        at.y -= (size[1] * 0.25f) * matrix[5];
        at.z -= (size[1] * 0.25f) * matrix[6];
        room = sub_888A0(&obj->pos, obj->roomNum, &at, 0);
        if (room > 0 && room <= 200) {
            ContactQuery query;
            float near;

            at.x = obj->pos.x + at.x;
            at.y = obj->pos.y + at.y;
            at.z = obj->pos.z + at.z;
            vecTimes(&way, (Vec3 *)&matrix[8], reach * sign);
            query.first = 0;
            query.unk04 = 1;
            query.unk05 = 0;
            contactResetPool();
            end.x = at.x;
            end.y = at.y;
            end.z = at.z;
            normal.x = 0.0f;
            normal.y = 1.0f;
            normal.z = 0.0f;
            if (sub_88CA0(room, &at, &way, 0.2f, 0, &query, 0xFBBFFF78, 0) && query.first) {
                end.x = query.first->pos.x;
                end.y = query.first->pos.y;
                end.z = query.first->pos.z;
                normal.x = query.first->normal.x;
                normal.y = query.first->normal.y;
                normal.z = query.first->normal.z;
            }
            if (query.first) {
                way.x = end.x - at.x;
                way.y = end.y - at.y;
                way.z = end.z - at.z;
                near = clamp(sqrtGuess(way.z * way.z + way.y * way.y + way.x * way.x) / reach, 0.0f, 1.0f);
                F32(v, 0x954) = (1.0f - near) * (1.0f - normal.y);
            } else {
                float ahead;
                Vec3 there;

                F32(v, 0x954) = 0.0f;
                ahead = (MIN(sqrtOfAbs(v->speed), 1.0f) * 4.0f) * sign;
                vecTimes(&way, (Vec3 *)&matrix[8], ahead);
                there.x = way.x + at.x;
                there.y = way.y + at.y;
                there.z = way.z + at.z;
                if (sub_C3E60(&there, 15.0f, 0.1f, 0, 0, 0) == -3.4028235e38f) {
                    F32(v, 0x904) = 1.0f;
                    F32(v, 0x954) = 1.0f;
                }
            }
        }
    }
    amount -= F32(v, 0x954) * 1.3f;
    for (i = 0; i < v->def->numWheels; i++) {
        VehicleWheel *w = &v->wheel[i];

        if (signOf(w->place.z) != sign)
            continue;
        if (!((obj->id + i * 2 ^ dword_7DE318) & 7)) {
            int which = w->place.x < 0.0f ? 1 : 2;

            way.x = signOf(w->place.x) * side.x;
            way.y = signOf(w->place.x) * side.y;
            way.z = signOf(w->place.x) * side.z;
            if (sub_88C60(obj->roomNum, &w->pos, &way, 0, &end, &normal, 0, 0xFBBFFF78, 0, 0)) {
                float dist;

                way.x = end.x - w->pos.x;
                way.y = end.y - w->pos.y;
                way.z = end.z - w->pos.z;
                dist = sqrtGuess(way.z * way.z + way.y * way.y + way.x * way.x);
                (&F32(v, 0x954))[which] = (1.0f - clamp(dist, 0.0f, 1.0f)) * (1.0f - normal.y);
            } else {
                (&F32(v, 0x954))[which] = 0.0f;
            }
        }
        if (!((obj->id + i * 2 + 1 ^ dword_7DE318) & 7)) {
            int which = w->place.x < 0.0f ? 3 : 4;

            if (w->flags & 2) {
                way.x = dword_7A38A0[(int)(w->angle * 325.94931f + 0.5f) & 0x7FF];
                way.y = 0.0f;
                way.z = dword_7A38A0[((int)(w->angle * 325.94931f + 0.5f) + 512) & 0x7FF];
                matRotateVec(matrix, &way);
            } else {
                way.x = matrix[8];
                way.y = matrix[9];
                way.z = matrix[10];
            }
            way.x = (sign * 4.0f) * way.x;
            way.y = (sign * 4.0f) * way.y;
            way.z = (sign * 4.0f) * way.z;
            if (sub_88C60(obj->roomNum, &w->pos, &way, 0, &end, &normal, 0, 0xFBBFFF78, 0, 0)) {
                way.x = end.x - w->pos.x;
                way.y = end.y - w->pos.y;
                way.z = end.z - w->pos.z;
                (&F32(v, 0x954))[which] = (1.0f - clamp(sqrtGuess(way.z * way.z + way.y * way.y + way.x * way.x) * 0.25f, 0.0f, 1.0f)) * (1.0f - normal.y);
            } else {
                (&F32(v, 0x954))[which] = 0.0f;
            }
        }
    }
    input->steer += F32(v, 0x95C) * 0.65f;
    input->steer -= F32(v, 0x958) * 0.65f;
    if (F32(v, 0x964) > F32(v, 0x960))
        input->steer += F32(v, 0x964) * 1.55f;
    else
        input->steer -= F32(v, 0x960) * 1.55f;
    obj->flags |= flags;
    amount = clamp(amount, -1.0f, 1.0f);
    if (amount < 0.0f) {
        if (v->gear == 1)
            input->backwards -= amount;
        else if (v->gear == 2)
            input->forwards -= amount;
    } else if (speed > 0.0f) {
        input->forwards += amount;
    } else {
        input->backwards += amount;
    }
}

static __inline void addInput(float *value, float amount)
{
    *value += amount;
}

/* the same for a vehicle with tracks: 1 and 3 are the two sides
   NONMATCHING: 4 instructions, 2 besides registers: the original multiplies x by matrix[0] in the register of x, ours loads matrix[0] first.
   Constants and calls compared. Differential test: SAME with seeds 1, 77 and 5303 (98% executed) */
static void sub_178EB0(Prop *obj, VehicleInput *input, Vec3 *dir, float speed)
{
    Vehicle *v = (Vehicle *)obj->data;
    float *matrix = bodyGet(obj->body)->unk000;
    float hx = matrix[8], hz = matrix[10];
    float x, z, len, turn, across, amount, add;
    int side, other;
    float *wheels = (float *)input;

    if (U8(v, 0x8F8) & 1) {
        x = 0.0f - dir->x;
        z = 0.0f - dir->z;
    } else {
        x = dir->x;
        z = dir->z;
    }
    len = z * z + x * x;
    if (len > 0.0000001f) {
        float scale = divSqrt(1.0f, len);
        x = scale * x;
        z = scale * z;
    }
    len = hz * hz + hx * hx;
    if (len > 0.0000001f) {
        float scale = divSqrt(1.0f, len);
        hx = scale * hx;
        hz = scale * hz;
    }
    turn = z * hz + x * hx;
    turn = clamp(turn, -1.0f, 1.0f);
    across = matrix[0] * x + matrix[2] * z;
    turn = (float)acos(turn);
    turn = -turn * signOf(across);
    if (signOf(turn) > 0.0f) {
        side = 1;
        other = 3;
    } else {
        other = 1;
        side = 3;
    }
    amount = clamp(speed, -1.0f, 1.0f);
    addInput(&wheels[side], amount);
    if (absf(turn) < 0.34906587f)
        add = amount;
    else if (absf(turn) < 1.0471976f) {
        float part = (absf(turn) - 0.34906587f) * 1.4323945f;
        add = part * amount;
    } else
        add = 0.0f - amount;
    addInput(&wheels[other], add);
}

/* drive towards a place */
static void sub_17C0F0(VehicleInput *input, Vec3 *to, Prop *obj, float speed)
{
    Vehicle *v = (Vehicle *)obj->data;
    Vec3 *pos = (Vec3 *)sub_1679D0(obj->body);
    Vec3 dir;
    float len;

    dir.x = to->x - pos->x;
    dir.y = to->y - pos->y;
    dir.z = to->z - pos->z;
    len = dir.z * dir.z + dir.y * dir.y + dir.x * dir.x;
    if (len > 0.0000001f) {
        float scale = divSqrt(1.0f, len);
        dir.x = scale * dir.x;
        dir.y = scale * dir.y;
        dir.z = scale * dir.z;
    }
    if (v->flags & 1)
        sub_178EB0(obj, input, &dir, speed);
    else
        sub_1781D0(obj, &dir, speed, input);
}

/* drive on in the direction it has */
static void sub_17C1F0(VehicleInput *input, Prop *obj, float speed)
{
    Vehicle *v = (Vehicle *)obj->data;
    float *matrix = bodyGet(obj->body)->unk000;
    float x = matrix[8], z = matrix[10];
    float scale = divSqrt(signOf(speed), z * z + x * x);
    Vec3 dir;

    dir.x = scale * x;
    dir.y = scale * 0.0f;
    dir.z = scale * z;
    if (v->flags & 1)
        sub_178EB0(obj, input, &dir, speed);
    else
        sub_1781D0(obj, &dir, speed, input);
}

/* the gun of the seat, if it has one: 10 when it is done, but what has happened to the vehicle goes first */
static __forceinline int gunEvent(Prop *obj, Prop *rider, Vehicle *v, Seat *seat, VehicleInput *input, int *event)
{
    if (seat->gun >= 0 && seat->gun < v->numGuns && sub_179130(obj, rider, input) == 10) {
        if (*event)
            return *event;
        return 10;
    }
    return *event;
}

/* a character that drives a vehicle or uses its gun, by the state of its script: what happens next, 0 nothing
   NONMATCHING: 34 instructions, 24 besides registers: the gear is compared in memory twice in state 5, and the endings with 2 and with the event stand elsewhere; constants and calls compared.
   Differential test: INCOMPLETE with seeds 1, 77 and 5303 (46 to 53% of the code run); on 1,000 made-up valid records the same, all of the code run */
int sub_17E010(Prop *obj, Prop *rider, int state, float speed)
{
    Vehicle *v = (Vehicle *)obj->data;
    Chr *chr = rider->chr;
    PathState *path = &v->path;
    NodeWalk *walk = &path->walk;
    int *way;
    float dt;
    VehicleInput input;
    int result, event;
    Seat *seat;

    if (path->flags & 2)
        way = (int *)((char *)path + 0x24);
    else
        way = (int *)path;
    dt = 1.0f / dword_4E8CEC;
    dt *= dword_4E794C;
    seat = &v->seat[chr->unkC0C];
    result = 0;
    event = 0;
    memset(&input, 0, sizeof(input));
    switch (state) {
    case 1:
    case 3:
        if (sub_177E90(obj)) {
            walk->node = sub_9BCF0(&obj->pos, 0.0f);
            path->lastStep = path->step;
            path->step = -1;
            walk->target = sub_9CC40(way[1]);
            walk->unk334 = 0;
            walk->unk330 = 0;
            result = 2;
        }
        break;
    case 2:
        if (sub_177E90(obj)) {
            walk->node = sub_9BCF0(&obj->pos, 0.0f);
            path->step = MAX(path->lastStep, 0);
            walk->target = sub_9CC40(way[path->step * 3 + 2]);
            walk->unk334 = 0;
            walk->unk330 = 0;
            result = 2;
        }
        break;
    case 4:
        {
            int next = sub_1596F0(rider, (int *)walk, 0);
            if (next == -2) {
                result = 3;
                break;
            }
            if (next == -1) {
                if (path->step > 0) {
                    result = 2;
                    break;
                }
                path->step++;
                walk->target = sub_9CC40(way[path->step * 3 + 2]);
                walk->unk334 = 0;
                walk->unk330 = 0;
                sub_1596F0(rider, (int *)walk, 0);
                result = 1;
                break;
            }
            walk->next = next;
            sub_17C0F0(&input, &g_pathNodes[next].pos, obj, speed);
            if (sub_178100(obj, (int *)walk)) {
                walk->node = next;
                walk->unk330--;
                event = 1;
                path->unk398 = 5.0f;
            } else if (path->contactTime == dword_7DE318 - 1) {
                if (path->contactSpeed < -4.0f)
                    event = 7;
                else if (path->contactSpeed < -0.5f)
                    event = 9;
            }
            if (path->unk398 > 0.0f) {
                path->unk398 -= dt;
                if (path->unk398 <= 0.0f)
                    event = 6;
            }
            sub_177D60(obj, &event);
            result = gunEvent(obj, rider, v, seat, &input, &event);
        }
        break;
    case 5:
        if (walk->next >= 0)
            sub_17C0F0(&input, &g_pathNodes[walk->next].pos, obj, speed);
        else
            sub_17C1F0(&input, obj, speed);
        if (chr->unk9E0 > 0.0f) {
            int back = path->flags & 1;
            if ((back && v->gear == 1) || (!back && v->gear == 2) || (v->flags & 1))
                chr->unk9E0 -= dt;
            if (chr->unk9E0 <= 0.0f)
                event = 2;
        } else if (path->contactTime == dword_7DE318 - 1) {
            if (path->contactSpeed < -4.0f)
                event = 7;
            else if (path->contactSpeed < -0.5f)
                event = 9;
        }
        sub_177D60(obj, &event);
        result = gunEvent(obj, rider, v, seat, &input, &event);
        break;
    case 6:
        if (!v->gear || v->gear == 2 || (v->flags & 0x10000))
            result = 2;
        else
            input.flags |= 2;
        break;
    case 7:
    case 9:
    case 10:
        if (seat->gun >= 0 && seat->gun < v->numGuns)
            result = sub_179130(obj, rider, &input);
        break;
    case 11:
        if (!sub_177E90(obj) || (walk->node > 0 && walk->node == walk->target))
            result = 2;
        else if (!sub_179F70(obj, 0))
            result = 4;
        break;
    case 0:
        if (!seat->anim[0] || !modelIsPlaying(rider, seat->anim[0]) || sub_59DD0(rider->obj))
            result = 2;
        break;
    case 13:
        if (seat->anim[1] && modelIsPlaying(rider, seat->anim[1])) {
            if (sub_59DD0(rider->obj))
                result = 2;
        } else {
            input.flags |= 0x40;
            if (!seat->anim[1])
                result = 2;
        }
        break;
    }
    input.driver = rider->id;
    sub_17DA00(obj, &input);
    return result;
}
