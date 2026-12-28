/* flags: /Ob1 */
/* /Ob1: sub_AF130 is static with one caller and sub_AEE80 is small, and both stay calls; the lift count is static in all of them */
#include <string.h>
#include <math.h>
#include "actors.h"
#include "game.h"
#include "level.h"
#include "maths.h"
#include "rooms.h"
#include "sound.h"
#include "cpu.h"
#include "paths.h"
#include "propcalls.h"
#include "rules.h"
#include "worldcalls.h"

/* Lifts: props that move along a line, with path nodes and sometimes another prop. The names are guesses. */

static int   dword_732A00;
Lift  g_rec780[10];

void sub_2341D0(Action *action);
void sub_6B5A0(Prop *prop, int, int);

__inline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

static __forceinline int playAt(int sound, Vec3 *pos)
{
    SoundRequest request;
    sub_45390(&request);
    request.pos.x = pos->x;
    request.pos.y = pos->y;
    request.hasPos = 1;
    request.id = sound;
    request.pos.z = pos->z;
    return sub_45820(&request);
}

/* makes the links of the first node of a lift usable (0x10000) */
static void sub_AEA60(Lift *l)
{
    int *links;
    int i, n = sub_9A390(sub_9D4A0(pathGetNode(l->nodes[0].node)), &links);
    for (i = 0; i < n; i++)
        g_pathLinks[links[i]].flags |= 0x10000;
}

void sub_AEAC0(void)
{
    dword_732A00 = 0;
    memset(g_rec780, 0, sizeof(g_rec780));
}

/* puts the nodes of lifts back. Not of all of them: one counter serves the lifts and the nodes of a lift, so after a lift whose n nodes
   were moved the search goes on with lift n + 1 */
void sub_AEAE0(void)
{
    int i;
    if (!dword_6B7AA8)
        return;
    for (i = 0; i < dword_732A00; i++) {
        Lift *l = &g_rec780[i];
        if (l->numNodes >= 1 && l->unk2F8) {
            for (i = 0; i < l->numNodes; i++) {
                PathNode *n = pathGetNode(l->nodes[i].node);
                n->pos.x = l->nodes[i].pos.x;
                n->pos.y = l->nodes[i].pos.y;
                n->pos.z = l->nodes[i].pos.z;
            }
            sub_AEA60(l);
        }
    }
}

void sub_AEB70(int *a) { sub_A5E40(*a); }

/* the prop of a lift, as a number */
int sub_AEB80(int key)
{
    int i;
    for (i = 0; i < dword_732A00; i++)
        if (g_rec780[i].key == key)
            return g_rec780[i].unk308;
    return 0;
}

int sub_AEBC0(Prop *p) { return ((int *)p->data)[29]; }

/* does this node belong to a lift? */
int sub_AEBD0(int node)
{
    LevelSetup *level = sub_6A850(dword_79094C);
    int i, k;
    if (!level)
        return 0;
    for (i = 0; i < level->numLifts; i++) {
        char *setup = PTR(level, 0xA4) + i * 172;           /* 172 bytes for each lift; 0x9C: number of a list of nodes */
        if (S32(setup, 0x9C) > -1) {
            int *nodes;
            int n = sub_9C550(S32(setup, 0x9C), &nodes);
            if (S32(setup, 0x9C) == sub_9D4A0(sub_9CCA0(node)))
                for (k = 0; k < n; k++)
                    if (sub_9A4C0(nodes[k]) == node)
                        return 1;
        }
    }
    return 0;
}

/* a lift with doors: waits, and lets the doors move */
void sub_AECA0(Prop *p)
{
    Lift *l = p->lift;
    float dt;
    if (l->flags & 0x20) {
        dt = 1.0f / dword_4E8CEC;
        l->unk0A8 -= dt * dword_4E794C;
        if (l->unk0A8 <= 0.0f && l->time > 0.0f) {
            dt = 1.0f / dword_4E8CEC;
            l->time -= dt * dword_4E794C;
        } else if (l->time <= 0.0f) {
            l->time = 0.0f;
            l->unk0A8 = 0.0f;
            l->flags &= ~0x20;
            sub_2341D0(actionFind('SLDR'));
        }
    } else if (l->time < 0.9f) {
        dt = 1.0f / dword_4E8CEC;
        l->time += dt * dword_4E794C;
    } else
        l->flags |= 0x20;
}

