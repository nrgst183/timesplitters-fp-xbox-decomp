#include <math.h>
#include <string.h>
#include "actors.h"
#include "rooms.h"
#include "pool.h"
#include "level.h"
#include "system.h"
#include "game.h"
#include "model.h"
#include "chrmove.h"
#include "cpu.h"
#include "maths.h"
#include "nearby.h"
#include "draw.h"
#include "propcalls.h"
#include "chrcalls.h"
#include "gamecalls.h"
#include "contact.h"

/* Generic prop (world object) helpers. p->data depends on p->kind; kind 4 is a door. */



/* shows or hides one part of the prop's model */
void propSetPartShown(Prop *p, int part, int shown)
{
    if (p && p->obj && part >= 0 && part < 32) {
        if (shown)
            p->obj->shownParts |= 1 << part;
        else
            p->obj->shownParts &= ~(1 << part);
    }
}


extern Prop *dword_72F2A0[];            /* what stands in the way of characters, filled in before a move (guess), and how many */
extern int dword_715FA4;
float sub_47440(float x, float z, float radius, float dx, float dz, float px, float pz, float other, float *normal);

#define RANDOM() (syncRand() * 2.3283064e-10f)
/* Tests a move against characters and body outlines. A nearer character sets the return index (initially -1).
   A later body hit can replace the hit record without clearing that index.
   For character hits, type 77 on either side scales both radii by 0.8. Otherwise both radii are
   halved only when the mover has a prop and neither prop has a player. */
/* NONMATCHING: one of 232 instructions: the 1.0 of part is loaded in front of the first test of the loop, ours loads it behind that test. Differential test: INCOMPLETE with seeds 1, 77 and 5303 (14, 17 and 11 runs the same, none different, 44 to 58% executed) */
int sub_A3AE0(ChrMove *m, float *box, Vec3 *from, float radius, float height, float *dir, MoveHit *hit)
{
    unsigned int flags = 0;
    Prop *own = m->num != -1 ? g_chrs[m->num].prop : 0;
    MoveHit found;
    float normal[2];
    int i, who = -1;

    memset(&found, 0, sizeof(found));
    found.t = 1.0f;
    if (m->num != -1 && g_chrs[m->num].unkC14) {
        flags = g_chrs[m->num].unkC14->flags;
        g_chrs[m->num].unkC14->flags &= ~0x40;
    }
    for (i = 0; i < dword_715FA4; i++) {
        Prop *prop = dword_72F2A0[i];
        float part = 1.0f;

        if (!(prop->flags & 0x40))
            continue;
        if (prop->kind == 8) {
            Chr  *chr = prop->chr;
            float t;

            if ((m->num > -1 && g_chrs[m->num].type48 == 77) || chr->type48 == 77)
                part = 0.8f;
            else if (own && !own->player && !prop->player)
                part = 0.5f;
            if (chr->type48 == 70)
                t = sub_47440(from->x, from->z, radius * part, dir[0], dir[1], prop->centre.x + prop->pos.x, prop->centre.z + prop->pos.z,
                              dword_53A3C8[70].unk24 * part, normal);
            else
                t = sub_47440(from->x, from->z, radius * part, dir[0], dir[1], prop->pos.x, prop->pos.z, dword_53A3C8[chr->type48].unk24 * part, normal);
            if (found.t > t) {
                who = prop->chr->index;
                found.t = t;
                found.piece = 0;
                found.x = normal[0];
                found.z = normal[1];
                found.prop = prop;
            }
        } else if (prop->body && (bodyGetFlags(prop->body) & 0x200000)) {
            float (*corner)[2] = (float (*)[2])sub_167A90(prop->body);
            int k = 4, next = 0;

            while (k != 0) {
                float t, *a, *b;

                a = corner[next];
                b = corner[--k];
                next = k;
                t = sub_471A0(from->x, from->z, radius, dir[0], dir[1], a[0], a[1], b[0], b[1], normal);

                if (found.t > t) {
                    found.t = t;
                    found.piece = 0;
                    found.x = normal[0];
                    found.z = normal[1];
                    found.prop = prop;
                    break;
                }
            }
        }
    }
    if (m->num != -1 && g_chrs[m->num].unkC14)
        g_chrs[m->num].unkC14->flags = flags;
    if (hit) {
        hit->piece = found.piece;
        hit->x = found.x;
        hit->z = found.z;
        hit->t = found.t;
        hit->prop = found.prop;
    }
    return who;
}

