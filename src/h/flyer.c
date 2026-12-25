/* 0x3795D0-0x37B71F: characters that fly along a path of a level and that a player can take over through a camera screen
   (sub_37A730). All names are guesses */
#include <string.h>
#include <math.h>
#include "types.h"
#include "actors.h"
#include "effects.h"
#include "level.h"
#include "rooms.h"
#include "maths.h"
#include "random.h"
#include "randomSigned.h"
#include "sound.h"
#include "system.h"
#include "weapons.h"
#include "game.h"
#include "pool.h"
#include "widget.h"
#include "cpu.h"
#include "model.h"
#include "hits.h"
#include "curves.h"
#include "chrcalls.h"
#include "paths.h"
#include "worldcalls.h"

typedef struct FlyerMark {          /* 12 bytes */
    float amount;                   /* 0x00 0 to 1.5 */
    float rate;
    Prop *prop;                     /* 0x08 */
} FlyerMark;

/* Chr.flyer, 160 bytes */
typedef struct Flyer {
    int   flags;                    /* 0x00 1: it turned round because another one was near, 2: the sound of its turn was played */
    int   point;                    /* 0x04 of its path */
    float t;                        /* 0x08 0 to 1 on the way to the next point */
    float speed;                    /* 0x0C */
    float moved;                    /* 0x10 by the last tick */
    Vec3  pos;                      /* 0x14 of its eye(?) */
    union {                         /* 0x20 of the head, yaw beside the heading */
        struct { float pitch, yaw, unk28; };
        float head[3];
    };
    union {                         /* 0x2C where it turns to */
        struct { float wantedPitch, wantedYaw, unk34; };
        float wanted[3];
    };
    Vec3  dir;                      /* 0x38 */
    Vec3  rot;                      /* 0x44 from the path */
    int   steered;                  /* 0x50 by a player */
    int   unk54;
    float shotTime;                 /* 0x58 since its last shot */
    float soundDelay;               /* 0x5C */
    int   hurt;                     /* 0x60 less than half of the health is left */
    float steerSpeed;               /* 0x64 */
    float turnDelay;                /* 0x68 until it flies the other way */
    float way;                      /* 0x6C 1 or -1 */
    int   mark;                     /* 0x70 the one in use */
    FlyerMark marks[3];             /* 0x74 */
    float volume;                   /* 0x98 of the sound of its steps(?) */
    char  controller;               /* 0x9C of the player */
} Flyer;
ASSERT_SIZE(Flyer, 160);
ASSERT_OFFSET(Flyer, steerSpeed, 0x64);
ASSERT_OFFSET(Flyer, controller, 0x9C);

typedef struct FlyPath { unsigned short count, closed; FlyPoint *points; } FlyPath;

static Pool dword_772B50;           /* 15 of them */

void  emitterHandleMove(Emitter **dst, Emitter **src);
Prop *sub_163A80(Prop *prop);
int   sub_371700(void);
int   sub_3717E0(ScreenState *screen, int unit);
ScreenState *sub_36CCD0(int (*test)(ScreenState *, int), int value);
void  sub_20D3B0(void);

#define RAD(x) ((x) * 0.017453292f)
#define TICK ((1.0f / dword_4E8CEC) * dword_4E7944)

static __forceinline float tableSin(float x)
{
    return dword_7A38A0[(int)(x * 325.94931f + 0.5f) & 0x7FF];
}

static __forceinline float tableCos(float x)
{
    return dword_7A38A0[((int)(x * 325.94931f + 0.5f) + 512) & 0x7FF];
}

static __forceinline void chrSetState(Chr *chr, int state)
{
    if (chr->state != state)
        chr->nextState = state;
}

static __forceinline RoomMesh *modelGetPart(ObjModel *model, int i)
{
    return (RoomMesh *)model + (i - model->numParts);
}

/* where a flyer looks from; nothing for others */
static __forceinline void flyerGetPos(Prop *prop, Vec3 *pos)
{
    if (prop->kind == 8 && prop->chr && prop->chr->flyer) {
        Flyer *f = prop->chr->flyer;

        pos->x = f->pos.x;
        pos->y = f->pos.y;
        pos->z = f->pos.z;
    }
}

/* the body of a character takes over its emitters */
void sub_3795D0(Prop *prop, Prop *body)
{
    if (prop && prop->chr && body && body->data) {
        Emitter **dst = &FIELD(Emitter *, body->data, 0x50);
        Emitter **src = &FIELD(Emitter *, prop->chr, 0xD24);
        int i;

        for (i = 0; i < 4; i++, src++, dst++) {
            emitterHandleMove(dst, src);
            emitterSetFlags(*dst, 0x10000001, 0x100000);
            if (*dst && (*dst)->owner == prop)
                (*dst)->owner = body;
        }
    }
}

void sub_379650(Emitter **list)
{
    int i;

    for (i = 0; i < 4; i++)
        emitterRelease(*list++);
}

void sub_3796B0(void)
{
    void *mem = memAlloc(2400, 1);

    poolInit(&dword_772B50, 160, mem, 15);
}

void sub_3796E0(void)
{
    poolInit(&dword_772B50, 160, sub_156E50(&dword_772B50), 15);
}

Flyer *sub_379710(void)
{
    Flyer *f = poolAlloc(&dword_772B50);

    memset(f, 0, sizeof(Flyer));
    return f;
}

