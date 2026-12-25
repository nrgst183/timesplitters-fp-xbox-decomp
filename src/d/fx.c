#include <string.h>
#include "fx.h"
#include "effects.h"
#include "system.h"
#include "actors.h"
#include "game.h"
#include "maths.h"
#include "rooms.h"
#include "cpu.h"
#include "sqrt.h"
#include "texture.h"
#include "draw.h"
#include "glass.h"
#include "../c/modellight.h"
#include "screen.h"
#include "blast.h"
#include "drawcalls.h"
#include "propcalls.h"
#include "drawstate.h"
#include "worldcalls.h"
#include "vertexPut.h"

static float dword_73BBA8;          /* a factor of the time step */
/* the time of one step of the effects in seconds, and the way of one step at a speed for 60 steps a second */
#define FX_STEP ((1.0f / dword_4E8CEC) * dword_73BBA8)
#define FX_WAY(speed) ((60.0f / dword_4E8CEC) * (speed) * dword_73BBA8)

static Fx *g_fx;                    /* 100 entries */

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
/* the bytes of Bolt.colour, as d/misc12.c takes them. A guess: the mask leaves no code, but without it factors in sub_1053D0 stand the other way round. sub_105B90 takes
   the high byte of another record without a mask: with one it does not match */
#define BYTE_OF(c, n) (((c) >> ((n) * 8)) & 0xFF)

extern float dword_73BB00;

void  debugNull();
void  sub_1121B0(void);
void  sub_3417E0(void);

void fxInit(void)
{
    if (!dword_7DE304)
        g_fx = memAlloc(100 * sizeof(Fx), 0);
    else
        g_fx = memAlloc(100 * sizeof(Fx), 1);
    sub_1121B0();
    debugNull();
    debugNull();
    sub_3417E0();
    sub_FEEA0();
    dword_73BB00 = 1.0f;
}

void fxFree(Fx *fx)
{
    Fx *next;

    if (fx && fx->type != -1) {
        if (fx->handle)
            *fx->handle = 0;
        fx->handle = 0;
        if (fx->data) {
            if (!(fx->flags & 0x40000000))
                heapFree(fx->data);
            fx->data = 0;
        }
        if (fx->next)
            fx->next->prev = fx->prev;
        if (fx->prev)
            fx->prev->next = fx->next;
        if (!fx->prev)
            g_fxLists[fx->type] = fx->next;
        g_fxCounts[fx->type]--;
        next = g_fxFree;
        fx->prev = 0;
        fx->next = next;
        if (next)
            next->prev = fx;
        g_fxFree = fx;
        fx->type = -1;
        dword_4E60E0 = 1;
    }
}

void fxSetBrightness(Fx *fx, float a)
{
    if (fx)
        fx->brightness = a;
}

void fxSetColour(Fx *fx, Vec3 *colour)
{
    if (fx) {
        fx->colour.x = colour->x;
        fx->colour.y = colour->y;
        fx->colour.z = colour->z;
    }
}

void fxSetGlobalBrightness(float a)
{
    dword_73BB00 = a;
}

void fxSetConeAngle(Fx *fx, float angle)
{
    if (fx) {
        if (angle <= 0.0f) {
            fx->coneAngle = 0.0f;
            return;
        }
        if (!(angle < 180.0f))
            angle = 180.0f;
        fx->coneAngle = angle;
        if (fx->type == 39 || fx->type == 28 || fx->type == 29 || fx->type == 35 || fx->type == 36)
            *(float *)((char *)fx->data + 0x2AC) = angle;
        if (fx->type == 13 || fx->type == 14)
            *(float *)((char *)fx->data + 0x138) = angle;
    }
}

void fxSetPos(Fx *fx, Vec3 *pos)
{
    if (fx) {
        fx->pos.x = pos->x;
        fx->pos.y = pos->y;
        fx->pos.z = pos->z;
    }
}

int fxFinished(Fx *fx)
{
    if (fx && (fx->type == 19 || fx->type == 20 || fx->type == 38))
        return fx->time >= g_fxTypes[fx->subType].duration;
    return 1;
}

int fxVisible(Fx *fx, int mask)
{
    if ((fx->flags & 0x10000) && fx->brightness == 0.0f && !(fx->flags & 0x200000)
        && (fx->playerMask & (1 << dword_7B0CC0->num)))
        if (!(fx->flags & 0x80000) || (fx->flags & mask))
            return 1;
    return 0;
}

void fxSetTime(Fx *fx, int time)
{
    fx->time = time;
}

/* a new Fx of a type; the oldest of the type goes when there are too many, or the oldest of the first type that has one */
#define RADIANS(degrees) ((degrees) * 0.017453292f)

static Fx *fxAlloc(int type, int withData)
{
    Fx *fx;

    if (g_fxLimits[type].max != -1 && g_fxLimits[type].max <= g_fxCounts[type]) {
        fx = g_fxLists[type];
        if (fx)
            while (fx->next)
                fx = fx->next;
        fxFree(fx);
    } else if (!g_fxFree) {
        Fx **list = g_fxLists;
        do {
            fx = *list;
            if (fx)
                while (fx->next)
                    fx = fx->next;
            list++;
        } while (!fx);
        fxFree(fx);
    }
    fx = g_fxFree;
    g_fxFree = g_fxFree->next;
    if (g_fxFree)
        g_fxFree->prev = 0;
    fx->next = g_fxLists[type];
    if (fx->next)
        fx->next->prev = fx;
    fx->prev = 0;
    g_fxLists[type] = fx;
    g_fxCounts[type]++;
    fx->type = type;
    fx->handle = 0;
    fx->playerMask = 0xFFFF;
    fx->brightness = 0.0f;
    fx->coneAngle = 0.0f;
    fx->unk2C = 0.0f;
    fx->unkCC = 0;
    fx->numRooms = 0;
    fx->data = 0;
    if (withData)
        fx->data = heapAlloc(g_fxLimits[type].dataSize, 1, fx, fxFree);
    dword_4E60E0 = 1;
    return fx;
}

/* many effects have two types that follow each other: the first for the kind 1 of the description, the second for all others */
static __inline Fx *fxAllocPair(FxType *t, int type)
{
    return fxAlloc(t->kind == 1 ? type : type + 1, 1);
}

Fx *sub_FF550(Fx **handle, Vec3 *pos, Vec3 *dir)
{
    Fx *fx = fxAlloc(0, 1);
    struct { Vec3 pos; Vec3 p[1]; } *d = fx->data;
    int i;

    fx->handle = handle;
    fx->flags = sub_1CDAE0() == 1 ? 0 : 0x80000;
    fx->unk0C = 0.0f;
    fx->unk10 = 0.4f;
    fx->subType = -1;
    fx->time = (int)(dword_7AD294 * 46.0f);
    d->pos.x = pos->x;
    d->pos.y = pos->y;
    d->pos.z = pos->z;
    for (i = 0; i < fx->time; i++) {
        d->p[i].x = (sub_153BD0() + dir->x) * 3.0f - 1.5f;
        d->p[i].y = (sub_153BD0() + dir->y) * 3.0f - 0.5f;
        d->p[i].z = (sub_153BD0() + dir->z) * 3.0f - 1.5f;
    }
    if (fx->flags & 0x80000) {
        float y0 = dir->y * 3.0f - 0.5f;
        float y1 = (dir->y + 1.0f) * 3.0f - 0.5f;
        float h0 = y0 * y0 * 0.1f;
        float h1 = y1 * y1 * 0.1f;
        fx->worldMin.x = (dir->x * 3.0f - 1.5f) * 0.4f + pos->x;
        fx->worldMax.x = ((dir->x + 1.0f) * 3.0f - 1.5f) * 0.4f + pos->x;
        y0 = y0 * 0.4f - 0.4f;
        y1 = y1 * 0.4f - 0.4f;
        fx->worldMin.y = pos->y + MIN(0.0f, MIN(y0, y1));
        fx->worldMax.y = pos->y + MAX(h0, h1);
        fx->worldMin.z = (dir->z * 3.0f - 1.5f) * 0.4f + pos->z;
        fx->worldMax.z = ((dir->z + 1.0f) * 3.0f - 1.5f) * 0.4f + pos->z;
        fx->numRooms = bgFindRooms(0, &fx->worldMin, fx->rooms, 12);
    }
    return fx;
}

Fx *sub_FF7C0(Vec3 *pos, Vec3 *dir)
{
    Fx *fx = fxAlloc(0, 1);
    struct { Vec3 pos; Vec3 p[1]; } *d = fx->data;
    int i;

    fx->handle = 0;
    fx->flags = sub_1CDAE0() == 1 ? 0 : 0x80000;
    fx->unk0C = 0.0f;
    fx->unk10 = 0.8f;
    fx->subType = -1;
    fx->time = (int)(dword_7AD294 * 46.0f);
    d->pos.x = pos->x;
    d->pos.y = pos->y;
    d->pos.z = pos->z;
    for (i = 0; i < fx->time; i++) {
        d->p[i].x = (sub_153BD0() + dir->x) * 6.0f - 1.5f;
        d->p[i].y = (sub_153BD0() + dir->y) * 6.0f - 0.5f;
        d->p[i].z = (sub_153BD0() + dir->z) * 6.0f - 1.5f;
    }
    return fx;
}

Fx *sub_FFC50(Fx **handle, Vec3 *pos)
{
    Fx *fx = fxAlloc(2, 1);
    struct { Vec3 pos; int unk0C, unk10; float angle[1]; } *d = fx->data;
    int i;

    fx->flags = sub_1CDAE0() == 1 ? 0 : 0x80000;
    fx->unk0C = 0.0f;
    fx->handle = handle;
    fx->unk10 = 2.0f;
    fx->subType = -1;
    fx->time = (int)(dword_7AD294 * 5.0f);
    d->pos.x = pos->x;
    d->pos.y = pos->y;
    d->pos.z = pos->z;
    for (i = 0; i < fx->time; i++)
        d->angle[i] = (sub_153BD0() - 0.5f) * 180.0f;
    if (fx->flags & 0x80000) {
        fx->worldMin.x = pos->x - 1.2f;
        fx->worldMax.x = pos->x + 1.2f;
        fx->worldMin.y = pos->y - 1.0f;
        fx->worldMax.y = pos->y + 3.0f;
        fx->worldMin.z = pos->z - 1.2f;
        fx->worldMax.z = pos->z + 1.2f;
        fx->numRooms = bgFindRooms(0, &fx->worldMin, fx->rooms, 12);
    }
    return fx;
}

Fx *sub_FFDA0(Fx **handle, int a, Vec3 *from, Vec3 *to, float b, int playerMask)
{
    Fx *fx = fxAlloc(11, 1);
    struct { int unk00; Vec3 from, to; float unk1C; } *d = fx->data;

    fx->handle = handle;
    fx->unk0C = 0.0f;
    fx->unk10 = 0.8f;
    fx->flags = 0;
    fx->subType = -1;
    fx->time = 0;
    d->unk00 = a;
    d->from.x = from->x;
    d->from.y = from->y;
    d->from.z = from->z;
    d->to.x = to->x;
    d->to.y = to->y;
    d->to.z = to->z;
    d->unk1C = b;
    fx->playerMask = playerMask;
    fx->numRooms = 0;
    return fx;
}

Fx *sub_FFF70(Fx **handle, int subType, int flags, Vec3 *pos)
{
    FxType *t = &g_fxTypes[subType];
    int type = (t->kind != 1) + 19;
    Fx *fx = fxAlloc(type, 1);

    fx->subType = subType;
    fx->flags = flags;
    fx->handle = handle;
    fx->unk0C = 0.0f;
    fx->unk10 = t->fadeOut + t->life;
    fx->time = 0;
    fx->pos.x = pos->x;
    fx->pos.y = pos->y;
    fx->pos.z = pos->z;
    fx->numRooms = 0;
    if (flags & 0x80000) {
        float x0 = t->speed.x - t->spread.x * 0.5f;
        float x1 = t->speed.x + t->spread.x * 0.5f;
        float z0 = t->speed.z - t->spread.z * 0.5f;
        float z1 = t->speed.z + t->spread.z * 0.5f;
        float y0 = t->speed.y - t->spread.y * 0.5f;
        float y1 = t->speed.y + t->spread.y * 0.5f;
        float k = 1.0f / (t->gravity * -2.0f);
        float top0 = (y0 * y0) * k;
        float top1 = (y1 * y1) * k;
        float time = t->life;
        float fall = t->gravity * time * time * 0.5f;
        y0 = time * y0 + fall;
        y1 = time * y1 + fall;
        fx->localMin.x = MIN(0.0f, MIN(x0, x1) * time) - 1.0f;
        fx->localMax.x = MAX(0.0f, MAX(x0, x1) * time) + 1.0f;
        fx->localMin.y = MIN(y0, y1) - 1.0f;
        fx->localMax.y = MAX(top0, top1) + 1.0f;
        fx->localMin.z = MIN(0.0f, MIN(z0, z1) * time) - 1.0f;
        fx->localMax.z = MAX(0.0f, MAX(z0, z1) * time) + 1.0f;
    }
    return fx;
}

Fx *sub_1001D0(Fx **handle, int subType, int flags, Vec3 *pos)
{
    FxType *t = &g_fxTypes[subType];
    int type = (t->kind != 1) + 22;
    Fx *fx = fxAlloc(type, 1);

    fx->flags = flags;
    fx->subType = subType;
    fx->handle = handle;
    fx->unk0C = 0.0f;
    fx->unk10 = t->life;
    fx->time = (int)(t->duration * dword_7AD294);
    fx->pos.x = pos->x;
    fx->pos.y = pos->y;
    fx->pos.z = pos->z;
    fx->unk2C = 0.0f;
    fx->numRooms = 0;
    return fx;
}

Fx *sub_101660(Fx **handle, int subType, int flags, Vec3 *pos, int playerMask)
{
    int type = (g_fxTypes[subType].kind != 1) + 28;
    Fx *fx;
    struct { float unk00; int unk04[170]; float unk2AC; int unk2B0; } *d;

    if (subType == 127)
        type = 39;
    fx = fxAlloc(type, !(flags & 0x40000000));
    fx->flags = flags;
    fx->subType = subType;
    fx->handle = handle;
    fx->unk0C = 0.0f;
    fx->unk10 = 0.0f;
    fx->pos.x = pos->x;
    fx->pos.y = pos->y;
    fx->pos.z = pos->z;
    fx->numRooms = 0;
    fx->time = 0;
    fx->playerMask = playerMask;
    d = fx->data;
    if (d) {
        d->unk00 = 0.0f;
        d->unk2AC = 0.0f;
        d->unk2B0 = 0;
    }
    return fx;
}

Fx *sub_102880(Fx **handle, int flags, Vec3 *pos, int playerMask)
{
    Fx *fx = fxAlloc(31, 1);

    fx->flags = flags;
    fx->handle = handle;
    fx->subType = -1;
    fx->unk0C = 0.0f;
    fx->unk10 = 0.0f;
    fx->pos.x = pos->x;
    fx->pos.y = pos->y;
    fx->pos.z = pos->z;
    fx->numRooms = 0;
    fx->time = 0;
    fx->playerMask = playerMask;
    return fx;
}

/* a speed on one axis: at is the place in the spread, 0 to 1, moved by the direction */
#define SPREAD_SPEED(at, spread, speed) ((at) * (spread) + (speed) - (spread) * 0.5f)

Fx *sub_100260(Fx **handle, int subType, int flags, Vec3 *pos, Vec3 *dir, float groundY)
{
    FxType *t = &g_fxTypes[subType];
    Fx *fx = fxAllocPair(t, 15);
    struct { struct { Vec3 pos; float unk0C; } p[100]; Vec3 speed[100]; float spin[1]; } *d = fx->data;
    int i;

    fx->flags = flags;
    fx->unk0C = 0.0f;
    fx->handle = handle;
    fx->subType = subType;
    fx->unk10 = t->life;
    fx->time = (int)(t->duration * dword_7AD294);
    fx->pos.x = pos->x;
    fx->pos.y = pos->y;
    fx->pos.z = pos->z;
    fx->unk2C = groundY;
    if (dir) {
        fx->unk54.x = dir->x;
        fx->unk54.y = dir->y;
        fx->unk54.z = dir->z;
    } else {
        fx->unk54.x = t->dir.x;
        fx->unk54.y = t->dir.y;
        fx->unk54.z = t->dir.z;
    }
    for (i = 0; i < fx->time; i++) {
        d->p[i].pos.x = pos->x;
        d->p[i].pos.y = pos->y;
        d->p[i].pos.z = pos->z;
        d->speed[i].x = SPREAD_SPEED(sub_153BD0() + fx->unk54.x, t->spread.x, t->speed.x);
        d->speed[i].y = SPREAD_SPEED(sub_153BD0() + fx->unk54.y, t->spread.y, t->speed.y);
        d->speed[i].z = SPREAD_SPEED(sub_153BD0() + fx->unk54.z, t->spread.z, t->speed.z);
        d->spin[i] = RADIANS((sub_153BD0() - 0.5f) * g_fxTypes[fx->subType].spin);
    }
    fx->numRooms = 0;
    if (fx->flags & 0x80000) {
        float x0 = SPREAD_SPEED(fx->unk54.x, t->spread.x, t->speed.x);
        float x1 = SPREAD_SPEED(fx->unk54.x + 1.0f, t->spread.x, t->speed.x);
        float y0 = SPREAD_SPEED(fx->unk54.y, t->spread.y, t->speed.y);
        float y1 = SPREAD_SPEED(fx->unk54.y + 1.0f, t->spread.y, t->speed.y);
        float z0 = SPREAD_SPEED(fx->unk54.z, t->spread.z, t->speed.z);
        float z1 = SPREAD_SPEED(fx->unk54.z + 1.0f, t->spread.z, t->speed.z);
        float time = t->unk1C + t->life;
        float fall = t->gravity * time * time;
        float lo = MIN(0.0f, fall);
        float hi = MAX(0.0f, fall);
        float floor;

        x0 = time * x0;
        x1 = time * x1;
        y0 = time * y0;
        y1 = time * y1;
        z0 = time * z0;
        z1 = time * z1;
        if (fx->flags & 0x20000)
            floor = fx->unk2C;
        else
            floor = pos->y + MIN(0.0f, MIN(y0, y1)) + lo;
        fx->worldMin.x = pos->x - 0.5f + MIN(0.0f, MIN(x0, x1));
        fx->worldMax.x = pos->x + MAX(0.0f, MAX(x0, x1)) + 0.5f;
        fx->worldMin.y = floor - 0.5f;
        fx->worldMax.y = pos->y + MAX(0.0f, MAX(y0, y1)) + hi + 0.5f;
        fx->worldMin.z = pos->z - 0.5f + MIN(0.0f, MIN(z0, z1));
        fx->worldMax.z = pos->z + MAX(0.0f, MAX(z0, z1)) + 0.5f;
        fx->numRooms = bgFindRooms(0, &fx->worldMin, fx->rooms, 12);
    }
    return fx;
}