int sub_A3E10(Prop *p)
{
    if (p->kind == 4 && p->door->state == 3) {
        sub_B2270(p, 1);
        return 1;
    }
    return 0;
}

#define FAR 3.4028235e38f

/* push a place out of the outline of a prop: by the shortest of three ways that is free. A closing door opens again instead */
/* FORM UNCERTAIN: that the side and the way are pairs, and one way serves the loop and the end, is shown by the PS2 demo of the same game; the original shows no array,
   but with four plain floats registers are exchanged. The order of the sums is free by the bytes. Whether one pair is enough was not tested */
static void sub_A3E40(Vec3 *pos, ChrMove *m, Prop *prop, float radius, float height, MoveHit *hit)
{
    int i, in = 0, out = 0;

    hit->distance = radius;
    hit->nearPiece = 0;
    if (!(prop->def->flags & 2))
        return;
    if (m->num != -1 && g_chrs[m->num].unkC04 == prop)
        return;
    for (i = 0; i < prop->unk1E4; i++) {                /* how often a line from the place crosses the outline, by direction */
        Piece *p = prop->unk1F4[i];

        if (pos->y + height > p->a.y && p->b.y > pos->y) {
            int above = p->a.z >= pos->z;
            int above2 = p->b.z >= pos->z;

            if (above != above2) {
                float x = p->b.x - pos->x;
                float z = p->b.z - pos->z;

                if (((p->a.x - p->b.x) * z >= (p->a.z - p->b.z) * x) == above2) {
                    if ((p->b.z - p->a.z) * x + (p->a.x - p->b.x) * z > 0.0f)
                        in++;
                    else
                        out++;
                }
            }
        }
    }
    if (in > out) {
        float dist[3], normal[3][2], delta[2];

        if (sub_A3E10(prop)) {
            hit->nearPiece = 0;
            hit->distance = radius;
            return;
        }
        dist[0] = FAR;
        dist[1] = FAR;
        dist[2] = FAR;
        normal[0][0] = 0.0f;
        normal[0][1] = 0.0f;
        normal[1][0] = 0.0f;
        normal[1][1] = 0.0f;
        normal[2][0] = 0.0f;
        normal[2][1] = 0.0f;
        for (i = 0; i < prop->unk1E4; i++) {            /* the three closest sides */
            Piece *p = prop->unk1F4[i];

            if (pos->y + height > p->a.y && p->b.y > pos->y) {
                float n[2], scale, d;

                n[0] = p->b.z - p->a.z;
                n[1] = p->a.x - p->b.x;
                scale = divSqrt(1.0f, n[0] * n[0] + n[1] * n[1]);
                n[0] = scale * n[0];
                n[1] = scale * n[1];
                delta[0] = p->a.x - pos->x;
                delta[1] = p->a.z - pos->z;
                d = delta[0] * n[0] + delta[1] * n[1];
                if (d > 0.0f) {
                    if (dist[0] > d) {
                        dist[2] = dist[1];
                        normal[2][0] = normal[1][0];
                        normal[2][1] = normal[1][1];
                        dist[1] = dist[0];
                        normal[1][0] = normal[0][0];
                        normal[1][1] = normal[0][1];
                        dist[0] = d;
                        normal[0][0] = n[0];
                        normal[0][1] = n[1];
                    } else if (dist[1] > d) {
                        dist[2] = dist[1];
                        normal[2][0] = normal[1][0];
                        normal[2][1] = normal[1][1];
                        dist[1] = d;
                        normal[1][0] = n[0];
                        normal[1][1] = n[1];
                    } else if (dist[2] > d) {
                        dist[2] = d;
                        normal[2][0] = n[0];
                        normal[2][1] = n[1];
                    }
                }
            }
        }
        if (dist[0] < FAR) {
            int result = 0;
            Vec3 to;

            prop->flags &= ~0x40;
            for (i = 0; i < 3; i++) {
                if (dist[i] < FAR) {
                    Vec3 old;
                    float way;

                    old.x = pos->x;
                    old.y = pos->y;
                    old.z = pos->z;
                    way = dist[i] + 0.02f;
                    to.x = normal[i][0] * way + pos->x;
                    to.y = pos->y;
                    to.z = normal[i][1] * way + pos->z;
                    result = sub_C4700(m, pos, &to, height, radius, 0, 0, 0, 0);
                    if (!(result & 2))
                        break;
                    pos->x = old.x;
                    pos->y = old.y;
                    pos->z = old.z;
                }
            }
            prop->flags |= 0x40;
            if (!(result & 2)) {
                float len2;

                pos->x = to.x;
                pos->y = to.y;
                pos->z = to.z;
                delta[0] = pos->x - prop->pos.x;
                delta[1] = pos->z - prop->pos.z;
                len2 = delta[0] * delta[0] + delta[1] * delta[1];
                if (len2 > 0.0f) {
                    float scale = divSqrt(1.0f, len2);

                    delta[0] = scale * delta[0];
                    delta[1] = scale * delta[1];
                }
                hit->x = delta[0];
                hit->z = delta[1];
                hit->t = 0.0f;
                hit->nearX = delta[0];
                hit->nearZ = delta[1];
                hit->distance = radius * 0.1f;
            }
        }
    }
}

