/* Panes of glass in props (Prop.panes): rays and boxes against them, breaking, and the four panes that are in pieces. */
#include <string.h>
#include "types.h"
#include "texture.h"
#include "actors.h"
#include "physics.h"
#include "rooms.h"
#include "draw.h"
#include "game.h"
#include "system.h"
#include "sound.h"
#include "random.h"
#include "weapons.h"
#include "glass.h"
#include "boxes.h"
#include "maths.h"
#include <math.h>
#include "propcalls.h"
#include "screen.h"
#include "drawstate.h"
#include "model.h"
#include "drawcalls.h"

#define RANDOM() (syncRand() * 2.3283064e-10f)     /* 0 to 1 */

static int dword_74235C;            /* next entry of unk_742360 */
static int dword_742358;            /* tick at which one was freed */
static BrokenPane unk_742360[4];
Shard unk_7ABFA0[20];
extern int dword_7ABF80;
extern RayHit dword_7AC5A0;

int   sub_4B3B0(Vec3 *from, Vec3 *dir, float length, Pane *pane, int, Vec3 *pos, Vec3 *normal, float *, float *, int);
int   sub_554C0(Vec4 *points, float *depth, Vec3 *normal, int, int, Pane *pane, struct Capsule *box);
int   sub_49C60(Vec3 *from, Vec3 *dir, float length, Pane *pane, Vec3 *pos, float *t);

int   sub_DC290(int);
void  sub_87A00(int i, int bit);
void  sub_87A40(int i, int bit);
void  trackedFree(struct Tracked *t);
void  sub_112A20(struct Tracked *t, float a);
void  sub_E94C0(float *pos, float, int *);
struct Tracked *sub_115070(int kind, Prop *prop, int matrix, Vec3 *pos, Vec3 *normal, PaneVertex *corners, int numCorners);
void  paneBroken(Prop *prop, Pane *pane, Vec3 *pos, Vec3 *normal, Vec3 *dir, float force, Prop *who);    /* empty: folded into 0x389B0 */
extern struct { int unk00[3]; } unk_4E6634;
extern float dword_4E6638, dword_4E663C;    /* size of the picture of a hole */

#define PANES(prop) ((prop)->panes)

void sub_1286D0(void)
{
    memset(unk_742360, 0, sizeof(unk_742360));
    memset(unk_7ABFA0, 0, sizeof(unk_7ABFA0));
    dword_74235C = 0;
    dword_7ABF80 = 1;
    dword_742358 = dword_7497A8;
}

void panesReset(Prop *o)
{
    Pane **panes = PANES(o);
    int i, j;
    for (i = 0; i < o->unk01C; i++) {
        Pane *p = panes[i];
        p->time = 0.0f;
        for (j = 0; j < 4; j++)
            p->unk10[j] = 0;
        p->shards[0] = -1;
        p->shards[1] = -1;
    }
}

/* contacts of a ray with the panes of a prop */
int sub_128760(Prop *prop, Prop *other, Vec3 *from, Vec3 *dir, float length, PropHits *hits, Contact **list)
{
    Pane **panes = PANES(prop);
    int i;

    if (panes) {
        for (i = 0; i < prop->unk01C; i++) {
            if (panes[i]->time >= 0.0f) {
                Vec3 pos, normal;
                float depth = 1.0f, b = 1.0f;
                if (sub_4B3B0(from, dir, length, panes[i], 0, &pos, &normal, &b, &depth, 0)) {
                    Contact *c = contactAlloc();
                    if (c) {
                        c->pos.x = pos.x;
                        c->pos.y = pos.y;
                        c->pos.z = pos.z;
                        c->normal.x = normal.x;
                        c->normal.y = normal.y;
                        c->normal.z = normal.z;
                        c->a = other;
                        c->b = prop;
                        c->kind = 2;
                        c->depth = depth;
                        c->unk18 = b;
                        c->flags = 0;
                        contactInsertSorted(list, c);
                    }
                    if (hits->count < 5) {
                        PropHit *h = &hits->hit[hits->count];
                        h->prop = prop;
                        h->roomNum = prop->roomNum;
                        h->pane = panes[i];
                        h->pos.x = pos.x;
                        h->pos.y = pos.y;
                        h->pos.z = pos.z;
                        h->dir.x = dir->x;
                        h->dir.y = dir->y;
                        h->dir.z = dir->z;
                        h->normal.x = panes[i]->normal.x;
                        h->normal.y = panes[i]->normal.y;
                        h->normal.z = panes[i]->normal.z;
                        h->t = 0.0f;
                        hits->count++;
                    }
                }
            }
        }
    }
    return 0;
}

/* the same for a box */
int sub_128910(Prop *prop, Prop *other, TurnedBox *box, PropHits *hits, Contact **list)
{
    Pane **panes = PANES(prop);
    int i, j;

    if (!panes)
        return 0;
    for (i = 0; i < prop->unk01C; i++) {
        if (panes[i]->time >= 0.0f) {
            Vec4 points[8];
            float depths[8];
            Vec3 normal;
            int n = sub_4E2F0(box, points, depths, &normal, 8, 4, panes[i]);
            for (j = 0; j < n; j++) {
                Contact *c = contactAlloc();
                if (c) {
                    sub_1665F0(c, (Vec3 *)&points[j], &normal, 0.0f, depths[j], -1, prop, other, -1);
                    contactPush(list, c);
                    if (j == 0 && hits->count < 5) {
                        PropHit *h = &hits->hit[hits->count];
                        h->prop = prop;
                        h->roomNum = prop->roomNum;
                        h->pane = panes[i];
                        h->pos.x = points[0].x;
                        h->pos.y = points[0].y;
                        h->pos.z = points[0].z;
                        h->dir.x = normal.x;
                        h->dir.y = normal.y;
                        h->dir.z = normal.z;
                        h->normal.x = normal.x;
                        h->normal.y = normal.y;
                        h->normal.z = normal.z;
                        h->t = 0.0f;
                        hits->count++;
                    }
                }
            }
        }
    }
    return 0;
}

