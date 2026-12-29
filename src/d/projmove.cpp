/* Projectiles (0xDC1D0-0xF7000, a part): the pools they come from, what the smoke and sparks of each type look like, and what the types do
   when they are made, move and end, the functions of dword_4DEB28. One file, because g_projectiles and its ranges are static in all of them.
   The projectiles that go off (0xE0F00, 0xE7A10, 0xEC880, 0xEDBE0 to 0xEFBC0) were compiled together with these: their addresses alternate, and sub_E0F00 takes its
   argument in eax. Where the files of the original began and ended is not known.
   C++: the length in 0xF5920 needs the inline sqrtf of the C++ <math.h> */
#include <string.h>
#include <math.h>
extern "C" {
#include "projectile.h"
#include "actors.h"
#include "effects.h"
#include "system.h"
#include "maths.h"
#include "random.h"
#include "weapons.h"
#include "sound.h"
#include "game.h"
#include "level.h"
#include "rooms.h"
#include "draw.h"
#include "texture.h"
#include "blast.h"
#include "physics.h"
#include "../c/modellight.h"
#include "cpu.h"
#include "net.h"
#include "hits.h"
#include "scenes.h"
#include "curves.h"
#include "drawcalls.h"
#include "chrcalls.h"
#include "spawn.h"
}

extern "C" {

#define RANGE 2     /* the range the functions here go through */
#define FAR_AWAY (sub_1CDAE0() != 1 ? 0x80000 : 0)  /* flag of the effects when there are several views */
struct Fx *sub_104870(struct Fx **handle, int subType, int flags, Vec3 *pos, Vec3 *rot, Vec3 *size, float a, float b, int playerMask);
#define HIT (&FIELD(Vec3, p, 0x16C))
#define STATE S32(p, 0x178)

static Projectile *g_projectiles;                /* 85 */
static int dword_736678[4], dword_737E3C[4];    /* first and last index of each of the four ranges */
static int dword_7388FC[4], dword_7368AC[4];    /* first free and first used one of each pool */
static int dword_4DFB1C = 1;                    /* the list of sub_DCA70 is out of date */
static int dword_73986C, dword_7390E4, dword_7394BC, dword_739A8C;      /* ticks of the last effects of a kind */

void  propFree(Prop *prop);

int sub_DC250(int i) { return ((unsigned int)(*(char *)&dword_4DEB28[i].flags & 2)) >> 1; }

int damageTypeGetFlags(int i)
{
    if (i != -1)
        return dword_4DEB28[i].flags;
    return 0;
}

int sub_DC290(int i)
{
    if (i != -1)
        return dword_4DEB28[i].unk18;
    return 0;
}

void sub_DCA40(int i, int *out)
{
    out[0] = dword_4DEB28[i].unk04[0];
    out[1] = dword_4DEB28[i].unk04[1];
    out[2] = dword_4DEB28[i].unk04[2];
}

void sub_DC2B0(Projectile *p, int i)
{
    if (p->fx[i]) {
        fxSetConeAngle(p->fx[i], 0);
        p->fx[i]->handle = 0;
        p->fx[i] = 0;
    }
}

int sub_DCB60(int a)
{
    if (a != -1) {
        dword_739A90 = a;
        return a;
    }
    return dword_739A90;
}

#define PROJ_POOL(type) (dword_4DEB28[type].pool)       /* which of the pools a type comes from */

static Projectile *dword_738B78[20];            /* the projectiles whose type has flag 8 */
static int dword_736674;                        /* how many */

float statGet(int event, int chr);
void  challengeStatAdd(int event, int chr, float amount);
float sub_B9920(int gun, int a, float b);
void  sub_12A170(PropHits *hits, int kind, float force, Prop *who);

/* the projectile that the character or the unit it comes from steers */
static __forceinline Projectile *projSteered(Projectile *p)
{
    if (p->target)
        return p->target->unkE88;
    if (p->unk108 && p->unk108->kind == 512)
        return ((Unit *)p->unk108->data)->unkD4;
    return 0;
}

/* a projectile leaves its pool: what belongs to it is given back */
void sub_DC2F0(int index, int pool)
{
    Projectile *p = &g_projectiles[index];
    int next = p->next, prev = p->prev;
    int i;
    Projectile *all;
    if (p->holder) {
        *p->holder = 0;
        p->holder = 0;
    }
    if (p->atEnd) {
        p->atEnd(p);
        p->atEnd = 0;
    }
    if (projSteered(p) == p) {
        if (p->target)
            p->target->unkE88 = 0;
        else if (p->unk108 && p->unk108->kind == 512)
            ((Unit *)p->unk108->data)->unkD4 = 0;
    }
    if (p->prop) {
        if (p->prop->kind == 64)
            p->prop->pickup->mine = 0;
        propFree(p->prop);
        p->prop = 0;
    }
    if (p->unk190) {
        propFree(p->unk190);
        p->unk190 = 0;
    }
    if (p->unk18C) {
        propFree(p->unk18C);
        p->unk18C = 0;
    }
    for (i = 0; i < 15; i++) {
        if (p->fx[i]) {
            fxFree(p->fx[i]);
            p->fx[i] = 0;
        }
    }
    for (i = 0; i < 2; i++)
        emitterRelease(p->unk0E8[i]);
    all = g_projectiles;
    if (next >= 0) {
        all[next].prev = prev;
        p->prev = -1;
    } else
        dword_7388FC[pool] = prev;
    if (prev >= 0) {
        all[prev].next = next;
        p->next = -1;
    } else
        dword_7368AC[pool] = next;
}

/* takes a projectile from the pool of its type */
Projectile *sub_DC4A0(int type)
{
    int pool = PROJ_POOL(type);
    int i = dword_7388FC[pool];
    int next, prev;
    Projectile *p;
    sub_DC2F0(i, pool);
    p = &g_projectiles[i];
    g_projectiles[dword_7368AC[pool]].prev = i;
    p->next = dword_7368AC[pool];
    p->prev = -1;
    dword_7368AC[pool] = i;
    prev = p->prev;
    next = p->next;
    memset(p, 0, sizeof(Projectile));
    p->prev = prev;
    p->type = type;
    p->unk100 = -1;
    S32(p, 0x12C) = 0;
    S32(p, 0x130) = -1;
    S32(p, 0x134) = -1;
    S32(p, 0x138) = -1;
    S32(p, 0x13C) = -1;
    p->next = next;
    dword_4DFB1C = 1;
    return p;
}

/* and gives it back */
void sub_DC550(Projectile *p)
{
    int i = p - g_projectiles;
    int pool = PROJ_POOL(p->type);
    if (p->type != -1) {
        p->type = -1;
        sub_DC2F0(i, pool);
        g_projectiles[dword_7388FC[pool]].next = i;
        p->next = -1;
        p->prev = dword_7388FC[pool];
        dword_7388FC[pool] = i;
        dword_4DFB1C = 1;
    }
}

/* counts a hit for the character that fired it; not twice */
void sub_DC5D0(Projectile *p)
{
    if (p->target && p->type != -1 && !(p->flags & 0x80000)) {
        float shots;
        statAddWeapon(2, p->target->index, p->target->unk094, 1.0f);
        shots = statGet(9, p->target->index);
        if (statGet(8, p->target->index) > shots) {
            statAdd(9, p->target->index, 1.0f);
            challengeStatAdd(4, p->target->index, 1.0f);
        }
    }
}

/* the projectile of a character and type that was fired nearest to a time */
Projectile *sub_DC680(Chr *chr, int type, int time)
{
    Projectile *found = 0;
    int best = 0x7FFFFFFF, i;
    for (i = 0; i < 85; i++) {
        Projectile *p = &g_projectiles[i];
        if (p->type == type && p->target == chr) {
            float t = (float)time;
            int away = (int)(t > p->time ? t - p->time : p->time - t);
            if (away < best) {
                best = away;
                found = p;
            }
        }
    }
    return found;
}

/* each tick: the projectiles age and move; meanwhile nothing hits their owner or his guns in the first moment */
void sub_DC7B0(void)
{
    int i;
    for (i = 0; i < 85; i++) {
        Projectile *p = &g_projectiles[i];
        Prop *owner = 0;
        DamageType *type;
        Prop *right, *left;
        int ownerFlags, rightFlags, leftFlags;

        if (p->type == -1)
            continue;
        type = &dword_4DEB28[p->type];
        ownerFlags = 0;
        rightFlags = 0;
        leftFlags = 0;
        right = 0;
        left = 0;
        if (dword_4E7944 > 0 && (p->flags & 0x20)) {
            if (!S32(p, 0x150)) {
                sub_DC550(p);
                continue;
            }
            S32(p, 0x150) = 0;
        }
        if (p->unk108 && p->time < 0.05f && p->type != 23 && !(p->flags & 0x100)) {
            owner = p->unk108;
            ownerFlags = owner->flags & 0x60;
            owner->flags &= ~0x60;
            if (p->unk108->kind == 8) {
                Chr *chr = p->unk108->chr;
                if (chr->gun[0].prop) {
                    right = chr->gun[0].prop;
                    rightFlags = right->flags & 0x60;
                    right->flags &= ~0x60;
                }
                if (chr->gun[1].prop) {
                    left = chr->gun[1].prop;
                    leftFlags = left->flags & 0x60;
                    left->flags &= ~0x60;
                }
            }
        }
        p->time += dword_4E794C / dword_4E8CEC;
        p->drawn = 1;
        if (type->unk34)
            ((void (*)(Projectile *))type->unk34)(p);
        if (owner) {
            owner->flags |= ownerFlags;
            if (owner->kind == 8) {
                Chr *chr = owner->chr;
                if (right && right == chr->gun[0].prop)
                    right->flags |= rightFlags;
                if (left && left == chr->gun[1].prop)
                    left->flags |= leftFlags;
            }
        }
    }
}

/* all projectiles, each tick */
void sub_DC960(void)
{
    int i;
    for (i = 0; i < 85; i++) {
        Projectile *p = &g_projectiles[i];
        if (p->type != -1) {
            DamageType *type = &dword_4DEB28[p->type];
            if (p->owner) {
                p->room = p->owner->roomNum;
                if (p->prop)
                    p->prop->roomNum = p->room;
                if (p->unk18C)
                    p->unk18C->roomNum = p->room;
                if (p->unk190)
                    p->unk190->roomNum = p->room;
            }
            if (type->update)
                type->update(p);
        }
    }
}

/* draws them */
void sub_DC9E0(void)
{
    int i;
    sub_1C6F0((Mtx *)dword_7B0CC0->mtx208);
    for (i = 0; i < 85; i++) {
        Projectile *p = &g_projectiles[i];
        if (p->type != -1 && p->drawn == 1) {
            DamageType *type = &dword_4DEB28[p->type];
            if (type->draw)
                type->draw(p);
        }
    }
}

/* lists the projectiles whose type has flag 8 */
void sub_DCA70(void)
{
    int i;
    dword_736674 = 0;
    for (i = 0; i < 20; i++) {
        Projectile *p = &g_projectiles[i];
        if (p->type != -1 && (dword_4DEB28[p->type].flags & 8))
            dword_738B78[dword_736674++] = p;
    }
    dword_4DFB1C = 0;
}

static NearLight unk_739120, unk_739154, unk_739188, unk_7391BC, unk_7391F0, unk_739224;

/* The light of projectiles that shine on an object: the three nearest, with colour and direction */
void sub_E8ED0(ObjInst *o, int number, Vec3 *pos, int room, NearLight **out)
{
    NearLight *l;
    NearLight *near5[5];
    int i, found = 0;
    near5[0] = &unk_739120;
    near5[1] = &unk_739154;
    near5[2] = &unk_739188;
    near5[3] = &unk_7391BC;
    near5[4] = &unk_7391F0;
    if (dword_4DFB1C)
        sub_DCA70();
    unk_739120.light = -1;
    unk_739154.light = -1;
    unk_739188.light = -1;
    unk_7391BC.light = -1;
    unk_7391F0.light = -1;
    l = &unk_739224;
    for (i = 0; i < dword_736674; i++) {
        Projectile *p = dword_738B78[i];
        l->light = p - g_projectiles;
        l->pos.x = p->unk01C.x;
        l->pos.y = p->unk01C.y;
        l->pos.z = p->unk01C.z;
        l->dir.x = p->unk01C.x - pos->x;
        l->dir.y = p->unk01C.y - pos->y;
        l->dir.z = p->unk01C.z - pos->z;
        l->distance = l->dir.x * l->dir.x + l->dir.y * l->dir.y + l->dir.z * l->dir.z;
        if (l->distance < 25.0f) {
            l->room = p->room;
            sub_8CBC0(near5, &l);
            found = 1;
        }
    }
    if (found)
        sub_8CC20(near5, pos, room, 3, 0);
    for (i = 0; i < 3; i++)
        o->prop->closestLight[i + 3] = near5[i]->light;
    for (i = 0; i < 3; i++) {
        if (near5[i]->light >= 0) {
            Projectile *p = &g_projectiles[near5[i]->light];
            float inv = 0.0f, f;
            if (near5[i]->distance > 1.1920929e-7f) {
                inv = divSqrt(1.0f, near5[i]->distance);
                near5[i]->distance = 1.0f / inv;
            }
            if (near5[i]->distance <= 1.0f)
                f = 1.0f;
            else
                f = (5.0f - near5[i]->distance) * 0.25f;
            f *= 0.75f;
            near5[i]->colour.x = F32(&dword_4DEB28[p->type], 0x04) * f;
            near5[i]->colour.y = F32(&dword_4DEB28[p->type], 0x08) * f;
            near5[i]->colour.z = F32(&dword_4DEB28[p->type], 0x0C) * f;
            near5[i]->dir.x *= inv;
            near5[i]->dir.y *= inv;
            near5[i]->dir.z *= inv;
        }
        out[i] = near5[i];
    }
}

/* a projectile hits */
void sub_DCEF0(Projectile *p, PropHits *hits)
{
    float force = 1.0f;
    if (!(dword_4DEB28[p->type].flags & 4))
        force = sub_B9920(S32(p, 0x08), p->type, p->unk0F4);
    if (hits->stop)
        p->unk0F8 = 0.0f;
    if (p->target && p->unk100 == 1)
        statAdd(33, p->target->index, 1.0f);
    sub_12A170(hits, p->type, force, p->unk108);
}

static int dword_737C5C;

void  particleDefCopy(ParticleDef *def, int id, ParticleDef *src);
void  emitterDefCopy(EmitterDef *def, EmitterDef *src);
void  sub_E03D0(Prop *);
int   sub_160F50(Prop *prop);

void sub_E0080(void)
{
    if (dword_7DE318 >= dword_737C5C) {
        sub_46A00(3323, 0.1f, 0.95f, 1.05f);
        dword_737C5C = dword_7DE318 + 10;
    }
}

int sub_E0220(void)
{
    return 30;
}

/* the thing that projectiles stick to goes away: those on it fall slowly; mines are removed or let go (guess) */
void sub_E0300(Prop *prop)
{
    int i;
    int first = dword_736678[RANGE];
    int last = dword_737E3C[RANGE] + 1;

    for (i = first; i < last; i++) {
        Projectile *p = &g_projectiles[i];

        if (p->type != -1 && p->owner == prop) {
            p->unk0A4 = 0.0f;
            p->way.y = ((1.0f / dword_4E8CEC) * -0.5f) * dword_4E794C;
            p->owner = 0;
            if (p->type == 32 || p->type == 33) {
                if (!sub_64D10() && p->type != 33)
                    sub_DC550(p);
                else
                    S32(p->prop->data, 0xC0) = 0;
            }
        }
    }
    prop->flags &= ~0x10000;
}

/* the thing that projectiles stick to goes away: those with a floor below them fall, state 0xC0 of a mine tells which */
void sub_E03D0(Prop *prop)
{
    int i;
    int first = dword_736678[RANGE];
    int last = dword_737E3C[RANGE] + 1;

    for (i = first; i < last; i++) {
        Projectile *p = &g_projectiles[i];

        if (p->type != -1 && p->owner == prop) {
            Vec3 down;
            Prop *floor;
            int falls;

            down.x = 0.0f;
            down.y = -1.0f;
            down.z = 0.0f;
            p->owner = 0;
            floor = sub_88C60(p->room, &p->unk01C, &down, 1, 0, 0, 0, 0x2000078, 0, 0);
            falls = 0;
            if (prop->kind == 8) {
                if (floor && p->unk01C.y > prop->pos.y)
                    falls = 1;
            } else if (floor) {
                falls = 1;
            }
            if (falls) {
                p->way.y = ((1.0f / dword_4E8CEC) * -0.5f) * dword_4E794C;
                if ((p->type == 32 || p->type == 33) && p->prop)
                    S32(p->prop->pickup, 0xC0) = 0;
            } else if ((p->type == 32 || p->type == 33) && p->prop) {
                S32(p->prop->pickup, 0xC0) = 2;
            }
        }
    }
    prop->flags &= ~0x10000;
}

Projectile *projectileGet(int i)
{
    return &g_projectiles[dword_736678[RANGE] + i];
}

void projectileClearTarget(Chr *target)
{
    int i;
    int last = dword_737E3C[RANGE] + 1;

    for (i = dword_736678[RANGE]; i < last; i++)
        if (g_projectiles[i].type == 16 && g_projectiles[i].target && g_projectiles[i].target == target)
            g_projectiles[i].target = 0;
}

/* the thing that projectiles stick to goes away */
void sub_E0520(Prop *prop)
{
    if (byte_7DE455 == 10)
        sub_E03D0(prop);
    else
        sub_E0300(prop);
}

int projectileCountTargeting(Chr *target)
{
    int i;
    int n = 0;
    for (i = dword_736678[RANGE]; i < dword_737E3C[RANGE] + 1; i++)
        if (g_projectiles[i].type == 16 && g_projectiles[i].target && g_projectiles[i].target == target)
            n++;
    return n;
}

static void projectileCount(ProjectileCounts *counts, int type)
{
    switch (type) {
    case 18: counts->type18++; break;
    case 16: counts->type16++; break;
    case 17: counts->type17++; break;
    case 19: counts->type19++; break;
    case 14: counts->type14++; break;
    case 32: counts->type32++; break;
    case 33: counts->type33++; break;
    }
}

void projectileCountOwned(Prop *owner, ProjectileCounts *counts)
{
    int i;
    int first = dword_736678[RANGE];
    int last = dword_737E3C[RANGE] + 1;

    memset(counts, 0, sizeof(*counts));
    for (i = first; i < last; i++)
        if (g_projectiles[i].type != -1 && g_projectiles[i].owner == owner)
            projectileCount(counts, g_projectiles[i].type);
}

void projectileCountOwnedPart(Prop *owner, int part, ProjectileCounts *counts)
{
    int i;
    int first = dword_736678[RANGE];
    int last = dword_737E3C[RANGE] + 1;

    memset(counts, 0, sizeof(*counts));
    for (i = first; i < last; i++)
        if (g_projectiles[i].type != -1 && g_projectiles[i].owner == owner && g_projectiles[i].part == part)
            projectileCount(counts, g_projectiles[i].type);
}

/* how many of each kind are near a prop */
void sub_E06A0(Prop *prop, float range, ProjectileCounts *counts)
{
    int i;
    int first = dword_736678[RANGE];
    int last = dword_737E3C[RANGE] + 1;

    counts->type18 = 0;
    counts->type16 = 0;
    counts->type17 = 0;
    counts->type19 = 0;
    counts->type32 = 0;
    counts->type14 = 0;
    counts->type33 = 0;
    for (i = first; i < last; i++) {
        if (g_projectiles[i].type != -1) {
            float z = prop->pos.z - g_projectiles[i].unk01C.z;
            float y = prop->pos.y - g_projectiles[i].unk01C.y;
            float x = prop->pos.x - g_projectiles[i].unk01C.x;
            if ((x * x + z * z) + y * y < range * range)
                projectileCount(counts, g_projectiles[i].type);
        }
    }
}

/* smoke and light where the shot of a big gun hits, and shaking for the players of this machine that are near */
void sub_E0750(Projectile *p, Vec3 *pos)
{
    Vec3 away, rot, size, at;
    float m[16];
    int i;

    away.x = p->surface.x * 0.5f;
    away.y = p->surface.y * 0.5f;
    away.z = p->surface.z * 0.5f;
    sub_100260(0, 105, FAR_AWAY, pos, &away, -3.4028235e38f);
    sub_152B50(m, &p->surface);
    sub_1528A0(m, &rot.x, &rot.y, &rot.z);
    rot.x = rot.x * 57.295776f;
    rot.y = rot.y * 57.295776f;
    rot.z = rot.z * 57.295776f;
    size.x = 0.4f;
    size.y = 1.0f;
    size.z = 0.4f;
    at.x = pos->x;
    at.y = pos->y;
    at.z = pos->z;
    at.x += away.x;
    at.y += away.y;
    at.z += away.z;
    sub_104870(0, 106, FAR_AWAY, &at, &rot, &size, 1.5f, 1.0f, 0xFFFF);
    for (i = 0; i < sub_1CDAE0(); i++) {
        Player *player = &g_players[sub_356800(i)];
        if (player) {
            Vec3 to;
            float square;

            to.x = pos->x;
            to.y = pos->y;
            to.z = pos->z;
            to.x -= player->unk0B4.x;
            to.y -= player->unk0B4.y;
            to.z -= player->unk0B4.z;
            square = to.x * to.x + to.y * to.y + to.z * to.z;
            if (square < 225.0f) {
                playerSetShake(player, 0.5f, 0.06f, 0.1f);
                g_players[i].unkFBC = 2.75f;
                square = 1.2f - square * 0.0044444446f;
                if (square > 0.9f)
                    square = 0.9f;
                g_players[i].unkFC0 = square;
            }
        }
    }
}

/* shows the things of the projectiles of one owner, or hides those of all others (bit 30 of Prop.unk2B4: not drawn) */
void sub_E09C0(Prop *owner)
{
    int i;
    int last = dword_737E3C[RANGE] + 1;

    for (i = dword_736678[RANGE]; i < last; i++) {
        Projectile *p = &g_projectiles[i];

        if (p->type != -1) {
            if (owner && p->owner == owner) {
                if (p->prop)
                    p->prop->unk2B4 |= 0x40000000;
                if (p->unk18C)
                    p->unk18C->unk2B4 |= 0x40000000;
                if (p->unk190)
                    p->unk190->unk2B4 |= 0x40000000;
            } else {
                if (p->prop)
                    p->prop->unk2B4 &= ~0x40000000;
                if (p->unk18C)
                    p->unk18C->unk2B4 &= ~0x40000000;
                if (p->unk190)
                    p->unk190->unk2B4 &= ~0x40000000;
            }
        }
    }
}

void sub_E0A80(Projectile *p)
{
    Vec3 rot;
    {
        float z = p->way.z, x = p->way.x, y = p->way.y;

        rot.x = (float)atan2(y, (float)sqrt((x * x) + (z * z))) * 57.295776f;
        rot.y = 180.0f - (float)atan2(p->way.z, p->way.x) * 57.295776f;
        rot.z = 270.0f;
    }
    p->prop = propCreate(1812, &p->pos, &rot, 0, 0);
    p->prop->unk032 = 2;
    p->prop->flags &= ~0x60;
    p->unk08C = 0.0f;
    F32(p, 0x90) = 0.0f;
    F32(p, 0x94) = 0.0f;
    if (p->unk100 == 1 && p->time >= 1.0f) {
        p->way.x = 0.0f;
        p->way.y = 0.0f;
        p->way.z = 0.0f;
    }
}

void sub_E0B50(Projectile *p)
{
    Vec3 rot;
    rot.x = 0.0f;
    rot.y = 0.0f;
    rot.z = 0.0f;
    p->prop = propCreate(1803, &p->pos, &rot, 0, 0);
    p->prop->unk032 = 2;
    p->prop->flags |= 0x40020000;
    p->unk088 *= p->unk1FC * 0.75f + 1.0f;
}

void sub_E0BD0(Projectile *p)
{
    Vec3 rot;
    rot.x = 0.0f;
    rot.y = 0.0f;
    rot.z = 0.0f;
    p->prop = propCreate(1806, &p->pos, &rot, 0, 0);
    p->prop->unk032 = 2;
    p->prop->flags |= 0x40020000;
    p->unk088 *= p->unk1FC * 0.75f + 1.0f;
}

void sub_E0C50(Projectile *p)
{
    Vec3 rot;
    rot.x = 0.0f;
    rot.y = 0.0f;
    rot.z = 0.0f;
    p->prop = propCreate(1809, &p->pos, &rot, 0, 0);
    p->prop->unk032 = 2;
    p->prop->flags |= 0x40020000;
    p->state = 0;
    p->unk088 *= p->unk1FC * 0.75f + 1.0f;
}

void sub_E10E0(Projectile *p, float a)
{
    if (p)
        p->unk09C = a;
}

void sub_E79A0(Projectile *p)
{
    Vec3 v;
    v.x = (sub_153BD0() - 0.5f) * 0.3f;
    v.y = (sub_153BD0() - 0.5f) * 0.3f + 0.78f;
    v.z = (sub_153BD0() - 0.5f) * 0.3f;
    puffAdd(7, 213, &p->unk01C, &v, 2.2f, 0.0f, 1.2f);
}

/* a character is gone: no projectile flies to it any more */
void sub_E7CC0(Chr *target)
{
    int i;

    for (i = 0; i < 85; i++) {
        Projectile *p = &g_projectiles[i];

        if (p->type != -1 && p->target == target)
            p->target = 0;
    }
}

void projectileTrailFreed(Projectile *p)
{
    if (p)
        p->trail = 0;
}

/* allocate the array */
/* extent and first and last index of the four ranges, the latter two as set up at the start */
extern int dword_4DFB0C[4];

/* what the smoke, sparks and fire of projectiles and explosions look like */
extern EmitterDef unk_735858, unk_7359B0, unk_735D18, unk_735E70, unk_7360D8, unk_736230, unk_736300, unk_7363D0;
extern EmitterDef unk_7364A0, unk_7365A8, unk_736688, unk_736758, unk_7368C0, unk_73698C, unk_736A58, unk_736B24;
extern EmitterDef unk_736BF0, unk_736CC0, unk_737568, unk_737638, unk_737740, unk_737810, unk_737968, unk_737A38;
extern EmitterDef unk_737B08, unk_737CE8, unk_737E50, unk_737F20, unk_737FF0, unk_738180, unk_738250, unk_7383E0;
extern EmitterDef unk_738538, unk_738608, unk_7386D8, unk_7387A8, unk_738998, unk_738C50, unk_738D20, unk_738DF0;
extern EmitterDef unk_738F48, unk_739018, unk_739258, unk_739718;
extern ParticleDef unk_7357D0, unk_735928, unk_735A80, unk_735B08[4], unk_735DE8;
extern ParticleDef unk_735F40, unk_735FC8, unk_736050, unk_7361A8, unk_736828, unk_736D90, unk_736E18, unk_7374E0;
extern ParticleDef unk_7378E0, unk_737BD8, unk_737C60, unk_737DB8, unk_7380F8, unk_738320, unk_7384B0, unk_738878;
extern ParticleDef unk_738910, unk_738A68, unk_738AF0, unk_738BC8, unk_738EC0, unk_739328, unk_7393B0, unk_739438;
extern ParticleDef unk_7394C0, unk_739548, unk_7395D0, unk_739690, unk_7397E8, unk_739870, unk_7398F8, unk_739980;
extern ParticleDef unk_739A08, unk_7AFD60, unk_7AFE00, unk_7AFEA0, unk_7AFF40, unk_7AFFE0, unk_7B0080, unk_7B0120;
extern ParticleDef unk_7B01C0, unk_7B0260, unk_7B0300, unk_7B03A0, unk_7B0440, unk_7B04E0, unk_7B0580, unk_7B0620;
extern ParticleDef unk_7B06C0, unk_7B0760, unk_7B0800, unk_7B08A0, unk_7B0940, unk_7B09E0, unk_7B0A80, unk_7B0B20;
extern ParticleDef unk_7B0BC0;
extern FieldDef unk_73656C, unk_737704, unk_7380BC, unk_7383A4, unk_7390E8, unk_739654;

void sub_DD1B0(void)
{
    Vec3 up = { 0.0f, 0.2f, 0.0f };
    float times0[5] = { 0.0f, 0.135714f, 0.307143f, 1.0f, 0.0f };
    float values0[5] = { 1.0f, 0.84f, 0.0f, 0.0f, 0.0f };
    float times1[5] = { 0.0f, 0.157143f, 0.221429f, 0.671429f, 1.0f };
    float values1[5] = { 0.0f, 0.08f, 0.6f, 0.08f, 0.0f };
    float times2[4] = { 0.0f, 0.3f, 0.7f, 1.0f };
    float values2[4] = { 0.0f, 2.0f, 2.0f, 0.0f };
    float times3[4] = { 0.0f, 0.116314285f, 0.26314285f, 1.0f };
    float values3[4] = { 0.0f, 0.16f, 0.5f, 0.0f };
    float times4[2] = { 0.7f, 1.0f };
    float values4[2] = { 2.0f, 0.0f };
    Vec3 scale0 = { 1.25f, 0.75f, 1.25f };
    Vec3 one = { 1.0f, 1.0f, 1.0f };
    Vec3 ten = { 10.0f, 10.0f, 10.0f };
    Vec3 zero = { 0.0f, 0.0f, 0.0f };
    Vec3 scale1 = { 1.5f, 0.0f, 1.5f };
    emitterDefInit(&unk_737638, 0, 0, 1, 2.4f, 850, 0, 1.0f);
    sub_111680(0, 0, 0x231F1900, 1.0f, 0.0f, 0.1f, 0.5f);
    sub_1117F0(2.0f, 0.0f, 4.0f, 0.0f, 1.0f, 0.5f);
    sub_111860(0.0f, 0.0f, 0.0f, 1.0f);
    sub_111920(0.0f, 0.0f, 5.8f, 0.0f);
    particleDefInit(&unk_7378E0, (int)&unk_737638, 0, 1, 10.0f, 10.0f, 0.065f);
    sub_1114D0(1.0f, 0.0f);
    sub_111510(0.2f, 0.0f, 150.0f, 0.0f);

    emitterDefInit(&unk_738608, 0, 0, 1, 1.7f, 806, 0, 1.0f);
    sub_111680(0, 0, 0x14141400, 1.0f, 0.0f, 0.1f, 0.5f);
    sub_1117F0(2.0f, 0.0f, 3.0f, 0.0f, 1.0f, 0.5f);
    sub_111860(0.0f, 0.0f, 0.0f, 1.0f);
    sub_111920(0.1f, 0.0f, 3.8f, 0.0f);
    particleDefInit(&unk_735A80, (int)&unk_738608, 0, 1, 3.0f, 3.0f, 0.25f);
    sub_111510(0.2f, 0.0f, 100.0f, 0.0f);

    emitterDefInit(&unk_735858, 0, 1, 1, 0.5f, 820, 0, 1.0f);
    sub_111680(0x7F7F7F00, 0, 0, 1.0f, 0.0f, 0.0f, 0.3f);
    sub_1117F0(3.0f, 0.0f, 3.0f, 0.0f, 1.0f, 0.5f);
    sub_111860(0.0f, 0.0f, 0.0f, 2.0f);
    sub_111920(0.4f, 0.0f, 3.8f, 0.0f);
    fieldDefInit(&unk_737704, &up, 0.2f, 656, 0xFFDC8C40, 0xFFA03C00, 300.0f, 600.0f, 0.3f, 0.3f);
    sub_111A10(0.6f, 0, 0x7F7F7F1E);
    particleDefInit(&unk_7384B0, (int)&unk_735858, 0, 1, 10.0f, 15.0f, 0.06f);
    sub_111550((int)&unk_737704);
    sub_111510(0.1f, 0.0f, 120.0f, 0.0f);
    fieldDefInit(&unk_7390E8, &up, 0.3f, 656, 0xFFDC8CFF, 0xFFA03C00, 200.0f, 400.0f, 0.3f, 0.3f);
    sub_111A10(0.6f, 0, 0x7F7F7F1E);
    particleDefCopy(&unk_739690, (int)&unk_735858, &unk_7384B0);
    sub_111550((int)&unk_7390E8);

    emitterDefInit(&unk_738D20, 0, 1, 1, 0.5f, 820, 0, 1.0f);
    sub_111680(0x28287F00, 0, 0, 1.0f, 0.0f, 0.0f, 0.3f);
    sub_1117F0(3.0f, 0.0f, 9.0f, 0.0f, 1.0f, 0.5f);
    sub_111860(0.0f, 0.0f, 0.0f, 2.0f);
    sub_111920(0.4f, 0.0f, 3.8f, 0.0f);
    fieldDefInit(&unk_73656C, &up, 0.3f, 656, 0x3C50FFFF, 0xFF28A000, 300.0f, 600.0f, 0.3f, 0.3f);
    sub_111A10(0.6f, 0, 0x7F7F7F1E);
    particleDefInit(&unk_7380F8, (int)&unk_738D20, 0, 1, 10.0f, 15.0f, 0.06f);
    sub_111510(0.1f, 0.0f, 140.0f, 0.0f);
    sub_111550((int)&unk_73656C);

    emitterDefCopy(&unk_738C50, &unk_737638);
    sub_111680(0, 0, 0x23140F00, 1.0f, 0.0f, 0.1f, 0.5f);
    particleDefInit(&unk_738910, (int)&unk_738C50, 0, 1, 12.0f, 12.0f, 0.065f);
    sub_1114D0(1.0f, 0.0f);
    sub_111510(0.2f, 0.0f, 200.0f, 0.0f);

    emitterDefCopy(&unk_737A38, &unk_738C50);
    sub_111980(806);
    sub_111680(0x160C0600, 0x160C0600, 0x231C1900, 0.6f, 0.0f, 0.1f, 0.5f);
    particleDefCopy(&unk_738EC0, (int)&unk_737A38, &unk_738910);
    sub_1117F0(2.0f, 0.0f, 4.0f, 0.0f, 1.0f, 0.25f);
    sub_111480(6.5f, 6.5f, 0.065f);
    sub_111510(0.2f, 0.0f, 60.0f, 0.0f);

    emitterDefInit(&unk_736CC0, 0, 0, 1, 2.4f, 850, 0, 1.0f);
    sub_111680(0x41505000, 0x3C463C00, 0x3C2F2F00, 1.0f, 0.0f, 0.1f, 0.5f);
    sub_1117F0(2.0f, 0.0f, 3.0f, 0.0f, 1.0f, 0.5f);
    sub_111860(0.0f, 0.0f, 0.0f, 1.0f);
    sub_111920(0.0f, 0.0f, 5.8f, 0.0f);
    particleDefInit(&unk_7393B0, (int)&unk_736CC0, 0, 1, 8.0f, 7.0f, 0.065f);
    sub_1114D0(1.0f, 0.0f);
    sub_111510(0.2f, 0.0f, 100.0f, 0.0f);

    emitterDefInit(&unk_737E50, 0, 0, 1, 1.7f, 806, 0, 1.0f);
    sub_111680(0x46504600, 0x46504600, 0x3C3C3C00, 1.0f, 0.0f, 0.1f, 0.1f);
    sub_1117F0(3.0f, 0.0f, 3.0f, 0.0f, 1.0f, 0.5f);
    sub_111860(0.0f, 0.0f, 0.0f, 1.0f);
    sub_111920(0.5f, 0.0f, 3.0f, 0.0f);
    particleDefInit(&unk_739328, (int)&unk_737E50, 0, 1, 4.0f, 4.0f, 0.25f);
    sub_111510(0.9f, 0.0f, 10.0f, 0.0f);

    emitterDefInit(&unk_7363D0, 3, 0, 1, 1.0f, 870, 0, 1.0f);
    sub_111680(0x46504600, 0x46504600, 0, 1.0f, 0.0f, 0.1f, 0.2f);
    sub_1117F0(0.0f, 0.0f, 6.0f, 0.0f, 1.0f, 0.5f);
    particleDefInit(&unk_736E18, (int)&unk_7363D0, 0, 1, 0.0f, 0.0f, 0.0f);
    sub_111510(1.0f, 0.0f, 4.0f, 0.0f);
    particleDefInit(&unk_7357D0, (int)&unk_736CC0, 0, 1, 4.0f, 3.5f, 0.065f);
    sub_1114D0(1.0f, 0.0f);
    sub_111510(0.2f, 0.0f, 50.0f, 0.0f);
    particleDefInit(&unk_7361A8, (int)&unk_737E50, 0, 1, 2.0f, 2.0f, 0.25f);
    sub_111510(0.9f, 0.0f, 25.0f, 0.0f);
    particleDefInit(&unk_737C60, (int)&unk_7363D0, 0, 1, 0.0f, 0.0f, 0.0f);
    sub_111510(1.0f, 0.0f, 4.0f, 0.0f);
    particleDefInit(&unk_7B0760, (int)&unk_736CC0, 0, 1, 4.0f, 3.5f, 0.065f);
    sub_1114D0(1.0f, 0.0f);
    sub_111510(0.2f, 0.0f, 10.0f, 0.0f);

    emitterDefInit(&unk_7364A0, 0, 0, 1, 0.6f, 850, 0, 1.0f);
    sub_111680(0x231F1900, 0x231F1900, 0x231E1E00, 0.3f, 0.0f, 0.1f, 0.5f);
    sub_1117F0(0.4f, 0.4f, 0.5f, 0.5f, 4.0f, 0.5f);
    sub_111860(0.0f, 0.0f, 0.0f, 1.0f);
    sub_111920(0.0f, 0.0f, 7.8f, 0.0f);
    particleDefInit(&unk_7397E8, (int)&unk_7364A0, 0, 1, 2.0f, 2.0f, 0.1f);
    sub_1114D0(1.0f, 0.0f);
    sub_111510(0.0f, 0.0f, 10.0f, 0.0f);

    emitterDefInit(&unk_739718, 0, 0, 9, 2.5f, 850, 0, 1.0f);
    sub_111680(0x30303000, 0x2C2C2C00, 0x0F0F0F00, 0.8f, 0.0f, 0.1f, 2.0f);
    sub_1117F0(0.08f, 0.08f, 0.08f, 0.02f, 1.0f, 0.5f);
    sub_111860(0.0f, 1.0f, 0.0f, 1.0f);
    sub_111920(4.5f, 0.0f, 2.7f, 2.0f);
    particleDefInit(&unk_736D90, (int)&unk_739718, 0, 1, 4.0f, 2.0f, 0.2f);
    sub_1114D0(1.0f, 0.0f);
    sub_111510(0.0f, 0.0f, 16.0f, 0.0f);

    emitterDefInit(&unk_736300, 0, 0, 1, 2.2f, 806, 0, 1.0f);
    sub_111680(0, 0, 0x14141400, 1.0f, 0.0f, 0.1f, 0.5f);
    sub_1117F0(5.0f, 0.0f, 9.0f, 0.0f, 1.0f, 0.5f);
    sub_111860(0.0f, 0.0f, 0.3f, 0.1f);
    sub_111920(0.1f, 0.0f, -0.1f, 0.0f);
    particleDefInit(&unk_735FC8, (int)&unk_736300, 0, 1, 0.5f, 1.0f, 0.25f);
    sub_111510(0.0f, 0.0f, 1.0f, 0.0f);

    emitterDefInit(&unk_738DF0, 0, 1, 1, 0.2f, 821, 0, 1.0f);
    sub_111680(0xFFBEAA64, 0xFF8C4600, 0, 1.0f, 0.0f, 0.1f, 0.5f);
    sub_1117F0(5.0f, 0.0f, 7.0f, 0.0f, 1.0f, 0.5f);
    sub_111860(0.0f, 0.0f, 0.3f, 0.1f);
    sub_111920(0.1f, 0.0f, -0.1f, 0.0f);
    particleDefInit(&unk_735DE8, (int)&unk_738DF0, 0, 1, 0.5f, 1.0f, 0.25f);
    sub_111510(0.0f, 0.0f, 1.0f, 0.0f);

    emitterDefInit(&unk_7368C0, 0, 1, 1, 0.15f, 663, 0, 1.0f);
    sub_111680(0x9B9B9B00, 0x9B500000, 0x64503200, 1.0f, 0.0f, 0.0f, 0.0f);
    sub_1117F0(0.1f, 0.0f, 0.7f, 0.5f, 1.0f, 2.0f);
    sub_111860(0.0f, 6.0f, 0.0f, 7.0f);
    sub_111920(1.0f, 0.0f, 0.0f, 0.0f);
    particleDefInit(&unk_735B08[0], (int)&unk_7368C0, 0, 1, 3.0f, 6.0f, 0.045f);
    sub_1114D0(1.0f, 1.0f);
    sub_111510(0.1f, 0.0f, 110.0f, 0.95f);

    emitterDefCopy(&unk_736A58, &unk_7368C0);
    sub_111980(664);
    sub_111680(0x3232FF00, 0x32329B00, 0x0A0A0A00, 1.0f, 0.0f, 0.0f, 0.0f);
    particleDefCopy(&unk_735B08[2], (int)&unk_736A58, &unk_735B08[0]);

    emitterDefCopy(&unk_736B24, &unk_7368C0);
    sub_111980(664);
    sub_111680(0x5A7F4600, 0x55783C00, 0x0A0A0A00, 1.0f, 0.0f, 0.0f, 0.0f);
    particleDefCopy(&unk_735B08[3], (int)&unk_736B24, &unk_735B08[0]);

    emitterDefInit(&unk_73698C, 0, 1, 1, 1.0f, 806, 0, 1.0f);
    sub_111680(0x9B9B9B00, 0x46464600, 0x14141400, 0.2f, 0.0f, 0.0f, 0.0f);
    sub_1117F0(0.1f, 0.0f, 0.3f, 0.0f, 1.0f, 0.3f);
    sub_111860(0.0f, 6.0f, 0.0f, 7.0f);
    sub_111920(1.0f, 0.0f, -0.4f, 0.05f);
    particleDefInit(&unk_735B08[1], (int)&unk_73698C, 0, 1, 0.5f, 0.2f, 0.025f);
    sub_1114D0(1.0f, 1.0f);
    sub_111510(0.1f, 0.0f, 110.0f, 0.95f);

    emitterDefInit(&unk_738F48, 0, 1, 1, 1.7f, 811, 0, 1.0f);
    sub_111680(0x7F7F7F00, 0x7F7F7F00, 0, 1.0f, 0.0f, 0.0f, 0.3f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(1.4f, 2.273f, -3.6f, 0.0f);
    sub_1117F0(4.0f, 0.19832f, 40.0f, 0.4f, 1.0f, 40.0f);
    sub_111710(times0, values0, 4);
    particleDefInit(&unk_737BD8, (int)&unk_738F48, 0, 1, 13.22f, 2.644f, 1.0f);
    sub_111510(0.0f, 0.0f, 4.0f, 0.0f);

    emitterDefInit(&unk_7387A8, 0, 1, 1, 1.7f, 812, 0, 1.0f);
    sub_111680(0x7F7F7F00, 0x7F7F7F00, 0, 1.0f, 0.0f, 0.0f, 0.3f);
    sub_111860(180.0f, 360.0f, 0.4f, 0.1f);
    sub_111920(1.4f, 2.273f, 0.2f, 0.0f);
    sub_1117F0(4.0f, 0.19832f, 12.0f, 3.2f, 1.0f, 16.0f);
    sub_111710(times1, values1, 5);
    particleDefInit(&unk_739548, (int)&unk_7387A8, 0, 1, 17.1904f, 2.644f, 1.0f);
    sub_111510(0.0f, 0.0f, 15.0f, 0.0f);

    emitterDefInit(&unk_737FF0, 0, 0, 1, 1.5f, 809, 0, 1.0f);
    sub_111680(0xF2E6B400, 0x000000FF, 0, 0.9f, 0.0f, 0.0f, 0.1f);
    sub_1117D0(1347440640, 0.2f);
    sub_1117F0(0.4f, 0.0f, 6.0f, 0.0f, 1.0f, 0.5f);
    sub_111860(180.0f, 360.0f, 0.0f, 2.0f);
    sub_111920(0.4f, 0.0f, 4.0f, 0.0f);
    sub_111960(80.0f);
    particleDefInit(&unk_739438, (int)&unk_737FF0, 0, 33, 0.0f, 0.0f, 0.06f);
    sub_111510(0.7f, 0.5f, 50.0f, 0.1f);
    sub_111560(0.4f);
    sub_111580(32.0f, 12.0f);
    sub_1115A0(24.0f, 24.0f);

    emitterDefInit(&unk_7383E0, 0, 0, 1, 1.5f, 809, 0, 1.0f);
    sub_111680(0x3F3F3B00, 0x000000FF, 0, 0.9f, 0.0f, 0.0f, 0.1f);
    sub_1117D0(926165760, 0.3f);
    sub_1117F0(0.4f, 0.0f, 6.0f, 0.0f, 1.0f, 0.5f);
    sub_111860(180.0f, 360.0f, 0.0f, 2.0f);
    sub_111920(0.4f, 0.0f, 4.0f, 0.0f);
    sub_111960(80.0f);
    particleDefInit(&unk_7398F8, (int)&unk_7383E0, 0, 33, 0.0f, 0.0f, 0.06f);
    sub_111510(0.7f, 0.5f, 50.0f, 0.1f);
    sub_111560(0.4f);
    sub_111580(32.0f, 12.0f);
    sub_1115A0(24.0f, 24.0f);

    emitterDefInit(&unk_737CE8, 0, 1, 1, 0.3f, 653, 0, 1.0f);
    sub_111680(0xE1BEA000, 0xE1BEA000, 0x1E0F0A00, 0.9f, 0.0f, 0.1f, 0.1f);
    sub_1117F0(0.2f, 0.0f, 0.0f, 0.0f, 1.0f, 0.5f);
    sub_111860(180.0f, 360.0f, 0.0f, 2.0f);
    sub_111920(0.4f, 0.0f, 1.0f, 0.0f);
    particleDefInit(&unk_7394C0, (int)&unk_737CE8, 0, 33, 1.0f, 0.3f, 0.06f);
    sub_111510(1.0f, 0.2f, 200.0f, 1.0f);
    sub_111560(0.1f);
    sub_111580(10.0f, 3.0f);
    sub_1115A0(6.0f, 6.0f);
    particleDefInit(&unk_7395D0, (int)&unk_737CE8, 0, 33, 1.0f, 0.3f, 0.06f);
    sub_111510(1.0f, 0.2f, 200.0f, 1.0f);
    sub_111560(0.1f);
    sub_111580(5.0f, 1.5f);
    sub_1115A0(3.0f, 3.0f);

    emitterDefInit(&unk_7360D8, 0, 1, 1, 0.6f, 657, 0, 1.0f);
    sub_111680(0x6B3C2800, 0x6B3C2800, 0x1E0F0A00, 0.9f, 0.0f, 0.1f, 0.1f);
    sub_1117F0(0.6f, 0.0f, 0.3f, 0.0f, 1.0f, 0.1f);
    sub_111860(180.0f, 360.0f, 0.0f, 2.0f);
    sub_111920(0.4f, 0.0f, 1.0f, 0.0f);
    particleDefInit(&unk_739870, (int)&unk_7360D8, 0, 1, 5.0f, 5.0f, 1.0f);
    sub_111510(0.0f, 0.0f, 150.0f, 0.0f);

    emitterDefInit(&unk_738250, 0, 1, 1, 0.6f, 657, 0, 1.0f);
    sub_111680(0x3C6B2800, 0x3C6B2800, 0x1E0F0A00, 0.9f, 0.0f, 0.1f, 0.1f);
    sub_1117F0(0.6f, 0.0f, 0.3f, 0.0f, 1.0f, 0.1f);
    sub_111860(180.0f, 360.0f, 0.0f, 2.0f);
    sub_111920(0.4f, 0.0f, 1.0f, 0.0f);
    particleDefInit(&unk_738878, (int)&unk_738250, 0, 1, 5.0f, 5.0f, 1.0f);
    sub_111510(0.0f, 0.0f, 150.0f, 0.0f);

    emitterDefInit(&unk_737810, 0, 1, 1, 0.6f, 657, 0, 1.0f);
    sub_111680(0x3C286B00, 0x3C286B00, 0x1E0F0A00, 0.9f, 0.0f, 0.1f, 0.1f);
    sub_1117F0(0.6f, 0.0f, 0.3f, 0.0f, 1.0f, 0.1f);
    sub_111860(180.0f, 360.0f, 0.0f, 2.0f);
    sub_111920(0.4f, 0.0f, 1.0f, 0.0f);
    particleDefInit(&unk_737DB8, (int)&unk_737810, 0, 1, 5.0f, 5.0f, 1.0f);
    sub_111510(0.0f, 0.0f, 150.0f, 0.0f);

    emitterDefInit(&unk_738538, 0, 0, 1, 1.0f, 809, 0, 1.0f);
    sub_111680(0x20202000, 0x40404000, 0, 1.0f, 0.0f, 0.0f, 0.2f);
    sub_1117F0(0.6f, 0.0f, 2.0f, 0.0f, 1.0f, 0.1f);
    sub_111860(180.0f, 360.0f, 0.0f, 2.0f);
    sub_111920(0.001f, 0.0f, 2.0f, 0.6f);
    particleDefInit(&unk_735928, (int)&unk_738538, 0, 1, 1.0f, 0.0f, 0.01f);
    sub_111510(4.0f, 0.0f, 20.0f, 0.0f);
    sub_111550((int)&unk_7380BC);

    emitterDefInit(&unk_738180, 0, 1, 1, 1.3f, 810, 0, 1.0f);
    sub_111680(0x30303000, 0x30303000, 0, 1.0f, 0.0f, 0.0f, 0.3f);
    sub_111860(180.0f, 360.0f, 0.0f, 2.0f);
    sub_111960(50.0f);
    sub_111920(1.4f, 2.273f, -2.0f, 0.0f);
    sub_1117F0(1.5f, 0.04958f, 3.0f, 0.6f, 1.0f, 4.0f);
    sub_111710(times1, values1, 5);
    particleDefInit(&unk_7B0260, (int)&unk_738180, 0, 1, 6.0f, 3.0f, 0.2f);
    sub_111510(0.0f, 0.0f, 30.0f, 0.0f);
    sub_1114D0(4.0f, 0.0f);

    emitterDefInit(&unk_739018, 0, 1, 5, 1.3f, 815, 0, 1.0f);
    sub_111680(0x7F7F7F00, 0x7F7F7F00, 0, 1.0f, 0.0f, 0.0f, 0.3f);
    sub_111860(-0.7853982f, 0.0f, 0.0f, 0.0f);
    sub_111920(1.4f, 2.273f, -2.0f, 0.0f);
    sub_1117F0(1.3f, 0.04958f, 4.0f, 0.1f, 1.0f, 4.0f);
    sub_111710(times1, values1, 5);
    sub_111960(50.0f);
    particleDefInit(&unk_7B0440, (int)&unk_739018, 0, 1, 6.0f, 3.0f, 0.2f);
    sub_111510(0.0f, 0.0f, 10.0f, 0.0f);
    sub_1114D0(4.0f, 0.0f);

    emitterDefInit(&unk_737568, 0, 0, 1, 2.6f, 809, 0, 1.0f);
    sub_111680(0x404040FF, 0x101010FF, 0, 1.0f, 0.0f, 0.0f, 0.3f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(1.4f, 2.273f, 0.0f, 0.0f);
    sub_1117F0(0.5f, 0.04958f, 3.0f, 0.01f, 1.0f, 3.0f);
    sub_111960(50.0f);
    sub_111710(times2, values2, 4);
    particleDefInit(&unk_7AFE00, (int)&unk_737568, 0, 1, 4.0f, 2.0f, 0.5f);
    sub_111510(0.0f, 0.0f, 40.0f, 0.0f);
    particleDefInit(&unk_7B06C0, (int)&unk_738180, 0, 1, 6.0f, 3.0f, 0.2f);
    sub_111510(0.0f, 0.0f, 30.0f, 0.0f);
    sub_1114D0(4.0f, 0.0f);
    particleDefInit(&unk_7B0A80, (int)&unk_739018, 0, 1, 6.0f, 3.0f, 0.2f);
    sub_111510(0.0f, 0.0f, 10.0f, 0.0f);
    sub_1114D0(4.0f, 0.0f);

    emitterDefInit(&unk_737968, 0, 1, 5, 2.6f, 815, 0, 1.0f);
    sub_111680(0x1F1F7F00, 0x0F0F7F00, 0, 1.0f, 0.0f, 0.0f, 0.3f);
    sub_111860(-0.7853982f, 0.0f, 0.0f, 0.0f);
    sub_111920(1.4f, 2.273f, -2.0f, 0.0f);
    sub_1117F0(1.3f, 0.04958f, 4.0f, 0.1f, 1.0f, 4.0f);
    sub_111710(times1, values1, 5);
    sub_111960(10.0f);
    particleDefInit(&unk_7B0120, (int)&unk_737968, 0, 1, 6.0f, 3.0f, 0.2f);
    sub_111510(0.0f, 0.0f, 10.0f, 0.0f);
    sub_1114D0(4.0f, 0.0f);
    fieldDefInit(&unk_7383A4, &up, 1.2f, 656, 0x3C50FFFF, 0xFF28A000, 600.0f, 1200.0f, 0.3f, 0.3f);
    sub_111A10(1.2f, 0, 0x7F7F7F1E);
    sub_111550((int)&unk_7383A4);

    emitterDefInit(&unk_7359B0, 0, 0, 1, 2.0f, 809, 0, 1.0f);
    sub_111680(0x404040FF, 0x101010FF, 0, 1.0f, 0.0f, 0.0f, 0.3f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(1.4f, 2.273f, 0.0f, 0.0f);
    sub_1117F0(0.5f, 0.04958f, 3.0f, 0.1f, 1.0f, 3.0f);
    sub_111960(50.0f);
    sub_111710(times2, values2, 4);
    particleDefInit(&unk_7B0580, (int)&unk_7359B0, 0, 1, 4.0f, 2.0f, 0.5f);
    sub_111510(0.0f, 0.0f, 30.0f, 0.0f);

    emitterDefInit(&unk_735E70, 0, 0, 1, 7.0f, 809, 0, 1.0f);
    sub_111680(0x0000007F, 0x2020207F, 0, 1.0f, 0.0f, 0.0f, 0.3f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(0.001f, 2.273f, 1.0f, 0.0f);
    sub_1117F0(3.0f, 0.04958f, 6.0f, 0.1f, 1.0f, 3.0f);
    sub_111960(50.0f);
    sub_111710(times3, values3, 4);
    particleDefInit(&unk_7AFFE0, (int)&unk_735E70, 0, 1, 4.0f, 2.0f, 0.5f);
    sub_111510(0.0f, 0.0f, 50.0f, 0.0f);

    emitterDefInit(&unk_7365A8, 0, 1, 1, 2.0f, 652, 0, 1.0f);
    sub_111680(0x3F3F007F, 0x0000007F, 0, 1.0f, 0.0f, 0.0f, 0.3f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(0.0f, 2.273f, 1.0f, 0.0f);
    sub_1117F0(0.05f, 0.01f, 0.01f, 0.01f, 1.0f, 3.0f);
    sub_111960(60.0f);
    particleDefInit(&unk_7B0620, (int)&unk_7365A8, 0, 1, 3.0f, 2.0f, 0.5f);
    sub_111510(0.0f, 0.0f, 100.0f, 0.0f);
    sub_111550((int)&unk_7390E8);
    particleDefInit(&unk_738AF0, (int)&unk_7365A8, 0, 1, 3.0f, 2.0f, 0.5f);
    sub_111510(0.0f, 0.0f, 100.0f, 0.0f);
    sub_111550((int)&unk_73656C);
    particleDefInit(&unk_7AFD60, (int)&unk_735E70, 0, 1, 4.0f, 2.0f, 1.0f);
    sub_111510(0.0f, 0.0f, 50.0f, 0.0f);
    particleDefInit(&unk_7B09E0, (int)&unk_7365A8, 0, 1, 3.0f, 2.0f, 1.0f);
    sub_111510(0.0f, 0.0f, 100.0f, 0.0f);
    fieldDefInit(&unk_739654, &up, 0.05f, 656, 0xFFDC8CFF, 0xFFA03C00, 300.0f, 600.0f, 0.3f, 0.3f);
    sub_111A10(0.6f, 0, 0x7F7F7F1E);
    particleDefInit(&unk_7B0080, (int)&unk_7365A8, 0, 1, 3.0f, 2.0f, 1.0f);
    sub_111510(0.0f, 0.0f, 100.0f, 0.0f);
    sub_111550((int)&unk_739654);
    particleDefInit(&unk_7B01C0, (int)&unk_738180, 0, 1, 6.0f, 3.0f, 1.0f);
    sub_111510(0.0f, 0.0f, 30.0f, 0.0f);
    sub_1114D0(4.0f, 0.0f);
    particleDefInit(&unk_7B0BC0, (int)&unk_739018, 0, 1, 6.0f, 3.0f, 1.0f);
    sub_111510(0.0f, 0.0f, 10.0f, 0.0f);
    sub_1114D0(4.0f, 0.0f);

    emitterDefInit(&unk_736688, 3, 0, 1, 0.5f, 870, 0, 1.0f);
    sub_111680(0x7F705000, 0x7F603000, 0, 0.7f, 0.0f, 0.1f, 0.2f);
    sub_1117F0(0.0f, 0.0f, 40.0f, 0.0f, 1.0f, 0.5f);
    particleDefInit(&unk_7B0940, (int)&unk_736688, 0, 1, 0.0f, 0.0f, 0.0f);
    sub_111510(0.0f, 0.0f, 1.0f, 0.0f);

    emitterDefInit(&unk_737F20, 3, 1, 1, 0.5f, 870, 0, 1.0f);
    sub_111680(0x0F3FFF00, 0x0F3FFF00, 0, 0.4f, 0.0f, 0.0f, 0.2f);
    sub_1117F0(0.0f, 0.0f, 80.0f, 0.0f, 1.0f, 0.5f);
    particleDefInit(&unk_736828, (int)&unk_737F20, 0, 1, 0.0f, 0.0f, 0.0f);
    sub_111510(0.0f, 0.0f, 1.0f, 0.0f);
    particleDefInit(&unk_738A68, (int)&unk_7359B0, 0, 1, 6.0f, 5.0f, 0.005f);
    sub_111510(0.0f, 0.0f, 40.0f, 0.0f);
    particleDefInit(&unk_739A08, (int)&unk_738180, 0, 1, 12.0f, 9.0f, 0.005f);
    sub_111510(0.0f, 0.0f, 50.0f, 0.0f);
    sub_1114D0(4.0f, 0.0f);
    particleDefInit(&unk_738BC8, (int)&unk_739018, 0, 1, 12.0f, 9.0f, 0.005f);
    sub_111510(0.0f, 0.0f, 15.0f, 0.0f);
    sub_1114D0(4.0f, 0.0f);

    emitterDefInit(&unk_737740, 0, 0, 1, 3.0f, 809, 0, 1.0f);
    sub_111680(0x404040FF, 0x101010FF, 0, 1.0f, 0.0f, 0.0f, 0.3f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(1.4f, 2.273f, 3.0f, 0.0f);
    sub_1117F0(0.5f, 0.04958f, 3.0f, 0.1f, 1.0f, 3.0f);
    sub_111960(50.0f);
    sub_111710(times2, values2, 4);
    particleDefInit(&unk_7AFF40, (int)&unk_737740, 0, 513, 6.0f, 3.0f, 0.5f);
    sub_111510(0.0f, 0.0f, 80.0f, 0.0f);

    emitterDefInit(&unk_737B08, 0, 0, 1, 2.0f, 809, 0, 1.0f);
    sub_111680(0x40405FFF, 0x3B2B0DFF, 0, 0.5f, 0.0f, 0.0f, 0.25f);
    sub_1117D0(992677375, 0.5f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(2.4f, 2.273f, -1.0f, 2.0f);
    sub_1117F0(1.0f, 0.04958f, 4.0f, 0.1f, 1.0f, 4.0f);
    sub_111960(50.0f);
    particleDefInit(&unk_7B0B20, (int)&unk_737B08, 1, 1, 7.5f, 4.0f, 0.5f);
    sub_111510(0.0f, 0.0f, 60.0f, 0.0f);
    particleDefSetScale(&scale1);
    particleDefInit(&unk_736050, (int)&unk_7359B0, 0, 33, 0.0f, 0.0f, 0.06f);
    sub_111510(0.7f, 0.5f, 50.0f, 0.1f);
    sub_111560(0.1f);
    sub_111580(1.0f, 0.5f);
    sub_1115A0(6.0f, 6.0f);

    emitterDefInit(&unk_736758, 0, 0, 1, 2.0f, 809, 0, 1.0f);
    sub_111680(0x404040FF, 0x101010FF, 0, 1.0f, 0.0f, 0.0f, 0.3f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(1.4f, 0.75f, 4.0f, 0.0f);
    sub_1117F0(1.5f, 0.04958f, 3.0f, 0.1f, 1.0f, 3.0f);
    sub_111960(50.0f);
    sub_111710(times4, values4, 2);
    particleDefInit(&unk_7B04E0, (int)&unk_736758, 0, 7, 4.0f, 0.0f, 1.0f);
    sub_111510(0.0f, 0.0f, 100.0f, 0.0f);
    particleDefInit(&unk_7B0300, (int)&unk_736758, 4, 7, 4.0f, 0.0f, 0.5f);
    sub_111510(0.0f, 0.0f, 150.0f, 0.0f);
    particleDefSetScale(&scale0);
    particleDefInit(&unk_7B03A0, (int)&unk_738180, 0, 1, 1.4f, 1.0f, 0.005f);
    sub_111510(0.0f, 0.0f, 50.0f, 0.0f);
    sub_1114D0(4.0f, 0.0f);

    emitterDefInit(&unk_736230, 5, 0, 1, 5.0f, 949, 0, 1.0f);
    sub_111680(0x3F3F3F00, 0x3F3F3F00, 0, 0.7f, 0.0f, 0.0f, 0.7f);
    sub_1117F0(0.07f, 0.0f, 0.1f, 0.0f, 1.0f, 0.5f);
    sub_111920(0.0f, 1.0f, 1.0f, 0.0f);
    sub_111860(0.0f, 6.2831855f, 0.0f, 0.0f);
    sub_1118A0(&zero, &one, &zero, &zero);
    particleDefInit(&unk_7374E0, (int)&unk_736230, 0, 32775, 1.0f, 0.0f, 0.001f);
    sub_111510(0.0f, 0.0f, 10.0f, 0.0f);

    emitterDefInit(&unk_7386D8, 5, 0, 33, 15.0f, 0, 0, 1.0f);
    sub_111680(0x3F3F3F00, 0x3F3F3F00, 0x3F3F3F00, 0.7f, 0.0f, 0.0f, 0.7f);
    sub_1117F0(0.08f, 0.0f, 0.1f, 0.0f, 1.0f, 0.5f);
    sub_111920(0.0f, 1.0f, 5.0f, 3.0f);
    sub_111860(0.0f, 6.2831855f, 0.0f, 0.0f);
    particleDefInit(&unk_735F40, (int)&unk_7386D8, 0, 32769, 15.0f, 0.0f, 1.0f);
    sub_111510(0.0f, 0.0f, 10.0f, 0.0f);

    emitterDefInit(&unk_736BF0, 6, 0, 129, 1.5f, 0, 0, 1.0f);
    sub_111680(0x7F7F7F00, 0x7F7F7F00, 0x0F0F0F00, 0.7f, 0.0f, 0.0f, 0.7f);
    sub_1117F0(0.1f, 0.0f, 0.1f, 0.0f, 1.0f, 0.5f);
    sub_111920(0.2f, 0.5f, 1.0f, 0.0f);
    sub_111860(0.0f, 6.2831855f, 0.0f, 0.0f);
    sub_1118A0(&zero, &one, &zero, &ten);
    particleDefInit(&unk_7AFEA0, (int)&unk_736BF0, 0, 7, 5.0f, 0.0f, 1.0f);
    sub_111510(0.0f, 0.0f, 40.0f, 0.0f);
    particleDefInit(&unk_7B0800, (int)&unk_736BF0, 0, 1, 10.0f, 0.0f, 1.0f);
    sub_111510(0.0f, 0.0f, 100.0f, 0.0f);

    emitterDefInit(&unk_738998, 0, 1, 1, 2.0f, 809, 0, 1.0f);
    sub_111680(0x7F7F7F7F, 0x7F7F7F7F, 0, 1.0f, 0.0f, 0.0f, 0.3f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(0.01f, 2.273f, 1.0f, 0.0f);
    sub_1117F0(0.5f, 0.04958f, 3.0f, 0.1f, 1.0f, 3.0f);
    sub_111960(50.0f);
    particleDefInit(&unk_7B08A0, (int)&unk_738998, 0, 1, 6.0f, 4.0f, 1.0f);
    sub_111510(0.0f, 0.0f, 200.0f, 0.0f);

    emitterDefInit(&unk_739258, 0, 1, 1, 0.7f, 653, 0, 1.0f);
    sub_111680(0x64000000, 0, 0x28140A00, 1.0f, 0.0f, 0.0f, 0.6f);
    sub_1117D0(840174080, 1e-10f);
    sub_111920(0.01f, 0.75f, 0.3f, 2.1f);
    sub_1117F0(2.0f, 2.0f, 0.5f, 0.1f, 1.0f, 4.0f);
    sub_111960(50.0f);
    particleDefInit(&unk_738320, (int)&unk_739258, 0, 16384, 1.0f, 0.0f, 0.5f);
    sub_111510(5.0f, 0.0f, 60.0f, 0.0f);
    sub_1114F0(5.0f, 0.0f);

    emitterDefInit(&unk_735D18, 0, 0, 1, 0.1f, 654, 0, 1.0f);
    sub_111680(0x7F7F7F00, 0x00007F00, 0x14141400, 1.0f, 0.0f, 0.0f, 0.6f);
    sub_1117D0(32512, 0.5f);
    sub_111920(0.01f, 0.75f, 0.3f, 2.1f);
    sub_1117F0(0.7f, 0.1f, 0.1f, 0.0f, 1.0f, 0.7f);
    particleDefInit(&unk_739980, (int)&unk_735D18, 0, 0, 1.0f, 0.0f, 0.005f);
    sub_111510(2.5f, 0.0f, 60.0f, 0.0f);
    sub_1114F0(2.5f, 0.0f);
}

/* clears a projectile except for its links, 0x10 next and 0x14 previous */
static __inline void projectileClear(Projectile *p)
{
    int prev = S32(p, 0x14), next = S32(p, 0x10);

    memset(p, 0, sizeof(*p));
    S32(p, 0x14) = prev;
    S32(p, 0x10) = next;
    S32(p, 0x100) = -1;
    S32(p, 0x12C) = 0;
    S32(p, 0x130) = -1;
    S32(p, 0x134) = -1;
    S32(p, 0x138) = -1;
    S32(p, 0x13C) = -1;
    p->type = -1;
}

void sub_E8AD0(Projectile *p)
{
    sub_111AE0((Emitter **)&FIELD(int, p, 0xE8), &unk_738320, 0, &FIELD(Vec3, p, 0x28), &FIELD(Vec3, p, 0x70));
}

void sub_E8B00(Projectile *p)
{
    sub_111AE0((Emitter **)&FIELD(int, p, 0xE8), &unk_739980, 0, &FIELD(Vec3, p, 0x28), &FIELD(Vec3, p, 0x70));
}

/* empties all projectiles and links those of each range to a list */
void sub_E8D00(void)
{
    int i;
    int n = 0;

    for (i = 0; i < 85; i++) {
        Projectile *p = &g_projectiles[i];
        S32(p, 0x10) = i + 1;
        S32(p, 0x14) = i - 1;
        projectileClear(&g_projectiles[i]);
    }
    for (i = 0; i < 4; i++) {
        int first = n;
        int last;

        n += dword_4DFB0C[i];
        last = n;
        dword_736678[i] = first;
        dword_737E3C[i] = last - 1;
        dword_7368AC[i] = first;
        dword_7388FC[i] = last - 1;
        S32(&g_projectiles[dword_7368AC[i]], 0x14) = -1;
        S32(&g_projectiles[dword_7388FC[i]], 0x10) = -1;
    }
    dword_4DFB1C = 1;
    dword_73986C = 0;
    dword_7390E4 = 0;
    dword_739A8C = 0;
    dword_7394BC = 0;
    sub_DD1B0();
    dword_737C5C = 0;
    dword_739A90 = 0;
}

void sub_E8EB0(void)
{
    g_projectiles = (Projectile *)memAlloc(47264, 1);
    sub_E8D00();
}

static __forceinline float distanceSquared(Vec3 *a, Vec3 *b)
{
    Vec3 d;

    d.x = a->x - b->x;
    d.y = a->y - b->y;
    d.z = a->z - b->z;
    return d.x * d.x + d.y * d.y + d.z * d.z;
}

/* a noise: the characters near it, or near the line from pos to end, take note. square: of the distance; p: what has made it */
void sub_E9380(Vec3 *pos, Vec3 *end, float square, Projectile *p)
{
    int i;

    for (i = g_numPlayers; i < dword_74C37C; i++) {
        Chr *chr = dword_7A3580[i];
        __int64 flags = byte_7DE455 == 10 ? chr->flags10 : chr->flags18;

        if ((flags & 0x9180200) || sub_160F50(chr->prop)) {
            Vec3 at;
            float d;

            at.x = chr->prop->pos.x;
            at.y = chr->prop->pos.y;
            at.z = chr->prop->pos.z;
            at.y += 1.0f;
            if (end)
                d = sub_49370(&at, pos, end, 0, 0);
            else
                d = distanceSquared(&at, pos);
            if (d < square) {
                chr->noiseTick = dword_7DE318;
                chr->unkB64 = p ? p->type : -1;
                chr->flags28 &= ~0x8000000;
            }
        }
    }
}

void sub_E94C0(float *a, float b, int *c)
{
    sub_E9380((Vec3 *)a, 0, b, (Projectile *)c);
}

void sub_EAC90(Projectile *p)
{
    int i;
    float *f;
    char *trail;

    for (i = 0; i < 8; i++) {
        p->fx[i] = sub_101660(&p->fx[i], 129, 0, (Vec3 *)((char *)p + 0x28), 0xFFFF);
        fxSetConeAngle(p->fx[i], 90.0f);
    }
    trail = (char *)heapAlloc(0xB44, 1, p, (void (*)())projectileTrailFreed);
    p->trail = trail;
    if (trail) {
        *(int *)(trail + 0xB40) = 0;
        f = (float *)(trail + 0x780);
        for (i = 0; i < 120; i++)
            f[i] = -1.0f;
    }
}

Fx   *sub_FFDA0(Fx **handle, int a, Vec3 *from, Vec3 *to, float b, int playerMask);
Fx   *sub_102320(Fx **handle, int subType, int unused, Vec3 *pos, Vec3 *dir, int playerMask);
Fx   *sub_10A230(Fx **handle, int unused, int a, Vec3 *pos, Vec3 *dir, float b, int playerMask);
void  sub_114AF0(int type, int kind, int room, Prop *target, Vec3 *pos, Vec3 *normal);
void  sub_12A170(PropHits *hits, int kind, float force, Prop *who);
int   sub_A4B70(Vec3 *pos, int room, float range, int max, Prop **out);
void  sub_228B50(Prop *prop);
int   sub_35CB80(unsigned char *object, Prop *entity);
Projectile *sub_DC4A0(int type);
Projectile *sub_EDD40(Projectile *p);
int   sub_219E0(int sound, int delay, Vec3 *pos);
int   sub_21A40(int sound, int delay, float range, Vec3 *pos);
int   sub_89A60(int room, int *rooms, int max);
int   sub_F88C0(void);
void  sub_160020(Prop *prop, int a, Damage *hit);
void  sub_91390(void);
Prop *sub_CFEC0(Player *player, int side);
int   sub_24A150(void);
void  sub_24C510(Vec3 *from, Vec3 *to);
void  sub_36C760(Vec3 *from, Vec3 *to);
void  sub_DCEF0(Projectile *p, PropHits *hits);
int   sub_DD170(void);
int   sub_186480(Vec3 *pos, float square);
void  shotDefFromShooter(Damage *hit, int *from);
void  sub_BD0F0(Damage *hit);
extern int dword_739A90, dword_79094C;
extern ParticleDef unk_7397E8, unk_7374E0, unk_735FC8;
int   sub_DCFB0(void);
Fx   *sub_108250(Fx **handle, int kind, int tex, int a, Vec3 *pos, Vec3 *dir, int colour, int colour2);
int   sub_124C70(char *chr);
int   sub_345780(Chr *chr);
int   sub_3457E0(Chr *chr);
int   sub_345C60(Vec3 *pos, Vec3 *dir, int room, float, int);
void  sub_113070(Prop *prop, Vec3 *pos, Vec3 *normal);
Fx   *sub_104BD0(Fx **handle, int subType, int flags, Vec3 *pos, Vec3 *dir);
void  sub_128580(Prop *prop, Vec3 *pos, Vec3 *dir, float force);
int   sub_187DF0(int type);
void  sub_188560(int, Vec3 *, Vec3 *);
Fx   *sub_FF7C0(Vec3 *pos, Vec3 *dir);
Fx   *sub_FFC50(Fx **handle, Vec3 *pos);
void  sub_DC5D0(Projectile *p);
void  sub_1D5E70(int *handle, Vec3 *pos, int c, float size);
void  casingSetScale(float scale);
void  sub_167B0(int width, int height, unsigned int colour, Vec3 *a, Vec3 *b, Vec3 *c, Vec3 *d);
int   sub_1CD60(int value);
void sub_1F0F0(int texture, Vec3 *a, Vec3 *b, Vec3 *c, Vec3 *d, int, int, int, int, float u0, float v0, float u1, float v1);
extern Vec3 unk_4DEB10, unk_4DEB1C;
void  overlayAddFlash(int player, Vec3 *dir, Vec3 *normal);
Fx   *sub_104F30(Fx **handle, int flags, Vec3 *from, Vec3 *to, int colourA, int colourB, int count, int playerMask);

typedef struct {            /* what Recoil holds: a point that wanders from one random place to the next */
    Vec3  from, to;
    float part;             /* 18 of the way */
} Wander;
ASSERT_SIZE(Wander, 28);

typedef struct {            /* Projectile.trail made by sub_EAC90 */
    float angle[120];       /* 000 round the way it flies */
    Vec3  at[120];          /* 1E0 */
    float age[120];         /* 780 seconds, below 0 none */
    float size[120];        /* 960 half to 1 (guess) */
    int   next;             /* B40 (guess) */
} LightTrail;
ASSERT_SIZE(LightTrail, 0xB44);

void sub_E1100(Recoil *recoil)
{
    Wander *w = (Wander *)recoil;

    w->part = 0.0f;
    w->from.x = randomFloat() * 2.0f - 1.0f;
    w->from.y = randomFloat() * 2.0f - 1.0f;
    w->from.z = randomFloat() * 2.0f - 1.0f;
    w->to.x = randomFloat() * 2.0f - 1.0f;
    w->to.y = randomFloat() * 2.0f - 1.0f;
    w->to.z = randomFloat() * 2.0f - 1.0f;
}

void sub_E1200(Recoil *recoil, float speed)
{
    Wander *w = (Wander *)recoil;

    w->part += (1.0f / dword_4E8CEC) * dword_4E794C * speed;
    if (w->part >= 1.0f) {
        w->from.x = w->to.x;
        w->from.y = w->to.y;
        w->from.z = w->to.z;
        w->to.x = randomFloat() * 2.0f - 1.0f;
        w->to.y = randomFloat() * 2.0f - 1.0f;
        w->to.z = randomFloat() * 2.0f - 1.0f;
        w->part = 0.0f;
    }
}

static __forceinline void between(Vec3 *out, Vec3 *a, Vec3 *b, Wander *w)
{
    out->x = (b->x - a->x) * w->part + a->x;
    out->y = (b->y - a->y) * w->part + a->y;
    out->z = (b->z - a->z) * w->part + a->z;
}

/* the point times a, and a random one times b */
void sub_E12D0(Recoil *recoil, float a, float b, Vec3 *out)
{
    Wander *w = (Wander *)recoil;
    Vec3 at, noise;

    between(&at, &w->from, &w->to, w);
    at.x *= a;
    at.y *= a;
    at.z *= a;
    noise.x = randomFloat() * 2.0f - 1.0f;
    noise.y = randomFloat() * 2.0f - 1.0f;
    noise.z = randomFloat() * 2.0f - 1.0f;
    noise.x *= b;
    noise.y *= b;
    noise.z *= b;
    out->x = noise.x + at.x;
    out->y = noise.y + at.y;
    out->z = noise.z + at.z;
}

static __forceinline float lenSq(Vec3 *v)
{
    return v->x * v->x + v->y * v->y + v->z * v->z;
}

static __forceinline void vecSub(Vec3 *out, Vec3 *a, Vec3 *b)
{
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
}

/* 1: fired by a player, who sees its first effects from elsewhere than the others */
static __forceinline float ABSF(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

/* 1: thrown or fired by a player who is in the game. The original calls it at 0xEEFDE; when that was its single use here, our compiler wrote it in there (measured for
   this function, no general rule). That the three questions below were this function too, and no macro, is a guess: the code is the same */
static int sub_E0F00(Projectile *p)
{
    if (p->unk100 == 1 && p->unk108->player->controller >= 0)
        return 1;
    return 0;
}

void sub_E14B0(Projectile *p)
{
    if (sub_E0F00(p)) {
        p->fx[0] = sub_FFDA0(&p->fx[0], 0, &FIELD(Vec3, p, 0x28), &FIELD(Vec3, p, 0x70), p->unk088, 1 << dword_7B0CC0->num);
        p->fx[1] = sub_FFDA0(&p->fx[1], 0, &p->pos, &FIELD(Vec3, p, 0x7C), p->unk088, ~(1 << dword_7B0CC0->num) & 0xFFFF);
        p->fx[2] = sub_102320(&p->fx[2], 9, 0, &FIELD(Vec3, p, 0x28), &FIELD(Vec3, p, 0x70), 1 << dword_7B0CC0->num);
        fxSetConeAngle(p->fx[2], p->unk088);
        p->fx[3] = sub_102320(&p->fx[3], 9, 0, &p->pos, &FIELD(Vec3, p, 0x7C), ~(1 << dword_7B0CC0->num) & 0xFFFF);
    } else {
        p->fx[0] = sub_FFDA0(&p->fx[0], 0, &p->pos, &FIELD(Vec3, p, 0x7C), p->unk088, 0xFFFF);
        p->fx[3] = sub_102320(&p->fx[3], 9, 0, &p->pos, &FIELD(Vec3, p, 0x7C), 0xFFFF);
    }
    fxSetConeAngle(p->fx[3], p->unk088);
}

/* the line between the muzzle and what was hit (a guess) */
void sub_E1620(Projectile *p)
{
    p->fx[1] = sub_FFDA0(&p->fx[1], 0, &p->pos, &p->unk07C, p->unk088, 0xFFFF);
}

void sub_E1650(Projectile *p)
{
    switch (p->type) {
    case 27: p->blast = 0; break;
    case 28: p->blast = 2; break;
    case 29: p->blast = 3; break;
    case 30: p->blast = 1; break;
    case 31: p->blast = 4; break;
    case 45: p->blast = 5; break;
    case 46: p->blast = 6; break;
    }
    if (sub_E0F00(p)) {
        p->fx[2] = sub_10A230(&p->fx[2], 0, p->blast, &FIELD(Vec3, p, 0x28), &FIELD(Vec3, p, 0x70), p->unk088, 1 << dword_7B0CC0->num);
        p->fx[3] = sub_10A230(&p->fx[3], 0, p->blast, &p->pos, &FIELD(Vec3, p, 0x7C), p->unk088, ~(1 << dword_7B0CC0->num) & 0xFFFF);
        p->flags |= 0x10000;
    } else {
        p->fx[3] = sub_10A230(&p->fx[3], 0, p->blast, &p->pos, &FIELD(Vec3, p, 0x7C), p->unk088, 0xFFFF);
        p->flags |= 0x10000;
    }
}

/* the trail: eight big lights and what is left of 120 older ones */
void sub_E1D70(Projectile *p)
{
    int i;

    sub_19D70(2);
    sub_19650(2);
    sub_1D3E0(-1, texGetId(653), 1.0f, 0.25f, 0.0f, 0.0f, 0, 1);
    for (i = 0; i < 8; i++)
        if (p->fx[i])
            sub_1D5F0(p->fx[i]->pos.x, p->fx[i]->pos.y, p->fx[i]->pos.z, 0x7F7F2020, 0.3f, 0.0f, 0.0f);
    if (p->trail) {
        LightTrail *trail = (LightTrail *)p->trail;

        for (i = 0; i < 120; i++) {
            if (trail->age[i] >= 0.0f) {
                float t = trail->age[i] * 2.0f;
                float alpha;

                if (t < 0.25f)
                    alpha = t * 4.0f;
                else
                    alpha = 1.0f - (t - 0.25f) * 1.3f;
                sub_1D5F0(trail->at[i].x, trail->at[i].y, trail->at[i].z, ((int)(alpha * 64.0f) << 24) | 0x7F1414, 0.05f, 0.0f, 0.0f);
            }
        }
    }
    sub_1D380();
}

void sub_E28B0(Prop **prop)
{
    S32(*prop, 0x1A0) = 1;
}

#define DEGREES(a) ((a) * 57.295776f)

void sub_E28D0(Projectile *p)
{
    Vec3 rot;
    int model = 1859;

    if (p->type == 11)
        model = 1861;
    else if (p->type == 50)
        model = 1343;
    else if (p->type == 42)
        model = 1860;
    {
        float z = FIELD(Vec3, p, 0x64).z, x = FIELD(Vec3, p, 0x64).x, y = FIELD(Vec3, p, 0x64).y;

        rot.x = DEGREES((float)atan2(y, (float)sqrt((x * x) + (z * z))));
        rot.y = -DEGREES((float)atan2(FIELD(Vec3, p, 0x64).z, FIELD(Vec3, p, 0x64).x)) - 90.0f;
        rot.z = 0.0f;
    }
    p->prop = propCreate(model, &p->pos, &rot, 0, 0);
    p->prop->unk032 = 2;
    p->prop->flags |= 0x40020000;
    ownerDisableEmitters(p->prop);
    if (p->type == 50) {
        p->prop->flags |= 0x10;
        sub_9E720(p->prop, sub_E28B0);
        p->time = 0.0f;
    }
    if (p->flags & 0x2000)
        S32(p, 0x1AC) = 0;
}

void sub_E2DF0(Projectile *p)
{
    Vec3 rot;
    int item = 58, other = 33;
    Pickup *pickup;

    if (p->type == 33) {
        item = 21;
        other = 32;
    }
    {
        float z = FIELD(Vec3, p, 0x64).z, x = FIELD(Vec3, p, 0x64).x, y = FIELD(Vec3, p, 0x64).y;

        rot.x = DEGREES((float)atan2(y, (float)sqrt((x * x) + (z * z))));
        rot.y = -DEGREES((float)atan2(FIELD(Vec3, p, 0x64).z, FIELD(Vec3, p, 0x64).x)) - 90.0f;
        rot.z = 0.0f;
    }
    p->prop = sub_C1950(1, 64, item, 0, &p->pos, sub_BDA30(2), other, 1, 0, 0);
    pickup = p->prop->pickup;
    p->prop->unk0C0 = rot.x;
    p->prop->heading = rot.y;
    p->prop->unk0C8 = rot.z;
    p->prop->unk032 = 2;
    FIELD(Projectile *, pickup, 0xBC) = p;
    S32(pickup, 0xC0) = 0;
}

void sub_E34D0(Projectile *p)
{
    Vec3 rot;
    int model;

    rot.x = 0.0f;
    rot.y = 0.0f;
    rot.z = 0.0f;
    model = 1862;
    if (p->type == 15)
        model = 1867;
    p->prop = propCreate(model, &p->unk01C, &rot, 0, 0);
    sub_966E0(p->prop->obj, 1, 0);
    p->prop->unk0CC = 0.0f;
    p->prop->unk0D0 = 11.5f;
    p->prop->flags |= 0x40020000;
}

/* a flash that shrinks and flickers more and more; before it goes off a steady light (guess) */
void sub_E3270(Projectile *p)
{
    if (p->blast) {
        float part = p->time / p->unk09C;
        unsigned char bright = (unsigned char)((1.0f - part * 0.1f) * 255.0f);
        unsigned int colour;

        if (syncRand() % (int)(part * 3.0f + 1.0f) == 0)
            colour = (((0x7F00 | bright) << 8 | bright) << 8) | 0xFF;
        else
            colour = 0;
        sub_19D70(2);
        sub_19650(2);
        sub_107B60(texGetId(653), &p->unk01C, (1.0f - part * 0.7f) * 1700.0f, (1.0f - part) * 1700.0f, 0.0f, colour, 0);
    } else {
        sub_19D70(2);
        sub_19650(2);
        sub_107B60(texGetId(653), &p->unk01C, 200.0f, 200.0f, 0.0f, 0x7F6FBAFF, 0);
    }
}

/* its way four times as long: faster (guess) */
void sub_E3640(Projectile *p)
{
    p->way.x *= 4.0f;
    p->way.y *= 4.0f;
    p->way.z *= 4.0f;
}

void sub_E36D0(Projectile *p)
{
    float z = p->way.z, y = p->way.y, x = p->way.x;
    float inv;

    p->first = 1;
    inv = 1.0f / sqrtf(x * x + y * y + z * z);
    p->surface.x = inv * p->way.x;
    p->surface.y = inv * p->way.y;
    p->surface.z = inv * p->way.z;
}

void sub_E3AB0(Projectile *p)
{
    p->unk1E4 = 0.0f;
    p->unk1E8 = 0.0f;
    p->unk1EC = 0.0f;
    p->unk1DC = 0.0f;
    p->unk1F0 = 0;
    p->unk1F4 = 0.0f;
    p->unk1F8 = 3.1415927f;
}

void sub_E3570(Projectile *p)
{
    Vec3 rot;

    rot.x = 0.0f;
    rot.y = 0.0f;
    rot.z = 0.0f;
    p->prop = propCreate(1868, &p->pos, &rot, 0, 0);
    p->prop->unk032 = 2;
    p->prop->flags |= 0x40020000;
    F32(p, 0x8C) = (randomFloat() - 0.5f) * 10.0f;
    F32(p, 0x90) = 0.0f;
    F32(p, 0x94) = (randomFloat() - 0.5f) * 10.0f;
    p->unk09C = 0.0f;
}

void sub_E78F0(Projectile *p)
{
    S32(p, 0x1AC) = 0;
    p->fx[0] = sub_101660(&p->fx[0], 83, 0, &p->unk01C, 0xFFFF);
    fxSetConeAngle(p->fx[0], 45.0f);
    p->fx[1] = sub_101660(&p->fx[1], 83, 0, &p->unk01C, 0xFFFF);
    fxSetConeAngle(p->fx[1], 40.0f);
    p->fx[2] = sub_101660(&p->fx[2], 84, 0, &p->unk01C, 0xFFFF);
    fxSetConeAngle(p->fx[2], 37.0f);
    p->fx[3] = sub_101660(&p->fx[3], 85, 0, &p->unk01C, 0xFFFF);
    fxSetConeAngle(p->fx[3], 35.0f);
}

/* a place in the trail of the one with this number, or just below it */
void sub_E7BF0(int unused, Vec3 *out, int unused2, int index)
{
    Projectile *p = &g_projectiles[index];
    char *trail = p->trail;

    if (trail) {
        int n;

        if (S32(trail, 0x174))
            n = S32(trail, 0x170);
        else
            n = S32(trail, 0x16C);
        if (n > 0) {
            Vec3 *at = &((Vec3 *)trail)[syncRand() % n];

            out->x = at->x;
            out->y = at->y;
            out->z = at->z;
        } else {
            out->x = p->unk01C.x;
            out->y = p->unk01C.y;
            out->z = p->unk01C.z;
            out->y -= 1.0f;
        }
    } else {
        out->x = p->unk01C.x;
        out->y = p->unk01C.y;
        out->z = p->unk01C.z;
    }
}

static __forceinline int isHostile(int a, int b)
{
    return sub_15BD00(a, b)->hostile;
}

/* the characters near the place it is fired from notice it, in story mode only */
static void sub_E91F0(Projectile *p)
{
    int rooms[10];
    int room, n, i, j;

    if (byte_7DE455 != 10 || (p->flags & 1) || (g_gameFlags & 0x200) || !p->target)
        return;
    room = p->target->prop->roomNum;
    n = sub_89A60(room, rooms, 10);
    for (i = g_numPlayers; i < dword_74C37C; i++) {
        Chr *chr = dword_7A3580[i];

        if (chr != p->target) {
            __int64 flags = byte_7DE455 == 10 ? chr->flags10 : chr->flags18;

            if (flags & 0x9180200) {
                int hostile = isHostile(chr->index, p->target->index);
                int near = hostile || chr->prop->roomNum == room;

                for (j = 0; j < n && !near; j++)
                    if (chr->prop->roomNum == rooms[j])
                        near = 1;
                if (near) {
                    float x = chr->neckPos.x - p->unk01C.x;
                    float y = chr->neckPos.y - p->unk01C.y;
                    float z = chr->neckPos.z - p->unk01C.z;
                    float square = z * z + y * y + x * x;

                    if (square < (hostile ? 900.0f : 225.0f)) {
                        chr->noiseTick = dword_7DE318;
                        chr->unkB64 = p->type;
                        chr->flags28 &= ~0x8000000;
                    }
                }
            }
        }
    }
}

/* who has fired it: the crew of a turret or a character */
static __forceinline Prop *shooter(Projectile *p)
{
    if (p->unk108 && p->unk108->kind == 512 && (p->unk108->unit->flags & 1)) {
        if (p->unk108->unit)
            return p->unk108->unit->unkD8;
        return 0;
    }
    if (p->target && p->target->prop)
        return p->target->prop;
    return 0;
}

/* the characters near a place hear something of it, in story mode only */
void sub_E94E0(Projectile *p, int kind, Vec3 *pos, float radius)
{
    Prop *who;
    int i;

    if ((g_gameFlags & 0x200) || byte_7DE455 != 10 || kind == 8)
        return;
    if (p->unk100 == 1 || p->unk100 == 2 || (p->unk108 && p->unk108->kind == 512 && (p->unk108->unit->flags & 1))) {
        who = shooter(p);
        if (who && (who->player || sub_278040(who->chr))) {
            for (i = g_numPlayers; i < dword_74C37C; i++) {
                Chr *chr = dword_7A3580[i];
                __int64 flags = byte_7DE455 == 10 ? chr->flags10 : chr->flags18;

                if (flags & 0x9180200) {
                    float x = chr->prop->pos.x - pos->x;
                    float y = chr->prop->pos.y - pos->y + 1.8f;
                    float z = chr->prop->pos.z - pos->z;

                    if (z * z + y * y + x * x < radius * radius) {
                        chr->noiseTick = dword_7DE318;
                        chr->unkB64 = -1;
                        chr->flags28 &= ~0x8000000;
                    }
                }
            }
        }
    }
}

/* what of the room lies ahead: kept in 0x110 (place), 0x11C (normal), 0x128 (the room, 0 nothing) and 0x12C */
void sub_E9690(Projectile *p)
{
    Vec3 ahead;
    RayHit saved;

    if (p->room == 213 || p->room == 0) {
        int room;

        ahead.x = FIELD(Vec3, p, 0x64).x * 2.0f + p->unk01C.x;
        ahead.y = FIELD(Vec3, p, 0x64).y * 2.0f + p->unk01C.y;
        ahead.z = FIELD(Vec3, p, 0x64).z * 2.0f + p->unk01C.z;
        room = sub_C3C50(&ahead, 1.5f, 1.5f);
        if (room <= 0) {
            S32(p, 0x128) = 0;
            return;
        }
        p->room = room;
    }
    rayHitGet(&saved);
    if (sub_919D0(g_roomObjs[p->room]->obj, &p->unk01C, &FIELD(Vec3, p, 0x64), 1, &FIELD(Vec3, p, 0x110), &FIELD(Vec3, p, 0x11C), 0)) {
        S32(p, 0x128) = (int)g_roomObjs[p->room];
        sub_91390();
        rayHitGet(&FIELD(RayHit, p, 0x12C));
        rayHitSet(&saved);
    } else {
        S32(p, 0x128) = 0;
    }
}

/* the jet of a flame thrower (types 21 and 22, a guess): fire, and hurts who holds it when he aims down. Returns 1 when nothing is to fly */
static int sub_E0CE0(int type, Vec3 *dir, float seconds, int hand, Vec3 *pos, Chr *chr)
{
    int i;

    if (chr && (type == 21 || type == 22)) {
        if (hand != 6 || type != 22) {
            for (i = 0; i < 1; i++) {
                float part, scale;
                Vec3 v;

                if (i == 0)
                    part = 1.0f;
                else
                    part = randomFloat();
                if (type == 21 && hand != 2)
                    sub_F88C0();
                scale = ((dword_4E8CEC * 1.2f) * part) * seconds;
                v.x = (dir->x * scale);
                v.y = (dir->y * scale);
                v.z = (dir->z * scale);
                if (dir->y < -0.45f && type == 22) {
                    sub_11D920(&chr->fx);
                    chr->unk08C = 0;
                    if (chr->index >= g_numPlayers) {
                        Damage hit;

                        sub_B91F0(&hit);
                        hit.attacker = hit.weapon = chr->prop;
                        hit.type = type;
                        hit.unk10 = chr;
                        sub_160020(chr->prop, 0, &hit);
                    }
                }
                if (chr->index < g_numPlayers && dword_7B0CC0) {
                    Emitter **fire = &FIELD(Emitter *, chr, 0xE84);

                    if (!emitterValid(*fire)) {
                        sub_378530((int *)fire, 0x400, pos, &v, 0, 1, 0, 1.0f, 1.0f, 1.0f, 0);
                    } else {
                        emitterSetPos(*fire, pos);
                        emitterSetRot(*fire, &v);
                        F32(*fire, 0x58) = 0.0f;
                    }
                }
            }
        }
        if (dword_4E7944 > 0) {
            int now = 1;

            if (dword_4E7944 == 1)
                now = syncRand() % 3 == 1;
            else if (dword_4E7944 == 2)
                now = (syncRand() & 1) == 1;
            if (now)
                return 1;
        }
    }
    return 0;
}

/* it comes from a gun on a stand */
static __inline int fromMountedGun(Projectile *p)
{
    return p->unk108 && p->unk108->kind == 512;
}

/* what it flies to is a player */
static __inline int aimsAtPlayer(Projectile *p)
{
    return p->target && p->target->index < g_numPlayers;
}

/* a guess: unk100 1 = fired by a player, and the flag is that of this view */
static __inline int firedByThisPlayer(Projectile *p)
{
    return p->unk100 == 1 && (S32(dword_7B0C7C, 0xC) & 0x20);
}

/* the rest of what a new one needs */
Projectile *sub_EA7A0(Projectile *p)
{
    DamageType *type = &dword_4DEB28[p->type];

    p->part = -1;
    p->sound = -1;
    p->unk040.x = p->unk01C.x;
    p->unk040.y = p->unk01C.y;
    p->unk040.z = p->unk01C.z;
    p->unk04C.x = FIELD(Vec3, p, 0x28).x;
    p->unk04C.y = FIELD(Vec3, p, 0x28).y;
    p->unk04C.z = FIELD(Vec3, p, 0x28).z;
    F32(p, 0x1B8) = 1.0f;
    p->drawn = 0;
    STATE = 0;
    p->unk190 = 0;
    p->unk18C = 0;
    S32(p, 0x14C) = 1;
    p->owner = 0;
    S32(p, 0x1BC) = 0;
    p->goal = 0;
    S32(p, 0x1B4) = 0;
    p->unk0F4 = 0.0f;
    p->unk058.x = p->pos.x;
    p->unk058.y = p->pos.y;
    p->unk058.z = p->pos.z;
    p->surface.x = 0.0f;
    p->surface.y = 0.0f;
    p->surface.z = 0.0f;
    p->atEnd = 0;
    if (firedByThisPlayer(p))
        S32(p, 0x1BC) = 1;
    if (p->target) {
        if (aimsAtPlayer(p)) {
            int side = 0;

            if (p->flags & 0x4000)
                side = 1;
            else if (p->flags & 0x8000)
                side = 2;
            p->goal = sub_CFEC0(&g_players[p->target->index], side);
        } else {
            p->goal = FIELD(Prop *, p->target, 4);
        }
        sub_E91F0(p);
    }
    p->unk150 = 1;
    if (p->flags & 0x20) {
        if (p->target)
            p->target->unkE88 = p;
        else if (fromMountedGun(p))
            p->unk108->unit->unkD4 = p;
    }
    FIELD(Vec3, p, 0x1A0).x = FIELD(Vec3, p, 0x64).x + p->unk01C.x;
    FIELD(Vec3, p, 0x1A0).y = FIELD(Vec3, p, 0x64).y + p->unk01C.y;
    FIELD(Vec3, p, 0x1A0).z = FIELD(Vec3, p, 0x64).z + p->unk01C.z;
    if (p->type == 42) {
        FIELD(Vec3, p, 0x1A0).x = FIELD(Vec3, p, 0x64).x * 30.0f + p->unk01C.x;
        FIELD(Vec3, p, 0x1A0).y = FIELD(Vec3, p, 0x64).y * 30.0f + p->unk01C.y;
        FIELD(Vec3, p, 0x1A0).z = FIELD(Vec3, p, 0x64).z * 30.0f + p->unk01C.z;
    }
    if (type->unk30)
        ((void (*)(Projectile *))type->unk30)(p);
    return p;
}

Projectile *sub_EA9C0(int type, Vec3 *pos, Vec3 *dir, float seconds, Prop *prop, Chr *chr, int by, int unused, int room, int flags, int a11, float a12)
{
    Projectile *p;

    if (sub_E0CE0(type, dir, seconds, by, pos, chr))
        return 0;
    p = sub_DC4A0(type);
    p->flags = dword_4DEB28[type].flags | flags;
    S32(p, 8) = a11;
    p->unk100 = by;
    p->target = chr;
    p->unk108 = prop;
    FIELD(Prop *, p, 0x10C) = chr ? chr->prop : prop;
    p->unk0F8 = a12;
    p->room = room;
    p->unk088 = dword_4E8CEC * seconds;
    p->unk1FC = 0.0f;
    p->unk01C.x = pos->x;
    p->unk01C.y = pos->y;
    p->unk01C.z = pos->z;
    FIELD(Vec3, p, 0x28).x = pos->x;
    FIELD(Vec3, p, 0x28).y = pos->y;
    FIELD(Vec3, p, 0x28).z = pos->z;
    p->pos.x = pos->x;
    p->pos.y = pos->y;
    p->pos.z = pos->z;
    FIELD(Vec3, p, 0x64).x = dir->x;
    FIELD(Vec3, p, 0x64).y = dir->y;
    FIELD(Vec3, p, 0x64).z = dir->z;
    FIELD(Vec3, p, 0x70).x = dir->x;
    FIELD(Vec3, p, 0x70).y = dir->y;
    FIELD(Vec3, p, 0x70).z = dir->z;
    FIELD(Vec3, p, 0x7C).x = dir->x;
    FIELD(Vec3, p, 0x7C).y = dir->y;
    FIELD(Vec3, p, 0x7C).z = dir->z;
    return sub_EA7A0(p);
}

Projectile *sub_EAAF0(int type, Vec3 *pos, Vec3 *from, HeldGun *held, Vec3 *dir, Vec3 *dir2, Vec3 *dir3, WeaponMode *mode, Prop *prop, Chr *chr, int by, int unused,
                      int room, int flags, float charge)
{
    Projectile *p;

    if (sub_E0CE0(type, dir2, mode ? mode->unk1C : 1.0f, by, from, chr))
        return 0;
    p = sub_DC4A0(type);
    p->flags = dword_4DEB28[type].flags | flags;
    S32(p, 8) = mode ? S32(mode, 0x60) : -1;
    p->unk100 = by;
    p->target = chr;
    p->unk108 = prop;
    FIELD(Prop *, p, 0x10C) = chr ? chr->prop : prop;
    p->unk0F8 = mode ? F32(mode, 0x18) : 0.0f;
    p->room = room;
    p->unk088 = dword_4E8CEC * (mode ? mode->unk1C : 1.0f);
    if (p->flags & 0x2000000)
        p->unk088 *= charge;
    p->unk1FC = charge;
    p->unk01C.x = pos->x;
    p->unk01C.y = pos->y;
    p->unk01C.z = pos->z;
    FIELD(Vec3, p, 0x28).x = from->x;
    FIELD(Vec3, p, 0x28).y = from->y;
    FIELD(Vec3, p, 0x28).z = from->z;
    p->pos.x = held->muzzle.x;
    p->pos.y = held->muzzle.y;
    p->pos.z = held->muzzle.z;
    FIELD(Vec3, p, 0x64).x = dir->x;
    FIELD(Vec3, p, 0x64).y = dir->y;
    FIELD(Vec3, p, 0x64).z = dir->z;
    FIELD(Vec3, p, 0x70).x = dir2->x;
    FIELD(Vec3, p, 0x70).y = dir2->y;
    FIELD(Vec3, p, 0x70).z = dir2->z;
    FIELD(Vec3, p, 0x7C).x = dir3->x;
    FIELD(Vec3, p, 0x7C).y = dir3->y;
    FIELD(Vec3, p, 0x7C).z = dir3->z;
    return sub_EA7A0(p);
}

/* an explosion of a kind (BlastType) at a place, seconds from now; its sound is asked for at once */
static __forceinline Projectile *explode(int type, int a, Vec3 *pos, Vec3 *dir, Prop *b, Prop *c, float d, int e)
{
    Projectile *p = sub_DC4A0(23);

    p->blast = type;
    S32(p, 0x1C0) = a;
    if (e) {
        switch (type) {
        case 11:
        case 12:
            sub_21A40(422, (int)(dword_4E8CEC * d), 75.0f, pos);
            sub_21A40(423, (int)((d + 1.0f) * dword_4E8CEC), 75.0f, pos);
            break;
        case 16:
            sub_21A40(3123, (int)(dword_4E8CEC * d), 150.0f, pos);
            break;
        case 13:
        case 14:
            sub_21A40(486, (int)(dword_4E8CEC * d), 75.0f, pos);
            break;
        case 44:
        case 45:
        case 46:
            sub_219E0(1585, (int)(dword_4E8CEC * d), pos);
            break;
        case 40:
        case 47:
            sub_E0080();
            break;
        case 48:
            sub_219E0((int)((syncRand() * 2.3283064e-10f) * 2.0f + 0.5f) + 1523, (int)(dword_4E8CEC * d), pos);
            break;
        case 15:
            break;
        default: {
            int delay = (int)(dword_4E8CEC * d);
            int sound = syncRand() % 6 + 3123;
            SoundRequest request;

            sub_45390(&request);
            request.hasPos = 1;
            request.id = sound;
            request.delay = delay;
            request.pos.x = pos->x;
            request.pos.y = pos->y;
            request.pos.z = pos->z;
            sub_45820(&request);
            break;
        }
        }
    }
    if (dir) {
        p->unk01C.x = dir->x * 0.1f + pos->x;
        p->unk01C.y = dir->y * 0.1f + pos->y;
        p->unk01C.z = dir->z * 0.1f + pos->z;
        p->surface.x = dir->x;
        p->surface.y = dir->y;
        p->surface.z = dir->z;
    } else {
        p->unk01C.x = pos->x;
        p->unk01C.y = pos->y;
        p->unk01C.z = pos->z;
        p->surface.x = 0.0f;
        p->surface.y = 1.0f;
        p->surface.z = 0.0f;
    }
    p->unk0A0 = c;
    p->target = 0;
    p->unk108 = b;
    FIELD(Prop *, p, 0x10C) = b;
    p->time = 0.0f - d;
    p->room = sub_C3C50(&p->unk01C, 0.1f, 0.0f);
    if (FIELD(Prop *, p, 0x10C) && b->kind == 8 && !(b->flags & 0x80000000)) {
        p->target = b->chr;
        if (FIELD(Prop *, p, 0x10C)->player) {
            p->unk100 = 1;
            statAdd(82, S32(FIELD(Prop *, p, 0x10C)->player, 0), 1.0f);
        } else {
            p->unk100 = 2;
        }
    }
    if (c && byte_7DE455 == 10)
        sub_15BFB0(c);
    if (p->time >= 0.0f)
        return sub_EDD40(p);
    p->flags |= 0x800000;
    return p;
}

/* ---- projectiles that go off: what is seen and heard of it, and the shake of the players near it */
extern struct { int model, flags; } dword_4DFB30[2];
extern ParticleDef unk_7357D0, unk_735A80, unk_735DE8, unk_735F40, unk_735FC8, unk_7361A8, unk_736828, unk_736E18;
extern ParticleDef unk_7378E0, unk_737BD8, unk_737C60, unk_737DB8, unk_7380F8, unk_7384B0, unk_738878, unk_738A68;
extern ParticleDef unk_738BC8, unk_738EC0, unk_739328, unk_7393B0, unk_739438, unk_7394C0, unk_739548, unk_7395D0;
extern ParticleDef unk_739690, unk_739870, unk_7398F8, unk_739A08, unk_7AFD60, unk_7AFE00, unk_7AFEA0, unk_7AFF40;
extern ParticleDef unk_7AFFE0, unk_7B0080, unk_7B0120, unk_7B01C0, unk_7B0260, unk_7B0300, unk_7B03A0, unk_7B0440;
extern ParticleDef unk_7B04E0, unk_7B0580, unk_7B0620, unk_7B06C0, unk_7B0800, unk_7B08A0, unk_7B0940, unk_7B09E0;
extern ParticleDef unk_7B0B20, unk_7B0BC0;

static __forceinline float dot(Vec3 *a, Vec3 *b)
{
    return (a->x * b->x) + (a->y * b->y) + (a->z * b->z);
}

static __forceinline void normalise(Vec3 *v)
{
    float square = v->x * v->x + v->y * v->y + v->z * v->z;

    if (square > 0.0000001f) {
        float inv = divSqrt(1.0f, square);

        v->x = inv * v->x;
        v->y = inv * v->y;
        v->z = inv * v->z;
    }
}

/* the part along the axis added once more */
static __forceinline void mirror(Vec3 *v, Vec3 *axis)
{
    float along = dot(v, axis);

    v->x = along * axis->x + v->x;
    v->y = along * axis->y + v->y;
    v->z = along * axis->z + v->z;
}

/* most of the part along the axis taken away */
static __forceinline void flatten(Vec3 *v, Vec3 *axis)
{
    float along = dot(v, axis);

    v->x = v->x - along * axis->x * 0.9f;
    v->y = v->y - along * axis->y * 0.9f;
    v->z = v->z - along * axis->z * 0.9f;
}

/* the way from a point to (x, y, z), of length 1 */
static __forceinline void direction(Vec3 *out, float x, float y, float z, Vec3 *from)
{
    out->x = x - from->x;
    out->y = y - from->y;
    out->z = z - from->z;
    normalise(out);
}

static __forceinline void randomVector(Vec3 *v)
{
    v->x = (randomFloat() - 0.5f) * 2.0f;
    v->y = (randomFloat() - 0.5f) * 2.0f;
    v->z = (randomFloat() - 0.5f) * 2.0f;
}

/* the handler of such a piece: smoke in its last ticks */
void sub_E7A10(Prop *piece)
{
    Vec3 dir;
    float left, end;

    piece->unk1A4 -= dword_4E7944;
    if ((float)piece->unk1A4 < 0.0f) {
        propFree(piece);
        return;
    }
    randomVector(&dir);
    dir.x *= 0.3f;
    dir.y = dir.y * 0.3f + 1.0f;
    dir.z *= 0.3f;
    normalise(&dir);
    left = dword_4E8CEC * 6.0f - piece->unk1A4;
    end = dword_4E8CEC * 0.75f;
    if (left < end)
        puffAddInRoom(1, piece, &piece->pos, &dir, 1.0f - left / end + 0.3f, 0.0f, 0.2f);
}

/* a piece of model thrown from a place */
static void sub_EC880(int model, Vec3 *pos, Vec3 *force, int flags)
{
    Vec3 rot, at, away;
    Prop *piece;

    rot.x = 0.0f;
    rot.y = 0.0f;
    rot.z = 0.0f;
    piece = sub_A6EC0(1, model, pos, &rot, 0, 0);
    piece->flags |= 0x62;
    S32(piece, 0x80) = sub_16C170(piece, 2);
    if (!S32(piece, 0x80)) {
        propFree(piece);
        return;
    }
    sub_172760(S32(piece, 0x80), piece, 9, flags, 0);
    randomVector(&at);
    at.x *= 0.03f;
    at.y *= 0.03f;
    at.z *= 0.09f;
    randomVector(&away);
    away.x *= 3000.0f;
    away.y *= 3000.0f;
    away.z *= 3000.0f;
    away.x = force->x + away.x;
    away.y = force->y + away.y;
    away.z = force->z + away.z;
    sub_171100(S32(piece, 0x80), &at, &away);
    piece->health = 100.0f;
    sub_A5CE0(piece, 3, sub_E7A10);
    piece->state = 1;
    piece->unk1A4 = (int)(dword_4E8CEC * 6.0f);
}

/* the characters hear it, in story mode only, and when a player or one of his has set it off (guess) */
void sub_EDBE0(Vec3 *pos, Vec3 *end, Projectile *p)
{
    float square;

    if (byte_7DE455 == 10) {
        if ((p->flags & 1) || (g_gameFlags & 0x200))
            return;
        if (!(p->unk100 == 1 || (p->unk108 && p->unk108->kind == 512 && (U8(p->unk108->chr, 8) & 1))) && !(p->target && sub_278040(p->target)))
            return;
        if (p->type == 23) {
            float radius = unk_4DB490[p->blast].radius * 1.5f;

            radius *= radius;
            square = radius * radius;
        } else {
            square = 16.0f;
        }
        sub_E9380(pos, end, square, p);
    }
}

static void sub_EDCB0(Vec3 *force, Vec3 *pos)
{
    Vec3 dir;
    float x = force->x, y = force->y, z = force->z;
    float square = x * x + y * y + z * z;
    int i;

    if (square > 0.0000001f) {
        float inv = divSqrt(1.0f, square);

        dir.x = inv * x;
        dir.y = inv * y;
        dir.z = inv * z;
    }
    for (i = 0; i < 2; i++)
        sub_EC880(dword_4DFB30[i].model, pos, force, dword_4DFB30[i].flags);
}

/* NONMATCHING: 9 of 1,860 instructions: base and index exchanged where the loop over the players reads g_players, the operands
   of one product in case 33, alignment. difftest INCOMPLETE (seeds 1, 77, 5303: no conclusive run). 1,000 own runs of this text on made-up records (x87 at 24 bits,
   stubs for the callees), every case and nearly every instruction executed, are exactly the same; a mistake planted in one of 158 blocks shows in 155 */
/* the projectile goes off. Returns it, or 0 when it is gone already */
Projectile *sub_EDD40(Projectile *p)
{
    float range;
    int i;

    switch (p->blast) {
    case 15:
        sub_111AE0(0, &unk_735FC8, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_735DE8, 0, &p->unk01C, &p->surface);
        sub_10E660(0.1f);
        break;
    case 10:
        sub_111AE0(0, &unk_739690, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_735A80, 0, &p->unk01C, &p->surface);
        sub_10E660(0.3f);
        break;
    case 11:
    case 12:
        sub_111AE0(0, &unk_7378E0, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_739690, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_735A80, 0, &p->unk01C, &p->surface);
        sub_10E660(0.3f);
        break;
    case 13:
    case 14: {
        Vec3 up;

        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        sub_111AE0(0, &unk_736E18, 0, &p->unk01C, &up);
        sub_111AE0(0, &unk_7393B0, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_739328, 0, &p->unk01C, &p->surface);
        break;
    }
    case 25:
    case 48: {
        Vec3 up;

        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        sub_111AE0(0, &unk_737C60, 0, &p->unk01C, &up);
        sub_111AE0(0, &unk_7357D0, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_7361A8, 0, &p->unk01C, &p->surface);
        break;
    }
    case 24: {
        Vec3 dir, look;

        look.x = dword_7B0CC0->unk334.x;
        look.y = dword_7B0CC0->unk334.y;
        look.z = dword_7B0CC0->unk334.z;
        for (i = 0; i < 10; i++) {
            dir.x = randomFloat() * 2.0f - 1.0f;
            dir.y = randomFloat() * 2.0f - 1.0f;
            dir.z = randomFloat() * 2.0f - 1.0f;
            mirror(&dir, &look);
            dir.y += 0.3f;
            normalise(&dir);
            sub_111AE0(0, &unk_7394C0, 0, &p->unk01C, &dir);
        }
        sub_111AE0(0, &unk_739870, 0, &p->unk01C, &p->surface);
        break;
    }
    case 36: {
        Vec3 dir, look;

        look.x = dword_7B0CC0->unk334.x;
        look.y = dword_7B0CC0->unk334.y;
        look.z = dword_7B0CC0->unk334.z;
        for (i = 0; i < (syncRand() % 5 > 3); i++) {
            dir.x = randomFloat() * 2.0f - 1.0f;
            dir.y = randomFloat() * 2.0f - 1.0f;
            dir.z = randomFloat() * 2.0f - 1.0f;
            {
                float along = dir.x * look.x + dir.y * look.y + dir.z * look.z;

                dir.x += along * look.x;
                dir.y += along * look.y + 0.3f;
                dir.z += along * look.z;
            }
            normalise(&dir);
            dir.x *= 0.2f;
            dir.y *= 0.2f;
            dir.z *= 0.2f;
            sub_111AE0(0, &unk_7394C0, 0, &p->unk01C, &dir);
        }
        sub_111AE0(0, &unk_7B0A80, 0, &p->unk01C, &p->surface);
        sub_10EAE0(0.5f, 0.25f);
        sub_10EB30(2.0f);
        sub_111AE0(0, &unk_7B06C0, 0, &p->unk01C, &p->surface);
        sub_10EAE0(0.5f, 0.25f);
        sub_10EB30(2.0f);
        break;
    }
    case 34: {
        Vec3 dir, look;

        look.x = dword_7B0CC0->unk334.x;
        look.y = dword_7B0CC0->unk334.y;
        look.z = dword_7B0CC0->unk334.z;
        for (i = 0; i < 5; i++) {
            dir.x = randomFloat() * 2.0f - 1.0f;
            dir.y = randomFloat() * 2.0f - 1.0f;
            dir.z = randomFloat() * 2.0f - 1.0f;
            mirror(&dir, &look);
            dir.y += 0.3f;
            normalise(&dir);
            sub_111AE0(0, &unk_7395D0, 0, &p->unk01C, &dir);
        }
        i = syncRand() % 3;
        if (i == 0)
            sub_111AE0(0, &unk_739870, 0, &p->unk01C, &p->surface);
        else if (i == 1)
            sub_111AE0(0, &unk_738878, 0, &p->unk01C, &p->surface);
        else
            sub_111AE0(0, &unk_737DB8, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_735F40, 0, &p->unk01C, &p->surface);
        break;
    }
    case 16: {
        Vec3 dir, look;

        look.x = dword_7B0CC0->unk334.x;
        look.y = dword_7B0CC0->unk334.y;
        look.z = dword_7B0CC0->unk334.z;
        for (i = 0; i < 5; i++) {
            dir.x = randomFloat() * 2.0f - 1.0f;
            dir.y = randomFloat() * 2.0f - 1.0f;
            dir.z = randomFloat() * 2.0f - 1.0f;
            flatten(&dir, &look);
            dir.y += 0.5f;
            normalise(&dir);
            if (randomFloat() > 0.8f)
                sub_111AE0(0, &unk_739438, 0, &p->unk01C, &dir);
            else
                sub_111AE0(0, &unk_7398F8, 0, &p->unk01C, &dir);
        }
        sub_111AE0(0, &unk_737BD8, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_739548, 0, &p->unk01C, &p->surface);
        break;
    }
    case 17: {
        Vec3 dir, at, force;

        at.x = p->unk01C.x;
        at.y = p->unk01C.y;
        at.z = p->unk01C.z;
        at.y -= 0.3f;
        dir.x = p->surface.x;
        dir.y = p->surface.y;
        dir.z = p->surface.z;
        dir.y += 0.2f;
        normalise(&dir);
        sub_111AE0(0, &unk_7AFE00, 0, &at, &dir);
        at.y += 0.6f;
        sub_111AE0(0, &unk_7AFE00, 0, &at, &dir);
        sub_111AE0(0, &unk_7B0440, 0, &p->unk01C, &dir);
        sub_111AE0(0, &unk_7B0260, 0, &p->unk01C, &dir);
        force.x = dir.x * 8000.0f;
        force.y = dir.y * 8000.0f;
        force.z = dir.z * 8000.0f;
        for (i = 0; i < dword_74C37C; i++) {
            Chr *chr = dword_7A3580[i];

            if (chr && chr->def) {
                float z = chr->prop->pos.z - p->unk01C.z;
                float y = chr->prop->pos.y - p->unk01C.y;
                float x = chr->prop->pos.x - p->unk01C.x;

                if (x * x + y * y + z * z < 30.0f && (dword_79094C != 4 || (chr->index >= g_numPlayers && !sub_278040(chr))))
                    sub_126260(&chr->fx, 0);
            }
        }
        sub_EDCB0(&force, &p->unk01C);
        break;
    }
    case 18:
        sub_111AE0(0, &unk_7B0580, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_7B0A80, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_7B06C0, 0, &p->unk01C, &p->surface);
        break;
    case 20:
        sub_111AE0(0, &unk_7B0A80, 0, &p->unk01C, &p->surface);
        sub_10EAE0(1.5f, 1.5f);
        break;
    case 29: {
        Vec3 offset;

        offset.x = 3.0f;
        offset.y = 0.0f;
        offset.z = 0.0f;
        sub_111AE0(0, &unk_7AFFE0, 0x5000, &p->unk01C, &p->surface);
        sub_10EAE0(3.0f, 1.0f);
        sub_10E9D0(&offset);
        sub_111AE0(0, &unk_7B06C0, 0x1000, &p->unk01C, &p->surface);
        sub_10EAE0(5.0f, 5.0f);
        sub_111AE0(0, &unk_7B0A80, 0x1000, &p->unk01C, &p->surface);
        sub_10EAE0(5.0f, 5.0f);
        sub_111AE0(0, &unk_7B0620, 0x5000, &p->unk01C, &p->surface);
        sub_10EAE0(4.0f, 5.0f);
        sub_10E9D0(&offset);
        break;
    }
    case 30: {
        Vec3 offset;

        offset.x = 10.0f;
        offset.y = 0.0f;
        offset.z = 0.0f;
        sub_111AE0(0, &unk_7B0A80, 0x1000, &p->unk01C, &p->surface);
        sub_10EAE0(5.0f, 5.0f);
        sub_10E660(0.8f);
        sub_111AE0(0, &unk_7B0620, 0x5000, &p->unk01C, &p->surface);
        sub_10EAE0(4.0f, 5.0f);
        sub_10E660(0.8f);
        sub_10E9D0(&offset);
        break;
    }
    case 31: {
        Vec3 offset;

        offset.x = 3.0f;
        offset.y = 0.0f;
        offset.z = 0.0f;
        sub_111AE0(0, &unk_7AFFE0, 0x5000, &p->unk01C, &p->surface);
        sub_10EAE0(3.0f, 1.0f);
        sub_10E9D0(&offset);
        sub_111AE0(0, &unk_7AFFE0, 0x5000, &p->unk01C, &p->surface);
        sub_10EAE0(3.0f, 1.0f);
        sub_10E9D0(&offset);
        sub_10E660(1.0f);
        sub_111AE0(0, &unk_7B0A80, 0x1000, &p->unk01C, &p->surface);
        sub_10EAE0(3.0f, 3.0f);
        sub_111AE0(0, &unk_7B06C0, 0x1000, &p->unk01C, &p->surface);
        sub_10EAE0(4.0f, 3.0f);
        sub_111AE0(0, &unk_7B0620, 0x5000, &p->unk01C, &p->surface);
        sub_10EAE0(4.0f, 5.0f);
        sub_10E9D0(&offset);
        break;
    }
    case 33: {
        Vec3 dir, offset;

        offset.x = 3.0f;
        offset.y = 0.0f;
        offset.z = 0.0f;
        sub_111AE0(0, &unk_7B01C0, 0x5000, &p->unk01C, &p->surface);
        sub_10EAE0(1.6f, 1.2f);
        sub_10EB70(2.0f);
        sub_111AE0(0, &unk_7B0080, 0x5000, &p->unk01C, &p->surface);
        sub_10EAE0(1.6f, 2.0f);
        sub_10EB70(2.0f);
        sub_10E9D0(&offset);
        sub_111AE0(0, &unk_7B0800, 0x1000, &p->unk01C, &p->surface);
        sub_10EAE0(5.0f, 1.0f);
        sub_10EB70(2.0f);
        sub_111AE0(0, &unk_7B09E0, 0x5000, &p->unk01C, &p->surface);
        sub_10EAE0(3.2f, 4.0f);
        sub_10EB70(2.0f);
        sub_10E660(0.15f);
        sub_10E9D0(&offset);
        sub_111AE0(0, &unk_7B01C0, 0x5000, &p->unk01C, &p->surface);
        sub_10EAE0(3.2f, 2.4f);
        sub_10EB70(2.0f);
        sub_10E660(0.15f);
        sub_111AE0(0, &unk_7B0BC0, 0x5000, &p->unk01C, &p->surface);
        sub_10EAE0(2.4f, 2.4f);
        sub_10EB70(2.0f);
        sub_10E660(0.15f);
        sub_111AE0(0, &unk_7AFD60, 0x5000, &p->unk01C, &p->surface);
        sub_10EB70(0.1f);
        sub_10EAE0(3.9f, 1.3f);
        sub_10EB70(2.0f);
        sub_10E660(0.3f);
        sub_10E9D0(&offset);
        sub_111AE0(0, &unk_7B01C0, 0x5000, &p->unk01C, &p->surface);
        sub_10EAE0(5.2f, 3.9f);
        sub_10EB70(2.0f);
        sub_10E660(0.3f);
        direction(&dir, p->unk01C.x, p->unk01C.y, p->unk01C.z, &dword_7B0CC0->unk27C);
        sub_111AE0(0, &unk_7B0940, 0x1000, &p->unk01C, &dir);
        sub_10E660(0.3f);
        break;
    }
    case 6:
        sub_111AE0(0, &unk_7B0A80, 0, &p->unk01C, &p->surface);
        sub_10EAE0(1.0f, 1.0f);
        sub_10EB30(2.0f);
        sub_111AE0(0, &unk_7B06C0, 0, &p->unk01C, &p->surface);
        sub_10EAE0(1.0f, 1.0f);
        sub_10EB30(2.0f);
        break;
    case 43:
        sub_21780(3249);
        if (sub_E0F00(p))
            sub_FAC70(p->unk108->player->controller, &p->unk01C, &p->surface, 1.0f, 1.0f);
        sub_668A0(10.0f);
        break;
    case 35:
        sub_111AE0(0, &unk_7B0A80, 0, &p->unk01C, &p->surface);
        sub_10EAE0(0.7f, 0.25f);
        sub_10EB30(2.0f);
        sub_111AE0(0, &unk_7B06C0, 0, &p->unk01C, &p->surface);
        sub_10EAE0(0.7f, 0.25f);
        sub_10EB30(2.0f);
        break;
    case 21:
        sub_111AE0(0, &unk_7B0580, 0, &p->unk01C, &p->surface);
        if (p->unk0A0)
            lastEmitterSetBounds(p->unk0A0->roomNum, 0);
        sub_111AE0(0, &unk_7B0A80, 0, &p->unk01C, &p->surface);
        if (p->unk0A0)
            lastEmitterSetBounds(p->unk0A0->roomNum, 0);
        sub_111AE0(0, &unk_7B06C0, 0, &p->unk01C, &p->surface);
        if (p->unk0A0)
            lastEmitterSetBounds(p->unk0A0->roomNum, 0);
        sub_111AE0(0, &unk_7AFEA0, 0, &p->unk01C, &p->surface);
        p->flags |= 0x20000;
        break;
    case 22:
        sub_111AE0(0, &unk_738A68, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_738BC8, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_739A08, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_7AFEA0, 0, &p->unk01C, &p->surface);
        break;
    case 23:
        sub_111AE0(0, &unk_7AFF40, 0, &p->unk01C, &p->surface);
        break;
    case 26:
        sub_111AE0(0, &unk_7B0A80, 0x1000, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_7B06C0, 0x1000, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_7AFEA0, 0, &p->unk01C, &p->surface);
        break;
    case 28:
        if (p->surface.y == 1.0f)
            sub_111AE0(0, &unk_7B04E0, 0, &p->unk01C, &p->surface);
        else
            sub_111AE0(0, &unk_7B0300, 0, &p->unk01C, &p->surface);
        break;
    case 32:
        sub_111AE0(0, &unk_738A68, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_7B03A0, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_7AFEA0, 0, &p->unk01C, &p->surface);
        break;
    case 37:
        sub_111AE0(0, &unk_7380F8, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_7B0B20, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_736828, 0x1000, &p->unk01C, &p->surface);
        break;
    case 41:
        sub_111AE0(0, &unk_7380F8, 0, &p->unk01C, &p->surface);
        sub_10EAE0(2.0f, 2.0f);
        sub_111AE0(0, &unk_7B0B20, 0, &p->unk01C, &p->surface);
        sub_10EAE0(2.0f, 2.0f);
        break;
    case 39:
        if (p->surface.y > 0.8f)
            sub_111AE0(0, &unk_738EC0, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_7384B0, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_7B0B20, 0, &p->unk01C, &p->surface);
        break;
    case 38:
        p->unk01C.z -= 3.0f;
        sub_111AE0(0, &unk_7B0120, 0x1000, &p->unk01C, &p->surface);
        sub_10EAE0(5.0f, 5.0f);
        sub_10EB30(2.0f);
        sub_10E660(0.0f);
        p->unk01C.z += 6.0f;
        sub_111AE0(0, &unk_7B0120, 0x1000, &p->unk01C, &p->surface);
        sub_10EAE0(5.0f, 5.0f);
        sub_10EB30(2.0f);
        sub_10E660(0.4f);
        p->unk01C.z -= 3.0f;
        sub_111AE0(0, &unk_7B0120, 0x1000, &p->unk01C, &p->surface);
        sub_10EAE0(5.0f, 5.0f);
        sub_10EB30(2.0f);
        sub_10E660(0.8f);
        break;
    case 40:
    case 47:
        sub_111AE0(0, &unk_7B0120, 0x1000, &p->unk01C, &p->surface);
        sub_10EAE0(1.0f, 1.0f);
        sub_10EB30(2.0f);
        sub_111AE0(0, &unk_736828, 0x1000, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_7B06C0, 0, &p->unk01C, &p->surface);
        sub_10EAE0(1.0f, 1.0f);
        sub_10EB30(2.0f);
        sub_111AE0(0, &unk_7B0800, 0x1000, &p->unk01C, &p->surface);
        break;
    case 42:
        sub_111AE0(0, &unk_7B08A0, 0, &p->unk01C, &p->surface);
        sub_111AE0(0, &unk_7B0800, 0x1000, &p->unk01C, &p->surface);
        break;
    case 44:
    case 45:
    case 46:
        if (p->unk0A0) {
            for (i = 0; i < 3; i++) {
                Vec3 rot, middle, away, jump, push;
                Prop *piece;

                randomVector(&rot);
                rot.x *= 360.0f;
                rot.y *= 360.0f;
                rot.z *= 360.0f;
                middle.x = p->unk0A0->centre.x + p->unk0A0->pos.x;
                middle.y = p->unk0A0->centre.y + p->unk0A0->pos.y;
                middle.z = p->unk0A0->centre.z + p->unk0A0->pos.z;
                away.x = (((syncRand() * 2.3283064e-10f) - 0.5f) * 1.5f) * p->unk0A0->unk1C0.x;
                away.y = (((syncRand() * 2.3283064e-10f) - 0.5f) * 1.5f) * p->unk0A0->unk1C0.y;
                away.z = (((syncRand() * 2.3283064e-10f) - 0.5f) * 1.5f) * p->unk0A0->unk1C0.z;
                middle.x = away.x + middle.x;
                middle.y = away.y + middle.y;
                middle.z = away.z + middle.z;
                piece = propCreate(i + 20, &middle, &rot, 0, 0);
                piece->flags |= 16;
                piece->maxHealth = 0.0f;
                piece->health = 0.0f;
                piece->body = sub_16C170(piece, 2);
                sub_172760(piece->body, piece, 17, -1, 384);
                sub_16B790(piece->body, 8, 255);
                randomVector(&jump);
                jump.x = piece->unk1C0.x * jump.x;
                jump.y = piece->unk1C0.y * jump.y;
                jump.z = piece->unk1C0.z * jump.z;
                middle.x = jump.x * 0.25f + middle.x;
                middle.y = jump.y * 0.25f + middle.y;
                middle.z = jump.z * 0.25f + middle.z;
                randomVector(&push);
                push.x *= 500.0f;
                push.y *= 500.0f;
                push.z *= 500.0f;
                sub_16C980(piece->body, &middle, &push);
                if (byte_7DE455 == 10)
                    sub_AE240(piece, 30.0f, 6);
                else
                    sub_AE240(piece, 15.0f, 2);
            }
        }
        break;
    default:
        for (i = 0; i < 2; i++) {
            int fx = i == 0 ? unk_4DB490[p->blast].fx[0] : unk_4DB490[p->blast].fx[1];

            if (fx != -1 && unk_4E0FA0[fx].shown)
                sub_FF8A0(0, fx, &p->unk01C);
        }
        break;
    }
    range = unk_4DB490[p->blast].shake;
    for (i = 0; i < g_numPlayers; i++) {
        Vec3 to;
        float square;

        to.x = p->unk01C.x;
        to.y = p->unk01C.y;
        to.z = p->unk01C.z;
        to.x -= g_players[i].unk0B4.x;
        to.y -= g_players[i].unk0B4.y;
        to.z -= g_players[i].unk0B4.z;
        square = (to.z * to.z + to.y * to.y) + to.x * to.x;

        if (square < range * range) {
            float part = square / (range * range);
            float near = 1.2f - part;

            playerSetShake(&g_players[i], near, 0.8f - part * 0.8f, 0.1f - part * 0.1f);
            g_players[i].unkFBC = 2.75f;
            g_players[i].unkFC0 = near > 0.9f ? 0.9f : near;
        }
    }
    if (unk_4DB490[p->blast].flags & 1) {
        sub_DC550(p);
        return 0;
    }
    sub_EDBE0(&p->unk01C, 0, p);
    sub_186480(&p->unk01C, unk_4DB490[p->blast].radius * unk_4DB490[p->blast].radius);
    return p;
}

Projectile *sub_EFBD0(int type, int a, Vec3 *pos, Vec3 *dir, Prop *b, Prop *c, float d, int e)
{
    return explode(type, a, pos, dir, b, c, d, e);
}

/* place of an angle in the sine table */
static __forceinline int sineIndex(float angle)
{
    return (int)((angle * 325.94931f) + 0.5f);
}

/* an explosion that lasts, each tick: it spreads for 1.25 seconds, and some types throw sparks round them in the first quarter of a second (guess) */
void sub_EFF90(Projectile *p)
{
    if ((p->flags & 0x800000) && p->time >= 0.0f) {
        p->flags &= ~0x800000;
        p = sub_EDD40(p);
        if (!p)
            return;
    }
    if (p->flags & 0x800000)
        return;
    if (p->time > 1.25f) {
        sub_DC550(p);
        return;
    }
    if (!(p->flags & 0x20000)) {
        Damage damage;

        sub_B91F0(&damage);
        damage.target = p->unk0A0;
        damage.weapon = p->unk10C;
        damage.attacker = p->unk0A0;
        if (!damage.attacker)
            damage.attacker = p->unk10C;
        damage.unk1C = p->blast;
        damage.unk0C = p->unk108;
        damage.unk10 = p->target;
        damage.type = 23;
        damage.unk14 = p->from;
        damage.position = &p->unk01C;
        damage.unk58 = unk_4DB490[p->blast].unk08;
        damage.unk54 = byte_7DE455 == 10 ? unk_4DB490[p->blast].radius : unk_4DB490[p->blast].radius * 0.7f;
        if (p->blast == 5) {
            damage.unk4C = 0.85f;
            damage.unk50 = 4.0f;
        }
        sub_BB850((int *)p->unk0FC, &damage, p->time);
    }
    if ((p->blast == 44 || p->blast == 45 || p->blast == 46) && p->time < 0.25f) {
        int count = (int)((1.0f - (p->time * 4.0f) * 0.5f) * dword_4E7944 * 6.0f);
        int room = p->unk0A0 ? p->unk0A0->roomNum : p->room;
        int kind = p->blast == 46 ? 2 : 1;
        int i;

        for (i = 0; i < count; i++) {
            float size = p->time * 4.0f + 1.0f;
            float pitch = randomFloat() * 3.1415927f;
            float yaw = randomFloat() * 6.2831855f;
            Vec3 v, at, rot, dir;
            float sine = dword_7A38A0[sineIndex(pitch) & 0x7FF];
            float wide = size * 0.3f;

            v.x = dword_7A38A0[sineIndex(yaw) & 0x7FF] * wide * sine;
            v.y = (size * 0.5f) * dword_7A38A0[(sineIndex(pitch) + 512) & 0x7FF];
            v.z = dword_7A38A0[(sineIndex(yaw) + 512) & 0x7FF] * wide * sine;
            at.x = p->unk01C.x + v.x;
            at.y = p->unk01C.y + v.y;
            at.z = p->unk01C.z + v.z;
            normalise(&v);
            rot.x = v.x * 1.5f;
            rot.y = v.y * 1.5f;
            rot.z = v.z * 1.5f;
            sub_345B60(kind, p->unk0A0, 0, &at, &rot);
            v.y *= 0.75f;
            dir.x = v.x * 6.0f;
            dir.y = v.y * 6.0f;
            dir.z = v.z * 6.0f;
            sub_345C60(&at, &dir, room, 2.0f, 2);
        }
    }
}

/* it is over: an explosion where it is */
static void sub_F0430(Projectile *p, Vec3 *pos)
{
    int kind = 6;

    if (p->type == 19) {
        kind = 4;
    } else if (p->type == 14) {
        kind = 8;
        sub_E0750(p, pos);
    }
    sub_EFBD0(kind, p->type, pos, HIT, FIELD(Prop *, p, 0x10C), 0, 0.0f, 1);
    sub_114AF0(p->type, 0, p->room, 0, pos, 0);
    if (byte_7DE455 == 10)
        sub_228B50((Prop *)p);
    sub_DC550(p);
}

/* a flare that rises, waits until somebody is near and then flies off (guess) */
void sub_F04B0(Projectile *p, Prop *unused)
{
    Vec3 step, from, normal;
    PropHits hits;
    Prop *hit;
    float time;
    int i;

    switch (STATE) {
    case 0:
        if (!(ABSF(p->unk088) < 0.01f))
            return;
        STATE = 1;
        p->time = 0.0f;
        break;
    case 1:
        if (!(p->time > 1.5f))
            return;
        STATE = 2;
        p->time = 0.0f;
        break;
    case 2:
        if (sub_A4B70(&p->unk01C, p->room, 5.0f, 0, 0))
            STATE++;
        p->time = 0.0f;
        break;
    case 3:
        p->prop->unk0B4 = p->surface.x * 14.0f;
        p->prop->unk0B8 = p->surface.y * 14.0f;
        p->prop->unk0BC = p->surface.z * 14.0f;
        p->prop->unk0E0 = 1440.0f;
        p->prop->unk0E4 = 0.0f;
        p->prop->unk0E8 = 540.0f;
        STATE++;
        break;
    case 4:
        time = (1.0f / dword_4E8CEC) * dword_4E794C;
        hits.count = 0;
        hits.stop = 0;
        from.x = p->prop->pos.x;
        from.y = p->prop->pos.y;
        from.z = p->prop->pos.z;
        step.x = p->prop->unk0B4 * time;
        step.y = p->prop->unk0B8 * time;
        step.z = p->prop->unk0BC * time;
        p->prop->unk0C0 += p->prop->unk0E0 * time;
        p->prop->unk0C8 += p->prop->unk0E8 * time;
        hit = sub_88C60(p->prop->roomNum, &p->prop->pos, &step, 0, &from, &normal, (int)&p->prop->roomNum, 0x2000070, 0, (int)&hits);
        if (hits.count > 0)
            sub_12A170(&hits, p->type, 0.0f, p->unk108);
        p->prop->pos.x += step.x;
        p->prop->pos.y += step.y;
        p->prop->pos.z += step.z;
        for (i = 0; i < dword_4E7944; i++) {
            p->prop->unk0B4 *= 0.97f;
            p->prop->unk0B8 *= 0.97f;
            p->prop->unk0BC *= 0.97f;
            p->prop->unk0E0 *= 0.97f;
            p->prop->unk0E4 *= 0.97f;
            p->prop->unk0E8 *= 0.97f;
        }
        p->prop->unk0B8 -= ((1.0f / dword_4E8CEC) * dword_4E794C) * 4.0f;
        if (p->time > 0.45f || hit) {
            if (p->sound >= 0) {
                sub_45460(p->sound);
                p->sound = 0;
            }
            sub_F0430(p, &from);
        }
        break;
    }
}

void sub_F3950(Projectile *p, Prop *who)
{
    if (p->type == 19 && p->sound >= 0) {
        sub_45460(p->sound);
        p->sound = -1;
    }
    if (who)
        sub_35CB80((unsigned char *)p, who);
    sub_F0430(p, &p->unk01C);
}

/* the first one near a place that can be shot goes off; the flares of type 18 only start */
void sub_F4920(Vec3 *pos, float radius, Prop *who)
{
    int i;
    int last = dword_737E3C[RANGE] + 1;

    for (i = dword_736678[RANGE]; i < last; i++) {
        Projectile *p = &g_projectiles[i];

        if (p->type != -1 && (dword_4DEB28[p->type].flags & 0x200)) {
            Vec3 d;

            d.x = pos->x - p->unk01C.x;
            d.y = pos->y - p->unk01C.y;
            d.z = pos->z - p->unk01C.z;
            if (d.x * d.x + d.y * d.y + d.z * d.z < radius * radius
                && !sub_88C60(p->room, &p->unk01C, &d, 0, 0, 0, 0, 0x2000070, 0, 0)) {
                if (p->type == 18) {
                    if (STATE < 3)
                        STATE = 3;
                } else {
                    sub_F3950(p, who);
                    return;
                }
            }
        }
    }
}

/* every one of type 0xF2B80 or 0xE1650: load its sounds */
void sub_F2B80(Projectile *p);
void sub_F4830(int type)
{
    int i;

    if (dword_4DEB28[type].unk30 == (void (*)())sub_E1650)
        for (i = 0; i < 4; i++)
            sub_45590(3286 + i);
    if (dword_4DEB28[type].unk34 == (void (*)())sub_F2B80) {
        sub_45590(3380);
        sub_45590(3381);
        sub_45590(3382);
        sub_45590(3383);
    }
}

/* all that fly at a character go off; returns how many */
int sub_F48B0(Chr *target)
{
    int i;
    int n = 0;
    int last = dword_737E3C[RANGE] + 1;

    for (i = dword_736678[RANGE]; i < last; i++) {
        Projectile *p = &g_projectiles[i];

        if (p->type == 16 && p->target && p->target == target) {
            sub_F0430(p, &p->unk01C);
            n++;
        }
    }
    return n;
}

/* 1: a comes first, or at the same place as b, on the way along dir */
static __forceinline int ahead(Vec3 *dir, Vec3 *a, Vec3 *b)
{
    Vec3 v;

    v.x = a->x - b->x;
    v.y = a->y - b->y;
    v.z = a->z - b->z;
    return dot(dir, &v) <= 0.0f;
}

/* the same for the wall of a projectile: here the original adds x and z first, then y */
static __forceinline int aheadOfWall(Vec3 *dir, Vec3 *a, Vec3 *wall)
{
    Vec3 v;

    v.x = a->x - wall->x;
    v.y = a->y - wall->y;
    v.z = a->z - wall->z;
    return (dir->x * v.x + dir->z * v.z) + dir->y * v.y <= 0.0f;
}

/* the model goes where it is, and the flags of who has fired it come back */
#define PUT_BACK() \
    if (p->unk108) \
        p->unk108->flags = saved; \
    if (p->prop) { \
        p->prop->roomNum = p->room; \
        p->prop->rooms[0] = p->room; \
    }

/* move by a step: what it hits, with the place, the direction of the surface and the panes on the way. The first time it also looks at
   the way from the muzzle or the eye to where it starts */
static Prop *sub_E97A0(Projectile *p, Vec3 *step, Vec3 *pos, Vec3 *normal, PropHits *hits)
{
    int saved = 0;
    Prop *hit = 0;
    Prop *wall;
    RayHit ray;
    Vec3 wayOrStart;    /* one variable for two things, as its place on the stack shows: the way from the muzzle or the eye to where it is, then where this step starts */
    int room, mask, bits;

    if (p->room == 213) {
        Vec3 from;

        from.x = FIELD(Vec3, p, 0x64).x * 2.0f + p->unk01C.x;
        from.y = FIELD(Vec3, p, 0x64).y * 2.0f + p->unk01C.y;
        from.z = FIELD(Vec3, p, 0x64).z * 2.0f + p->unk01C.z;
        room = sub_C3C50(&from, 1.5f, 1.5f);
        if (room > 0) {
            p->room = room;
        } else {
            S32(p, 0x128) = 0;
            return 0;
        }
    }
    if (p->unk108)
        saved = p->unk108->flags;
    if (S32(p, 0x14C)) {
        Prop *crew = 0;
        int crewFlags = 0;
        int sightMask, sightBits;       /* of the look from the muzzle or the eye */
        Vec3 from;

        room = 0;
        S32(p, 0x14C) = 0;
        if (p->unk100 == 1 && p->unk108) {
            from.x = p->unk108->player->unk0B4.x;
            from.y = p->unk108->player->unk0B4.y;
            from.z = p->unk108->player->unk0B4.z;
            room = p->unk108->player->unkF54;
        } else if (p->unk100 == 2 && p->unk108) {
            from.x = p->unk040.x;
            from.y = p->unk040.y;
            from.z = p->unk040.z;
            room = sub_C3C50(&from, 0.1f, 0.0f);
        } else if ((p->unk100 == 3 || p->unk100 == 4) && p->unk108) {
            Unit *unit = p->unk108->unit;

            if (p->unk108->flags & 0x80000000)
                return 0;
            if (unit->flags & 0x40)
                sub_B6140(p->unk108, unit->barrel, 0, &from, 0);
            else
                sub_242E60(p->unk108, &from);
            room = S32(unit, 0xB0);
            if (unit->unkD8) {
                crew = unit->unkD8;
                crewFlags = crew->flags;
                crew->flags = crewFlags & ~0x60;
            }
        } else if (p->unk100 == 6 || p->unk100 == 0) {
            room = p->room;
            from.x = p->unk01C.x;
            from.y = p->unk01C.y;
            from.z = p->unk01C.z;
        } else if (p->unk108) {
            Prop *owner = p->unk108;

            from.x = owner->pos.x;
            from.y = owner->pos.y;
            from.z = owner->pos.z;
            room = owner->roomNum;
        }
        wayOrStart.x = p->unk01C.x - from.x;
        wayOrStart.y = p->unk01C.y - from.y;
        wayOrStart.z = p->unk01C.z - from.z;
        if (p->unk108 && !(p->flags & 0x100))
            p->unk108->flags &= ~0x60;
        sightMask = 0x2000010;
        if (p->flags & 0x10)
            sightMask = 0x2010010;
        if (room > 0) {
            sightBits = 0;
            if (dword_739A90 == 1)
                sightBits = 32;
            hit = sub_88C60(room, &from, &wayOrStart, 0, pos, normal, (int)&p->room, sightMask, sightBits, (int)hits);
        }
        sub_E9690(p);
        if (crew)
            crew->flags = crewFlags;
        if (hit) {
            PUT_BACK();
            return hit;
        }
    }
    room = p->room;
    bits = 0;
    if (dword_739A90 == 1)
        bits = 32;
    wayOrStart.x = p->unk01C.x;
    wayOrStart.y = p->unk01C.y;
    wayOrStart.z = p->unk01C.z;
    mask = 0x2000012;
    if (p->flags & 0x10)
        mask = 0x2010012;
    if (room > 0) {
        hit = sub_88C60(room, &p->unk01C, step, 0, pos, normal, (int)&p->room, mask, bits, (int)hits);
        if (hit)
            rayHitGet(&ray);
    }
    wall = FIELD(Prop *, p, 0x128);
    if (wall) {
        Vec3 v;
        float along;

        v.x = FIELD(Vec3, p, 0x110).x - (step->x + p->unk01C.x);
        v.y = FIELD(Vec3, p, 0x110).y - (step->y + p->unk01C.y);
        v.z = FIELD(Vec3, p, 0x110).z - (step->z + p->unk01C.z);

        along = (step->x * v.x + step->z * v.z) + step->y * v.y;
        if (along <= 0.0f) {
            if (hit && aheadOfWall(step, pos, &FIELD(Vec3, p, 0x110))) {
                PUT_BACK();
                return hit;
            }
            rayHitSet(&FIELD(RayHit, p, 0x12C));
            pos->x = FIELD(Vec3, p, 0x110).x;
            pos->y = FIELD(Vec3, p, 0x110).y;
            pos->z = FIELD(Vec3, p, 0x110).z;
            if (normal) {
                normal->x = FIELD(Vec3, p, 0x11C).x;
                normal->y = FIELD(Vec3, p, 0x11C).y;
                normal->z = FIELD(Vec3, p, 0x11C).z;
            }
            if (p->unk108)
                p->unk108->flags = saved;
            return wall;
        }
    }
    if (room != p->room) {
        Vec3 from, n;
        Prop *newWall;
        Prop *other = sub_88C60(room, &wayOrStart, step, 0, &from, &n, (int)&p->room, -3, 0, 0);

        if (other) {
            if (hit && ahead(step, pos, &from)) {
                PUT_BACK();
                rayHitSet(&ray);
                return hit;
            }
            pos->x = from.x;
            pos->y = from.y;
            pos->z = from.z;
            if (normal) {
                normal->x = n.x;
                normal->y = n.y;
                normal->z = n.z;
            }
            return other;
        }
        sub_E9690(p);
        newWall = FIELD(Prop *, p, 0x128);
        if (newWall) {
            Vec3 v;
            float along;

            v.x = FIELD(Vec3, p, 0x110).x - (step->x + p->unk01C.x);
            v.y = FIELD(Vec3, p, 0x110).y - (step->y + p->unk01C.y);
            v.z = FIELD(Vec3, p, 0x110).z - (step->z + p->unk01C.z);

            along = (step->x * v.x + step->z * v.z) + step->y * v.y;
            if (along <= 0.0f) {
                if (hit && aheadOfWall(step, pos, &FIELD(Vec3, p, 0x110))) {
                    PUT_BACK();
                    return hit;
                }
                rayHitSet(&FIELD(RayHit, p, 0x12C));
                pos->x = FIELD(Vec3, p, 0x110).x;
                pos->y = FIELD(Vec3, p, 0x110).y;
                pos->z = FIELD(Vec3, p, 0x110).z;
                if (normal) {
                    normal->x = FIELD(Vec3, p, 0x11C).x;
                    normal->y = FIELD(Vec3, p, 0x11C).y;
                    normal->z = FIELD(Vec3, p, 0x11C).z;
                }
                PUT_BACK();
                return newWall;
            }
        }
    }
    PUT_BACK();
    return hit;
}

/* a flame (types 21 and 22): burns characters, 21 also sets others off */
void sub_F5920(Projectile *p)
{
    Vec3 step, at, dir, normal;
    float speed, scale;
    Damage damage;
    PropHits hits;
    Prop *hit;

    scale = (1.0f / dword_4E8CEC) * p->unk088 * dword_4E794C;
    step.x = scale * FIELD(Vec3, p, 0x64).x;
    step.y = scale * FIELD(Vec3, p, 0x64).y;
    step.z = scale * FIELD(Vec3, p, 0x64).z;
    if (!dword_4E7944)
        return;
    if (p->time >= 0.75f || (p->time >= 0.65f && p->target && p->target->index >= g_numPlayers)) {
        sub_DC550(p);
        return;
    }
    p->unk0F4 += scale * scale;
    if (FIELD(Prop *, p, 0x10C) && FIELD(Prop *, p, 0x10C)->kind == 8) {
        step.x += FIELD(Prop *, p, 0x10C)->velocity.x;
        step.y += FIELD(Prop *, p, 0x10C)->velocity.y;
        step.z += FIELD(Prop *, p, 0x10C)->velocity.z;
    }
    if (p->type == 21) {
        if (sub_24A150())
            sub_24C510(&p->unk01C, &step);
        if (dword_79094C == 1)
            sub_36C760(&p->unk01C, &step);
    }
    hits.count = 0;
    hits.stop = 0;
    hit = sub_E97A0(p, &step, &at, &normal, &hits);
    if (hits.count <= 0) {
    if (!hit) {
        p->unk01C.x += step.x;
        p->unk01C.y += step.y;
        p->unk01C.z += step.z;
        if (p->type == 21)
            sub_186480(&p->unk01C, 1.0f);
        return;
    } else {
        if (hit->kind == 8) {
            if (hit->modelNum != 1514) {
                Chr *chr = hit->chr;

                int same = 0;

                if (p->type == 21) {
                    if (p->target && chr->team == p->target->team)
                        same = 1;
                    if (!(g_gameFlags & 1) || (g_gameFlags & 8) || !same)
                        sub_1252C0(&chr->fx, 1.0f, FIELD(Prop *, p, 0x10C));
                } else if (p->type == 22) {
                    sub_11D920(&chr->fx);
                    chr->unk08C = 0;
                    if (chr->index >= g_numPlayers) {
                        sub_B91F0(&damage);
                        shotDefFromShooter(&damage, (int *)p);
                        sub_160020(chr->prop, 0, &damage);
                    }
                }
                goto done;
            }
        } else if (sub_DD170()) {
            sub_114AF0(p->type, 0, p->room, hit, &at, &normal);
        }
        {
            float inv;

            speed = sqrtf((FIELD(Vec3, p, 0x64).x * FIELD(Vec3, p, 0x64).x)
                          + (FIELD(Vec3, p, 0x64).y * FIELD(Vec3, p, 0x64).y)
                          + (FIELD(Vec3, p, 0x64).z * FIELD(Vec3, p, 0x64).z));
            inv = 1.0f / speed;
            dir.x = inv * FIELD(Vec3, p, 0x64).x;
            dir.y = inv * FIELD(Vec3, p, 0x64).y;
            dir.z = inv * FIELD(Vec3, p, 0x64).z;
        }
        sub_B91F0(&damage);
        shotDefFromShooter(&damage, (int *)p);
        damage.position = &at;
        damage.unk2C = &normal;
        damage.target = hit;
        damage.direction = &dir;
        damage.unk34 = speed;
        sub_BD0F0(&damage);
    }
    } else {
        at.x = hits.hit[0].pos.x;
        at.y = hits.hit[0].pos.y;
        at.z = hits.hit[0].pos.z;
        sub_DCEF0(p, &hits);
    }
done:
    if (p->type == 21)
        sub_F4920(&at, 0.3f, p->target ? p->target->prop : 0);
    sub_DC550(p);
}

#define SWAP_COLOUR(c) (((((c) << 16) | ((c) & 0xFF00)) << 8) | ((((c) & 0xFF0000) | ((c) >> 16)) >> 8))

/* the mark a shot leaves on something, a third of a second apart when there are many views */
static void sub_DFE50(Prop *target, int type, int kind, Vec3 *pos, Vec3 *normal)
{
    RayHit ray;

    if (target) {
        rayHitGet(&ray);
        if (ray.material >= 0 && !(ray.materialFlags & 0x1000000) && (sub_1CDAE0() <= 2 || dword_7390E4 < dword_7DE318 - 6)) {
            dword_7390E4 = dword_7DE318;
            sub_114AF0(type, kind, target->roomNum, target, pos, normal);
        }
    }
}

/* dust and splinters in the colour of the surface */
static __forceinline int hitTexture(void)
{
    RayHit ray;

    rayHitGet(&ray);
    return ray.tex;
}

static void sub_DFD00(int type, Vec3 *pos, Vec3 *normal, Prop *who)
{
    Vec3 v;
    int tex;

    tex = hitTexture();
    if (tex != -1 && !(dword_4DEB28[type].flags & 0x40000)) {
        if (type == 6 || type == 7 || (who && who->player && dword_73986C < dword_7DE318 - 20 && sub_1CDAE0() == 1)) {
            unsigned int abgr = sub_DCFB0();
            unsigned int colour = SWAP_COLOUR(abgr | 0x7F000000);

            v.x = normal->x * 4.0f;
            v.y = normal->y * 4.0f;
            v.z = normal->z * 4.0f;
            if (dword_4DEB28[type].unk18 == 2)
                sub_108250(0, 4, tex, 1, pos, &v, dword_4DEB28[type].colour, colour);
            sub_108250(0, 2, tex, 1, pos, &v, colour, colour);
            sub_108250(0, 3, -1, 1, pos, &v, 127, 127);
            dword_73986C = dword_7DE318;
        }
    }
}

/* what is seen where a shot hits: by the material, or for a character blood and sparks. dir: the way it goes on */
void sub_E9FE0(Projectile *p, int type, Prop *hit, Vec3 *pos, Vec3 *normal, Vec3 *dir, Prop *who)
{
    Vec3 v;
    RayHit ray;

    if (!hit)
        return;
    if (hit->kind == 8) {
        Chr *chr = hit->chr;

        if (sub_124C70((char *)chr))
            return;
        if (p && type != -1 && !(dword_4DEB28[type].flags & 2)) {
            if (sub_345780(chr)) {
                sub_345B60(0, hit, 0, pos, normal);
                if (sub_3457E0(chr) && (!(dword_4DEB28[type].flags & 0x8000000) || dword_739A8C < dword_7DE318 - 8)) {
                    dword_739A8C = dword_7DE318;
                    v.x = FIELD(Vec3, p, 0x64).x * 2.5f;
                    v.y = FIELD(Vec3, p, 0x64).y * 2.5f;
                    v.z = FIELD(Vec3, p, 0x64).z * 2.5f;
                    if (!sub_345C60(pos, &v, p->room, 1.0f, 0)) {
                        float along;

                        along = (randomFloat() - 0.5f) * FIELD(Vec3, p, 0x64).x * 0.7f;
                        v.x = ((randomFloat() - 0.5f) * 0.3f + along) * 2.0f;
                        v.y = -1.0f;
                        along = (randomFloat() - 0.5f) * FIELD(Vec3, p, 0x64).z * 0.7f;
                        v.z = ((randomFloat() - 0.5f) * 0.3f + along) * 2.0f;
                        v.x *= 3.0f;
                        v.y *= 3.0f;
                        v.z *= 3.0f;
                        sub_345C60(pos, &v, p->room, 1.0f, 2);
                    }
                }
            } else if (sub_D6DD0(FIELD(short, chr, 0x48))) {
                sub_FF550(0, pos, normal);
            }
        }
        if (type != -1 && !(dword_4DEB28[type].flags & 2))
            sub_113070(hit, pos, normal);
        if (!hit->player) {
            if (type != -1 && !(dword_4DEB28[type].flags & 0x40000) && dword_73986C < dword_7DE318 - 20) {
                v.x = normal->x * 0.25f;
                v.y = normal->y * 0.25f;
                v.z = normal->z * 0.25f;
                sub_108250(0, 5, -1, 1, pos, &v, 0x4040407F, 127);
                dword_73986C = dword_7DE318;
            }
            sub_104BD0(0, 45, 0, pos, 0);
        }
        return;
    }
    rayHitGet(&ray);
    if (ray.material < 0 || (ray.materialFlags & 0x2000000))
        return;
    switch (ray.material) {
    case 2:
    case 3:
    case 10:
    case 13:
        break;
    case 1:
    case 7:
    case 19:
        v.x = normal->x * -1.0f;
        v.y = normal->y * -1.0f;
        v.z = normal->z * -1.0f;
        sub_128580(hit, pos, &v, 0.0f);
        break;
    case 4:
        sub_DFE50(hit, type, 2, pos, normal);
        sub_DFD00(type, pos, normal, who);
        break;
    case 5:
        sub_DFE50(hit, type, 1, pos, normal);
        sub_FF550(0, pos, dir);
        break;
    case 6:
        sub_DFE50(hit, type, 1, pos, normal);
        break;
    case 9:
        sub_DFE50(hit, type, 3, pos, normal);
        sub_100260(0, 124, 0, pos, normal, pos->y);
        sub_FF550(0, pos, dir);
        break;
    case 11:
        if (dword_7394BC < dword_7DE318 - 3) {
            dword_7394BC = dword_7DE318;
            sub_111AE0(0, &unk_7397E8, 0, pos, normal);
        }
        sub_DFE50(hit, type, 0, pos, normal);
        sub_DFD00(type, pos, normal, who);
        break;
    case 12:
        if (dword_7394BC < dword_7DE318 - 3) {
            dword_7394BC = dword_7DE318;
            sub_111AE0(0, &unk_7397E8, 0, pos, normal);
        }
        sub_DFE50(hit, type, 0, pos, normal);
        sub_DFD00(type, pos, normal, who);
        break;
    case 14:
        sub_DFE50(hit, type, 0, pos, normal);
        sub_DFD00(type, pos, normal, who);
        break;
    case 15:
        sub_DFE50(hit, type, 0, pos, normal);
        sub_FF550(0, pos, dir);
        break;
    case 20:
        sub_DFE50(hit, type, 4, pos, normal);
        break;
    case 21:
        sub_DFE50(hit, type, 0, pos, normal);
        if (sub_187DF0(type))
            sub_188560(2, pos, normal);
        break;
    case 22:
        sub_DFE50(hit, type, 2, pos, normal);
        sub_111AE0(0, &unk_7374E0, 0, pos, normal);
        if (dword_4DEB28[type].flags & 2)
            sub_10EB70(50.0f);
        break;
    case 23:
        sub_DFE50(hit, type, 0, pos, normal);
        if (sub_187DF0(type))
            sub_188560(1, pos, normal);
        break;
    case 24:
        sub_DFE50(hit, type, 0, pos, normal);
        if (sub_187DF0(type))
            sub_188560(3, pos, normal);
        break;
    default: {
        int kind = 0;

        sub_DFE50(hit, type, 0, pos, normal);
        sub_DFD00(type, pos, normal, who);
        switch (type) {
        case 27:
        case 46:
            kind = 46;
            break;
        case 30:
        case 45:
            kind = 47;
            break;
        case 28:
            kind = 48;
            break;
        case 7:
        case 24:
        case 29:
        case 52:
            kind = 49;
            break;
        case 31:
            kind = 50;
            break;
        case 40:
            sub_FF7C0(pos, dir);
            sub_FFC50(0, pos);
            break;
        case 3:
        case 4:
        case 5:
        case 6:
            sub_FF550(0, pos, dir);
            break;
        }
        if (kind) {
            sub_100AA0(0, kind, sub_1CDAE0() != 1 ? 0x80000 : 0, pos, dir, 0.0f);
            sub_FFC50(0, pos);
        }
        break;
    }
    }
}

/* a thing that flies straight on and turns about its way: an explosion of sparks when it hits something or its time is over */
void sub_F61E0(Projectile *p)
{
    Vec3 at, step, normal, dir;
    float speed;
    PropHits hits;
    Prop *hit;

    if (!dword_4E7944)
        return;
    step.x = FIELD(Vec3, p, 0x64).x * dword_4E794C;
    step.y = FIELD(Vec3, p, 0x64).y * dword_4E794C;
    step.z = FIELD(Vec3, p, 0x64).z * dword_4E794C;
    hits.count = 0;
    hits.stop = 0;
    hit = sub_E97A0(p, &step, &at, &normal, &hits);
    if (hits.count > 0)
        sub_DCEF0(p, &hits);
    speed = sqrtf((FIELD(Vec3, p, 0x64).x * FIELD(Vec3, p, 0x64).x) + (FIELD(Vec3, p, 0x64).y * FIELD(Vec3, p, 0x64).y) + (FIELD(Vec3, p, 0x64).z * FIELD(Vec3, p, 0x64).z));
    dir.x = FIELD(Vec3, p, 0x64).x * (1.0f / speed);
    dir.y = FIELD(Vec3, p, 0x64).y * (1.0f / speed);
    dir.z = FIELD(Vec3, p, 0x64).z * (1.0f / speed);
    if (hit) {
        Vec3 away;
        Damage damage;
        float along = ((normal.z * dir.z) + (normal.y * dir.y) + (normal.x * dir.x));
        float x, y, z;

        {
            Vec3 t;

            t.x = (along * 2.0f) * normal.x;
            t.y = (along * 2.0f) * normal.y;
            t.z = (along * 2.0f) * normal.z;
            away.x = dir.x - t.x;
            away.y = dir.y - t.y;
            away.z = dir.z - t.z;
        }
        x = at.x - p->unk01C.x;
        y = at.y - p->unk01C.y;
        z = at.z - p->unk01C.z;
        p->unk0F4 += z * z + y * y + x * x;
        sub_E9FE0(p, p->type, hit, &at, &normal, &away, p->unk108);
        sub_E94E0(p, hit->kind, &at, 6.0f);
        sub_B91F0(&damage);
        shotDefFromShooter(&damage, (int *)p);
        damage.position = &at;
        damage.target = hit;
        damage.unk2C = &normal;
        damage.direction = &dir;
        damage.unk34 = speed;
        sub_BD0F0(&damage);
        sub_F4920(&at, 0.4f, p->target ? p->target->prop : 0);
        sub_111AE0(0, &unk_735FC8, 0, &at, &normal);
        sub_DC550(p);
        return;
    }
    p->unk01C.x = (p->unk01C.x + step.x);
    p->unk01C.y = (p->unk01C.y + step.y);
    p->unk01C.z = (p->unk01C.z + step.z);
    p->pos.x = p->pos.x + step.x;
    p->pos.y = p->pos.y + step.y;
    p->pos.z = p->pos.z + step.z;
    p->unk0F4 += step.z * step.z + step.y * step.y + step.x * step.x;
    if (p->time >= F32(p, 0x17C)) {
        sub_111AE0(0, &unk_735FC8, 0, &p->unk01C, &dir);
        sub_DC550(p);
        return;
    }
    if (p->prop) {
        Mtx turn;

        p->prop->pos.x = p->unk01C.x;
        p->prop->pos.y = p->unk01C.y;
        p->prop->pos.z = p->unk01C.z;
        p->prop->unk0CC = mathWrap(p->prop->unk0D0 * dword_4E794C + p->prop->unk0CC, 0.0f, 360.0f);
        sub_152B50(&FIELD(Mtx, p->prop, 0x274), &dir);
        sub_153440(&turn, p->prop->unk0CC);
        sub_153650(&FIELD(Mtx, p->prop, 0x274), &turn);
    }
}

/* what lies on the way along a step, first from the eye or the muzzle to where it is. It is not moved */
static Prop *sub_DCB80(Projectile *p, Vec3 *step, Vec3 *pos, Vec3 *normal, PropHits *hits)
{
    int saved = 0;
    Prop *hit = 0;
    int bits = 0;
    int first = p->room;
    int now = first;
    int mask;
    Vec3 from, at, d;

    if (p->unk108)
        saved = p->unk108->flags;
    at.x = p->unk01C.x;
    at.y = p->unk01C.y;
    at.z = p->unk01C.z;
    if (p->type == 20)
        at.y -= 0.07f;
    if ((damageTypeGetFlags(p->type) & 0x200) || (damageTypeGetFlags(p->type) & 0x1000))
        bits = 4;
    else if (dword_739A90 == 1)
        bits = 32;
    if ((S32(p, 0x14C) || (p->flags & 0x20)) && p->unk108) {
        Prop *crew = 0;
        int crewFlags = 0;
        int start;

        S32(p, 0x14C) = 0;
        if (p->unk100 == 1) {
            from.x = p->unk108->player->unk0B4.x;
            from.y = p->unk108->player->unk0B4.y;
            from.z = p->unk108->player->unk0B4.z;
            start = p->unk108->player->unkF54;
        } else if (p->unk100 == 2) {
            from.x = p->unk040.x;
            from.y = p->unk040.y;
            from.z = p->unk040.z;
            start = sub_C3C50(&from, 0.1f, 0.0f);
        } else if (p->unk100 == 3 || p->unk100 == 4) {
            Unit *unit;

            sub_242E60(p->unk108, &from);
            unit = p->unk108->unit;
            start = unit->room;
            crew = FIELD(Prop *, unit, 0x68);
            if (crew) {
                crewFlags = crew->flags;
                crew->flags = crewFlags & ~0x60;
            }
        } else if (p->unk100 == 6) {
            from.x = p->unk01C.x;
            from.y = p->unk01C.y;
            from.z = p->unk01C.z;
            start = first;
        } else {
            from.x = p->unk108->pos.x;
            from.y = p->unk108->pos.y;
            from.z = p->unk108->pos.z;
            start = p->unk108->roomNum;
        }
        d.x = at.x - from.x;
        d.y = at.y - from.y;
        d.z = at.z - from.z;
        p->unk108->flags &= ~0x60;
        mask = 0x2000010;
        if (p->flags & 0x10)
            mask = 0x2010010;
        if (start > 0) {
            hit = sub_88C60(start, &from, &d, 0, pos, normal, (int)&now, mask, bits, (int)hits);
            if (!(p->flags & 0x20))
                p->room = now;
        }
        if (crew)
            crew->flags = crewFlags;
        if (p->prop) {
            p->prop->roomNum = p->room;
            p->prop->rooms[0] = p->room;
        }
        if (hit) {
            p->unk108->flags = saved;
            return hit;
        }
    }
    mask = 0x2000010;
    if (p->flags & 0x10)
        mask = 0x2010010;
    if (now > 0) {
        hit = sub_88C60(now, &at, step, 0, pos, normal, (int)&now, mask, bits, (int)hits);
        if (!(p->flags & 0x20))
            p->room = now;
    }
    PUT_BACK();
    return hit;
}

/* 1: a laser (type 47) of a player who looks at a character */
static int sub_E3680(Projectile *p)
{
    if (p->type == 47 && p->target && p->unk100 == 1 && !sub_64D10() && S32(&g_players[p->target->index], 0x14F8) == 17)
        return 1;
    return 0;
}

/* a beam: where it ends, in 0x1A0, and what it does there */
static void sub_F5D30(Projectile *p)
{
    Vec3 normal, step;
    PropHits hits;
    Prop *hit;

    step.x = p->surface.x * 320.0f;
    step.y = p->surface.y * 320.0f;
    step.z = p->surface.z * 320.0f;
    hits.count = 0;
    hits.stop = 0;
    hit = sub_DCB80(p, &step, &FIELD(Vec3, p, 0x1A0), &normal, &hits);
    if (hits.count > 0)
        sub_DCEF0(p, &hits);
    if (p->type == 47 && hit && p->target && p->unk100 == 1) {
        Player *player = &g_players[p->target->index];
        Prop *aim = FIELD(Prop *, player, 0xF84);

        if (sub_E3680(p) && aim && hit != aim && aim->kind == 8) {
            FIELD(Vec3, p, 0x1A0).x = FIELD(Vec3, player, 0xF88).x;
            FIELD(Vec3, p, 0x1A0).y = FIELD(Vec3, player, 0xF88).y;
            FIELD(Vec3, p, 0x1A0).z = FIELD(Vec3, player, 0xF88).z;
            normal.x = FIELD(Vec3, player, 0xF94).x;
            normal.y = FIELD(Vec3, player, 0xF94).y;
            hit = aim;
            normal.z = FIELD(Vec3, player, 0xF94).z;
        }
    }
    if (hit) {
        Damage damage;

        if (hit->kind == 8) {
            sub_DC5D0(p);
            sub_46AB0(3503, 40.0f, dword_7E71F0, &FIELD(Vec3, p, 0x1A0));
        }
        if (!sub_E3680(p) || hit->kind == 8)
            sub_E9FE0(p, p->type, hit, &FIELD(Vec3, p, 0x1A0), &normal, &normal, p->unk108);
        if (p->type == 47 && p->unk100 == 1 && p->target && p->target->prop && p->target->prop->player && p->target->prop->player->controller >= 0)
            overlayAddFlash(p->target->prop->player->controller, &FIELD(Vec3, p, 0x1A0), &normal);
        sub_B91F0(&damage);
        shotDefFromShooter(&damage, (int *)p);
        damage.target = hit;
        damage.position = &FIELD(Vec3, p, 0x1A0);
        damage.unk2C = &normal;
        damage.direction = &p->surface;
        damage.unk34 = 0.0f;
        sub_BD0F0(&damage);
        sub_F4920(&FIELD(Vec3, p, 0x1A0), 0.3f, p->target ? p->target->prop : 0);
    } else {
        FIELD(Vec3, p, 0x1A0).x = p->unk01C.x + step.x;
        FIELD(Vec3, p, 0x1A0).y = p->unk01C.y + step.y;
        FIELD(Vec3, p, 0x1A0).z = p->unk01C.z + step.z;
    }
}

static __forceinline int randomBelow(int n)
{
    int i = 0;

    if (n)
        i = syncRand() % n;
    return i;
}

/* a beam is there for one tick: it is drawn as some lightning */
void sub_F5FF0(Projectile *p)
{
    if (S32(p, 0x14C)) {
        int colour = p->type == 47 ? 0x7F3C14 : 0x143C7F;
        int bright = colour | 0x9F000000;
        int dim = colour | 0x1A000000;
        int middle = colour | 0x4F000000;
        float x, y, z;

        sub_F5D30(p);
        x = FIELD(Vec3, p, 0x1A0).x - p->unk01C.x;
        y = FIELD(Vec3, p, 0x1A0).y - p->unk01C.y;
        z = FIELD(Vec3, p, 0x1A0).z - p->unk01C.z;
        p->unk0F4 = z * z + y * y + x * x;
        if (sub_E0F00(p)) {
            int count = (int)(p->unk1FC * 3.0f + 2.0f);

            sub_104F30(0, 0, &FIELD(Vec3, p, 0x28), &FIELD(Vec3, p, 0x1A0), bright, dim, count + randomBelow(5 - count), 1 << dword_7B0CC0->num);
            sub_104F30(0, 0, &p->pos, &FIELD(Vec3, p, 0x1A0), bright, middle, 2, ~(1 << dword_7B0CC0->num) & 0xFFFF);
        } else {
            int count = (int)(p->unk1FC * 3.0f + 2.0f);

            sub_104F30(0, 0, &FIELD(Vec3, p, 0x28), &FIELD(Vec3, p, 0x1A0), bright, middle, count + randomBelow(5 - count), 0xFFFF);
        }
    } else {
        sub_DC550(p);
    }
}

/* a rocket or the like that flies straight on: an explosion of kind 10 when it hits something */
void sub_F6600(Projectile *p)
{
    Vec3 at, dir, step, normal, away;
    float speed;
    PropHits hits;
    Prop *hit;

    if (!dword_4E7944)
        return;
    speed = sqrtf((FIELD(Vec3, p, 0x64).x * FIELD(Vec3, p, 0x64).x) + (FIELD(Vec3, p, 0x64).y * FIELD(Vec3, p, 0x64).y) + (FIELD(Vec3, p, 0x64).z * FIELD(Vec3, p, 0x64).z));
    dir.x = (1.0f / speed) * FIELD(Vec3, p, 0x64).x;
    dir.y = (1.0f / speed) * FIELD(Vec3, p, 0x64).y;
    dir.z = (1.0f / speed) * FIELD(Vec3, p, 0x64).z;
    speed = ((1.0f / dword_4E8CEC) * p->unk088) * dword_4E794C;
    step.x = dir.x * speed;
    step.y = dir.y * speed;
    step.z = dir.z * speed;
    hits.count = 0;
    hits.stop = 0;
    hit = sub_E97A0(p, &step, &at, &normal, &hits);
    if (hits.count > 0)
        sub_DCEF0(p, &hits);
    if (hit) {
        Damage damage;
        float along = ((normal.z * dir.z) + (normal.y * dir.y) + (normal.x * dir.x));
        float x, y, z;

        {
            Vec3 t;

            t.x = (along * 2.0f) * normal.x;
            t.y = (along * 2.0f) * normal.y;
            t.z = (along * 2.0f) * normal.z;
            away.x = dir.x - t.x;
            away.y = dir.y - t.y;
            away.z = dir.z - t.z;
        }
        x = at.x - p->unk01C.x;
        y = at.y - p->unk01C.y;
        z = at.z - p->unk01C.z;
        p->unk0F4 += z * z + y * y + x * x;
        sub_B91F0(&damage);
        shotDefFromShooter(&damage, (int *)p);
        damage.position = &at;
        damage.target = hit;
        damage.unk2C = &normal;
        damage.direction = &dir;
        damage.unk34 = speed;
        sub_BD0F0(&damage);
        sub_E9FE0(p, p->type, hit, &at, &normal, &away, p->unk108);
        sub_E94E0(p, hit->kind, &at, 6.0f);
        sub_EFBD0(10, p->type, &p->unk01C, 0, FIELD(Prop *, p, 0x10C), 0, 0.0f, 1);
        sub_F4920(&at, 0.4f, p->target ? p->target->prop : 0);
        sub_DC550(p);
        return;
    }
    p->unk01C.x = (p->unk01C.x + step.x);
    p->unk01C.y = (p->unk01C.y + step.y);
    p->unk01C.z = (p->unk01C.z + step.z);
    p->pos.x = p->pos.x + step.x;
    p->pos.y = p->pos.y + step.y;
    p->pos.z = p->pos.z + step.z;
    p->unk0F4 += speed * speed;
    if (p->prop) {
        Mtx turn;
        float angle;

        p->prop->pos.x = p->unk01C.x;
        p->prop->pos.y = p->unk01C.y;
        p->prop->pos.z = p->unk01C.z;
        angle = dword_4E794C * p->prop->unk0D0 + p->prop->unk0CC;
        p->prop->unk0CC = angle - (float)floor(angle * 0.0027777778f) * 360.0f;
        sub_152B50(&FIELD(Mtx, p->prop, 0x274), &dir);
        sub_153440(&turn, p->prop->unk0CC);
        sub_153650(&FIELD(Mtx, p->prop, 0x274), &turn);
    }
}

#define ALONG (&FIELD(Vec3, p, 0x64))       /* the way it flies, a length for one tick (guess) */
#define SIDE (&p->side)       /* two directions across it, sub_E0F30 */
#define UP (&p->up)

static __forceinline void cross(Vec3 *out, Vec3 *a, Vec3 *b)
{
    out->x = b->z * a->y - b->y * a->z;
    out->y = b->x * a->z - b->z * a->x;
    out->z = b->y * a->x - b->x * a->y;
}

static __forceinline void unit(Vec3 *out, Vec3 *v)
{
    float z = v->z, y = v->y, x = v->x;
    float inv = 1.0f / ((float)sqrt(x * x + y * y + z * z));

    out->x = inv * v->x;
    out->y = inv * v->y;
    out->z = inv * v->z;
}

/* two directions across the way it flies */
static void sub_E0F30(Projectile *p)
{
    Vec3 dir;

    unit(&dir, ALONG);
    if (ABSF(dir.y) > 0.70710677f)
        cross(SIDE, &dir, &unk_4DEB1C);
    else
        cross(SIDE, &dir, &unk_4DEB10);
    UP->x = (SIDE->y * dir.z) - (dir.y * SIDE->z);
    UP->y = (dir.x * SIDE->z) - (SIDE->x * dir.z);
    UP->z = (SIDE->x * dir.y) - (SIDE->y * dir.x);
}

/* one that winds its way to its goal: how far and how fast it sways */
void sub_E2F90(Projectile *p)
{
    float part = syncRand() * 2.3283064e-10f;
    float sway;

    sub_E0F30(p);
    sway = (syncRand() * 2.3283064e-10f + 1.0f) * 0.5f;
    F32(p, 0x208) = ((syncRand() & 1) ? 1 : -1) * sway;
    F32(p, 0x20C) = randomFloat() * F32(p, 0x208) * -2.0f;
    F32(p, 0x210) = part * 1.8f + 0.2f;
    F32(p, 0x214) = (1.0f - part) * 2.52f + 0.2f;
    F32(p, 0x218) = randomFloat() * 6.2831855f;
    FIELD(Vec3, p, 0x21C).x = ALONG->x;
    FIELD(Vec3, p, 0x21C).y = ALONG->y;
    FIELD(Vec3, p, 0x21C).z = ALONG->z;
    F32(p, 0x228) = p->unk088;
    p->unk09C = 2.0f;
    if (p->target && p->target->index > g_numPlayers) {
        FIELD(Vec3, p, 0x1A0).x = FIELD(Vec3, p->target, 0xB88).x;
        FIELD(Vec3, p, 0x1A0).y = FIELD(Vec3, p->target, 0xB88).y;
        FIELD(Vec3, p, 0x1A0).z = FIELD(Vec3, p->target, 0xB88).z;
        p->blast = 0;
    } else {
        if (p->goal && !(p->goal->flags & 0x80000000)) {
            FIELD(Vec3, p, 0x1A0).x = FIELD(Vec3, p->goal, 0x1A8).x + p->goal->pos.x;
            FIELD(Vec3, p, 0x1A0).y = FIELD(Vec3, p->goal, 0x1A8).y + p->goal->pos.y;
            FIELD(Vec3, p, 0x1A0).z = FIELD(Vec3, p->goal, 0x1A8).z + p->goal->pos.z;
        }
        p->blast = 0;
    }
}

/* a flash that grows with its time: a square of four parts of one texture */
void sub_E8740(Projectile *p)
{
    Vec3 a, b, c;
    int texture;

    if (p->unk0F8 < 0.0f) {
        texture = texGetId(955);
        sub_1ED50(texture);
        sub_19D70(2);
        sub_19650(2);
        b.x = (p->time * -32.0f) * SIDE->x + p->unk01C.x;
        b.y = (p->time * -32.0f) * SIDE->y + p->unk01C.y;
        b.z = (p->time * -32.0f) * SIDE->z + p->unk01C.z;
        a.x = (p->time * 32.0f) * UP->x + b.x;
        a.y = (p->time * 32.0f) * UP->y + b.y;
        a.z = (p->time * 32.0f) * UP->z + b.z;
        c.x = (p->time * 32.0f) * UP->x + p->unk01C.x;
        c.y = (p->time * 32.0f) * UP->y + p->unk01C.y;
        c.z = (p->time * 32.0f) * UP->z + p->unk01C.z;
        sub_1F0F0(texture, &a, &b, &c, &p->unk01C, 0x7F7F0000, 0x7F7F0000, 0x7F7F0000, 0x7F7F0000, 1.0f, 0.0f, 0.0f, 1.0f);
        b.x += (p->time * 64.0f) * SIDE->x;
        b.y += (p->time * 64.0f) * SIDE->y;
        b.z += (p->time * 64.0f) * SIDE->z;
        a.x += (p->time * 64.0f) * SIDE->x;
        a.y += (p->time * 64.0f) * SIDE->y;
        a.z += (p->time * 64.0f) * SIDE->z;
        sub_1F0F0(texture, &a, &b, &c, &p->unk01C, 0x7F7F0000, 0x7F7F0000, 0x7F7F0000, 0x7F7F0000, 1.0f, 0.0f, 0.0f, 1.0f);
        a.x += (p->time * -64.0f) * UP->x;
        a.y += (p->time * -64.0f) * UP->y;
        a.z += (p->time * -64.0f) * UP->z;
        c.x += (p->time * -64.0f) * UP->x;
        c.y += (p->time * -64.0f) * UP->y;
        c.z += (p->time * -64.0f) * UP->z;
        sub_1F0F0(texture, &a, &b, &c, &p->unk01C, 0x7F7F0000, 0x7F7F0000, 0x7F7F0000, 0x7F7F0000, 1.0f, 0.0f, 0.0f, 1.0f);
        b.x += (p->time * -64.0f) * SIDE->x;
        b.y += (p->time * -64.0f) * SIDE->y;
        b.z += (p->time * -64.0f) * SIDE->z;
        a.x += (p->time * -64.0f) * SIDE->x;
        a.y += (p->time * -64.0f) * SIDE->y;
        a.z += (p->time * -64.0f) * SIDE->z;
        sub_1F0F0(texture, &a, &b, &c, &p->unk01C, 0x7F7F0000, 0x7F7F0000, 0x7F7F0000, 0x7F7F0000, 1.0f, 0.0f, 0.0f, 1.0f);
    }
}

typedef struct {            /* Projectile.trail made by sub_ECAC0: the last places, round and round */
    Vec3  at[30];
    int   start;            /* 168 tick */
    int   next;             /* 16C */
    int   max;              /* 170 half a second */
    int   full;             /* 174 1: all of them are filled */
    float unk178;
    int   unk17C;
    Emitter *smoke[2];      /* 180 */
} SmokeTrail;
ASSERT_SIZE(SmokeTrail, 0x188);

void sub_ECAC0(Projectile *p)
{
    SmokeTrail *trail = (SmokeTrail *)heapAlloc(sizeof(SmokeTrail), 1, p, (void (*)())projectileTrailFreed);
    int n;

    p->trail = (char *)trail;
    trail->unk178 = 0.0f;
    trail->unk17C = 0;
    trail->next = 0;
    trail->max = (int)(dword_4E8CEC * 0.5f);
    trail->full = 0;
    trail->start = dword_7DE318;
    emitterHandleInit(&trail->smoke[0]);
    emitterHandleInit(&trail->smoke[1]);
    n = sub_378400((void (*)(void))sub_E7BF0, 85);
    sub_1D5E70((int *)&trail->smoke[0], &p->unk01C, &p[n] - g_projectiles, 0.7f);
    F32(p, 0x1DC) = (float)atan2(ALONG->x, ALONG->z);
}

#define SINE_INDEX(angle) ((int)((angle) * 325.94931f + 0.5f))
#define SINE(angle) (dword_7A38A0[SINE_INDEX(angle) & 0x7FF])
#define COSINE(angle) (dword_7A38A0[(SINE_INDEX(angle) + 512) & 0x7FF])
void  sub_873F0(int room, Vec3 *lo, Vec3 *hi);
void  sub_1D7130(Vec3 *pos);

#define SQUARE(x) ((x) * (x))
#define RANDOM() (syncRand() * 2.3283064e-10f)      /* 0 to 1 */

/* a cloud that sinks to the floor, sways about and leaves smoke: who walks through the smoke is hurt a little,
   who is hit by it more; then it fades away */
/* SQUARE and RANDOM are guesses: written out without their brackets, way.y is loaded before the root and not multiplied from memory (6 of 566 instructions) */
void sub_ECB90(Projectile *p)
{
    SmokeTrail *trail = (SmokeTrail *)p->trail;
    Vec3 step, normal, at;
    PropHits hits;
    Vec3 lo, hi;
    Prop *hit;
    float height, size;
    int i;

    if (!trail) {
        p->trail = (char *)heapAlloc(sizeof(SmokeTrail), 1, p, (void (*)())projectileTrailFreed);
        trail = (SmokeTrail *)p->trail;
        if (!trail)
            return;
        trail->unk178 = 0.0f;
        trail->unk17C = 0;
        trail->next = 0;
        trail->max = (int)(dword_4E8CEC * 0.5f);
        trail->full = 0;
        trail->start = dword_7DE318;
    }
    sub_873F0(p->room, &lo, &hi);
    height = sub_C3E60(&p->unk01C, 0.1f, 0.1f, 0, 0, 1);
    if (ABSF(height - p->unk01C.y) > 2.0f) {
        p->way.x = 0.0f - p->way.x;
    } else {
        for (i = 0; i < dword_4E7944; i++)
            p->unk01C.y = (p->unk01C.y - (height + 0.05f)) * 0.9f + height + 0.05f;
    }
    p->unk1DC += ((RANDOM() - 0.5f) * (1.0f / dword_4E8CEC)) * dword_4E7944 * 10.0f;
    p->way.x = dword_7A38A0[SINE_INDEX(p->unk1DC) & 0x7FF] * p->unk088;
    p->way.y = 0.0f;
    p->way.z = dword_7A38A0[(SINE_INDEX(p->unk1DC) + 512) & 0x7FF] * p->unk088;
    for (i = trail->next % 3; i < (trail->full ? trail->max : trail->next); i += 3) {
        Vec3 away;
        float square = SQUARE(dword_7B0C7C->unk0A8 - trail->at[i].x) + SQUARE(dword_7B0C7C->unk0B0 - trail->at[i].z) + SQUARE(dword_7B0C7C->unk0AC - trail->at[i].y);

        if (square < 0.1f) {
            Damage damage;
            float by;

            square = (float)sqrt(square);
            by = square == 0.0f ? 1.0f : square;

            away.x = dword_7B0C7C->unk0A8 - trail->at[i].x;
            away.y = dword_7B0C7C->unk0AC - trail->at[i].y;
            away.z = dword_7B0C7C->unk0B0 - trail->at[i].z;
            away.x = (1.0f / by) * away.x;
            away.y = (1.0f / by) * away.y;
            away.z = (1.0f / by) * away.z;
            sub_B91F0(&damage);
            damage.target = dword_7B0C7C->prop;
            damage.amount = 0.2f;
            damage.unk14 = 21;
            damage.type = 21;
            damage.position = &trail->at[i];
            damage.direction = &away;
            sub_BB6C0(&damage);
        }
    }
    if (dword_7DE318 >= trail->start + 2) {
        trail->at[trail->next].x = p->unk01C.x;
        trail->at[trail->next].y = p->unk01C.y;
        trail->at[trail->next].z = p->unk01C.z;
        trail->start = dword_7DE318;
        trail->next++;
        if (trail->next >= trail->max) {
            trail->next = 0;
            trail->full = 1;
        }
    }
    step.x = ((1.0f / dword_4E8CEC) * dword_4E794C) * p->way.x;
    step.y = ((1.0f / dword_4E8CEC) * dword_4E794C) * p->way.y;
    step.z = ((1.0f / dword_4E8CEC) * dword_4E794C) * p->way.z;
    hits.count = 0;
    hits.stop = 0;
    hit = sub_DCB80(p, &step, &at, &normal, &hits);
    if (hits.count > 0)
        sub_DCEF0(p, &hits);
    if (p->unk108 == hit && p->time < 0.1f)
        hit = 0;
    if (SQUARE(dword_7B0C7C->unk0A8 - p->unk01C.x) + SQUARE(dword_7B0C7C->unk0AC - p->unk01C.y) + SQUARE(dword_7B0C7C->unk0B0 - p->unk01C.z) < 0.2f) {
        hit = dword_7B0C7C->prop;
        at.x = dword_7B0C7C->unk0A8;
        at.y = dword_7B0C7C->unk0AC;
        at.z = dword_7B0C7C->unk0B0;
        normal.z = 0.0f;
        normal.x = 0.0f;
        normal.y = 1.0f;
    }
    if (hit && (hit->modelNum != 441 || (hit->obj->shownParts & 2)) && !trail->unk17C) {
        Vec3 dir, away;
        RayHit ray;
        Damage damage;
        int kind = hit->kind;
        float speed = sqrtf(SQUARE(p->way.x) + SQUARE(p->way.y) + SQUARE(p->way.z));

        {
            float inv = 1.0f / speed;

            dir.x = inv * p->way.x;
            dir.y = inv * p->way.y;
            dir.z = inv * p->way.z;
        }
        {
            float x, y, z;

            away.x = dir.x - (normal.x * ((((normal.x * dir.x) + (normal.y * dir.y)) + (normal.z * dir.z)) * 2.0f) * 0.3f);
            away.y = dir.y - (normal.y * ((((normal.x * dir.x) + (normal.y * dir.y)) + (normal.z * dir.z)) * 2.0f) * 0.3f);
            away.z = dir.z - (normal.z * ((((normal.x * dir.x) + (normal.y * dir.y)) + (normal.z * dir.z)) * 2.0f) * 0.3f);
            x = at.x - p->unk01C.x;
            y = at.y - p->unk01C.y;
            z = at.z - p->unk01C.z;
            p->unk0F4 += SQUARE(z) + SQUARE(y) + SQUARE(x);
        }
        if (kind == 8) {
            sub_E9FE0(p, p->type, hit, &at, &normal, &away, p->unk108);
            if (!hit->player)
                sub_126260(&hit->chr->fx, p->unk10C);
            sub_DC5D0(p);
        }
        sub_E94E0(p, hit->kind, &at, 6.0f);
        rayHitGet(&ray);
        if (ray.material >= 0 && !(ray.materialFlags & 0x1000000))
            sub_114AF0(p->type, 0, p->room, hit, &at, &normal);
        sub_B91F0(&damage);
        shotDefFromShooter(&damage, (int *)p);
        damage.target = hit;
        damage.position = &p->unk01C;
        damage.unk2C = &normal;
        damage.direction = &dir;
        damage.unk34 = speed;
        damage.unk40 = 1;
        if (hit->modelNum == 441) {
            damage.amount = 6.0f;
            sub_BB6C0(&damage);
        } else {
            sub_BD0F0(&damage);
        }
        trail->unk178 = 1.0f;
        trail->unk17C = 1;
        sub_1D7130(&p->unk01C);
    }
    if (trail->unk17C) {
        float part;

        trail->unk178 -= (1.0f / dword_4E8CEC) * dword_4E7944;
        if (trail->unk178 < 0.0f) {
            emitterRelease(trail->smoke[0]);
            emitterRelease(trail->smoke[1]);
            heapFree(p->trail);
            sub_DC550(p);
            return;
        }
        size = 0.0f;
        part = (1.0f / dword_4E8CEC) * trail->max * 2.0f;
        if (trail->unk178 > 1.0f - part)
            size = (trail->unk178 - (1.0f - part)) / part;
        if (emitterValid(trail->smoke[0]))
            sub_10EB90(trail->smoke[0], size * 7.0f);
        if (emitterValid(trail->smoke[1]))
            sub_10EB90(trail->smoke[1], size * 7.0f);
    } else {
        p->unk01C.x += step.x;
        p->unk01C.y += step.y;
        p->unk01C.z += step.z;
    }
}

typedef struct BlastSpark { Vec3 pos; float angle; } BlastSpark;

typedef struct {            /* Projectile.trail made by sub_E7D60 */
    BlastSpark part[33];
} CircleTrail;
ASSERT_SIZE(CircleTrail, 528);

/* it lies on the floor: turned to the triangle below it */
void sub_E7D60(Projectile *p)
{
    CircleTrail *trail;
    struct Wall *floor;
    float height;
    int i;

    p->time += ((1.0f / dword_4E8CEC) * dword_4E794C);
    trail = (CircleTrail *)heapAlloc(sizeof(CircleTrail), 1, p, (void (*)())projectileTrailFreed);
    p->trail = (char *)trail;
    for (i = 0; i < 33; i++) {
        trail->part[i].angle = randomFloat() * 6.2831855f;
        trail->part[i].pos.x = p->unk01C.x;
        trail->part[i].pos.y = p->unk01C.y;
        trail->part[i].pos.z = p->unk01C.z;
    }
    height = sub_C3E60(&p->unk01C, 0.1f, 0.1f, &floor, 0, 1);
    if (height != -3.4028235e38f) {
        Vec3 *corner = (Vec3 *)floor;
        float square;

        p->unk01C.y = height;
        SIDE->x = corner[5].x - corner[7].x;
        SIDE->y = corner[5].y - corner[7].y;
        SIDE->z = corner[5].z - corner[7].z;
        UP->x = corner[5].x - corner[3].x;
        UP->y = corner[5].y - corner[3].y;
        UP->z = corner[5].z - corner[3].z;
        {
            float len = p->side.x * p->side.x + p->side.y * p->side.y + p->side.z * p->side.z;

            if (len > 0.0000001f) {
                float inv = divSqrt(1.0f, len);

                p->side.x *= inv;
                p->side.y *= inv;
                p->side.z *= inv;
            }
        }
        {
            float len = p->up.x * p->up.x + p->up.y * p->up.y + p->up.z * p->up.z;

            if (len > 0.0000001f) {
                float inv = divSqrt(1.0f, len);

                p->up.x *= inv;
                p->up.y *= inv;
                p->up.z *= inv;
            }
        }
        p->surface.x = (SIDE->y * UP->z) - (UP->y * SIDE->z);
        p->surface.y = (SIDE->z * UP->x) - (UP->z * SIDE->x);
        p->surface.z = (UP->y * SIDE->x) - (SIDE->y * UP->x);
        square = p->surface.x * p->surface.x + p->surface.y * p->surface.y + p->surface.z * p->surface.z;
        if (ABSF(square - 1.0f) > 0.1f) {
            if (square > 0.0000001f) {
                float inv = divSqrt(1.0f, square);

                p->surface.x *= inv;
                p->surface.y *= inv;
                p->surface.z *= inv;
            }
            UP->x = SIDE->z * p->surface.y - SIDE->y * p->surface.z;
            UP->y = p->surface.z * SIDE->x - p->surface.x * SIDE->z;
            UP->z = p->surface.x * SIDE->y - p->surface.y * SIDE->x;
        }
    }
}

#define PUT_FLOAT(v) { *g_vtxOut = (v); g_vtxOut++; }
#define PUT_INT(v) { *(int *)g_vtxOut = (v); g_vtxOut++; }

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) > (b) ? (b) : (a))

/* the trail: a strip half a metre high through every second place, brightest in the middle */
void sub_ED510(Projectile *p)
{
    SmokeTrail *trail = (SmokeTrail *)p->trail;
    int n = 0;
    int count = ((trail->full ? trail->max : trail->next) - 1) / 2;

    if (count > 1) {
        int filter = sub_19D70(2);
        int blend = sub_19650(2);
        int old = sub_1CD60(0);
        int i = trail->next - 1;
        int end;

        if (i < 0)
            i += trail->max;
        end = i - count * 2;
        if (end < 0)
            end += trail->max;
        sub_1CD90(2, 0x92, 0, count * 2, texGetId(0));
        while (i != end) {
            float alpha = (float)(n - 2) / (float)(count - 4);
            unsigned int colour;
            Vec3 *at;
            float y, z;

            if ((float)n > count * 0.5f)
                alpha = 1.0f - alpha;
            colour = ((int)((MAX(alpha, 0.0f) * 2.0f) * 63.0f) & 0xFF) | 0x7F7F4600;
            at = &trail->at[i];
            PUT_FLOAT(at->x);
            PUT_FLOAT(at->y);
            PUT_FLOAT(at->z);
            PUT_INT(SWAP_COLOUR(colour));
            PUT_FLOAT(0.0f);
            PUT_FLOAT(0.0f);
            y = at->y + 0.5f;
            z = at->z;
            PUT_FLOAT(at->x);
            PUT_FLOAT(y);
            PUT_FLOAT(z);
            PUT_INT(0x467F7F);
            PUT_FLOAT(0.0f);
            PUT_FLOAT(0.0f);
            i -= 2;
            if (i < 0)
                i += trail->max;
            n++;
        }
        sub_1D380();
        sub_19D70(filter);
        sub_19650(blend);
        sub_1CD60(old);
    }
}


/* three lights that go round it */
void sub_E29D0(Projectile *p)
{
    int colours[3];
    int texture, width, height, i;
    Vec3 side, up;

    if (!sub_65250())
        return;
    colours[0] = 0x1F5F7F;
    colours[1] = 0xF4F7F;
    colours[2] = 0xF6F6F;
    texture = texGetId(653);
    width = g_texTable->info[texture].width;
    height = g_texTable->info[texture].height;
    if (ABSF(ALONG->y) > 0.70710677f) {
        CROSS_AXIS(&side, ALONG, 1.0f, 0.0f, 0.0f);
    } else {
        CROSS_AXIS(&side, ALONG, 0.0f, 1.0f, 0.0f);
    }
    up.x = side.y * ALONG->z - ALONG->y * side.z;
    up.y = ALONG->x * side.z - side.x * ALONG->z;
    up.z = side.x * ALONG->y - side.y * ALONG->x;
    sub_19D70(2);
    sub_19650(2);
    sub_1ED50(texture);
    for (i = 0; i < 3; i++) {
        float angle = ((i * 0.33333334f) * 6.2831855f) + (p->time * 6.2831855f);
        Vec3 at;
        Vec4 v;

        at.x = (SINE(angle) * 0.3f) * up.x + (COSINE(angle) * 0.3f) * side.x + p->unk01C.x;
        at.y = (SINE(angle) * 0.3f) * up.y + (COSINE(angle) * 0.3f) * side.y + p->unk01C.y;
        at.z = (SINE(angle) * 0.3f) * up.z + (COSINE(angle) * 0.3f) * side.z + p->unk01C.z;
        matTransformPoint4(dword_7B0CC0->mtx20C, &at, &v);
        if (v.x >= 0.0f - v.w && v.x <= v.w && v.y >= 0.0f - v.w && v.y <= v.w && v.z >= 0.0f - v.w && v.z <= v.w && v.z > 0.0f) {
            float bright = 1.0f;
            float inv;
            Vec3 a, b, c, d;
            int size;

            if (bright > v.w)
                bright = v.w;
            size = (int)(dword_7B0CC0->unk268 / v.w * 100.0f);
            inv = 1.0f / v.w;
            v.x *= inv;
            v.y *= inv;
            v.z *= inv;
            at.x = dword_7E71C8->halfWidth * v.x + dword_7E71C8->cx;
            at.y = ((float)(-dword_7E71C8->halfHeight) * v.y) + dword_7E71C8->cy;
            at.z = v.z;
            a.x = at.x + size;
            a.y = at.y + size;
            a.z = at.z;
            b.x = at.x + size;
            b.y = at.y - size;
            b.z = at.z;
            c.x = at.x - size;
            c.y = at.y + size;
            c.z = at.z;
            d.x = at.x - size;
            d.y = at.y - size;
            d.z = at.z;
            sub_167B0(width, height, colours[i] | ((int)(bright * 79.0f) << 24), &a, &b, &c, &d);
        }
    }
}

static __forceinline void vecSet(Vec3 *v, float x, float y, float z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}

/* the wave of a ring: hurts everybody between two distances in the plane it spreads in.
   The original compares inside the call that takes the absolute value: fabs(d < 1.5) */
/* NONMATCHING: 2 of 163 instructions: the load of surface.z stands behind the difference in y instead of in front of it; size, stack, registers and all
   other instructions are the same; difftest INCOMPLETE (seeds 1, 77, 5303: 42, 40 and at least 50 runs the same, none different, a third of the code) */
static void sub_E81B0(Projectile *p)
{
    float outer, inner;
    Vec3 box[2];
    Vec3 dir;
    Damage damage;
    int rooms[10];
    int i, j, n;

    outer = SQUARE(p->time * p->surface.y * 32.0f);
    inner = SQUARE((p->time - 0.1f) * p->surface.y * 32.0f);
    box[0].x = ((p->time * -32.0f) + p->unk01C.x);
    box[0].y = ((p->time * -32.0f) + p->unk01C.y);
    box[0].z = p->unk01C.z + (p->time * -32.0f);
    box[1].x = ((p->time * 32.0f) + p->unk01C.x);
    box[1].y = ((p->time * 32.0f) + p->unk01C.y);
    box[1].z = p->unk01C.z + (p->time * 32.0f);
    n = bgFindRooms(p->room, box, rooms, 10);
    for (j = 0; j < n; j++) {
        for (i = 0; i < dword_7B54E0[rooms[j]]; i++) {
            Prop *prop = dword_7B5F00[rooms[j]][i];

            if (prop && !(prop->flags & 0x80000000) && prop != p->unk10C
                && !(prop->kind == 8 && prop->chr && sub_D6D00(prop->chr->unk04A))) {
                Vec3 at;
                float dx, dz, square;

                at.x = prop->centre.x + prop->pos.x;
                at.y = prop->centre.y + prop->pos.y;
                at.z = prop->centre.z + prop->pos.z;
                dz = at.z - p->unk01C.z;
                dx = at.x - p->unk01C.x;
                square = dx * dx + dz * dz;

                if (square >= inner && square <= outer) {
                    vecSet(&dir, at.x - prop->pos.x, at.y - prop->pos.y, at.z - prop->pos.z);
                    if (ABSF((float)(p->surface.z * dir.z + p->surface.x * dir.x + p->surface.y * dir.y < 1.5f)) != 0.0f) {
                        sub_B91F0(&damage);
                        damage.unk14 = 48;
                        damage.type = 48;
                        damage.position = &p->unk01C;
                        damage.target = prop;
                        damage.amount = dword_4E794C * 0.2f;
                        damage.direction = &dir;
                        sub_BB6C0(&damage);
                    }
                }
            }
        }
    }
}

/* the ring spreads for a quarter of a second */
/* NONMATCHING: 9 instructions: x of the side is loaded later than y and z (0xE84CD), and which factor of the product of UP->x and the sine (0xE8556).
   The 32.0f as statements of their own are a guess: written into the lines of the cosine and the sine they turn UP->y as well (0xE856B).
   Differential test with seeds 1, 77, 5303: INCOMPLETE (247, 254 and 241 runs the same, none different, 98% executed, limits hit);
   on made-up valid records 600 runs the same, all of the code (evidence, not a verdict) */
void sub_E8490(Projectile *p)
{
    int i;

    if (p->unk0F8 < 0.0f) {
        CircleTrail *trail = (CircleTrail *)p->trail;

        for (i = 0; i < 33; i++) {
            Vec3 from, v;
            float cosine, sine;
            BlastSpark *part = &trail->part[i];

            from.x = part->pos.x;
            from.y = part->pos.y;
            from.z = part->pos.z;
            cosine = COSINE(part->angle);
            sine = SINE(part->angle);
            cosine *= 32.0f;
            sine *= 32.0f;
            v.x = SIDE->x * cosine;
            v.y = SIDE->y * cosine;
            v.z = SIDE->z * cosine;
            v.x = sine * UP->x + v.x;
            v.y = sine * UP->y + v.y;
            v.z = sine * UP->z + v.z;
            part->angle += (((syncRand() * 2.3283064e-10f) - 0.5f) * (1.0f / dword_4E8CEC)) * dword_4E794C * 3.1415927f;
            part->pos.x += ((1.0f / dword_4E8CEC) * dword_4E794C) * v.x;
            part->pos.y += ((1.0f / dword_4E8CEC) * dword_4E794C) * v.y;
            part->pos.z += ((1.0f / dword_4E8CEC) * dword_4E794C) * v.z;
            from.x -= v.x * 0.1f;
            from.y -= v.y * 0.1f;
            from.z -= v.z * 0.1f;
            sub_12B840(&part->pos, &from, (1.0f / dword_4E8CEC) * 2.0f);
            casingSetScale(1.0f);
        }
        sub_E81B0(p);
        if (p->time > 0.25f)
            sub_DC550(p);
    } else {
        p->time = 0.0f;
        p->unk0F8 -= (1.0f / dword_4E8CEC) * dword_4E794C;
    }
}

/* the sounds of each kind of surface, ended by 0 */
extern int *off_4DFA80[35];
int   rayHitGetTexUsage(void);
void  sub_249B10(Chr *chr, Vec3 *from, Vec3 *to);
void  sub_FA540(int player, Vec3 *pos, Vec3 *dir, float a);
void  sub_EDBE0(Vec3 *pos, Vec3 *end, Projectile *p);
void  sub_1058A0(Fx *fx, Vec3 *pos);
void  fxSetPos(Fx *fx, Vec3 *pos);

/* the sound a shot makes where it hits, by the surface */
static void sub_DC1D0(int surface, Vec3 *pos, int flags)
{
    if (!(flags & 0x20020000)) {
        int n = 0;

        if (surface <= 34) {
            if (!(flags & 0x10000)) {
                int *sounds = off_4DFA80[surface];

                while (sounds[n])
                    n++;
                sub_46AB0(sounds[syncRand() % n], 25.0f, dword_7E71F0, pos);
            } else {
                sub_46AB0((syncRand() & 3) + 3286, 25.0f, dword_7E71F0, pos);
            }
        }
    }
}

/* a is added to its speed upwards, for the time of this tick: below 0 it falls */
static void sub_DC6F0(Projectile *p, float a)
{
    Vec3 v;
    float length;

    v.x = p->way.x * p->unk088;
    v.y = p->way.y * p->unk088;
    v.z = p->way.z * p->unk088;
    v.y += (1.0f / dword_4E8CEC) * dword_4E794C * a;
    p->unk088 = length = (float)sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    p->way.x = (1.0f / length) * v.x;
    p->way.y = (1.0f / length) * v.y;
    p->way.z = (1.0f / length) * v.z;
}

/* 1: it flies on after it has hit this: by chance, less the longer it has flown */
static int sub_E1400(Projectile *p, Prop *hit)
{
    int kind = hit->kind;
    int result = 1;
    float chance = 1.0f;

    if ((g_gameFlags & 0x40) && dword_7DE470 == 5)
        return 0;
    if (p->type != 27)
        chance = 1.0f - p->time * 4.0f;
    if (syncRand() * 2.3283064e-10f > chance * p->unk0F8 || kind == 8) {
        result = 0;
        if (kind == 8 && sub_124C70((char *)hit->chr))
            result = 1;
    }
    return result;
}

/* the trail of type 49: eight lights in a circle round it, and new sparks among the older ones */
static void sub_E17C0(Projectile *p)
{
    Vec3 side, up;
    LightTrail *trail;
    int i, n;

    if (ABSF(p->way.y) > 0.70710677f) {
        CROSS_AXIS(&side, &p->way, 1.0f, 0.0f, 0.0f);
    } else {
        CROSS_AXIS(&side, &p->way, 0.0f, 1.0f, 0.0f);
    }
    up.x = p->way.z * side.y - side.z * p->way.y;
    up.y = p->way.x * side.z - p->way.z * side.x;
    up.z = side.x * p->way.y - p->way.x * side.y;
    for (i = 0; i < 8; i++) {
        int index = SINE_INDEX(i * 0.7853982f);
        float cosine = dword_7A38A0[(index + 512) & 0x7FF] * 0.2f;
        float sine = dword_7A38A0[index & 0x7FF] * 0.2f;
        Vec3 noise, at, middle;

        noise.x = (sub_153BD0() - 0.5f) * 0.1f;
        noise.y = (sub_153BD0() - 0.5f) * 0.1f;
        noise.z = (sub_153BD0() - 0.5f) * 0.1f;
        middle.x = p->muzzle.x + noise.x;
        middle.y = p->muzzle.y + noise.y;
        middle.z = p->muzzle.z + noise.z;
        at.x = (sine * up.x) + (cosine * side.x) + middle.x;
        at.y = (sine * up.y) + (cosine * side.y) + middle.y;
        at.z = (sine * up.z) + (cosine * side.z) + middle.z;
        fxSetPos(p->fx[i], &at);
    }
    trail = (LightTrail *)p->trail;
    if (trail) {
        n = (int)floor(dword_4E794C * 240.0f / dword_4E8CEC);
        for (i = 0; i < n; i++) {
            float angle = sub_153BD0() * 6.2831855f;
            int index = SINE_INDEX(angle);
            float cosine = dword_7A38A0[(index + 512) & 0x7FF] * 0.3f;
            float sine = dword_7A38A0[index & 0x7FF] * 0.3f;

            trail->angle[trail->next] = angle;
            trail->at[trail->next].x = p->muzzle.x;
            trail->at[trail->next].y = p->muzzle.y;
            trail->at[trail->next].z = p->muzzle.z;
            trail->at[trail->next].x += cosine * side.x + sine * up.x;
            trail->at[trail->next].y += cosine * side.y + sine * up.y;
            trail->at[trail->next].z += cosine * side.z + sine * up.z;
            trail->at[trail->next].x -= p->unk070.x * 0.1f;
            trail->at[trail->next].y -= p->unk070.y * 0.1f;
            trail->at[trail->next].z -= p->unk070.z * 0.1f;
            trail->age[trail->next] = 0.0f;
            trail->size[trail->next] = (sub_153BD0() + 1.0f) * 0.5f;
            if (++trail->next >= 120)
                trail->next = 0;
        }
        for (i = 0; i < 120; i++) {
            if (trail->age[i] >= 0.0f) {
                float part = ((1.0f / dword_4E8CEC) * dword_4E794C) * 0.5f;
                int index = SINE_INDEX(trail->angle[i]);
                float cosine = dword_7A38A0[(index + 512) & 0x7FF] * part;
                float sine = dword_7A38A0[index & 0x7FF] * part;

                trail->age[i] += (1.0f / dword_4E8CEC) * dword_4E794C;
                if (trail->age[i] > 0.5f) {
                    trail->age[i] = -1.0f;
                } else {
                    trail->at[i].x += cosine * side.x + sine * up.x;
                    trail->at[i].y += cosine * side.y + sine * up.y;
                    trail->at[i].z += cosine * side.z + sine * up.z;
                }
            }
        }
    }
}

/* its effects stay behind and end by themselves */
static void sub_E1EB0(Projectile *p)
{
    int i;

    if (p->type == 49) {
        for (i = 0; i < 8; i++) {
            if (p->fx[i]) {
                fxFree(p->fx[i]);
                p->fx[i] = 0;
            }
        }
        return;
    }
    if (p->fx[2] && p->fx[2]->type == 12)
        sub_1058A0(p->fx[2], &p->muzzle);
    if (p->fx[3] && p->fx[3]->type == 12)
        sub_1058A0(p->fx[3], &p->pos);
    if (p->fx[2]) {
        fxSetConeAngle(p->fx[2], 0.0f);
        p->fx[2]->handle = 0;
        p->fx[2] = 0;
    }
    if (p->fx[3]) {
        fxSetConeAngle(p->fx[3], 0.0f);
        p->fx[3]->handle = 0;
        p->fx[3] = 0;
    }
}

/* the sound of a hit on a character */
static void sub_E1F80(Vec3 *pos)
{
    sub_46AB0(3503, 40.0f, dword_7E71F0, pos);
}

/* a shot of a gun: what it hits it hurts, and by chance it flies on from there */
void sub_F4A50(Projectile *p)
{
    Vec3 at, normal, step, away, start;
    Damage damage;
    RayHit ray, last;
    PropHits hits;
    Prop *hit;
    float speed = (1.0f / dword_4E8CEC) * p->unk088 * dword_4E794C;

    if (!dword_4E7944)
        return;
    if (p->time >= 2.0f || (p->way.x == 0.0f && p->way.y == 0.0f && p->way.z == 0.0f)) {
        sub_E1EB0(p);
        sub_DC550(p);
        return;
    }
    start.x = p->unk01C.x;
    start.y = p->unk01C.y;
    start.z = p->unk01C.z;
    step.x = p->way.x * speed;
    step.y = p->way.y * speed;
    step.z = p->way.z * speed;
    hits.count = 0;
    hits.stop = 0;
    hit = sub_E97A0(p, &step, &at, &normal, &hits);
    if (hits.count > 0)
        sub_DCEF0(p, &hits);
    if ((g_gameFlags & 0x40) && sub_24A150())
        sub_249B10(p->target, &p->unk01C, &step);
    if (hit) {
        float along, x, y, z;
        int through;

        rayHitGet(&ray);
        along = (p->way.x * normal.x) + (p->way.y * normal.y) + (p->way.z * normal.z);
        away.x = p->way.x - (along * 2.0f) * normal.x;
        away.y = p->way.y - (along * 2.0f) * normal.y;
        away.z = p->way.z - (along * 2.0f) * normal.z;
        x = at.x - p->unk01C.x;
        y = at.y - p->unk01C.y;
        z = at.z - p->unk01C.z;
        p->unk0F4 += z * z + y * y + x * x;
        through = hit->flags09C & 0x4000000;
        if (!through) {
            sub_E9FE0(p, p->type, hit, &at, &normal, &away, p->unk108);
            if (p->type == 7 && !(p->flags & 0x40) && p->unk100 == 1 && p->target && p->target->prop && p->target->prop->player
                && p->target->prop->player->controller >= 0)
                sub_FA540(p->target->prop->player->controller, &at, &normal, 1.0f);
        } else if (dword_79094C == 11 && p->target && p->target->index < g_numPlayers) {
            sub_2274C0(22, 0.0f);
        }
        if (hit->kind == 8) {
            if (!through) {
                sub_DC5D0(p);
                sub_E1F80(&at);
            }
        } else {
            int surface = rayHitGetTexUsage();

            if (!(p->flags & 0x40) && surface >= 0)
                sub_DC1D0(surface, &at, p->flags);
        }
        if (hit->kind != 8)
            sub_EDBE0(&at, &start, p);
        sub_E94E0(p, hit->kind, &at, 6.0f);
        sub_B91F0(&damage);
        if (!through) {
            shotDefFromShooter(&damage, (int *)p);
            damage.target = hit;
            damage.position = &at;
            damage.unk2C = &normal;
            damage.direction = &p->way;
            damage.unk34 = p->unk088;
            damage.unk38 = (int *)&ray;
            sub_BD0F0(&damage);
        }
        sub_F4920(&at, 0.4f, p->target ? p->target->prop : 0);
        sub_E1EB0(p);
        rayHitGet(&last);
        if (last.material == 19) {
            p->unk01C.x = at.x - normal.x * 0.05f;
            p->unk01C.y = at.y - normal.y * 0.05f;
            p->unk01C.z = at.z - normal.z * 0.05f;
            p->muzzle.x = p->unk01C.x;
            p->muzzle.y = p->unk01C.y;
            p->muzzle.z = p->unk01C.z;
            p->pos.x = p->unk01C.x;
            p->pos.y = p->unk01C.y;
            p->pos.z = p->unk01C.z;
            sub_E9690(p);
            p->time = 0.0f;
        } else {
            if (!through && !sub_E1400(p, hit)) {
                sub_DC550(p);
                return;
            }
            p->unk0F8 *= p->unk0F8;
            x = normal.x * 0.01f + at.x;
            y = normal.y * 0.01f + at.y;
            z = normal.z * 0.01f + at.z;
            p->unk01C.x = x;
            p->unk01C.y = y;
            p->unk01C.z = z;
            p->muzzle.x = x;
            p->muzzle.y = y;
            p->muzzle.z = z;
            p->pos.x = x;
            p->pos.y = y;
            p->pos.z = z;
            p->way.x = away.x;
            p->way.y = away.y;
            p->way.z = away.z;
            sub_E9690(p);
            p->time = 0.0f;
            p->flags &= ~0x40;
            p->flags |= 0x100;
            switch (p->type) {
            case 3:
            case 4:
                p->fx[0] = sub_FFDA0(&p->fx[0], 0, &p->unk01C, &p->way, p->unk088, 0xFFFF);
                p->fx[3] = sub_102320(&p->fx[3], 9, 0, &p->unk01C, &p->way, 0xFFFF);
                fxSetConeAngle(p->fx[3], 2.0f);
                break;
            case 27:
            case 28:
            case 29:
            case 30:
            case 31:
            case 45:
            case 46:
                p->fx[3] = sub_10A230(&p->fx[3], 0, p->blast, &p->unk01C, &p->way, p->unk088, 0xFFFF);
                break;
            }
        }
    } else {
        p->unk01C.x += step.x;
        p->unk01C.y += step.y;
        p->unk01C.z += step.z;
        p->muzzle.x += p->unk070.x * speed;
        p->muzzle.y += p->unk070.y * speed;
        p->muzzle.z += p->unk070.z * speed;
        p->pos.x += p->unk07C.x * speed;
        p->pos.y += p->unk07C.y * speed;
        p->pos.z += p->unk07C.z * speed;
        p->unk0F4 += speed * speed;
    }
    if (p->type == 49) {
        sub_E17C0(p);
    } else {
        if (p->fx[2] && p->fx[2]->type != 12)
            fxSetPos(p->fx[2], &p->muzzle);
        if (p->fx[3] && p->fx[3]->type != 12)
            fxSetPos(p->fx[3], &p->pos);
    }
    sub_EDBE0(&p->unk01C, &start, p);
}

/* one that falls, bounces and at last lies flat and fades */
void sub_F51F0(Projectile *p)
{
    Vec3 normal, at, step;
    RayHit ray;
    Damage damage;
    PropHits hits;
    Prop *hit;
    int i;
    float speed = ((1.0f / dword_4E8CEC) * p->unk088) * dword_4E794C;

    if (!dword_4E7944)
        return;
    if (p->time >= 10.0f) {
        sub_DC550(p);
        return;
    }
    step.x = p->way.x * speed;
    step.y = p->way.y * speed;
    step.z = p->way.z * speed;
    p->unk0F4 += speed * speed;
    if (p->unk088 > 0.0f) {
        hits.count = 0;
        hits.stop = 0;
        hit = sub_DCB80(p, &step, &at, &normal, &hits);
        if (hits.count > 0)
            sub_DCEF0(p, &hits);
        if (hit) {
            float along;

            rayHitGet(&ray);
            if (hit->kind == 8) {
                sub_DC5D0(p);
                sub_E1F80(&at);
            }
            p->unk01C.x = normal.x * 0.01f + at.x;
            p->unk01C.y = normal.y * 0.01f + at.y + 0.07f;
            p->unk01C.z = normal.z * 0.01f + at.z;
            along = ((p->way.z * normal.z) + (p->way.y * normal.y) + (p->way.x * normal.x));
            p->way.x = (along * -2.0f) * normal.x + p->way.x;
            p->way.y = (along * -2.0f) * normal.y + p->way.y;
            p->way.z = (along * -2.0f) * normal.z + p->way.z;
            {
                float square = p->way.x * p->way.x + p->way.y * p->way.y + p->way.z * p->way.z;

                if (square > 0.0000001f) {
                    float inv = divSqrt(1.0f, square);

                    p->way.x *= inv;
                    p->way.y *= inv;
                    p->way.z *= inv;
                }
            }
            p->unk088 *= 0.4f;
            if (p->unk088 < 0.2f && hit->kind != 8 && normal.y > 0.8f) {
                p->prop->unk0C0 = DEGREES((float)atan2(normal.z, normal.y)) + 90.0f;
                p->prop->unk0C8 = -DEGREES((float)atan2(normal.x, (float)sqrt((normal.z * normal.z) + (normal.y * normal.y))));
                p->prop->heading = 0.0f;
                p->unk088 = 0.0f;
                F32(p, 0x1B8) = 1.0f;
                p->way.x = 0.0f;
                p->way.y = 0.0f;
                p->way.z = 0.0f;
            } else {
                float volume = (4 - S32(p, 0x198)) * 0.275f;

                sub_DC6F0(p, -10.0f);
                F32(p, 0x8C) *= -0.9f;
                F32(p, 0x90) *= 0.9f;
                F32(p, 0x94) *= 0.9f;
                S32(p, 0x198)++;
                if (volume > 0.0f)
                    sub_46AB0(3341, 15.0f, volume, &p->unk01C);
            }
            p->prop->pos.x = p->unk01C.x;
            p->prop->pos.y = p->unk01C.y;
            p->prop->pos.z = p->unk01C.z;
            sub_F4920(&at, 0.2f, p->target ? p->target->prop : 0);
            sub_E94E0(p, hit->kind, &at, 6.0f);
            if (hit->kind != 2) {
                sub_B91F0(&damage);
                shotDefFromShooter(&damage, (int *)p);
                damage.target = hit;
                damage.position = &at;
                damage.unk2C = &normal;
                damage.direction = &p->way;
                damage.unk34 = p->unk088;
                damage.unk38 = (int *)&ray;
                sub_BD0F0(&damage);
            }
        } else {
            p->unk01C.x += step.x;
            p->unk01C.y += step.y;
            p->unk01C.z += step.z;
            sub_DC6F0(p, -10.0f);
            for (i = 0; i < dword_4E7944; i++)
                p->unk088 *= 0.99f;
            p->prop->pos.x = p->unk01C.x;
            p->prop->pos.y = p->unk01C.y;
            p->prop->pos.z = p->unk01C.z;
            p->prop->unk0C0 += F32(p, 0x8C);
            if (p->prop->unk0C0 < 0.0f)
                p->prop->unk0C0 += 360.0f;
            if (p->prop->unk0C0 >= 360.0f)
                p->prop->unk0C0 -= 360.0f;
            p->prop->heading += F32(p, 0x90);
            if (p->prop->heading < 0.0f)
                p->prop->heading += 360.0f;
            if (p->prop->heading >= 360.0f)
                p->prop->heading -= 360.0f;
            p->prop->unk0C8 += F32(p, 0x94);
            if (p->prop->unk0C8 < 0.0f)
                p->prop->unk0C8 += 360.0f;
            if (p->prop->unk0C8 >= 360.0f)
                p->prop->unk0C8 -= 360.0f;
        }
    } else {
        p->unk09C += (1.0f / dword_4E8CEC) * dword_4E794C;
        if (p->unk09C > 4.0f) {
            objSetTint(p->prop->obj, 15, -1, -1, (unsigned char)(F32(p, 0x1B8) * 127.0f));
            F32(p, 0x1B8) -= ((1.0f / dword_4E8CEC) * dword_4E794C) * 0.3f;
            if (F32(p, 0x1B8) <= 0.0f) {
                sub_DC550(p);
                return;
            }
        }
    }
    sub_EDBE0(&p->unk01C, 0, p);
}

extern ParticleDef unk_737C60;
int   fxFinished(Fx *fx);
Fx   *sub_FFF70(Fx **handle, int subType, int flags, Vec3 *pos);
int   sub_87800(int room, int useObj), sub_87840(int room, int useObj);
int   sub_88430(Vec3 *pos, Vec3 *delta, int room, int, int, Vec3 *pos2, Vec3 *delta2);
void  sub_26C9A0(Projectile *p, int always);


/* an effect is left to end by itself */
static __forceinline void fxLeave(Fx **fx)
{
    if (*fx) {
        fxSetConeAngle(*fx, 0.0f);
        (*fx)->handle = 0;
        *fx = 0;
    }
}

/* what else is seen of an explosion. flags 1: a flash, 2: pieces of the floor, 4: smoke along dir */
void sub_E00C0(Projectile *p, Vec3 *dir, int flags)
{
    Vec3 v;

    if (flags & 4) {
        v.x = dir->x * 1.5f;
        v.y = dir->y * 1.5f;
        v.z = dir->z * 1.5f;
        sub_100260(0, 108, FAR_AWAY, &p->unk01C, &v, 0.0f);
    }
    if (flags & 1)
    {
        Fx *fx = sub_100260(0, 17, FAR_AWAY, &p->unk01C, 0, 0.0f);

        fxSetBrightness(fx, 0.5f);
    }
    if (flags & 2) {
        float height = sub_C38F0(sub_87800(p->room, 1), (struct Wall **)sub_87840(p->room, 1), g_roomObjs[p->room]->obj->shownParts, &p->unk01C, 0.0f, 0);

        v.x = dir->x * 0.15f;
        v.y = dir->y * 0.15f;
        v.z = dir->z * 0.15f;
        sub_AE8E0(13, &p->unk01C, &v, (syncRand() & 7) + 4, height);
    }
}

/* length 1; a random direction when it has none */
static void sub_E33A0(Vec3 *v)
{
    float square = v->x * v->x + v->y * v->y + v->z * v->z;
    float inv;

    if (square < 0.00001f) {
        v->x = syncRand() * 2.3283064e-10f;
        v->y = syncRand() * 2.3283064e-10f;
        v->z = syncRand() * 2.3283064e-10f;
        square = v->x * v->x + v->y * v->y + v->z * v->z;
        if (square < 0.00001f) {
            v->x = 0.707f;
            v->y = 0.107f;
            v->z = 0.0f;
            square = v->x * v->x + v->y * v->y + v->z * v->z;
        }
    }
    inv = 1.0f / (float)sqrt(square);
    v->x *= inv;
    v->y *= inv;
    v->z *= inv;
}

/* a grenade on something that burns or splashes (a guess): explosion of kind 13 a second later */
static void sub_F2910(Projectile *p)
{
    Vec3 up = { 0.0f, 1.0f, 0.0f };

    fxLeave(&p->fx[0]);
    sub_111AE0(0, &unk_737C60, 0, &p->unk01C, &up);
    explode(13, 0, &p->unk01C, 0, p->unk10C, 0, 1.0f, 1);
}

/* it goes off, at what it has hit or where it is */
static void sub_F2AB0(Projectile *p, Prop *hit, Vec3 *pos, Vec3 *normal)
{
    Vec3 up = { 0.0f, 1.0f, 0.0f };
    int kind = (p->type == 13) + 6;

    if (p->type == 15)
        kind = 43;
    fxLeave(&p->fx[0]);
    sub_EFBD0(kind, p->type, &p->unk01C, hit ? normal : 0, p->unk10C, 0, 0.0f, 1);
    sub_114AF0(p->type, 0, p->room, hit, hit ? pos : &p->unk01C, normal);
    if (p->type != 13)
        sub_E00C0(p, hit ? normal : &up, 31);
}

/* grenades (types 12, 13 and 15): they fall and bounce until their time is over; 13 becomes three where it first hits, 15 goes off */
/* NONMATCHING: about 15 of 860 instructions: which operand of p->unk01C.x and step.x is loaded first, in both sums (0xF304D, 0xF3344), and the registers after it; difftest INCOMPLETE (seeds 1, 77, 5303: 1, 1 and 3 runs the same, none different, limits hit) */
void sub_F2B80(Projectile *p)
{
    int atOnce = 0;
    Prop *hit = 0;
    float floorPart = 0.0f, wallPart = 0.0f, chrPart = 0.0f, limit = 0.0f, fall = 0.0f;
    float speed;
    Vec3 step, normal, d, ahead, at;
    PropHits hits;
    int i;

    speed = (1.0f / dword_4E8CEC) * p->unk088 * dword_4E794C;
    if (p->prop && !(p->prop->flags & 0x100)) {
        Mtx turn;

        sub_153440(p->prop->obj->mtx, p->prop->heading * 0.017453292f);
        matFromAxisAngle((float *)&turn, &p->prop->unk0D4.x, p->prop->unk0CC * 0.017453292f);
        sub_153650(p->prop->obj->mtx, &turn);
        for (i = 1; i < p->prop->obj->model->numMatrices; i++)
            sub_1531D0(p->prop->obj->mtx + i * 16, p->prop->obj->mtx);
    }
    if (!dword_4E7944)
        return;
    switch (p->type) {
    case 12:
        floorPart = 0.3f;
        wallPart = 0.3f;
        chrPart = 0.1f;
        limit = p->unk1FC * 1.5f + 1.0f;
        fall = p->unk1FC * 10.0f - 27.0f;
        break;
    case 13:
        floorPart = 0.5f;
        wallPart = 0.4f;
        chrPart = 0.3f;
        limit = 2.0f;
        fall = -18.0f;
        break;
    case 15:
        limit = 0.75f;
        fall = -27.0f;
        floorPart = 0.0f;
        wallPart = 0.0f;
        chrPart = 0.0f;
        atOnce = 1;
        break;
    }
    if (p->time >= limit) {
        sub_F2AB0(p, 0, 0, 0);
        sub_DC550(p);
        return;
    }
    step.x = p->way.x * speed;
    step.y = p->way.y * speed;
    step.z = p->way.z * speed;
    if (p->unk088 > 0.0f) {
        ahead.x = p->way.x * 0.11f + step.x;
        ahead.y = p->way.y * 0.11f + step.y;
        ahead.z = p->way.z * 0.11f + step.z;
        if (p->type == 13) {
            Vec3 v;

            v.x = (sub_153BD0() - 0.5f) * 0.3f;
            v.y = (sub_153BD0() - 0.5f) * 0.3f + 0.78f;
            v.z = (sub_153BD0() - 0.5f) * 0.3f;
            puffAdd(6, 213, &p->unk01C, &v, 0.6f, 0.0f, 0.8f);
        }
        hits.count = 0;
        hits.stop = 0;
        hit = sub_DCB80(p, &ahead, &at, &normal, &hits);
        if (hits.count > 0)
            sub_DCEF0(p, &hits);
        if (hit) {
            float part, along;
            Vec3 v;

            if (hit->kind == 8) {
                part = chrPart;
            } else {
                RayHit ray;

                rayHitGet(&ray);
                if (ray.material == 1 || ray.material == 2 || ray.material == 7) {
                    sub_F2910(p);
                    sub_DC550(p);
                    return;
                }
                if (hit->kind != 8)
                    rayHitGet(&ray);
                if (normal.y >= 0.707f)
                    part = floorPart;
                else
                    part = wallPart;
            }
            if (atOnce) {
                sub_F2AB0(p, hit, &at, &normal);
                sub_DC550(p);
                return;
            }
            v.x = step.x + p->unk01C.x;
            v.y = step.y + p->unk01C.y;
            v.z = step.z + p->unk01C.z;
            p->unk01C.x = normal.x * 0.12f + at.x;
            p->unk01C.y = normal.y * 0.12f + at.y;
            p->unk01C.z = normal.z * 0.12f + at.z;
            d.x = p->unk01C.x - v.x;
            d.y = p->unk01C.y - v.y;
            d.z = p->unk01C.z - v.z;
            p->room = sub_88430(&v, &d, p->room, 0, 0, 0, 0);
            if (p->prop)
                p->prop->roomNum = p->room;
            p->unk088 *= part;
            if (p->unk088 < 0.001f) {
                p->unk088 = 0.0f;
                p->way.x = 0.0f;
                p->way.y = 0.0f;
                p->way.z = 0.0f;
                if (p->prop)
                    p->prop->unk0D0 = 0.0f;
            } else {
                float square;

                if (p->prop)
                    p->prop->unk0D0 *= part;
                p->bounces++;
                along = (p->way.x * normal.x) + (p->way.z * normal.z) + (p->way.y * normal.y);
                p->way.x = (along * -2.0f) * normal.x + p->way.x;
                p->way.y = (along * -2.0f) * normal.y + p->way.y;
                p->way.z = (along * -2.0f) * normal.z + p->way.z;
                square = p->way.x * p->way.x + p->way.y * p->way.y + p->way.z * p->way.z;
                if (square > 0.0000001f) {
                    float inv = divSqrt(1.0f, square);

                    p->way.x *= inv;
                    p->way.y *= inv;
                    p->way.z *= inv;
                }
                switch (p->bounces) {
                case 1:
                    sub_217B0(3380, &p->unk01C);
                    break;
                case 2:
                    sub_217B0(3381, &p->unk01C);
                    break;
                case 3:
                    sub_217B0(3382, &p->unk01C);
                    break;
                case 4:
                    sub_217B0(3383, &p->unk01C);
                    break;
                }
            }
            if (p->prop) {
                p->prop->pos.x = p->unk01C.x;
                p->prop->pos.y = p->unk01C.y;
                p->prop->pos.z = p->unk01C.z;
            }
            if (p->type == 13 && hit->kind == 8) {
                sub_DC5D0(p);
                sub_F2AB0(p, hit, &at, &normal);
                sub_DC550(p);
                return;
            }
        } else {
            p->unk01C.x += step.x;
            p->unk01C.y += step.y;
            p->unk01C.z += step.z;
            p->unk0F4 += speed * speed;
            sub_DC6F0(p, fall);
            for (i = 0; i < dword_4E7944; i++)
                p->unk088 *= 0.99f;
            if (p->prop) {
                float inv;

                p->prop->pos.x = p->unk01C.x;
                p->prop->pos.y = p->unk01C.y;
                p->prop->pos.z = p->unk01C.z;
                p->prop->unk0D4.x = syncRand() * 2.3283064e-10f;
                p->prop->unk0D4.y = syncRand() * 2.3283064e-10f;
                p->prop->unk0D4.z = syncRand() * 2.3283064e-10f;
                inv = 1.0f / (float)sqrt(p->prop->unk0D4.x * p->prop->unk0D4.x + p->prop->unk0D4.y * p->prop->unk0D4.y + p->prop->unk0D4.z * p->prop->unk0D4.z);
                p->prop->unk0D4.x *= inv;
                p->prop->unk0D4.y *= inv;
                p->prop->unk0D4.z *= inv;
            }
        }
    } else {
        int room = p->room;

        p->way.x = 0.0f;
        p->way.y = -1.0f;
        p->way.z = 0.0f;
        p->unk088 = 1.2f;
        ahead.x = 0.0f;
        ahead.y = -0.11f;
        ahead.z = 0.0f;
        if (sub_DCB80(p, &ahead, 0, 0, 0)) {
            p->room = room;
            if (p->prop)
                p->prop->roomNum = room;
            p->way.x = 0.0f;
            p->way.y = 0.0f;
            p->way.z = 0.0f;
            p->unk088 = 0.0f;
        }
    }
    if (p->type == 12) {
        Fx **fx = &p->fx[0];

        if (!*fx || fxFinished(*fx)) {
            fxLeave(fx);
            *fx = sub_FFF70(fx, 3, FAR_AWAY, &p->unk01C);
            fxSetConeAngle(*fx, 30.0f);
        } else if (*fx) {
            fxSetPos(*fx, &p->unk01C);
        }
    }
    if (p->type == 13 && hit && p->bounces == 1) {
        Prop *prop = p->unk108;
        Chr *chr = p->target;
        int room, flags, by, a;
        float seconds;
        Projectile *made;
        Vec3 start, v;

        start.x = p->unk01C.x;
        start.y = p->unk01C.y;
        start.z = p->unk01C.z;
        v.x = (syncRand() * 2.3283064e-10f + 1.0f) * p->way.x * 0.5f;
        v.y = (syncRand() * 2.3283064e-10f + 1.0f) * p->way.y * 0.5f;
        v.z = (syncRand() * 2.3283064e-10f + 1.0f) * p->way.z * 0.5f;
        sub_E33A0(&v);
        d.x = (syncRand() * 2.3283064e-10f + 1.0f) * p->way.x * 0.5f;
        d.y = (syncRand() * 2.3283064e-10f + 1.0f) * p->way.y * 0.5f;
        d.z = (syncRand() * 2.3283064e-10f + 1.0f) * p->way.z * 0.5f;
        sub_E33A0(&d);
        seconds = p->unk088;
        room = p->room;
        flags = p->flags;
        a = p->gun;
        by = p->unk100;
        if (hit->kind == 8) {
            sub_F2AB0(p, hit, &at, &normal);
            sub_DC550(p);
            return;
        }
        made = sub_EA9C0(13, &start, &v, seconds, prop, chr, by, 0, room, flags, a, 0.0f);
        if (made) {
            made->bounces = 1;
            made->first = 0;
        }
        made = sub_EA9C0(13, &start, &d, seconds, prop, chr, by, 0, room, flags, a, 0.0f);
        if (made) {
            made->bounces = 1;
            made->first = 0;
        }
    }
    if (p->prop && p->prop->unk0D0 > 0.0f) {
        p->prop->unk0D0 *= 0.99f;
        p->prop->unk0CC += p->prop->unk0D0 * dword_4E794C;
        while (p->prop->unk0CC > 360.0f)
            p->prop->unk0CC -= 360.0f;
    }
    if (byte_7DE455 == 10 && p->time > 0.1f)
        sub_26C9A0(p, (int)hit);
}

void  emitterHandleRelease(Emitter **handle);

/* a slow ball: hits what it flies into, and any player it comes within half a metre of (a guess) */
void sub_ED7C0(Projectile *p)
{
    Vec3 at, normal, step;
    Damage damage;
    PropHits hits;
    Prop *hit;
    int i;
    float speed = (1.0f / dword_4E8CEC) * p->unk088 * dword_4E794C;

    step.x = p->way.x * speed;
    step.y = p->way.y * speed;
    step.z = p->way.z * speed;
    hits.count = 0;
    hits.stop = 0;
    hit = sub_E97A0(p, &step, &at, &normal, &hits);
    if (hits.count > 0)
        sub_DCEF0(p, &hits);
    if (!hit) {
        for (i = 0; i < g_numPlayers; i++) {
            float reach;

            normal.x = p->unk01C.x - g_players[i].unk0B4.x;
            normal.y = p->unk01C.y - g_players[i].unk0B4.y;
            normal.z = p->unk01C.z - g_players[i].unk0B4.z;
            reach = g_players[i].unk0A0 + 0.5f;
            if (normal.z * normal.z + normal.y * normal.y + normal.x * normal.x < reach * reach) {
                hit = g_players[i].prop;
                at.x = (g_players[i].unk0B4.x + p->unk01C.x) * 0.5f;
                at.y = (g_players[i].unk0B4.y + p->unk01C.y) * 0.5f;
                at.z = (g_players[i].unk0B4.z + p->unk01C.z) * 0.5f;
                break;
            }
        }
    } else if (p->unk108 == hit && p->time < 0.1f) {
        hit = 0;
    }
    if (p->time > 3.0f) {
        emitterDisable(p->unk0E8[0]);
        emitterHandleRelease(&p->unk0E8[0]);
        sub_DC550(p);
        return;
    }
    if (hit) {
        int kind = hit->kind;
        float x = at.x - p->unk01C.x;
        float y = at.y - p->unk01C.y;
        float z = at.z - p->unk01C.z;

        p->unk0F4 += z * z + y * y + x * x;
        sub_E9FE0(p, p->type, hit, &at, &normal, &normal, p->unk108);
        if (kind == 8)
            sub_DC5D0(p);
        sub_B91F0(&damage);
        shotDefFromShooter(&damage, (int *)p);
        damage.target = hit;
        damage.position = &at;
        damage.unk2C = &normal;
        damage.direction = &p->way;
        damage.unk34 = p->unk088;
        damage.unk48 = 0;
        damage.unk4C = 0.85f;
        damage.unk50 = 4.0f;
        damage.unk24 = 0;
        damage.type = 36;
        damage.amount = 0.8f;
        sub_BD0F0(&damage);
        emitterDisable(p->unk0E8[0]);
        emitterHandleRelease(&p->unk0E8[0]);
        sub_DC550(p);
    } else {
        p->unk01C.x += step.x;
        p->unk01C.y += step.y;
        p->unk01C.z += step.z;
        p->muzzle.x += p->unk070.x * speed;
        p->muzzle.y += p->unk070.y * speed;
        p->muzzle.z += p->unk070.z * speed;
        p->pos.x += p->unk07C.x * speed;
        p->pos.y += p->unk07C.y * speed;
        p->pos.z += p->unk07C.z * speed;
        p->unk0F4 += speed * speed;
        emitterSetPos(p->unk0E8[0], &p->muzzle);
    }
}

#define BRIGHT F32(p, 0x200)
#define PHASE F32(p, 0x1E4)
#define MIRROR F32(p, 0x1FC)    /* 0 to 1: how much of it comes back (a guess) */

/* a beam that stays: it flickers, hurts what it falls on, and a mirror (material 2 with a flag of the model, a guess) throws it back */
void sub_EBB00(Projectile *p)
{
    int back = 0;
    Vec3 step, normal;
    Damage damage;
    RayHit ray;
    PropHits hits;
    float x, y, z;

    if (dword_4E7944 < 1)
        return;
    p->unk0A0 = 0;
    BRIGHT = ((dword_7A38A0[(SINE_INDEX(p->time * 12.566371f) + 512) & 0x7FF] + 0.5f) * 0.15f
              + (dword_7A38A0[SINE_INDEX(p->time * 16.336281f) & 0x7FF] + 0.5f) * 0.1f
              + (dword_7A38A0[SINE_INDEX(p->time * 10.367256f) & 0x7FF] + 0.5f) * 0.2f) + 0.5f;
    if (BRIGHT < 0.0f)
        BRIGHT = 0.0f;
    if (BRIGHT > 1.0f)
        BRIGHT = 1.0f;
    p->unk1DC = syncRand() * 2.3283064e-10f;
    S32(p, 0x1F0) = syncRand() % 127;
    step.x = (p->way.x * 50.0f);
    step.y = (p->way.y * 50.0f);
    step.z = (p->way.z * 50.0f);
    p->unk1A0.x = p->unk01C.x + step.x;
    p->unk1A0.y = p->unk01C.y + step.y;
    p->unk1A0.z = p->unk01C.z + step.z;
    hits.count = 0;
    hits.stop = 0;
    p->unk0A0 = sub_DCB80(p, &step, &p->unk1A0, &normal, &hits);
    if (hits.count > 0)
        sub_DCEF0(p, &hits);
    x = p->unk1A0.x - p->unk01C.x;
    y = p->unk1A0.y - p->unk01C.y;
    z = p->unk1A0.z - p->unk01C.z;
    p->unk0F4 = z * z + y * y + x * x;
    if (p->unk0A0) {
        rayHitGet(&ray);
        if (p->unk0A0->kind != 2 && p->unk108) {
            switch (p->unk108->kind) {
            case 512:
                p->unk108->unk0E4 = 1.5f;
                break;
            case 8:
                if (p->unk108->player && S32(p->unk108->player, 0x58C) == 13)
                    F32(p->unk108->player, 0x63C) = 1.5f;
                break;
            }
        }
        if (p->unk0A0->kind == 8) {
            sub_11E7B0(p->unk0A0, 1.5f, &p->unk1A0);
            sub_DC5D0(p);
        }
        if ((p->unk108 && !(syncRand() & 3)) || (!p->unk108 && !(syncRand() % 20)))
            sub_E9FE0(p, p->type, p->unk0A0, &p->unk1A0, &normal, &normal, p->unk108);
        sub_B91F0(&damage);
        shotDefFromShooter(&damage, (int *)p);
        damage.target = p->unk0A0;
        damage.position = &p->unk1A0;
        damage.unk2C = &normal;
        damage.direction = &p->way;
        damage.unk34 = p->unk088;
        sub_BD0F0(&damage);
        if (p->unk10C && ray.unk08 == 2 && (p->unk0A0->def->flags & 0x8000)) {
            Vec3 dir, other;

            dir.x = p->way.x * -1.0f;
            dir.y = p->way.y * -1.0f;
            dir.z = p->way.z * -1.0f;
            other.x = 0.0f - normal.x;
            other.y = 0.0f - normal.y;
            other.z = 0.0f - normal.z;
            sub_B91F0(&damage);
            shotDefFromShooter(&damage, (int *)p);
            damage.target = p->unk10C;
            damage.unk24 = 19;
            damage.position = &p->unk01C;
            damage.unk2C = &other;
            damage.direction = &dir;
            damage.unk34 = p->unk088;
            sub_BD0F0(&damage);
            back = 1;
        }
    } else {
        p->unk1A0.x = p->unk01C.x + step.x;
        p->unk1A0.y = p->unk01C.y + step.y;
        p->unk1A0.z = p->unk01C.z + step.z;
    }
    {
        float old = PHASE;

        PHASE = old - ((syncRand() * 2.3283064e-10f) * 3.0f + 6.0f) * (1.0f / dword_4E8CEC) * dword_4E794C;
    }
    while (PHASE < 0.0f)
        PHASE += 1.0f;
    F32(p, 0x1F4) += dword_4E794C * 0.10471976f;
    F32(p, 0x1F8) -= dword_4E794C * 0.10471976f;
    if (back) {
        MIRROR += (1.0f / dword_4E8CEC) * dword_4E794C * 6.0f;
        if (MIRROR > 1.0f)
            MIRROR = 1.0f;
    } else {
        MIRROR -= (1.0f / dword_4E8CEC) * dword_4E794C;
        if (MIRROR < 0.0f)
            MIRROR = 0.0f;
    }
}

/* the same beam from a place on a wall, with the two directions across it */
void sub_EC120(Projectile *p)
{
    int back = 0;
    Vec3 step, normal;
    Damage damage;
    RayHit ray;
    PropHits hits;
    float x, y, z;

    if (dword_4E7944 < 1)
        return;
    if ((g_gameFlags & 0x200) && p->time > 0.35f) {
        sub_DC550(p);
        return;
    }
    p->unk0A0 = 0;
    BRIGHT = ((dword_7A38A0[(SINE_INDEX(p->time * 12.566371f) + 512) & 0x7FF] + 0.5f) * 0.15f
              + (dword_7A38A0[SINE_INDEX(p->time * 16.336281f) & 0x7FF] + 0.5f) * 0.1f
              + (dword_7A38A0[SINE_INDEX(p->time * 10.367256f) & 0x7FF] + 0.5f) * 0.2f) + 0.5f;
    if (BRIGHT < 0.0f)
        BRIGHT = 0.0f;
    if (BRIGHT > 1.0f)
        BRIGHT = 1.0f;
    p->unk1DC = syncRand() * 2.3283064e-10f;
    S32(p, 0x1F0) = syncRand() % 127;
    step.x = (p->way.x * 50.0f);
    step.y = (p->way.y * 50.0f);
    step.z = (p->way.z * 50.0f);
    p->unk1A0.x = p->unk01C.x + step.x;
    p->unk1A0.y = p->unk01C.y + step.y;
    p->unk1A0.z = p->unk01C.z + step.z;
    hits.count = 0;
    hits.stop = 0;
    p->unk0A0 = sub_DCB80(p, &step, &p->unk1A0, &normal, &hits);
    if (hits.count > 0)
        sub_DCEF0(p, &hits);
    x = p->unk1A0.x - p->unk01C.x;
    y = p->unk1A0.y - p->unk01C.y;
    z = p->unk1A0.z - p->unk01C.z;
    p->unk0F4 = z * z + y * y + x * x;
    if (p->unk0A0) {
        rayHitGet(&ray);
        if (p->unk0A0->kind == 8)
            sub_DC5D0(p);
        if ((p->unk108 && !(syncRand() & 3)) || (!p->unk108 && !(syncRand() % 20)))
            sub_E9FE0(p, p->type, p->unk0A0, &p->unk1A0, &normal, &normal, p->unk108);
        sub_B91F0(&damage);
        shotDefFromShooter(&damage, (int *)p);
        damage.target = p->unk0A0;
        damage.position = &p->unk1A0;
        damage.unk2C = &normal;
        damage.direction = &p->way;
        damage.unk34 = p->unk088;
        sub_BD0F0(&damage);
        if (p->unk10C && ray.unk08 == 2 && (p->unk0A0->def->flags & 0x8000)) {
            Vec3 dir, other;

            dir.x = 0.0f - p->surface.x;
            dir.y = 0.0f - p->surface.y;
            dir.z = 0.0f - p->surface.z;
            other.x = 0.0f - normal.x;
            other.y = 0.0f - normal.y;
            other.z = 0.0f - normal.z;
            sub_B91F0(&damage);
            shotDefFromShooter(&damage, (int *)p);
            damage.target = p->unk10C;
            damage.unk24 = 19;
            damage.position = &p->unk01C;
            damage.unk2C = &other;
            damage.direction = &dir;
            damage.unk34 = p->unk088;
            sub_BD0F0(&damage);
            back = 1;
        }
    } else {
        p->unk1A0.x = p->unk01C.x + step.x;
        p->unk1A0.y = p->unk01C.y + step.y;
        p->unk1A0.z = p->unk01C.z + step.z;
    }
    {
        float old = PHASE;

        PHASE = old - ((syncRand() * 2.3283064e-10f) * 3.0f + 6.0f) * (1.0f / dword_4E8CEC) * dword_4E794C;
    }
    while (PHASE < 0.0f)
        PHASE += 1.0f;
    F32(p, 0x1F4) += dword_4E794C * 0.10471976f;
    F32(p, 0x1F8) -= dword_4E794C * 0.10471976f;
    if (back) {
        MIRROR += (1.0f / dword_4E8CEC) * dword_4E794C * 6.0f;
        if (MIRROR > 1.0f)
            MIRROR = 1.0f;
    } else {
        MIRROR -= (1.0f / dword_4E8CEC) * dword_4E794C;
        if (MIRROR < 0.0f)
            MIRROR = 0.0f;
    }
    if (ABSF(p->surface.y) >= 0.707f) {
        CROSS_AXIS(&p->side, &p->surface, 0.0f, 0.0f, 1.0f);
    } else {
        CROSS_AXIS(&p->side, &p->surface, 0.0f, 1.0f, 0.0f);
    }
    p->up.x = (p->side.y * p->surface.z) - (p->surface.y * p->side.z);
    p->up.y = (p->surface.x * p->side.z) - (p->side.x * p->surface.z);
    p->up.z = (p->side.x * p->surface.y) - (p->side.y * p->surface.x);
}

void  sub_DC2B0(Projectile *p, int i);
void  sub_124EA0(ChrFx *fx, int by);

#define RADIANS(a) ((a) * 0.017453292f)
#define PLACE (&FIELD(Vec3, p, 0x160))      /* where it sticks, seen from its owner; the direction is in unk16C */

/* one that sticks to somebody fades away after a while. 1: it is gone */
static int sub_E2ED0(Projectile *p, Prop *prop)
{
    if ((p->type == 32 || p->type == 33) && prop->state) {
        float left;

        prop->unk1A4 -= dword_4E7944;
        left = (float)prop->unk1A4;
        if (dword_4E8CEC * 1.5f >= left)
            objSetTint(prop->obj, 15, -1, -1, (unsigned char)(left * 127.0f / (dword_4E8CEC * 1.5f)));
        if (prop->unk1A4 <= 0) {
            p->owner = 0;
            p->part = -1;
            propFree(prop);
            return 1;
        }
    }
    return 0;
}

/* mines and other things that are thrown and stick to what they hit; without a speed they go along with their owner */
void sub_EAD10(Projectile *p)
{
    Pickup *mine = p->prop->pickup;

    if (!dword_4E7944)
        return;
    if (p->way.x == 0.0f && p->way.y == 0.0f && p->way.z == 0.0f) {
        Prop *owner;

        p->prop->flags018 |= 2;
        owner = p->owner;
        if (owner && !sub_E2ED0(p, p->prop)) {
            Vec3 place, normal;
            Mtx m;

            p->prop->roomNum = p->owner->roomNum;
            place.x = PLACE->x;
            place.y = PLACE->y;
            place.z = PLACE->z;
            normal.x = p->unk16C.x;
            normal.y = p->unk16C.y;
            normal.z = p->unk16C.z;
            if (p->part >= 0) {
                sub_1531D0(&m, owner->obj->mtx + p->part * 16);
                matTransformPoint(&m, &place);
                m.m[3][0] = 0.0f;
                m.m[3][1] = 0.0f;
                m.m[3][2] = 0.0f;
                matTransformPoint(&m, &normal);
            }
            if (owner->unk032 == 2)
                sub_151790(&m, owner->pos.x, owner->pos.y, owner->pos.z, RADIANS(owner->unk0C0), RADIANS(owner->heading), RADIANS(owner->unk0C8));
            else
                sub_1534E0(&m, owner->pos.x, owner->pos.y, owner->pos.z, RADIANS(owner->heading));
            matTransformPoint(&m, &place);
            m.m[3][0] = 0.0f;
            m.m[3][1] = 0.0f;
            m.m[3][2] = 0.0f;
            matTransformPoint(&m, &normal);
            p->unk01C.x = place.x;
            p->unk01C.y = place.y;
            p->unk01C.z = place.z;
            p->surface.x = normal.x;
            p->surface.y = normal.y;
            p->surface.z = normal.z;
            if (p->prop) {
                p->prop->pos.x = p->unk01C.x;
                p->prop->pos.y = p->unk01C.y;
                p->prop->pos.z = p->unk01C.z;
                p->prop->heading = -DEGREES((float)atan2(-normal.z, -normal.x)) - 90.0f;
                p->prop->unk0C0 = DEGREES((float)atan2(-normal.y, (float)sqrt((normal.z * normal.z) + (normal.x * normal.x))));
            }
        }
    } else {
        Vec3 normal, at, place, step, up;
        float speed;
        Prop *hit;
        RayHit ray;
        PropHits hits;
        Mtx turn;
        Damage damage;

        up.x = 0.0f;
        up.y = 0.0f;
        up.z = 1.0f;
        p->prop->flags018 |= 2;
        step.x = p->way.x * dword_4E794C;
        step.y = p->way.y * dword_4E794C;
        step.z = p->way.z * dword_4E794C;
        matFromEuler(&turn, RADIANS(p->prop->unk0C0), RADIANS(p->prop->heading), RADIANS(p->prop->unk0C8));
        matTransformPoint(&turn, &up);
        hits.count = 0;
        hits.stop = 0;
        hit = sub_DCB80(p, &step, &at, &normal, &hits);
        rayHitGet(&ray);
        if (hits.count > 0)
            sub_DCEF0(p, &hits);
        if (hit) {
            Vec3 dir;
            RoomMesh *parts;
            float x, y, z;

            speed = sqrtf(p->way.x * p->way.x + p->way.y * p->way.y + p->way.z * p->way.z);
            place.x = at.x;
            place.y = at.y;
            place.z = at.z;
            dir.x = p->way.x;
            dir.y = p->way.y;
            dir.z = p->way.z;
            dir.x = (1.0f / speed) * dir.x;
            dir.y = (1.0f / speed) * dir.y;
            dir.z = (1.0f / speed) * dir.z;
            x = at.x - p->unk01C.x;
            y = at.y - p->unk01C.y;
            z = at.z - p->unk01C.z;
            p->unk0F4 += z * z + y * y + x * x;
            if (hit->kind == 2) {
                p->owner = 0;
                p->part = -1;
                S32(mine, 0xC0) = 2;
            } else if (hit->kind == 8) {
                Chr *chr = hit->chr;

                parts = (RoomMesh *)hit->obj->model - hit->obj->model->numParts;
                sub_DC5D0(p);
                if (p->type == 32 && byte_7DE455 != 10 && !(g_gameFlags & 0x40)) {
                    int by = -1;

                    if (p->target)
                        by = p->target->index;
                    if (!p->target || !(g_gameFlags & 1) || p->target->team != chr->team || (g_gameFlags & 8))
                        sub_124EA0(&chr->fx, by);
                }
                if ((p->type == 32 || p->type == 33) && sub_278040(chr)) {
                    p->prop->state = 1;
                    p->prop->unk1A4 = dword_4E8CEC * 15;
                }
                sub_217B0(3257, &at);
                sub_E9FE0(p, p->type, hit, &at, &normal, &normal, p->unk108);
                p->unk01C.x = normal.x + at.x;
                p->unk01C.y = normal.y + at.y;
                p->unk01C.z = normal.z + at.z;
                step.x = 0.0f - normal.x;
                step.y = 0.0f - normal.y;
                step.z = 0.0f - normal.z;
                sub_D9760(hit, &p->unk01C, &step, 0, 1, &at, &normal, 0);
                p->owner = hit;
                hit->flags |= 0x10000;
                p->part = parts[sub_D6A80()].matrix;
                if (p->part < 0 && parts[sub_D6A80()].parent >= 0)
                    p->part = parts[parts[sub_D6A80()].parent].matrix;
                if (p->part < 0 && parts[sub_D6A80()].child >= 0)
                    p->part = parts[parts[sub_D6A80()].child].matrix;
                if (!(hit->flags & 0x200000))
                    p->part = -1;
                if (hit->chr->index >= g_numPlayers) {
                    Damage first;

                    sub_B91F0(&first);
                    shotDefFromShooter(&first, (int *)p);
                    first.target = hit;
                    first.position = &p->unk01C;
                    first.unk2C = &normal;
                    first.direction = &dir;
                    first.unk34 = speed;
                    sub_160020(hit, 0, &first);
                }
                S32(mine, 0xC0) = 1;
            } else {
                RayHit where;

                parts = (RoomMesh *)hit->obj->model - hit->obj->model->numParts;
                rayHitGet(&where);
                p->owner = hit;
                p->owner->flags |= 0x10000;
                if (where.part >= 0)
                    p->part = parts[where.part].matrix;
                sub_FFC50(0, &at);
                S32(mine, 0xC0) = 2;
            }
            if (p->owner) {
                Mtx m, inverse;

                if (hit->unk032 == 2)
                    matFromEuler(&m, RADIANS(hit->unk0C0), RADIANS(hit->heading), RADIANS(hit->unk0C8));
                else
                    sub_153440(&m, RADIANS(hit->heading));
                at.x -= hit->pos.x;
                at.y -= hit->pos.y;
                at.z -= hit->pos.z;
                normal.x = up.x;
                normal.y = up.y;
                normal.z = up.z;
                matInvertAffine((float *)&inverse, (float *)&m);
                matTransformPoint(&inverse, &at);
                matTransformPoint(&inverse, &normal);
                if (p->part >= 0) {
                    sub_1531D0(&m, hit->obj->mtx + p->part * 16);
                    at.x -= m.m[3][0];
                    at.y -= m.m[3][1];
                    at.z -= m.m[3][2];
                    m.m[3][0] = 0.0f;
                    m.m[3][1] = 0.0f;
                    m.m[3][2] = 0.0f;
                    matInvertAffine((float *)&inverse, (float *)&m);
                    matTransformPoint(&inverse, &at);
                    matTransformPoint(&inverse, &normal);
                }
                normalise(&normal);
                PLACE->x = at.x;
                PLACE->y = at.y;
                PLACE->z = at.z;
                p->unk16C.x = normal.x;
                p->unk16C.y = normal.y;
                p->unk16C.z = normal.z;
            }
            if (ray.unk08 == 2) {
                p->unk01C.x = place.x;
                p->unk01C.y = place.y;
                p->unk01C.z = place.z;
            } else if (p->owner) {
                PLACE->x += p->unk16C.x * 0.075f;
                PLACE->y += p->unk16C.y * 0.075f;
                PLACE->z += p->unk16C.z * 0.075f;
                p->unk01C.x = place.x;
                p->unk01C.y = place.y;
                p->unk01C.z = place.z;
            } else {
                p->unk01C.x = up.x * 0.075f + place.x;
                p->unk01C.y = up.y * 0.075f + place.y;
                p->unk01C.z = up.z * 0.075f + place.z;
            }
            fxSetPos(p->fx[2], &p->unk01C);
            sub_DC2B0(p, 2);
            p->surface.x = normal.x;
            p->surface.y = normal.y;
            p->surface.z = normal.z;
            p->way.x = 0.0f;
            p->way.y = 0.0f;
            p->way.z = 0.0f;
            p->prop->pos.x = p->unk01C.x;
            p->prop->pos.y = p->unk01C.y;
            p->prop->pos.z = p->unk01C.z;
            sub_E94E0(p, hit->kind, &at, 6.0f);
            sub_B91F0(&damage);
            shotDefFromShooter(&damage, (int *)p);
            damage.target = hit;
            damage.position = &p->unk01C;
            damage.unk2C = &normal;
            damage.direction = &dir;
            damage.unk34 = speed;
            sub_BD0F0(&damage);
            return;
        }
        if (!p->fx[2]) {
            p->fx[2] = sub_101660(&p->fx[2], 10, 0, &p->unk01C, 0xFFFF);
            fxSetConeAngle(p->fx[2], 5.0f);
        }
        p->unk01C.x += step.x;
        p->unk01C.y += step.y;
        p->unk01C.z += step.z;
        p->unk0F4 += step.z * step.z + step.y * step.y + step.x * step.x;
        p->way.y += (-0.1f / dword_4E8CEC) * dword_4E794C;
        p->way.x *= 0.99f;
        p->way.y *= 0.99f;
        p->way.z *= 0.99f;
        fxSetPos(p->fx[2], &p->unk01C);
        if (p->prop) {
            p->prop->heading = -DEGREES((float)atan2(p->way.z, p->way.x)) - 90.0f;
            p->prop->unk0C0 = DEGREES((float)atan2(p->way.y, (float)sqrt((p->way.z * p->way.z) + (p->way.x * p->way.x))));
            p->prop->pos.x = p->unk01C.x;
            p->prop->pos.y = p->unk01C.y;
            p->prop->pos.z = p->unk01C.z;
        }
    }
}

extern float dword_4DFB20[2];       /* where the thin beginning of the beam ends: for others, for who holds it */
extern float dword_4DFB28[2];       /* degrees of its two sheets */

/* the view is that of who holds it */
static __forceinline int inHolderView(Projectile *p)
{
    int num = -1;

    if (p->unk108 && p->unk108->player && p->unk108->player->view)
        num = p->unk108->player->view->num;
    return dword_7B0CC0->num == num && (dword_7B0CC0->flags & 4);
}

/* is a place, as matTransformPoint4 gives it, inside the picture? That the original has a function for it is a guess (the registers in sub_E6B30 fit only so; sub_E3730 matches only with the test written out) */
static __inline int inView(float x, float y, float z, float w)
{
    return x >= 0.0f - w && x <= w && y >= 0.0f - w && y <= w && z >= 0.0f - w && z <= w;
}

/* the glow where a beam starts: a coloured one and a small white one */
static void sub_E3730(Projectile *p, float a)
{
    float rest = 1.0f - MIRROR;
    int texture = texGetId(841);
    float bright = a * BRIGHT;
    int width = g_texTable->info[texture].width;
    int height = g_texTable->info[texture].height;
    unsigned int colour, white, red, green, blue;
    int i;
    Vec3 *from;

    red = (unsigned int)(rest * 127.0f + MIRROR * 15.0f);
    green = (unsigned int)(rest * 15.0f + MIRROR * 15.0f);
    blue = (unsigned int)(MIRROR * 127.0f + rest * 15.0f);
    colour = ((((((unsigned int)(bright * 63.0f) << 8) | red) << 8) | green) << 8) | blue;
    white = ((unsigned int)(bright * 127.0f) << 24) | 0xFFFFFF;
    if (inHolderView(p))
        from = &p->muzzle;
    else
        from = &p->pos;
    for (i = 0; i < 2; i++) {
        float scale = 600.0f;
        float size;
        Vec3 at;
        Vec4 v;

        if (i)
            scale = 150.0f;
        size = dword_7B0CC0->unk268 * scale;
        at.x = from->x;
        at.y = from->y;
        at.z = from->z;
        matTransformPoint4(dword_7B0CC0->mtx20C, &at, &v);
        if (v.x >= 0.0f - v.w && v.x <= v.w && v.y >= 0.0f - v.w && v.y <= v.w && v.z >= 0.0f - v.w && v.z <= v.w) {
            float inv = 1.0f / v.w;
            unsigned int c = i == 0 ? colour : white;
            float half = inv * size;
            Vec3 a, b, c1, d;
            float sine, cosine;

            if (half > 512.0f)
                half = 512.0f;
            v.x *= inv;
            v.y *= inv;
            v.z *= inv;
            at.x = dword_7E71C8->halfWidth * v.x + dword_7E71C8->cx;
            at.y = ((float)(-dword_7E71C8->halfHeight) * v.y) + dword_7E71C8->cy;
            at.z = v.z;
            sub_1ED50(texture);
            sine = half * dword_7A38A0[0];         /* of the angle 0 */
            cosine = half * dword_7A38A0[512];
            a.x = cosine + at.x;
            a.y = sine + at.y;
            a.z = at.z;
            b.x = sine + at.x;
            b.y = at.y - cosine;
            b.z = at.z;
            c1.x = at.x - sine;
            c1.y = cosine + at.y;
            c1.z = at.z;
            d.x = at.x - cosine;
            d.y = at.y - sine;
            d.z = at.z;
            sub_167B0(width, height, c, &a, &b, &c1, &d);
        }
    }
}

/* the beam: two sheets that turn round it, thin at both ends */
void sub_E40E0(Projectile *p)
{
    int texture = texGetId(834);
    int own = inHolderView(p);
    float rest = 1.0f - MIRROR;
    float length;
    Vec3 *from, *dir;
    unsigned int rgb, argb;
    int count, i, j;

    if (own) {
        length = F32(p, 0x1E8);
        from = &p->muzzle;
        dir = &p->unk070;
    } else {
        length = F32(p, 0x1EC);
        from = &p->pos;
        dir = &p->unk07C;
    }
    sub_19650(2);
    sub_19D70(2);
    sub_E3730(p, 1.0f);
    rgb = (((((unsigned int)(rest * 247.0f + MIRROR * 15.0f)) << 8) | (unsigned int)(MIRROR * 47.0f + rest * 63.0f)) << 8) | (unsigned int)(MIRROR * 255.0f + rest * 63.0f);
    argb = (S32(p, 0x1F0) << 24) | rgb;
    if (length > 0.0f) {
        Vec3 side, up;

        if (ABSF(dir->y) >= 0.707f) {
            CROSS_AXIS(&side, dir, 0.0f, 0.0f, 1.0f);
        } else {
            CROSS_AXIS(&side, dir, 0.0f, 1.0f, 0.0f);
        }
        cross(&up, &side, dir);
        if (dword_4DFB20[own] >= length)
            count = 2;
        else if (length < 50.0f)
            count = 3;
        else
            count = 4;
        sub_1C6F0((Mtx *)dword_7B0CC0->mtx208);
        for (i = 0; i < 2; i++) {
            int index = SINE_INDEX(dword_4DFB28[i] * 0.017453292f + p->time * 4.0f + p->unk1DC);
            float cosine = dword_7A38A0[(index + 512) & 0x7FF];
            float sine = dword_7A38A0[index & 0x7FF];
            float start = i * 0.5f + PHASE;

            sub_1CD90(2, 0x92, 0, count * 2, texture);
            for (j = 0; j < count; j++) {
                int end = j == 0 || j == 3;
                float along = 0.0f;
                float u, width, across;
                unsigned int colour;
                Vec3 at, out, back;

                if (j == 0)
                    along = 0.0f;
                else if (j == count - 1)
                    along = length;
                else if (j == 1)
                    along = dword_4DFB20[own];
                else if (j == 2)
                    along = 48.0f;
                u = along * 0.2f + start;
                if (end) {
                    width = 0.05f;
                    colour = rgb;
                } else {
                    width = 0.25f;
                    colour = argb;
                }
                across = width * cosine;
                at.x = dir->x * along + from->x;
                at.y = dir->y * along + from->y;
                at.z = dir->z * along + from->z;
                out.x = (across * side.x) + ((width * sine) * up.x) + at.x;
                out.y = (across * side.y) + ((width * sine) * up.y) + at.y;
                out.z = (across * side.z) + ((width * sine) * up.z) + at.z;
                back.x = at.x - (across * side.x) - ((width * sine) * up.x);
                back.y = at.y - (across * side.y) - ((width * sine) * up.y);
                back.z = at.z - (across * side.z) - ((width * sine) * up.z);
                PUT_FLOAT(out.x);
                PUT_FLOAT(out.y);
                PUT_FLOAT(out.z);
                PUT_INT(colour);
                PUT_FLOAT(u);
                PUT_FLOAT(0.0f);
                PUT_FLOAT(back.x);
                PUT_FLOAT(back.y);
                PUT_FLOAT(back.z);
                PUT_INT(colour);
                PUT_FLOAT(u);
                PUT_FLOAT(1.0f);
            }
            sub_1D380();
        }
    }
}

Fx   *sub_102880(Fx **handle, int flags, Vec3 *pos, int playerMask);
void  sub_12B9D0(Fx *fx, float length, int kind, int colour);
void  sub_12BDC0(Fx *fx, Vec3 *from, Vec3 *to, Vec3 *ahead, float light, Vec3 *side, Vec3 *up);
void  sub_1FD570(int room, Vec3 *pos, Vec3 *normal);

#define STREAK_COLOUR(c) (((((c)[2] & 0xFF) << 8 | ((c)[1] & 0xFF)) << 8) | ((c)[0] & 0xFF))

#define LENGTH_SQ(v) (((v).x * (v).x) + ((v).y * (v).y) + ((v).z * (v).z))

/* what flies along the beam, up to three streaks, and up to two more while it falls on something */
void sub_E3B00(Projectile *p)
{
    Vec3 *from, *dir;
    Vec3 side, up;
    float inv;
    int along, atEnd;
    int i;
    int own = inHolderView(p);

    from = own ? &p->muzzle : &p->pos;
    dir = own ? &p->unk070 : &p->unk07C;
    along = 0;
    atEnd = 0;
    if (dword_4E7944 < 1)
        return;
    p->unk01C.x = p->unk040.x;
    p->unk01C.y = p->unk040.y;
    p->unk01C.z = p->unk040.z;
    p->muzzle.x = p->unk04C.x;
    p->muzzle.y = p->unk04C.y;
    p->muzzle.z = p->unk04C.z;
    p->pos.x = p->unk058.x;
    p->pos.y = p->unk058.y;
    p->pos.z = p->unk058.z;
    p->unk07C.x = p->unk1A0.x - p->pos.x;
    p->unk07C.y = p->unk1A0.y - p->pos.y;
    p->unk07C.z = p->unk1A0.z - p->pos.z;
    p->unk1EC = sqrtf(LENGTH_SQ(p->unk07C));
    inv = 1.0f / p->unk1EC;
    p->unk07C.x *= inv;
    p->unk07C.y *= inv;
    p->unk07C.z *= inv;
    if (p->unk108 && p->unk108->player) {
        p->unk070.x = p->unk1A0.x - p->muzzle.x;
        p->unk070.y = p->unk1A0.y - p->muzzle.y;
        p->unk070.z = p->unk1A0.z - p->muzzle.z;
        p->unk1E8 = sqrtf(LENGTH_SQ(p->unk070));
        inv = 1.0f / p->unk1E8;
        p->unk070.x *= inv;
        p->unk070.y *= inv;
        p->unk070.z *= inv;
    } else {
        p->unk1E8 = p->unk1EC;
        p->unk070.x = p->unk07C.x;
        p->unk070.y = p->unk07C.y;
        p->unk070.z = p->unk07C.z;
    }
    if (ABSF(dir->y) >= 0.707f) {
        CROSS_AXIS(&side, dir, 0.0f, 0.0f, 1.0f);
    } else {
        CROSS_AXIS(&side, dir, 0.0f, 1.0f, 0.0f);
    }
    up.x = side.y * dir->z - side.z * dir->y;
    up.y = side.z * dir->x - side.x * dir->z;
    up.z = dir->y * side.x - side.y * dir->x;
    if (sub_1CDAE0() <= 2 && !netIsActive()) {
        atEnd = 2;
        if (p->unk100 == 1) {
            along = 3;
            atEnd = 2;
        }
    }
    for (i = 0; i < along; i++) {
        if (!p->fx[i]) {
            float size = (syncRand() * 2.3283064e-10f + 1.0f) * 0.2f;
            int colour[3];              /* red, green, blue */
            int kind;

            if (p->type == 25) {
                kind = syncRand() % 3 ? 4 : 5;
                colour[0] = 0xFF;
                colour[1] = syncRand() % 63;
                colour[2] = syncRand() & 0x2F;
            } else {
                kind = syncRand() % 3 ? 0 : 1;
                colour[0] = syncRand() & 0x2F;
                colour[1] = syncRand() % 63;
                colour[2] = 0xFF;
            }
            p->fx[i] = sub_102880(&p->fx[i], 0, from, 0xFFFF);
            sub_12B9D0(p->fx[i], size, kind, STREAK_COLOUR(colour));
        }
        if (p->fx[i])
            sub_12BDC0(p->fx[i], from, &p->unk1A0, dir, p->unk1FC, &side, &up);
    }
    for (i = along; i < along + atEnd; i++) {
        if (p->unk0A0 && !p->fx[i]) {
            float size = randomFloat() * 0.6f + 1.0f;
            int colour[3];              /* red, green, blue */
            int kind;

            if (p->type == 25) {
                colour[0] = 0xFF;
                colour[1] = syncRand() % 63;
                colour[2] = syncRand() & 0x2F;
                kind = 6;
            } else {
                colour[0] = syncRand() & 0x2F;
                colour[1] = syncRand() % 63;
                colour[2] = 0xFF;
                kind = 2;
            }
            p->fx[i] = sub_102880(&p->fx[i], 0, from, 0xFFFF);
            sub_12B9D0(p->fx[i], size, kind, STREAK_COLOUR(colour));
        }
        if (p->fx[i])
            sub_12BDC0(p->fx[i], from, &p->unk1A0, dir, p->unk1FC, &side, &up);
    }
}

/* the beam of a mounted gun is over for this tick (a guess) */
static __forceinline void beamEnds(Projectile *p)
{
    if (p->unk108 && p->unk108->kind == 512)
        ((Unit *)p->unk108->data)->gun->charge = 0.0f;
}

static __forceinline float clampUnit(float x)
{
    return x > 1.0f ? 1.0f : x < 0.0f ? 0.0f : x > 1.0f ? 1.0f : x;
}

#define WAVE(rate) (dword_7A38A0[SINE_INDEX(p->time * (rate)) & 0x7FF] + 0.5f)
#define WAVE_COS(rate) (dword_7A38A0[(SINE_INDEX(p->time * (rate)) + 512) & 0x7FF] + 0.5f)

/* the beam, each tick: the bolt at its tip flies on and hurts what it meets; it is over after 50 metres */
void sub_E4800(Projectile *p)
{
    PropHits hits;
    RayHit ray;
    Damage damage;
    Vec3 pos, normal, step;
    float ahead;

    if (dword_4E7944 == 0)
        return;
    p->unk0A0 = 0;
    p->unk200 = clampUnit(WAVE_COS(12.566371f) * 0.15f + WAVE(16.336281f) * 0.1f + WAVE(10.367256f) * 0.2f + 0.5f);
    p->unk1DC = syncRand() * 2.3283064e-10f;
    p->unk1F0 = syncRand() % 127;
    if (!p->unk150) {
        ((Unit *)p->unk108->data)->gun->charge = 0.0f;
        p->unk150 = 1;
    }
    ahead = p->time * 60.0f;
    p->unk01C.x = p->way.x * ahead + p->unk040.x;
    p->unk01C.y = p->way.y * ahead + p->unk040.y;
    p->unk01C.z = p->way.z * ahead + p->unk040.z;
    hits.count = 0;
    hits.stop = 0;
    step.x = ((1.0f / dword_4E8CEC) * dword_4E794C * 60.0f) * p->way.x;
    step.y = ((1.0f / dword_4E8CEC) * dword_4E794C * 60.0f) * p->way.y;
    step.z = ((1.0f / dword_4E8CEC) * dword_4E794C * 60.0f) * p->way.z;
    p->unk0A0 = sub_DCB80(p, &step, &pos, &normal, &hits);
    if (!p->unk0A0) {
        float dx, dy, dz;

        p->unk01C.x += step.x;
        p->unk01C.y += step.y;
        p->unk01C.z += step.z;
        dz = p->unk01C.z - p->unk040.z;
        dy = p->unk01C.y - p->unk040.y;
        dx = p->unk01C.x - p->unk040.x;
        if (dx * dx + dy * dy + dz * dz > 2500.0f) {
            beamEnds(p);
            sub_DC550(p);
            return;
        }
    }
    if (hits.count > 0)
        sub_DCEF0(p, &hits);
    if (p->unk0A0) {
        rayHitGet(&ray);
        if (p->unk0A0->kind == 8) {
            sub_46AB0(3503, 40.0f, dword_7E71F0, &p->unk01C);
            sub_DC5D0(p);
        }
        if (!(syncRand() & 15))
            sub_100AA0(0, 54, FAR_AWAY, &p->unk01C, &normal, 0.0f);
        sub_B91F0(&damage);
        shotDefFromShooter(&damage, (int *)p);
        damage.target = p->unk0A0;
        damage.position = &pos;
        damage.unk2C = &normal;
        damage.direction = &p->way;
        damage.unk34 = p->unk088;
        sub_BD0F0(&damage);
        sub_1FD570(p->room, &p->unk01C, &normal);
        beamEnds(p);
        sub_DC550(p);
    }
    if (p->unk1E4 < 1.0f) {
        float speed = (p->unk1E4 * 10.0f) * (p->unk1E4 * 10.0f);

        speed = speed > 0.01f ? speed : 0.01f;
        p->unk1E4 += (((syncRand() * 2.3283064e-10f) * 3.0f + 6.0f) * (1.0f / dword_4E8CEC) * speed) * dword_4E794C;
        p->unk1E4 = clampUnit(p->unk1E4);
    }
    p->unk1F4 += dword_4E794C * 0.10471976f;
    p->unk1F8 -= dword_4E794C * 0.10471976f;
    if (ABSF(p->way.y) >= 0.707f) {
        CROSS_AXIS(&p->side, &p->way, 0.0f, 0.0f, 1.0f);
    } else {
        CROSS_AXIS(&p->side, &p->way, 0.0f, 1.0f, 0.0f);
    }
    p->up.x = (p->side.y * p->way.z) - (p->side.z * p->way.y);
    p->up.y = (p->side.z * p->way.x) - (p->side.x * p->way.z);
    p->up.z = (p->way.y * p->side.x) - (p->side.y * p->way.x);
    p->unk1A0.x = p->way.x * 50.0f + p->unk040.x;
    p->unk1A0.y = p->way.y * 50.0f + p->unk040.y;
    p->unk1A0.z = p->way.z * 50.0f + p->unk040.z;
}

void  sub_45610(int handle, Vec3 *pos);
void  sub_1609F0(int value);
void  sub_160A10(int value);
void  sub_357F70(int slot, unsigned char *object, int part, float *at);
int   sub_21BB0(int sound, float range, Vec3 *pos);

static void sub_E7BE0(Projectile *p)
{
    sub_160A10((int)p);
}

/* what flies until it hits something, stays in it and goes off after its time (types 14 and 16 to 19; which weapons these are is not known) */
void sub_F39A0(Projectile *p)
{
    Vec3 at, normal, step;
    float fall = -30.0f;
    float speed;
    PropHits hits;
    Prop *hit;
    int i;

    if (p->type == 14)
        fall = -27.0f;
    if (p->prop)
        p->prop->flags018 |= 2;
    if (dword_4E7944 >= 1) {
        if (p->type == 17 && p->time >= 6.0f)
            goto done;
        if (p->type == 19 && p->time >= F32(p, 0x17C)) {
            goto stop;
        }
        if (p->type == 14 && p->time >= 2.4f)
            goto over;
        if (p->unk088 > 0.0f) {
            speed = (1.0f / dword_4E8CEC) * p->unk088 * dword_4E794C;
            p->unk0A4 += (1.0f / dword_4E8CEC) * dword_4E794C;
            if (p->unk0A4 >= 6.0f) {
over:
                sub_DC2B0(p, 0);
                if (p->type == 19) {
stop:
                    if (p->sound >= 0) {
                    sub_45460(p->sound);
                    p->sound = -1;
                    }
                }
done:
                sub_F0430(p, &p->unk01C);
                return;
            }
            step.x = p->way.x * speed;
            step.y = p->way.y * speed;
            step.z = p->way.z * speed;
            if (p->type == 19) {
                if (p->sound < 0)
                    p->sound = sub_21BB0(3390, 15.0f, &p->unk01C);
                else
                    sub_45610(p->sound, &p->unk01C);
            }
            hits.count = 0;
            hits.stop = 0;
            hit = sub_DCB80(p, &step, &at, &normal, &hits);
            if (hits.count > 0)
                sub_DCEF0(p, &hits);
            if (hit) {
                RoomMesh *parts;

                if (p->type == 19) {
                    Prop *old = p->prop;
                    Vec3 rot;

                    rot.x = 0.0f;
                    rot.y = 0.0f;
                    rot.z = 0.0f;
                    p->prop = propCreate(1813, &old->pos, &rot, 0, 0);
                    p->prop->unk032 = 2;
                    p->prop->flags &= ~0x60;
                    p->prop->roomNum = old->roomNum;
                    p->prop->numRooms = old->numRooms;
                    for (i = 0; i < old->numRooms; i++)
                        p->prop->rooms[i] = old->rooms[i];
                    propFree(old);
                }
                if (p->type == 18 || p->type == 16) {
                    Prop *prop = p->prop;

                    prop->obj->shownParts |= 1;
                }
                if (p->type != 14)
                    sub_217B0(3394, &p->unk01C);
                if (hit->kind == 2) {
                    p->owner = 0;
                    p->part = -1;
                    sub_1609F0((int)p);
                    p->atEnd = sub_E7BE0;
                } else if (hit->kind == 8) {
                    parts = (RoomMesh *)hit->obj->model - hit->obj->model->numParts;
                    sub_DC5D0(p);
                    if (!p->target || (netIsActive() && g_players[p->target->index].controller < 0))
                        goto fly;
                    p->unk01C.x = at.x + normal.x;
                    p->unk01C.y = at.y + normal.y;
                    p->unk01C.z = at.z + normal.z;
                    step.x = normal.x * -1.0f;
                    step.y = normal.y * -1.0f;
                    step.z = normal.z * -1.0f;
                    sub_D9760(hit, &p->unk01C, &step, 0, 1, &at, &normal, 0);
                    p->owner = hit;
                    i = sub_D6A80();
                    p->part = parts[i].matrix;
                    p->owner->flags |= 0x10000;
                    if (p->part < 0 && parts[sub_D6A80()].parent >= 0)
                        p->part = parts[parts[sub_D6A80()].parent].matrix;
                    if (p->part < 0 && parts[sub_D6A80()].child >= 0)
                        p->part = parts[parts[sub_D6A80()].child].matrix;
                    if (!(hit->flags & 0x200000))
                        p->part = -1;
                    if (p->target && hit->chr->index >= g_numPlayers) {
                        Damage damage;

                        sub_B91F0(&damage);
                        shotDefFromShooter(&damage, (int *)p);
                        sub_160020(hit, 0, &damage);
                    }
                } else {
                    RayHit where;

                    parts = (RoomMesh *)hit->obj->model - hit->obj->model->numParts;
                    rayHitGet(&where);
                    p->owner = hit;
                    if (where.part >= 0)
                        p->part = parts[where.part].matrix;
                    hit->flags |= 0x10000;
                }
                if (p->prop) {
                    p->prop->unk0C0 = DEGREES((float)atan2(normal.z, normal.y));
                    p->prop->unk0C8 = -DEGREES((float)atan2(normal.x, (float)sqrt((normal.z * normal.z) + (normal.y * normal.y))));
                    p->prop->heading = 0.0f;
                }
                if (p->owner) {
                    Mtx m, inverse;

                    if (hit->unk032 == 2)
                        matFromEuler(&m, RADIANS(hit->unk0C0), RADIANS(hit->heading), RADIANS(hit->unk0C8));
                    else
                        sub_153440(&m, RADIANS(hit->heading));
                    at.x -= hit->pos.x;
                    at.y -= hit->pos.y;
                    at.z -= hit->pos.z;
                    matInvertAffine((float *)&inverse, (float *)&m);
                    matTransformPoint(&inverse, &at);
                    matTransformPoint(&inverse, &normal);
                    if (p->part >= 0) {
                        sub_1531D0(&m, hit->obj->mtx + p->part * 16);
                        at.x -= m.m[3][0];
                        at.y -= m.m[3][1];
                        at.z -= m.m[3][2];
                        m.m[3][0] = 0.0f;
                        m.m[3][1] = 0.0f;
                        m.m[3][2] = 0.0f;
                        matInvertAffine((float *)&inverse, (float *)&m);
                        matTransformPoint(&inverse, &at);
                        matTransformPoint(&inverse, &normal);
                    }
                    normalise(&normal);
                    PLACE->x = at.x;
                    PLACE->y = at.y;
                    PLACE->z = at.z;
                    p->unk16C.x = normal.x;
                    p->unk16C.y = normal.y;
                    p->unk16C.z = normal.z;
                }
                p->unk01C.x = normal.x * 0.015f + at.x;
                p->unk01C.y = normal.y * 0.015f + at.y;
                p->unk01C.z = normal.z * 0.015f + at.z;
                p->surface.x = normal.x;
                p->surface.y = normal.y;
                p->surface.z = normal.z;
                p->way.x = 0.0f;
                p->way.y = 0.0f;
                p->way.z = 0.0f;
                p->unk088 = 0.0f;
                if (p->prop) {
                    p->prop->pos.x = p->unk01C.x;
                    p->prop->pos.y = p->unk01C.y;
                    p->prop->pos.z = p->unk01C.z;
                }
                if (hit->kind == 8)
                    sub_357F70(hit->chr->index, (unsigned char *)p, p->part, &p->unk01C.x);
            } else {
fly:
                p->unk01C.x += step.x;
                p->unk01C.y += step.y;
                p->unk01C.z += step.z;
                p->unk0F4 += speed * speed;
                sub_DC6F0(p, fall);
                for (i = 0; i < dword_4E7944; i++)
                    p->unk088 *= 0.99f;
                if (p->prop) {
                    p->prop->pos.x = p->unk01C.x;
                    p->prop->pos.y = p->unk01C.y;
                    p->prop->pos.z = p->unk01C.z;
                    if (p->type != 19)
                        p->prop->heading += (1.0f / dword_4E8CEC) * dword_4E794C * 360.0f;
                }
            }
        } else if (p->owner) {
            Prop *owner = p->owner;
            Mtx m;

            step.x = PLACE->x;
            step.y = PLACE->y;
            step.z = PLACE->z;
            at.x = p->unk16C.x;
            at.y = p->unk16C.y;
            at.z = p->unk16C.z;
            if (p->part >= 0) {
                sub_1531D0(&m, owner->obj->mtx + p->part * 16);
                matTransformPoint(&m, &step);
                m.m[3][0] = 0.0f;
                m.m[3][1] = 0.0f;
                m.m[3][2] = 0.0f;
                matTransformPoint(&m, &at);
            }
            if (owner->unk032 == 2)
                sub_151790(&m, owner->pos.x, owner->pos.y, owner->pos.z, RADIANS(owner->unk0C0), RADIANS(owner->heading), RADIANS(owner->unk0C8));
            else
                sub_1534E0(&m, owner->pos.x, owner->pos.y, owner->pos.z, RADIANS(owner->heading));
            matTransformPoint(&m, &step);
            m.m[3][0] = 0.0f;
            m.m[3][1] = 0.0f;
            m.m[3][2] = 0.0f;
            matTransformPoint(&m, &at);
            p->unk01C.x = step.x;
            p->unk01C.y = step.y;
            p->unk01C.z = step.z;
            p->surface.x = at.x;
            p->surface.y = at.y;
            p->surface.z = at.z;
            if (p->prop) {
                p->prop->pos.x = p->unk01C.x;
                p->prop->pos.y = p->unk01C.y;
                p->prop->pos.z = p->unk01C.z;
                p->prop->unk0C0 = DEGREES((float)atan2(at.z, at.y));
                p->prop->unk0C8 = -DEGREES((float)atan2(at.x, (float)sqrt((at.z * at.z) + (at.y * at.y))));
                p->prop->heading = 0.0f;
                p->prop->roomNum = owner->roomNum;
                p->prop->numRooms = owner->numRooms;
                for (i = 0; i < owner->numRooms; i++)
                    p->prop->rooms[i] = owner->rooms[i];
            }
        }
        if (p->type == 18)
            sub_F04B0(p, p->unk10C);
    }
    if (p->type == 17) {
        float off = p->time * 2.0f - 0.75f;
        float on = p->time * 2.0f - 1.0f;

        if (on > S32(p, 0x1B4)) {
            S32(p, 0x1B4)++;
            if (S32(p, 0x1B4) < 10) {
                Prop *prop;

                sub_217B0(3391, &p->unk01C);
                prop = p->prop;
                prop->obj->shownParts |= 6;
            }
            if (S32(p, 0x1B4) == 10)
                sub_217B0(3392, &p->unk01C);
        } else if (off > S32(p, 0x1B4)) {
            p->prop->obj->shownParts = 0;
        }
    }
    if (p->type == 18 && (int)(p->time * 0.5f) > S32(p, 0x1B4)) {
        SoundRequest request;

        sub_45390(&request);
        request.hasPos = 1;
        request.id = 3393;
        request.pos.x = p->unk01C.x;
        request.pos.y = p->unk01C.y;
        request.pos.z = p->unk01C.z;
        sub_45820(&request);
        S32(p, 0x1B4)++;
    }
    if (p->type == 14 && (!(localRand() & 1) || p->way.x != 0.0f || p->way.y != 0.0f || p->way.z != 0.0f)) {
        Vec3 v;

        v.x = (sub_153BD0() - 0.5f) * 0.3f + p->surface.x * 0.6f;
        v.y = (sub_153BD0() - 0.5f) * 0.3f + p->surface.y * 0.6f;
        v.z = (sub_153BD0() - 0.5f) * 0.3f + p->surface.z * 0.6f;
        puffAdd(10, 213, &p->unk01C, &v, 1.0f, 0.0f, 0.8f);
    }
    if (byte_7DE455 == 10 && p->time > 0.1f)
        sub_26C9A0(p, 0);
}

int   sub_CFE40(Player *player, Prop *prop, Vec3 *pos);
Fx   *sub_105910(Fx **handle, int subType, int flags, Vec3 *pos);

/* where it steers to: out is the way there from where it is, returned is how far that is. Every eleventh tick it looks where its goal is */
float sub_E1FA0(Projectile *p, Vec3 *out)
{
    float square;

    if (--p->unk1AC < 0 && p->goal && !(p->goal->flags & 0x80000000)) {
        Vec3 to;

        to.x = p->goal->centre.x + p->goal->pos.x;
        to.y = p->goal->centre.y + p->goal->pos.y;
        to.z = p->goal->centre.z + p->goal->pos.z;
        if (p->goal->kind == 8)
            to.y = p->goal->chr->neckPos.y - 0.2f;
        p->unk1AC = 10;
        out->x = to.x - p->unk01C.x;
        out->y = to.y - p->unk01C.y;
        out->z = to.z - p->unk01C.z;
        if (!p->target || p->target->index >= g_numPlayers || !(p->flags & 0x1000000) || sub_CFE40(&g_players[p->target->index], p->goal, &to)) {
            Prop *seen;

            if (p->prop)
                p->prop->flags &= ~0x60;
            seen = sub_88C60(p->room, &p->unk01C, out, 0, 0, 0, 0, 0x2000070, 1, 0);
            if (seen == p->goal || (p->flags & 0x10000000)) {
                p->unk1A0.x = to.x;
                p->unk1A0.y = to.y;
                p->unk1A0.z = to.z;
            }
            if (p->flags & 0x400000) {
                Vec3 d, aside;

                d.x = p->goal->pos.x - p->goal->prevPos.x;
                d.y = p->goal->pos.y - p->goal->prevPos.y;
                d.z = p->goal->pos.z - p->goal->prevPos.z;
                if (d.x * d.x + d.y * d.y + d.z * d.z <= 0.001f) {
                    d.y = 0.0f;
                    d.x = 1.0f;
                } else {
                    normalise(&d);
                }
                aside.x = (p->way.z * d.y) - (d.z * p->way.y);
                aside.y = (p->way.x * d.z) - (p->way.z * d.x);
                aside.z = (d.x * p->way.y) - (p->way.x * d.y);
                p->unk1A0.x += aside.x * 10.0f;
                p->unk1A0.y += aside.y * 10.0f;
                p->unk1A0.z += aside.z * 10.0f;
            }
            if (p->prop && !(p->flags & 0x400000))
                p->prop->flags |= 0x60;
        }
    }
    {
        float x = p->unk1A0.x - p->unk01C.x;
        float z = p->unk1A0.z - p->unk01C.z;

        if (z * z + x * x < 0.5f) {
            float by = 1.0f;

            if (p->type == 42)
                by = 30.0f;
            p->unk1A0.x = p->way.x * by + p->unk01C.x;
            p->unk1A0.y = p->way.y * by + p->unk01C.y;
            p->unk1A0.z = p->way.z * by + p->unk01C.z;
        }
    }
    out->x = p->unk1A0.x - p->unk01C.x;
    out->y = p->unk1A0.y - p->unk01C.y;
    out->z = p->unk1A0.z - p->unk01C.z;
    square = out->x * out->x + out->y * out->y + out->z * out->z;
    if (square > 0.0f)
        return (float)sqrt(square);
    return 0.0f;
}

/* turns the way it flies towards a place */
void sub_E2370(Projectile *p, float turn, Vec3 *to, float distance)
{
    float length, by;

    by = turn / distance;
    to->x *= by;
    to->y *= by;
    to->z *= by;
    if (p->type == 42) {
        p->way.x = (1.0f / dword_4E8CEC) * p->unk088 * p->way.x + to->x;
        p->way.y = (1.0f / dword_4E8CEC) * p->unk088 * p->way.y + to->y;
        p->way.z = (1.0f / dword_4E8CEC) * p->unk088 * p->way.z + to->z;
    } else {
        p->way.x = p->way.x + to->x;
        p->way.y = p->way.y + to->y;
        p->way.z = p->way.z + to->z;
    }
    length = p->way.z * p->way.z + p->way.y * p->way.y + p->way.x * p->way.x;
    if (length > 0.0f) {
        length = 1.0f / (float)sqrt(length);
        p->way.x *= length;
        p->way.y *= length;
        p->way.z *= length;
    }
    length = p->way.z * p->way.z + p->way.x * p->way.x;
    if (length > 0.0f)
        length = (float)sqrt(length);
    else
        length = 0.0f;
    if (p->prop) {
        p->prop->heading = -DEGREES((float)atan2(p->way.z, p->way.x)) - 90.0f;
        p->prop->unk0C0 = DEGREES((float)atan2(p->way.y, length));
    }
}

/* the same with a spin that carries on (Projectile.surface) and dies away */
void sub_E2520(Projectile *p, float turn, Vec3 *to, float distance)
{
    float x, y, z;
    Vec3 axis;
    float length, by;
    double half;
    int i;

    by = turn / distance;
    to->x *= by;
    to->y *= by;
    to->z *= by;
    x = p->way.x;
    y = p->way.y;
    z = p->way.z;
    p->way.x += to->x;
    p->way.y += to->y;
    p->way.z += to->z;
    length = p->way.z * p->way.z + p->way.y * p->way.y + p->way.x * p->way.x;
    if (length > 0.0f) {
        length = 1.0f / (float)sqrt(length);
        p->way.x *= length;
        p->way.y *= length;
        p->way.z *= length;
    }
    axis.x = z * p->way.y - y * p->way.z;
    axis.y = p->way.z * x - p->way.x * z;
    axis.z = y * p->way.x - x * p->way.y;
    half = sqrt((axis.z * axis.z) + (axis.y * axis.y) + (axis.x * axis.x)) * 0.5f;
    p->surface.x = (float)half * p->way.x + p->surface.x + axis.x;
    p->surface.y = (float)half * p->way.y + p->surface.y + axis.y;
    p->surface.z = (float)half * p->way.z + p->surface.z + axis.z;
    p->way.x = x;
    p->way.y = y;
    p->way.z = z;
    for (i = 0; i < dword_4E7944; i++) {
        p->surface.x *= 0.97f;
        p->surface.y *= 0.97f;
        p->surface.z *= 0.97f;
    }
    if (p->surface.z * p->surface.z + p->surface.y * p->surface.y + p->surface.x * p->surface.x > 0.0f) {
        Mtx m;

        axis.x = p->surface.x;
        axis.y = p->surface.y;
        axis.z = p->surface.z;
        distance = (float)sqrt((axis.z * axis.z) + (axis.y * axis.y) + (axis.x * axis.x));
        axis.x = (1.0f / distance) * axis.x;
        axis.y = (1.0f / distance) * axis.y;
        axis.z = (1.0f / distance) * axis.z;
        matFromAxisAngle((float *)&m, &axis.x, (1.0f / dword_4E8CEC) * dword_4E794C * distance);
        matRotateVec(&m, &p->way);
    }
    length = p->way.z * p->way.z + p->way.x * p->way.x;
    if (length > 0.0f)
        length = (float)sqrt(length);
    else
        length = 0.0f;
    if (p->prop) {
        p->prop->unk032 = 2;
        p->prop->unk0C8 = 0.0f;
        p->prop->heading = 90.0f - DEGREES((float)atan2(p->way.z, p->way.x));
        p->prop->unk0C0 = -DEGREES((float)atan2(p->way.y, length));
    }
}

/* 1: it has flown long enough */
static __forceinline int tooOld(Projectile *p)
{
    if ((p->type == 39 && p->time >= 2.5f)
        || ((p->flags & 0x2000) && (p->time >= 12.0f || (p->time >= 4.0f && p->goal && (p->goal->flags & 0x80000000))))
        || (!(p->flags & 0x2000) && p->time >= 4.0f))
        return 1;
    return 0;
}

#define EFFECTS_END(p, pos) \
    if ((p)->fx[0]) { \
        fxSetPos((p)->fx[0], pos); \
        sub_DC2B0(p, 0); \
    } \
    if ((p)->fx[1]) \
        sub_DC2B0(p, 1); \
    if ((p)->fx[2]) \
        sub_DC2B0(p, 2); \
    if ((p)->fx[3]) \
        sub_DC2B0(p, 3)

/* rockets: some follow a goal, and all leave a trail and explode where they hit */
void sub_F08D0(Projectile *p)
{
    int over;
    float speed;
    Vec3 step, behind, at, normal;
    PropHits hits;
    Prop *hit;
    int i;

    if (!dword_4E7944)
        return;
    if (p->type != 50) {
        over = tooOld(p);
        if (p->flags & 0x10000000)
            over = !p->goal || (p->goal->flags & 0x80000000);
    } else {
        over = p->prop->state;
    }
    if (over) {
        EFFECTS_END(p, &p->unk01C);
        explode(35, p->type, &p->unk01C, 0, p->unk10C, 0, 0.0f, 1);
        sub_100260(0, 18, FAR_AWAY, &p->unk01C, 0, 0.0f);
        sub_DC550(p);
        return;
    }
    if (p->flags & 0x2000) {
        float turn, distance;

        switch (p->type) {
        case 39:
            if (p->flags & 0x400000)
                turn = 0.04f;
            else
                turn = 0.5f;
            break;
        case 9:
        case 11:
            turn = 0.04f;
            break;
        case 50:
            if (p->time < 0.6f)
                turn = 0.001f;
            else
                turn = 0.2f;
            break;
        case 42:
            turn = 0.05f;
            break;
        case 35:
            if (p->time < 0.25f)
                turn = 0.5f;
            else
                turn = 0.2f;
            break;
        default:
            turn = 0.01f;
            break;
        }
        if (p->flags & 0x10000000)
            turn *= 4.0f;
        if (p->type == 50) {
            Vec3 away;

            away.x = p->goal->pos.x - p->unk01C.x;
            away.y = p->goal->pos.y - p->unk01C.y;
            away.z = p->goal->pos.z - p->unk01C.z;
            sub_E2520(p, turn, &away, (float)sqrt((away.z * away.z) + (away.y * away.y) + (away.x * away.x)));
        } else {
            Vec3 v;

            distance = sub_E1FA0(p, &v);
            if (p->type == 42) {
                turn = MAX(0.01f, (1.0f - distance * 0.02f) * turn);
            }
            if (turn > 0.0f)
                sub_E2370(p, turn, &v, distance);
        }
    }
    speed = p->unk088 * ((1.0f / dword_4E8CEC) * dword_4E794C);
    step.x = speed * p->way.x;
    step.y = speed * p->way.y;
    step.z = speed * p->way.z;
    behind.x = p->unk01C.x;
    behind.y = p->unk01C.y;
    behind.z = p->unk01C.z;
    behind.x -= p->way.x * 0.3f;
    behind.y -= p->way.y * 0.3f;
    behind.z -= p->way.z * 0.3f;
    if (p->prop && p->type == 50)
        p->prop->flags &= ~0x60;
    hits.count = 0;
    hits.stop = 0;
    hit = sub_DCB80(p, &step, &at, &normal, &hits);
    if (hits.count > 0)
        sub_DCEF0(p, &hits);
    if (p->unk108 == hit && p->time < 0.5f)
        hit = 0;
    if (p->prop && p->type == 50)
        p->prop->flags |= 0x60;
    if (hit) {
        Damage damage;
        int kind = hit->kind;
        float along = ((normal.x * p->way.x) + (normal.y * p->way.y) + (normal.z * p->way.z));
        float x, y, z;
        Vec3 back;

        back.x = p->way.x - 0.3f * ((along * 2.0f) * normal.x);
        back.y = p->way.y - 0.3f * ((along * 2.0f) * normal.y);
        back.z = p->way.z - 0.3f * ((along * 2.0f) * normal.z);
        x = at.x - p->unk01C.x;
        y = at.y - p->unk01C.y;
        z = at.z - p->unk01C.z;
        p->unk0F4 += (z * z + y * y) + x * x;
        if (kind == 8) {
            sub_E9FE0(p, p->type, hit, &at, &normal, &back, p->unk108);
            sub_DC5D0(p);
        }
        if (p->type == 35) {
            explode(5, p->type, &at, &normal, p->unk10C, 0, 0.0f, 1);
        } else {
            Fx *fx;

            Vec3 v;
            explode(35, p->type, &at, &normal, p->unk10C, 0, 0.0f, 1);
            fx = sub_100260(0, 18, FAR_AWAY, &p->unk01C, 0, 0.0f);
            fxSetBrightness(fx, 0.35f);
            v.x = normal.x * 0.5f;
            v.y = (normal.y + 1.0f) * 0.5f;
            v.z = normal.z * 0.5f;
            sub_100AA0(0, 19, FAR_AWAY, &p->unk01C, &v, 0.0f);
        }
        if (sub_DD170())
            sub_114AF0(p->type, 0, p->room, hit, &at, &normal);
        sub_E94E0(p, hit->kind, &at, 6.0f);
        sub_B91F0(&damage);
        shotDefFromShooter(&damage, (int *)p);
        damage.target = hit;
        damage.position = &p->unk01C;
        damage.unk2C = &normal;
        damage.direction = &p->way;
        damage.unk34 = p->unk088;
        damage.unk40 = 1;
        sub_BD0F0(&damage);
        EFFECTS_END(p, &at);
        sub_DC550(p);
        return;
    }
    p->unk01C.x += step.x;
    p->unk01C.y += step.y;
    p->unk01C.z += step.z;
    p->unk0F4 += speed * speed;
    if (!(p->flags & 0x2000))
        for (i = 0; i < dword_4E7944; i++)
            p->unk088 *= 1.02f;
    if (p->type == 42 && p->unk088 < 26.5f) {
        Vec3 v;

        v.x = (sub_153BD0() - 0.5f) * 0.3f;
        v.y = (sub_153BD0() - 0.5f) * 0.3f;
        v.z = (sub_153BD0() - 0.5f) * 0.3f;
        puffAdd(7, 213, &p->unk01C, &v, 0.6f, 0.0f, 0.8f);
        p->unk088 += (1.0f / dword_4E8CEC) * dword_4E794C * 8.0f;
    }
    if (p->prop) {
        p->prop->pos.x = p->unk01C.x;
        p->prop->pos.y = p->unk01C.y;
        p->prop->pos.z = p->unk01C.z;
        if (p->type == 50) {
            p->prop->roomNum = p->room;
            p->prop->rooms[0] = p->prop->roomNum;
            p->prop->numRooms = 1;
        }
    }
    if (p->type == 8 || p->type == 10) {
        Vec3 v;

        v.x = (sub_153BD0() - 0.5f) * 0.3f;
        v.y = (sub_153BD0() - 0.5f) * 0.3f + 0.78f;
        v.z = (sub_153BD0() - 0.5f) * 0.3f;
        puffAdd(7, 213, &behind, &v, 0.6f, 0.0f, 0.8f);
    } else if (p->type == 11 || p->type == 9 || p->type == 50) {
        Fx **fx = &p->fx[0];

        if (!p->fx[0]) {
            int kind = p->type != 11 ? 6 : 4;

            if (p->type == 50)
                kind = 127;
            *fx = sub_101660(fx, kind, 0, &behind, 0xFFFF);
        }
        if (*fx) {
            fxSetPos(*fx, &behind);
            fxSetConeAngle(*fx, 30.0f);
        }
    } else if (p->type == 42) {
        Fx **fx = &p->fx[0];

        if (!p->fx[0])
            *fx = sub_101660(fx, 5, 0, &p->unk01C, 0xFFFF);
        if (*fx) {
            fxSetPos(*fx, &p->unk01C);
            fxSetConeAngle(*fx, 30.0f);
        }
    } else if (p->type == 39) {
        Fx **fx = &p->fx[0];

        if (!p->fx[0])
            *fx = sub_105910(fx, 125, 0, &p->unk01C);
        if (*fx) {
            fxSetPos(*fx, &p->unk01C);
            fxSetConeAngle(*fx, p->unk088 * 150.0f);
        }
    } else if (p->type == 35) {
        if (p->fx[0]) {
            Vec3 v;

            v.x = (syncRand() * 2.3283064e-10f - 0.5f) * 0.5f + p->unk01C.x;
            v.y = (syncRand() * 2.3283064e-10f - 0.5f) * 0.5f + p->unk01C.y;
            v.z = (syncRand() * 2.3283064e-10f - 0.5f) * 0.5f + p->unk01C.z;
            fxSetPos(p->fx[0], &v);
        }
        if (p->fx[1]) {
            Vec3 v;

            v.x = (syncRand() * 2.3283064e-10f - 0.8f) * 0.5f + p->unk01C.x;
            v.y = (syncRand() * 2.3283064e-10f - 0.8f) * 0.5f + p->unk01C.y;
            v.z = (syncRand() * 2.3283064e-10f - 0.8f) * 0.5f + p->unk01C.z;
            fxSetPos(p->fx[1], &v);
        }
        if (p->fx[2]) {
            Vec3 v;

            v.x = (syncRand() * 2.3283064e-10f - 0.5f) * 0.4f + p->unk01C.x;
            v.y = (syncRand() * 2.3283064e-10f - 0.5f) * 0.4f + p->unk01C.y;
            v.z = (syncRand() * 2.3283064e-10f - 0.5f) * 0.4f + p->unk01C.z;
            fxSetPos(p->fx[2], &v);
        }
        if (p->fx[3])
            fxSetPos(p->fx[3], &p->unk01C);
    }
    sub_EDBE0(&p->unk01C, 0, p);
}

/* flames that have reached something: a character starts to burn, unless he is on the side of who fired and the rules spare him.
   1: it has had its effect */
int   sub_350E70(Chr *chr, int mask);

static int sub_E3170(Projectile *p, Prop *hit, Vec3 *pos, Vec3 *normal)
{
    if (hit->kind == 8) {
        Chr *chr = hit->chr;
        int friendly = 0;

        if (p->target && chr->team == p->target->team)
            friendly = 1;
        if (!(g_gameFlags & 1) || (g_gameFlags & 8) || !friendly) {
            if (sub_350E70(chr, 0x4000))
                sub_1252C0(&chr->fx, 0.0f, p->unk10C);
            else
                sub_1252C0(&chr->fx, 1.0f, p->unk10C);
        }
        sub_DC5D0(p);
        return 1;
    }
    if (hit->flags09C & 2) {
        Damage damage;

        sub_B91F0(&damage);
        shotDefFromShooter(&damage, (int *)p);
        damage.target = hit;
        damage.amount = 0.0f;
        damage.position = pos;
        damage.unk2C = normal;
        damage.direction = &p->way;
        damage.unk34 = 1.0f;
        sub_BB6C0(&damage);
        return 1;
    }
    return 0;
}

#define NOISE ((syncRand() * 2.3283064e-10f) - 0.5f) * 0.1f

/* at random round a middle value */
#define SPREAD(wide, middle) ((sub_153BD0() - 0.5f) * (wide) + (middle))

/* one that winds its way to the place in 0x1A0: a line that moves on, and the projectile in circles round it (sub_E2F90 has set how) */
void sub_F1A90(Projectile *p)
{
    Vec3 step, at, normal, start;
    PropHits hits;
    Prop *hit;
    float speed;

    start.x = p->unk01C.x;
    start.y = p->unk01C.y;
    start.z = p->unk01C.z;
    if (!dword_4E7944)
        return;
    speed = (1.0f / dword_4E8CEC) * p->unk088;
    step.x = p->way.x * speed;
    step.y = p->way.y * speed;
    step.z = p->way.z * speed;
    hits.count = 0;
    hits.stop = 0;
    hit = sub_DCB80(p, &step, &at, &normal, &hits);
    if (hits.count > 0)
        sub_DCEF0(p, &hits);
    if (p->unk108 == hit && p->time < 0.1f)
        hit = 0;
    if (p->time > p->unk09C) {
        if (p->type == 38 && !p->blast)
            explode(24, 38, &p->unk01C, 0, p->unk10C, 0, 0.0f, 1);
        else if (p->type == 41)
            explode(34, 41, &p->unk01C, 0, p->unk10C, 0, 0.0f, 1);
        sub_DC550(p);
        return;
    }
    if (hit) {
        Damage damage;
        Vec3 away;
        int kind = hit->kind;
        float along = ((normal.x * p->way.x) + (normal.y * p->way.y) + (normal.z * p->way.z));
        float x, y, z;

        away.x = p->way.x - 0.3f * ((along * 2.0f) * normal.x);
        away.y = p->way.y - 0.3f * ((along * 2.0f) * normal.y);
        away.z = p->way.z - 0.3f * ((along * 2.0f) * normal.z);
        x = at.x - p->unk01C.x;
        y = at.y - p->unk01C.y;
        z = at.z - p->unk01C.z;
        p->unk0F4 += (z * z + y * y) + x * x;
        if (kind == 8) {
            sub_E9FE0(p, p->type, hit, &at, &normal, &away, p->unk108);
            sub_DC5D0(p);
        }
        if (p->type == 38 && !p->blast)
            explode(24, 38, &p->unk01C, 0, p->unk10C, 0, 0.0f, 1);
        else if (p->type == 41)
            explode(34, 41, &at, &normal, p->unk10C, 0, 0.0f, 1);
        sub_E94E0(p, hit->kind, &at, 6.0f);
        if (sub_DD170())
            sub_114AF0(p->type, 0, p->room, hit, &at, &normal);
        if (sub_E3170(p, hit, &at, &normal)) {
            sub_DC550(p);
            return;
        }
        sub_B91F0(&damage);
        shotDefFromShooter(&damage, (int *)p);
        damage.target = hit;
        damage.position = &p->unk01C;
        damage.unk2C = &normal;
        damage.direction = &p->way;
        damage.unk34 = p->unk088;
        damage.unk40 = 1;
        sub_BD0F0(&damage);
        sub_DC550(p);
    } else {
        Vec3 to, way, gap, move, away;
        float wide, angle, radius, distance;
        int i;

        wide = p->time > 1.0f ? 1.0f : p->time;
        angle = MAX(0.0f, p->time - 1.0f);
        angle = (float)fmod((angle * F32(p, 0x20C) * 6.2831855f) + (F32(p, 0x208) * p->time * 6.2831855f) + F32(p, 0x218), 6.2831855f);
        radius = (F32(p, 0x214) - F32(p, 0x210)) * p->time * 0.5f + F32(p, 0x210);
        if (angle < 0.0f)
            angle += 6.2831855f;
        if (angle > 3.1415927f) {
            float part = (angle - 3.1415927f) * 0.31830987f;

            if (part < 0.5f)
                wide = (1.0f - part) * wide;
            else
                wide = part * wide;
        }
        p->unk01C.x += step.x;
        p->unk01C.y += step.y;
        p->unk01C.z += step.z;
        p->unk0F4 += speed * speed;
        speed = (1.0f / dword_4E8CEC) * F32(p, 0x228) * dword_4E794C;
        move.x = FIELD(Vec3, p, 0x21C).x * speed;
        move.y = FIELD(Vec3, p, 0x21C).y * speed;
        move.z = FIELD(Vec3, p, 0x21C).z * speed;
        p->unk040.x += move.x;
        p->unk040.y += move.y;
        p->unk040.z += move.z;
        gap.x = p->unk1A0.x - p->unk040.x;
        gap.y = p->unk1A0.y - p->unk040.y;
        gap.z = p->unk1A0.z - p->unk040.z;
        distance = (float)sqrt(gap.x * gap.x + gap.y * gap.y + gap.z * gap.z);
        if (distance < 10.0f)
            wide = distance * wide * 0.1f;
        {
            int index = SINE_INDEX(angle);
            float a = dword_7A38A0[(index + 512) & 0x7FF] * radius * wide;
            float b = dword_7A38A0[index & 0x7FF] * radius * wide;

            to.x = FIELD(Vec3, p, 0x21C).x * 0.5f + p->unk040.x;
            to.y = FIELD(Vec3, p, 0x21C).y * 0.5f + p->unk040.y;
            to.z = FIELD(Vec3, p, 0x21C).z * 0.5f + p->unk040.z;
            to.x += p->side.x * a;
            to.y += p->side.y * a;
            to.z += p->side.z * a;
            to.x += p->up.x * b;
            to.y += p->up.y * b;
            to.z += p->up.z * b;
        }
        to.x += NOISE;
        to.y += NOISE;
        to.z += NOISE;
        way.x = to.x - p->unk01C.x;
        way.y = to.y - p->unk01C.y;
        way.z = to.z - p->unk01C.z;
        distance = (float)sqrt(way.x * way.x + way.y * way.y + way.z * way.z);
        {
            float inv = 1.0f / distance;

            p->way.x = inv * way.x;
            p->way.y = inv * way.y;
            p->way.z = inv * way.z;
        }
        p->unk088 = dword_4E8CEC * distance;
        if (p->type == 38) {
            for (i = 0; i < (p->blast ? 5 : 3); i++) {
                float part = (i + 1) * 0.33333334f;
                Vec3 spot;

                spot.x = (p->unk01C.x - start.x) * part + start.x;
                spot.y = (p->unk01C.y - start.y) * part + start.y;
                spot.z = (p->unk01C.z - start.z) * part + start.z;
                away.x = SPREAD(0.3f, 0.0f);
                away.y = SPREAD(0.3f, 0.78f);
                away.z = SPREAD(0.3f, 0.0f);
                if (!p->blast)
                    puffAdd(18, 213, &spot, &away, 0.6f, 0.0f, 0.8f);
                else
                    puffAdd(18, 213, &spot, &away, 0.6f, 0.0f, (1.0f - p->time / p->unk09C) * 0.3f);
            }
        }
        sub_EDBE0(&p->unk01C, 0, p);
    }
}

typedef struct {                    /* one of the sparks that are drawn to the middle of a charged gun */
    Vec3  pos, speed;
    float unk18;
    float size;
} ChargeSpark;
ASSERT_SIZE(ChargeSpark, 32);

static ChargeSpark unk_736EA0[50];

/* a beam 50 metres long, and the fifty sparks at its muzzle (guess) */
void sub_E4690(Projectile *p)
{
    int i;

    p->unk1E4 = 0.0f;
    p->unk1DC = 0.0f;
    p->unk1F0 = 0;
    p->unk1F4 = 0.0f;
    p->unk1F8 = 3.1415927f;
    p->unk1A0.x = p->way.x * 50.0f + p->unk040.x;
    p->unk1A0.y = p->way.y * 50.0f + p->unk040.y;
    p->unk1A0.z = p->way.z * 50.0f + p->unk040.z;
    p->unk01C.x = p->unk040.x;
    p->unk01C.y = p->unk040.y;
    p->unk01C.z = p->unk040.z;
    for (i = 0; i < 50; i++) {
        unk_736EA0[i].pos.x = (randomFloat() - 0.5f) * 2.0f;
        unk_736EA0[i].pos.y = (randomFloat() - 0.5f) * 2.0f;
        unk_736EA0[i].pos.z = (randomFloat() - 0.5f) * 2.0f;
        unk_736EA0[i].pos.x *= 3.0f;
        unk_736EA0[i].pos.y *= 3.0f;
        unk_736EA0[i].pos.z *= 3.0f;
        unk_736EA0[i].speed.x = 0.0f;
        unk_736EA0[i].speed.y = 0.0f;
        unk_736EA0[i].speed.z = 0.0f;
        unk_736EA0[i].size = 4.0f;
    }
}

int   sub_35DE70(Vec3 *from, Vec3 *to, unsigned int colour);                    /* empty in the original, perhaps a line for tests */
void  debugNull(Vec3 *from, Vec3 *to, unsigned int colour);

#define TURN 0.15707964f            /* 9 degrees: twenty of them are half a turn */

#define PUT_POINT(x_, y_, z_, colour, u, v) { \
    Vec3 out; \
    out.x = x_; \
    out.y = y_; \
    out.z = z_; \
    PUT_FLOAT(out.x); \
    PUT_FLOAT(out.y); \
    PUT_FLOAT(out.z); \
    PUT_INT(colour); \
    PUT_FLOAT(u); \
    PUT_FLOAT(v); \
}

/* a corner of a flat piece: a times s and b times t away from the middle */
#define PUT_CORNER(at, a, s, b, t, colour, u, v) { \
    Vec3 out; \
    out.x = (a)->x * (s) + (at)->x; \
    out.y = (a)->y * (s) + (at)->y; \
    out.z = (a)->z * (s) + (at)->z; \
    out.x += (b)->x * (t); \
    out.y += (b)->y * (t); \
    out.z += (b)->z * (t); \
    PUT_FLOAT(out.x); \
    PUT_FLOAT(out.y); \
    PUT_FLOAT(out.z); \
    PUT_INT(colour); \
    PUT_FLOAT(u); \
    PUT_FLOAT(v); \
}

/* a square that faces the camera */
static __forceinline void drawSpark(Vec3 *at, ChargeSpark *spark, unsigned int colour)
{
    sub_1CD90(2, 0x92, 0, 4, texGetId(655));
    PUT_CORNER(at, &dword_7B0CC0->unk370, 0.0f - spark->size, &dword_7B0CC0->unk364, spark->size, colour, 0.0f, 0.0f);
    PUT_CORNER(at, &dword_7B0CC0->unk370, spark->size, &dword_7B0CC0->unk364, spark->size, colour, 1.0f, 0.0f);
    PUT_CORNER(at, &dword_7B0CC0->unk370, 0.0f - spark->size, &dword_7B0CC0->unk364, 0.0f - spark->size, colour, 0.0f, 1.0f);
    PUT_CORNER(at, &dword_7B0CC0->unk370, spark->size, &dword_7B0CC0->unk364, 0.0f - spark->size, colour, 1.0f, 1.0f);
    sub_1D380();
}

static __forceinline void vecAdd(Vec3 *out, Vec3 *a, Vec3 *b)
{
    out->x = a->x + b->x;
    out->y = a->y + b->y;
    out->z = a->z + b->z;
}

#define PER_SECOND(x) ((1.0f / dword_4E8CEC) * (x))

/* the ball of light at the muzzle of a gun that charges, and fifty sparks that fly to its middle: the draw function of a prop.
   That it uses WRAP_ANGLE, with these brackets, and RADIANS is a guess: with WRAP_ANGLE bracketed as d/hud.c once had it the load at 0xE6109 stands elsewhere */
void sub_E5E60(Prop *prop)
{
    int blend = sub_19650(2);
    int filter = sub_19D70(2);
    Unit *unit = prop->unit;
    HeldGun *gun = unit->gun;
    Vec3 pos, at;
    int i, j;

    sub_1FD950(prop);
    if (gun->charge == 0.0f) {
        for (i = 0; i < 50; i++) {
            unk_736EA0[i].pos.x = (RANDOM() - 0.5f) * 2.0f;
            unk_736EA0[i].pos.y = (RANDOM() - 0.5f) * 2.0f;
            unk_736EA0[i].pos.z = (RANDOM() - 0.5f) * 2.0f;
            unk_736EA0[i].pos.x *= 3.0f;
            unk_736EA0[i].pos.y *= 3.0f;
            unk_736EA0[i].pos.z *= 3.0f;
            unk_736EA0[i].speed.x = 0.0f;
            unk_736EA0[i].speed.y = 0.0f;
            unk_736EA0[i].speed.z = 0.0f;
            unk_736EA0[i].size = 4.0f;
        }
    }
    if (gun->charge > 0.0f && gun->charge <= 1.0f) {
        unsigned int colour = ((int)(gun->charge * 127.0f) & 0xFF) | 0x7F7F6F00;
        float pitch, yaw, inv;
        Vec3 dir, side;
        float m[16];
        int angle;

        sub_2446F0(prop, &pos);
        pitch = prop->unk0C0 + unit->unk1C;
        pitch = WRAP_ANGLE(pitch);
        yaw = prop->heading + unit->unk24;
        yaw = WRAP_ANGLE(yaw);
        angle = SINE_INDEX(1.5707964f - RADIANS(yaw));
        dir.x = dword_7A38A0[(angle + 512) & 0x7FF];
        dir.y = 0.0f;
        dir.z = dword_7A38A0[angle & 0x7FF];
        CROSS_AXIS(&side, &dir, 0.0f, 1.0f, 0.0f);
        inv = divSqrt(4.0f, side.x * side.x + side.y * side.y + side.z * side.z);
        side.x *= inv;
        side.y *= inv;
        side.z *= inv;
        sub_1C6F0((Mtx *)dword_7B0CC0->mtx208);
        sub_19650(2);
        sub_19D70(2);
        matFromAxisAngle(m, &dir.x, TURN);
        for (i = 0; i < 20; i++) {
            for (j = 0; j < 4; j++) {
                float part = j * 0.25f, part2 = (j + 1) * 0.25f;
                float width = SINE(part * 3.1415927f) * gun->charge * 1.4f;
                float width2 = SINE(part2 * 3.1415927f) * gun->charge * 1.4f;
                float along = COSINE(part * 3.1415927f) * 2.0f;
                float along2 = COSINE(part2 * 3.1415927f) * 2.0f;

                at.x = pos.x;
                at.y = pos.y;
                at.z = pos.z;
                sub_1CD90(2, 0x92, 0, 4, texGetId(829));
                PUT_CORNER(&at, &dir, 0.0f - along, &side, width, SWAP_COLOUR(colour), 0.5f, 1.0f);
                PUT_CORNER(&at, &dir, 0.0f - along, &side, 0.0f - width, SWAP_COLOUR(colour), 0.5f, 0.0f);
                PUT_CORNER(&at, &dir, 0.0f - along2, &side, width2, SWAP_COLOUR(colour), 0.5f, 1.0f);
                PUT_CORNER(&at, &dir, 0.0f - along2, &side, 0.0f - width2, SWAP_COLOUR(colour), 0.5f, 0.0f);
                sub_1D380();
            }
            matRotateVec(m, &side);
        }
        unsigned int bright = (int)(gun->charge * 255.0f) | 0x7F7F6F00;
        for (i = 0; i < 50; i++) {
            ChargeSpark *spark = &unk_736EA0[i];
            float square = spark->pos.x * spark->pos.x + spark->pos.y * spark->pos.y + spark->pos.z * spark->pos.z;
            float force;

            if (!(square > 0.2f))
                square = 0.2f;
            force = 1.0f / square;
            spark->speed.x += spark->pos.x * (PER_SECOND(force) * dword_4E794C * -100.0f);
            spark->speed.y += (PER_SECOND(force) * dword_4E794C * -100.0f) * spark->pos.y;
            spark->speed.z += spark->pos.z * (PER_SECOND(force) * dword_4E794C * -100.0f);
            spark->pos.x += PER_SECOND(dword_4E794C) * spark->speed.x;
            spark->pos.y += PER_SECOND(dword_4E794C) * spark->speed.y;
            spark->pos.z += PER_SECOND(dword_4E794C) * spark->speed.z;
            sub_2446F0(prop, &pos);
            at.x = spark->pos.x + pos.x;
            at.y = spark->pos.y + pos.y;
            at.z = spark->pos.z + pos.z;
            drawSpark(&at, spark, SWAP_COLOUR(bright));
        }
    }
    sub_19D70(filter);
    sub_19650(blend);
}

/* the shot of such a gun: twenty flat rays from the muzzle to the place it flies to, and the ball of light with its sparks on the way there;
   shakes the view of every player while it is young */
/* NONMATCHING: 33 of 889 instructions, 14 without the registers: the registers of the first cross product (side.x has xmm0 in the original, dir.x here); size and stack are the same.
   difftest INCOMPLETE (seeds 1, 77, 5303: no conclusive run). 300 runs on made-up valid records, 887 of 889 instructions executed: none different */
void sub_E4EA0(Projectile *p)
{
    int blend = sub_19650(2);
    int filter = sub_19D70(2);
    float distance = sqrtf((p->unk01C.x - p->unk040.x) * (p->unk01C.x - p->unk040.x) + (p->unk01C.y - p->unk040.y) * (p->unk01C.y - p->unk040.y)
                           + (p->unk01C.z - p->unk040.z) * (p->unk01C.z - p->unk040.z)) * 0.02f;
    float way = MAX(0.0f, MIN(distance, 1.0f));
    float inv, angle;
    Vec3 dir, axis, side, small;
    float m[16];
    unsigned int colour;
    int i, j;

    for (i = 0; i < g_numPlayers; i++)
        playerAddShake(&g_players[i], 0.1f, (1.0f - way) * 2.0f, (1.0f - way) * 0.04f);
    axis.z = 0.0f;
    colour = ((int)((1.0f - way) * 127.0f) & 0xFF) | 0x7F7F6F00;
    angle = way * TURN;
    axis.x = COSINE(angle);
    axis.y = SINE(angle);
    dir.x = p->way.x;
    dir.y = p->way.y;
    dir.z = p->way.z;
    cross(&side, &dir, &axis);
    inv = divSqrt(4.0f, side.x * side.x + side.y * side.y + side.z * side.z);
    side.x *= inv;
    side.y *= inv;
    side.z *= inv;
    sub_1C6F0((Mtx *)dword_7B0CC0->mtx208);
    sub_19650(2);
    sub_19D70(2);
    matFromAxisAngle(m, &dir.x, TURN);
    small.x = side.x * 0.125f;
    small.y = side.y * 0.125f;
    small.z = side.z * 0.125f;
    matRotateVec(m, &small);
    matRotateVec(m, &small);
    for (i = 0; i < 20; i++) {
        float u = syncRand() * 2.3283064e-10f;

        sub_1CD90(2, 0x92, 0, 4, texGetId(829));
        PUT_POINT(side.x + p->pos.x, side.y + p->pos.y, side.z + p->pos.z, 0x1F6F7F7F, u, 0.0f);
        PUT_POINT(p->pos.x - side.x, p->pos.y - side.y, p->pos.z - side.z, 0x1F6F7F7F, u, 1.0f);
        PUT_POINT(p->unk1A0.x + small.x, p->unk1A0.y + small.y, p->unk1A0.z + small.z, 0x6F7F7F, u + 1.0f, 0.5f);
        PUT_POINT(p->unk1A0.x - small.x, p->unk1A0.y - small.y, p->unk1A0.z - small.z, 0x6F7F7F, u + 1.0f, 0.5f);
        sub_1D380();
        for (j = 0; j < 4; j++) {
            Vec3 at;
            float part = j * 0.25f, part2 = (j + 1) * 0.25f;
            float width = SINE(part * 3.1415927f) * 1.4f;
            float width2 = SINE(part2 * 3.1415927f) * 1.4f;
            float along = COSINE(part * 3.1415927f) * 2.0f;
            float along2 = COSINE(part2 * 3.1415927f) * 2.0f;

            at.x = (1.0f - way) * p->pos.x;
            at.y = (1.0f - way) * p->pos.y;
            at.z = (1.0f - way) * p->pos.z;
            at.x += p->unk1A0.x * way;
            at.y += p->unk1A0.y * way;
            at.z += p->unk1A0.z * way;
            sub_1CD90(2, 0x92, 0, 4, texGetId(829));
            PUT_CORNER(&at, &dir, 0.0f - along, &side, width, SWAP_COLOUR(colour), 0.5f, 1.0f);
            PUT_CORNER(&at, &dir, 0.0f - along, &side, 0.0f - width, SWAP_COLOUR(colour), 0.5f, 0.0f);
            PUT_CORNER(&at, &dir, 0.0f - along2, &side, width2, SWAP_COLOUR(colour), 0.5f, 1.0f);
            PUT_CORNER(&at, &dir, 0.0f - along2, &side, 0.0f - width2, SWAP_COLOUR(colour), 0.5f, 0.0f);
            sub_1D380();
        }
        matRotateVec(m, &side);
        matRotateVec(m, &axis);
        matRotateVec(m, &small);
    }
    {       /* the ball of light on its way there, with its fifty sparks; it fades in the second half */
        Vec3 at, up;
        float alpha;

        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        at.x = (1.0f - way) * p->pos.x;
        at.y = (1.0f - way) * p->pos.y;
        at.z = (1.0f - way) * p->pos.z;
        at.x += p->unk1A0.x * way;
        at.y += p->unk1A0.y * way;
        at.z += p->unk1A0.z * way;
        sub_35DE70(&p->pos, &p->unk1A0, 0x7F00007F);
        debugNull(&at, &up, 0x7F007F7F);
        alpha = (1.0f - way) * 2.0f < 1.0f ? (1.0f - way) * 2.0f : 1.0f;
        colour = (colour & 0xFFFFFF00) | (int)(alpha * 255.0f);
        for (i = 0; i < 50; i++) {
            Vec3 pos;

            vecAdd(&pos, &unk_736EA0[i].pos, &at);
            drawSpark(&pos, &unk_736EA0[i], SWAP_COLOUR(colour));
        }
    }
    sub_19D70(filter);
    sub_19650(blend);
}

/* two directions across a beam */
#define ACROSS(side, up, dir) { \
    if (ABSF((dir)->y) >= 0.707f) { \
        CROSS_AXIS(side, dir, 0.0f, 0.0f, 1.0f); \
    } else { \
        CROSS_AXIS(side, dir, 0.0f, 1.0f, 0.0f); \
    } \
    (up)->x = (side)->y * (dir)->z - (dir)->y * (side)->z; \
    (up)->y = (dir)->x * (side)->z - (side)->x * (dir)->z; \
    (up)->z = (dir)->y * (side)->x - (dir)->x * (side)->y; \
}

#define SPIRAL_COLOUR(alpha) SWAP_COLOUR(colourScaleAlpha(0x32327F7F, alpha))

/* the red beam: the glow where it starts, two sheets that turn round it, and sixteen spirals that grow out of it with a light at the tip of each */
/* NONMATCHING: 12 of 798 instructions, one place: which factor of the first point of a spiral is loaded first;
   difftest INCOMPLETE (seeds 1, 77, 5303: instruction limit; no conclusive run). 200 own runs on made-up records (x87 at 24 bits, stubs for the callees), every instruction executed, are
   exactly the same; a mistake planted in one of 61 blocks shows in 60 */
void sub_E6B30(Projectile *p)
{
    int texture = texGetId(835);
    int own = inHolderView(p);
    float length;
    Vec3 *from, *dir;
    unsigned int colour;
    Vec3 tips[16];

    from = own ? &p->muzzle : &p->pos;
    dir = own ? &p->unk070 : &p->unk07C;
    length = own ? p->unk1E8 : p->unk1EC;
    {
        int glow = texGetId(841);
        float bright = p->unk200 * 0.5f;
        int width = g_texTable->info[glow].width;
        int height = g_texTable->info[glow].height;

        sub_19650(2);
        sub_19D70(1);
        colour = ((unsigned int)(bright * 127.0f) << 24) | 0x141464;
        for (int i = 0; i < 2; i++) {
            float scale = 600.0f;
            float size;
            Vec3 at;
            Vec4 v;

            if (i)
                scale = 150.0f;
            size = dword_7B0CC0->unk268 * scale;
            at.x = from->x;
            at.y = from->y;
            at.z = from->z;
            matTransformPoint4(dword_7B0CC0->mtx20C, &at, &v);
            if (inView(v.x, v.y, v.z, v.w)) {
                unsigned int c = i == 0 ? colour : (unsigned int)(bright * 127.0f) << 24;
                float inv = 1.0f / v.w;
                float half = inv * size;
                Vec3 a, b, c1, d;
                float sine, cosine;

                if (half > 512.0f)
                    half = 512.0f;
                v.x *= inv;
                v.y *= inv;
                v.z *= inv;
                at.x = dword_7E71C8->halfWidth * v.x + dword_7E71C8->cx;
                at.y = ((float)(-dword_7E71C8->halfHeight) * v.y) + dword_7E71C8->cy;
                at.z = v.z;
                sub_1ED50(glow);
                sine = half * dword_7A38A0[0];         /* of the angle 0 */
                cosine = half * dword_7A38A0[512];
                a.x = cosine + at.x;
                a.y = sine + at.y;
                a.z = at.z;
                b.x = sine + at.x;
                b.y = at.y - cosine;
                b.z = at.z;
                c1.x = at.x - sine;
                c1.y = cosine + at.y;
                c1.z = at.z;
                d.x = at.x - cosine;
                d.y = at.y - sine;
                d.z = at.z;
                sub_167B0(width, height, c, &a, &b, &c1, &d);
            }
        }
    }
    colour = (p->unk1F0 << 24) | 0x7F;
    if (length > 0.0f) {
        Vec3 side, up;
        int count;

        ACROSS(&side, &up, dir);
        if (dword_4DFB20[own] >= length)
            count = 4;
        else if (length < 50.0f)
            count = 6;
        else
            count = 8;
        sub_1C6F0((Mtx *)dword_7B0CC0->mtx208);
        sub_1CD90(2, 0x92, 0, count * 2, texture);
        for (int i = 0; i < 2; i++) {
            int index = SINE_INDEX(dword_4DFB28[i] * 0.017453292f + p->time * 4.0f + p->unk1DC);
            float cosine = dword_7A38A0[(index + 512) & 0x7FF];
            float sine = dword_7A38A0[index & 0x7FF];
            float along = 0.0f;
            float start = i * 0.5f + p->unk1E4;
            float u = start;

            for (int j = 0; j < count / 2; j++) {
                int end = j == 0 || j == 3;
                float width, across, upward;
                unsigned int c;
                Vec3 at, a, b;

                if (end) {
                    width = 0.05f;
                    c = 0x7F;
                } else {
                    width = 0.25f;
                    c = colour;
                }
                at.x = dir->x * along + from->x;
                at.y = dir->y * along + from->y;
                at.z = dir->z * along + from->z;
                across = width * cosine;
                upward = width * sine;
                a.x = (across * side.x) + (upward * up.x);
                a.x += at.x;
                a.y = (across * side.y) + (upward * up.y);
                a.y += at.y;
                a.z = (across * side.z) + (upward * up.z);
                a.z += at.z;
                b.x = at.x - (across * side.x) - (upward * up.x);
                b.y = at.y - (across * side.y) - (upward * up.y);
                b.z = at.z - (across * side.z) - (upward * up.z);
                PUT_FLOAT(a.x);
                PUT_FLOAT(a.y);
                PUT_FLOAT(a.z);
                PUT_INT(c);
                PUT_FLOAT(u);
                PUT_FLOAT(0.0f);
                PUT_FLOAT(b.x);
                PUT_FLOAT(b.y);
                PUT_FLOAT(b.z);
                PUT_INT(c);
                PUT_FLOAT(u);
                PUT_FLOAT(1.0f);
                if (j == (count >> 1) - 2)
                    along = length;
                else if (j == 0)
                    along = dword_4DFB20[own];
                else if (j == 1)
                    along = 48.0f;
                u = along * 0.2f + start;
            }
        }
        sub_1D380();
    }
    sub_19D70(3);
    sub_1C6F0((Mtx *)dword_7B0CC0->mtx208);
    for (int i = 0; i < 16; i++) {
        float phase = (dword_7DE318 % 90) * 0.011111111f + i * 0.0625f;
        float angle = i * 0.39269909f;
        Vec3 side, up;
        float m[16];

        if (phase > 1.0f)
            phase -= 1.0f;
        ACROSS(&side, &up, dir);
        matFromAxisAngle(m, &dir->x, angle);
        matTransformPoint(m, &side);
        matTransformPoint(m, &up);
        sub_1CD90(2, 0x92, 0, 40, texGetId(829));
        for (int j = 0; j < 20; j++) {
            float part = j * 0.052631579f;
            float behind = phase - j * 0.0052631581f;
            float along = behind * behind * behind;
            float near = along < 0.6f ? along : 0.6f;
            float away = ((near * 1.6666666f) * 0.1f + SINE((near * 1.6666666f) * 6.2831855f)) * 0.4f;
            unsigned int c = SPIRAL_COLOUR(1.0f - part * part);
            Vec3 at, below, above;

            at.x = (along * 4.0f) * dir->x + from->x;
            at.y = (along * 4.0f) * dir->y + from->y;
            at.z = (along * 4.0f) * dir->z + from->z;
            at.x += away * side.x;
            at.y += away * side.y;
            at.z += away * side.z;
            if (j == 0) {
                tips[i].x = at.x;
                tips[i].y = at.y;
                tips[i].z = at.z;
            }
            below.x = at.x - up.x * 0.025f;
            below.y = at.y - up.y * 0.025f;
            below.z = at.z - up.z * 0.025f;
            above.x = up.x * 0.025f + at.x;
            above.y = up.y * 0.025f + at.y;
            above.z = up.z * 0.025f + at.z;
            PUT_POINT(below.x, below.y, below.z, c, part, 0.0f);
            PUT_POINT(above.x, above.y, above.z, c, part, 1.0f);
        }
        sub_1D380();
    }
    for (int i = 0; i < 16; i++) {
        unsigned int c = SPIRAL_COLOUR(0.4f);

        sub_1D3E0(1, texGetId(653), 1.0f, 0.25f, 0.0f, 0.0f, 0, 1);
        sub_1D5F0(tips[i].x, tips[i].y, tips[i].z, c, 0.3f, 0.0f, 0.0f);
        sub_1D380();
    }
}

/* blood where a shot hits (as in sub_E9FE0): away from the shot, and when nothing is there, down on to the floor */
void sub_E8B30(Prop *prop, Vec3 *pos, Vec3 *normal, Vec3 *dir, int type, int room)
{
    Vec3 v;

    sub_345B60(0, prop, 0, pos, normal);
    if (!(dword_4DEB28[type].flags & 0x8000000) || dword_739A8C < dword_7DE318 - 8) {
        dword_739A8C = dword_7DE318;
        v.x = dir->x * 2.5f;
        v.y = dir->y * 2.5f;
        v.z = dir->z * 2.5f;
        if (!sub_345C60(pos, &v, room, 1.0f, 0)) {
            float along;

            along = (randomFloat() - 0.5f) * dir->x * 0.7f;
            v.x = ((randomFloat() - 0.5f) * 0.3f + along) * 2.0f;
            v.y = -1.0f;
            along = (randomFloat() - 0.5f) * dir->z * 0.7f;
            v.z = ((randomFloat() - 0.5f) * 0.3f + along) * 2.0f;
            v.x *= 3.0f;
            v.y *= 3.0f;
            v.z *= 3.0f;
            sub_345C60(pos, &v, room, 1.0f, 2);
        }
    }
}

}
