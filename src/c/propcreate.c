#include <string.h>
#include "actors.h"
#include "effects.h"
#include "game.h"
#include "maths.h"
#include "rooms.h"
#include "propwall.h"
#include "model.h"
#include "level.h"
#include "net.h"
#include "nearby.h"
#include "cpu.h"
#include "drawcalls.h"
#include "gamecalls.h"

/* making props: slots, models, bounds and rooms */

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MODEL_DEF(model) (&dword_791D4C[word_78B860[model]])

/* the prop with this tick stagger, normally the one in that slot */
Prop *sub_9E3C0(int n)
{
    Prop *p;
    int i;
    if (n < 0)
        return 0;
    p = &g_props[n];
    if (!(p->flags & 0x80000000) && p->unk088 == n)
        return p;
    for (i = 0; i < dword_7B4FAC; i++)
        if (!(g_props[i].flags & 0x80000000) && g_props[i].unk088 == n)
            return &g_props[i];
    return 0;
}

__inline int lastFreeNumber(void)
{
    int n;
    for (n = dword_72F5E4 - 1; n >= 0; n--)
        if (!sub_9E3C0(n))
            return n;
    return -1;
}

/* a free slot */
Prop *sub_9EE00(void)
{
    Prop *p = 0;
    int n = -1;
    if (!dword_7B65B8) {
        p = &g_props[dword_7B4FAC];
        n = dword_7B4FAC++;
    } else {
        int i;
        for (i = 0; !p && i < dword_7B4FAC; i++) {
            if (g_props[i].flags & 0x80000000) {
                p = &g_props[i];
                n = i;
            }
        }
        if (!p) {
            p = &g_props[dword_7B4FAC];
            n = dword_7B4FAC++;
            dword_7B65B8 = 0;
        } else {
            dword_7B65B8--;
            p->flags = 0;
        }
    }
    p->unk088 = -1;
    if (sub_9E3C0(n))
        n = lastFreeNumber();
    p->unk088 = n;
    p->next = 0;
    return p;
}


__inline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

/* turns a box: its centre by the matrix, its half size by the absolute values of the matrix */
void sub_9E840(void *matrix, Vec3 *half, Vec3 *centre)
{
    Mtx *m = matrix;
    Mtx a;
    matTransformPoint(m, centre);
    a.m[0][0] = absf(m->m[0][0]);
    a.m[0][1] = absf(m->m[0][1]);
    a.m[0][2] = absf(m->m[0][2]);
    a.m[1][0] = absf(m->m[1][0]);
    a.m[1][1] = absf(m->m[1][1]);
    a.m[1][2] = absf(m->m[1][2]);
    a.m[2][0] = absf(m->m[2][0]);
    a.m[2][1] = absf(m->m[2][1]);
    a.m[2][2] = absf(m->m[2][2]);
    a.m[3][0] = 0.0f;
    a.m[3][1] = 0.0f;
    a.m[3][2] = 0.0f;
    matTransformPoint(&a, half);
}

__inline Mtx *objGetMatrix(ObjInst *obj, signed char n)
{
    return n >= 0 ? (Mtx *)(obj->mtx + n * 16) : 0;
}

/* half size and centre of the box round all parts of a prop */
void sub_9EB60(Prop *p, Vec3 *half, Vec3 *centre)
{
    ObjInst *obj = p->obj;
    RoomModel *model = MODEL(obj);
    RoomMesh *parts = (RoomMesh *)model - model->numParts;
    int i, k;
    Vec3 low, high;
    low.x = low.y = low.z = 8.5070587e37f;
    high.x = high.y = high.z = -8.5070587e37f;
    for (i = 0; i < MODEL(p->obj)->numParts; i++) {
        RoomMesh *part = &parts[i];
        int posed;
        if (part->centre.x == 3.4028235e38f)
            continue;
        posed = (p->flags & 8) && model->numMatrices > 0 && !(p->flags & 0x100);
        for (k = 0; k < 3; k++) {
            Mtx *m = 0;
            float x0, y0, z0, x1, y1, z1;
            centre->x = part->centre.x;
            centre->y = part->centre.y;
            centre->z = part->centre.z;
            half->x = part->half.x;
            half->y = part->half.y;
            half->z = part->half.z;
            if (posed) {
                switch (k) {        /* the part's own matrix, then those of two parts it refers to */
                case 0:
                    m = objGetMatrix(obj, part->matrix);
                    break;
                case 1:
                    if (part->child >= 0)
                        m = objGetMatrix(obj, parts[part->child].matrix);
                    break;
                case 2:
                    if (part->parent >= 0)
                        m = objGetMatrix(obj, parts[part->parent].matrix);
                    break;
                }
            }
            if (m)
                sub_9E840(m, half, centre);
            else if (k > 0)
                continue;
            x0 = centre->x - half->x;
            y0 = centre->y - half->y;
            z0 = centre->z - half->z;
            x1 = centre->x + half->x;
            y1 = centre->y + half->y;
            z1 = centre->z + half->z;
            low.x = MIN(low.x, x0);
            low.y = MIN(low.y, y0);
            low.z = MIN(low.z, z0);
            high.x = MAX(high.x, x1);
            high.y = MAX(high.y, y1);
            high.z = MAX(high.z, z1);
        }
    }
    half->x = (high.x - low.x) * 0.5f;
    half->y = (high.y - low.y) * 0.5f;
    half->z = (high.z - low.z) * 0.5f;
    centre->x = half->x + low.x;
    centre->y = half->y + low.y;
    centre->z = half->z + low.z;
}