/* a path by its name. The result is not set when there is none.
   NONMATCHING: the two words of the result are loaded in the other order at two of the three returns.
   All constants and calls are the same; difftest INCOMPLETE (instruction limit; seeds 1, 77 and 5303 without a difference) */
FlyPath sub_379730(int name)
{
    FlyPath path;
    LevelSetup *setup = dword_74C36C;
    int first = 0, i;

    for (i = 0; i < setup->numFlyPaths; i++) {
        if (setup->flyPaths[i].name == name) {
            path.count = setup->flyPaths[i].count;
            path.closed = setup->flyPaths[i].closed;
            path.points = &setup->flyPoints[first];
            break;
        }
        first += setup->flyPaths[i].count;
    }
    return path;
}

/* the way it looks */
void sub_3797B0(Prop *prop, Vec3 *dir)
{
    Flyer *f = prop->chr->flyer;
    float length;

    if (f) {
        dir->x = tableSin(RAD(prop->heading + f->yaw)) * tableCos(RAD(f->pitch));
        dir->y = tableSin(RAD(f->pitch));
        dir->z = tableCos(RAD(prop->heading + f->yaw)) * tableCos(RAD(f->pitch));
    } else {
        dir->x = 0.0f;
        dir->y = 0.0f;
        dir->z = 1.0f;
    }
    length = (dir->x * dir->x) + (dir->y * dir->y) + (dir->z * dir->z);
    if (length > 0.0000001f) {
        length = divSqrt(1.0f, length);
        dir->x *= length;
        dir->y *= length;
        dir->z *= length;
    }
}

void sub_379960(Prop *prop)
{
    Chr *chr = prop->chr;

    if (sub_15FE00(prop, 1) && chr->target->kind == 8) {
        Chr *target = chr->target->chr;

        if (((target && target->index < g_numPlayers) || sub_278040(target)) && sub_160E80(chr->def->alarms)) {
            if (chr->state != 2) {
                chr->unkB34 = 0.0f;
                chr->nextState = 2;
                chr->unkB30 = 0.0f;
            }
        } else if (chr->unkAF4 <= 256.0f && chr->state == 1 && (chr->unkB30 > 3.0f || chr->target != chr->unkA8C)) {
            chr->nextState = 3;
            chr->unkB30 = 0.0f;
        }
    }
}

/* it is hit and falls */
void sub_379A30(Prop *prop)
{
    Chr *chr = prop->chr;
    Flyer *f = chr->flyer;

    f->dir.x = tableSin(RAD(prop->heading));
    f->dir.y = 0.0f;
    f->dir.z = tableCos(RAD(prop->heading));
    sub_5F460(prop, 1887, 0.0f, 2.5f);
    chrSetState(chr, 6);
}

/* turn the head after the animation, and work out where it is */
void sub_379AE0(Prop *prop)
{
    Chr *chr = prop->chr;
    Flyer *f = chr->flyer;
    Mtx m, turn;

    sub_5CEF0(prop);
    if ((prop->room | prop->unk00C) & 0xFFFF) {
        Vec3 pos;

        pos.x = modelGetPart(prop->obj->model, 2)->points[2].pos.x;
        pos.y = modelGetPart(prop->obj->model, 2)->points[2].pos.y;
        pos.z = modelGetPart(prop->obj->model, 2)->points[2].pos.z;
        if (chr->state != 12) {
            float *mtx = prop->obj->mtx;
            float x = mtx[44], y = mtx[45], z = mtx[46];

            sub_153550(&m, 0.0f - x, 0.0f - y, 0.0f - z);
            matMul(&prop->obj->mtx[32], &prop->obj->mtx[32], &m);
            sub_1533E0(&m, 0.0f - RAD(f->pitch));
            matMul(&prop->obj->mtx[32], &prop->obj->mtx[32], &m);
            sub_153440(&turn, RAD(f->yaw));
            matMul(&prop->obj->mtx[32], &prop->obj->mtx[32], &turn);
            sub_153550(&m, x, y, z);
            matMul(&prop->obj->mtx[32], &prop->obj->mtx[32], &m);
            sub_153440(&m, RAD(f->yaw));
            matMul(&prop->obj->mtx[16], &prop->obj->mtx[16], &m);
        }
        sub_A14B0(&m, prop, 1, 0);
        matTransformPoint(&prop->obj->mtx[32], &pos);
        matTransformPoint(&m, &pos);
        f->pos.x = pos.x;
        f->pos.y = pos.y;
        f->pos.z = pos.z;
    } else {
        f->pos.x = prop->pos.x;
        f->pos.y = prop->pos.y;
        f->pos.z = prop->pos.z;
    }
}

/* the four points of a curve around point i */
void sub_379D50(FlyPath *path, int i, FlyPoint **a, FlyPoint **b, FlyPoint **c, FlyPoint **d)
{
    if (path->closed) {
        *a = &path->points[i < 2 ? path->count + i - 2 : i - 2];
        *b = &path->points[i < 1 ? path->count + i - 1 : i - 1];
        *c = &path->points[i];
        *d = &path->points[(i + 1) % path->count];
    } else {
        *a = &path->points[i - 2 <= 0 ? 0 : i - 2];
        *b = &path->points[i - 1 <= 0 ? 0 : i - 1];
        *c = &path->points[i];
        *d = &path->points[i + 1 < path->count - 1 ? i + 1 : path->count - 1];
    }
}

