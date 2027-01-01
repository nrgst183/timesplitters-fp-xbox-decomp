#include <math.h>
#include <string.h>
#include "actors.h"
#include "game.h"
#include "level.h"
#include "rooms.h"
#include "chrmove.h"
#include "spawn.h"
#include "net.h"
#include "loading.h"
#include "chrcalls.h"
#include "gamecalls.h"

/* 0xC3890 - 0xC5B84: a character moves through the walls of the rooms and the pieces of the props; the height of the floor */

#define NOTHING -3.4028235e38f


static Piece *dword_732E78[64];
static Prop *dword_732F80[64];
static int dword_733080;                            /* how many of both */
static float dword_732F78, dword_732F7C;
static int dword_733084;
static int dword_733088;
extern float dword_4DCAFC;
extern float dword_4DCB00;

int sub_87630(int room, float *box, int *rooms, int max);
int sub_A3AE0(ChrMove *m, float *box, Vec3 *from, float radius, float height, float *dir, MoveHit *hit);
int sub_A3E10(Prop *p);
void sub_A4330(ChrMove *m, float *box, Vec3 *pos, float radius, float height, MoveHit *hit);
void sub_A3890(ChrMove *m, float *box, int *rooms, int count, int moving, int flags, int, int, int);
void sub_12B4F0(int chr, int room, Vec3 *from, Vec3 *to, float height, float radius);
void sub_126280(ChrFx *fx, Prop *prop);
void debugNull();

static __forceinline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

/* fire goes over from one character to the other */
static void sub_C3890(int b, int a)
{
    Chr *second = &g_chrs[b];
    ChrFx *secondFx = &second->fx;
    Chr *first = &g_chrs[a];
    ChrFx *firstFx = &first->fx;
    if ((S32(secondFx, 4) & 4) && !(S32(firstFx, 4) & 4))
        sub_126280(firstFx, second->prop);
    else if ((S32(firstFx, 4) & 4) && !(S32(secondFx, 4) & 4))
        sub_126280(secondFx, first->prop);
}

/* is a place inside the outline of a floor, seen from above? */
static __forceinline int wallContains(Wall *w, Vec3 *pos, float radius)
{
    unsigned int k;
    for (k = 0; k < w->numPoints; k++) {
        WallPoint *p = &w->points[k];

        if ((pos->x - p->pos.x) * p->unk10 - (pos->z - p->pos.z) * p->unk0C < (0.0f - radius))
            return 0;
    }
    return 1;
}

#define DOT(a, b) (((a)[0] * (b)[0]) + ((a)[1] * (b)[1]) + ((a)[2] * (b)[2]))

/* the height of a floor through three points at a place in the ground plane */
static __inline float floorHeight(float *p1, float *p2, float *p3, float x, float z)
{
    float d1[3], d2[3], n[3];
    int i;

    for (i = 0; i < 3; i++) {
        d1[i] = p2[i] - p1[i];
        d2[i] = p3[i] - p2[i];
    }
    n[0] = d1[1] * d2[2] - d2[1] * d1[2];
    n[1] = d1[2] * d2[0] - d2[2] * d1[0];
    n[2] = d1[0] * d2[1] - d2[0] * d1[1];
    return (DOT(n, p1) - n[0] * x - n[2] * z) / n[1];
}

/* the highest of some walls (floors) under a place */
/* FORM UNCERTAIN: the bracket pairs, those round (0.0f - radius) in wallContains and those in DOT, and the order of the factors in the normal. They were found by trying
   on cut-down copies; the bytes ask for the order of the operands at 0xC3A4C and in the last sum and do not name what gives it. DOT is a guess: with the plain sum the operands
   of the last sum came in another order in all that was tried.
   Shown: x and z are handed over by value (0xC3AA1, 0xC3AAD). The helper with three points and two arrays follows the signature in the
   debugging information of TimeSplitters 2 (calcfloorheight); that ours had three points is not shown */