Fx *sub_1006D0(Fx **handle, int subType, int flags, Vec3 *pos, Vec3 *speed, Vec3 *spread, Vec3 *dir, float groundY)
{
    FxType *t = &g_fxTypes[subType];
    Fx *fx = fxAllocPair(t, 17);
    struct { int unk000[800]; float unkC80; int unkC84[200]; int unkFA4; } *d = fx->data;

    d->unkFA4 = t->colour;
    fx->flags = flags;
    fx->unk0C = 0.0f;
    fx->handle = handle;
    fx->subType = subType;
    fx->unk10 = t->life;
    fx->time = 0;
    fx->pos.x = pos->x;
    fx->pos.y = pos->y;
    fx->pos.z = pos->z;
    fx->unk2C = groundY;
    if (speed) {
        fx->colour.x = speed->x;
        fx->colour.y = speed->y;
        fx->colour.z = speed->z;
    } else {
        fx->colour.x = t->speed.x;
        fx->colour.y = t->speed.y;
        fx->colour.z = t->speed.z;
    }
    if (spread) {
        fx->unk48.x = spread->x;
        fx->unk48.y = spread->y;
        fx->unk48.z = spread->z;
    } else {
        fx->unk48.x = t->spread.x;
        fx->unk48.y = t->spread.y;
        fx->unk48.z = t->spread.z;
    }
    if (dir) {
        fx->unk54.x = dir->x;
        fx->unk54.y = dir->y;
        fx->unk54.z = dir->z;
    } else {
        fx->unk54.x = t->dir.x;
        fx->unk54.y = t->dir.y;
        fx->unk54.z = t->dir.z;
    }
    fx->numRooms = 0;
    if (flags & 0x80000) {
        float x0 = SPREAD_SPEED(fx->unk54.x, fx->unk48.x, fx->colour.x);
        float x1 = SPREAD_SPEED(fx->unk54.x + 1.0f, fx->unk48.x, fx->colour.x);
        float y0 = SPREAD_SPEED(fx->unk54.y, fx->unk48.y, fx->colour.y);
        float y1 = SPREAD_SPEED(fx->unk54.y + 1.0f, fx->unk48.y, fx->colour.y);
        float z0 = SPREAD_SPEED(fx->unk54.z, fx->unk48.z, fx->colour.z);
        float z1 = SPREAD_SPEED(fx->unk54.z + 1.0f, fx->unk48.z, fx->colour.z);
        float time = t->unk1C + t->life;
        float fall = t->gravity * time * time;
        float lo = MIN(0.0f, fall);
        float hi = MAX(0.0f, fall);
        float low;

        x0 = time * x0;
        x1 = time * x1;
        y0 = time * y0;
        y1 = time * y1;
        z0 = time * z0;
        z1 = time * z1;
        if (flags & 0x20000)
            low = groundY;
        else
            low = pos->y + MIN(0.0f, MIN(y0, y1)) + lo;
        fx->worldMin.x = pos->x - 0.5f + MIN(0.0f, MIN(x0, x1));
        fx->worldMax.x = pos->x + MAX(0.0f, MAX(x0, x1)) + 0.5f;
        fx->worldMin.y = low - 0.5f;
        fx->worldMax.y = pos->y + MAX(0.0f, MAX(y0, y1)) + hi + 0.5f;
        fx->worldMin.z = pos->z - 0.5f + MIN(0.0f, MIN(z0, z1));
        fx->worldMax.z = pos->z + MAX(0.0f, MAX(z0, z1)) + 0.5f;
        fx->numRooms = bgFindRooms(0, &fx->worldMin, fx->rooms, 12);
    }
    d->unkC80 = 0.0f;
    return fx;
}


Fx *sub_100AA0(Fx **handle, int subType, int flags, Vec3 *pos, Vec3 *dir, float groundY)
{
    FxType *t = &g_fxTypes[subType];
    Fx *fx = fxAllocPair(t, 4);
    struct { struct { Vec3 a; float unk0C; Vec3 b; float unk1C; } p[46]; Vec3 speed[1]; } *d = fx->data;
    int i;

    fx->handle = handle;
    fx->flags = flags;
    fx->unk0C = 0.0f;
    fx->subType = subType;
    fx->unk10 = t->life;
    fx->time = (int)(t->duration * dword_7AD294);
    fx->pos.x = pos->x;
    fx->pos.y = pos->y;
    fx->pos.z = pos->z;
    fx->unk2C = groundY;
    if (dir) {
        fx->unk54.x = dir->x;
        fx->unk54.y = dir->y;
        fx->unk54.z = dir->z;
    } else {
        fx->unk54.x = t->dir.x;
        fx->unk54.y = t->dir.y;
        fx->unk54.z = t->dir.z;
    }
    for (i = 0; i < fx->time; i++) {
        d->speed[i].x = (sub_153BD0() + fx->unk54.x - 0.5f) * t->spread.x + t->speed.x;
        d->speed[i].y = (sub_153BD0() + fx->unk54.y - 0.5f) * t->spread.y + t->speed.y;
        d->speed[i].z = (sub_153BD0() + fx->unk54.z - 0.5f) * t->spread.z + t->speed.z;
        d->p[i].a.x = pos->x;
        d->p[i].a.y = pos->y;
        d->p[i].a.z = pos->z;
        d->p[i].b.x = pos->x;
        d->p[i].b.y = pos->y;
        d->p[i].b.z = pos->z;
    }
    fx->numRooms = 0;
    if (fx->flags & 0x80000) {
        float y0 = (fx->unk54.y - 0.5f) * t->spread.y + t->speed.y;
        float y1 = (fx->unk54.y + 1.0f - 0.5f) * t->spread.y + t->speed.y;
        float z0 = (fx->unk54.z - 0.5f) * t->spread.z + t->speed.z;
        float z1 = (fx->unk54.z + 1.0f - 0.5f) * t->spread.z + t->speed.z;
        float k = 1.0f / (t->gravity * -2.0f);
        float top0 = (y0 * y0) * k;
        float top1 = (y1 * y1) * k;
        float time = t->life;
        float fall = t->gravity * time * time * 0.5f;
        float bottom0 = time * y0 + fall;
        float bottom1 = time * y1 + fall;
        float x0 = time * ((fx->unk54.x - 0.5f) * t->spread.x + t->speed.x);
        float x1 = time * ((fx->unk54.x + 1.0f - 0.5f) * t->spread.x + t->speed.x);
        float bottom = MIN(bottom0, bottom1);
        float top = MAX(top0, top1);
        float floor;

        z0 = time * z0;
        z1 = time * z1;
        if (fx->flags & 0x20000)
            floor = fx->unk2C;
        else
            floor = pos->y + MIN(0.0f, bottom);
        fx->worldMin.x = pos->x + MIN(0.0f, MIN(x0, x1));
        fx->worldMax.x = pos->x + MAX(0.0f, MAX(x0, x1));
        fx->worldMin.y = floor;
        fx->worldMax.y = pos->y + top;
        fx->worldMin.z = pos->z + MIN(0.0f, MIN(z0, z1));
        fx->worldMax.z = pos->z + MAX(0.0f, MAX(z0, z1));
        fx->numRooms = bgFindRooms(0, &fx->worldMin, fx->rooms, 12);
    }
    return fx;
}

Fx *sub_105910(Fx **handle, int subType, int flags, Vec3 *pos)
{
    FxType *t = &g_fxTypes[subType];
    Fx *fx = fxAllocPair(t, 37);

    fx->flags = flags;
    fx->handle = handle;
    fx->subType = subType;
    fx->unk0C = 0.0f;
    fx->unk10 = t->fadeOut + t->life;
    fx->time = 0;
    fx->pos.x = pos->x;
    fx->pos.y = pos->y;
    fx->pos.z = pos->z;
    fx->numRooms = 0;
    ((int *)fx->data)[2001] = 0;
    if (fx->flags & 0x80000) {
        float x0 = t->speed.x - t->spread.x * 0.5f;
        float x1 = t->speed.x + t->spread.x * 0.5f;
        float z0 = t->speed.z - t->spread.z * 0.5f;
        float z1 = t->speed.z + t->spread.z * 0.5f;
        float y0 = t->speed.y - t->spread.y * 0.5f;
        float y1 = t->speed.y + t->spread.y * 0.5f;
        float k = 1.0f / (t->gravity * -2.0f);
        float top0 = (y0 * y0) * k;
        float top1 = (y1 * y1) * k;
        float time = t->life;
        float fall = t->gravity * time * time * 0.5f;
        y0 = time * y0 + fall;
        y1 = time * y1 + fall;
        fx->localMin.x = MIN(0.0f, MIN(x0, x1) * time) - 1.0f;
        fx->localMax.x = MAX(0.0f, MAX(x0, x1) * time) + 1.0f;
        fx->localMin.y = MIN(y0, y1) - 1.0f;
        fx->localMax.y = MAX(top0, top1) + 1.0f;
        fx->localMin.z = MIN(0.0f, MIN(z0, z1) * time) - 1.0f;
        fx->localMax.z = MAX(0.0f, MAX(z0, z1) * time) + 1.0f;
    }
    return fx;
}

static __inline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

Fx *sub_104BD0(Fx **handle, int subType, int flags, Vec3 *pos, Vec3 *dir)
{
    Fx *fx = fxAlloc(24, 1);
    struct { int hasDir; float unk04; Vec3 dir, side, up; } *d;

    d = fx->data;
    fx->flags = flags;
    fx->handle = handle;
    fx->unk0C = 0.0f;
    fx->unk10 = g_fxTypes[subType].life;
    fx->subType = subType;
    fx->time = 1;
    fx->pos.x = pos->x;
    fx->pos.y = pos->y;
    fx->pos.z = pos->z;
    d->unk04 = 0.0f;
    if (dir) {
        d->hasDir = 1;
        d->dir.x = dir->x;
        d->dir.y = dir->y;
        d->dir.z = dir->z;
        if (absf(d->dir.y) > 0.70710677f) {
            CROSS_AXIS(&d->side, &d->dir, 1.0f, 0.0f, 0.0f)
        } else {
            CROSS_AXIS(&d->side, &d->dir, 0.0f, 1.0f, 0.0f)
        }
        CROSS(&d->up, &d->side, &d->dir)
    } else
        d->hasDir = 0;
    return fx;
}

void sub_105620(Fx *fx, Vec3 *dir, float a)
{
    struct { int unk00; Vec3 dir; float unk10; int unk14; Vec3 side, up; } *d = fx->data;

    d->unk10 = a;
    d->dir.x = dir->x;
    d->dir.y = dir->y;
    d->dir.z = dir->z;
    if (absf(d->dir.y) >= 0.707f) {
        CROSS_AXIS(&d->side, &d->dir, 0.0f, 0.0f, 1.0f)
    } else {
        CROSS_AXIS(&d->side, &d->dir, 0.0f, 1.0f, 0.0f)
    }
    CROSS(&d->up, &d->side, &d->dir)
}

Fx *sub_10A230(Fx **handle, int unused, int a, Vec3 *pos, Vec3 *dir, float b, int playerMask)
{
    Fx *fx = fxAlloc(12, 1);
    struct { int unk00; Vec3 dir; float unk10, unk14; Vec3 side, up; Vec3 pos; int unk3C; } *d = fx->data;

    fx->handle = handle;
    fx->unk0C = 0.0f;
    fx->unk10 = 0.0f;
    fx->subType = -1;
    fx->time = 1;
    fx->flags = 0;
    fx->pos.x = pos->x;
    fx->pos.y = pos->y;
    fx->pos.z = pos->z;
    fx->playerMask = playerMask;
    fx->numRooms = 0;
    d->unk00 = a;
    d->unk3C = 0;
    d->unk14 = 0.0f;
    d->pos.x = pos->x;
    d->pos.y = pos->y;
    d->pos.z = pos->z;
    sub_105620(fx, dir, b);
    return fx;
}

#define NORMALISE(v) { \
        float len = ((v)->x * (v)->x) + ((v)->y * (v)->y) + ((v)->z * (v)->z); \
        if (len > 1.0e-7f) { \
            float scale = divSqrt(1.0f, len); \
            (v)->x *= scale; \
            (v)->y *= scale; \
            (v)->z *= scale; \
        } \
    }

Fx *sub_102320(Fx **handle, int subType, int unused, Vec3 *pos, Vec3 *dir, int playerMask)
{
    Fx *fx = fxAllocPair(&g_fxTypes[subType], 13);
    struct { Vec3 dir; float unk0C; int unk10[68]; Vec3 side, up; float unk138; } *d = fx->data;

    fx->handle = handle;
    fx->flags = 0;
    fx->unk0C = 0.0f;
    fx->unk10 = 0.0f;
    fx->time = 0;
    fx->subType = subType;
    fx->pos.x = pos->x;
    fx->pos.y = pos->y;
    fx->pos.z = pos->z;
    fx->playerMask = playerMask;
    d->dir.x = dir->x;
    d->dir.y = dir->y;
    d->dir.z = dir->z;
    d->unk0C = 0.0f;
    d->unk138 = 0.0f;
    fx->numRooms = 0;
    if (absf(d->dir.y) > 0.577f) {
        CROSS_AXIS(&d->side, &d->dir, 0.0f, 1.0f, 0.0f)
        NORMALISE(&d->side)
        CROSS(&d->up, &d->side, &d->dir)
    } else {
        float x = d->dir.x, z = d->dir.z, y = 0.0f;
        float sx = y * 0.0f - z;
        float sy = z * 0.0f - x * 0.0f;
        float sz = x - y * 0.0f;
        d->side.x = absf(sx);
        d->side.y = absf(sy);
        d->side.z = absf(sz);
        d->up.x = absf(sy * z - sz * 0.0f);
        d->up.y = absf(sz * x - sx * z);
        d->up.z = absf(sx * 0.0f - sy * x);
    }
    return fx;
}

static __inline float sine(float angle) { return dword_7A38A0[(unsigned int)(angle * 325.94931f + 0.5f) & 0x7FF]; }

/* NONMATCHING: the original works out the address of each point again in the loop; difftest INCOMPLETE (seeds 1, 77, 5303: no difference in the runs
   that end) */
Fx *sub_104870(Fx **handle, int subType, int flags, Vec3 *pos, Vec3 *rot, Vec3 *size, float a, float b, int playerMask)
{
    FxType *t = &g_fxTypes[subType];
    Fx *fx = fxAlloc(34, 1);
    FxRing *d;
    Vec3 box;
    int i;

    fx->flags = flags;
    fx->unk0C = 0.0f;
    fx->handle = handle;
    fx->playerMask = playerMask;
    fx->unk10 = t->life;
    fx->brightness = 0.0f;
    fx->subType = subType;
    fx->unk2C = 0.0f;
    fx->time = t->duration;
    d = fx->data;
    fx->pos.x = pos->x;
    fx->pos.y = pos->y;
    fx->pos.z = pos->z;
    fx->colour.x = t->speed.x;
    fx->colour.y = t->speed.y;
    fx->colour.z = t->speed.z;
    d->pos.x = pos->x;
    d->pos.y = pos->y;
    d->pos.z = pos->z;
    d->size.x = size->x;
    d->size.y = size->y;
    d->size.z = size->z;
    d->rot.x = rot->x;
    d->rot.y = rot->y;
    d->rot.z = rot->z;
    d->unk124 = 0.0f;
    d->unk128 = a;
    d->unk12C = b;
    for (i = 0; i < 8; i++) {
        int angle = (int)(((i * (1.0f / 7.0f)) * 1.5707964f) * 325.94931f + 0.5f);
        d->p[i * 2].x = dword_7A38A0[(angle + 512) & 0x7FF];
        d->p[i * 2].y = 0.5f;
        d->p[i * 2].z = dword_7A38A0[angle & 0x7FF];
        d->p[i * 2 + 1].x = d->p[i * 2].x * t->unk34;
        d->p[i * 2 + 1].y = -0.5f;
        d->p[i * 2 + 1].z = d->p[i * 2].z * t->unk34;
    }
    matFromEuler(d, rot->x * 0.017453292f, rot->y * 0.017453292f, rot->z * 0.017453292f);
    box.x = size->x * MAX(1.0f, t->unk34);
    box.y = size->y * MAX(1.0f, t->unk34);
    box.z = size->z * MAX(1.0f, t->unk34);
    matTransformPoint(d, &box);
    fx->localMin.x = 0.0f - box.x;
    fx->localMin.y = 0.0f - box.y;
    fx->localMin.z = 0.0f - box.z;
    fx->localMax.x = box.x;
    fx->localMax.y = box.y;
    fx->localMax.z = box.z;
    fx->worldMin.x = pos->x - box.x;
    fx->worldMin.y = pos->y - box.y;
    fx->worldMin.z = pos->z - box.z;
    fx->worldMax.x = pos->x + box.x;
    fx->worldMax.y = pos->y + box.y;
    fx->worldMax.z = pos->z + box.z;
    fx->numRooms = bgFindRooms(0, &fx->worldMin, fx->rooms, 12);
    return fx;
}

extern struct { int unk00; float unk04; int unk08; float seconds; int unk10[3]; } dword_4E0FA4[];

Fx *sub_FF8A0(Fx **handle, int kind, Vec3 *pos)
{
    Fx *fx = fxAlloc(26, 1);
    FxFlash *d = fx->data;
    float scale;
    int i;

    fx->unk0C = 0.0f;
    fx->flags = sub_1CDAE0() == 1 ? 0 : 0x80000;
    fx->handle = handle;
    fx->pos.x = pos->x;
    fx->pos.y = pos->y;
    fx->pos.z = pos->z;
    fx->unk10 = 1.5f;
    fx->subType = -1;
    fx->time = (int)(dword_7AD294 * 14.0f);
    d->kind = kind;
    d->colour = dword_4E0FA4[kind].unk00;
    d->size = dword_4E0FA4[kind].unk04;
    scale = d->size * 0.002f;
    for (i = 0; i < fx->time / 2; i++) {
        float sign = !(localRand() & 1) ? 1.0f : -1.0f;
        d->angle[i] = ((sub_153BD0() + 0.5f) * sign * 360.0f) * 0.017453292f;
        d->start[i] = 0.0f;
        d->unkEC[i] = d->size;
        d->p[i].x = ((sub_153BD0() - 0.5f) * 0.4f) * scale + pos->x;
        d->p[i].y = ((sub_153BD0() - 0.5f) * 0.4f) * scale + pos->y;
        d->p[i].z = ((sub_153BD0() - 0.5f) * 0.4f) * scale + pos->z;
        d->v[i].x = (d->p[i].x - pos->x) * 0.5f;
        d->v[i].y = sub_153BD0() * 0.5f;
        d->v[i].z = (d->p[i].z - pos->z) * 0.5f;
    }
    for (; i < fx->time; i++) {
        float sign = !(localRand() & 1) ? 1.0f : -1.0f;
        d->angle[i] = ((sub_153BD0() + 1.0f) * sign * 360.0f) * 0.017453292f;
        d->start[i] = sub_153BD0() * 0.2f;
        d->unkEC[i] = d->size * 0.8f;
        d->p[i].x = (sub_153BD0() - 0.5f) * scale + pos->x;
        d->p[i].y = (sub_153BD0() - 0.5f) * scale + d->start[i] * 2.5f + pos->y;
        d->p[i].z = (sub_153BD0() - 0.5f) * scale + pos->z;
        d->v[i].x = d->p[i].x - pos->x;
        d->v[i].y = sub_153BD0();
        d->v[i].z = d->p[i].z - pos->z;
    }
    if (fx->flags & 0x80000) {
        fx->worldMin.x = pos->x - 0.5f - 1.2f;
        fx->worldMax.x = pos->x + 1.7f;
        fx->worldMin.y = pos->y - 0.5f - 1.2f;
        fx->worldMax.y = pos->y + 1.7f;
        fx->worldMin.z = pos->z - 0.5f - 1.2f;
        fx->worldMax.z = pos->z + 1.7f;
        fx->numRooms = bgFindRooms(0, &fx->worldMin, fx->rooms, 12);
    }
    return fx;
}

/* out = s * v */
#define SCALE_TO(out, s, v) { (out).x = ((s) * (v).x); (out).y = ((s) * (v).y); (out).z = ((s) * (v).z); }