static __forceinline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;

    return *(float *)&bits;
}

#define SQ(x) ((x) * (x))
#define DIST_SQ(a, b) (SQ((a)->x - (b)->x) + SQ((a)->y - (b)->y) + SQ((a)->z - (b)->z))

static __forceinline float distSq(Vec3 *a, Vec3 *b)
{
    return DIST_SQ(a, b);
}

static __forceinline float dot(Vec3 *a, Vec3 *b)
{
    return (a->x * b->x) + (a->y * b->y) + (a->z * b->z);
}

/* fly on along the path */
void sub_379E30(Prop *prop)
{
    Chr *chr = prop->chr;
    Flyer *f = chr->flyer;
    float speed = (f->speed * dword_7DE4A4);
    int done = 0, n = 0;
    FlyPoint *a = 0, *b = 0, *c = 0, *d = 0;
    FlyPath path;
    Vec3 dir, next;
    float length, pitch, yaw;

    path = sub_379730(chr->def->type);
    sub_379D50(&path, f->point, &a, &b, &c, &d);
    sub_154030(&prop->pos, f->t, &a->pos, &b->pos, &c->pos, &d->pos);
    sub_154570(&f->rot, f->t, &a->rot, &b->rot, &c->rot, &d->rot);
    if (chr->def->flags58 & 0x1000000)
        f->rot.y += 180.0f;
    length = sub_154170(&dir, f->t, &a->pos, &b->pos, &c->pos, &d->pos);
    if (length == 0.0f)
        length = 1.0f;
    f->moved = 0.0f;
    do {
        float step = (1.0f / dword_4E8CEC) / length * dword_4E7944 * speed * 0.05f;

        step = (f->steered ? f->steerSpeed : f->way) * step;
        f->t += step;
        f->moved += step;
        while (f->t > 1.0f) {
            f->point = (f->point + 1) % path.count;
            f->t -= 1.0f;
            if (!f->point && !path.closed) {
                f->t = 0.0f;
                break;
            }
        }
        while (f->t < 0.0f) {
            int point;

            f->t += 1.0f;
            point = f->point - 1;
            if (point < 0)
                point = path.count - 1;
            f->point = point;
        }
        sub_379D50(&path, f->point, &a, &b, &c, &d);
        sub_154030(&next, f->t, &a->pos, &b->pos, &c->pos, &d->pos);
        if (!f->steered ? DIST_SQ(&prop->pos, &next) < SQ(TICK * speed) : DIST_SQ(&prop->pos, &next) < SQ(TICK * absf(f->steerSpeed) * speed)) {
            length = sub_154170(0, f->t, &a->pos, &b->pos, &c->pos, &d->pos);
            if (length == 0.0f)
                length = 1.0f;
        } else
            done = 1;
        n++;
    } while (!done && n < 1000);
    prop->unk032 = 2;
    sub_153CD0(&dir, &pitch, &yaw);
    prop->unk0C0 = pitch;
    prop->unk0C4 = prop->heading = yaw;
    prop->unk0C8 = 0.0f;
}

/* start at the nearest point of the path */
void sub_37A290(Prop *prop)
{
    float best = 3.4028235e38f;
    Chr *chr = prop->chr;
    Flyer *f = chr->flyer;
    FlyPath path = sub_379730(chr->def->type);
    int i;

    for (i = 0; i < path.count; i++) {
        float dist = DIST_SQ(&path.points[i].pos, &prop->pos);

        if (dist < best) {
            best = dist;
            f->point = i;
        }
    }
    if (path.closed) {
        int next = (f->point + 1) % path.count;
        int prev = f->point - 1;
        float dist = distSq(&path.points[next].pos, &prop->pos);
        float x, z, a, b;

        if (prev < 0)
            prev += path.count;
        if (distSq(&path.points[prev].pos, &prop->pos) < dist) {
            next = f->point;
            f->point = prev;
        }
        z = path.points[f->point].pos.z - prop->pos.z;
        x = path.points[f->point].pos.x - prop->pos.x;
        a = (float)sqrt(x * x + z * z);
        z = path.points[next].pos.z - prop->pos.z;
        x = path.points[next].pos.x - prop->pos.x;
        b = (float)sqrt(x * x + z * z);
        f->t = a / (b + a);
    }
}

/* the nearest character it may shoot at, best one that it sees */
Prop *sub_37A570(Prop *prop)
{
    Chr *chr = prop->chr;
    float best = 3.4028235e38f, bestBehind = 3.4028235e38f;
    int found = -1, behind = -1, i;
    Vec3 dir;

    sub_3797B0(prop, &dir);
    for (i = g_numPlayers; i < dword_74C37C; i++) {
        Chr *other = dword_7A3580[i];

        if (!sub_D6EA0(other->unk04A) && (other->def->team <= -1 || other->def->team == chr->def->target)) {
            float dist = DIST_SQ(&other->prop->pos, &prop->pos);
            Vec3 way;

            way.x = other->prop->pos.x - prop->pos.x;
            way.y = other->prop->pos.y - prop->pos.y;
            way.z = other->prop->pos.z - prop->pos.z;
            if (best > dist && dot(&dir, &way) > 0.0f) {
                best = dist;
                found = i;
            } else if (found == -1 && bestBehind > dist) {
                bestBehind = dist;
                behind = i;
            }
        }
    }
    if (found != -1)
        return dword_7A3580[found]->prop;
    if (behind != -1)
        return dword_7A3580[behind]->prop;
    return sub_163A80(prop);
}