/* loads a model if it is not there yet */
void *sub_9F490(Prop *p, int model)
{
    ModelInfo *t = MODEL_DEF(model);
    if (!t->header) {
        if (t->kind == 16)
            sub_8E3D0(0);
        t->header = sub_96410(t->tex0, model);
        if (t->kind == 16)
            sub_8E3D0(1);
        t->unk20 = 0;
    }
    if (!(t->flags & 0x4000000))
        sub_8E9D0(sub_97C00(p, t));
    return t->header;
}

int *sub_9F510(Prop *p, int model)
{
    ModelInfo *t = MODEL_DEF(model);
    void *obj;
    if (!t->header) {
        if (t->kind == 16)
            sub_8E3D0(0);
        t->header = sub_96410(t->tex0, model);
        if (t->kind == 16)
            sub_8E3D0(1);
        t->unk20 = 0;
    }
    obj = sub_97C00(p, t);
    if (p->def->flags & 0x10)
        sub_966E0(obj, 1, 0.0f);
    return obj;
}


/* the animations of one prop for another with the same model */
void sub_9F850(Prop *dst, Prop *src)
{
    dst->obj->slot[0] = src->obj->slot[0];
    dst->obj->slot[1] = src->obj->slot[1];
    dst->obj->blend = src->obj->blend;
    dst->obj->blendPart = src->obj->blendPart;
    dst->obj->unk1A0 = src->obj->unk1A0;
    dst->obj->unk1A4 = src->obj->unk1A4;
    dst->obj->unk18C[2] = src->obj->unk18C[2];
    dst->obj->unk18C[1] = src->obj->unk18C[1];
}

/* what a prop does and looks like, for the one that takes its place */
void sub_9F900(Prop *dst, Prop *src)
{
    int i;
    dst->unk0A8.x = src->unk0A8.x;
    dst->unk0A8.y = src->unk0A8.y;
    dst->unk0A8.z = src->unk0A8.z;
    dst->unk0B4 = src->unk0B4;
    dst->unk0B8 = src->unk0B8;
    dst->unk0BC = src->unk0BC;
    dst->unk0C4 = src->unk0C4;
    dst->unk0CC = src->unk0CC;
    dst->unk0D0 = src->unk0D0;
    dst->unk0D4.x = src->unk0D4.x;
    dst->unk0D4.y = src->unk0D4.y;
    dst->unk0D4.z = src->unk0D4.z;
    dst->prevPos.x = src->prevPos.x;
    dst->prevPos.y = src->prevPos.y;
    dst->prevPos.z = src->prevPos.z;
    dst->prevAngles[0] = src->prevAngles[0];
    dst->prevAngles[1] = src->prevAngles[1];
    dst->prevAngles[2] = src->prevAngles[2];
    dst->unk031 = src->unk031;
    dst->unk032 = src->unk032;
    memcpy(&dst->unk2B4, &src->unk2B4, 36);
    for (i = 0; i < 9; i++)
        dst->closestLight[i] = src->closestLight[i];
    dst->obj->shownParts = src->obj->shownParts;
    sub_9F850(dst, src);
}

/* the light on it */
void sub_9FAA0(Prop *dst, Prop *src)
{
    int i;
    dst->obj->lamp[0] = src->obj->lamp[0];
    dst->obj->lamp[1] = src->obj->lamp[1];
    for (i = 0; i < 2; i++) {
        int j;
        for (j = 0; j < 3; j++) {
            ((float *)&dst->obj->lampPos[i])[j] = ((float *)&src->obj->lampPos[i])[j];
            ((float *)&dst->obj->lampColour[i])[j] = ((float *)&src->obj->lampColour[i])[j];
        }
    }
    *(int *)dst->obj->plain = *(int *)src->obj->plain;
    dst->obj->unk184[1] = src->obj->unk184[1];
}