int sub_128AC0(Prop *prop, Prop *other, struct Capsule *capsule, PropHits *hits, Contact **list)
{
    Pane **panes = PANES(prop);
    int i, j;

    if (!panes)
        return 0;
    for (i = 0; i < prop->unk01C; i++) {
        if (panes[i]->time >= 0.0f) {
            Vec4 points[4];
            float depth;
            Vec3 normal;
            int n = sub_554C0(points, &depth, &normal, 4, 4, panes[i], capsule);
            for (j = 0; j < n; j++) {
                Contact *c = contactAlloc();
                if (c) {
                    sub_1665F0(c, (Vec3 *)&points[j], &normal, 0.0f, depth, -1, prop, other, -1);
                    contactPush(list, c);
                    if (j == 0 && hits->count < 5) {
                        PropHit *h = &hits->hit[hits->count];
                        h->prop = prop;
                        h->roomNum = prop->roomNum;
                        h->pane = panes[i];
                        h->pos.x = points[0].x;
                        h->pos.y = points[0].y;
                        h->pos.z = points[0].z;
                        h->dir.x = normal.x;
                        h->dir.y = normal.y;
                        h->dir.z = normal.z;
                        h->normal.x = normal.x;
                        h->normal.y = normal.y;
                        h->normal.z = normal.z;
                        h->t = 0.0f;
                        hits->count++;
                    }
                }
            }
        }
    }
    return 0;
}

/* a bullet through the panes of a prop: 1 when one of them stops it. *t is the length of the ray, and then where it ends */
int sub_128C60(Prop *prop, Vec3 *from, Vec3 *dir, int unused, PropHits *hits, Vec3 *pos, Vec3 *normal, float *t)
{
    Pane **panes = PANES(prop);
    int result = 0;
    int i;
    Vec3 p;
    float at;

    if (panes) {
        for (i = 0; i < prop->unk01C; i++) {
            if (panes[i]->time >= 0.0f && sub_49C60(from, dir, *t, panes[i], &p, &at)) {
                if (hits->count < 5) {
                    PropHit *h = &hits->hit[hits->count];
                    h->prop = prop;
                    h->roomNum = prop->roomNum;
                    h->pane = panes[i];
                    h->pos.x = p.x;
                    h->pos.y = p.y;
                    h->pos.z = p.z;
                    h->dir.x = dir->x;
                    h->dir.y = dir->y;
                    h->dir.z = dir->z;
                    h->normal.x = panes[i]->normal.x;
                    h->normal.y = panes[i]->normal.y;
                    h->normal.z = panes[i]->normal.z;
                    h->t = at;
                    hits->count++;
                }
                if (panes[i]->flags & 0x100)
                    hits->stop = 1;
                if ((panes[i]->flags & 0x40C) && !(panes[i]->flags & 0x4000)) {
                    if (panes[i]->flags & 2) {
                        Portal *portal = sub_88E90(panes[i]->portal);
                        float dot = (portal->normal.x * dir->x) + (portal->normal.y * dir->y) + (portal->normal.z * dir->z);
                        if (!((dot >= 0.0f && prop->roomNum == portal->room) || (dot < 0.0f && prop->roomNum != portal->room)))
                            continue;
                    }
                    if (pos) {
                        pos->x = p.x;
                        pos->y = p.y;
                        pos->z = p.z;
                    }
                    if (normal) {
                        normal->x = panes[i]->normal.x;
                        normal->y = panes[i]->normal.y;
                        normal->z = panes[i]->normal.z;
                    }
                    *t = at;
                    memset(&dword_7AC5A0, -1, sizeof(dword_7AC5A0));
                    result = 1;
                    dword_7AC5A0.obj = (int *)prop->obj;
                    rayHitSet(&dword_7AC5A0);
                }
            }
        }
    }
    return result;
}

/* drops the hits behind t */
void sub_128E90(PropHits *hits, float t)
{
    int i;
    for (i = hits->count - 1; i >= 0; i--)
        if (hits->hit[i].t > t) {
            memcpy(&hits->hit[i], &hits->hit[i + 1], (hits->count - i - 1) * sizeof(PropHit));
            hits->count--;
        }
}

int panesCountIntact(Prop *o, int (*filter)(Prop *, Pane *))
{
    Pane **panes = PANES(o);
    int n = 0;
    int i;
    if (panes)
        for (i = 0; i < o->unk01C; i++)
            if (panes[i]->time >= 0.0f && !(panes[i]->flags & 0x40C) && (!filter || filter(o, panes[i])))
                n++;
    return n;
}

#define PUT(x) (*g_vtxOut = (x), g_vtxOut++)

#define CORNER(i, j) \
    PUT(p->v[i].pos.x); PUT(p->v[i].pos.y); PUT(p->v[i].pos.z); PUT(*(float *)&p->v[i].unk18); PUT(look->uv[j][0]); PUT(look->uv[j][1])

/* one pane as a quad */