/* the lift wants to leave: closes its door first */
/* the step of the time stands in each arm: the original works it out between the test of the flag and its jump (0xAEDBA to 0xAEDDD); written once in front, one load and one product are in the other order */
void sub_AEDA0(Prop *p)
{
    Lift *l = p->lift;

    if (l->flags & 0x20) {
        l->time -= (1.0f / dword_4E8CEC) * dword_4E794C;
        l->flags &= ~0x20;
        sub_B2330(sub_B2350(l->ids[1][0]));
    } else {
        l->time -= (1.0f / dword_4E8CEC) * dword_4E794C;
        if (l->time <= 0.0f) {
            l->time = 0.0f;
            l->unk0A8 = 0.0f;
        }
    }
}

void sub_AEE20(Prop *p)
{
    Lift *d = p->lift;
    if (d->time > -61.0f) {
        d->time -= dword_4E794C;
        p->obj->shownParts |= 1;
    } else
        d->flags &= ~0x20;
}

void sub_AEE60(Prop *p) { p->lift->unk0A8 = 3.0f; }

void sub_AEE80(Prop *p, int id)
{
    Lift *d = p->lift;
    if (d->time <= 0.0f) {
        d->unk0A8 = 3.0f;
        sub_B2270(sub_B2350(id), 0);
    }
    sub_AECA0(p);
}

/* somebody wants to use a lift with doors */
void sub_AEED0(Prop *p, Prop *who)
{
    Lift *l = p->lift;
    if ((!who || !sub_B06C0(sub_B2350(l->ids[0][0]), who)) && !l->state)
        sub_AEE80(p, l->ids[0][0]);
    if ((!who || !sub_B06C0(sub_B2350(l->ids[1][0]), who)) && l->state == 3)
        sub_AEE80(p, l->ids[1][0]);
}

/* of the links from the first node of a lift, only those that stay at one height are usable (0x10000) */
void sub_AEF50(Lift *l)
{
    int *links;
    int i, n = sub_9A390(sub_9D4A0(pathGetNode(l->nodes[0].node)), &links);
    for (i = 0; i < n; i++) {
        PathLink *link = &g_pathLinks[links[i]];
        PathNode *a = pathGetNode(link->nodeA);
        PathNode *b = pathGetNode(link->nodeB);
        if (absf(a->pos.y - b->pos.y) > 1.0f)
            link->flags &= ~0x10000;
        else
            link->flags |= 0x10000;
    }
}

/* starts a lift */
void sub_AF010(Prop *p)
{
    Lift *l = p->lift;
    if (!l->started) {
        l->started = 1;
        p->flags |= 0x4000000;
        p->obj->shownParts = l->unk048;
        if (dword_79094C == 6) {
            p->sound228 = playAt(870, sub_A5A60(p));
        }
    }
}

/* moves the nodes with the lift; their height is that of its floor */
void sub_AF0A0(Prop *p, float x, float y, float z)
{
    Lift *l = p->lift;
    float floor = p->unk1F0[0]->points[0].pos.y;
    int i;
    for (i = 0; i < l->numNodes; i++) {
        PathNode *n = pathGetNode(l->nodes[i].node);
        n->pos.x = l->nodes[i].pos.x + x;
        n->pos.y = floor;
        n->pos.z = l->nodes[i].pos.z + z;
        n->room = p->roomNum;
    }
    sub_AEF50(l);
}