void sub_37A6F0(Prop *prop, Vec3 *pos)
{
    flyerGetPos(prop, pos);
}

/* the player takes over the one of the camera screen */
void sub_37A730(int unused)
{
    Prop *prop = sub_15BA10(sub_371700());

    if (prop) {
        Chr *chr = prop->chr;
        Flyer *f = chr->flyer;

        if (f) {
            f->controller = (char)dword_7B0C7C->controller;
            playerSetState(dword_7B0C7C, 0x8000);
            chrSetState(chr, 5);
            f->unk54 = 1;
            f->steered = 1;
        }
    }
}

/* the marks over what the flyer in view aims at grow and shrink */
void sub_37A7A0(int unused)
{
    Chr *chr = sub_C9F50()->unk2AC->chr;
    Flyer *f = chr->flyer;
    Prop *target = chr->target;
    int i;

    if (f) {
        if (chr->state == 3 && chr->unkB30 <= TICK) {
            f->marks[f->mark].rate = -1.0f;
            f->mark = (f->mark + 1) % 3;
            f->marks[f->mark].prop = target;
            f->marks[f->mark].rate = 1.0f;
        }
        for (i = 0; i < 3; i++) {
            f->marks[i].amount += TICK * f->marks[i].rate * 0.66666669f;
            if (f->marks[i].amount > 1.5f) {
                f->marks[i].amount = 1.5f;
                if (chr->state != 2)
                    f->marks[i].rate = 0.0f - f->marks[i].rate;
            } else if (f->marks[i].amount < 0.0f) {
                f->marks[i].amount = 0.0f;
                f->marks[i].rate = 0.0f;
                f->marks[i].prop = 0;
            }
        }
    }
}

void sub_37A9B0(int unused, int unused2, int unused3)
{
    if (sub_C9F50()->unk2AC->chr->flyer)
        sub_20D3B0();
}

static __forceinline void vecScale(Vec3 *v, float s)
{
    v->x *= s;
    v->y *= s;
    v->z *= s;
}

void sub_37A9D0(int unused, float x, float y)
{
    if (dword_7B0CC0 && S32(dword_7B0CC0, 0x2AC) && S32(S32(S32(dword_7B0CC0, 0x2AC), 0x7C), 0xAA0) && !S32(S32(S32(S32(dword_7B0CC0, 0x2AC), 0x7C), 0xAA0), 0x50)) {
        x = (float)dword_4E8CF0 * 0.5f;
        y = (float)dword_4E8CF4 * 0.5f;
    }
    sub_19D70(2);
    sub_19650(0);
    sub_1B090(0, (int)y, dword_4E8CF0, (int)y, 0x7F00007F);
    sub_1B090((int)x, 0, (int)x, dword_4E8CF4, 0x7F00007F);
}

/* a player steers it: x and y of one stick for the way, the other one for the head */
void sub_37AA70(float x, float y, float *stick)
{
    PlayerView *view = sub_C9F50();

    if (view) {
        Prop *prop = view->unk2AC;

        if (prop) {
            Flyer *f = prop->chr->flyer;

            if (f && f->steered) {
                int inverted = dword_7B0C7C->settings->flags & 1;
                Vec3 way, side, front;
                float along, across;

                way.x = tableSin(RAD(prop->heading));
                way.y = 0.0f;
                way.z = tableCos(RAD(prop->heading));
                front.x = tableSin(RAD(f->yaw + prop->heading));
                front.y = 0.0f;
                front.z = tableCos(RAD(f->yaw + prop->heading));
                side.x = front.z;
                side.y = 0.0f;
                side.z = 0.0f - front.x;
                vecScale(&front, x);
                vecScale(&side, 0.0f - y);
                along = dot(&front, &way);
                across = dot(&side, &way);
                f->steerSpeed = (across + along) * 0.66666669f;
                f->wantedPitch = mathWrap(stick[1] * (inverted ? -1.0f : 1.0f) * 2.0f + f->wantedPitch, 0.0f, 360.0f);
                if (f->wantedPitch > 10.0f && f->wantedPitch < 260.0f)
                    f->wantedPitch = 10.0f;
                else if (f->wantedPitch < 280.0f && f->wantedPitch > 30.0f)
                    f->wantedPitch = 280.0f;
                f->wantedYaw = mathWrap(stick[0] * 2.0f + f->wantedYaw, 0.0f, 360.0f);
            }
        }
    }
}

/* leave the camera screen that shows it */
void sub_37ACB0(int unit)
{
    ScreenState *screen = sub_36CCD0(sub_3717E0, unit);

    if (screen) {
        sub_370D80(screen, 1);
        padConsume(screen->player->num, screen->player->controls.button[3]);
    }
}

/* two that come too near to each other turn round.
   NONMATCHING: the original copies the pointer to the other prop to a second register.
   All constants and calls are the same; difftest SAME (seeds 1, 77 and 5303) */