/* the panes of a prop in one tick: the time until a broken one is whole again, the marks on it, and which views see through its portal */
void sub_128FA0(Prop *prop)
{
    Pane **panes = PANES(prop);
    float  step = (1.0f / (float)dword_4E8CEC) * dword_4E794C;
    int    i, j;

    for (i = 0; i < prop->unk01C; i++) {
        Pane *pane = panes[i];
        if (pane->time < 0.0f) {
            float gone = pane->time + 60.0f;
            if (gone < 0.5f || (byte_7DE455 != 10 && !(g_gameFlags & 0xC0))) {
                pane->time += step;
                if (pane->time > 0.0f)
                    pane->time = 0.0f;
            }
            for (j = 0; j < 4; j++)
                if (pane->unk10[j]) {
                    if (gone >= 0.5f) {
                        trackedFree((struct Tracked *)pane->unk10[j]);
                        pane->unk10[j] = 0;
                    } else
                        sub_112A20((struct Tracked *)pane->unk10[j], 1.0f - gone * 2.0f);
                }
        }
        if ((prop->unk00C & 0xFFFF) && (pane->flags & 2)) {
            for (j = 0; j < g_numViews; j++) {
                PlayerView *view = &g_views[j];

                if (view->flags & 0x20) {
                    Vec3   *eye = &view->unk27C;
                    Portal *portal = sub_88E90(pane->portal);
                    Vec3    way;
                    float   side;
                    way.x = pane->v[0].pos.x - eye->x;
                    way.y = pane->v[0].pos.y - eye->y;
                    way.z = pane->v[0].pos.z - eye->z;
                    side = portal->normal.z * way.z + portal->normal.y * way.y + portal->normal.x * way.x;
                    if ((side >= 0.0f && prop->roomNum == portal->room) || (side < 0.0f && prop->roomNum != portal->room)) {
                        if (!(pane->flags & 0x1C))
                            sub_87A40(pane->portal, j);
                        else if (pane->flags & 0x18) {
                            float square = way.z * way.z + way.y * way.y + way.x * way.x;
                            float limit = pane->flags & 0x10 ? 400.0f : 121.0f;
                            if (square > limit && !(view->flags & 0x80))
                                sub_87A00(pane->portal, j);
                            else
                                sub_87A40(pane->portal, j);
                        } else if (pane->flags & 4)
                            sub_87A00(pane->portal, j);
                    }
                }
            }
        }
    }
}

void sub_129240(Pane *p, Shard *look)
{
    int texture = *look->texture;
    texture = texGetId(texture);
    sub_1CD90(2, 146, 0, p->numCorners, texture);
    CORNER(0, 0);
    CORNER(1, 1);
    CORNER(3, 3);
    CORNER(2, 2);
    sub_1D380();
}

/* its shards are free */
static __inline void paneFreeShards(Pane *p)
{
    int i;

    for (i = 0; i < 2; i++)
        if (p->shards[i] >= 0) {
            unk_7ABFA0[p->shards[i]].active = 0;
            p->shards[i] = -1;
        }
}

/* the pane is gone for 60 seconds, unless it is one that does not break; its shards are free */
static void sub_128EF0(Pane *p)
{
    float t = -60.0f;
    int i;
    if (p->flags & 0x40C)
        t = 0.0f;
    p->time = t;
    for (i = 0; i < 2; i++)
        if (p->shards[i] >= 0) {
            unk_7ABFA0[p->shards[i]].active = 0;
            p->shards[i] = -1;
        }
}

/* an entry for a pane that breaks; 0 when it has one */
BrokenPane *sub_129440(Pane *pane)
{
    BrokenPane *b;
    int i;
    for (i = 0; i < 4; i++)
        if (unk_742360[i].active && unk_742360[i].pane == pane)
            return 0;
    b = &unk_742360[dword_74235C];
    if (b->active) {
        sub_128EF0(b->pane);
        sub_103A00(0, b);
        b->active = 0;
    }
    b->active = 1;
    b->pane = pane;
    dword_74235C = (dword_74235C + 1) % 4;
    return b;
}

/* frees the oldest entry */
void sub_129500(void)
{
    int n = dword_74235C;
    int i;
    BrokenPane *b;

    if (dword_742358 == dword_7497A8)
        return;
    for (i = 0; i < 4; i++) {
        b = &unk_742360[n];
        if (b->active) {
            sub_128EF0(b->pane);
            sub_103A00(0, b);
            b->active = 0;
            dword_742358 = dword_7497A8;
            return;
        }
        n++;
        if (n >= 4)
            n = 0;
    }
}

void sub_1295A0(void)
{
    float dt = (1.0f / (float)dword_4E8CEC) * dword_4E794C;
    int i;

    sub_129500();
    for (i = 0; i < 20; i++)
        unk_7ABFA0[i].time += dt;
}

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

static __inline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;

    return *(float *)&bits;
}