/* NONMATCHING: 2 instructions: one zero that is set at another place; difftest INCOMPLETE (seeds 1, 77, 5303: no difference in the runs that end).
   The 1.0f of the last joint is a guess: the original shows 0.0f and 0.1f for the other two, a factor of 1 leaves no code */
Fx *sub_104F30(Fx **handle, int flags, Vec3 *from, Vec3 *to, int colourA, int colourB, int count, int playerMask)
{
    Fx *fx = fxAlloc(32, 1);
    Bolt *d = fx->data;
    Vec3 v, dir, step;
    float length, scale, reach;
    int i, j;

    fx->flags = flags;
    fx->unk10 = 1.2f;
    fx->handle = handle;
    fx->unk0C = 0.0f;
    fx->subType = -1;
    fx->time = 1;
    fx->pos.x = from->x;
    fx->pos.y = from->y;
    fx->pos.z = from->z;
    fx->playerMask = playerMask;
    d->count = count;
    d->colour[0] = colourA;
    d->colour[1] = colourB;
    d->end.x = to->x;
    d->end.y = to->y;
    d->end.z = to->z;
    v.x = d->end.x - fx->pos.x;
    v.y = d->end.y - fx->pos.y;
    v.z = d->end.z - fx->pos.z;
    length = (float)sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    d->length = length;
    scale = 1.0f / length;
    SCALE_TO(dir, scale, v)
    if (absf(dir.y) >= 0.707f) {
        CROSS_AXIS(&d->side, &dir, 0.0f, 0.0f, 1.0f)
    } else {
        CROSS_AXIS(&d->side, &dir, 0.0f, 1.0f, 0.0f)
    }
    CROSS(&d->up, &d->side, &dir)
    reach = MIN(length, 40.0f);
    SCALE_TO(step, reach, dir)
    for (i = 1; i < d->count; i++) {
        BoltStrand *s = &d->strands[i];

        s->count = sub_1CDAE0() < 3 ? 16 : 8;
        s->speed = (sub_153BD0() * 0.5f) + 0.5f;
        s->angle = (sub_153BD0() * 2.5132742f) + ((float)(i - 1) / (d->count - 1)) * 6.2831855f;
        s->start = sub_153BD0() * 0.3f;
        s->unk1D8 = (sub_153BD0() + 1.0f) * 0.7f;
        s->unk1DC = ((sub_153BD0() * 0.4f) + 0.3f) * 2.0f;
        for (j = 0; j < (sub_1CDAE0() < 3 ? 16 : 8); j++) {
            float f = (float)j / (float)(s->count - 1);

            s->joints[j].pos.x = f * step.x + fx->pos.x;
            s->joints[j].pos.y = f * step.y + fx->pos.y;
            s->joints[j].pos.z = f * step.z + fx->pos.z;
        }
    }
    {
        BoltStrand *s = d->strands;

        s->count = 3;
        s->joints[0].pos.x = v.x * 0.0f + fx->pos.x;
        s->joints[0].pos.y = v.y * 0.0f + fx->pos.y;
        s->joints[0].pos.z = v.z * 0.0f + fx->pos.z;
        s->joints[0].alpha = 5;
        s->joints[1].pos.x = step.x * 0.1f + fx->pos.x;
        s->joints[1].pos.y = step.y * 0.1f + fx->pos.y;
        s->joints[1].pos.z = step.z * 0.1f + fx->pos.z;
        s->joints[1].alpha = BYTE_OF(d->colour[0], 3);
        s->joints[2].pos.x = v.x * 1.0f + fx->pos.x;
        s->joints[2].pos.y = v.y * 1.0f + fx->pos.y;
        s->joints[2].pos.z = v.z * 1.0f + fx->pos.z;
        s->joints[2].alpha = BYTE_OF(d->colour[0], 3);
    }
    return fx;
}

typedef struct { struct { Vec3 pos; float unk0C; } p[100]; Vec3 speed[100]; float spin[1]; } Sparks;

void sub_FFE50(Fx *fx)
{
    if (dword_4E7944) {
        struct { int unk00; Vec3 pos, dir; float speed; } *d = fx->data;
        float dt = (1.0f / dword_4E8CEC) * dword_73BBA8;

        if (fx->unk0C > dt) {
            d->pos.x += d->dir.x * dt * d->speed;
            d->pos.y += d->dir.y * dt * d->speed;
            d->pos.z += d->dir.z * dt * d->speed;
        } else {
            float r = sub_153BD0();

            if (!(fx->playerMask & (fx->playerMask - 1)))
                r *= 0.5f;
            d->pos.x += d->dir.x * r * dt * d->speed;
            d->pos.y += d->dir.y * r * dt * d->speed;
            d->pos.z += d->dir.z * r * dt * d->speed;
        }
    }
}

void sub_102650(Fx *fx)
{
    if (dword_4E7944) {
        FxType *t = &g_fxTypes[fx->subType];
        FxTrail *d = fx->data;
        int n, i, k, prev;
        float head, life;

        if ((t->life > 0.0f && fx->unk0C > t->life) || (fx->coneAngle == 0.0f && !fx->time)) {
            fxFree(fx);
            return;
        }
        n = t->duration;
        life = (float)n / d->rate;
        head = FX_STEP * fx->coneAngle * dword_7AD294 + d->head;
        if (!fx->time && fx->coneAngle != 0.0f)
            head = d->head + 1.0f;
        i = (int)d->head;
        k = (int)head - i;
        if (k > 0) {
            while (k > 1) {
                head -= 1.0f;
                k--;
            }
            if (head >= (float)n)
                head -= (float)n;
            prev = i - 1;
            if (prev < 0)
                prev += n;
            if (fx->time || d->p[prev].x != fx->pos.x || d->p[prev].y != fx->pos.y || d->p[prev].z != fx->pos.z) {
                fx->time++;
                if (fx->time > t->duration)
                    fx->time = t->duration;
                d->p[i].x = fx->pos.x;
                d->p[i].y = fx->pos.y;
                d->p[i].z = fx->pos.z;
                d->time[i] = fx->unk0C;
                i++;
                if (i >= t->duration)
                    i = 0;
                d->head = head;
            }
        } else
            d->head = head;
        if (fx->time > 0) {
            i -= fx->time;
            if (i < 0)
                i += t->duration;
            do {
                int old;

                if (fx->unk0C - d->time[i] >= life) {
                    old = 1;
                    fx->time--;
                } else
                    old = 0;
                i++;
                if (i >= t->duration)
                    i = 0;
                if (!old)
                    break;
            } while (fx->time > 0);
        }
    }
}

/* the box of an effect that moves: grown to hold where it is now */
static __forceinline void fxGrowBox(Fx *fx)
{
    if (!fx->numRooms) {
        fx->worldMin.x = fx->localMin.x + fx->pos.x;
        fx->worldMax.x = fx->localMax.x + fx->pos.x;
        fx->worldMin.y = fx->localMin.y + fx->pos.y;
        fx->worldMax.y = fx->localMax.y + fx->pos.y;
        fx->worldMin.z = fx->localMin.z + fx->pos.z;
        fx->worldMax.z = fx->localMax.z + fx->pos.z;
    } else {
        fx->worldMin.x = MIN(fx->worldMin.x, fx->localMin.x + fx->pos.x);
        fx->worldMax.x = MAX(fx->worldMax.x, fx->localMax.x + fx->pos.x);
        fx->worldMin.y = MIN(fx->worldMin.y, fx->localMin.y + fx->pos.y);
        fx->worldMax.y = MAX(fx->worldMax.y, fx->localMax.y + fx->pos.y);
        fx->worldMin.z = MIN(fx->worldMin.z, fx->localMin.z + fx->pos.z);
        fx->worldMax.z = MAX(fx->worldMax.z, fx->localMax.z + fx->pos.z);
    }
    fx->numRooms = bgFindRooms(0, &fx->worldMin, fx->rooms, 12);
}

void sub_1064B0(Fx *fx)
{
    struct { Vec3 p[250]; float spin[250]; Vec3 speed[250]; float time[250]; float last; int head; int seed; } *d = fx->data;
    FxType *t;
    int n, i;

    if (fx->coneAngle == 0.0f && (!fx->time || fx->unk0C >= d->last + fx->unk10)) {
        fxFree(fx);
        return;
    }
    t = &g_fxTypes[fx->subType];
    if (!fx->time)
        n = 1;
    else
        n = (int)((fx->unk0C - d->last) / (1.0f / (fx->coneAngle * dword_7AD294)));
    for (i = 0; i < n; i++) {
        if (fx->time >= t->duration)
            d->seed = d->seed * 214013 + 2531011;
        d->p[d->head].x = fx->pos.x;
        d->p[d->head].y = fx->pos.y;
        d->p[d->head].z = fx->pos.z;
        d->last = fx->unk0C;
        d->spin[d->head] = RADIANS((sub_153BD0() - 0.5f) * t->spin);
        d->speed[d->head].x = (sub_153BD0() - 0.5f) * t->spread.x + t->speed.x;
        d->speed[d->head].y = (sub_153BD0() - 0.5f) * t->spread.y + t->speed.y + t->gravity;
        d->speed[d->head].z = (sub_153BD0() - 0.5f) * t->spread.z + t->speed.z;
        d->time[d->head] = fx->unk0C;
        fx->time = fx->time + 1 >= t->duration ? t->duration : fx->time + 1;
        d->head++;
        if (d->head >= t->duration)
            d->head = 0;
    }
    if (n && (fx->flags & 0x80000))
        fxGrowBox(fx);
}

void sub_1067E0(Fx *fx)
{
    struct { Vec3 p[100]; float spin[100]; Vec3 speed[100]; float time[100]; float last; } *d;
    FxType *t;
    int i, n = 0;

    d = fx->data;
    if (fx->coneAngle == 0.0f && (!fx->time || fx->unk0C >= d->last + fx->unk10)) {
        fxFree(fx);
        return;
    }
    t = &g_fxTypes[fx->subType];
    if (!fx->time)
        n = 1;
    else if (fx->time < t->duration)
        n = (int)((fx->unk0C - d->last) / (1.0f / (fx->coneAngle * dword_7AD294)));
    for (i = 0; i < n; i++) {
        if (fx->time >= t->duration)
            break;
        d->p[fx->time].x = fx->pos.x;
        d->p[fx->time].y = fx->pos.y;
        d->p[fx->time].z = fx->pos.z;
        d->last = fx->unk0C;
        d->spin[fx->time] = RADIANS((sub_153BD0() - 0.5f) * t->spin);
        d->speed[fx->time].x = (sub_153BD0() - 0.5f) * t->spread.x + t->speed.x;
        d->speed[fx->time].y = (sub_153BD0() - 0.5f) * t->spread.y + t->speed.y + t->gravity;
        d->speed[fx->time].z = (sub_153BD0() - 0.5f) * t->spread.z + t->speed.z;
        d->time[fx->time] = fx->unk0C;
        fx->time++;
    }
    if (n && (fx->flags & 0x80000))
        fxGrowBox(fx);
}

void sub_106AD0(Fx *fx)
{
    Sparks *d = fx->data;
    FxType *t = &g_fxTypes[fx->subType];
    float dt = (1.0f / dword_4E8CEC) * dword_73BBA8;
    int i;

    for (i = 0; i < fx->time; i++) {
        d->speed[i].y += t->gravity * dt;
        d->p[i].pos.x += dt * d->speed[i].x;
        d->p[i].pos.y += d->speed[i].y * dt;
        d->p[i].pos.z += d->speed[i].z * dt;
        if ((fx->flags & 0x20000) && fx->unk2C > d->p[i].pos.y && dword_4E7944 >= 1) {
            d->p[i].pos.y = fx->unk2C;
            d->speed[i].y = 0.0f - t->bounce * d->speed[i].y;
            d->speed[i].x = t->friction * d->speed[i].x;
            d->speed[i].z = d->speed[i].z * t->friction;
        }
    }
}

void sub_1070E0(Fx *fx)
{
    Streaks *d = fx->data;
    FxType *t = &g_fxTypes[fx->subType];
    float dt = (1.0f / dword_4E8CEC) * dword_73BBA8;
    int i;

    for (i = 0; i < fx->time; i++) {
        d->speed[i].y += t->gravity * dt;
        d->p[i].a.x += dt * d->speed[i].x;
        d->p[i].a.y += d->speed[i].y * dt;
        d->p[i].a.z += dt * d->speed[i].z;
        d->p[i].b.x = t->unk1C * d->speed[i].x + d->p[i].a.x;
        d->p[i].b.y = d->speed[i].y * t->unk1C + d->p[i].a.y;
        d->p[i].b.z = t->unk1C * d->speed[i].z + d->p[i].a.z;
    }
    if (fx->flags & 0x20000) {
        for (i = 0; i < fx->time; i++) {
            if (fx->unk2C > d->p[i].a.y && dword_4E7944 >= 1) {
                d->p[i].a.y = fx->unk2C;
                d->speed[i].y = 0.0f - t->bounce * d->speed[i].y;
                d->speed[i].x = t->friction * d->speed[i].x;
                d->speed[i].z = t->friction * d->speed[i].z;
            }
        }
    }
}

void sub_107240(Fx *fx)
{
    FxStreakSpray *d = fx->data;
    float dt = (1.0f / dword_4E8CEC) * dword_73BBA8;
    FxType *t = &g_fxTypes[fx->subType];
    int n = (int)d->head;
    int last = n - 1;
    int i;

    if (last < 0)
        last += t->duration;
    if (fx->coneAngle == 0.0f && (!fx->time || fx->unk0C >= d->time[last] + fx->unk10)) {
        fxFree(fx);
        return;
    }
    d->head = fx->coneAngle * dword_7AD294 * dt + d->head;
    if ((int)d->head > fx->time)
        fx->time = (int)d->head;
    while ((int)d->head >= t->duration) {
        fx->time = t->duration;
        d->head -= (float)t->duration;
    }
    while (n != (int)d->head) {
        d->p[n].a.x = fx->pos.x;
        d->p[n].a.y = fx->pos.y;
        d->p[n].a.z = fx->pos.z;
        d->speed[n].x = (sub_153BD0() + fx->unk54.x - 0.5f) * t->spread.x + t->speed.x;
        d->speed[n].y = (sub_153BD0() + fx->unk54.y - 0.5f) * t->spread.y + t->speed.y;
        d->speed[n].z = (sub_153BD0() + fx->unk54.z - 0.5f) * t->spread.z + t->speed.z;
        d->time[n] = fx->unk0C;
        n++;
        if (n >= t->duration)
            n = 0;
    }
    for (i = 0; i < fx->time; i++) {
        d->speed[i].y += dt * t->gravity;
        d->p[i].a.x += d->speed[i].x * dt;
        d->p[i].a.y += d->speed[i].y * dt;
        d->p[i].a.z += d->speed[i].z * dt;
        d->p[i].b.x = d->speed[i].x * t->unk1C + d->p[i].a.x;
        d->p[i].b.y = d->speed[i].y * t->unk1C + d->p[i].a.y;
        d->p[i].b.z = d->speed[i].z * t->unk1C + d->p[i].a.z;
    }
    if (fx->flags & 0x20000) {
        for (i = 0; i < fx->time; i++) {
            if (fx->unk2C > d->p[i].a.y && dword_4E7944 >= 1) {
                d->p[i].a.y = fx->unk2C;
                d->speed[i].y = 0.0f - t->bounce * d->speed[i].y;
                d->speed[i].x = t->friction * d->speed[i].x;
                d->speed[i].z = t->friction * d->speed[i].z;
            }
        }
    }
}

static __inline void add(Vec3 *out, Vec3 *a, Vec3 *b)
{
    out->x = a->x + b->x;
    out->y = a->y + b->y;
    out->z = a->z + b->z;
}

void sub_1078A0(Fx *fx)
{
    FxRing *d = fx->data;
    FxType *t = &g_fxTypes[fx->subType];
    float dt = (1.0f / dword_4E8CEC) * dword_73BBA8;
    Vec3 v, to;

    d->unk124 += d->unk128 * dt;
    d->size.x *= dword_73BBA8 * t->growth + 1.0f;
    d->size.y *= dword_73BBA8 * t->growthY + 1.0f;
    d->size.z *= dword_73BBA8 * t->growth + 1.0f;
    v.x = fx->colour.x * dt;
    v.y = fx->colour.y * dt;
    v.z = fx->colour.z * dt;
    to.x = fx->pos.x + v.x;
    to.y = fx->pos.y + v.y;
    to.z = fx->pos.z + v.z;
    v.x = to.x;
    v.y = to.y;
    v.z = to.z;
    fx->pos.x = v.x;
    fx->pos.y = v.y;
    fx->pos.z = v.z;
    v.x -= d->pos.x;
    v.y -= d->pos.y;
    v.z -= d->pos.z;
    if (v.x * v.x + v.y * v.y + v.z * v.z > 0.01f || absf(t->growth) > 0.0f || absf(t->growthY) > 0.0f) {
        v.x = d->size.x * MAX(1.0f, t->unk34);
        v.y = d->size.y * MAX(1.0f, t->unk34);
        v.z = d->size.z * MAX(1.0f, t->unk34);
        matTransformPoint(d, &v);
        fx->localMin.x = 0.0f - v.x;
        fx->localMin.y = 0.0f - v.y;
        fx->localMin.z = 0.0f - v.z;
        fx->localMax.x = v.x;
        fx->localMax.y = v.y;
        fx->localMax.z = v.z;
        fx->worldMin.x = fx->pos.x + fx->localMin.x;
        fx->worldMin.y = fx->pos.y + fx->localMin.y;
        fx->worldMin.z = fx->pos.z + fx->localMin.z;
        fx->worldMax.x = fx->pos.x + fx->localMax.x;
        fx->worldMax.y = fx->pos.y + fx->localMax.y;
        fx->worldMax.z = fx->pos.z + fx->localMax.z;
    }
}

static __inline float turnCos(float angle)
{
    angle *= 325.94931f;
    return dword_7A38A0[((int)(angle + 0.5f) + 512) & 0x7FF];
}

static __inline float turnSin(float angle)
{
    angle *= 325.94931f;
    return dword_7A38A0[(int)(angle + 0.5f) & 0x7FF];
}

void sub_1053D0(Fx *fx)
{
    Bolt *d = fx->data;
    unsigned int alpha = BYTE_OF(d->colour[1], 3);
    int i, j;

    for (i = 1; i < d->count; i++) {
        BoltStrand *s = &d->strands[i];

        s->cosine = turnCos(s->angle);
        s->sine = turnSin(s->angle);
        for (j = 0; j < s->count; j++) {
            BoltJoint *p = &s->joints[j];
            float age = (fx->unk0C - s->start) * 1.4285715f;
            float t = MAX(0.0f, MIN(1.0f, age));
            float wave = sine(((mathSqrt(t) * s->unk1D8 - (1.0f - (float)j / (s->count - 1)) * s->unk1DC) * 3.1415927f));
            float push = s->speed * MAX(0.0f, t * 1.3f + wave);

            p->pos.x += (d->side.x * s->cosine + d->up.x * s->sine) * dword_73BBA8 * push * 0.04f;
            p->pos.y += (d->side.y * s->cosine + d->up.y * s->sine) * dword_73BBA8 * push * 0.04f;
            p->pos.z += (d->side.z * s->cosine + d->up.z * s->sine) * dword_73BBA8 * push * 0.04f;
            if (j == 0)
                p->alpha = 0;
            else if (j == 1)
                p->alpha = alpha >> 1;
            else
                p->alpha = alpha;
        }
    }
}