/* puts the other prop where it belongs when the lift is made */
static void sub_AF130(Prop *p)
{
    if (p) {
        Lift *l = p->lift;
        KeyedProp *k = sub_B7600(l->other);
        if (k) {
            Prop *q = k->prop;
            Mtx m;
            q->pos.x = l->otherPos.x;
            q->pos.y = l->otherPos.y;
            q->pos.z = l->otherPos.z;
            sub_153440(&m, p->heading * 0.017453292f);
            matTransformPoint(&m, &q->pos);
            q->pos.x += p->pos.x;
            q->pos.y += p->pos.y;
            q->pos.z += p->pos.z;
            q->obj->shownParts = l->unk054;
        }
    }
}

/* the same for the other prop, which turns with the lift */
void sub_AF260(Prop *p)
{
    if (p) {
        Lift *l = p->lift;
        KeyedProp *k = sub_B7600(l->other);
        if (k) {
            Prop *q = k->prop;
            Mtx m;
            q->pos.x = l->otherPos.x;
            q->pos.y = l->otherPos.y;
            q->pos.z = l->otherPos.z;
            sub_153440(&m, p->heading * 0.017453292f);
            matTransformPoint(&m, &q->pos);
            q->pos.x += p->pos.x;
            q->pos.y += p->pos.y;
            q->pos.z += p->pos.z;
            if (l->state == 1)
                q->obj->shownParts = l->unk05C;
            else
                q->obj->shownParts = l->unk058;
        }
    }
}

/* stops the sound of a lift and plays the last one */
static void sub_AF1E0(Prop *p)
{
    if (dword_79094C == 6) {
        sub_46570(&p->sound228, 1.0f, 0.1f, 0);
        playAt(871, sub_A5A60(p));
    }
}

void sub_AF330(Prop *p)
{
    if (p) {
        Lift *d = p->lift;
        KeyedProp *q = sub_B7600(d->other);
        if (q)
            q->prop->obj->shownParts = d->unk054;
    }
}

void sub_AF360(int *ids)
{
    int i;
    for (i = 0; i < 4; i++) {
        Prop *p = propFindByName(ids[i]);
        if (p)
            p->obj->shownParts = 1;
    }
}

void sub_AF3A0(int *ids)
{
    int i;
    for (i = 0; i < 4; i++) {
        Prop *p = propFindByName(ids[i]);
        if (p)
            p->obj->shownParts = 0;
    }
}

/* callback 2 of a lift with doors: moves the matrices of its doors apart, or turns one part (flag 0x40) */
void sub_AF3E0(Prop *p)
{
    Lift *l = p->lift;
    p->flags018 |= 2;
    if (l->flags & 0x10) {
        int a = l->parts[0], b = l->parts[1], c = l->parts[2], d = l->parts[3];
        sub_153240(p->obj->mtx);
        sub_153240(p->obj->mtx + a * 16);
        sub_153240(p->obj->mtx + d * 16);
        sub_153550(p->obj->mtx + b * 16, l->time, 0.0f, 0.0f);
        sub_153550(p->obj->mtx + c * 16, 0.0f - l->time, 0.0f, 0.0f);
        if (l->time > 0.45f) {
            sub_153550(p->obj->mtx + a * 16, l->time - 0.45f, 0.0f, 0.0f);
            sub_153550(p->obj->mtx + d * 16, 0.0f - (l->time - 0.45f), 0.0f, 0.0f);
        }
    } else if (l->flags & 0x40) {
        PartPoint *hinge;
        int k;
        Mtx m;
        sub_153240(p->obj->mtx);
        sub_153240(p->obj->mtx + 16);
        sub_153240(p->obj->mtx + 32);
        sub_153240(p->obj->mtx + 48);
        k = l->parts[1];
        hinge = &((RoomMesh *)p->obj->model)[(k >> 16) - p->obj->model->numParts].points[k & 0xFFFF];
        sub_153550(p->obj->mtx + l->parts[0] * 16, hinge->pos.x, hinge->pos.y, hinge->pos.z);
        sub_153490(&m, l->time * 0.017453292f);
        sub_153650(p->obj->mtx + l->parts[0] * 16, &m);
        sub_153550(&m, 0.0f - hinge->pos.x, 0.0f - hinge->pos.y, 0.0f - hinge->pos.z);
        sub_153650(p->obj->mtx + l->parts[0] * 16, &m);
    }
    p->flags |= 0x200000;
}