/* a hole in a pane that stays in its frame */
static void sub_1296A0(Pane *pane, float *uv)
{
    int second = 0;
    int oldest = -1;
    float time = 0.0f;
    int i, corner;
    Shard *s;
    Pane *old;

    if ((pane->flags & 0x100) || (pane->flags & 0x800))
        return;
    if (pane->shards[0] != -1) {
        second = 1;
        if (!dword_7ABF80 || pane->shards[1] != -1)
            return;
    }
    do {
        corner = syncRand() % 4;
    } while ((uv[1] > 0.85f && (corner == 0 || corner == 1)) || (uv[1] < 0.15f && (corner == 2 || corner == 3)));
    if (second && corner == unk_7ABFA0[pane->shards[0]].corner)
        return;
    for (i = 0; i < 20; i++) {
        s = &unk_7ABFA0[i];
        if (!s->active)
            goto found;
        if (s->time >= time) {
            oldest = i;
            time = s->time;
        }
    }
    s = &unk_7ABFA0[oldest];
    old = s->pane;
    if (!(pane->flags & 0x40C))
        sub_128EF0(old);
    else {
        old->time = 0.0f;
        paneFreeShards(old);
    }
    i = oldest;
found:
    pane->shards[second] = i;
    s->active = 1;
    s->time = 0.0f;
    s->pane = pane;
    s->texture = (int *)&unk_4E6634;
    s->x = uv[0];
    s->y = uv[1];
    s->corner = corner;
    if (corner == 1 || corner == 3)
        s->x = 1.0f - s->x;
    if (corner == 2 || corner == 3)
        s->y = 1.0f - s->y;
    {
        float x = (s->x / dword_4E6638 - 1.0f) * 0.5f;
        float y = (s->y / dword_4E663C - 1.0f) * 0.5f;
        float x1, y1, swap;

        s->unk1C = 0.0f - MIN(0.0f, x);
        x1 = 1.0f - MAX(0.0f, x);
        s->unk20 = 0.0f - MIN(0.0f, y);
        y1 = 1.0f - MAX(0.0f, y);
        if (corner == 1 || corner == 3) {
            swap = s->unk1C;
            s->unk1C = x1;
            x1 = swap;
        }
        if (corner == 2 || corner == 3) {
            swap = s->unk20;
            s->unk20 = y1;
            y1 = swap;
        }
        s->unk24 = x1 - s->unk1C;
        s->unk28 = y1 - s->unk20;
        s->uv[0][0] = s->unk1C;
        s->uv[0][1] = s->unk20;
        s->uv[1][0] = x1;
        s->uv[1][1] = s->unk20;
        s->uv[2][0] = x1;
        s->uv[2][1] = y1;
        s->uv[3][0] = s->unk1C;
        s->uv[3][1] = y1;
    }
}

static __inline RoomMesh *partOf(ObjModel *model, int part)
{
    return (RoomMesh *)model + (part - model->numParts);
}

/* the panes of a prop from those of its model, their corners in the world and what follows from them; moving: with the matrices of its parts */
void sub_129920(Prop *prop, int moving)
{
    Mtx m;
    int i, j, k, corner, n;

    if (prop->unk01C == 0)
        return;
    n = 0;
    sub_A14B0(&m, prop, 1, 0);
    for (i = 0; i < prop->obj->model->numParts; i++) {
        RoomMesh *part = partOf(prop->obj->model, i);
        for (k = 0; k < part->numPanes; k++) {
            Pane *def = part->panes[k];
            Pane *pane = prop->panes[n++];
            Vec3  a, b;
            float inverse;
            if (!moving) {
                pane->time = def->time;
                pane->unk04[0] = def->unk04[0];
                pane->unk04[1] = def->unk04[1];
                for (j = 0; j < 4; j++)
                    pane->unk10[j] = 0;
                pane->shards[0] = -1;
                pane->shards[1] = -1;
                pane->unk20[0] = def->unk20[0];
                pane->unk20[1] = def->unk20[1];
                pane->flags = def->flags;
                pane->parts = def->parts;
                pane->numCorners = def->numCorners;
            }
            for (corner = 0; corner < pane->numCorners; corner++) {
                PaneVertex *from = &def->v[corner], *v = &pane->v[corner];
                v->pos.x = from->pos.x;
                v->pos.y = from->pos.y;
                v->pos.z = from->pos.z;
                if (moving)
                    matTransformPoint(prop->obj->mtx + part->matrix * 16, &v->pos);
                else {
                    v->uv[0] = from->uv[0];
                    v->uv[1] = from->uv[1];
                    v->uv[2] = from->uv[2];
                    v->unk18 = from->unk18;
                }
                matTransformPoint(&m, &v->pos);
            }
            a.x = pane->v[1].pos.x - pane->v[0].pos.x;
            a.y = pane->v[1].pos.y - pane->v[0].pos.y;
            a.z = pane->v[1].pos.z - pane->v[0].pos.z;
            b.x = pane->v[2].pos.x - pane->v[0].pos.x;
            b.y = pane->v[2].pos.y - pane->v[0].pos.y;
            b.z = pane->v[2].pos.z - pane->v[0].pos.z;
            pane->normal.x = b.z * a.y - b.y * a.z;
            pane->normal.y = b.x * a.z - b.z * a.x;
            pane->normal.z = b.y * a.x - b.x * a.y;
            inverse = 1.0f / (float)sqrt(pane->normal.x * pane->normal.x + pane->normal.y * pane->normal.y + pane->normal.z * pane->normal.z);
            pane->normal.x *= inverse;
            pane->normal.y *= inverse;
            pane->normal.z *= inverse;
            if (pane->normal.x < -0.57f) {
                pane->axis[0] = 2;
                pane->axis[1] = 1;
                pane->axis[2] = 0;
            } else if (pane->normal.x > 0.57f) {
                pane->axis[0] = 1;
                pane->axis[1] = 2;
                pane->axis[2] = 0;
            } else if (pane->normal.z < -0.57f) {
                pane->axis[0] = 1;
                pane->axis[1] = 0;
                pane->axis[2] = 2;
            } else if (pane->normal.z > 0.57f) {
                pane->axis[0] = 0;
                pane->axis[1] = 1;
                pane->axis[2] = 2;
            } else if (pane->normal.y < -0.57f) {
                pane->axis[0] = 0;
                pane->axis[1] = 2;
                pane->axis[2] = 1;
            } else {
                pane->axis[0] = 2;
                pane->axis[1] = 0;
                pane->axis[2] = 1;
            }
        }
    }
}