/* finds the rooms a prop touches */
void sub_9FBE0(Prop *p)
{
    float box[6];
    int i, found;
    if (dword_79094C == 101 || dword_79094C == 102) {
        p->roomNum = 0;
        p->rooms[0] = 0;
        p->numRooms = 0;
        return;
    }
    if (p->kind == 2) {
        p->roomNum = p->rooms[0] = p->modelNum - 2311;
        p->numRooms = 1;
        return;
    }
    if (p->flags & 0x20000)
        return;
    if (p->roomNum > 200) {
        p->rooms[0] = p->roomNum;
        p->numRooms = 1;
        return;
    }
    box[0] = p->pos.x + p->centre.x - p->unk1C0.x;
    box[3] = p->pos.x + p->centre.x + p->unk1C0.x;
    box[1] = p->pos.y + p->centre.y - p->unk1C0.y;
    box[4] = p->pos.y + p->centre.y + p->unk1C0.y;
    box[2] = p->pos.z + p->centre.z - p->unk1C0.z;
    box[5] = p->pos.z + p->centre.z + p->unk1C0.z;
    p->numRooms = bgFindRooms(0, (Vec3 *)box, p->rooms, 10);
    found = 0;
    for (i = 0; i < p->numRooms; i++) {
        found = p->rooms[i] == p->roomNum;
        if (found)
            break;
    }
    if ((!p->roomNum && p->numRooms > 0) || !found)
        p->roomNum = p->rooms[0];
}


/* finds what a prop stands on (0x21C) and its height (0x218) */
void sub_9FD60(Prop *p)
{
    if (p->roomNum >= 202 && p->roomNum < 206) {
        Player *player = &g_players[sub_356800(p->roomNum - 202)];
        p->unk21C = player->prop->chr->unkC00;
        return;
    }
    if (p->parent) {
        sub_9FD60(p->parent->prop);
        p->unk21C = p->parent->prop->unk21C;
        return;
    }
    if (p->kind == 8) {
        p->unk21C = p->chr->unkC00;
        return;
    }
    if (p->roomNum > 0 && p->roomNum <= 200) {
        Wall *hit = 0;
        int i;
        float height;
        Vec3 pos;
        Wall **b = (Wall **)sub_87840(p->roomNum, 1);
        pos.x = p->pos.x;
        pos.y = p->centre.y + p->pos.y;
        pos.z = p->pos.z;
        height = sub_C38F0(sub_87800(p->roomNum, 1), b, g_roomObjs[p->roomNum]->obj->shownParts, &pos, 0.0f, &hit);
        if (!hit)
            for (i = 0; i < p->numRooms && !hit; i++)
                if (p->rooms[i] != p->roomNum) {
                    b = (Wall **)sub_87840(p->rooms[i], 1);
                    height = sub_C38F0(sub_87800(p->rooms[i], 1), b, g_roomObjs[p->rooms[i]]->obj->shownParts, &pos, 0.0f, &hit);
                }
        if (hit) {
            p->unk21C = hit;
            p->unk218 = height;
        }
    }
}

#define playerSeesRoom(p, room) ((p) < g_numViews ? g_views[p].roomVisible[room] : 0)

/* of the rooms each prop touches, chooses the visible one that is nearest to the view */
void sub_9FF10(void)
{
    int i, k;
    for (i = 0; i < dword_7B4FAC; i++) {
        Prop *p = &g_props[i];
        if (!(p->flags & 0xC0000000)) {
            if (p->numRooms <= 1)
                p->roomNum = p->rooms[0];
            else {
                int best = 999, room = 0;
                for (k = 0; k < p->numRooms; k++) {
                    int r = p->rooms[k];
                    int depth = dword_7B0CC0->roomInfo[r].distance;
                    if (depth < best && depth >= 0 && playerSeesRoom(dword_7B0CC0->num, r)) {
                        best = depth;
                        room = r;
                    }
                }
                if (room > 0)
                    p->roomNum = room;
                else
                    p->roomNum = p->rooms[0];
            }
        }
    }
}

static __inline int listHas(void **list, int n, void *p)
{
    int i;

    for (i = 0; i < n; i++)
        if (list[i] == p)
            return 1;
    return 0;
}