/* the character or prop that a place is too close to, and the way out of it. Two characters without a player keep more distance */
void sub_A4330(ChrMove *m, float *box, Vec3 *pos, float radius, float height, MoveHit *hit)
{
    unsigned int flags = 0;
    Prop *own = m->num != -1 ? g_chrs[m->num].prop : 0;
    MoveHit found;
    int i;

    memset(&found, 0, sizeof(found));
    found.distance = radius;
    if (m->num != -1 && g_chrs[m->num].unkC14) {
        flags = g_chrs[m->num].unkC14->flags;
        g_chrs[m->num].unkC14->flags &= ~0x40;
    }
    for (i = 0; i < dword_715FA4; i++) {
        Prop *prop = dword_72F2A0[i];

        if (!(prop->flags & 0x40))
            continue;
        if (prop->kind == 8) {
            float dx = pos->x - prop->pos.x;
            float dz = pos->z - prop->pos.z;
            float d;

            if ((!own || !own->player) && !prop->player) {
                if ((m->num > -1 && g_chrs[m->num].type48 == 77) || prop->chr->type48 == 77) {
                    dx *= 1.6f;
                    dz *= 1.6f;
                } else {
                    dx *= 2.0f;
                    dz *= 2.0f;
                }
            }
            d = dz * dz + dx * dx;
            if ((found.distance + radius) * (found.distance + radius) > d) {
                float length = (float)sqrt(d);
                found.distance = length - radius;
                found.nearPiece = 0;
                found.nearProp = prop;
                if (length > 0.0f && (dx != 0.0f || dz != 0.0f)) {
                    float scale = 1.0f / length;

                    found.nearX = scale * dx;
                    found.nearZ = scale * dz;
                } else {                                /* at the same place: any direction */
                    float way[2], scale;

                    way[0] = RANDOM() * 2.0f - 1.0f;
                    way[1] = RANDOM() * 2.0f - 1.0f;
                    scale = 1.0f / (way[1] * way[1] + way[0] * way[0]);
                    way[0] *= scale;
                    way[1] *= scale;
                    found.nearX = way[0];
                    found.nearZ = way[1];
                }
            }
        } else if (prop->unk1F4) {
            MoveHit h;

            memset(&h, 0, sizeof(h));
            sub_A3E40(pos, m, prop, radius, height, &h);
            if (found.distance > h.distance) {
                found.nearX = h.nearX;
                found.nearPiece = h.nearPiece;
                found.nearZ = h.nearZ;
                found.distance = h.distance;
                found.nearProp = prop;
            }
        }
    }
    if (m->num != -1 && g_chrs[m->num].unkC14)
        g_chrs[m->num].unkC14->flags = flags;
    if (hit) {
        hit->nearX = found.nearX;
        hit->nearPiece = found.nearPiece;
        hit->nearZ = found.nearZ;
        hit->distance = found.distance;
        hit->nearProp = found.nearProp;
    }
}

void sub_12B260(int room, Prop *who, Vec3 *from, Vec3 *a4, Vec3 *to);

#define MIN3(a, b, c) ((b) > (a) && (c) > (a) ? (a) : (c) > (b) ? (b) : (c))
#define MAX3(a, b, c) ((a) > (b) && (a) > (c) ? (a) : (b) > (c) ? (b) : (c))

/* the shot of a prop with a character or a player from one point past another to a third: breaks the glass on the way (guess) and says what it hits,
   not itself, and where */