void sub_129C20(Vec3 *pos)
{
    SoundRequest sound;
    int id;

    sub_E94C0(&pos->x, 36.0f, 0);
    id = syncRand() % 4 + 3403;
    sub_45390(&sound);
    sound.range = 50.0f;
    sound.hasPos = 1;
    sound.id = id;
    sound.pos.x = pos->x;
    sound.pos.y = pos->y;
    sound.pos.z = pos->z;
    sub_45820(&sound);
}

/* a pane falls to pieces */
static void sub_129CA0(Prop *prop, Pane *pane, float *hole, Vec3 *dir, float force, Vec3 *pos)
{
    BrokenPane *b;
    Wall *ground;
    float f;

    if ((!pane->parts || (pane->parts & prop->obj->shownParts)) && (b = sub_129440(pane)) != 0) {
    b->flags = pane->flags;
    b->texture = -1;
    ground = 0;
    if (prop->obj->model->partTex)
        b->texture = prop->obj->model->partTex[pane->unk04[0]].a;
    if (prop->kind != 2)
        b->flags |= 0x200;
    b->numShards = 0;
    if (pane->shards[0] >= 0) {
        b->shards[0] = &unk_7ABFA0[pane->shards[0]];
        b->numShards = 1;
    }
    if (pane->shards[1] >= 0) {
        int n = pane->shards[1];
        if (dword_7ABF80 != 2)
            b->numShards--;
        b->shards[1] = &unk_7ABFA0[n];
        b->numShards++;
    }
    b->corner[0] = &pane->v[0];
    b->corner[1] = &pane->v[1];
    b->corner[2] = &pane->v[3];
    b->corner[3] = &pane->v[2];
    b->hole[0] = hole[0];
    b->hole[1] = hole[1];
    b->unk10 = pane->unk04[1];
    f = RANDOM() * force;
    b->vel.x = f * dir->x * 3.0f;
    b->vel.y = f * dir->y;
    b->vel.z = f * dir->z * 3.0f;
    { Vec3 v; v.x = prop->velocity.x * 25.0f; v.y = prop->velocity.y * 25.0f; v.z = prop->velocity.z * 25.0f;
    b->vel.x += v.x; b->vel.y += v.y; b->vel.z += v.z; }
    b->force = force;
    if (pos && !(b->flags & 0x1000)) {
        Vec3 p;

        p.x = pos->x; p.y = pos->y; p.z = pos->z; p.x += dir->x; p.y += dir->y; p.z += dir->z;
        b->groundY = sub_C3E60(&p, 0.01f, 0.5f, &ground, 0, 0);
        b->flags |= 1;
    }
    sub_129500();
    } else
        sub_128EF0(pane);
}

/* the breakable panes of a prop are gone and nothing falls */
void sub_129EC0(Prop *prop)
{
    Pane **panes = PANES(prop);
    int i, j;

    for (i = 0; i < prop->unk01C; i++) {
        Pane *p = panes[i];

        if (!(p->flags & 0x40C))
            p->time = -60.0f;
        else
            p->time = 0.0f;
        for (j = 0; j < 2; j++)
            if (p->shards[j] >= 0) {
                unk_7ABFA0[p->shards[j]].active = 0;
                p->shards[j] = -1;
            }
        for (j = 0; j < 4; j++)
            if (unk_742360[j].active && unk_742360[j].pane == panes[i])
                unk_742360[j].active = 0;
    }
}

/* where on a pane a point is, 0 to 1 along the edges from its first corner */
static __inline void paneGetUV(Pane *pane, Vec3 *pos, float *uv)
{
    Vec3 a, b, d;

    a.x = pane->v[1].pos.x - pane->v[0].pos.x;
    a.y = pane->v[1].pos.y - pane->v[0].pos.y;
    a.z = pane->v[1].pos.z - pane->v[0].pos.z;
    b.x = pane->v[3].pos.x - pane->v[0].pos.x;
    b.y = pane->v[3].pos.y - pane->v[0].pos.y;
    b.z = pane->v[3].pos.z - pane->v[0].pos.z;
    d.x = pos->x - pane->v[0].pos.x;
    d.y = pos->y - pane->v[0].pos.y;
    d.z = pos->z - pane->v[0].pos.z;
    uv[0] = ((d.x * a.x) + (d.y * a.y) + (d.z * a.z)) / (a.x * a.x + a.y * a.y + a.z * a.z);
    uv[1] = ((d.x * b.x) + (d.y * b.y) + (d.z * b.z)) / (b.x * b.x + b.y * b.y + b.z * b.z);
}

/* a guess that this was a macro, as in d/hud.c: without its brackets the last product of reflect in 0x129F50 (0x12A118) and the test of the flags change */
#define ROOT(a) ((float)sqrt(a))

static __inline void normalize(Vec3 *d, Vec3 *s)
{
    float scale = 1.0f / ROOT(s->x * s->x + s->y * s->y + s->z * s->z);

    d->x = scale * s->x;
    d->y = scale * s->y;
    d->z = scale * s->z;
}

/* the direction after bouncing off a surface */
static __inline void reflect(Vec3 *v, Vec3 *normal)
{
    float dot = (normal->x * v->x) + (normal->y * v->y) + (normal->z * v->z);

    v->x -= (dot * 2.0f) * normal->x;
    v->y -= (dot * 2.0f) * normal->y;
    v->z -= (dot * 2.0f) * normal->z;
}

/* something hits a pane and breaks it
   NONMATCHING: one instruction: pane->flags is tested (0x12A087) behind fdivr, fld and fmul in ours, in front of them in the original. difftest INCOMPLETE (seeds 1, 77, 5303: 4, 3 and 2
   runs the same, none different). 150 made-up panes (all of the code run) are the same, 17 planted mistakes all seen */