typedef struct {            /* data of type 21: up to 80 pieces of a broken pane */
    Mtx   m[80];
    struct { Vec3 pos; float unk0C; } p[80][4];         /* 1400 */
    struct { float u, v; float w, q; } uv[80][4];     /* 2800 */
    struct { float u, v; float w, q; } uv2[80][4];    /* 3C00 */
    unsigned int colour[80][4];     /* 5000 */
    Vec3  speed[80];                /* 5500 */
    Vec3  rot[80];                  /* 58C0 */
    Vec3  spin[80];                 /* 5C80 */
    float time[80];                 /* 6040 */
    float fadeStart;                /* 6180 */
    int   texture2;                 /* 6184 -1: none */
    int   texture;                  /* 6188 */
    int   blend;                    /* 618C */
    int   count;                    /* 6190 */
    int   unk6194;                  /* 6194 blend is 1 */
    int   flags;                    /* 6198 BrokenPane.flags */
} Shatter;

/* what is left of a speed after this frame. The macro is a guess: with the expression written out, the factors of four products in sub_107500 stand the other way round (10 instructions) */
#define DRAG(amount) (1.0f - dword_73BBA8 * (amount))

/* pieces that fly about, turn and fade out (type 21) */
void sub_107500(Fx *fx)
{
    Shatter *d = fx->data;
    float dt = dword_73BBA8 / (float)dword_4E8CEC;
    float drag, scale;
    int i;

    if (!dword_4E7944)
        return;
    if (d->fadeStart < 0.001f && (fx->unk0C > 0.5f || !(fx->flags & 0x20000))) {
        if (g_fxCounts[21] > 1) {
            d->fadeStart = 0.6f;
            fx->unk10 = 1.0f;
        }
        if (fx->unk0C >= 1.7f)
            d->fadeStart = 1.7f;
    }
    scale = 1.0f / (fx->unk10 - d->fadeStart);
    if (dword_74CF64)
        drag = DRAG(0.07f);
    else
        drag = DRAG(0.06f);
    for (i = 0; i < d->count; i++) {
        float x = d->speed[i].x * dt + d->m[i].m[3][0];
        float y = d->speed[i].y * dt + d->m[i].m[3][1];
        float z = d->speed[i].z * dt + d->m[i].m[3][2];

        d->time[i] += dt;
        if (d->time[i] > 0.0f) {
            float fade;
            unsigned int alpha;

            d->speed[i].x *= drag;
            d->speed[i].y -= dt * 7.5f;
            d->speed[i].z *= drag;
            if ((fx->flags & 0x20000) && fx->unk2C > y) {
                y = fx->unk2C;
                d->speed[i].x *= 0.65f;
                d->speed[i].y *= -0.35f;
                d->speed[i].z *= 0.65f;
                d->spin[i].x *= 0.65f;
                d->spin[i].y *= -0.35f;
                d->spin[i].z *= 0.65f;
            }
            sub_151790(&d->m[i], x, y, z, d->rot[i].x, d->rot[i].y, d->rot[i].z);
            d->rot[i].x += d->spin[i].x * dt;
            d->rot[i].y += d->spin[i].y * dt;
            d->rot[i].z += d->spin[i].z * dt;
            fade = 1.0f;
            if (d->time[i] > d->fadeStart && d->fadeStart > 0.001f) {
                fade = 1.0f - (d->time[i] - d->fadeStart) * scale;
                if (fade < 0.0f)
                    fade = 0.0f;
            }
            alpha = (unsigned int)(fade * 127.0f) << 24;
            d->colour[i][0] &= 0xFFFFFF;
            d->colour[i][1] &= 0xFFFFFF;
            d->colour[i][2] &= 0xFFFFFF;
            d->colour[i][3] &= 0xFFFFFF;
            d->colour[i][0] |= alpha;
            d->colour[i][1] |= alpha;
            d->colour[i][2] |= alpha;
            d->colour[i][3] |= alpha;
        }
    }
}

#define TEXCOORD(corner, k) (corner)->uv[k]

/* one corner of a piece on the pane, x and y from 0 to 1 along the two edges */
#define PANE_AXIS(k, s, t) \
    (((t) * b->up.k + (s) * b->side.k + c0->pos.k) - (((c1->pos.k + b->up.k) - c3->pos.k) * (s) + ((c2->pos.k + b->side.k) - c3->pos.k) * (t)))
#define PANE_POINT(out, s, t) \
    (out).x = PANE_AXIS(x, s, t); (out).y = PANE_AXIS(y, s, t); (out).z = PANE_AXIS(z, s, t)
#define PANE_TEX(p, k) \
    ((TEXCOORD(c0, k) * (1.0f - (p)[0]) + TEXCOORD(c1, k) * (p)[0]) * (1.0f - (p)[1]) + (TEXCOORD(c2, k) * (1.0f - (p)[0]) + TEXCOORD(c3, k) * (p)[0]) * (p)[1])

/* NONMATCHING: 322 of 953 instructions besides registers and slots, the frame is the original's: the first loads, and the sums for the four places, which the original
   starts from the growth where ours starts from the point; difftest with 200 runs: seeds 1 and 5303 SAME (360 runs each), 77 2 of 360 different; with --runs 70, seed 1: 1 of 126.
   Every differing word of these 3 runs is a NaN on both sides, another one of two. With many NaNs (--nans, seed 1) 275 of 360 runs differ: operands exchanged */
/* piece n of a broken pane: its four corners (two may be equal), and how it flies off */
void sub_1028E0(Shatter *d, int n, BrokenPane *b, Fx *fx, float *p0, float *p1, float *p2, float *p3, int last)
{
    PaneVertex *c0 = b->corner[0];
    PaneVertex *c1 = b->corner[1];
    PaneVertex *c2 = b->corner[2];
    PaneVertex *c3 = b->corner[3];
    float *out = (float *)d->p[n];
    float x = (p0[0] + p1[0] + p2[0]) * 0.33333334f;
    float y = ((p0[1] + p2[1]) + p1[1]) * 0.33333334f;
    float growX = b->away[0] * 0.01f;
    float growY = b->away[1] * 0.01f;
    float q0[2], q1[2], q2[2], q3[2];
    Vec3 centre, w0, w1, w2, w3, dir;
    float dx, dy, dist, power, still, spinX, spinY;

    q0[0] = p0[0] + growX;
    q0[1] = p0[1] + growY;
    q1[0] = p1[0] + growX;
    q1[1] = p1[1] + growY;
    q2[0] = p2[0] + growX;
    q2[1] = p2[1] + growY;
    q3[0] = p3[0] + growX;
    q3[1] = p3[1] + growY;
    PANE_POINT(centre, x, y);
    sub_153550(&d->m[n], centre.x, centre.y, centre.z);
    PANE_POINT(w0, q0[0], q0[1]);
    PANE_POINT(w1, q1[0], q1[1]);
    PANE_POINT(w2, q2[0], q2[1]);
    PANE_POINT(w3, q3[0], q3[1]);
    *out++ = w0.x - centre.x;
    *out++ = w0.y - centre.y;
    *out++ = w0.z - centre.z;
    *(int *)out = 0x8000;
    out++;
    *out++ = w1.x - centre.x;
    *out++ = w1.y - centre.y;
    *out++ = w1.z - centre.z;
    *(int *)out = 0x8000;
    out++;
    *out++ = w2.x - centre.x;
    *out++ = w2.y - centre.y;
    *out++ = w2.z - centre.z;
    *(int *)out = 0;
    out++;
    *out++ = w3.x - centre.x;
    *out++ = w3.y - centre.y;
    *out++ = w3.z - centre.z;
    *(int *)out = 0;
    out++;
    if (d->blend) {
        d->uv[n][0].u = PANE_TEX(p0, 0);
        d->uv[n][0].v = PANE_TEX(p0, 1);
        d->uv[n][0].w = PANE_TEX(p0, 2);
        d->uv[n][0].q = 1.0f;
        d->uv[n][1].u = PANE_TEX(p1, 0);
        d->uv[n][1].v = PANE_TEX(p1, 1);
        d->uv[n][1].w = PANE_TEX(p1, 2);
        d->uv[n][1].q = 1.0f;
        d->uv[n][2].u = PANE_TEX(p2, 0);
        d->uv[n][2].v = PANE_TEX(p2, 1);
        d->uv[n][2].w = PANE_TEX(p2, 2);
        d->uv[n][2].q = 1.0f;
        d->uv[n][3].u = PANE_TEX(p3, 0);
        d->uv[n][3].v = PANE_TEX(p3, 1);
        d->uv[n][3].w = PANE_TEX(p3, 2);
        d->uv[n][3].q = 1.0f;
    } else {
        float upU = (TEXCOORD(c2, 0) - TEXCOORD(c0, 0));
        float upV = TEXCOORD(c2, 1) - TEXCOORD(c0, 1);
        float sideU = TEXCOORD(c1, 0) - TEXCOORD(c0, 0);
        float sideV = TEXCOORD(c1, 1) - TEXCOORD(c0, 1);

        d->uv[n][0].u = (p0[1] * upU) + (p0[0] * sideU) + TEXCOORD(c0, 0);
        d->uv[n][0].v = (p0[1] * upV) + (p0[0] * sideV) + TEXCOORD(c0, 1);
        d->uv[n][0].w = 1.0f;
        d->uv[n][0].q = 1.0f;
        d->uv[n][1].u = (p1[1] * upU) + (p1[0] * sideU) + TEXCOORD(c0, 0);
        d->uv[n][1].v = (p1[1] * upV) + (p1[0] * sideV) + TEXCOORD(c0, 1);
        d->uv[n][1].w = 1.0f;
        d->uv[n][1].q = 1.0f;
        d->uv[n][2].u = (p2[1] * upU) + (p2[0] * sideU) + TEXCOORD(c0, 0);
        d->uv[n][2].v = (p2[1] * upV) + (p2[0] * sideV) + TEXCOORD(c0, 1);
        d->uv[n][2].w = 1.0f;
        d->uv[n][2].q = 1.0f;
        d->uv[n][3].u = (p3[1] * upU) + (p3[0] * sideU) + TEXCOORD(c0, 0);
        d->uv[n][3].v = (p3[1] * upV) + (p3[0] * sideV) + TEXCOORD(c0, 1);
        d->uv[n][3].w = 1.0f;
        d->uv[n][3].q = 1.0f;
    }
    if (d->texture2 != -1) {
        Shard *s = b->shards[0];

        d->uv2[n][0].u = p0[0] * s->unk24 + s->unk1C;
        d->uv2[n][0].v = p0[1] * s->unk28 + s->unk20;
        d->uv2[n][0].w = 1.0f;
        d->uv2[n][0].q = 1.0f;
        d->uv2[n][1].u = p1[0] * s->unk24 + s->unk1C;
        d->uv2[n][1].v = p1[1] * s->unk28 + s->unk20;
        d->uv2[n][1].w = 1.0f;
        d->uv2[n][1].q = 1.0f;
        d->uv2[n][2].u = p2[0] * s->unk24 + s->unk1C;
        d->uv2[n][2].v = p2[1] * s->unk28 + s->unk20;
        d->uv2[n][2].w = 1.0f;
        d->uv2[n][2].q = 1.0f;
        d->uv2[n][3].u = p3[0] * s->unk24 + s->unk1C;
        d->uv2[n][3].v = p3[1] * s->unk28 + s->unk20;
        d->uv2[n][3].w = 1.0f;
        d->uv2[n][3].q = 1.0f;
    }
    dir.x = centre.x - fx->pos.x;
    dir.y = centre.y - fx->pos.y;
    dir.z = centre.z - fx->pos.z;
    dx = x - b->hole[0];
    dy = y - b->hole[1];
    dist = (float)(sqrt(dy * dy + dx * dx) / sqrt(2.0));
    power = (1.0f - dist) * (1.0f - dist) * (1.0f - dist);
    d->speed[n].x = b->vel.x * (power * 14.0f);
    d->speed[n].y = b->vel.y * (power * 14.0f);
    d->speed[n].z = b->vel.z * (power * 14.0f);
    if (!last) {
        float length = dir.x * dir.x + dir.y * dir.y + dir.z * dir.z;
        Vec3 v;

        if (length > 0.0000001f) {
            float inv = divSqrt(1.0f, length);

            dir.x = inv * dir.x;
            dir.y = inv * dir.y;
            dir.z = inv * dir.z;
        }
        v.x = (sub_153BD0() * b->force * 2.0f) * dir.x;
        v.y = (sub_153BD0() * b->force * 2.0f) * dir.y;
        v.z = (sub_153BD0() * b->force * 2.0f) * dir.z;
        d->speed[n].x = v.x + d->speed[n].x;
        d->speed[n].y = v.y + d->speed[n].y;
        d->speed[n].z = v.z + d->speed[n].z;
    }
    still = 1.0f - MIN(b->force * 3.0f, 1.0f);
    d->time[n] = 0.0f - still * dist;
    d->rot[n].x = 0.0f;
    d->rot[n].y = 0.0f;
    d->rot[n].z = 0.0f;
    spinX = 1.0f - dx;
    if (dx < 0.0f)
        spinX = -1.0f - dx;
    spinY = 1.0f - dy;
    if (dy < 0.0f)
        spinY = -1.0f - dy;
    spinX = (sub_153BD0() * 0.25f + 0.75f) * spinX * power * 18.0f;
    spinY = (sub_153BD0() * 0.25f + 0.75f) * spinY * power * 18.0f;
    d->spin[n].x = (b->vel.y + b->vel.z) * spinY;
    d->spin[n].y = (b->vel.x + b->vel.z) * spinX;
    d->spin[n].z = spinY * b->vel.x + spinX * b->vel.y;
    if (last && !(b->flags & 0x200) && !(localRand() & 7)) {
        d->time[n] = -(sub_153BD0() * 0.2f + 0.5f);
        d->speed[n].x = 0.0f;
        d->speed[n].y = 0.0f;
        d->speed[n].z = 0.0f;
        d->rot[n].x = 0.0f;
        d->rot[n].y = 0.0f;
        d->rot[n].z = 0.0f;
        d->spin[n].x = 0.0f;
        d->spin[n].y = 0.0f;
        d->spin[n].z = 0.0f;
    }
}

#define SQUARE(x) ((x) * (x))
#define FROM_TO(out, a, b) { (out).x = ((b).x - (a).x); (out).y = ((b).y - (a).y); (out).z = ((b).z - (a).z); }
#define HALFWAY(a, b) (((b) - (a)) * 0.5f + (a))
#define LENGTH_2D(x, y) ((float)sqrt(SQUARE(x) + SQUARE(y)))

/* least to least + 0.05 */
static __forceinline float randomFrom(float least)
{
    float x = sub_153BD0();

    x *= 0.05f;
    return x + least;
}

/* the direction of (x, y), of length 1 */
static __forceinline void setDirection(float *out, float x, float y)
{
    float length = LENGTH_2D(x, y);

    out[0] = x;
    out[1] = y;
    out[0] *= 1.0f / length;
    out[1] *= 1.0f / length;
}

/* NONMATCHING: 10 of 867 instructions: the two factors of one product of fx->pos.x exchanged (103B53), and from 1040D1 to 104114 the place of the product and the sum of r5
   among the loads of x and y; difftest INCOMPLETE (seeds 1, 77, 5303: instruction limit, 5% of the code run, no run differs); 100 runs on made-up records, 98% of the code
   executed: none different */
/* the pieces of a pane that breaks: five rings of 16 around the hole */
Fx *sub_103A00(Fx **handle, BrokenPane *b)
{
    Fx *fx = fxAlloc(21, 1);
    Shatter *d = fx->data;
    PaneVertex *c0 = b->corner[0];
    PaneVertex *c1 = b->corner[1];
    PaneVertex *c2 = b->corner[2];
    PaneVertex *c3 = b->corner[3];
    float edge[16][2], from[16][2];
    int i, colour;

    fx->handle = handle;
    fx->flags = 0x80000;
    fx->unk0C = 0.0f;
    fx->brightness = 0.0f;
    fx->subType = -1;
    fx->time = 0;
    fx->unk2C = b->groundY;
    if (b->flags & 1) {
        fx->flags = 0xA0000;
        fx->unk10 = 2.7f;
    } else
        fx->unk10 = 1.7f;
    if (!d) {
        fxFree(fx);
        return 0;
    }
    d->flags = b->flags;
    d->texture = b->texture;
    d->blend = b->unk10;
    d->texture2 = -1;
    d->fadeStart = 0.0f;
    if (b->numShards)
        d->texture2 = texGetId(*b->shards[0]->texture);
    switch (d->blend) {
    case 1:
        d->unk6194 = 1;
        break;
    default:
        d->unk6194 = 0;
        break;
    }
    FROM_TO(b->side, c0->pos, c1->pos)
    FROM_TO(b->up, c0->pos, c2->pos)
    fx->pos.x = (b->hole[1] * b->up.x) + b->side.x * b->hole[0] + c0->pos.x;
    fx->pos.y = (b->hole[1] * b->up.y) + b->side.y * b->hole[0] + c0->pos.y;
    fx->pos.z = (b->hole[1] * b->up.z) + b->side.z * b->hole[0] + c0->pos.z;
    d->count = 80;

    edge[0][0] = (sub_153BD0() - 0.5f) * 0.1f + b->hole[0];
    if (edge[0][0] <= 0.0f || edge[0][0] >= 1.0f)
        edge[0][0] = b->hole[0];
    edge[0][1] = 0.0f;
    edge[2][0] = 1.0f;
    edge[2][1] = 0.0f;
    edge[4][0] = 1.0f;
    edge[4][1] = (sub_153BD0() - 0.5f) * 0.1f + b->hole[1];
    if (edge[4][1] <= 0.0f || edge[4][1] >= 1.0f)
        edge[4][1] = b->hole[1];
    edge[6][0] = 1.0f;
    edge[6][1] = 1.0f;
    edge[8][0] = (sub_153BD0() - 0.5f) * 0.1f + b->hole[0];
    if (edge[8][0] <= 0.0f || edge[8][0] >= 1.0f)
        edge[8][0] = b->hole[0];
    edge[8][1] = 1.0f;
    edge[10][0] = 0.0f;
    edge[10][1] = 1.0f;
    edge[12][0] = 0.0f;
    edge[12][1] = (sub_153BD0() - 0.5f) * 0.1f + b->hole[1];
    if (edge[12][1] <= 0.0f || edge[12][1] >= 1.0f)
        edge[12][1] = b->hole[1];
    edge[14][0] = 0.0f;
    edge[14][1] = 0.0f;
    for (i = 1; i < 16; i += 2) {
        int k = (i + 1) % 16;

        edge[i][0] = (edge[k][0] - edge[i - 1][0]) * 0.5f + edge[i - 1][0];
        edge[i][1] = (edge[k][1] - edge[i - 1][1]) * 0.5f + edge[i - 1][1];
    }
    for (i = 0; i < 16; i++) {
        from[i][0] = edge[i][0] - b->hole[0];
        from[i][1] = edge[i][1] - b->hole[1];
    }
    for (i = 0; i < 16; i++) {
        int k = (i + 1) % 16;
        float angle0 = (float)atan2(from[i][1], from[i][0]);
        float angle1 = (float)atan2(from[k][1], from[k][0]);
        float cos0 = turnCos(angle0);
        float sin0 = turnSin(angle0);
        float cos1 = turnCos(angle1);
        float sin1 = turnSin(angle1);
        float r0 = randomFrom(0.2f);
        float r1 = randomFrom(0.3f);
        float r2 = randomFrom(0.5f);
        float r3 = randomFrom(r2);
        float r4 = randomFrom(0.7f);
        float r5 = randomFrom(0.85f);
        float x = HALFWAY(from[i][0], from[k][0]);
        float y = HALFWAY(from[i][1], from[k][1]);
        float p0[2], p1[2], p2[2], p3[2];

        setDirection(b->away, x, y);
        if (cos0 < 0.0f)
            cos0 = 0.0f - cos0;
        if (sin0 < 0.0f)
            sin0 = 0.0f - sin0;
        if (cos1 < 0.0f)
            cos1 = 0.0f - cos1;
        if (sin1 < 0.0f)
            sin1 = 0.0f - sin1;
        p0[0] = b->hole[0];
        p0[1] = b->hole[1];
        p1[0] = from[i][0] * r0 * cos0 + b->hole[0];
        p1[1] = ((r0 * sin0) * from[i][1]) + b->hole[1];
        p2[0] = from[k][0] * r1 * cos1 + b->hole[0];
        p2[1] = from[k][1] * r1 * sin1 + b->hole[1];
        sub_1028E0(d, i * 5, b, fx, p0, p1, p2, p2, 0);
        p0[0] = from[i][0] * r2 * cos0 + b->hole[0];
        p0[1] = ((r2 * sin0) * from[i][1]) + b->hole[1];
        p3[0] = from[k][0] * r3 * cos1 + b->hole[0];
        p3[1] = from[k][1] * r3 * sin1 + b->hole[1];
        sub_1028E0(d, i * 5 + 1, b, fx, p1, p0, p2, p3, 0);
        p1[0] = from[i][0] * r4 * cos0 + b->hole[0];
        p1[1] = ((r4 * sin0) * from[i][1]) + b->hole[1];
        p2[0] = from[k][0] * r4 * cos1 + b->hole[0];
        p2[1] = from[k][1] * r4 * sin1 + b->hole[1];
        sub_1028E0(d, i * 5 + 2, b, fx, p1, p0, p2, p3, 0);
        p0[0] = from[i][0] * r5 * cos0 + b->hole[0];
        p0[1] = ((r5 * sin0) * from[i][1]) + b->hole[1];
        p3[0] = from[k][0] * r5 * cos1 + b->hole[0];
        p3[1] = from[k][1] * r5 * sin1 + b->hole[1];
        sub_1028E0(d, i * 5 + 3, b, fx, p1, p0, p2, p3, 0);
        p1[0] = from[i][0] + b->hole[0];
        p1[1] = b->hole[1] + from[i][1];
        p2[0] = from[k][0] + b->hole[0];
        p2[1] = b->hole[1] + from[k][1];
        sub_1028E0(d, i * 5 + 4, b, fx, p1, p0, p2, p3, 1);
    }
    colour = b->corner[0]->unk18;
    for (i = 0; i < 80; i++) {
        d->colour[i][0] = colour;
        d->colour[i][1] = colour;
        d->colour[i][2] = colour;
        d->colour[i][3] = colour;
    }
    fx->worldMin.x = MIN(c0->pos.x, MIN(c1->pos.x, MIN(c2->pos.x, c3->pos.x))) - 3.0f;
    fx->worldMax.x = MAX(c0->pos.x, MAX(c1->pos.x, MAX(c2->pos.x, c3->pos.x))) + 3.0f;
    fx->worldMin.y = MIN(c0->pos.y, MIN(c1->pos.y, MIN(c2->pos.y, c3->pos.y))) - 6.0f;
    fx->worldMax.y = MAX(c0->pos.y, MAX(c1->pos.y, MAX(c2->pos.y, c3->pos.y))) + 3.0f;
    fx->worldMin.z = MIN(c0->pos.z, MIN(c1->pos.z, MIN(c2->pos.z, c3->pos.z))) - 3.0f;
    fx->worldMax.z = MAX(c0->pos.z, MAX(c1->pos.z, MAX(c2->pos.z, c3->pos.z))) + 3.0f;
    fx->numRooms = bgFindRooms(0, &fx->worldMin, fx->rooms, 12);
    return fx;
}