/* appends the props of a room whose bounds touch a box, and the room itself unless bit 1 of skipKinds is set */
int sub_A2EE0(int room, float *box, void **list, int first, int max, int skipKinds)
{
    int n = first;
    int count = dword_7B54E0[room], i;
    Prop **props = dword_7B5F00[room];
    if (n >= max)
        return n;
    if (!(skipKinds & 2)) {
        list[n++] = g_roomObjs[room];
        if (n >= max)
            return n;
    }
    for (i = 0; i < count; i++) {
        Prop *p = props[i];
        if (p->obj && !(p->flags & 0x80000000) && (p->flags & 0x60) && !(p->flags & 0x100) && !(p->kind & skipKinds)) {
            float x = p->centre.x + p->pos.x, y = p->centre.y + p->pos.y, z = p->centre.z + p->pos.z;
            if (box[0] > p->unk1C0.x + x || x - p->unk1C0.x > box[3] || box[1] > p->unk1C0.y + y
                || y - p->unk1C0.y > box[4] || box[2] > p->unk1C0.z + z || z - p->unk1C0.z > box[5])
                continue;
            if (p->numRooms > 1 && listHas(list, n, p))
                continue;
            list[n++] = p;
            if (n >= max)
                return n;
        }
    }
    return n;
}

int   bgStreamEntryLoaded(int model);
float sub_BE9E0(Prop *p);

/* bounds of a character: a cube around its root */
static int sub_9EAB0(Prop *p)
{
    int done = 0;
    if (p->kind == 8 || p->kind == 0x1000) {
        float r = sub_8E5F0(p->obj->model);
        if (p->flags & 0x100) {
            p->centre.x = 0.0f;
            p->centre.y = 0.8f;
            p->centre.z = 0.0f;
        } else {
            p->centre.x = p->obj->mtx[12];
            p->centre.y = p->obj->mtx[13];
            p->centre.z = p->obj->mtx[14];
        }
        p->unk1C0.x = r;
        p->unk1C0.y = r;
        p->unk1C0.z = r;
        done = 1;
    }
    return done;
}

/* centre and half of the size of a box between two corners. One function with pointers: in sub_A6530 the original keeps the height of a box on the stack and
   the largest z in a register (0xA66D2, 0xA66F3), written out it is the other way round, and it reads half again behind the stores to centre (0xA678B, 0xA679F).
   Only chosen: the name */
static __inline void boxCentre(Vec3 *centre, Vec3 *half, Vec3 *min, Vec3 *max)
{
    half->x = (max->x - min->x) * 0.5f;
    half->y = (max->y - min->y) * 0.5f;
    half->z = (max->z - min->z) * 0.5f;
    centre->x = half->x + min->x;
    centre->y = half->y + min->y;
    centre->z = half->z + min->z;
}

/* bounds of a prop relative to its position: centre and half of the size */
void sub_A6530(Prop *p)
{
    Vec3 half, centre;
    Mtx m;
    if (!bgStreamEntryLoaded(p->modelNum))
        return;
    if (!(p->flags & 0x200000) && p->obj->model->numMatrices > 0) {
        if (sub_9EAB0(p))
            return;
        if (!(p->flags & 0x100))
            return;
    }
    if (propCallHandler(p, 5, 0))
        return;
    if (p->handler[11]) {
        p->handler[11](p, 0);
        return;
    }
    sub_9EB60(p, &half, &centre);
    sub_A14B0(&m, p, 0, 0);
    sub_9E840(&m, &half, &centre);
    if (p->data && p->kind == 0x40) {
        float s = sub_BE9E0(p);
        centre.x *= s;
        centre.y *= s;
        centre.z *= s;
        half.x *= s;
        half.y *= s;
        half.z *= s;
    }
    p->centre.x = centre.x;
    p->centre.y = centre.y;
    p->centre.z = centre.z;
    p->unk1C0.x = half.x;
    p->unk1C0.y = half.y;
    p->unk1C0.z = half.z;
    if (p->unk1E4 > 0) {
        Vec3 min, max;
        int i;
        min.x = centre.x - half.x;
        min.y = centre.y - half.y;
        min.z = centre.z - half.z;
        max.x = centre.x + half.x;
        max.y = centre.y + half.y;
        max.z = centre.z + half.z;
        for (i = 0; i < p->unk1E4; i++) {
            char *a = (char *)p->unk1F4[i];
            float x = F32(a, 0x08) - p->pos.x;
            float y = F32(a, 0x0C) - p->pos.y;
            float top = F32(a, 0x18) - p->pos.y;
            float z = F32(a, 0x10) - p->pos.z;
            if (min.x > x)
                min.x = x;
            if (x > max.x)
                max.x = x;
            if (min.y > y)
                min.y = y;
            if (top > max.y)
                max.y = top;
            if (min.z > z)
                min.z = z;
            if (z > max.z)
                max.z = z;
        }
        boxCentre(&p->centre, &p->unk1C0, &min, &max);
    }
}