void sub_37ACF0(Chr *chr)
{
    Flyer *f = chr->flyer;
    Prop *list[5];
    int n = propGroupList(chr->def->type, list, 5);
    int i;

    for (i = 0; i < n; i++) {
        Flyer *other = list[i]->chr->flyer;

        if (other && f != other) {
            Prop *prop = list[i], *own = chr->prop;
            float dist = distSq(&prop->pos, &own->pos);

            if (dist < 1.0f && distSq(&prop->prevPos, &own->prevPos) > dist) {
                f->way = 0.0f - f->way;
                other->way = 0.0f - other->way;
                other->flags |= 1;
                f->flags |= 1;
                break;
            }
        }
    }
}

/* choose the path node to go to: near the target, on the same height, not taken by another one */
void sub_37AE20(Chr *chr)
{
    Chr *target = chr->target->chr;
    PathNode *goal = pathGetNode(target->node);
    PathNode *here = pathGetNode(chr->node);
    int areas[10], *links;
    int num, i, j, k, best = -1;
    int area = goal->index;
    int count = sub_9A390(area, &links);
    float bestDist = -3.4028235e38f;

    memset(areas, -1, sizeof(areas));
    areas[0] = area;
    areas[1] = sub_9D4A0(pathGetNode(chr->node));
    num = 2;
    k = sub_9C590(sub_9D4A0(pathGetNode(chr->node)));
    for (i = 0; i < count && num < 10; i++) {
        PathLink *link = &g_pathLinks[links[i]];
        int other = -1;
        PathNode *a = pathGetNode(link->nodeA);
        PathNode *b = pathGetNode(link->nodeB);

        if (a->index != area)
            other = a->index;
        else if (b->index != area)
            other = b->index;
        if (sub_9C590(other) == k && other > -1) {
            for (j = 0; j <= num; j++) {
                if (areas[j] == other)
                    break;
                if (areas[j] < 0) {
                    areas[num++] = other;
                    break;
                }
            }
        }
    }
    for (i = 0; i < num; i++) {
        int *nodes;
        int n = sub_9C550(areas[i], &nodes);

        for (j = 0; j < n; j++) {
            PathNode *node = pathGetNode(nodes[j]);

            if (absf(here->pos.y - node->pos.y) < 0.1f && !(nodes[j] == chr->node && best > -1) && !(nodes[j] == target->node && best > -1)) {
                float dist = SQ(node->pos.x - goal->pos.x) + SQ(node->pos.z - goal->pos.z);

                if (!(dist > 64.0f && bestDist < 64.0f && best > -1)) {
                    for (k = g_numPlayers; k < dword_74C37C; k++) {
                        Chr *other = dword_7A3580[k];

                        if (other->index != chr->index && sub_D6EA0(other->unk04A) && other->state >= 7 && other->state <= 10) {
                            if (other->unk684 == nodes[j] || SQ(node->pos.x - other->prop->pos.x) + SQ(node->pos.z - other->prop->pos.z) < 9.0f) {
                                dist *= 0.5f;
                                break;
                            }
                        }
                    }
                    if (!(bestDist > dist && bestDist < 64.0f)) {
                        bestDist = dist;
                        best = nodes[j];
                    }
                }
            }
        }
    }
    if (best < 0)
        chr->unk684 = g_players->prop->chr->node;
    else
        chr->unk684 = best;
    chr->unk9AC = 0;
    chr->unk9A8 = 0;
}

/* its event handler */
int sub_37B1F0(Prop *prop, int event)
{
    int result = 0;
    Chr *chr;

    switch (event) {
    case 7:
        result = -1;
        break;
    case 2:
        chr = prop->chr;
        if (prop->modelNum == 1569 && chr->state > 6) {
            if (chr->state != 11) {
                sub_21C10(1594, 20.0f, dword_7E71F0 * 1.5f, &prop->pos);
                sub_5F460(prop, 1898, 0.0f, 1.0f);
                chrSetState(chr, 11);
                sub_100260(0, 22, sub_1CDAE0() == 1 ? 0 : 0x80000, sub_A5A60(prop), 0, 0.0f);
                sub_11E7B0(prop, 1.5f, sub_A5A60(prop));
            }
        } else if (chr->state != 4 && chr->state != 6) {
            Vec3 pos;

            pos.x = prop->centre.x + prop->pos.x;
            pos.y = prop->centre.y + prop->pos.y;
            pos.z = prop->centre.z + prop->pos.z;
            sub_100260(0, 21, sub_1CDAE0() == 1 ? 0 : 0x80000, &pos, 0, 0.0f);
            chr->unkB30 = 0.0f;
            chrSetState(chr, 4);
        }
        result = -1;
        break;
    case 1:
        if (prop->modelNum == 1569 && prop->maxHealth * 0.5f > prop->health && prop->chr->state < 6)
            prop->chr->flyer->hurt = 1;
        result = -1;
        break;
    }
    return result;
}

/* turn the head to the target */
void sub_37B3E0(Prop *prop)
{
    Chr *chr = prop->chr;
    Flyer *f = chr->flyer;

    if (chr->target) {
        Vec3 dir, from;

        flyerGetPos(prop, &from);
        dir.x = chr->target->chr->neckPos.x - from.x;
        dir.y = chr->target->chr->neckPos.y - from.y;
        dir.z = chr->target->chr->neckPos.z - from.z;
        sub_153CD0(&dir, &f->wantedPitch, &f->wantedYaw);
        f->wantedYaw -= prop->heading;
    }
}