float sub_C38F0(int count, Wall **walls, int parts, Vec3 *pos, float radius, Wall **hit)
{
    int i;
    Wall *found = 0;
    float best = NOTHING;
    for (i = 0; i < count; i++) {
        Wall *w = walls[i];
        if (w->unk04 && !(w->unk04 & parts))
            continue;
        if ((w->unk08 & 0x800) && dword_733084)
            continue;
        if ((w->unk08 & 0x10) && !(pos->y >= w->points[0].pos.y))
            continue;
        if ((pos->x + radius) >= w->minX && w->maxX >= (pos->x - radius) && (pos->z + radius) >= w->minZ && w->maxZ >= (pos->z - radius)) {
            float y;
            if (!wallContains(w, pos, radius))
                continue;
            if (w->unk08 & 0x10)
                y = w->points[0].pos.y;
            else
                y = floorHeight(&w->points[0].pos.x, &w->points[1].pos.x, &w->points[2].pos.x, pos->x, pos->z);
            if (y > best && pos->y >= y) {
                best = y;
                found = walls[i];
            }
        }
    }
    if (hit)
        *hit = found;
    return best;
}

/* the floor of one room under a place, with the props in it */
float sub_C3B10(int room, Vec3 *pos, float radius, Wall **surface, Prop **on, int roomOnly)
{
    Wall *wall = 0, *propWall = 0;
    Prop *other = 0;
    float height, propHeight = NOTHING;
    if (room <= 0 || room > g_numRooms) {
        if (surface)
            *surface = 0;
        if (on)
            *on = 0;
        return NOTHING;
    }
    height = sub_C38F0(g_roomObjs[room]->numUnk1F0, g_roomObjs[room]->unk1F0, g_roomObjs[room]->obj->shownParts, pos, radius, &wall);
    if (height > dword_4DCAFC) {
        dword_4DCAFC = height;
        dword_733088 = room;
    }
    if (!roomOnly)
        propHeight = sub_A46A0(room, pos, &propWall, &other);
    if (propHeight > height) {
        height = propHeight;
        wall = propWall;
        if (on)
            *on = other;
    } else if (on)
        *on = 0;
    if (surface)
        *surface = wall;
    return height;
}

/* the room of a place: that of the highest floor under it */
int sub_C3C50(Vec3 *pos, float height, float radius)
{
    float best = NOTHING;
    Vec3 from, floor, d;
    float box[6];
    int rooms[31];              /* 30 are asked for; the frame of the original has room for one more */
    int i, count, found = 0;
    from.x = pos->x;
    from.y = pos->y + height;
    from.z = pos->z;
    box[0] = pos->x - radius;
    box[3] = pos->x + radius;
    box[1] = pos->y;
    box[4] = from.y;
    box[2] = pos->z - radius;
    box[5] = pos->z + radius;
    count = sub_87590(0, box, rooms, 30);
    if (count > 0) {
        for (i = 0; count > i; i++) {
            int room = rooms[i];
            float y = sub_C3B10(room, &from, radius, 0, 0, 1);
            if (y > best) {
                best = y;
                found = room;
            }
        }
        if (best != NOTHING) {
            floor.x = pos->x;
            floor.y = best;
            floor.z = pos->z;
            d.x = pos->x - floor.x;
            d.y = pos->y - floor.y;
            d.z = pos->z - floor.z;
            found = sub_888A0(&floor, found, &d, 0);
        }
        if (found > 0)
            dword_4DCB00 = best;
    }
    return found;
}