/* moves the prop's copies of its outlines to where it is; usePart: with the matrix of the part first */
/* The point behind the last one gets the place of the first and, in its other fields, that of the second */
void sub_A6290(Prop *p, int usePart)
{
    Mtx m;
    int i, k, n;
    unsigned int j;
    if (!p->numUnk1F0)
        return;
    n = 0;
    sub_A14B0(&m, p, 1, 0);
    for (i = 0; i < MODEL(p->obj)->numParts; i++) {
        RoomMesh *part = PART(p->obj, i);
        for (k = 0; k < part->unk50; k++) {
            Wall *src = part->unk7C[k];
            Wall *w = p->unk1F0[n];
            WallPoint *last;
            w->numPoints = src->numPoints;
            w->unk04 = src->unk04;
            w->unk08 = src->unk08;
            last = &w->points[w->numPoints];
            last->pos.x = w->points[0].pos.x;
            last->pos.y = w->points[0].pos.y;
            last->pos.z = w->points[0].pos.z;
            last->vec0C.x = w->points[1].pos.x;                 /* not the rest of the first point: 0xA633A */
            last->vec0C.y = w->points[1].pos.y;
            last->vec0C.z = w->points[1].pos.z;
            n++;
            w->minX = 3.4028235e38f;
            w->minZ = 3.4028235e38f;
            w->maxX = -3.4028235e38f;
            w->maxZ = -3.4028235e38f;
            for (j = 0; j < w->numPoints; j++) {
                Vec3 dir;
                w->points[j].pos.x = src->points[j].pos.x;
                w->points[j].pos.y = src->points[j].pos.y;
                w->points[j].pos.z = src->points[j].pos.z;
                dir.x = src->points[j].unk0C;
                dir.y = 0.0f;
                dir.z = src->points[j].unk10;
                if (usePart) {
                    int number = part->matrix;
                    matTransformPoint((Mtx *)p->obj->mtx + number, &w->points[j].pos);
                    matRotateVec((Mtx *)p->obj->mtx + number, &dir);
                }
                matTransformPoint(&m, &w->points[j].pos);
                matRotateVec(&m, &dir);
                w->points[j].unk0C = dir.x;
                w->points[j].unk10 = dir.z;
                if (w->minX > w->points[j].pos.x)
                    w->minX = w->points[j].pos.x;
                if (w->points[j].pos.x > w->maxX)
                    w->maxX = w->points[j].pos.x;
                if (w->minZ > w->points[j].pos.z)
                    w->minZ = w->points[j].pos.z;
                if (w->points[j].pos.z > w->maxZ)
                    w->maxZ = w->points[j].pos.z;
            }
        }
    }
}


/* is the prop in more than one room? */
int sub_9E790(Prop *p)
{
    float box[6];
    box[0] = p->centre.x - p->unk1C0.x;
    box[3] = p->unk1C0.x + p->centre.x;
    box[1] = p->centre.y - p->unk1C0.y;
    box[4] = p->unk1C0.y + p->centre.y;
    box[2] = p->centre.z - p->unk1C0.z;
    box[5] = p->unk1C0.z + p->centre.z;
    return bgCountRooms(p->roomNum, box) > 1;
}


Prop *sub_A6EC0(int kind, int model, Vec3 *pos, Vec3 *rot, int arg, void *setup)
{
    ModelInfo *t = MODEL_DEF(model);
    Prop *p = sub_A6880(model, pos, rot);
    if (!p)
        return p;
    p->kind = kind;
    if (dword_79094C != 102)
        propCallHandler(p, 0, (void *)arg);
    sub_6B060(p, setup);
    if (kind != 0x100000 && t->created)
        t->created(p, (int)setup);
    if (!sub_12E30(p, 2) && MODEL_DEF(p->modelNum)->unk1C != -1) {
        p->handlerTime = dword_7DE318;
        p->handler[2] = (PropHandler)sub_5CEF0;
    }
    return p;
}