/* shakes the players who stand on the lift */
static __forceinline void liftShake(Lift *l)
{
    int i, k;
    if (l->flags & 0x80) {
        for (i = 0; i < g_numPlayers; i++) {
            Chr *chr = dword_7A3580[i];
            for (k = 0; k < l->numNodes; k++) {
                if (chr->node == l->nodes[k].node) {
                    playerSetShake(chr->prop->player, 0.15f, 0.15f, 0.01f);
                    chr->prop->player->unkFBC = l->speed / l->maxSpeed * 0.45f;
                    chr->prop->player->unkFC0 = l->speed / l->maxSpeed * 0.35f;
                }
            }
        }
    }
}

/* callback 3 of a lift */
void sub_AF670(Prop *p)
{
    Lift *l = p->lift;
    float dt = 1.0f / dword_4E8CEC;
    float brake;
    Vec3 move, at;
    dt *= dword_4E794C;
    switch (l->state) {
    case 0:
        if (l->started) {
            if ((l->flags & 0x10) && l->time > 0.0f)
                sub_AEDA0(p);
            else {
                p->flags |= 0x4000000;
                l->state = 2;
                sub_AF360(l->ids[0]);
            }
        } else {
            if ((l->flags & 0x10) && (l->unk0A8 > 0.0f || (l->flags & 0x20)))
                sub_AECA0(p);
            p->flags &= ~0x4000000;
        }
        l->speed = 0.0f;
        break;
    case 3:
        if (l->started) {
            if ((l->flags & 0x10) && l->time > 0.0f)
                sub_AEDA0(p);
            else if ((l->flags * 64) && (l->flags & 0x20))      /* * 64: any of the low 26 bits */
                sub_AEE20(p);
            else {
                l->state = 1;
                p->flags |= 0x4000000;
                sub_AF360(l->ids[1]);
            }
        } else {
            if ((l->flags & 0x10) && (l->unk0A8 > 0.0f || (l->flags & 0x20)))
                sub_AECA0(p);
            p->flags &= ~0x4000000;
        }
        l->speed = 0.0f;
        break;
    case 1:
        brake = l->length * 0.125f;
        if (l->dist > brake * 7.0f && l->speed > 0.0f && !(l->flags & 0x80)) {
            l->speed = ((l->length - l->dist) * l->maxSpeed) / brake;
            if (l->speed < 0.001f)
                l->speed = 0.0f;
        } else if (l->speed < l->maxSpeed) {
            if (l->flags & 1)
                l->speed = l->maxSpeed;
            else
                l->speed += l->accel;
        }
        liftShake(l);
        l->prevDist = l->dist;
        l->dist += dt * l->speed;
        move.x = l->dir.x * l->dist;
        move.y = l->dir.y * l->dist;
        move.z = l->dir.z * l->dist;
        at.x = l->startPos.x + move.x;
        at.y = l->startPos.y + move.y;
        at.z = l->startPos.z + move.z;
        p->pos.x = at.x;
        p->pos.y = at.y;
        p->pos.z = at.z;
        sub_AF0A0(p, move.x, move.y, move.z);
        if (l->other != -1)
            sub_AF260(p);
        if ((l->flags & 4) && l->dist > l->length - 1.7f) {
            sub_AF3A0(l->ids[0]);
            p->obj->shownParts = l->unk050;
        }
        if (l->dist > l->length) {
            sub_AF1E0(p);
            if (l->repeats) {
                l->state = 2;
                l->dist = 0.0f;
                l->speed = 0.0f;
            } else {
                if ((l->flags & 0x10) && l->time == 0.0f)
                    sub_AEE80(p, l->ids[0][0]);
                l->dist = 0.0f;
                l->speed = 0.0f;
                l->state = 0;
                l->started = 0;
                sub_AF3A0(l->ids[0]);
                p->obj->shownParts = l->unk050;
                if (l->other != -1)
                    sub_AF330(p);
            }
        } else if (l->callback)
            l->callback(p, l);
        break;
    case 2:
        brake = l->length * 0.125f;
        if (l->dist < 0.0f - (brake * 7.0f) && l->speed > 0.0f && !(l->flags & 0x80)) {
            float left = l->dist;               /* dist runs from 0 to -length here */

            left += l->length;
            l->speed = (left * l->maxSpeed) / brake;
            if (l->speed < 0.001f)
                l->speed = 0.0f;
        } else if (l->speed < l->maxSpeed) {
            if (l->flags & 1)
                l->speed = l->maxSpeed;
            else
                l->speed += l->accel;
        }
        liftShake(l);
        l->prevDist = l->dist;
        l->dist -= dt * l->speed;
        move.x = l->dir.x * l->dist;
        move.y = l->dir.y * l->dist;
        move.z = l->dir.z * l->dist;
        at.x = l->endPos.x + move.x;
        at.y = l->endPos.y + move.y;
        at.z = l->endPos.z + move.z;
        p->pos.x = at.x;
        p->pos.y = at.y;
        p->pos.z = at.z;
        sub_AF0A0(p, move.x, move.y, move.z);
        if (l->other != -1)
            sub_AF260(p);
        if ((l->flags & 4) && l->dist < (0.0f - l->length) + 1.7f) {
            sub_AF3A0(l->ids[1]);
            p->obj->shownParts = l->unk04C;
        }
        if (l->dist < 0.0f - l->length) {
            l->dist = 0.0f;
            l->speed = 0.0f;
            if (l->state == 2) {
                sub_AF1E0(p);
                if (l->repeats)
                    l->state = 1;
                else {
                    l->state = 3;
                    l->started = 0;
                    sub_AF3A0(l->ids[1]);
                    p->obj->shownParts = l->unk04C;
                    if (l->other != -1)
                        sub_AF330(p);
                }
            }
        } else if (l->callback)
            l->callback(p, l);
        break;
    }
    p->flags018 |= 2;
    sub_966E0(p->obj, 1, 0.0f);
    if (dword_4E7944) {
        int before = p->sound22C;
        float loud = absf(l->speed / l->maxSpeed) * 5.0f;
        Vec3 pos;
        if (loud > 1.0f)
            loud = 1.0f;
        pos.x = p->centre.x + p->pos.x;
        pos.y = p->centre.y + p->pos.y;
        pos.z = p->centre.z + p->pos.z;
        sub_468A0(&p->sound22C, &pos, l->sound, loud * 1.5f - 0.1f, 50.0f, 1.0f, 0);
        if (before >= 0 && p->sound22C != before) {
            playAt(l->sound2, &pos);
        }
    }
}

