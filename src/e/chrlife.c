/* Characters: walking animation, doors in the way, targets, and what happens when one is removed. */
#include <string.h>
#include "actors.h"
#include "cpu.h"
#include "level.h"
#include "game.h"
#include "system.h"
#include "vec.h"
#include "physics.h"
#include "../d/projectile.h"
#include "maths.h"
#include "paths.h"
#include "chrcalls.h"
#include "shots.h"
#include "animcalls.h"

struct LipSync;

int  sub_B13C0(Prop *door, Prop *who);
void sub_E7CC0(Chr *chr);
void emitterHandleRelease(struct Emitter **handle);
void sub_15B530(char *obj, char *other);
void sub_27EF70(Prop *prop);
int  sub_35DE70(Chr *chr);
int  sub_9C6D0(Vec3 *pos, int from, int *nodes, int *links, int count);

int   sub_E0220(void);
Projectile *projectileGet(int i);
#define DIST_SQ(a, b) (((a).x - (b).x) * ((a).x - (b).x) + ((a).y - (b).y) * ((a).y - (b).y) + ((a).z - (b).z) * ((a).z - (b).z))

#define CHR_FLAGS(chr) (byte_7DE455 == 10 ? (chr)->flags10 : (chr)->flags18)

static __forceinline void animStart(Prop *prop, int anim)
{
    if (!modelIsPlaying(prop, anim))
        sub_5F460(prop, anim, 0.1f, 1.0f);
}

/* go on from the nearest node of the path (guess); to is where the path should end */
void sub_159E50(Prop *prop, Vec3 *to, int a3)
{
    Chr *chr = prop->chr;
    struct { int node[20]; int link[19]; } path;
    int nearest, count, node;

    if (!chr->unk67C || chr->node == -1)
        return;
    count = sub_9D830(chr->node, path.node, path.link, 19, 0x80000, a3) + 1;
    nearest = chr->node;
    node = sub_9C320(&prop->pos, count, &nearest);
    if (node != chr->node) {
        chr->node = node;
        chr->unk9AC = 0;
        chr->unk9A8 = 0;
    }
    if (to)
        chr->nextNode = sub_9C6D0(to, chr->node, path.node, path.link, count - 1);
}

/* turning on the spot (guess): choose the animation by the speed and fit its rate to it */
void sub_1594E0(Prop *prop)
{
    Chr *chr = prop->chr;
    float from, to, seconds, turn;
    if (chr->unk044 == 1) {
        sub_2836D0(prop);
        return;
    }
    if (chr->flags24 & 0x48)
        return;
    if (chr->flags24 & 4)
        animStart(prop, 37);
    else if (chr->turnSpeed >= 0.0f) {
        if (chr->turnSpeed > chr->turnLimit)
            animStart(prop, 38);
        else
            animStart(prop, 42);
    } else {
        if (0.0f - chr->turnLimit > chr->turnSpeed)
            animStart(prop, 39);
        else
            animStart(prop, 43);
    }
    if ((g_animFlags[g_animIndex[prop->obj->slot[0].anim]] & 0x200000) && prop->obj->blend == 0.0f) {
        sub_59B00(prop, &from, &to, &seconds, 2);
        turn = absf(to - from);
        if (absf(turn) > 1.0f && chr->turnSpeed != 0.0f)
            sub_5A070(prop->obj, absf(chr->turnSpeed) * seconds / (turn * 60.0f));
        else
            sub_5A070(prop->obj, 1.0f);
    }
}

/* the prop with an id; the id is cleared when the prop is gone */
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

/* the character walks from one path node to the next through a door: open it, or remember it as closed (guess) */
void sub_15BE70(Prop *prop)
{
    Chr *chr = prop->chr;
    int i;
    if ((g_pathNodes[chr->node].flags & 0x1000000) && (g_pathNodes[chr->nextNode].flags & 0x1000000)
        && !(g_pathNodes[chr->node].flags & 0x800000) && chr->node != chr->nextNode) {
        for (i = 0; i < dword_732A08; i++) {
            Door *door = &dword_732A04[i];
            Prop *p = propOf(&dword_732A04[i].propId);
            if (door->link >= 0) {
                PathLink *link = &g_pathLinks[door->link];
                if (p && ((link->nodeB == chr->nextNode && link->nodeA == chr->node)
                        || (link->nodeA == chr->nextNode && link->nodeB == chr->node))) {
                    if (!sub_B0F60(p) && !sub_B13C0(p, prop))
                        sub_15B530((char *)prop, (char *)p);
                    return;
                }
            }
        }
    }
}