Prop *sub_A6FD0(int model, Vec3 *pos, Vec3 *rot, int arg, void *setup)
{
    ModelInfo *t = MODEL_DEF(model);
    Prop *p = sub_A6880(model, pos, rot);
    p->kind = 128;
    if (dword_79094C != 102)
        propCallHandler(p, 0, (void *)arg);
    if (t->created)
        t->created(p, (int)setup);
    if (!sub_12E30(p, 2) && p->def->unk1C != -1) {
        p->handlerTime = dword_7DE318;
        p->handler[2] = (PropHandler)sub_5CEF0;
    }
    return p;
}

void sub_D6A70(void), sub_91390(void);

#define NO_ROOM 213                             /* the last place of the two lists of props: those that are in no room (guess) */

/* tests a ray against one prop; returns the nearest prop so far and fills in the point, normal and squared distance */
Prop *sub_A2CD0(Prop *p, Vec3 *from, Vec3 *dir, Vec3 *way, Vec3 *to, int endless, Prop *best, Vec3 *pos, Vec3 *normal, float *dist, int flags, PropHits *hits)
{
    int carries = 0;
    float saved = 3.4028235e38f;
    Vec3 hitPos, hitNormal;
    int hit;
    if (best) {
        if (best->parent == p->obj)
            return best;
        if (p->parent == best->obj) {
            carries = 1;
            saved = *dist;
            *dist = 3.4028235e38f;
        }
    }
    if (p->kind == 8) {
        if ((flags & 4) && (p->chr->flags24 & 8))
            goto done;
        hit = sub_D9760(p, from, way, to, endless, &hitPos, &hitNormal, flags);
    } else
        hit = sub_919D0(p->obj, from, dir, endless, &hitPos, &hitNormal, flags);
    if (hit) {
        float dx = hitPos.x - from->x, dy = hitPos.y - from->y, dz = hitPos.z - from->z;
        float d2 = dz * dz + dy * dy + dx * dx;
        if (*dist > d2) {
            if (p->kind == 8)
                sub_D6A70();
            else
                sub_91390();
            pos->x = hitPos.x;
            pos->y = hitPos.y;
            pos->z = hitPos.z;
            normal->x = hitNormal.x;
            normal->y = hitNormal.y;
            normal->z = hitNormal.z;
            *dist = d2;
            best = p;
            if (hits && hits->count)
                sub_128E90(hits, d2);
        }
    }
done:
    if (carries == 1)
        *dist = saved;
    if (!(p->kind & 0x3841C38) && hits)
        if (sub_128C60(p, from, dir, endless, hits, pos, normal, dist))
            return p;
    return best;
}

#define FAR 3.4028235e38f

/* a ray against the outline of a prop: each piece is an upright rectangle, tested as two triangles, from the front only. Returns 1 and the nearest
   point; shotsOnly: only pieces with one of the flags 0x3000 */
static int sub_A3140(Prop *prop, Vec3 *from, Vec3 *way, int endless, Vec3 *pos, Vec3 *normal, Piece **piece, int shotsOnly)
{
    Vec3 bestPos = { 0.0f, 0.0f, 0.0f }, bestNormal = { 0.0f, 1.0f, 0.0f };
    float best = FAR;
    Piece *found = 0;
    int count = prop->unk1E4;
    Piece **pieces = prop->unk1F4;
    int i;

    for (i = 0; i < count; i++) {
        Piece *p = pieces[i];
        Vec3 aLow, aHigh, bLow, bHigh, at, n;

        if (shotsOnly && !(p->unk04 & 0x3000))
            continue;
        if (p->unk00 && !(p->unk00 & prop->obj->shownParts))
            continue;
        if (!endless) {                                 /* both ends of the way on the same side of it */
            if (p->minX > from->x && p->minX > from->x + way->x)
                continue;
            if (from->x > p->maxX && from->x + way->x > p->maxX)
                continue;
            if (p->a.y > from->y && p->a.y > from->y + way->y)
                continue;
            if (from->y > p->b.y && from->y + way->y > p->b.y)
                continue;
            if (p->minZ > from->z && p->minZ > from->z + way->z)
                continue;
            if (from->z > p->maxZ && from->z + way->z > p->maxZ)
                continue;
        }
        aLow.x = aHigh.x = p->a.x;
        bHigh.x = bLow.x = p->b.x;
        aLow.y = bLow.y = p->a.y;
        aHigh.y = bHigh.y = p->b.y;
        aLow.z = aHigh.z = p->a.z;
        bHigh.z = bLow.z = p->b.z;
        if ((sub_477B0(from, way, &aLow, &aHigh, &bHigh, &at, &n) && !(way->x * n.x + way->y * n.y + way->z * n.z > 0.0f))
                || (sub_477B0(from, way, &bHigh, &bLow, &aLow, &at, &n) && !(way->x * n.x + way->y * n.y + way->z * n.z > 0.0f))) {
            float dx = at.x - from->x, dy = at.y - from->y, dz = at.z - from->z;
            float square = dz * dz + dy * dy + dx * dx;

            if (best > square) {
                bestPos.x = at.x;
                bestPos.y = at.y;
                bestPos.z = at.z;
                bestNormal.x = n.x;
                bestNormal.y = n.y;
                bestNormal.z = n.z;
                best = square;
                found = p;
            }
        }
    }
    if (best != FAR) {
        if (pos) {
            pos->x = bestPos.x;
            pos->y = bestPos.y;
            pos->z = bestPos.z;
            normal->x = bestNormal.x;
            normal->y = bestNormal.y;
            normal->z = bestNormal.z;
        }
        if (piece)
            *piece = found;
        return 1;
    }
    return 0;
}