/* the height of the floor under a place */
float sub_C3E60(Vec3 *pos, float height, float radius, Wall **surface, Prop **on, int roomOnly)
{
    Wall *found = 0;
    float best = NOTHING;
    Vec3 from;
    float box[6];
    int rooms[31];                                  /* one more than are asked for: from the size of the frame */
    int i, count;
    Prop *foundOther = 0;
    box[0] = pos->x - radius;
    box[3] = pos->x + radius;
    box[1] = pos->y;
    box[4] = height + pos->y;
    box[2] = pos->z - radius;
    box[5] = radius + pos->z;
    count = sub_87590(0, box, rooms, 30);
    from.x = pos->x;
    from.y = height + pos->y;
    from.z = pos->z;
    dword_4DCAFC = NOTHING;
    for (i = 0; i < count; i++) {
        Wall *wall = 0;
        Prop *other = 0;
        float y = sub_C3B10(rooms[i], &from, 0.0f, &wall, &other, roomOnly);
        if (y > best) {
            best = y;
            found = wall;
            foundOther = other;
        }
    }
    if (!count) {
        Wall *wall = 0;
        Prop *other = 0;
        float y = sub_A46A0(213, pos, &wall, &other);
        if (y > best) {
            best = y;
            found = wall;
            foundOther = other;
        }
    }
    if (surface)
        *surface = found;
    if (on)
        *on = foundOther;
    if (found)
        return best;
    if (sub_3C230(byte_4766D8))
        return -1.0f;
    return NOTHING;
}

/* square of the distance from a place to the side a-b of a piece, seen from above, and the normal of the side if it is nearer than limit; 3.4e38 on the other side of its line */
static __inline float sideDistance(Vec3 *pos, Vec3 *a, Vec3 *b, float limit, float *normal)
{
    float x = pos->x - a->x;
    float z = pos->z - a->z;
    float dx = b->x - a->x;
    float dz = b->z - a->z;
    float d, length, along;

    if (dz * x - dx * z < 0.0f)
        return 3.4028235e38f;
    length = dz * dz + dx * dx;
    along = dz * z + dx * x;
    if (along > 0.0f) {
        if (along >= length) {
            x -= dx;
            z -= dz;
        } else {
            along /= length;
            x -= along * dx;
            z -= along * dz;
        }
    }
    d = z * z + x * x;
    if (limit > d) {
        float root = (float)sqrt(length);

        normal[0] = (1.0f / root) * dz;
        normal[1] = 0.0f - (1.0f / root) * dx;
    }
    return d;
}

/* the piece that is closest to a place, when closer than the radius */
static void sub_C4050(Vec3 *pos, float radius, MoveHit *hit)
{
    MoveHit best;
    float normal[2];
    int i, any = 0;
    best.distance = radius * radius + 1.1920929e-7f;
    best.nearPiece = 0;
    best.nearProp = 0;
    for (i = 0; i < dword_733080; i++) {
        if (dword_732F80[i]->flags & 0x40) {
            Piece *p = dword_732E78[i];
            float d = sideDistance(pos, &p->a, &p->b, best.distance, normal);

            if (best.distance > d) {
                best.nearPiece = p;
                best.nearX = normal[0];
                best.nearZ = normal[1];
                best.distance = d;
                best.nearProp = dword_732F80[i];
                any = 1;
            }
        }
    }
    if (hit) {
        hit->nearX = best.nearX;
        hit->nearPiece = best.nearPiece;
        hit->nearZ = best.nearZ;
        if (any)
            hit->distance = (float)sqrt(best.distance);
        else
            hit->distance = radius;
        hit->nearProp = best.nearProp;
    }
}

/* the first piece on the way */
static void sub_C4240(Vec3 *from, float radius, float *dir, MoveHit *hit)
{
    MoveHit best;
    float n[2], t;
    int i;
    best.t = 1.0f;
    best.piece = 0;
    best.prop = 0;
    for (i = 0; i < dword_733080; i++) {
        if (dword_732F80[i]->flags & 0x40) {
            Piece *p = dword_732E78[i];
            t = sub_471A0(from->x, from->z, radius, dir[0], dir[1], p->a.x, p->a.z, p->b.x, p->b.z, n);
            if (best.t > t) {
                best.piece = p;
                best.x = n[0];
                best.z = n[1];
                best.t = t;
                best.nearProp = dword_732F80[i];
                best.prop = best.nearProp;
            }
        }
    }
    if (hit) {
        hit->x = best.x;
        hit->z = best.z;
        hit->piece = best.piece;
        hit->t = best.t;
        hit->nearProp = best.nearProp;
        hit->prop = best.prop;
    }
}