void sub_129F50(Prop *prop, Pane *pane, Vec3 *pos, Vec3 *normal, Vec3 *dir, float force)
{
    float hole[2];
    Vec3 d;

    paneGetUV(pane, pos, hole);
    normalize(&d, dir);
    if (pane->flags & 0x100) {
        reflect(&d, normal);
        force *= 0.5f;
    }
    sub_129C20(pos);
    sub_129CA0(prop, pane, hole, &d, force, pos);
}

/* a shot goes through panes; kind is that of its marks, -1 = none */
void sub_12A170(PropHits *hits, int kind, float force, Prop *who)
{
    int i, j;

    for (i = 0; i < hits->count; i++) {
        PropHit *hit = &hits->hit[i];
        Pane *pane = hit->pane;
        int mark = 0;
        int slot, breaks, breakable, special;

        if (pane->parts && !(pane->parts & hit->prop->obj->shownParts))
            continue;
        slot = -1;
        if (pane->flags & 2) {
            Portal *portal = sub_88E90(pane->portal);
            float dot = (hit->dir.x * portal->normal.x) + (hit->dir.y * portal->normal.y) + (hit->dir.z * portal->normal.z);

            if (!((dot >= 0.0f && hit->prop->roomNum == portal->room) || (dot < 0.0f && hit->prop->roomNum != portal->room)))
                continue;
        }
        for (j = 0; j < 4; j++)
            if (!pane->unk10[j]) {
                slot = j;
                break;
            }
        pane->time += RANDOM() * RANDOM() * 3.5f;
        if (!dword_7ABF80)
            pane->time += RANDOM();
        breaks = pane->time >= 1.0f || force >= 1.0f || slot == -1;
        breakable = pane->time >= 0.0f && !(pane->flags & 0x40C);
        special = (pane->flags & 0x40C) && kind != -1 && ((dword_4DEB28[kind].flags & 0x600) || kind == 21);
        mark = (!breaks || !breakable) && !(pane->flags & 0x2000) && !special;
        if (dword_7ABF80 && !(pane->flags & 0x800) && !special) {
            float hole[2];

            paneGetUV(pane, &hit->pos, hole);
            if (kind != 20) {
                SoundRequest sound;

                sub_45390(&sound);
                sound.range = 50.0f;
                sound.hasPos = 1;
                sound.id = 3407;
                sound.pos.x = hit->pos.x;
                sound.pos.y = hit->pos.y;
                sound.pos.z = hit->pos.z;
                sub_45820(&sound);
            }
            sub_1296A0(pane, hole);
        }
        if (mark) {
            if (sub_DC290(kind) && !(pane->flags & 0x2000) && slot >= 0)
                pane->unk10[slot] = (int)sub_115070(kind, hit->prop, 0, &hit->pos, &hit->normal, pane->v, pane->numCorners);
        } else if (breaks && breakable) {
            sub_129F50(hit->prop, pane, &hit->pos, &hit->normal, &hit->dir, force);
            paneBroken(hit->prop, pane, &hit->pos, &hit->normal, &hit->dir, force, who);
        }
    }
}

/* the middle of a pane */
static __inline void paneGetCentre(Pane *pane, Vec3 *centre)
{
    float scale;
    int j;

    centre->x = 0.0f;
    centre->y = 0.0f;
    centre->z = 0.0f;
    scale = 1.0f / pane->numCorners;
    for (j = 0; j < pane->numCorners; j++) {
        centre->x += pane->v[j].pos.x;
        centre->y += pane->v[j].pos.y;
        centre->z += pane->v[j].pos.z;
    }
    centre->x = scale * centre->x;
    centre->y = scale * centre->y;
    centre->z = scale * centre->z;
}

/* returns the old length */
static __inline float normalizeLength(Vec3 *v)
{
    float length = (float)sqrt((v->x * v->x) + (v->y * v->y) + (v->z * v->z));
    float scale = 1.0f / length;

    v->x = scale * v->x;
    v->y = scale * v->y;
    v->z = scale * v->z;
    return length;
}

/* an explosion breaks the panes of a prop whose middle is inside the box
   NONMATCHING: four instructions of the length in another order. difftest INCOMPLETE (seeds 1, 77, 5303: 22, 12 and 14 runs the same, none different, up to 29% executed).
   200 made-up explosions (all of the code run) are the same; 69 of 76 planted mistakes were seen */