/* add an entry to the current list of at most 10 */
void sub_15BFB0(Prop *item)
{
    int list = dword_7A295C;
    dword_7A2900[list * 11 + dword_7A2900[list * 11] + 1] = (int)item;
    if (dword_7A2900[list * 11] < 10)
        dword_7A2900[list * 11]++;
}

/* a target is gone: the bots that had it look for another one */
void sub_15BFF0(Prop *target)
{
    int i;
    for (i = g_numPlayers; i < g_numPlayers + dword_7A2958; i++) {
        Chr *chr = &g_chrs[i];
        if (chr && chr->prop && chr->target == target && !(CHR_FLAGS(chr) & 1)
            && !(g_animFlags[g_animIndex[chr->prop->obj->slot[0].anim]] & 0x20)) {
            Chr *other = sub_277FE0();
            chr->target = sub_15A540(chr->prop, g_players->prop, 0);
            if (!other || chr != other) {
                if (sub_275620())
                    sub_17570(chr, 16);
                else if (!sub_17510(chr, 0x4488000) && !sub_174E0(chr, 0x100))
                    sub_17570(chr, 8);
            }
        }
    }
}

void sub_15C160(Prop *target)
{
    int i;
    for (i = g_numPlayers; i < g_numPlayers + dword_7A2958; i++) {
        Chr *chr = &g_chrs[i];
        if (chr && chr->prop && chr->target == target) {
            chr->target = sub_15A540(chr->prop, g_players->prop, 0);
            chr->flags2C &= ~0x80;
        }
    }
}

/* too many characters: remove the idle ones (guess) that are farthest from their targets */
void sub_15C1E0(void)
{
    int i, j;
    for (i = 0; i < dword_74C37C - sub_163810(); i++) {
        Chr *found = 0;
        float most = -3.4028235e38f;
        for (j = g_numPlayers; j < dword_74C37C; j++) {
            Chr *chr = dword_7A3580[j];
            if (!(chr->flags24 & 8) && chr->flagsAA8 == CHR_FLAGS(chr) && sub_35DE70(chr)) {
                float distance;
                if (chr->target) {
                    float z = chr->prop->pos.z - chr->target->pos.z;
                    float y = chr->prop->pos.y - chr->target->pos.y;
                    float x = chr->prop->pos.x - chr->target->pos.x;
                    distance = x * x + y * y + z * z;
                } else {
                    distance = 200.0f;
                }
                if (distance > most) {
                    most = distance;
                    found = chr;
                }
            }
        }
        if (!found)
            break;
        sub_27EF70(found->prop);
    }
}

/* remove a character */
void sub_15DDA0(Prop *prop)
{
    Chr *chr = prop->chr;
    sub_379650(chr->fx.emitters);
    sub_15C310(prop, 5, 0, 0);
    sub_15C160(prop);
    sub_15C120(prop);
    sub_15BCC0(prop);
    chr->flags18 = 0;
    chr->flags10 = 0;
    chr->prop->flags &= ~0x61;
    chr->prop->health = 0.0f;
    sub_DAAE0(chr);
    chr->node = -1;
    strncpy(&S8(chr, 0x50), "", 30);
    if (chr->group) {
        dword_74C378--;
        chr->group->alive--;
        chr->group->unk08++;
        chr->group = 0;
    }
    if (chr->flags28 & 0x400000)
        dword_74C378--;
    if (byte_7DE455 == 10) {
        sub_E7CC0(chr);
        if (chr->def->alarms)
            sub_160CF0(prop, chr->def->alarms);
    }
    if (chr->unk9C0) {
        g_pathNodes[sub_9CC40(chr->unk9C0->index)].flags &= ~0x40000000;
        chr->unk9C0 = 0;
    }
    if (propOf(&chr->unkC08))
        sub_17BF70((int *)chr);
    chr->def = 0;
    sub_D74D0(chr);
    chr->target = 0;
    emitterHandleRelease((struct Emitter **)&chr->lipSync);
    sub_DB590(chr->prop);
    propFree(chr->prop);
    chr->prop = 0;
}

/* begin animation 37 when nothing else is going on */
void sub_15E450(Prop *prop)
{
    int type;

    prop->obj->slot[0].unk34 = 0.5f;
    type = prop->obj->skeleton->type;
    if (type == 0 || type == 1 || type == 21 || type == 124) {
        if (!modelIsPlaying(prop, 37)) {
            Chr *chr = prop->chr;
            if (!(chr->flags24 & 8) && !(chr->flags10 & ((__int64)1 << 32))) {
                int node = chr->unk684;
                if (node < 0 || (node >= 8000 && node < 8350) || sub_15D500(prop, node))
                    sub_5F460(prop, 37, 0.33f, 0.5f);
            }
        }
    }
}