/* put a place on the floor. 1: it was below, 16: on something outside the rooms */
static int sub_C4350(Vec3 *from, Vec3 *to, ChrMove *m, MoveHit *hit, int store)
{
    float old = to->y, best = NOTHING;
    Vec3 at;
    float box[6], low = from->y;
    int rooms[30];
    int i, count, result = 0;
    Prop *foundOther = 0;
    Wall *found = 0;
    at.x = to->x;
    at.y = low + 2.01f;
    at.z = to->z;
    if (to->x > from->x) {
        box[0] = from->x;
        box[3] = to->x;
    } else {
        box[0] = to->x;
        box[3] = from->x;
    }
    box[1] = low;
    box[4] = at.y;
    if (to->z > from->z) {
        box[2] = from->z;
        box[5] = to->z;
    } else {
        box[2] = to->z;
        box[5] = from->z;
    }
    box[0] -= 0.005f;
    box[2] -= 0.005f;
    box[3] += 0.005f;
    box[5] += 0.005f;
    count = sub_87590(m->room, box, rooms, 30);
    for (i = 0; i < count; i++) {
        Wall *wall = 0;
        Prop *other = 0;
        float y = sub_C3B10(rooms[i], &at, 0.005f, &wall, &other, 0);
        if (y > best) {
            best = y;
            found = wall;
            foundOther = other;
        }
    }
    if (!count) {
        Wall *wall = 0;
        Prop *other = 0;
        float y = sub_A46A0(213, &at, &wall, &other);
        if (y > best) {
            best = y;
            found = wall;
            foundOther = other;
            result = 16;
        }
    }
    if (store || !count) {
        m->floor = best;
        m->wall = found;
        m->carrier = foundOther;
    }
    if (hit)
        hit->floor = found;
    if (old > best)
        to->y = old;
    else {
        result |= 1;
        to->y = best;
    }
    return result;
}

void sub_C4560(int num, ChrMove *m)
{
    if (num != -1) {
        Chr *chr = &g_chrs[num];
        m->num = num;
        m->room = chr->prop->roomNum;
        m->floor = chr->floorHeight;
        m->wall = chr->unkC00;
        m->touched = S32(chr, 0xC1C);
        m->who = S32(chr, 0xC20);
        m->stopped = S32(chr, 0xBF8);
        m->carrier = chr->unkC04;
    } else {
        memset(m, 0, sizeof(*m));
        m->num = -1;
    }
}

/* 1: nothing but one kind of floor (0x800) is near a character that stands on it: four points round it, 0.2 off on each side. The original ends both loops at 3 (cmp, jl), what our compiler makes of i < 2 with i * 2 - 1 */
int sub_C45F0(Chr *chr)
{
    int i, j;
    if (!chr->unkC00 || !(chr->unkC00->unk08 & 0x800))
        return 0;
    for (i = 0; i < 2; i++)
        for (j = 0; j < 2; j++) {
            Vec3 at;
            Prop *prop = chr->prop;
            float y;
            at.x = prop->pos.x;
            at.y = prop->pos.y;
            at.z = prop->pos.z;
            at.x += (i * 2 - 1) * 0.2f;
            at.z += (j * 2 - 1) * 0.2f;
            dword_733084 = 1;
            y = sub_C3E60(&at, dword_53A3C8[chr->type48].unk1C, 0.0f, 0, 0, 0);
            dword_733084 = 0;
            if (y != NOTHING)
                return 0;
        }
    return 1;
}