void sub_12A590(Prop *prop, Damage *hit, float force, Vec3 *box)
{
    Pane **panes = PANES(prop);
    int i;

    if (!panes)
        return;
    for (i = 0; i < prop->unk01C; i++) {
        Pane *pane = panes[i];
        Vec3 c, d;
        float length, f;
        float hole[2];

        if (!(pane->time >= 0.0f))
            continue;
        paneGetCentre(pane, &c);
        if (box && !(c.x >= box[0].x && c.x < box[1].x && c.y >= box[0].y && c.y < box[1].y && c.z >= box[0].z && c.z < box[1].z))
            continue;
        d.x = c.x - hit->position->x;
        d.y = c.y - hit->position->y;
        d.z = c.z - hit->position->z;
        length = normalizeLength(&d);
        f = (1.0f - length / hit->unk54) * force * 0.2f;
        if (f > 0.0f) {
            Vec3 a, b, pos;

            hole[0] = RANDOM();
            hole[1] = RANDOM();
            a.x = pane->v[1].pos.x - pane->v[0].pos.x;
            a.y = pane->v[1].pos.y - pane->v[0].pos.y;
            a.z = pane->v[1].pos.z - pane->v[0].pos.z;
            b.x = pane->v[2].pos.x - pane->v[0].pos.x;
            b.y = pane->v[2].pos.y - pane->v[0].pos.y;
            b.z = pane->v[2].pos.z - pane->v[0].pos.z;
            pos.x = (a.x * hole[0]) + (b.x * hole[1]) + pane->v[0].pos.x;
            pos.y = (a.y * hole[0]) + (b.y * hole[1]) + pane->v[0].pos.y;
            pos.z = (a.z * hole[0]) + (b.z * hole[1]) + pane->v[0].pos.z;
            if (!(pane->flags & 0x40C)) {
                Vec3 n;

                n.x = (a.y * b.z) - (a.z * b.y);
                n.y = (a.z * b.x) - (a.x * b.z);
                n.z = (a.x * b.y) - (a.y * b.x);
                sub_129C20(&pane->v[0].pos);
                n.x = ((absf(n.x) * d.x) + d.x) * 0.5f;
                n.y = ((absf(n.y) * d.y) + d.y) * 0.5f;
                n.z = ((absf(n.z) * d.z) + d.z) * 0.5f;
                sub_129CA0(prop, pane, hole, &n, f, &pos);
            } else if (dword_7ABF80 && !(pane->flags & 0x800)) {
                SoundRequest sound;

                sub_45390(&sound);
                sound.range = 50.0f;
                sound.hasPos = 1;
                sound.id = 3407;
                sound.pos.x = pos.x;
                sound.pos.y = pos.y;
                sound.pos.z = pos.z;
                sub_45820(&sound);
                sub_1296A0(pane, hole);
            }
        }
    }
}

void vtxWritePos(int *v);        /* copies the three words */

#define ADD_ALPHA(c) (((c) & 0xFFFFFF) | alpha)
/* the alpha of 7 bits as one of 8 */
#define FULL_ALPHA(c) (((c) & 0xFFFFFF) ^ (((c) & 0xFF000000) * 2 + 0x1000000))

static __forceinline void putUv(float u, float v)
{
    *g_vtxOut = u;
    g_vtxOut++;
    *g_vtxOut = v;
    g_vtxOut++;
}

#define PUT_CORNER(corner, c) { \
    vtxWritePos((int *)&(corner).pos); \
    *(unsigned int *)g_vtxOut = (c); \
    g_vtxOut++; \
    putUv((corner).uv[0] + pane->unk20[0], (corner).uv[1] + pane->unk20[1]); \
}

/* the panes of a prop, whole or fading for two seconds; those with flag 2 only from one side, with 8 or 16 clearer from afar, and what is left
   round the holes in them */
void sub_12AA90(Prop *prop, int unused)
{
    Pane **panes = prop->panes;
    int i;

    if (prop->unk01C > 0)
        sub_1C6F0((Mtx *)dword_7B0CC0->mtx208);
    for (i = 0; i < prop->unk01C; i++) {
        Pane *pane = panes[i];
        unsigned int alpha;
        unsigned int colour[4];
        int texture;
        float far;

        if (pane->parts && !(prop->obj->shownParts & pane->parts))
            continue;
        if (!(pane->time >= -2.0f))
            continue;
        alpha = (unsigned int)(((pane->time + 2.0f) * 0.5f) * 127.0f) << 24;
        texture = -1;
        far = 0.0f;
        if (pane->numCorners != 4)
            continue;
        if (S32(prop->obj->model, 0x10))
            texture = *(int *)(S32(prop->obj->model, 0x10) + pane->unk04[0] * 16);
        if (pane->flags & 2) {
            Vec3 *eye = &dword_7B0CC0->unk27C;
            Portal *portal = sub_88E90(pane->portal);
            float dx = pane->v[0].pos.x - eye->x;
            float dy = pane->v[0].pos.y - eye->y;
            float dz = pane->v[0].pos.z - eye->z;
            float side = portal->normal.x * dx + portal->normal.y * dy + portal->normal.z * dz;

            if (!((side >= 0.0f && prop->roomNum == portal->room) || (side < 0.0f && prop->roomNum != portal->room)))
                continue;
            if (pane->flags & 0x18) {
                float square = dx * dx + dy * dy + dz * dz;

                if (square > (pane->flags & 0x10 ? 36.0f : 25.0f) && !(dword_7B0CC0->flags & 0x80)) {
                    if (square > (pane->flags & 0x10 ? 400.0f : 121.0f))
                        far = 1.0f;
                    else if (pane->flags & 0x10)
                        far = ((float)sqrt(square) - 6.0f) * 0.071428575f;
                    else
                        far = ((float)sqrt(square) - 5.0f) * 0.16666667f;
                }
            }
        }
        if (pane->time >= 0.0f) {
            colour[0] = pane->v[0].unk18;
            colour[1] = pane->v[1].unk18;
            colour[2] = pane->v[2].unk18;
            colour[3] = pane->v[3].unk18;
        } else {
            colour[0] = ADD_ALPHA(pane->v[0].unk18);
            colour[1] = ADD_ALPHA(pane->v[1].unk18);
            colour[2] = ADD_ALPHA(pane->v[2].unk18);
            colour[3] = ADD_ALPHA(pane->v[3].unk18);
        }
        if ((pane->flags & 2) && (pane->flags & 0x18)) {
            float *projection = dword_665268[0];
            Mtx view, both;

            colour[0] = FULL_ALPHA(colour[0]);
            colour[1] = FULL_ALPHA(colour[1]);
            colour[2] = FULL_ALPHA(colour[2]);
            colour[3] = FULL_ALPHA(colour[3]);
            sub_214C0();
            sub_1530E0(&view, dword_7B0CC0->mtx208);
            matMul(&both, projection, &view);
            dword_665268[1] = (float *)&view;
            dword_665268[2] = (float *)&both;
            dword_6652E0[0] = texture;
            dword_665308[0].x = far;
            dword_665308[0].y = far;
            dword_665308[0].z = far;
            dword_665308[0].w = far;
            sub_2A2D0(27);
            sub_2A310(0);
            sub_18EA0(6, 13, 22, pane->numCorners);
            PUT_CORNER(pane->v[0], colour[0]);
            PUT_CORNER(pane->v[1], colour[1]);
            PUT_CORNER(pane->v[2], colour[2]);
            PUT_CORNER(pane->v[3], colour[3]);
            sub_459D0();
            sub_2A320();
            sub_2A2D0(-1);
        } else {
            sub_1D0B0(0x91, 0, pane->numCorners, texture);
            sub_F9250(&pane->v[0].pos, colour[0], pane->v[0].uv[0] + pane->unk20[0], pane->v[0].uv[1] + pane->unk20[1],
                      &pane->v[1].pos, colour[1], pane->v[1].uv[0] + pane->unk20[0], pane->v[1].uv[1] + pane->unk20[1],
                      &pane->v[2].pos, colour[2], pane->v[2].uv[0] + pane->unk20[0], pane->v[2].uv[1] + pane->unk20[1],
                      &pane->v[3].pos, colour[3], pane->v[3].uv[0] + pane->unk20[0], pane->v[3].uv[1] + pane->unk20[1]);
            sub_1D380();
        }
        if (pane->shards[0] >= 0)
            sub_129240(pane, &unk_7ABFA0[pane->shards[0]]);
        if (pane->shards[1] >= 0)
            sub_129240(pane, &unk_7ABFA0[pane->shards[1]]);
    }
}