static __forceinline void vecNormalize(Vec3 *v)
{
    float sq = (v->x * v->x) + (v->y * v->y) + (v->z * v->z);
    if (sq > 1e-7f) {
        float inv = divSqrt(1.0f, sq);
        v->x = inv * v->x;
        v->y = inv * v->y;
        v->z = inv * v->z;
    }
}

/* makes the lifts of the level */
/* NONMATCHING: the three loads from the stack after the unrolled loop over the nodes (0xB0394: n, p, nodes; ours p, nodes, n) are in another order; everything else is the same;
   differential test INCOMPLETE (26 runs the same, 9% executed).
   Its only caller hands it a 0 (0x6EA42) and takes it off again (0x6EA4E); nothing here reads it. That the head named it is likely, not shown */
void sub_AFF10(int unused)
{
    LevelSetup *level = sub_6A850(dword_79094C);
    int i, k;
    for (i = 0; i < level->numLifts; i++) {
        LiftSetup *setup = &level->lifts[i];
        Prop *p = 0;
        Lift *l;
        Vec3 dir;
        if ((setup->filter & 0x10000000) || !sub_6B2B0(setup->filter))
            continue;
        if (setup->state == 0)
            p = propCreate(setup->model, &setup->endPos, &setup->rot, 0, 0);
        else if (setup->state == 3)
            p = propCreate(setup->model, &setup->startPos, &setup->rot, 0, 0);
        sub_6B5A0(p, setup->filter, -1);
        propSetName(setup->key, p);
        p->lift = &g_rec780[dword_732A00++];
        memset(p->lift, 0, sizeof(Lift));
        l = p->lift;
        l->otherPos.x = setup->otherPos.x;
        l->otherPos.y = setup->otherPos.y;
        l->otherPos.z = setup->otherPos.z;
        l->startPos.x = setup->startPos.x;
        l->startPos.y = setup->startPos.y;
        l->startPos.z = setup->startPos.z;
        l->endPos.x = setup->endPos.x;
        l->endPos.y = setup->endPos.y;
        l->endPos.z = setup->endPos.z;
        l->state = setup->state;
        l->flags = setup->flags;
        if (l->flags & 2)
            l->started = 1;
        else
            l->started = 0;
        l->key = setup->key;
        l->speed = 0.0f;
        l->accel = setup->accel;
        l->maxSpeed = setup->maxSpeed;
        l->unk048 = setup->shown[0];
        l->unk050 = setup->shown[2];
        l->unk04C = setup->shown[1];
        l->unk054 = setup->shown[3];
        l->unk058 = setup->shown[4];
        l->unk05C = setup->shown[5];
        l->repeats = setup->repeats;
        l->other = setup->other;
        l->sound = setup->sound;
        l->sound2 = setup->sound2;
        l->unk308 = (int)p;
        l->callback = setup->callback;
        l->unk0A8 = 0.0f;
        l->time = 0.0f;
        dir.x = l->endPos.x - l->startPos.x;
        dir.y = l->endPos.y - l->startPos.y;
        dir.z = l->endPos.z - l->startPos.z;
        l->length = (float)sqrt((dir.x * dir.x) + (dir.y * dir.y) + (dir.z * dir.z));
        vecNormalize(&dir);
        l->dir.x = dir.x;
        l->dir.y = dir.y;
        l->dir.z = dir.z;
        for (k = 0; k < 4; k++) {
            l->ids[0][k] = setup->ids[0][k];
            l->ids[1][k] = setup->ids[1][k];
        }
        l->parts[0] = setup->parts[0];
        l->parts[1] = setup->parts[1];
        l->parts[2] = setup->parts[2];
        l->parts[3] = setup->parts[3];
        if (setup->nodeList > -1) {
            int *nodes;
            int n = sub_9C550(setup->nodeList, &nodes);
            for (k = 0; k < n; k++) {
                l->numNodes++;
                l->nodes[k].node = nodes[k];
                l->nodes[k].pos.x = g_pathNodes[nodes[k]].pos.x;
                l->nodes[k].pos.y = g_pathNodes[nodes[k]].pos.y;
                l->nodes[k].pos.z = g_pathNodes[nodes[k]].pos.z;
                l->unk2F8 = 1;
            }
            l->nodeList = setup->nodeList;
            sub_AF0A0(p, 0.0f, 0.0f, 0.0f);
        }
        if (l->state == 3) {
            p->obj->shownParts = l->unk04C;
            for (k = 0; k < 4; k++) {
                Prop *q = propFindByName(l->ids[0][k]);
                if (q)
                    q->obj->shownParts = 1;
            }
        } else {
            p->obj->shownParts = l->unk050;
            for (k = 0; k < 4; k++) {
                Prop *q = propFindByName(l->ids[1][k]);
                if (q)
                    q->obj->shownParts = 1;
            }
        }
        if (l->flags & 0x10) {
            p->flags |= 4;
            p->useCosine = -0.8f;
            sub_A5CE0(p, 0, sub_AEED0);
        }
        sub_966E0(p->obj, 1, 0.0f);
        sub_A5CE0(p, 3, sub_AF670);
        if (l->flags & 0x50)
            sub_A5CE0(p, 2, sub_AF3E0);
        p->flags &= ~0x4020000;
        if (l->other != -1)
            sub_AF130(p);
    }
}