static __forceinline void playAt(int id, float volume, Vec3 *pos)
{
    SoundRequest sound;

    sub_45390(&sound);
    sound.volume = volume;
    sound.hasPos = 1;
    sound.id = id;
    sound.pos.x = pos->x;
    sound.pos.y = pos->y;
    sound.pos.z = pos->z;
    sub_45820(&sound);
}

/* one shot */
void sub_37B4A0(Prop *prop)
{
    Chr *chr;
    Flyer *f;
    Vec3 dir, pos, off;

    dir.x = 0.0f;
    dir.y = 0.0f;
    dir.z = 1.0f;
    chr = prop->chr;
    f = chr->flyer;
    flyerGetPos(prop, &pos);
    sub_3797B0(prop, &dir);
    pos.x += dir.x * 0.4f;
    pos.y += dir.y * 0.4f;
    pos.z += dir.z * 0.4f;
    off.x = randomSigned();
    off.y = randomSigned();
    off.z = randomSigned();
    if (f->steered) {
        dir.x += off.x * 0.05f;
        dir.y += off.y * 0.05f;
        dir.z += off.z * 0.05f;
    } else {
        dir.x += off.x * 0.1f;
        dir.y += off.y * 0.1f;
        dir.z += off.z * 0.1f;
    }
    if (f->soundDelay <= 0.0f && dword_79094C == 22) {
        playAt(1582, dword_7E71F0, &pos);
        f->soundDelay = 0.12f;
    }
    if (chr->state != 5)
        sub_DFEC0(0, 2, 1.0f, -1, &pos, &dir, -1);
    if (f->steered)
        sub_EA9C0(30, &pos, &dir, 4.0f, 0, chr, 2, 0, prop->roomNum, 0, 30, 0.1f);
    else
        sub_EA9C0(30, &pos, &dir, 4.0f, 0, chr, 2, 0, prop->roomNum, 0, 8, 0.1f);
}

/* event handler of the character: gives the record back */
int sub_37B3B0(Prop *prop, int event)
{
    int result = 0;

    if (event == 5) {
        poolFree(&dword_772B50, prop->chr->flyer);
        result = -1;
    }
    return result;
}

static __forceinline void chrForceState(Chr *chr, int state)
{
    if (chr->state != state) {
        chr->prevState = chr->state;
        chr->state = state;
        chr->stateTime = 0.0f;
        chr->nextState = state;
    }
}

/* take over the state asked for, as in j/chrscript.h */
static __forceinline void flyerUpdate(Chr *chr)
{
    if (chr->nextState >= 0) {
        if (chr->nextState != chr->state) {
            chr->stateTime = 0.0f;
            chr->prevState = chr->state;
            chr->state = chr->nextState;
        }
        chr->nextState = -1;
    }
    if (chr->flags2C & 0x80)
        chr->unkA90 += (1.0f / dword_4E8CEC) * dword_4E794C;
    else
        chr->unkA90 = 0.0f;
}

static __forceinline float wrap180(float x)
{
    while (x <= -180.0f)
        x += 360.0f;
    while (x > 180.0f)
        x -= 360.0f;
    return x;
}

#define CONTROLLER(f) ((unsigned char)(f)->controller)
#define SHOOT(delay) {                      \
    f->shotTime += TICK;                    \
    while (f->shotTime > (delay)) {         \
        sub_37B4A0(prop);                   \
        f->shotTime -= (delay);             \
    }                                       \
}

/* states: 0 new, 1 flies along its path, 2 shoots, 3 looks for its target, 4 is hit and falls, 5 steered by a player,
   6 falls to the ground, 7 walks to a node, 8 and 9 turn, 10 stands and shoots, 11 dies, 12 is dead (guesses). */