/* go from one place to another as far as possible; slide: the rest of the way along the wall. 0: free, 6: stopped */
int sub_C4700(ChrMove *m, Vec3 *from, Vec3 *to, float height, float radius, Vec3 *slide, MoveHit *hit, int store, int flags)
{
    float dir[2], box[6];
    MoveHit best, h;
    int rooms[30];
    int i, count, chr, result = 0, who = -1;
    best.t = 1.0f;
    best.piece = 0;
    best.prop = 0;
    if (to->x == from->x && to->z == from->z) {
        if (hit) {
            hit->piece = 0;
            hit->t = 1.0f;
            hit->prop = 0;
        }
        if (store)
            m->stopped = 0;
        if (slide) {
            slide->x = to->x;
            slide->y = to->y;
            slide->z = to->z;
        }
        return 0;
    }
    dir[0] = to->x - from->x;
    dir[1] = to->z - from->z;
    if (to->x > from->x) {
        box[0] = from->x - radius;
        box[3] = to->x + radius;
    } else {
        box[0] = to->x - radius;
        box[3] = from->x + radius;
    }
    box[1] = from->y;
    box[4] = box[1] + height;
    if (to->z > from->z) {
        box[2] = from->z - radius;
        box[5] = to->z + radius;
    } else {
        box[2] = to->z - radius;
        box[5] = from->z + radius;
    }
    sub_C4240(from, radius, dir, &h);
    if (h.t < 1.0f) {
        best.x = h.x;
        best.piece = h.piece;
        best.z = h.z;
        best.t = h.t;
        best.prop = h.prop;
    }
    if (store && m->num >= 0) {
        Chr *mover = &g_chrs[m->num];
        F32(mover, 0x3C) = dir[0];
        F32(mover, 0x40) = dir[1];
        count = sub_87590(m->room, box, rooms, 30);
        for (i = 0; i < count; i++)
            sub_12B4F0(m->num, rooms[i], from, to, height, radius);
    }
    chr = sub_A3AE0(m, box, from, radius, height, dir, &h);
    if (best.t > h.t) {
        best.x = h.x;
        best.piece = h.piece;
        best.z = h.z;
        best.t = h.t;
        who = chr;
        best.prop = h.prop;
    }
    if (best.t < 1.0f) {
        result = 6;
        if (store) {
            m->stopped = 1;
            if (best.prop) {
                struct { Prop *prop; float x, z, t; } push;
                push.prop = g_chrs[m->num].prop;
                push.x = best.x;
                push.z = best.z;
                push.t = best.t;
                if (PTR(best.prop, 0x170))
                    FIELD(PropFn, best.prop, 0x170)(best.prop, &push);
            }
        }
        if (slide) {
            float wx = best.z, wz = 0.0f - best.x, along, len2, rest[2];
            along = wz * dir[1] + wx * dir[0];
            if (along < 0.0f) {
                along = 0.0f - along;
                wx = 0.0f - wx;
                wz = 0.0f - wz;
            }
            wx = best.x * 0.001f + wx;                   /* a little away from the wall */
            wz = best.z * 0.001f + wz;
            len2 = wz * wz + wx * wx;
            if (len2 > 0.0f) {
                float s = ((1.0f - best.t) * along) / len2;
                rest[0] = s * wx;
                rest[1] = s * wz;
            } else {
                rest[1] = 0.0f;
                rest[0] = 0.0f;
            }
            to->x = dir[0] * best.t + from->x;
            to->z = dir[1] * best.t + from->z;
            sub_C4700(m, from, to, height, radius, 0, 0, 0, flags);
            slide->x = to->x + rest[0];
            slide->y = to->y;
            slide->z = to->z + rest[1];
        } else {
            to->x = dir[0] * best.t + from->x;
            to->z = dir[1] * best.t + from->z;
        }
    } else {
        if (store)
            m->stopped = 0;
        if (slide) {
            slide->x = to->x;
            slide->y = to->y;
            slide->z = to->z;
        }
    }
    dword_732F78 = best.x;
    dword_732F7C = best.z;
    if (who >= 0) {
        m->touched = 1;
        m->who = who;
        if (m->num >= 0)
            sub_C3890(m->num, who);
    } else
        m->touched = 0;
    if (hit) {
        hit->piece = best.piece;
        hit->x = best.x;
        hit->z = best.z;
        hit->t = best.t;
        hit->prop = best.prop;
    }
    return result;
}

/* 1: pieces with 0x4000 do not stop this character (players, and some states) */
static __forceinline int passes(ChrMove *m)
{
    if (&g_chrs[m->num] && (g_chrs[m->num].index < g_numPlayers || ((byte_7DE455 == 10 ? g_chrs[m->num].flags10 : g_chrs[m->num].flags18) & 0x18E8)
        || (g_chrs[m->num].flags18 & 0xEFFE000) || (g_chrs[m->num].flags10 & 0x800083C86000)))
        return 1;
    return 0;
}