/* the nearest outline that a ray hits in a room, of the room itself and of its props; returns the prop, and the piece in hit. flags: kinds that
   do not count */
/* FORM UNCERTAIN: the end of the ray is worked out at the head and read by nobody. Shown: a value lies in the word of pos (0xA36E7, 0xA3803), and our compiler gives that word away only
   in texts that use pos on every way before; made from way alone it does not. That the use was the end of the ray is a guess from 0xA7A00, which has the same head and reads it;
   the root of that head is worked out here too and read by nobody (0xA358F). Set behind the root it gives the same bytes */
Prop *sub_A3500(int room, Vec3 *pos, Vec3 *way, int endless, Vec3 *hitPos, Vec3 *hitNormal, Piece **hit, int flags)
{
    Vec3 bestPos = { 0.0f, 0.0f, 0.0f }, bestNormal = { 0.0f, 0.0f, 0.0f };
    float best = FAR;
    Prop *found = 0;
    Piece *foundPiece = 0, *piece;
    Vec3 at, normal, to, unit;
    float square;
    int i;

    to.x = way->x + pos->x;
    to.y = way->y + pos->y;
    to.z = way->z + pos->z;
    unit.x = way->x;
    unit.y = way->y;
    unit.z = way->z;
    square = unit.z * unit.z + unit.y * unit.y + unit.x * unit.x;
    if (square > 0.0000001f) {                          /* nobody reads the direction in the original either */
        float scale = divSqrt(1.0f, square);

        unit.x = scale * unit.x;
        unit.y = scale * unit.y;
        unit.z = scale * unit.z;
    }
    if (!endless)
        best = way->z * way->z + way->y * way->y + way->x * way->x;
    if (room <= g_numRooms) {
        Prop *prop = g_roomObjs[room];

        if ((prop->flags & 0x20) && !(prop->kind & flags) && sub_A3140(prop, pos, way, endless, &at, &normal, &piece, 0)) {
            float dx = at.x - pos->x, dy = at.y - pos->y, dz = at.z - pos->z;
            float d = dz * dz + dy * dy + dx * dx;

            if (best > d) {
                bestPos.x = at.x;
                bestPos.y = at.y;
                bestPos.z = at.z;
                bestNormal.x = normal.x;
                bestNormal.y = normal.y;
                bestNormal.z = normal.z;
                best = d;
                found = prop;
                foundPiece = piece;
            }
        }
    }
    flags |= 0x2000070;
    for (i = 0; i < dword_7B54E0[room]; i++) {
        Prop *prop = dword_7B5F00[room][i];
        Vec3 at, normal;
        Piece *piece;

        if ((prop->def->flags & 6) && (prop->flags & 0x20) && !(prop->flags & 0x100) && !(prop->kind & flags) && prop->unk1F4
                && sub_A3140(prop, pos, way, endless, &at, &normal, &piece, 0)) {
            float dx = at.x - pos->x, dy = at.y - pos->y, dz = at.z - pos->z;
            float d = dz * dz + dy * dy + dx * dx;

            if (best > d) {
                bestPos.x = at.x;
                bestPos.y = at.y;
                bestPos.z = at.z;
                bestNormal.x = normal.x;
                bestNormal.y = normal.y;
                bestNormal.z = normal.z;
                best = d;
                found = prop;
                foundPiece = piece;
            }
        }
    }
    if (found) {
        if (hitPos) {
            hitPos->x = bestPos.x;
            hitPos->y = bestPos.y;
            hitPos->z = bestPos.z;
        }
        if (hitNormal) {
            hitNormal->x = bestNormal.x;
            hitNormal->y = bestNormal.y;
            hitNormal->z = bestNormal.z;
        }
        if (hit)
            *hit = foundPiece;
    }
    return found;
}