void sub_37B720(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = sub_15E120(chr, 1);
    Flyer *f;
    float speed;                                    /* of the head */
    int i;

    flyerUpdate(chr);
    speed = 90.0f * (dword_4E794C * ((1.0f / dword_4E8CEC) * dword_7DE4A4));
    f = chr->flyer;
    if (f) {
        f->soundDelay -= 1.0f / dword_4E8CEC * dword_4E794C;
        if (f->soundDelay <= -0.1f)
            f->soundDelay = -0.1f;
    }
    if (chr->state != 4 && !(chr->state > 5 && chr->state <= 12) && f) {
        if (!(f->flags & 1))
            sub_37ACF0(chr);
        else
            f->flags &= ~1;
        if (f->hurt)
            sub_379A30(prop);
    }
    if (f) {
        if (f->steered && chr->state != 5) {
            chrSetState(chr, 5);
            return;
        }
        if (f->unk54 && !f->steered && g_players[CONTROLLER(f)].state == 0x8000) {
            if (padGetButtons(CONTROLLER(f)) & g_players[CONTROLLER(f)].controls.button[3])
                sub_37ACB0((int)prop);
            else if (padGetButtons(CONTROLLER(f)) & g_players[CONTROLLER(f)].controls.button[2]) {
                f->steered = 1;
                chrForceState(chr, 5);
            }
        }
    }
    chr->unkA8C = chr->target;
    chr->target = sub_15A540(prop, g_players->prop, 0);
    if (chr->state >= 7 && (chr->state <= 8 || chr->state == 10)) {
        if (chr->unk9DC) {
            if (seen)
                chr->unkB34 = 0.0f;
            else if (chr->unkB34 < 1.0f)
                seen = chr->unk9DC;
            chr->unk9DC = seen;
        } else {
            if (!seen)
                chr->unkB34 = 0.0f;
            else if (chr->unkB34 < 1.0f)
                seen = 0;
            chr->unk9DC = seen;
        }
    }
    switch (chr->state) {
    case 0:
        sub_A5CE0(prop, 2, sub_379AE0);
        chr->flyer = f = sub_379710();
        f->point = 0;
        f->t = 0.0f;
        f->shotTime = 0.0f;
        f->soundDelay = 0.0f;
        f->way = 1.0f;
        f->speed = 2.0f;
        chr->handler = sub_37B3B0;
        chrForceState(chr, 1);
        switch (prop->modelNum) {
        case 1568:
            sub_5F460(prop, 247, 0.0f, 0.0f);
            sub_37A290(prop);
            break;
        case 1569:
            if (chr->def->flags58 & 0x8000000) {
                sub_379A30(prop);
                vecScale(&f->dir, 4.0f);
            } else {
                sub_5F460(prop, 248, 0.0f, 0.0f);
                sub_37A290(prop);
            }
            break;
        }
        break;
    case 1:
        sub_379E30(prop);
        sub_379960(prop);
        f->shotTime = 0.0f;
        if (f->pitch == f->wantedPitch && f->yaw == f->wantedYaw && f->unk28 == f->unk34) {
            f->wantedPitch = mathWrap((syncRand() * 2.3283064e-10f) * 40.0f - 50.0f + f->rot.x - prop->unk0C0, 0.0f, 360.0f);
            f->wantedYaw = mathWrap((syncRand() * 2.3283064e-10f) * 90.0f - 45.0f + f->rot.y - prop->heading, 0.0f, 360.0f);
            f->unk34 = 0.0f;
        }
        speed *= 0.5f;
        f->way = mathSign(f->way);
        if (sub_160E80(chr->def->alarms)) {
            chr->unkB30 = 0.0f;
            chr->unkB34 = 0.0f;
            chrForceState(chr, 2);
        }
        break;
    case 3:
        if (chr->prevState != 3 && TICK >= chr->stateTime)
            f->way = mathSign(f->way) * 0.25f;
        sub_379E30(prop);
        sub_379960(prop);
        sub_37B3E0(prop);
        speed *= 0.5f;
        if (chr->unkAF4 > 256.0f || chr->unkB30 > 1.5f) {
            chr->unkB30 = 0.0f;
            chrForceState(chr, 1);
        }
        if (sub_160E80(chr->def->alarms)) {
            chrForceState(chr, 2);
            chr->unkB30 = 0.0f;
            chr->unkB34 = 0.0f;
        }
        break;
    case 2:
        f->turnDelay -= TICK;
        if (chr->prevState != 2 && TICK >= chr->stateTime)
            f->turnDelay = -1.0f;
        if (f->turnDelay < 0.0f) {
            f->way = -mathSign(f->way);
            f->turnDelay = (syncRand() * 2.3283064e-10f + 0.5f) * 3.0f;
        }
        sub_379E30(prop);
        sub_379960(prop);
        sub_37B3E0(prop);
        if (seen) {
            chr->unkB30 = 0.0f;
            if (chr->unkB34 < 3.0f) {
                SHOOT(0.2f)
            } else if (chr->unkB34 > 5.0f)
                chr->unkB34 = 0.0f;
        }
        if (chr->unkB30 > 3.0f) {
            chrForceState(chr, 1);
            chr->unkB30 = 0.0f;
        }
        sub_160F00(chr->def->alarms);
        break;
    case 5:
        if (g_players[CONTROLLER(f)].state == 0x2000 || g_players[CONTROLLER(f)].state == 0x8000) {
            sub_379E30(prop);
            speed *= 2.0f;
            if (sub_42760(CONTROLLER(f)) & (g_players[CONTROLLER(f)].controls.button[0] | g_players[CONTROLLER(f)].controls.button[1]))
                SHOOT(0.075f)
            if (padGetButtons(CONTROLLER(f)) & g_players[CONTROLLER(f)].controls.button[3])
                sub_37ACB0((int)prop);
        }
        break;
    case 4:
        f->wantedPitch = -90.0f;
        speed *= 0.125f;
        if (chr->unkB30 > 4.0f) {
            sub_27E980(prop);
            return;
        }
        if (!(chr->fx.flags & 2))
            chrGlowStart(&chr->fx, 4.0f);
        break;
    case 6: {
        AnimSlot *slot = modelGetAnimSlot(prop);
        float time = (g_animHeaders[slot->index]->numFrames - slot->frame) / (dword_7DE4A4 * 2.5f);
        float height;

        f->wantedPitch = 0.0f;
        f->wantedYaw = 0.0f;
        speed *= 3.0f;
        f->hurt = 0;
        sub_DAC00(prop);
        height = prop->pos.y - chr->floorHeight;
        if (!(height <= 0.0f) && !(time <= 0.0f)) {
            f->dir.y -= (1.0f / dword_4E8CEC) * (height / time) * dword_4E794C;
            prop->pos.x += TICK * f->dir.x;
            prop->pos.y += TICK * f->dir.y;
            prop->pos.z += TICK * f->dir.z;
        } else {
            sub_5F460(prop, 1888, 0.0f, 2.0f);
            prop->pos.y = chr->floorHeight - prop->centre.y + prop->unk1C0.y;
            prop->unk032 = 1;
            f->shotTime = 0.0f;
            chr->unkB30 = 0.0f;
            chrForceState(chr, 7);
            chr->node = sub_9BCF0(&prop->pos, 0.0f);
            sub_37AE20(chr);
        }
        break;
    }
    case 7: {
        float z = prop->pos.z - chr->unk030.z;
        float x = prop->pos.x - chr->unk030.x;
        float dist = (x * x) + (z * z);         /* moved since the last tick, squared */

        if (seen)
            sub_37B3E0(prop);
        else {
            f->wantedPitch = 0.0f;
            f->wantedYaw = 0.0f;
        }
        speed *= 3.0f;
        if (!modelIsPlaying(prop, 1888))
            sub_5F460(prop, 1888, 0.333f, 2.0f);
        if ((chr->flags28 & 1) || absf(dist) < 0.1f)
            sub_37AE20(chr);
        sub_15D500(prop, chr->unk684);
        sub_15F0D0(prop);
        if (seen && (absf(dist) < 0.1f || chr->unkB30 > 6.0f) && chr->unkAF4 < 100.0f) {
            sub_5F460(prop, 1897, 0.33f, 1.0f);
            chrForceState(chr, 10);
        } else if (absf(sub_2661F0(&prop->pos, &chr->unk030, prop->heading)) < 20.0f) {
            sub_15CD00(prop);
        } else {
            f->flags &= ~2;
            sub_5F460(prop, 1895, 0.333f, 1.0f);
            chrForceState(chr, 9);
        }
        goto turnHead;                              /* not break: the original keeps the endings shared with cases 9 and 11 there */
    }
    case 8:
        if (seen)
            sub_37B3E0(prop);
        else {
            f->wantedPitch = 0.0f;
            f->wantedYaw = 0.0f;
        }
        speed *= 3.0f;
        if (sub_59DB0(prop, 1896)) {
            sub_5F460(prop, 1888, 0.0f, 2.0f);
            chrForceState(chr, 7);
        } else if (!modelIsPlaying(prop, 1896))
            chrForceState(chr, 7);
        else
            sub_15F0D0(prop);
        break;
    case 9:
        if (seen)
            sub_37B3E0(prop);
        else {
            f->wantedPitch = 0.0f;
            f->wantedYaw = 0.0f;
        }
        speed *= 3.0f;
        if (sub_59DB0(prop, 1895)) {
            sub_5F460(prop, 1888, 0.0f, 2.0f);
            chrForceState(chr, 7);
        } else if (!modelIsPlaying(prop, 1895)) {
            chrForceState(chr, 7);
        } else if (sub_59D70(prop, 1895) && sub_61630(prop, 0x200, 1) && !sub_61630(prop, 4, 1)) {
            float turn = sub_2661F0(&prop->pos, &chr->unk030, prop->heading);
            AnimSlot *slot = &prop->obj->slot[0];
            int frame = sub_21760(slot);
            int left = sub_613D0(slot->anim, 4, 1) - frame;

            if (left > 0)
                prop->unk0C4 = prop->heading = turn / left + prop->heading;
            if (!(f->flags & 2)) {
                sub_21C10(1593, 20.0f, dword_7E71F0 * 1.5f, &prop->pos);
                f->flags |= 2;
            }
        }
        break;
    case 10:
        sub_37B3E0(prop);
        speed *= 3.0f;
        if (!modelIsPlaying(prop, 1897))
            sub_5F460(prop, 1897, 0.33f, 1.0f);
        SHOOT(0.2f)
        if (chr->stateTime > 2.0f && (!seen || chr->unkAF4 > 100.0f * 1.2f || chr->stateTime > 5.0f)) {
            chrForceState(chr, 7);
            chr->unkB30 = 0.0f;
            sub_37AE20(chr);
        }
        break;
    case 11:
        f->wantedPitch = 0.0f;
        f->wantedYaw = 0.0f;
        speed *= 3.0f;
        if (sub_59DD0(prop->obj)) {
            sub_B3630(prop);
            chrForceState(chr, 12);
        }
        break;
    case 12:
        chr->flags2C |= 0x100000;
        break;
    }
turnHead:
    if (f->steered) {
        f->pitch = f->wantedPitch;
        f->yaw = f->wantedYaw;
        f->unk28 = f->unk34;
    }
    for (i = 0; i < 3; i++) {
        float turn = wrap180(f->wanted[i] - f->head[i]);
        float limit = speed;

        if (i == 1 && !f->steered)
            limit *= 0.33333334f;
        if (turn > limit)
            f->head[i] += limit;
        else if (turn < 0.0f - limit)
            f->head[i] -= limit;
        else
            f->head[i] = f->wanted[i];
    }
    approachValue(&f->volume, chr->state == 7 ? 1.5f : -0.1f, 0.2f);
    sub_468A0(&prop->sound22C, &prop->pos, 1592, dword_7E71F0 * f->volume, 20.0f, 1.0f, 0);
    chr->flags28 &= ~0x60000;
    sub_5C1C0(prop->obj, 1, 0.4f);
}