/* somebody goes from one place to another and breaks the panes between them (guess) */
void sub_12B0A0(Prop *prop, Prop *who, Vec3 *from, int a4, Vec3 *to)
{
    Pane **panes = PANES(prop);
    Vec3 dir, pos, d;
    float length;
    int i;

    if (!panes)
        return;
    dir.x = to->x - from->x;
    dir.y = to->y - from->y;
    dir.z = to->z - from->z;
    length = (dir.x * dir.x) + (dir.y * dir.y) + (dir.z * dir.z);
    for (i = 0; i < prop->unk01C; i++) {
        Pane *pane = panes[i];

        if (pane->time >= 0.0f && !(pane->flags & 0x40C) && sub_49C60(from, &dir, length, pane, &pos, 0)) {
            d.x = pos.x - from->x;
            d.y = pos.y - from->y;
            d.z = pos.z - from->z;
            who->flags &= ~0x20;
            if (!sub_88C60(who->roomNum, from, &d, 0, 0, 0, 0, 0x2000070, 0, 0)) {
                if (who->kind == 8)
                    statAdd(33, S32(who->data, 8), 1.0f);
                sub_129F50(prop, pane, &pos, &pane->normal, &dir, 0.25f);
                paneBroken(prop, pane, &pos, &pane->normal, &dir, 0.25f, who);
            }
            who->flags |= 0x20;
        }
    }
}

/* the same for everything in a room */
void sub_12B260(int room, Prop *who, Vec3 *from, int a4, Vec3 *to)
{
    int i;

    if (room <= g_numRooms && (g_roomObjs[room]->flags & 0x20))
        sub_12B0A0(g_roomObjs[room], who, from, a4, to);
    for (i = 0; i < dword_7B54E0[room]; i++) {
        Prop *prop = dword_7B5F00[room][i];

        if ((prop->def->flags & 1) && (prop->flags & 0x20) && !(prop->flags & 0x100) && prop->kind != 8)
            sub_12B0A0(prop, who, from, a4, to);
    }
}

/* a character runs or jumps through panes */
void sub_12B310(int chr, Prop *prop, Vec3 *from, Vec3 *to, float height, float radius)
{
    Pane **panes = PANES(prop);
    Vec3 dir, start, pos;
    float length, force;
    int i;

    if (!panes)
        return;
    dir.x = to->x - from->x;
    dir.y = to->y - from->y;
    dir.z = to->z - from->z;
    start.x = from->x;
    start.y = from->y + height;
    start.z = from->z;
    length = ((radius - 0.03f) * (radius - 0.03f)) + (dir.z * dir.z) + (dir.y * dir.y) + (dir.x * dir.x);
    for (i = 0; i < prop->unk01C; i++) {
        Pane *pane = panes[i];

        if (pane->time >= 0.0f && !(pane->flags & 0x40C) && sub_49C60(&start, &dir, length, pane, &pos, 0) && dword_4E7944 > 0) {
            float speed = (float)sqrt(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z) / dword_4E794C;

            statAdd(33, chr, 1.0f);
            speed *= 10.0f;
            force = speed;
            sub_129F50(prop, pane, &pos, &pane->normal, &dir, force);
            paneBroken(prop, pane, &pos, &pane->normal, &dir, force, g_chrs[chr].prop);
        }
    }
}

void sub_12B4F0(int chr, int room, Vec3 *from, Vec3 *to, float height, float radius)
{
    int i;

    if (room <= g_numRooms && (g_roomObjs[room]->flags & 0x40))
        sub_12B310(chr, g_roomObjs[room], from, to, height, radius);
    for (i = 0; i < dword_7B54E0[room]; i++) {
        Prop *prop = dword_7B5F00[room][i];

        if ((prop->def->flags & 1) && (prop->flags & 0x40) && !(prop->flags & 0x100) && prop->kind != 8)
            sub_12B310(chr, prop, from, to, height, radius);
    }
}