Prop *sub_A4830(Prop *prop, Vec3 *from, Vec3 *by, Vec3 *to, Vec3 *hitPos, Vec3 *hitNormal, int flags)
{
    Vec3  eye, way, dir, pos, normal, box[2];
    int   rooms[31], room, n, i;      /* one more than are asked for */
    Prop *hit;

    if (prop->player) {
        eye.x = prop->player->unk0B4.x;
        eye.y = prop->player->unk0B4.y;
        eye.z = prop->player->unk0B4.z;
    } else {
        eye.x = prop->chr->shotPos.x;
        eye.y = prop->chr->shotPos.y;
        eye.z = prop->chr->shotPos.z;
    }
    way.x = from->x - eye.x;
    way.y = from->y - eye.y;
    way.z = from->z - eye.z;
    room = sub_888A0(&eye, prop->roomNum, &way, 0);
    box[0].x = MIN3(from->x, by->x, to->x);
    box[1].x = MAX3(from->x, by->x, to->x);
    box[0].y = MIN3(from->y, by->y, to->y);
    box[1].y = MAX3(from->y, by->y, to->y);
    box[0].z = MIN3(from->z, by->z, to->z);
    box[1].z = MAX3(from->z, by->z, to->z);
    n = bgFindRooms(room, box, rooms, 30);
    for (i = 0; i < n; i++)
        sub_12B260(rooms[i], prop, from, by, to);
    dir.x = to->x - from->x;
    dir.y = to->y - from->y;
    dir.z = to->z - from->z;
    prop->flags &= ~0x20;
    hit = sub_88C60(room, from, &dir, 0, &pos, &normal, 0, flags, 0, 0);
    prop->flags |= 0x20;
    if (hit) {
        if (hitPos) {
            hitPos->x = pos.x;
            hitPos->y = pos.y;
            hitPos->z = pos.z;
        }
        if (hitNormal) {
            hitNormal->x = normal.x;
            hitNormal->y = normal.y;
            hitNormal->z = normal.z;
        }
    }
    return hit;
}

Prop *sub_A4B40(Prop *prop, Vec3 *from, Vec3 *by, Vec3 *to, Vec3 *hitPos, Vec3 *hitNormal) { return sub_A4830(prop, from, by, to, hitPos, hitNormal, 0); }

/* is there room for n more props? */
int propCanAlloc(int n) { return dword_7B4FAC - dword_7B65B8 + n + 4 < dword_72F5E4; }

int sub_A4CA0(Prop *p)
{
    return p->unk0AC >= p->unk218 && p->unk218 + 0.05f > p->unk0AC;
}

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* the part of the screen that the box of a prop covers and, if asked for, its middle depth. Returns how many of the eight corners are in front of the
   eye; clip: stay inside of the view */
int sub_A4D70(Prop *prop, int *x0, int *y0, int *x1, int *y1, float *depth, int clip)
{
    int seen = 8;
    int left = dword_7E71C8->x1, right = dword_7E71C8->x0;
    int top = dword_7E71C8->y1, bottom = dword_7E71C8->y0;
    Vec3 *centre = &prop->centre;
    Vec3 least, most;
    int i;

    least.x = (centre->x + prop->pos.x) - prop->unk1C0.x;
    least.y = (centre->y + prop->pos.y) - prop->unk1C0.y;
    least.z = (centre->z + prop->pos.z) - prop->unk1C0.z;
    most.x = (prop->centre.x + prop->unk1C0.x) + prop->pos.x;
    most.y = (prop->centre.y + prop->unk1C0.y) + prop->pos.y;
    most.z = (prop->centre.z + prop->unk1C0.z) + prop->pos.z;
    if (depth)
        *depth = 0.0f;
    for (i = 0; i < 8; i++) {
        Vec3 corner;
        int x, y;
        float z;

        corner.x = i & 1 ? least.x : most.x;
        corner.y = i & 2 ? least.y : most.y;
        corner.z = i & 4 ? least.z : most.z;
        if (worldToScreenI(&corner.x, &x, &y, &z, clip == 0) & 2)
            seen--;
        else if (depth)
            *depth += z;
        if (x < left)
            left = x;
        if (x > right)
            right = x;
        if (y < top)
            top = y;
        if (y > bottom)
            bottom = y;
    }
    if (seen) {
        if (depth)
            *depth /= seen;
        if (clip) {
            *x0 = MAX(dword_7E71C8->x0, MIN(left, dword_7E71C8->x1));
            *x1 = MAX(dword_7E71C8->x0, MIN(right, dword_7E71C8->x1));
            *y0 = MAX(dword_7E71C8->y0, MIN(top, dword_7E71C8->y1));
            *y1 = MAX(dword_7E71C8->y0, MIN(bottom, dword_7E71C8->y1));
        } else {
            *x0 = left;
            *x1 = right;
            *y0 = top;
            *y1 = bottom;
        }
    } else {
        *y1 = 0;
        *y0 = 0;
        *x1 = 0;
        *x0 = 0;
    }
    return seen;
}