/* drops that are given off one after the other: the places and speeds stand in a ring */
/* NONMATCHING: registers of the random offset x, z; difftest INCOMPLETE (seeds 1, 77, 5303: no difference in the runs that end), 27 to 36% of the
   code run */
void sub_106BD0(Fx *fx)
{
    FxSpray *d = fx->data;
    float dt = (1.0f / dword_4E8CEC) * dword_73BBA8;
    int n = (int)d->head;
    int last = n - 1;
    FxType *t = &g_fxTypes[fx->subType];
    int i;

    if (last < 0)
        last += t->duration;
    if (fx->coneAngle == 0.0f && (!fx->time || fx->unk0C >= d->time[last] + fx->unk10)) {
        fxFree(fx);
        return;
    }
    d->head = fx->coneAngle * dword_7AD294 * dt + d->head;
    if ((int)d->head > fx->time)
        fx->time = (int)d->head;
    while ((int)d->head >= t->duration) {
        fx->time = t->duration;
        d->head -= (float)t->duration;
    }
    while (n != (int)d->head) {
        Vec3 v;

        v.x = 0.0f;
        v.z = 0.0f;
        if (fx->flags & 0x8000000) {
            v.x = (sub_153BD0() * 2.0f - 0.5f) * t->unk34;
            v.z = (sub_153BD0() * 2.0f - 0.5f) * t->unk34;
        }
        d->p[n].pos.x = fx->pos.x + v.x;
        d->p[n].pos.y = fx->pos.y;
        d->p[n].pos.z = v.z + fx->pos.z;
        d->v[n].speed.x = (sub_153BD0() + fx->unk54.x - 0.5f) * fx->unk48.x + fx->colour.x;
        d->v[n].speed.y = (sub_153BD0() + fx->unk54.y - 0.5f) * fx->unk48.y + fx->colour.y;
        d->v[n].speed.z = (sub_153BD0() + fx->unk54.z - 0.5f) * fx->unk48.z + fx->colour.z;
        d->time[n] = fx->unk0C;
        d->spin[n] = RADIANS((sub_153BD0() - 0.5f) * t->spin);
        n++;
        if (n >= t->duration)
            n = 0;
    }
    for (i = 0; i < fx->time; i++) {
        float age = fx->unk0C - d->time[i];

        if (age >= 0.0f && t->life > age) {
            d->v[i].speed.y += t->gravity * dt;
            d->p[i].pos.x += (d->v[i].speed.x * dt);
            d->p[i].pos.y += (d->v[i].speed.y * dt);
            d->p[i].pos.z += (d->v[i].speed.z * dt);
            if ((fx->flags & 0x20000) && fx->unk2C > d->p[i].pos.y && dword_4E7944 >= 1) {
                d->p[i].pos.y = fx->unk2C;
                d->v[i].speed.y = 0.0f - t->bounce * d->v[i].speed.y;
                d->v[i].speed.x = d->v[i].speed.x * t->friction;
                d->v[i].speed.z = d->v[i].speed.z * t->friction;
            }
            if ((fx->flags & 0x10000000) && fx->unk2C > d->p[i].pos.y && dword_4E7944 >= 1) {
                unsigned int c;
                Vec3 pos;

                c = (((d->colour << 16) | (d->colour & 0xFF00)) << 8) | (((d->colour & 0xFF0000) | 0x1F00) >> 8);
                pos.x = (sub_153BD0() - 0.5f) * 0.3f + d->p[i].pos.x;
                pos.y = fx->unk2C;
                pos.z = (sub_153BD0() - 0.5f) * 0.3f + d->p[i].pos.z;
                sub_126AC0(1, -1, pos.x, pos.y, pos.z, 0.0f, 0.7f, 0.0f, 0.5f, 0.5f, 0.4f, c);
                d->time[i] = 0.0f - fx->unk10;
                if (localRand() % 20 == 0) {
                    unsigned int mark;
                    int big = 0, room;

                    if (fx->subType >= 71 && fx->subType <= 75)
                        mark = 0x1F4F7F9F;
                    else
                        mark = d->colour | 0x2F000000;
                    if (fx->subType == 69 && localRand() % 3 == 0)
                        big = 1;
                    pos.x = (sub_153BD0() - 0.5f) * 0.6f + d->p[i].pos.x;
                    pos.y = fx->unk2C + 0.05f;
                    pos.z = (sub_153BD0() - 0.5f) * 0.6f + d->p[i].pos.z;
                    room = sub_C3C50(&pos, 0.0f, 0.0f);
                    sub_1128C0(texGetId(807), big ? 2 : 1, mark, 0, 0.55f, 1, room, &pos, &d->v[i].speed);
                }
            }
        }
    }
}

#define SWAP_COLOUR(c) (((((c) << 16) | ((c) & 0xFF00)) << 8) | ((((c) >> 16) | ((c) & 0xFF0000)) >> 8))
#define PUT_FLOAT(v) { *g_vtxOut = (v); g_vtxOut++; }
#define PUT_INT(v)   { *(int *)g_vtxOut = (v); g_vtxOut++; }

static __inline void putUv(float *p)
{
    PUT_FLOAT(p[0]);
    PUT_FLOAT(p[1]);
}


/* a sprite that always has the size of the type (types 24 and up, guess) */
void sub_104D60(Fx *fx)
{
    FxType *t = &g_fxTypes[fx->subType];
    int texture = texGetId(t->picture);
    int width = g_texTable->info[texture].width;
    int height = g_texTable->info[texture].height;
    Vec4 v;

    matTransformPoint4(dword_7B0CC0->mtx20C, &fx->pos, &v);
    if (v.x >= 0.0f - v.w && v.x <= v.w && v.y >= 0.0f - v.w && v.y <= v.w && v.z >= 0.0f - v.w && v.z <= v.w) {
        Vec3 a, b, c, d;
        float inv = 1.0f / v.w;
        float scale = dword_7B0CC0->unk268 / v.w;
        float w = t->width * scale;
        float h = t->height * scale;
        Vec3 p;

        v.x *= inv;
        v.y *= inv;
        v.z *= inv;
        p.x = dword_7E71C8->halfWidth * v.x + dword_7E71C8->cx;
        p.y = dword_7E71C8->cy - dword_7E71C8->halfHeight * v.y;
        p.z = v.z;
        c.x = p.x + w;
        c.y = p.y + h;
        c.z = p.z;
        a.x = p.x + w;
        a.y = p.y - h;
        a.z = p.z;
        d.x = p.x - w;
        d.y = p.y + h;
        d.z = p.z;
        b.x = p.x - w;
        b.y = p.y - h;
        b.z = p.z;
        sub_1ED50(texture);
        sub_167B0(width, height, t->colour, &a, &b, &c, &d);
    }
}

/* a sprite at a place in the world, turned by an angle in radians */
void sub_107B60(int texture, Vec3 *pos, float width, float height, float angle, unsigned int colour, int unused)
{
    Vec3 p, a, b, c, d;
    Vec4 v;
    float limit;

    sub_1ED50(texture);
    p.x = pos->x;
    p.y = pos->y;
    p.z = pos->z;
    matTransformPoint4(dword_7B0CC0->mtx20C, &p, &v);
    limit = v.w * 2.0f;
    if (v.x >= 0.0f - limit && v.x <= limit && v.y >= 0.0f - limit && v.y <= limit && v.z >= 0.0f - v.w && v.z <= v.w) {
        int n = (int)(angle * 325.94931f + 0.5f);
        float sine = dword_7A38A0[n & 0x7FF];
        float cosine = dword_7A38A0[(n + 512) & 0x7FF];
        float inv = 1.0f / v.w;
        float w = width, h = height;

        w *= dword_7B0CC0->unk268 * inv;
        h *= dword_7B0CC0->unk268 * inv;
        w = w * dword_7B0CC0->mtx204[0];
        h = h * dword_7B0CC0->mtx204[0];
        w = MIN(w, 250.0f);
        h = MIN(h, 250.0f);
        v.x *= inv;
        v.y *= inv;
        v.z *= inv;
        p.x = dword_7E71C8->halfWidth * v.x + dword_7E71C8->cx;
        p.y = ((float)-dword_7E71C8->halfHeight * v.y) + dword_7E71C8->cy;
        p.z = v.z;
        w *= cosine;
        h *= sine;
        a.x = w + p.x;
        a.y = h + p.y;
        a.z = p.z;
        b.x = h + p.x;
        b.y = p.y - w;
        b.z = p.z;
        c.x = p.x - h;
        c.y = w + p.y;
        c.z = p.z;
        d.x = p.x - w;
        d.y = p.y - h;
        d.z = p.z;
        sub_167B0(g_texTable->info[texture].width, g_texTable->info[texture].height, colour, &a, &b, &c, &d);
    }
}

typedef struct {            /* 36 bytes, the looks of an effect of type 12 */
    int   texture;
    float width;            /* 04 */
    float length;           /* 08 */
    unsigned int colour;    /* 0C red first */
    int   layers;           /* 10 */
    float size;             /* 14 */
    unsigned int colour2;   /* 18 */
    float glowSize;         /* 1C */
    unsigned int glowColour;/* 20 */
} BeamLook;
ASSERT_SIZE(BeamLook, 36);
extern BeamLook dword_4E5E48[];

/* a beam: two crossed ribbons, and two sprites at its start */
void sub_10A2D0(Fx *fx)
{
    struct { int kind; Vec3 dir; float unk10, length; Vec3 side, up; } *d = fx->data;
    int texture = texGetId(dword_4E5E48[d->kind].texture);
    unsigned int colour = SWAP_BYTES(dword_4E5E48[d->kind].colour) & 0xFFFFFF;
    unsigned int alpha = dword_4E5E48[d->kind].colour & 0xFF;
    unsigned int colour2 = dword_4E5E48[d->kind].colour2;
    unsigned int glowColour = dword_4E5E48[d->kind].glowColour;
    float size = dword_4E5E48[d->kind].size;
    float glowSize = dword_4E5E48[d->kind].glowSize;
    int n, i, j;
    Vec3 *dir = &d->dir;

    sub_19650(2);
    sub_19D70(2);
    sub_107B60(texGetId(655), &fx->pos, size, size, 0.0f, SWAP_COLOUR(colour2), 0);
    sub_107B60(texGetId(653), &fx->pos, glowSize, glowSize, sub_153BD0(), SWAP_COLOUR(glowColour), 0);
    if (d->length > 0.0f) {
        for (n = 0; n < dword_4E5E48[d->kind].layers; n++) {
            for (i = 0; i < 2; i++) {
                float angle = fx->unk0C * 360.0f;
                float c, s;
                int a;

                if (i)
                    angle += 90.0f;
                a = (int)((angle * 0.017453292f) * 325.94931f + 0.5f);
                c = ((dword_7A38A0[(a + 512) & 0x7FF] * dword_73BB00) * dword_4E5E48[d->kind].width);
                s = ((dword_7A38A0[a & 0x7FF] * dword_73BB00) * dword_4E5E48[d->kind].width);
                sub_1CD90(2, 146, 0, 8, texture);
                for (j = 0; j < 4; j++) {
                    float t = j == 0 ? 0.0f : j == 1 ? 0.3f : j == 2 ? 0.7f : 1.0f;
                    Vec3 p, a, b;

                    p.x = fx->pos.x - (d->length * dir->x) * t;
                    p.y = fx->pos.y - (d->length * t) * dir->y;
                    p.z = fx->pos.z - (d->length * dir->z) * t;
                    a.x = (d->side.x * c) + (d->up.x * s) + p.x;
                    a.y = (d->side.y * c) + (d->up.y * s) + p.y;
                    a.z = (d->side.z * c) + (d->up.z * s) + p.z;
                    b.x = p.x - d->side.x * c - d->up.x * s;
                    b.y = p.y - d->side.y * c - d->up.y * s;
                    b.z = p.z - d->side.z * c - d->up.z * s;
                    putVec(&a);
                    PUT_INT(colour | (alpha << 24));
                    PUT_FLOAT(t);
                    PUT_FLOAT(0.0f);
                    putVec(&b);
                    PUT_INT(colour | (alpha << 24));
                    PUT_FLOAT(t);
                    PUT_FLOAT(1.0f);
                }
                sub_1D380();
            }
        }
    }
}

/* a beam that shoots forward or is drawn back into its start (type 12) */
static void sub_105750(Fx *fx)
{
    struct { int kind; Vec3 dir; float speed, length; Vec3 side, up, end; int back; } *d = fx->data;
    float dt = (1.0f / dword_4E8CEC) * dword_73BBA8;

    if (!d->back) {
        float step = d->speed * dt;

        fx->pos.x += d->dir.x * step;
        fx->pos.y += d->dir.y * step;
        fx->pos.z += d->dir.z * step;
        d->length += step;
        if (d->length > dword_4E5E48[d->kind].length) {
            d->length = dword_4E5E48[d->kind].length;
            d->end.x = (0.0f - d->length) * d->dir.x + fx->pos.x;
            d->end.y = (0.0f - d->length) * d->dir.y + fx->pos.y;
            d->end.z = (0.0f - d->length) * d->dir.z + fx->pos.z;
        }
    } else {
        d->length -= d->speed * dt;
        d->end.x = (0.0f - d->length) * d->dir.x + fx->pos.x;
        d->end.y = (0.0f - d->length) * d->dir.y + fx->pos.y;
        d->end.z = (0.0f - d->length) * d->dir.z + fx->pos.z;
        if (d->length < 0.0f)
            fxFree(fx);
    }
}

typedef struct {            /* 68 bytes, a kind of effect of type 9 */
    int   texture[2];
    int   glow;             /* 08 a second picture, -1: none (guess) */
    int   filter;           /* 0C for sub_19D70 */
    int   numCorners;       /* 10 3 or 4 */
    int   count;            /* 14 at most 32 */
    float duration;         /* 18 */
    float size;             /* 1C */
    float sizeSpread;       /* 20 */
    float aspect;           /* 24 */
    float spin;             /* 28 */
    float gravity;          /* 2C */
    float speed;            /* 30 */
    float friction;         /* 34 what is left of the speed after touching the ground */
    float bounce;           /* 38 */
    float radius;           /* 3C */
    float unk40;            /* how fast the colour changes to the second one */
} DebrisDef;
ASSERT_SIZE(DebrisDef, 68);
extern DebrisDef unk_4E5F48[];

typedef struct {            /* data of type 9: a cloud of pieces */
    Mtx   m[8];
    struct { Vec3 pos; float unk0C; } p[32];    /* 200 */
    float size[32][2];      /* 400 */
    Vec3  rot[8];           /* 500 */
    Vec3  spin[8];          /* 560 */
    Vec3  speed[32];        /* 5C0 */
    float time[32];         /* 740 */
    int   matrix[32];       /* 7C0 */
    int   texture[32];      /* 840 */
    int   unk8C0, unk8C4;
} Debris;

/* the pieces bounce and turn; spin[i] is changed although there are only 8 of them, so from the ninth piece on it is a speed that changes */
/* NONMATCHING: 23 of 231 instructions, 63 with registers: operand orders, and one register too many in the loop over the pieces; difftest DIFFERENT with seed 77
   (1 of 13 runs that end: one word, a NaN on both sides), INCOMPLETE with 1 and 5303 (31 and 19 runs, none different); 1,000 made-up valid records the same */