/* list the pieces of a prop that are in a box */
void sub_C4C80(ChrMove *m, Prop *prop, float *box, int unused)
{
    int count = prop->unk1E4;
    Piece **pieces = prop->unk1F4;
    int parts = prop->obj->shownParts;
    int i;
    for (i = 0; i < count; i++) {
        Piece *p = pieces[i];
        if (p->unk04 & 0x80000000)
            continue;
        if ((p->unk04 & 0x4000) && passes(m))
            continue;
        if (p->unk00 && !(p->unk00 & parts))
            continue;
        if (box[3] > p->minX && p->maxX > box[0] && box[4] > p->a.y && p->b.y > box[1] && box[5] > p->minZ && p->maxZ > box[2]) {
            if (dword_733080 < 64) {
                dword_732E78[dword_733080] = p;
                dword_732F80[dword_733080] = prop;
                dword_733080++;
            } else
                debugNull(-1);
        }
    }
}

void sub_C4DF0(ChrMove *m, float *box, int moving, int flags, int a, int b, int c)
{
    int rooms[30];
    int i, count = sub_87630(m->room, box, rooms, 30);
    dword_733080 = 0;
    if (m->stopped)
        moving = 1;
    for (i = 0; i < count; i++)
        if (!(flags & 2))
            sub_C4C80(m, g_roomObjs[rooms[i]], box, b);
    sub_A3890(m, box, rooms, count, moving, flags, a, b, c);
}

/* list everything that is near the way */
static void sub_C4EC0(Vec3 *from, Vec3 *to, float radius, ChrMove *m, float height, int flags, int a, int b)
{
    float box[6], r = radius * 2.0f;
    if (to->x > from->x) {
        box[0] = from->x - r;
        box[3] = to->x;
    } else {
        box[0] = to->x - r;
        box[3] = from->x;
    }
    box[3] += r;
    box[1] = from->y;
    box[4] = from->y + height;
    if (to->z > from->z) {
        box[2] = from->z - r;
        box[5] = to->z;
    } else {
        box[2] = to->z - r;
        box[5] = from->z;
    }
    box[5] += r;
    sub_C4DF0(m, box, to->x != from->x || to->z != from->z, flags, 1, a, b);
}

/* push a character out of what it is too close to */
static int sub_C4FB0(Vec3 *pos, ChrMove *m, float height, float radius, Vec3 *out, MoveHit *hit, int store, int flags)
{
    float box[6];
    MoveHit best, h;
    int result = 0;
    best.distance = radius;
    best.nearPiece = 0;
    best.nearProp = 0;
    box[0] = pos->x - radius;
    box[3] = radius + pos->x;
    box[1] = pos->y;
    box[4] = height + pos->y;
    box[2] = pos->z - radius;
    box[5] = radius + pos->z;
    sub_C4050(pos, radius, &h);
    if (h.nearProp && best.distance > h.distance && !sub_A3E10(h.nearProp)) {
        best.nearX = h.nearX;
        best.nearZ = h.nearZ;
        best.nearPiece = h.nearPiece;
        best.distance = h.distance;
        best.nearProp = h.nearProp;
    }
    sub_A4330(m, box, pos, radius, height, &h);
    if (h.nearProp && best.distance > h.distance && !sub_A3E10(h.nearProp)) {
        best.nearX = h.nearX;
        best.nearZ = h.nearZ;
        best.nearPiece = h.nearPiece;
        best.distance = h.distance;
        best.nearProp = h.nearProp;
    }
    if (radius > best.distance) {
        result = 10;
        if (store)
            m->stopped = 1;
        if (out) {
            Vec3 to;
            float inside = radius - best.distance;
            float step = dword_4E794C * 0.1f;
            float dx, dz;
            if (step > inside)
                step = inside;
            dx = step * best.nearX;
            dz = step * best.nearZ;
            if (best.nearProp && (S32(FIELD(Prop *, best.nearProp, 0x24), 0x28) & 2)) {
                float ax = inside * best.nearX, az = inside * best.nearZ;
                if (absf(ax) > absf(dx) || absf(az) > absf(dz)) {
                    dx = ax;
                    dz = az;
                }
            }
            to.x = dx + pos->x;
            to.y = pos->y;
            to.z = dz + pos->z;
            if (sub_C4700(m, pos, &to, height, radius, out, 0, 0, flags) & 4)
                sub_C4700(m, &to, out, height, radius, 0, 0, 0, flags);
        }
    } else {
        if (store)
            m->stopped = 0;
        if (out) {
            out->x = pos->x;
            out->y = pos->y;
            out->z = pos->z;
        }
    }
    m->touched = 0;
    if (hit) {
        hit->nearX = best.nearX;
        hit->nearZ = best.nearZ;
        hit->nearPiece = best.nearPiece;
        hit->distance = best.distance;
        hit->nearProp = best.nearProp;
    }
    return result;
}