void sub_A4CE0(void)
{
    int i;
    for (i = 0; i < dword_7B4FA8; i++) {
        Prop *p = dword_7161C8[i];
        if (!(p->flags & 0x80000000) && (p->room & 0xFFFF) && p->unk174)
            p->unk174(p, 0);
    }
}

void propThinkAll(void)
{
    Prop *p;
    for (p = dword_7B4CB8 = dword_7B4CC0; p; p = dword_7B4CB8 = dword_7B4CB8->next)
        if (p->think)
            p->think(p, 1);
}


static Vec3 dword_715F98;

/* the middle of a prop; the same place is used for the next one */
Vec3 *sub_A5A60(Prop *prop)
{
    dword_715F98.x = prop->centre.x + prop->pos.x;
    dword_715F98.y = prop->centre.y + prop->pos.y;
    dword_715F98.z = prop->centre.z + prop->pos.z;
    return &dword_715F98;
}

int sub_A5AB0(Prop *prop)
{
    int view = 0;
    if (sub_C9BB0() && !sub_C9BC0())
        view = sub_C9F50()->num;
    return prop->room == view || prop->room == 0;
}


Prop *propCreate(int model, Vec3 *pos, Vec3 *rot, int c, void *setup)
{
    int kind = dword_791D4C[word_78B860[model]].kind;
    return sub_A6EC0(kind, model, pos, rot, c, setup);
}

ObjInst *sub_9F510(Prop *p, int a);
void sub_A7070(Prop *p, int a) { p->unk0A4 = sub_9F510(p, a); }

void propFree(Prop *p)
{
    propCallHandler(p, 1, 0);
    sub_A7090(p);
}

void sub_A9030(Prop *p, int b, int c, int d, int e, int f, int g, int h) { sub_A5820(p, b, c, d, e, 0, f, g, h, 0); }

extern Pool unk_7329F0;
extern char unk_7327B0[];

void sub_AE910(void) { poolInit(&unk_7329F0, 36, unk_7327B0, 16); }

void sub_AE930(void) { poolReset(&unk_7329F0); }

void sub_AE940(Prop *prop, void *unused)
{
    void *data = poolAlloc(&unk_7329F0);

    prop->data = data;
    if (data)
        memset(data, 0, 36);
}

void sub_AE980(Prop *p, void *arg)
{
    if (p) {
        poolFree(&unk_7329F0, p->data);
        p->data = 0;
    }
}

void sub_AE940(Prop *, void *), sub_AE9B0(Prop *, void *);
void sub_AEA20(void)
{
    propSetHandler(0x4000000, 0, sub_AE940);
    propSetHandler(0x4000000, 3, sub_AE9B0);
    propSetHandler(0x4000000, 1, sub_AE980);
}


int sub_B0550(Chr *c, Prop *p)
{
    Door *d = p->door;
    return d->item >= 0 && chrHitsFind(&c->hits, 512, d->item);
}

/* 65 records of 152 bytes */

void sub_B0590(void)
{
    dword_732A08 = 0;
    memset(dword_732A04, 0, 0x26A0);
}

void sub_B05B0(void)
{
    dword_732A04 = memAlloc(0x26A0, 1);
    dword_732A08 = 0;
    memset(dword_732A04, 0, 0x26A0);
}

Door *sub_B0EA0(int key)
{
    int i;
    for (i = 0; i < dword_732A08; i++)
        if (dword_732A04[i].key == key)
            return &dword_732A04[i];
    return 0;
}

int sub_B0770(Prop *p)
{
    if (dword_7DE318 && p->handlerTime && (p->handlerTime == dword_7DE318 || p->handlerTime == dword_7DE318 - dword_4E7944))
        return 1;
    return 0;
}