static void sub_108780(Fx *fx)
{
    DebrisDef *def = &unk_4E5F48[fx->subType];
    Debris *d = fx->data;
    float dt = (1.0f / dword_4E8CEC) * dword_73BBA8;
    int i;

    if (dword_4E7944) {
        float drag = 1.0f - dword_73BBA8 * 0.02f;

        for (i = 0; i < 8; i++) {
            Vec3 v, step;

            matFromEuler(&d->m[i], d->rot[i].x, d->rot[i].y, d->rot[i].z);
            step.x = d->spin[i].x;
            step.y = d->spin[i].y;
            step.z = d->spin[i].z;
            step.x *= dword_73BBA8;
            step.y *= dword_73BBA8;
            step.z *= dword_73BBA8;
            v.x = d->rot[i].x + step.x;
            v.y = d->rot[i].y + step.y;
            v.z = d->rot[i].z + step.z;
            d->rot[i].x = v.x;
            d->rot[i].y = v.y;
            d->rot[i].z = v.z;
        }
        fx->localMin.x = 3.4028235e38f;
        fx->localMin.y = 3.4028235e38f;
        fx->localMin.z = 3.4028235e38f;
        fx->localMax.x = -3.4028235e38f;
        fx->localMax.y = -3.4028235e38f;
        fx->localMax.z = -3.4028235e38f;
        for (i = 0; i < fx->time; i++) {
            float dist;
            Vec3 v, step;

            d->time[i] = dt + d->time[i];
            d->speed[i].x = d->speed[i].x * drag;
            d->speed[i].y = dt * def->gravity + d->speed[i].y;
            d->speed[i].z = drag * d->speed[i].z;
            dist = d->p[i].pos.x * d->p[i].pos.x + d->p[i].pos.y * d->p[i].pos.y + d->p[i].pos.z * d->p[i].pos.z;
            if (dist < 0.08f) {
                float push = 0.25f / dist;

                step.x = push * d->p[i].pos.x;
                step.y = push * d->p[i].pos.y;
                step.z = push * d->p[i].pos.z;
                step.y = absf(step.y);
                v.x = d->speed[i].x + step.x;
                v.y = d->speed[i].y + step.y;
                v.z = d->speed[i].z + step.z;
                d->speed[i].x = v.x;
                d->speed[i].y = v.y;
                d->speed[i].z = v.z;
            }
            step.x = dt * d->speed[i].x;
            step.y = dt * d->speed[i].y;
            step.z = dt * d->speed[i].z;
            v.x = d->p[i].pos.x + step.x;
            v.y = d->p[i].pos.y + step.y;
            v.z = d->p[i].pos.z + step.z;
            d->p[i].pos.x = v.x;
            d->p[i].pos.y = v.y;
            d->p[i].pos.z = v.z;
            if ((fx->flags & 0x20000) && fx->unk2C > d->p[i].pos.y + fx->pos.y) {
                d->p[i].pos.y = fx->unk2C - fx->pos.y;
                d->speed[i].x *= def->friction;
                d->speed[i].y = 0.0f - def->bounce * d->speed[i].y;
                d->speed[i].z *= def->friction;
                d->spin[i].x *= def->friction;
                d->spin[i].y = 0.0f - def->bounce * d->spin[i].y;
                d->spin[i].z *= def->friction;
            }
            fx->localMin.x = MIN(fx->localMin.x, d->p[i].pos.x);
            fx->localMin.y = MIN(fx->localMin.y, d->p[i].pos.y);
            fx->localMin.z = MIN(fx->localMin.z, d->p[i].pos.z);
            fx->localMax.x = MAX(fx->localMax.x, d->p[i].pos.x);
            fx->localMax.y = MAX(fx->localMax.y, d->p[i].pos.y);
            fx->localMax.z = MAX(fx->localMax.z, d->p[i].pos.z);
        }
        fx->worldMin.x = fx->localMin.x + fx->pos.x;
        fx->worldMin.y = fx->localMin.y + fx->pos.y;
        fx->worldMin.z = fx->localMin.z + fx->pos.z;
        fx->worldMax.x = fx->localMax.x + fx->pos.x;
        fx->worldMax.y = fx->localMax.y + fx->pos.y;
        fx->worldMax.z = fx->localMax.z + fx->pos.z;
    }
}

/* the types whose trail lies flat */
#define FLAT_TRAIL(fx) ((fx)->type == 28 || (fx)->type == 29 || (fx)->type == 39)

void sub_101700(Fx *fx)
{
    if (dword_4E7944) {
        FxType *t = &g_fxTypes[fx->subType];
        FxRibbon *d;
        int i, k, prev;
        float head, life;

        if ((t->life > 0.0f && fx->unk0C > t->life) || (fx->coneAngle == 0.0f && !fx->time)) {
            fxFree(fx);
            return;
        }
        d = fx->data;
        life = (float)t->duration / d->rate;
        head = FX_STEP * fx->coneAngle * dword_7AD294 + d->head;
        if (!fx->time && fx->coneAngle != 0.0f)
            head = d->head + 1.0f;
        k = (int)floor(head);
        i = (int)floor(d->head);
        k -= i;
        if (k > 0) {
            while (k > 1) {
                head -= 1.0f;
                k--;
            }
            if (head >= (float)t->duration)
                head -= (float)t->duration;
            prev = i - 1;
            if (prev < 0)
                prev += t->duration;
            if (fx->time || d->p[prev].x != fx->pos.x || d->p[prev].y != fx->pos.y || d->p[prev].z != fx->pos.z) {
                fx->time++;
                if (fx->time > t->duration)
                    fx->time = t->duration;
                d->p[i].x = fx->pos.x;
                d->p[i].y = fx->pos.y;
                d->p[i].z = fx->pos.z;
                d->time[i] = fx->unk0C;
                if (fx->time > 1) {
                    Vec3 v;
                    float len;

                    v.x = d->p[prev].x - fx->pos.x;
                    v.y = d->p[prev].y - fx->pos.y;
                    v.z = d->p[prev].z - fx->pos.z;
                    len = v.x * v.x + v.y * v.y + v.z * v.z;
                    if (len > 1.1920929e-7f)
                        len = divSqrt(1.0f, len);
                    v.x = len * v.x;
                    if (FLAT_TRAIL(fx))
                        v.y = 0.0f;
                    else
                        v.y = len * v.y;
                    v.z = len * v.z;
                    d->side[i].x = v.y * 0.0f - v.z;
                    d->side[i].y = v.z * 0.0f - v.x * 0.0f;
                    d->side[i].z = v.x - v.y * 0.0f;
                    d->up[i].x = d->side[i].y * v.z - d->side[i].z * v.y;
                    d->up[i].y = d->side[i].z * v.x - d->side[i].x * v.z;
                    d->up[i].z = d->side[i].x * v.y - d->side[i].y * v.x;
                    if (FLAT_TRAIL(fx)) {
                        d->side[i].x = absf(d->side[i].x);
                        d->side[i].y = absf(d->side[i].y);
                        d->side[i].z = absf(d->side[i].z);
                        d->up[i].x = absf(d->up[i].x);
                        d->up[i].y = absf(d->up[i].y);
                        d->up[i].z = absf(d->up[i].z);
                    }
                }
                i++;
                if (i >= t->duration)
                    i = 0;
                d->head = head;
            }
        } else
            d->head = head;
        if (fx->time > 0) {
            i -= fx->time;
            if (i < 0)
                i += t->duration;
            do {
                int old;

                if (fx->unk0C - d->time[i] >= life) {
                    old = 1;
                    fx->time--;
                } else
                    old = 0;
                i++;
                if (i >= t->duration)
                    i = 0;
                if (!old)
                    break;
            } while (fx->time > 0);
        }
    }
}

void sub_111E40(float dt);
void sub_12B5D0(void);
void sub_344A90(void);
void sub_1881E0(void);

#define VIEW_SEES(i, room) ((i) < g_numViews ? g_views[i].roomVisible[room] : 0)

/* the step of the types 22, 23, 25 and 26: nothing. The original's jump table has an entry of its own for them, apart from the default, so something without code
   stands there; that it is an empty function is a guess, and so is the name */
static __inline void fxNoStep(Fx *fx)
{
}

/* every effect: age, which views see it, and the step of its type */
void sub_10A760(void)
{
    float dt;
    int type;

    if ((g_gameFlags & 0x800) && !(dword_7DE45C & 0x2000000) && sub_C6140() && sub_C6140()->unk218 != 27)
        dword_73BBA8 = dword_4E794C * dword_7DE4A4;
    else
        dword_73BBA8 = dword_4E794C;
    dt = FX_STEP;
    sub_111E40(dt);
    sub_12B5D0();
    debugNull();
    sub_344A90();
    sub_1881E0();
    for (type = 0; type < 40; type++) {
        Fx *fx = g_fxLists[type];

        while (fx) {
            Fx *next = fx->next;

            fx->unk0C += dt;
            if (fx->brightness > 0.0f && fx->unk0C >= fx->brightness) {
                fx->unk0C = 0.0f;
                fx->brightness = 0.0f;
            }
            if (fx->brightness == 0.0f && (fx->flags & 0x2000000) && (g_fxLimits[fx->type].expires || (fx->flags & 0x1000000))) {
                float left = fx->unk10 - fx->unk0C;

                if (left > 0.01f) {
                    float cone = fx->coneAngle;

                    cone -= (cone / left) * dt;
                    fx->coneAngle = cone;
                    if (fx->coneAngle < 0.0f)
                        fx->coneAngle = 0.0f;
                    else
                        fx->coneAngle = MIN(fx->coneAngle, 180.0f);
                } else
                    fx->coneAngle = 0.0f;
            }
            if (fx->brightness == 0.0f && fx->unk10 > 0.0f && fx->unk0C >= fx->unk10 && g_fxLimits[fx->type].expires)
                fxFree(fx);
            else if (fx->brightness == 0.0f) {
                FxLight *light = fx->unkCC;
                int i, k;

                if ((fx->flags & 0xC0000) && fx->numRooms > 0) {
                    fx->flags &= 0xFFFF0000;
                    for (k = 0; k < fx->numRooms; k++)
                        for (i = 0; i < g_numViews; i++) {
                            int room = fx->rooms[k];

                            if ((g_views[i].flags & 0x80000000) && (g_views[i].flags & 1) && VIEW_SEES(i, room))
                                fx->flags |= 1 << i;
                        }
                } else
                    fx->flags |= 0xFFFF;
                fx->flags |= 0x10000;
                for (; light; light = light->next) {
                    if ((light->flags & 0x80000) && light->numRooms > 0) {
                        light->flags &= 0xFFFF0000;
                        for (k = 0; k < light->numRooms; k++)
                            for (i = 0; i < g_numViews; i++) {
                                int room = light->rooms[k];

                                if ((g_views[i].flags & 0x80000000) && (g_views[i].flags & 1) && VIEW_SEES(i, room))
                                    light->flags |= 1 << i;
                            }
                    } else
                        light->flags |= 0xFFFF;
                    light->flags |= 0x10000;
                }
                if (!(fx->flags & 0x40000) || (fx->flags & 0xFFFF)) {
                    switch (fx->type) {
                    case 27:
                        if ((fx->unk0C > dt || !(fx->playerMask & (fx->playerMask - 1))) && dword_4E7944 >= 1) {
                            struct { int unk00; Vec3 pos; Vec3 speed; float angle[20]; } *d = fx->data;

                            d->pos.x += FX_WAY(d->speed.x);
                            d->pos.y += FX_WAY(d->speed.y);
                            d->pos.z += FX_WAY(d->speed.z);
                            for (i = 0; i < 20; i++)
                                d->angle[i] = sub_153BD0() * 360.0f;
                        }
                        break;
                    case 11:
                        sub_FFE50(fx);
                        break;
                    case 24:
                        if (fx->flags & 0x800000) {
                            float step = FX_STEP;
                            Vec3 to;

                            to.x = fx->colour.x * step + fx->pos.x;
                            to.y = fx->colour.y * step + fx->pos.y;
                            to.z = fx->colour.z * step + fx->pos.z;
                            fx->pos.x = to.x;
                            fx->pos.y = to.y;
                            fx->pos.z = to.z;
                        }
                        break;
                    case 19:
                    case 20:
                        sub_1067E0(fx);
                        break;
                    case 37:
                    case 38:
                        sub_1064B0(fx);
                        break;
                    case 15:
                    case 16:
                        sub_106AD0(fx);
                        break;
                    case 17:
                    case 18:
                        sub_106BD0(fx);
                        break;
                    case 4:
                    case 5:
                        sub_1070E0(fx);
                        break;
                    case 6:
                    case 7:
                    case 8:
                        sub_107240(fx);
                        break;
                    case 21:
                        sub_107500(fx);
                        break;
                    case 22:
                    case 23:
                    case 25:
                    case 26:
                        fxNoStep(fx);
                        break;
                    case 3: {
                        Vec3 *speed = fx->data;

                        fx->pos.x += speed->x * dword_73BBA8;
                        fx->pos.y += speed->y * dword_73BBA8;
                        fx->pos.z += speed->z * dword_73BBA8;
                        break;
                    }
                    case 28:
                    case 29:
                    case 35:
                    case 36:
                    case 39:
                        sub_101700(fx);
                        break;
                    case 13:
                    case 14:
                        sub_102650(fx);
                        break;
                    case 32:
                        sub_1053D0(fx);
                        break;
                    case 33: {
                        struct { int state; int unk04[7]; float left, size; } *d = fx->data;
                        float step = FX_STEP;

                        if (step > 0.0f && d->state == 2) {
                            d->left -= step;
                            d->size *= 0.98f;
                            if (d->left < 0.0f)
                                fxFree(fx);
                        }
                        break;
                    }
                    case 12:
                        sub_105750(fx);
                        break;
                    case 9:
                        sub_108780(fx);
                        break;
                    case 34:
                        sub_1078A0(fx);
                        break;
                    }
                }
            }
            fx = next;
        }
    }
}

/* the pieces of a broken pane */
void sub_107DE0(Fx *fx)
{
    Shatter *d = fx->data;
    int i, j;

    for (i = 0; i < d->count; i++) {
        Mtx *m = dbAlloc(sizeof(Mtx));

        matMul(m, &d->m[i], dword_7B0CC0->mtx208);
        sub_1C6F0(m);
        sub_1CD90(2, 146, d->blend != 0, 4, d->texture);
        for (j = 0; j < 4; j++) {
            putVec(&d->p[i][j].pos);
            PUT_INT(d->colour[i][j]);
            putUv(&d->uv[i][j].u);
        }
        sub_1D380();
        if (d->texture2 != -1) {
            sub_1CD90(2, 146, 0, 4, d->texture2);
            for (j = 0; j < 4; j++) {
                putVec(&d->p[i][j].pos);
                PUT_INT(d->colour[i][j]);
                putUv(&d->uv2[i][j].u);
            }
            sub_1D380();
        }
    }
}

/* start a cloud of pieces (type 9) */
Fx *sub_108250(Fx **handle, int subType, int texture, int findGround, Vec3 *pos, Vec3 *dir, int unk8C0, int unk8C4)
{
    DebrisDef *def = &unk_4E5F48[subType];
    Fx *fx = fxAlloc(9, 1);
    Debris *d = fx->data;
    int texture1, texture2, i;

    fx->flags = 0x80000;
    fx->unk0C = 0.0f;
    fx->handle = handle;
    fx->unk10 = def->duration;
    fx->brightness = 0.0f;
    fx->subType = subType;
    fx->time = MIN(def->count, 32);
    fx->unk2C = 0.0f;
    if (findGround) {
        Vec3 v, to;
        float len;
        struct Wall *surface = 0;

        v.x = dir->x;
        v.y = dir->y;
        v.z = dir->z;
        len = v.x * v.x + v.y * v.y + (v.z * v.z);
        if (len > 1e-7f) {
            len = divSqrt(1.0f, len);
            v.x = len * v.x;
            v.y = len * v.y;
            v.z = len * v.z;
        }
        to.x = pos->x + v.x;
        to.y = pos->y + v.y;
        to.z = pos->z + v.z;
        fx->unk2C = sub_C3E60(&to, 0.01f, 0.5f, &surface, 0, 0);
        if (surface)
            fx->flags |= 0x20000;
    }
    fx->pos.x = pos->x;
    fx->pos.y = pos->y;
    fx->pos.z = pos->z;
    d->unk8C0 = unk8C0;
    d->unk8C4 = unk8C4;
    texture1 = texture >= 0 && def->texture[0] == -1 ? texture : texGetId(def->texture[0]);
    texture2 = texture >= 0 && def->texture[1] == -1 ? texture : texGetId(def->texture[1]);
    for (i = 0; i < 8; i++) {
        d->rot[i].x = sub_153BD0() * 6.2831855f;
        d->rot[i].y = sub_153BD0() * 6.2831855f;
        d->rot[i].z = sub_153BD0() * 6.2831855f;
        d->spin[i].x = (sub_153BD0() - 0.5f) * def->spin;
        d->spin[i].y = (sub_153BD0() - 0.5f) * def->spin;
        d->spin[i].z = (sub_153BD0() - 0.5f) * def->spin;
    }
    for (i = 0; i < fx->time; i++) {
        Vec3 v, to;
        float scale;

        v.x = sub_153BD0() - 0.5f;
        v.y = sub_153BD0() - 0.5f;
        v.z = (sub_153BD0() - 0.5f);
        scale = ((sub_153BD0() * 0.5f + 1.0f) * def->radius) / ((float)sqrt(v.x * v.x + (v.y * v.y) + (v.z * v.z)));
        to.x = scale * v.x;
        to.y = scale * v.y;
        to.z = scale * v.z;
        d->p[i].pos.x = to.x;
        d->p[i].pos.y = to.y;
        d->p[i].pos.z = to.z;
        v.x = (dir->x * 0.5f);
        v.y = (dir->y * 0.5f);
        v.z = (dir->z * 0.5f);
        {
            float extra = (sub_153BD0() - 0.5f) * def->speed * 2.0f;

            d->speed[i].x = ((sub_153BD0() * v.x) + extra) + v.x;
        }
        {
            float extra = ((sub_153BD0() - 0.5f) * def->speed * 2.0f);

            d->speed[i].y = (((sub_153BD0() * v.y) + extra) + v.y);
        }
        {
            float extra = (sub_153BD0() - 0.5f) * def->speed * 2.0f;

            d->speed[i].z = (sub_153BD0() * v.z + extra) + v.z;
        }
        d->size[i][0] = (sub_153BD0() - 0.5f) * def->sizeSpread + def->size;
        d->size[i][1] = ((sub_153BD0() - 0.5f) * def->sizeSpread + def->size) * def->aspect;
        d->matrix[i] = localRand() & 7;
        d->time[i] = 0.0f;
        d->texture[i] = localRand() & 1 ? texture1 : texture2;
    }
    fx->localMin.x = 0.0f - def->radius;
    fx->localMin.y = 0.0f - def->radius;
    fx->localMin.z = 0.0f - def->radius;
    fx->localMax.x = def->radius;
    fx->localMax.y = def->radius;
    fx->localMax.z = def->radius;
    fx->worldMin.x = pos->x - def->radius;
    fx->worldMin.y = pos->y - def->radius;
    fx->worldMin.z = pos->z - def->radius;
    fx->worldMax.x = pos->x + def->radius;
    fx->worldMax.y = pos->y + def->radius;
    fx->worldMax.z = pos->z + def->radius;
    fx->numRooms = bgFindRooms(0, &fx->worldMin, fx->rooms, 12);
    return fx;
}

typedef struct {            /* data of type 24: a picture, flat or facing the viewer */
    int   hasDir;
    float angle;            /* 04 degrees */
    Vec3  dir, side, up;    /* 08 */
} FxSprite;