/* one step: out of the walls, then the way, then the floor */
int sub_C5310(ChrMove *m, Vec3 *from, Vec3 *to, float height, float radius, Vec3 *slide, MoveHit *hit, int store, int flags, int a, int b)
{
    float fromY = from->y, toY = to->y;
    Vec3 start;
    int result;
    sub_C4EC0(from, to, radius, m, height, flags, a, b);
    sub_C4FB0(from, m, height, radius, &start, hit, store, flags);
    result = sub_C4700(m, &start, to, height, radius, slide, hit, store, flags);
    from->y = fromY;
    to->y = toY;
    if (slide)
        to = slide;
    return result | sub_C4350(from, to, m, hit, store);
}

int sub_C53F0(int num, Vec3 *from, Vec3 *to, float height, float radius, Vec3 *slide, MoveHit *hit, int store, int flags, int a, int b)
{
    ChrMove m;
    Chr *chr = &g_chrs[num];
    int result;
    sub_C4560(num, &m);
    result = sub_C5310(&m, from, to, height, radius, slide, hit, store, flags, a, b);
    if (num != -1) {
        chr->floorHeight = m.floor;
        chr->unkC00 = m.wall;
        S32(chr, 0xC1C) = m.touched;
        S32(chr, 0xC20) = m.who;
        S32(chr, 0xBF8) = m.stopped;
        chr->unkC04 = m.carrier;
    }
    return result;
}

int sub_C5A50(int num, Vec3 *from, Vec3 *to, float height, float radius, Vec3 *slide, int *hit, int store, int flags)
{
    return sub_C53F0(num, from, to, height, radius, slide, (MoveHit *)hit, store, flags, 0, 0);
}

/* the same with sliding along the walls, up to three times for the players */
/* FORM UNCERTAIN: each difference between two places is a pair of its own, as the PS2 demo of the same game stores them; both new ones, push and ahead, are needed, and the original keeps
   neither in memory. That the arm of the other characters restores touched and who itself and returns is taken from two builds of Second Sight (June and July 2004), which have that code
   twice; this one shows one copy. inv is a guess */