void propDataSetFlags(Prop *p, int flags)
{
    if (p) {
        Door *d = p->door;
        if (d)
            d->flags |= flags;
    }
}

void propDataClearFlags(Prop *p, int flags)
{
    if (p) {
        Door *d = p->door;
        if (d)
            d->flags &= ~flags;
    }
}

int sub_B0F60(Prop *p)
{
    if (p) {
        Door *d = p->door;
        if (d->state == 1 || d->state == 2)
            return 1;
    }
    return 0;
}

int sub_B0F90(Prop *p)
{
    if (p)
        return p->door->state == 0;
    return 0;
}

/* The characters within a distance that nothing hides, up to max of them; the number of all */
int sub_A4B70(Vec3 *pos, int room, float range, int max, Prop **out)
{
    float limit = range * range;
    int i, n = 0;
    for (i = 0; i < dword_74C37C; i++) {
        Chr *chr = dword_7A3580[i];
        if (chr) {
            Prop *p = chr->prop;
            Vec3 d;
            d.x = p->pos.x - pos->x;
            d.y = p->pos.y + 1.0f - pos->y;
            d.z = p->pos.z - pos->z;
            if (limit > d.x * d.x + d.y * d.y + d.z * d.z && !sub_88C60(room, pos, &d, 0, 0, 0, 0, -3, 0, 0)) {
                if (n < max && out)
                    out[n] = p;
                n++;
            }
        }
    }
    return n;
}

/* 0 to 127 */
static __inline int limitColour(int x)
{
    return MAX(0, MIN(127, x));
}

/* The colours of the vertices of a part: something is added to each, or they are replaced where a value is given
   FORM UNCERTAIN: mesh holds the end of the table of parts first and a part's entry in the loop; that it held the end is a guess. Shown: behind the inner loop the part's address comes back from the stack in front of i (0xA59C7, 0xA59CB).
   In the texts tried our compiler does that only when mesh is set in front of i. Not the same code: another start value, an unread int, mesh declared there without a value. The same bytes: mesh = 0 or mesh = &parts[part] there, which nobody reads.
   mesh is set in the loop because the original keeps base and offset apart at both uses (a5860, a58a2); in is read in front of the store of out (a58a2, a58a6) */
void sub_A5820(Prop *p, int part, char red, char green, char blue, char alpha, unsigned char setRed, unsigned char setGreen, unsigned char setBlue, unsigned char setAlpha)
{
    RoomMesh *mesh = (RoomMesh *)p->obj->model;
    RoomMesh *parts = mesh - p->obj->model->numParts;
    int i, k, size;

    for (i = 0; i < 3; i++) {
        mesh = &parts[part];
        if (mesh->unk00[i][4]) {
            unsigned int *colours, *out, *in;

            sub_96A40(p->obj, part, i, 4);
            colours = (unsigned int *)sub_968C0(p->obj, part, i, 4, 0, 0, &size);
            if (colours) {
                in = (unsigned int *)mesh->unk00[i][4];
                out = colours;
                for (k = 0; k < size; k++) {
                    unsigned int old = *in++;
                    int oldRed = old & 0xFF, oldGreen = (old >> 8) & 0xFF, oldBlue = (old >> 16) & 0xFF, oldAlpha = old >> 24;
                    int r = limitColour((char)red + oldRed);
                    int g = limitColour((char)green + oldGreen);
                    int b = limitColour((char)blue + oldBlue);
                    int a = limitColour((char)alpha + oldAlpha);

                    if ((unsigned char)setRed)
                        r = (unsigned char)setRed;
                    if ((unsigned char)setGreen)
                        g = (unsigned char)setGreen;
                    if ((unsigned char)setBlue)
                        b = (unsigned char)setBlue;
                    if (setAlpha)
                        a = setAlpha;
                    *out++ = ((((a << 8) | b) << 8 | g) << 8) | r;
                }
            }
        }
    }
}

int  sub_17A120(Chr *chr);
void sub_C4C80(ChrMove *m, Prop *prop, float *box, int a);