/* type 24: a picture that may play a few frames, one fading into the next */
void sub_109330(Fx *fx)
{
    FxType *t = &g_fxTypes[fx->subType];
    FxSprite *d = fx->data;
    float fade = 1.0f;
    float place = (fx->unk0C / fx->unk10) * (float)(t->duration + 1);
    int frame = (int)place;
    int texture[2];
    float weight[2];
    int i;

    texture[0] = -1;
    texture[1] = -1;
    weight[0] = 1.0f;
    weight[1] = 1.0f;
    if (t->duration > 1) {
        if (frame > 0 && frame <= t->duration) {
            texture[0] = texGetId(t->picture + frame - 1);
            weight[0] = 1.0f - (place - frame);
        }
        if (frame >= 0 && frame < 8) {
            texture[1] = texGetId(t->picture + frame);
            weight[1] = place - frame;
        }
    } else
        texture[0] = texGetId(t->picture);
    if (fx->unk0C > t->life - t->fadeOut)
        fade = (t->life - fx->unk0C) / t->fadeOut;
    if (d->hasDir) {
        for (i = 0; i < 2; i++) {
            if (texture[i] >= 0) {
                unsigned int colour = t->colour;
                int n = (int)((d->angle * 0.017453292f) * 325.94931f + 0.5f);
                float sine = dword_7A38A0[n & 0x7FF];
                float cosine = dword_7A38A0[(n + 512) & 0x7FF];
                float width = (t->growth * fx->unk0C + 1.0f) * t->width;
                float height = (t->growthY * fx->unk0C + 1.0f) * t->height;
                unsigned int alpha = (unsigned int)(((colour >> 24) & 0x7F) * weight[i] * fade);
                Vec3 a, b, c, e, side, up;

                colour = (colour & 0xFFFFFF) | (alpha << 24);
                side.x = d->side.x * width;
                side.y = d->side.y * width;
                side.z = d->side.z * width;
                up.x = d->up.x * height;
                up.y = d->up.y * height;
                up.z = d->up.z * height;
                a.x = fx->pos.x - (side.x * cosine) + (up.x * sine);
                a.y = fx->pos.y - side.y * cosine + up.y * sine;
                a.z = fx->pos.z - side.z * cosine + up.z * sine;
                b.x = side.x * sine + up.x * cosine + fx->pos.x;
                b.y = side.y * sine + up.y * cosine + fx->pos.y;
                b.z = side.z * sine + up.z * cosine + fx->pos.z;
                c.x = fx->pos.x - side.x * sine - up.x * cosine;
                c.y = fx->pos.y - side.y * sine - up.y * cosine;
                c.z = fx->pos.z - side.z * sine - up.z * cosine;
                e.x = side.x * cosine + fx->pos.x - up.x * sine;
                e.y = side.y * cosine + fx->pos.y - up.y * sine;
                e.z = side.z * cosine + fx->pos.z - up.z * sine;
                sub_1F0F0(texture[i], &a, &b, &c, &e, colour, colour, colour, colour, 0.0f, 0.0f, 1.0f, 1.0f);
            }
        }
    } else {
        Vec4 v;

        matTransformPoint4(dword_7B0CC0->mtx20C, &fx->pos, &v);
        if (v.x >= 0.0f - v.w && v.x <= v.w && v.y >= 0.0f - v.w && v.y <= v.w && v.z >= 0.0f - v.w && v.z <= v.w) {
            Vec3 a, b, c, e, p;
            float inv = 1.0f / v.w;
            float scale = dword_7B0CC0->unk268 / v.w;
            float w, h;

            v.x *= inv;
            v.y *= inv;
            v.z *= inv;
            w = (t->growth * fx->unk0C + 1.0f) * t->width * scale;
            h = (t->growthY * fx->unk0C + 1.0f) * t->height * scale;
            p.x = dword_7E71C8->halfWidth * v.x + dword_7E71C8->cx;
            p.y = dword_7E71C8->cy - dword_7E71C8->halfHeight * v.y;
            p.z = v.z;
            a.x = p.x + w;
            a.y = p.y + h;
            a.z = p.z;
            b.x = p.x + w;
            b.y = p.y - h;
            b.z = p.z;
            c.x = p.x - w;
            c.y = p.y + h;
            c.z = p.z;
            e.x = p.x - w;
            e.y = p.y - h;
            e.z = p.z;
            for (i = 0; i < 2; i++) {
                if (texture[i] >= 0) {
                    int width = g_texTable->info[texture[i]].width;
                    int height = g_texTable->info[texture[i]].height;
                    unsigned int colour;

                    sub_1ED50(texture[i]);
                    colour = t->colour;
                    colour = (colour & 0xFFFFFF) | ((unsigned int)(((colour >> 24) & 0x7F) * weight[i] * fade) << 24);
                    sub_167B0(width, height, colour, &a, &b, &c, &e);
                }
            }
        }
    }
}

/* how much of its time a piece of debris still has, 1 to 0; always 1 when the time is not limited */
static __inline float debrisLeft(Fx *fx, Debris *d, int i)
{
    float left = 1.0f;

    if (fx->unk10 > 0.0f)
        left = MAX(1.0f - d->time[i] / fx->unk10, 0.0f);
    return left;
}

/* type 9: the pieces, twice if the kind has a second picture */
void sub_108B70(Fx *fx)
{
    DebrisDef *def = &unk_4E5F48[fx->subType];
    Debris *d = fx->data;
    struct { Vec3 pos; float unk0C; } p[32][4];
    float mix = 1.0f, scale = 1.0f;
    unsigned int colour;
    int i, n;

    sub_19D70(def->filter);
    if (d->unk8C0 != d->unk8C4) {
        if (fx->unk10 > 0.0f) {
            mix = 1.0f - (fx->unk0C * def->unk40) / fx->unk10;
            mix = mix < 0.0f ? 0.0f : mix;
        }
        colour = sub_154D50(d->unk8C0, d->unk8C4, mix);
    } else {
        colour = d->unk8C0;
    }
    if ((dword_7B0CC0->flags & 2) && dword_7B0C7C && !(dword_7B0C7C->flags & 0x40)) {
        Vec3 v;

        v.x = fx->pos.x - dword_7B0CC0->unk27C.x;
        v.y = fx->pos.y - dword_7B0CC0->unk27C.y;
        v.z = fx->pos.z - dword_7B0CC0->unk27C.z;
        scale = (v.x * v.x + v.y * v.y + v.z * v.z) * 0.0025f + 1.0f;
        scale = MIN(scale, 4.0f);
    }
    for (i = 0; i < fx->time; i++) {
        Mtx *m = &d->m[d->matrix[i]];
        float w, h;

        m->m[3][0] = d->p[i].pos.x + fx->pos.x;
        m->m[3][1] = d->p[i].pos.y + fx->pos.y;
        m->m[3][2] = d->p[i].pos.z + fx->pos.z;
        w = d->size[i][0] * scale * 0.5f;
        h = scale * d->size[i][1] * 0.5f;
        p[i][0].pos.x = 0.0f - w;
        p[i][0].pos.y = 0.0f - h;
        p[i][0].pos.z = 0.0f;
        p[i][1].pos.x = 0.0f - w;
        p[i][1].pos.y = h;
        p[i][1].pos.z = 0.0f;
        p[i][2].pos.x = w;
        p[i][2].pos.y = 0.0f - h;
        p[i][2].pos.z = 0.0f;
        matTransformPoint(m, &p[i][0].pos);
        matTransformPoint(m, &p[i][1].pos);
        matTransformPoint(m, &p[i][2].pos);
        if (def->numCorners == 4) {
            p[i][3].pos.x = w;
            p[i][3].pos.y = h;
            p[i][3].pos.z = 0.0f;
            matTransformPoint(m, &p[i][3].pos);
        }
    }
    sub_19D70(def->filter);
    if (def->glow != -1) {
        sub_1ED60(3);
        for (n = 0; n < fx->time; n++) {
            sub_1CD90(2, 146, 0, def->numCorners, texGetId(def->glow));
            putVec(&p[n][0].pos);
            PUT_INT(0x7F7F7F7F);
            PUT_FLOAT(0.0f);
            PUT_FLOAT(0.0f);
            putVec(&p[n][1].pos);
            PUT_INT(0x7F7F7F7F);
            PUT_FLOAT(1.0f);
            PUT_FLOAT(0.0f);
            putVec(&p[n][2].pos);
            PUT_INT(0x7F7F7F7F);
            PUT_FLOAT(0.0f);
            PUT_FLOAT(1.0f);
            if (def->numCorners == 4) {
                putVec(&p[n][3].pos);
                PUT_INT(0x7F7F7F7F);
                PUT_FLOAT(1.0f);
                PUT_FLOAT(1.0f);
            }
            sub_1D380();
        }
        sub_1ED60(1);
        sub_19D70(def->filter ? 8 : 6);
    }
    for (i = 0; i < fx->time; i++) {
        float left = debrisLeft(fx, d, i);
        unsigned char alpha = colour;
        unsigned int c;

        if (left < 0.3f)
            alpha = (unsigned char)((alpha * left) * 3.3333333f);
        c = (colour & 0xFFFFFF00) | alpha;
        sub_1CD90(2, 146, 0, def->numCorners, d->texture[i]);
        putVec(&p[i][0].pos);
        PUT_INT(SWAP_COLOUR(c));
        PUT_FLOAT(0.0f);
        PUT_FLOAT(0.0f);
        putVec(&p[i][1].pos);
        PUT_INT(SWAP_COLOUR(c));
        PUT_FLOAT(1.0f);
        PUT_FLOAT(0.0f);
        putVec(&p[i][2].pos);
        PUT_INT(SWAP_COLOUR(c));
        PUT_FLOAT(0.0f);
        PUT_FLOAT(1.0f);
        if (def->numCorners == 4) {
            putVec(&p[i][3].pos);
            PUT_INT(SWAP_COLOUR(c));
            PUT_FLOAT(1.0f);
            PUT_FLOAT(1.0f);
        }
        sub_1D380();
    }
}

extern float dword_4E60E8[17];      /* width of a glowing trail at each point from its head */

#define LEN_SQ(v) (((v).x * (v).x) + ((v).y * (v).y) + ((v).z * (v).z))

/* a trail of smoke in the form of a tube with nine sides (types 28 and up, guess) */
void sub_100E70(Fx *fx)
{
    FxRibbon *d = fx->data;
    FxType *t = &g_fxTypes[fx->subType];
    int texture = texGetId(0);
    float life = (float)t->duration / d->rate;
    float fade = 1.0f;
    int first, i, k, j, extra, corners, state;
    float u, v;
    Vec3 *side, *up, *from, *to;
    Vec3 side0, up0;

    if (t->life > 0.0f && fx->unk0C > t->fadeOut)
        fade = 1.0f - (fx->unk0C - t->fadeOut) / (t->life - t->fadeOut);
    if (fx->time < 1)
        return;
    first = (int)d->head - 1;
    extra = 1;
    if (first < 0)
        first += t->duration;
    if (fx->pos.x == d->p[first].x && fx->pos.y == d->p[first].y && fx->pos.z == d->p[first].z)
        extra = 0;
    i = fx->time + extra;
    if (i < 2)
        return;
    corners = i * 4;
    side = 0;
    up = 0;
    i = first;
    v = sub_153890() * 4.0f;
    u = 0.0f;
    state = sub_1CD60(0);
    sub_1CD90(2, 146, 0, (corners >> 1) * 10, texture);
    for (k = -extra; k < fx->time; k++) {
        float age = 1.0f - (fx->unk0C - d->time[i]) * (1.0f / life);
        float weight = k < fx->time - 2 ? 1.0f : k == fx->time - 2 ? 0.3f : 0.0f;
        unsigned int colour = 0x6F6F6F | (unsigned int)(weight * age * fade * 127.0f) << 24;
        int prev = i - 1;

        if (prev < 0)
            prev += t->duration;
        if (k == -1) {
            Vec3 dir;
            float len;

            from = &fx->pos;
            to = &d->p[i];
            dir.x = to->x - from->x;
            dir.y = to->y - from->y;
            dir.z = to->z - from->z;
            len = 1.0f / (float)sqrt(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
            dir.x = len * dir.x;
            dir.y = 0.0f;
            dir.z = len * dir.z;
            side = &side0;
            up = &up0;
            CROSS_AXIS(&side0, &dir, 0.0f, 1.0f, 0.0f)
            CROSS(&up0, &side0, &dir)
        } else {
            from = &d->p[i];
            to = &d->p[prev];
            if (k != fx->time - 1) {
                side = &d->side[i];
                up = &d->up[i];
            }
        }
        for (j = 9; j >= 0; j--) {
            float age2 = 1.0f - (fx->unk0C - d->time[prev]) * (1.0f / life);
            int n = (int)((j * 0.69813174f - 3.1415927f) * 325.94931f + 0.5f);
            float cosine = dword_7A38A0[(n + 512) & 0x7FF] * t->unk34;
            float sine = dword_7A38A0[n & 0x7FF] * t->unk34;
            float c1 = (1.1f - age * 0.7f) * cosine;
            float s1 = (1.1f - age * 0.7f) * sine;
            float c2 = (1.1f - age2 * 0.7f) * cosine;
            float s2 = (1.1f - age2 * 0.7f) * sine;
            float weight2 = k + 1 < fx->time - 2 ? 1.0f : k + 1 == fx->time - 2 ? 0.3f : 0.0f;
            unsigned int colour2 = 0x6F6F6F | (unsigned int)(weight2 * age2 * fade * 127.0f) << 24;
            Vec3 a, b;

            a.x = up->x * s1 + side->x * c1 + from->x;
            a.y = up->y * s1 + side->y * c1 + from->y;
            a.z = up->z * s1 + side->z * c1 + from->z;
            if (LEN_SQ(d->side[prev]) <= 1.01f && LEN_SQ(d->up[prev]) <= 1.01f) {
                b.x = d->up[prev].x * s2 + d->side[prev].x * c2 + to->x;
                b.y = d->up[prev].y * s2 + d->side[prev].y * c2 + to->y;
                b.z = d->up[prev].z * s2 + d->side[prev].z * c2 + to->z;
            } else {
                b.x = to->x;
                b.y = to->y;
                b.z = to->z;
            }
            putVec(&b);
            PUT_INT(colour2);
            PUT_FLOAT(u + 0.05f);
            PUT_FLOAT(j * (1.0f / 9.0f) + v + 0.05f);
            putVec(&a);
            PUT_INT(colour);
            PUT_FLOAT(u);
            PUT_FLOAT(j * (1.0f / 9.0f) + v);
        }
        v += 0.05f;
        u += 0.05f;
        if (k != -1) {
            i--;
            if (i < 0)
                i += t->duration;
        }
    }
    sub_1D380();
    sub_1CD60(state);
}

/* a glowing trail: three crossed bands, twice, and a glow at the head */
/* NONMATCHING: 21 of 446 instructions besides registers, 37 with them, size exact, all places on the stack right: the address of the sine goes to the stack in the original,
   ours keeps it in a register, and with that the operands of y and z of dir and the registers of the two points; all before 0x101D43 and from 0x101F10 on is the same. difftest INCOMPLETE
   (seeds 1, 77, 5303: instruction limit, 91, 129 and 37 runs the same, none different). With many NaNs 113 of 357, 128 of 356 and 116 of 353 runs (the same seeds) store the other one of
   two NaNs in y and z, because these two sums begin with side in ours and with up in the original; with numbers a sum of two is the same either way (tests/replay);
   1,000 runs on made-up valid records, all of the code executed: none different. With --runs 70, seed 1, 2 of 111 ordinary runs differ too, 48 words, each a NaN on both sides,
   stored by the same four stores of y and z */
void sub_101B80(Fx *fx)
{
    float size = (sub_153BD0() - 0.5f) * 0.3f + 1.0f;
    float scale = 1.0f;
    FxType *t = &g_fxTypes[fx->subType];
    FxRibbon *d = fx->data;
    int first = (int)d->head - 1;
    unsigned int inner, outer, glow;
    int pass, k, i, j;
    Vec3 dir[3];

    if (first < 0)
        first += t->duration;
    if (fx->time < 2)
        return;
    if (d->kind == 2) {
        inner = 0x131A7900;
        outer = 0x7F00;
        glow = 0x19007F00;
    } else if (d->kind == 1) {
        inner = 0x66693D00;
        outer = 0x74232300;
        glow = 0x7F290000;
    } else {
        inner = 0x66693D00;
        outer = 0x74232300;
        glow = 0x7F290000;
        scale = 2.0f;
    }
    for (pass = 0; pass < 2; pass++) {
        for (k = 0; k < 3; k++) {
            float u = sub_153BD0();

            i = first;
            sub_1CD90(2, 146, 0, MIN(fx->time, 17) * 2, texGetId(829));
            for (j = 0; j < MIN(fx->time, 17); j++) {
                float width = dword_4E60E8[j] * size;
                float angle = k * 1.0471976f;
                unsigned int colour = inner | 0x7F;
                int n;
                float *sine, *cosine;
                Vec3 a;

                if (pass == 1) {
                    width = 2.0f;
                    colour = (outer & 0x7F7F7F00) | (unsigned int)((1.0f - (float)j / MIN(fx->time, 17)) * 95.0f);
                }
                n = (int)(angle * 325.94931f + 0.5f);
                sine = &dword_7A38A0[n & 0x7FF];
                cosine = &dword_7A38A0[(n + 512) & 0x7FF];
                width *= scale;
                dir[k].x = d->up[i].x * *sine + d->side[i].x * *cosine;
                dir[k].y = d->up[i].y * *sine + d->side[i].y * *cosine;
                dir[k].z = d->up[i].z * *sine + d->side[i].z * *cosine;
                a.x = (width * 0.5f) * dir[k].x + d->p[i].x;
                a.y = (width * 0.5f) * dir[k].y + d->p[i].y;
                a.z = (width * 0.5f) * dir[k].z + d->p[i].z;
                putVec(&a);
                PUT_INT(SWAP_COLOUR(colour));
                PUT_FLOAT(j * (1.0f / 3.0f) + u);
                PUT_FLOAT(1.0f);
                PUT_FLOAT(a.x - width * dir[k].x);
                PUT_FLOAT(a.y - width * dir[k].y);
                PUT_FLOAT(a.z - width * dir[k].z);
                PUT_INT(SWAP_COLOUR(colour));
                PUT_FLOAT(j * (1.0f / 3.0f) + u);
                PUT_FLOAT(0.0f);
                i--;
                if (i < 0)
                    i += t->duration;
            }
            sub_1D380();
        }
    }
    sub_1CD90(2, 146, 0, 4, texGetId(656));
    {
        unsigned int colour = glow | 0x7F;
        float half = scale * size;
        Vec3 v, edge;

        edge.x = dword_7B0CC0->unk364.x * (half * -2.0f) + d->p[first].x;
        edge.y = dword_7B0CC0->unk364.y * (half * -2.0f) + d->p[first].y;
        edge.z = dword_7B0CC0->unk364.z * (half * -2.0f) + d->p[first].z;
        v.x = dword_7B0CC0->unk370.x * (half * -2.0f) + edge.x;
        v.y = dword_7B0CC0->unk370.y * (half * -2.0f) + edge.y;
        v.z = dword_7B0CC0->unk370.z * (half * -2.0f) + edge.z;
        putVec(&v);
        PUT_INT(SWAP_COLOUR(colour));
        PUT_FLOAT(0.0f);
        PUT_FLOAT(0.0f);
        v.x = dword_7B0CC0->unk370.x * (half * 4.0f) + v.x;
        v.y = dword_7B0CC0->unk370.y * (half * 4.0f) + v.y;
        v.z = dword_7B0CC0->unk370.z * (half * 4.0f) + v.z;
        putVec(&v);
        PUT_INT(SWAP_COLOUR(colour));
        PUT_FLOAT(1.0f);
        PUT_FLOAT(0.0f);
        edge.x = dword_7B0CC0->unk364.x * (half * 2.0f) + d->p[first].x;
        edge.y = dword_7B0CC0->unk364.y * (half * 2.0f) + d->p[first].y;
        edge.z = dword_7B0CC0->unk364.z * (half * 2.0f) + d->p[first].z;
        v.x = dword_7B0CC0->unk370.x * (half * -2.0f) + edge.x;
        v.y = dword_7B0CC0->unk370.y * (half * -2.0f) + edge.y;
        v.z = dword_7B0CC0->unk370.z * (half * -2.0f) + edge.z;
        putVec(&v);
        PUT_INT(SWAP_COLOUR(colour));
        PUT_FLOAT(0.0f);
        PUT_FLOAT(1.0f);
        v.x = dword_7B0CC0->unk370.x * (half * 4.0f) + v.x;
        v.y = dword_7B0CC0->unk370.y * (half * 4.0f) + v.y;
        v.z = dword_7B0CC0->unk370.z * (half * 4.0f) + v.z;
        putVec(&v);
        PUT_INT(SWAP_COLOUR(colour));
        PUT_FLOAT(1.0f);
        PUT_FLOAT(1.0f);
    }
    sub_1D380();
}

static unsigned int dword_73BD48;   /* state of the random numbers of sub_105B90 */

typedef struct {            /* data of types 37 and 38: pieces given off in a ring */
    Vec3  p[250];
    float spin[250];        /* BB8 */
    Vec3  speed[250];       /* FA0 */
    float time[250];        /* 1B58 */
    float last;             /* 1F40 */
    int   head;             /* 1F44 */
    unsigned int seed;      /* 1F48 */
} FxStream;

#define SPRITE_CORNER(out, pos, right, up) { \
    Vec3 middle; \
    middle.x = dword_7B0CC0->unk370.x * (right) + (pos).x; \
    middle.y = dword_7B0CC0->unk370.y * (right) + (pos).y; \
    middle.z = dword_7B0CC0->unk370.z * (right) + (pos).z; \
    (out).x = (up) * dword_7B0CC0->unk364.x + middle.x; \
    (out).y = (up) * dword_7B0CC0->unk364.y + middle.y; \
    (out).z = (up) * dword_7B0CC0->unk364.z + middle.z; \
}