int sub_C54A0(ChrMove *m, Vec3 *from, Vec3 *to, float height, float radius, MoveHit *hit, int store, int flags, int a, int b)
{
    float floor = m->floor;
    Wall *wall = m->wall;
    float toY = to->y;
    int touched, who, result, blocked = 0, slid = 0;
    float way[2], normal[2];
    Vec3 start, begin, goal, next, last;
    float limit, x, y, z;

    if (m->num == -1)
        floor = sub_C3E60(from, height, radius, &wall, 0, 0);
    way[0] = to->x - from->x;
    way[1] = to->z - from->z;
    begin.x = from->x;
    begin.y = from->y;
    begin.z = from->z;
    goal.x = to->x;
    goal.z = to->z;
    sub_C4EC0(from, to, radius, m, height, flags, a, b);
    sub_C4FB0(from, m, height, radius, &start, hit, store, flags);
    result = sub_C4700(m, &start, to, height, radius, &next, hit, store, flags);
    touched = m->touched;
    who = m->who;
    if (m->num >= g_numPlayers) {
        if ((result & 2) && (to->x != next.x || to->z != next.z)) {
            next.y = toY;
            result |= sub_C4700(m, to, &next, height, radius, 0, 0, store, flags);
        }
        to->x = next.x;
        to->y = next.y;
        to->z = next.z;
        result |= sub_C4350(&begin, to, m, hit, store);
        if (touched && !m->touched) {
            m->touched = touched;
            m->who = who;
        }
        return result;
    }
    if ((result & 2) && (to->x != next.x || to->z != next.z)) {
        float push[2];
        if (result & 4) {
            normal[0] = dword_732F78;
            blocked = 1;
            normal[1] = dword_732F7C;
        }
        push[0] = next.x - to->x;
        push[1] = next.z - to->z;
        if (push[0] * way[0] + push[1] * way[1] > 0.0f) {
            next.y = toY;
            result |= sub_C4700(m, to, &next, height, radius, &last, 0, store, flags);
            if ((result & 2) && (next.x != last.x || next.z != last.z)) {
                float side[2];
                side[0] = last.x - next.x;
                side[1] = last.z - next.z;
                if (side[0] * way[0] + side[1] * way[1] > 0.0f) {
                    float ahead[2], along, inv;

                    inv = 1.0f / (float)sqrt(side[0] * side[0] + side[1] * side[1]);
                    side[0] *= inv;
                    side[1] *= inv;
                    ahead[0] = goal.x - next.x;
                    ahead[1] = goal.z - next.z;
                    along = ahead[0] * side[0] + ahead[1] * side[1];
                    if (along > 0.0f) {
                        last.x = along * side[0] + next.x;
                        last.z = along * side[1] + next.z;
                        last.y = toY;
                        result |= sub_C4700(m, &next, &last, height, radius, 0, 0, store, flags);
                        next.x = last.x;
                        next.z = last.z;
                        slid = 1;
                    }
                }
            }
            next.y = last.y;
        }
    }
    to->x = next.x;
    to->y = next.y;
    to->z = next.z;
    result |= sub_C4350(&begin, to, m, hit, store);
    x = from->x - to->x;
    y = from->y - to->y;
    z = from->z - to->z;
    if ((result & 4) && blocked && normal[1] * dword_732F7C + normal[0] * dword_732F78 < 0.9f)
        limit = 0.0001f;
    else
        limit = slid ? 0.000001f : 0.00001f;
    if (x * x + y * y + z * z < limit * dword_4E794C * dword_4E794C && from->y > floor - 2.0f) {
        to->x = from->x;                        /* too little: stay */
        to->y = from->y;
        to->z = from->z;
        if (wall) {
            m->floor = floor;
            m->wall = wall;
            to->y = floor;
            if (hit)
                hit->floor = wall;
            if (toY > to->y)
                to->y = toY;
            else
                result |= 1;
        }
    }
    if (touched && !m->touched) {
        m->touched = touched;
        m->who = who;
    }
    return result;
}

int sub_C5A90(int num, Vec3 *from, Vec3 *to, float height, float radius, MoveHit *hit, int store, int flags, int a, int b)
{
    ChrMove m;
    int result;
    sub_C4560(num, &m);
    result = sub_C54A0(&m, from, to, height, radius, hit, store, flags, a, b);
    if (num != -1 && store) {
        Chr *chr = &g_chrs[num];
        chr->floorHeight = m.floor;
        chr->unkC00 = m.wall;
        S32(chr, 0xC1C) = m.touched;
        S32(chr, 0xC20) = m.who;
        S32(chr, 0xBF8) = m.stopped;
        chr->unkC04 = m.carrier;
        if (num >= g_numPlayers)
            S32(chr, 0x2C) |= 0x800;
    }
    return result;
}

int sub_C5B50(int chr, Vec3 *from, Vec3 *to, float height, float radius, int hit, int store, int flags)
{
    return sub_C5A90(chr, from, to, height, radius, (MoveHit *)hit, store, flags, 0, 0);
}