/* lists the props in some rooms that a character can run into, at most 16 */
void sub_A3890(ChrMove *m, float *box, int *rooms, int count, int moving, int flags, int a, int b, int c)
{
    Prop *who = m->num != -1 ? g_chrs[m->num].prop : 0;
    int   i, k;

    dword_715FA4 = 0;
    for (k = 0; k < count; k++) {
        for (i = 0; i < dword_7B54E0[rooms[k]]; i++) {
            Prop *prop = dword_7B5F00[rooms[k]][i];
            int   found;

            if ((prop->flags & 0x80000000) || (!a && (prop->def->flags & 0x2000)))
                continue;
            if (!(moving && (prop->def->flags & 4)) && !(prop->def->flags & 2))
                continue;
            if (prop->kind & flags)
                continue;
            if (prop->kind != 8 && !prop->body && !prop->unk1F4)
                continue;
            if (!(box[3] > prop->pos.x + prop->centre.x - prop->unk1C0.x && prop->pos.x + prop->centre.x + prop->unk1C0.x > box[0]
                    && box[4] > prop->pos.y + prop->centre.y - prop->unk1C0.y && prop->pos.y + prop->centre.y + prop->unk1C0.y > box[1]
                    && box[5] > prop->centre.z + prop->pos.z - prop->unk1C0.z && prop->centre.z + prop->unk1C0.z + prop->pos.z > box[2])
                && !(prop->kind == 8 && prop->chr->type48 == 70))
                continue;
            if (prop->kind == 8) {
                found = who != prop;
            } else if (prop->body) {
                found = (bodyGetFlags(prop->body) & 0x200000) && !(prop->kind == 0x400000 && sub_17A120(who->chr));
            } else if (prop->unk1F4) {
                sub_C4C80(m, prop, box, b);
                found = 1;
            } else {
                found = 0;
            }
            if (found && dword_715FA4 < 16)
                dword_72F2A0[dword_715FA4++] = prop;
        }
    }
}


/* how high the floor of a room is below a place, and which wall it is. A guess that this was a function: with the call written out in 0xA8C40 the sums of its
   last test add in another order (8 instructions) */
static __inline float groundAt(int room, Wall **walls, Vec3 *pos, Wall **floor)
{
    return sub_C38F0(sub_87800(room, 1), walls, g_roomObjs[room]->obj->shownParts, pos, 0.0f, floor);
}

/* Settles the props of a level: their rooms, what each stands on, and what is broken with the prop below it (guess) */
void sub_A8C40(void)
{
    int rooms = g_numRooms;
    int i, k;

    for (i = 0; i < dword_7B4FAC; i++)
        sub_9FBE0(&g_props[i]);
    sub_9E4B0();
    for (i = 0; i < dword_7B4FAC; i++) {
        Prop *prop = &g_props[i];

        if (prop && prop->roomNum > 0 && prop->roomNum <= rooms) {
            Wall **walls = (Wall **)sub_87840(prop->roomNum, 1);
            Vec3  pos;
            Wall *floor = 0;

            pos.x = prop->centre.x + prop->unk0A8.x;
            pos.y = prop->centre.y + prop->unk0A8.y;
            pos.z = prop->centre.z + prop->unk0A8.z;
            prop->unk218 = groundAt(prop->roomNum, walls, &pos, &floor);
            prop->unk21C = floor;
            if (prop->flags09C & 1) {
                ModelInfo *def = prop->def;

                if (def->created)
                    def->created(prop, 0);
                if (!sub_A4CA0(prop)) {
                    float least = 3.4028235e38f;
                    Prop *below = 0;

                    int count = dword_7B54E0[prop->roomNum];

                    for (k = 0; k < count; k++) {
                        Prop *other = dword_7B5F00[prop->roomNum][k];

                        if (other != prop && other->pos.x + other->centre.x + other->unk1C0.x > pos.x
                            && pos.x > other->pos.x + other->centre.x - other->unk1C0.x
                            && other->pos.z + other->centre.z + other->unk1C0.z > pos.z
                            && pos.z > other->pos.z + other->centre.z - other->unk1C0.z
                            && prop->pos.y > other->pos.y + other->centre.y) {
                            float x = prop->pos.x - other->pos.x;
                            float z = prop->pos.z - other->pos.y;       /* y, as in the original: docs/QUIRKS.md */
                            double root = sqrt(z * z + x * x);          /* compared as fsqrt leaves it: this compiler drops the cast below. With the 24 bits of the game (0x23944) it is a rounded float already */
                            float dist = (float)root;

                            if (least > (float)root) {
                                least = dist;
                                below = other;
                            }
                        }
                    }
                    if (below && !below->unk20C)
                        below->unk20C = prop;
                }
            }
        }
    }
}