/* the nearest prop that a ray hits in a room: the room itself, its props, and those that are in no room. outlines & 0x40: their outlines, too */
Prop *sub_A7A00(int room, Vec3 *from, Vec3 *dir, int endless, Vec3 *pos, Vec3 *normal, int kinds, int flags, PropHits *hits)
{
    Vec3 bestPos = { 0.0f, 0.0f, 0.0f }, bestNormal = { 0.0f, 0.0f, 0.0f };
    float best = FAR, square;
    Prop *found = 0;
    Vec3 to, unit;
    int i;

    to.x = dir->x + from->x;
    to.y = dir->y + from->y;
    to.z = dir->z + from->z;
    unit.x = dir->x;
    unit.y = dir->y;
    unit.z = dir->z;
    square = unit.z * unit.z + unit.y * unit.y + unit.x * unit.x;
    if (square > 0.0000001f) {
        float scale = divSqrt(1.0f, square);

        unit.x = scale * unit.x;
        unit.y = scale * unit.y;
        unit.z = scale * unit.z;
    }
    if (!endless)
        best = dir->z * dir->z + dir->y * dir->y + dir->x * dir->x;
    if (room > 0 && room <= g_numRooms) {
        Prop *prop = g_roomObjs[room];

        if (prop->flags & 0x20) {
            if (!(prop->kind & kinds)) {
                Vec3 at, n;

                if (sub_919D0(prop->obj, from, dir, endless, &at, &n, 0)) {
                    float dx = at.x - from->x, dy = at.y - from->y, dz = at.z - from->z;
                    float d = dz * dz + dy * dy + dx * dx;

                    if (best > d) {
                        sub_91390();
                        bestPos.x = at.x;
                        bestPos.y = at.y;
                        bestPos.z = at.z;
                        bestNormal.x = n.x;
                        bestNormal.y = n.y;
                        bestNormal.z = n.z;
                        best = d;
                        found = prop;
                    }
                }
                if ((flags & 0x40) && sub_A3140(prop, from, dir, endless, &at, &n, 0, 1)) {
                    float dx = at.x - from->x, dy = at.y - from->y, dz = at.z - from->z;
                    float d = dz * dz + dy * dy + dx * dx;

                    if (best > d) {
                        bestPos.x = at.x;
                        bestPos.y = at.y;
                        bestPos.z = at.z;
                        bestNormal.x = n.x;
                        bestNormal.y = n.y;
                        bestNormal.z = n.z;
                        best = d;
                        found = prop;
                    }
                }
            }
            if (hits && sub_128C60(prop, from, dir, endless, hits, &bestPos, &bestNormal, &best))
                found = prop;
        }
        for (i = 0; i < dword_7B54E0[room]; i++) {
            Prop *prop = dword_7B5F00[room][i];

            if (!(prop->flags & 0x80000000) && (prop->def->flags & 1) && (prop->flags & 0x20) && !(prop->kind & kinds)) {
                Vec3 at, n;

                found = sub_A2CD0(prop, from, dir, &unit, &to, endless, found, &bestPos, &bestNormal, &best, flags, hits);
                if ((flags & 0x40) && sub_A3140(prop, from, dir, endless, &at, &n, 0, 1)) {
                    float dx = at.x - from->x, dy = at.y - from->y, dz = at.z - from->z;
                    float d = dz * dz + dy * dy + dx * dx;

                    if (best > d) {
                        bestPos.x = at.x;
                        bestPos.y = at.y;
                        bestPos.z = at.z;
                        bestNormal.x = n.x;
                        bestNormal.y = n.y;
                        bestNormal.z = n.z;
                        best = d;
                        found = prop;
                    }
                }
            }
        }
    }
    for (i = 0; i < dword_7B54E0[NO_ROOM]; i++) {
        Prop *prop = dword_7B5F00[NO_ROOM][i];

        if (!(prop->flags & 0x80000000) && (prop->def->flags & 1) && (prop->flags & 0x20) && !(prop->kind & kinds))
            found = sub_A2CD0(prop, from, dir, &unit, &to, endless, found, &bestPos, &bestNormal, &best, flags, hits);
    }
    if (found) {
        if (pos) {
            pos->x = bestPos.x;
            pos->y = bestPos.y;
            pos->z = bestPos.z;
        }
        if (normal) {
            normal->x = bestNormal.x;
            normal->y = bestNormal.y;
            normal->z = bestNormal.z;
        }
    }
    return found;
}