/* explodes the mines of a character that lie still and are far from it, or that stick to somebody of another team (guess) */
void sub_159F20(Prop *prop)
{
    Chr *chr = prop->chr;
    int  i;

    for (i = 0; i < sub_E0220(); i++) {
        Projectile *p = projectileGet(i);
        if (p && p->type == 16 && p->target && p->target == chr) {
            if ((p->owner && p->owner->kind == 8 && p->owner->chr->team != chr->team)
                || (p->time > 2.65f && p->way.x == 0.0f && p->way.y == 0.0f && p->way.z == 0.0f
                    && (DIST_SQ(p->unk01C, prop->pos) > 49.0f || p->time > 6.0f)))
                sub_F3950(p, 0);
        }
    }
}

/* is it at a path node, or past it on the way from another? */
int sub_15A180(Prop *prop, int from, int to)
{
    float     along = 0.0f;
    float     reach;
    PathNode *node;

    if (to < 0)
        return 0;
    node = &g_pathNodes[to];
    reach = (prop->chr->flags2C & 0x100) ? 0.1f : 0.45f;
    if (prop->modelNum == 1522)
        reach = 4.0f;
    if (DIST_SQ(node->pos, prop->pos) < reach * reach)
        return 1;
    if (from >= 0 && from != to) {
        sub_49370(&prop->pos, &g_pathNodes[from].pos, &node->pos, 0, &along);
        if (along >= 1.0f)
            return 1;
    }
    return 0;
}

/* path node of its target */
int sub_15A270(Prop *prop)
{
    Chr  *chr = prop->chr;
    Prop *target = chr->target;
    int   node = -1;

    if (!target)
        node = chr->unk684;
    else
        switch (target->kind) {
        case 8:
            node = target->chr->node;
            break;
        case 1:
            node = target->unk110;
            break;
        case 0x200:
            node = g_players->prop->chr->node;
            break;
        case 0x2000:
            node = S32(target->data, 4);
            break;
        }
    return node;
}

void sub_15D470(Prop *prop)
{
    sub_159E50(prop, 0, 0);
}

/* looks for a target and goes for it */
void sub_15DA10(Prop *prop)
{
    Chr *chr = prop->chr;
    int  node;

    chr->target = sub_15A540(prop, g_players->prop, 0);
    if (!chr->target)
        chr->target = g_players->prop;
    switch (chr->target->kind) {
    case 0x40:
        node = chr->target->pickup->node;
        if (node < 0)
            chr->unk684 = g_players->prop->chr->node;
        else
            chr->unk684 = node;
        chr->unk9AC = 0;
        chr->unk9A8 = 0;
        break;
    case 8:
        node = chr->target->chr->node;
        if (node < 0)
            chr->unk684 = g_players->prop->chr->node;
        else
            chr->unk684 = node;
        chr->unk9AC = 0;
        chr->unk9A8 = 0;
        break;
    case 1:
        node = chr->target->unk110;
        if (node < 0)
            chr->unk684 = g_players->prop->chr->node;
        else
            chr->unk684 = node;
        chr->unk9AC = 0;
        chr->unk9A8 = 0;
        break;
    }
    if (sub_D6EC0(chr->unk04A))
        sub_17570(chr, 4);
    else {
        sub_159E50(prop, 0, 0);
        sub_17570(chr, 8);
    }
}

/* goes half a metre to the side of the way to the next node, except in story mode */
void sub_15A050(Prop *prop)
{
    Chr *chr = prop->chr;

    if (byte_7DE455 != 10) {
        PathNode *next = &g_pathNodes[chr->nextNode];
        Vec3  way, side;
        float lengthSq;

        way.x = next->pos.x - g_pathNodes[chr->node].pos.x;
        way.y = next->pos.y - g_pathNodes[chr->node].pos.y;
        way.z = next->pos.z - g_pathNodes[chr->node].pos.z;
        lengthSq = way.z * way.z + way.y * way.y + way.x * way.x;
        if (lengthSq > 1e-7f) {
            float scale = divSqrt(1.0f, lengthSq);
            way.x *= scale;
            way.y *= scale;
            way.z *= scale;
        }
        side.x = way.y * 0.0f - way.z;
        side.y = way.z * 0.0f - way.x * 0.0f;
        side.z = way.x - way.y * 0.0f;
        side.x *= 0.5f;
        side.y *= 0.5f;
        side.z *= 0.5f;
        chr->unk030.x += side.x;
        chr->unk030.y += side.y;
        chr->unk030.z += side.z;
    }
}