/* 0 to 32767, the same numbers again for each frame: the state is set from the stream */
static __forceinline int streamRandom(void)
{
    dword_73BD48 = dword_73BD48 * 214013 + 2531011;
    return (dword_73BD48 >> 16) & 0x7FFF;
}

/* the piece given off after piece i; behind the last one comes the first */
static __forceinline int nextPiece(Fx *fx, int i)
{
    return (i + 1) % fx->time;
}

/* pieces that face the viewer (types 37 and 38); those almost in line with the view are drawn less often */
void sub_105B90(Fx *fx)
{
    FxType *t = &g_fxTypes[fx->subType];
    FxStream *d = fx->data;
    int texture = texGetId(t->picture);
    unsigned int colour = t->colour & 0xFFFFFF;
    unsigned int alpha = t->colour >> 24;
    int count = 0;
    int i, first, last, blend;

    if (fx->time <= 0)
        return;
    sub_19D70(1);
    dword_73BD48 = d->seed;
    first = d->head % fx->time;
    last = d->head - 1;
    if (last < 0)
        last += fx->time;
    i = first;
    sub_1ED50(texture);
    blend = sub_19650(2);
    while (i != last) {
        float age, size;

        count++;
        age = fx->unk0C - d->time[i];
        size = streamRandom() * (0.7f / 32767.0f) + 1.0f;
        if (age >= 0.0f && t->life > age) {
            float angle = d->spin[i] * age * 0.5f;
            float swing = angle;
            float near2 = 1.0f;
            Vec3 pos;
            Vec4 v;

            if (swing < 0.0f)
                swing = 0.0f - swing;
            pos.x = (t->sway.x * angle) + d->speed[i].x * age + d->p[i].x;
            pos.y = (t->sway.y * swing) + d->speed[i].y * age + d->p[i].y;
            pos.z = d->speed[i].z * age + (t->sway.z * angle) + d->p[i].z;
            matTransformPoint4(dword_7B0CC0->mtx20C, &pos, &v);
            if (v.x >= 0.0f - v.w && v.x <= v.w && v.y >= 0.0f - v.w && v.y <= v.w && v.z >= 0.0f - v.w && v.z <= v.w) {
                float limit = dword_7B0CC0->unk268 * t->maxSize;
                Vec3 way, a, b, c, e;
                float len, across, w, h, sine, cosine, left;
                unsigned int argb;
                int n;

                way.x = d->p[nextPiece(fx, i)].x - d->p[i].x;
                way.y = d->p[nextPiece(fx, i)].y - d->p[i].y;
                way.z = d->p[nextPiece(fx, i)].z - d->p[i].z;
                len = way.x * way.x + way.y * way.y + way.z * way.z;
                if (len > 1e-7f) {
                    len = divSqrt(1.0f, len);
                    way.x = len * way.x;
                    way.y = len * way.y;
                    way.z = len * way.z;
                }
                across = 1.0f - absf(dword_7B0CC0->unk334.x * way.x + dword_7B0CC0->unk334.y * way.y + dword_7B0CC0->unk334.z * way.z);
                if (across < 0.9f && i % (int)(across * 10.0f + 2.0f) == 0) {
                    i = nextPiece(fx, i);
                    continue;
                }
                if (v.w < 2.0f) {
                    if (v.w < 1.0f) {
                        i = nextPiece(fx, i);
                        continue;
                    }
                    near2 = v.w - 1.0f;
                }
                w = (t->growth * age + 1.0f) * size * 1.2f;
                h = (t->growthY * age + 1.0f) * size * 1.2f;
                if (w > limit)
                    w = limit;
                if (h > limit)
                    h = limit;
                n = (int)(angle * 325.94931f + 0.5f);
                sine = dword_7A38A0[n & 0x7FF] * h;
                cosine = dword_7A38A0[(n + 512) & 0x7FF] * w;
                SPRITE_CORNER(a, pos, cosine, sine)
                SPRITE_CORNER(b, pos, sine, 0.0f - cosine)
                SPRITE_CORNER(c, pos, 0.0f - sine, cosine)
                SPRITE_CORNER(e, pos, 0.0f - cosine, 0.0f - sine)
                near2 *= 1.0f - (fx->time - count) / (float)t->duration;
                left = 1.0f - (fx->time - count) / (float)t->duration;
                argb = ((unsigned char)((near2 * near2 * near2 * near2) * alpha) << 8) | (unsigned char)(((colour >> 16) & 0xFF) * left);
                argb = (argb << 8) | ((unsigned int)(((colour >> 8) & 0xFF) * left) & 0xFF);
                argb = (argb << 8) | ((unsigned int)((colour & 0xFF) * left) & 0xFF);
                sub_1CD90(2, 146, 0, 4, texture);
                pushFloat3(a.x, a.y, a.z);
                PUT_INT(argb);
                PUT_FLOAT(0.0f);
                PUT_FLOAT(0.0f);
                pushFloat3(b.x, b.y, b.z);
                PUT_INT(argb);
                PUT_FLOAT(0.0f);
                PUT_FLOAT(1.0f);
                pushFloat3(c.x, c.y, c.z);
                PUT_INT(argb);
                PUT_FLOAT(1.0f);
                PUT_FLOAT(0.0f);
                pushFloat3(e.x, e.y, e.z);
                PUT_INT(argb);
                PUT_FLOAT(1.0f);
                PUT_FLOAT(1.0f);
                sub_1D380();
            }
        }
        i = nextPiece(fx, i);
    }
    sub_19650(blend);
}

void sub_12B6D0(void);
void sub_344150(void);
void sub_112120(void);
void sub_16AD0(Fx *fx);
void sub_13030(Fx *fx);
void sub_13450(Fx *fx);
void sub_13A50(Fx *fx);
void sub_13EB0(Fx *fx);
void sub_141A0(Fx *fx);
void sub_14A60(Fx *fx);
void sub_14D60(Fx *fx);
void sub_15200(Fx *fx);
void sub_15350(Fx *fx);
void sub_14540(Fx *list, int mask);
void sub_14BB0(Fx *list, int mask);
void sub_15570(Fx *fx, FxLight *light);
void sub_15790(Fx *fx, FxLight *light);
void sub_15A70(Fx *fx, FxLight *light);
void sub_15C90(Fx *fx, FxLight *light);
void sub_161E0(Fx *fx, FxLight *light);

/* draw all effects of a type that this view sees */
#define DRAW_TYPE(type, draw) \
    for (fx = g_fxLists[type]; fx; fx = fx->next) \
        if (fxVisible(fx, mask)) \
            draw(fx);

/* the same for the types with a chain of lights: once for the effect itself, once for each light */
#define DRAW_LIGHTS(type, draw) \
    for (fx = g_fxLists[type]; fx; fx = fx->next) { \
        light = fx->unkCC; \
        if (fxVisible(fx, mask)) \
            draw(fx, 0); \
        for (; light; light = light->next) \
            if ((light->flags & 0x10000) && fx->brightness == 0.0f && (!(light->flags & 0x80000) || (light->flags & mask))) \
                draw(fx, light); \
    }

/* draw every effect, type after type */
void sub_10ADF0(void)
{
    int blend = sub_19640();
    int old = sub_23270(0);
    int mask;
    Fx *fx;
    FxLight *light;

    sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
    sub_12B6D0();
    debugNull();
    sub_344150();
    sub_19650(11);
    mask = 1 << dword_7B0CC0->num;
    sub_19D70(2);
    DRAW_TYPE(34, sub_16AD0)
    sub_23270(old);
    sub_19D70(1);
    DRAW_TYPE(21, sub_107DE0)
    DRAW_TYPE(10, sub_108B70)
    old = sub_23270(0);
    sub_1C6F0((Mtx *)dword_7B0CC0->mtx208);
    sub_112120();
    sub_19D70(1);
    sub_19650(11);
    sub_1C6F0((Mtx *)dword_7B0CC0->mtx208);
    DRAW_TYPE(26, sub_13030)
    if (g_fxLists[2])
        sub_14BB0(g_fxLists[2], mask);
    DRAW_TYPE(19, sub_15350)
    DRAW_TYPE(37, sub_105B90)
    DRAW_LIGHTS(15, sub_15570)
    DRAW_LIGHTS(17, sub_15790)
    DRAW_LIGHTS(22, sub_15A70)
    DRAW_LIGHTS(4, sub_15C90)
    DRAW_LIGHTS(6, sub_161E0)
    sub_1C6F0((Mtx *)dword_7B0CC0->mtx208);
    DRAW_TYPE(28, sub_13450)
    DRAW_TYPE(35, sub_100E70)
    DRAW_TYPE(13, sub_13A50)
    sub_19D70(2);
    if (g_fxLists[0])
        sub_14540(g_fxLists[0], mask);
    DRAW_TYPE(1, sub_14A60)
    DRAW_TYPE(25, debugNull)
    DRAW_TYPE(27, sub_15200)
    DRAW_TYPE(11, sub_14D60)
    DRAW_TYPE(20, sub_15350)
    DRAW_TYPE(38, sub_105B90)
    DRAW_LIGHTS(16, sub_15570)
    DRAW_LIGHTS(18, sub_15790)
    DRAW_LIGHTS(23, sub_15A70)
    DRAW_LIGHTS(5, sub_15C90)
    DRAW_LIGHTS(7, sub_161E0)
    sub_1C6F0((Mtx *)dword_7B0CC0->mtx208);
    DRAW_TYPE(24, sub_109330)
    DRAW_TYPE(3, sub_104D60)
    DRAW_TYPE(29, sub_13450)
    DRAW_TYPE(36, sub_100E70)
    DRAW_TYPE(39, sub_101B80)
    DRAW_TYPE(14, sub_13A50)
    DRAW_TYPE(31, sub_13EB0)
    DRAW_TYPE(32, sub_141A0)
    for (fx = g_fxLists[33]; fx; fx = fx->next)
        ;                       /* the original goes through them and does nothing */
    DRAW_TYPE(12, sub_10A2D0)
    DRAW_TYPE(9, sub_108B70)
    sub_19D70(1);
    sub_1C6F0((Mtx *)dword_7B0CC0->mtx208);
    sub_19650(blend);
    sub_23270(old);
}

void sub_12C130(void);
void sub_344500(void);
void sub_345810(void);

/* put every effect back into the list of free ones, and set how many particles the number of views allows */
void sub_FEEA0(void)
{
    int i;

    memset(g_fx, 0, 100 * sizeof(Fx));
    for (i = 0; i < 100; i++) {
        g_fx[i].type = -1;
        if (i == 0)
            g_fx[i].prev = 0;
        else
            g_fx[i].prev = &g_fx[i - 1];
        if (i == 99)
            g_fx[i].next = 0;
        else
            g_fx[i].next = &g_fx[i + 1];
    }
    g_fxFree = g_fx;
    for (i = 0; i < 40; i++)
        g_fxCounts[i] = 0;
    for (i = 0; i < 40; i++)
        g_fxLists[i] = 0;
    if (byte_7DE455 == 10) {
        switch (sub_1CDAE0()) {
        case 1: dword_7AD294 = 1.0f; break;
        case 2: dword_7AD294 = 0.8f; break;
        default: dword_7AD294 = 0.0f; break;
        }
    } else {
        switch (sub_1CDAE0()) {
        case 1: dword_7AD294 = 1.0f; break;
        case 2: dword_7AD294 = 0.5f; break;
        case 3: dword_7AD294 = 0.25f; break;
        case 4: dword_7AD294 = 0.25f; break;
        }
    }
    dword_7AD290 = 1.0f;
    if (sub_1CDAE0() > 1)
        dword_7AD290 = 0.5f;
    dword_4E60E0 = 1;
    sub_111A30();
    casingsReset();
    sub_12C130();
    sub_344500();
    sub_345810();
}

static int g_numLightFx;
extern Fx *g_lightFx[];

/* rebuild the list of fx of types 25 and 26 */
void sub_109990(void)
{
    Fx *fx = g_fx;
    int i;

    g_numLightFx = 0;
    for (i = 0; i < 100; i++) {
        int type = fx->type;
        if (type >= 25 && type <= 26) {
            g_lightFx[g_numLightFx++] = fx;
        }
        fx++;
    }
    dword_4E60E0 = 0;
}

static __forceinline float lenSq(float x, float y, float z) { return z * z + y * y + x * x; }

static NearLight unk_73B928, unk_73B95C, unk_73B990, unk_73B9C4, unk_73B9F8, unk_73BA2C;

/* The light of effects 25 and 26 on an object: the three nearest, with colour and direction. Worked out again every fourth tick */
void sub_1099E0(ObjInst *o, int number, Vec3 *pos, int room, NearLight **out)
{
    NearLight *l;
    NearLight *near5[5];
    int i;
    near5[0] = &unk_73B928;
    near5[1] = &unk_73B95C;
    near5[2] = &unk_73B990;
    near5[3] = &unk_73B9C4;
    near5[4] = &unk_73B9F8;
    if (!((number ^ dword_6B7AF0) & 3) && !o->prop->parent) {
        int found = 0;
        if (dword_4E60E0)
            sub_109990();
        unk_73B928.light = -1;
        unk_73B95C.light = -1;
        unk_73B990.light = -1;
        unk_73B9C4.light = -1;
        unk_73B9F8.light = -1;
        l = &unk_73BA2C;
        for (i = 0; i < g_numLightFx; i++) {
            Fx *fx = g_lightFx[i];
            l->light = fx - g_fx;
            l->pos.x = fx->pos.x;
            l->pos.y = fx->pos.y;
            l->pos.z = fx->pos.z;
            l->dir.x = fx->pos.x - pos->x;
            l->dir.y = fx->pos.y - pos->y;
            l->dir.z = fx->pos.z - pos->z;
            l->distance = l->dir.x * l->dir.x + l->dir.y * l->dir.y + l->dir.z * l->dir.z;
            if (l->distance < 100.0f) {
                sub_8CBC0(near5, &l);
                found = 1;
            }
        }
        for (i = 0; i < 5; i++) {
            if (near5[i]->light >= 0) {
                Fx *fx = &g_fx[near5[i]->light];
                if (fx->numRooms == 1)
                    near5[i]->room = fx->rooms[0];
                else
                    near5[i]->room = sub_C3C50(&fx->pos, 0.1f, 0.1f);
            }
        }
        if (found)
            sub_8CC20(near5, pos, room, 3, 0);
        o->prop->closestLight[6] = near5[0]->light;
        o->prop->closestLight[7] = near5[1]->light;
        o->prop->closestLight[8] = near5[2]->light;
    } else {
        for (i = 0; i < 3; i++) {
            l = near5[i];
            l->light = o->prop->closestLight[i + 6];
            if (l->light >= 0) {
                Fx *fx = &g_fx[l->light];
                if (fx->type >= 25 && fx->type <= 26) {
                    l->pos.x = fx->pos.x;
                    l->pos.y = fx->pos.y;
                    l->pos.z = fx->pos.z;
                    l->dir.x = fx->pos.x - pos->x;
                    l->dir.y = fx->pos.y - pos->y;
                    l->dir.z = fx->pos.z - pos->z;
                    l->distance = lenSq(l->dir.x, l->dir.y, l->dir.z);
                    if (l->distance >= 100.0f)
                        l->light = -1;
                } else
                    l->light = -1;
            }
        }
    }
    for (i = 0; i < 3; i++) {
        if (near5[i]->light >= 0) {
            Fx *fx = &g_fx[near5[i]->light];
            if (fx->type == 25 || fx->type == 26) {
                unsigned int colour = 0;
                float strength = 0.0f, inv, f;
                near5[i]->distance = (float)sqrt(near5[i]->distance);
                inv = 1.0f / near5[i]->distance;
                if (near5[i]->distance <= 2.0f)
                    f = 1.0f;
                else
                    f = (10.0f - near5[i]->distance) * 0.125f;
                switch (fx->type) {
                case 25: {
                    FxFlash *d = fx->data;
                    float t = fx->unk0C / dword_4E0FA4[d->kind].seconds;
                    colour = d->colour;
                    if (t > 0.0f && t < 1.0f) {
                        if (t > 0.5f)
                            strength = (1.0f - t) * 2.0f;
                        else
                            strength = 1.0f;
                    }
                    break;
                }
                case 26: {
                    FxFlash *d = fx->data;
                    int k;
                    colour = d->colour;
                    for (k = 0; k < 14; k++) {
                        float t = (fx->unk0C - d->start[k]) * 2.0f;
                        if (t > 0.0f && t <= 1.0f)
                            strength += t > 0.5f ? (1.0f - t) * 2.0f : 1.0f;
                    }
                    strength *= 2.0f / 7.0f;
                    if (strength > 1.0f)
                        strength = 1.0f;
                    break;
                }
                }
                f = f * strength * (1.0f / 256.0f);
                near5[i]->colour.x = ((float)(colour & 0xFF)) * f;
                near5[i]->colour.y = ((float)(colour >> 8 & 0xFF)) * f;
                near5[i]->colour.z = ((float)(colour >> 16 & 0xFF)) * f;
                near5[i]->dir.x *= inv;
                near5[i]->dir.y *= inv;
                near5[i]->dir.z *= inv;
            }
        }
        out[i] = near5[i];
    }
}

void fxFreeAll(void)
{
    int i;
    if (g_fx) {
        for (i = 0; i < 100; i++)
            fxFree(&g_fx[i]);
        if (!dword_6B7AA8)
            g_fx = 0;
    }
}

void sub_1058A0(Fx *fx, Vec3 *pos)
{
    struct { int unk00[5]; float length; int unk18[6]; Vec3 start; int unk3C; } *d = fx->data;
    Vec3 v;

    d->unk3C = 1;
    fx->pos.x = pos->x;
    fx->pos.y = pos->y;
    fx->pos.z = pos->z;
    v.x = fx->pos.x - d->start.x;
    v.y = fx->pos.y - d->start.y;
    v.z = fx->pos.z - d->start.z;
    d->length = mathSqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}
