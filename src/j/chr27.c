/* 0x27B8B0 - 0x27EA0D, tests and events of characters */
#include "actors.h"
#include "effects.h"
#include "game.h"
#include "level.h"
#include "weapons.h"
#include "model.h"
#include "system.h"
#include "random.h"
#include "chrscript.h"
#include "../d/projectile.h"
#include "hits.h"
#include "paths.h"
#include <math.h>
#include "animcalls.h"
#include "chrcalls.h"
#include "matchvars.h"



#define SQ(x) ((x) * (x))

void sub_120FF0(ChrFx *f);
int  sub_272660();                 /* is given four arguments, uses two */
int  sub_275BE0(Prop *prop, int event, int, int);
int  sub_219E0(int sound, int delay, Vec3 *pos);
int *sub_1B5660(WeaponDef *def, int);
void sub_2603B0(Prop *prop, int event);
void sub_276660(Prop *prop);
int  modelMainAnimHasFlags(Prop *model, unsigned __int64 flags);
int  modelBlendAnimHasFlags(Prop *model, unsigned __int64 flags);
int  animStateIsBlending(ObjInst *state);
int  sub_160C60(Prop *prop);
int  sub_61430(Prop *a);
void sub_3795D0(Prop *prop, Prop *body);
void sub_57200(Prop *prop);
int  sub_160A50(int room, int which);
int  sub_159980(Prop *prop, NodeWalk *walk, float limit);
#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif

#define SQ(x) ((x) * (x))

static __forceinline float clamp(float x, float lo, float hi)
{
    return lo > (x > hi ? hi : x) ? lo : (x > hi ? hi : x);
}

static __forceinline float floatAbs(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

static __forceinline void askState(Chr *chr, int state)
{
    if (chr->state != state)
        chr->nextState = state;
}

/* its flags in this mode */
static __forceinline __int64 chrFlags(Chr *chr)
{
    return byte_7DE455 == 10 ? chr->flags10 : chr->flags18;
}

static __forceinline int isHostile(int a, int b)
{
    return sub_15BD00(a, b)->hostile;
}

/* the tick at which b was last looked for by a */
static __forceinline int lastLook(int a, int b)
{
    return sub_15BD00(a, b)->checked;
}

static __inline float wrap360(float x)
{
    float turns = (float)floor(x * (1.0f / 360.0f));
    return x - turns * 360.0f;
}

static __forceinline void freeNode(PathNode *node)
{
    sub_9CCA0(node->index)->flags &= ~0x40000000;
}

/* has the character ammunition for a weapon with flag 0x400 */
int sub_27D510(Chr *chr)
{
    int i;
    for (i = 0; i < 69; i++) {
        if (chr->unk54C[i] && dword_4FA128[i].weapons[1] != -1) {
            WeaponDef *def = &off_4F9BAC[dword_4FA128[i].weapons[1]];
            if ((damageTypeGetFlags(sub_1B5660(def, 0)[1]) & 0x400) && chr->ammo[def->ammo] > 0)
                return 1;
        }
    }
    return 0;
}

/* finds the height of the floor, the room and the path node for the place a character was put at */
static __forceinline void placeOnFloor(Prop *prop)
{
    Chr *chr = prop->chr;

    chr->floorHeight = chr->unkB70 = sub_C3E60(&prop->pos, dword_53A3C8[chr->type48].unk1C, dword_53A3C8[chr->type48].unk24, 0, 0, 0);
    prop->roomNum = sub_C3C50(&prop->pos, 0.1f, 0.1f);
    chr->node = sub_9BCF0(&prop->pos, 0.0f);
}

int sub_27CC20(Prop *prop, int event)
{
    Chr *chr;
    int result = 0;
    switch (event) {
    case 3:
        placeOnFloor(prop);
        break;
    case 1002:
        placeOnFloor(prop);
        break;
    case 1003:
        chr = prop->chr;
        result = -2;
        if (chr->state != 100)
            chr->nextState = 100;
        break;
    }
    return result;
}

void sub_27E980(Prop *prop)
{
    Chr *chr = prop->chr;
    sub_379650(chr->fx.emitters);
    if (byte_7DE455 == 10) {
        sub_228B40(prop);
        sub_15DDA0(prop);
        return;
    }
    chr->flags2C &= ~0x100000;
    S16(prop, 0x10) = 0;
    prop->flags |= 0x60;
    sub_17570(chr, 2);
    sub_5F460(prop, 37, 0.0f, 2.0f);
    sub_E0520(prop);
    prop->obj->unk1A4 &= ~1;
    if (sub_3520B0(&chr->ragdoll))
        sub_351F60(&chr->ragdoll);
}

void sub_27B8B0(Prop *prop)
{
    Chr *chr = prop->chr;
    __int64 old;
    if (chr->state)
        chr->nextState = 0;
    if (byte_7DE455 == 10) {
        old = chr->flags10;
        chr->flags10 = chr->flagsAB0;
    } else {
        old = chr->flags18;
        chr->flags18 = chr->flagsAB0;
    }
    sub_15C310(prop, 1002, 0, 0);
    if (byte_7DE455 == 10)
        chr->flags10 = old;
    else
        chr->flags18 = old;
    sub_15C310(prop, 1001, 0, 0);
    if (chrFlags(chr) == 1 && chr->def->anim94 != -1 && !sub_59F90(prop, 0x20)) {
        sub_D7D10(prop, 0);
        sub_15B1B0(prop, 8);
    }
    if (byte_7DE455 == 10 && (chr->flagsAB0 & 0x70000) && !(chrFlags(chr) & 0x4070060)) {
        if (chr->unk9C0) {
            freeNode(chr->unk9C0);
            chr->unk9C0 = 0;
        }
        if ((chr->flagsAB0 & 0x60000) && chr->unk9C4) {
            freeNode(chr->unk9C4);
            chr->unk9C4 = 0;
        }
    }
}

#define RANDOM_ROUND(lo, hi) ((int)((float)((syncRand() * 2.3283064e-10f) * (double)((hi) - (lo))) + 0.5f) + (lo))

static __forceinline int isOther(Chr *chr, Prop *prop)
{
    return byte_7DE456 == 19 && chr->index >= g_numPlayers && sub_D6C90(chr->type48) && chr->target != prop;
}

/* the enemy to attack: the nearest one; seen: only of those it sees, and at most one character does this in every tick */
Prop *sub_27BA40(Prop *prop, int seen)
{
    Chr *chr = prop->chr;
    Prop *result = 0;
    int count = 0;
    float bestDist = 3.4028235e38f;
    Prop *list[32];
    int i;
    if (seen && dword_74C388 != chr->index)
        return 0;
    if (g_gameFlags & 0x40)
        return g_players[0].prop;
    for (i = 0; i < dword_74C37C; i++) {
        Chr *c = dword_7A3580[i];
        if ((c->flags24 & 8) || c->team == chr->team || (c->flags18 & 0x18000) || (chrFlags(c) & 0x1000) || (c->fx.flags & 4))
            continue;
        if ((c->fx.flags & 0x10) && RANDOM_ROUND(0, dword_4E8CEC / (dword_74C37C - g_numPlayers) * 3))
            continue;
        list[count++] = c->prop;
    }
    if (seen) {
        for (i = 0; i < count; i++) {
            Prop *p = list[i];
            Chr *c = p->chr;
            if (isHostile(c->index, chr->index)) {
                float dist = SQ(prop->pos.x - p->pos.x) + SQ(prop->pos.y - p->pos.y) + SQ(prop->pos.z - p->pos.z);
                if (c->unk080)
                    dist = 0.0f;
                else if (c->flags18 & 0x10000)
                    dist = 3.4028235e38f;
                else if (isOther(c, prop))
                    dist = 3.4028235e38f;
                else if (chr->target == p)
                    dist *= 0.9f;
                if (dist < bestDist) {
                    bestDist = dist;
                    result = p;
                }
            }
        }
    } else {
        for (i = 0; i < count; i++) {
            Prop *p = list[i];
            Chr *c = p->chr;
            float away = (SQ(prop->pos.y - p->pos.y)) + (SQ(prop->pos.z - p->pos.z)) + SQ(prop->pos.x - p->pos.x);
            int n = sub_640C0(c) + 1;
            float dist = n * n * away;
            if (isHostile(c->index, chr->index)) {
                dist *= clamp((10.0f - (dword_7DE318 - lastLook(c->index, chr->index))) * 0.1f, 0.0f, 1.0f) + 1.0f;
            }
            if (isOther(c, prop))
                dist = 3.4028235e38f;
            if (dword_7DE474 && c->index < g_numPlayers) {
                float lead = (floatAbs((float)(c->score - chr->score)) + 1.0f) * 6.0f;
                dist /= lead * lead;
            }
            if (dist < bestDist) {
                bestDist = dist;
                result = p;
            }
        }
    }
    return result;
}

/* go back to the nearest path node that can be reached; after 30 attempts it is put there */
void sub_27BEC0(Prop *prop)
{
    Chr *chr = prop->chr;
    Vec3 *pos;
    int node = 0;
    Vec3 v;
    sub_15B1B0(prop, 4); pos = &prop->pos;
    if (chr->unk9C8 == 0) {
        node = sub_9BCF0(pos, 0.0f);
        chr->unkBE0 = -1;
    } else if (chr->unk9C8 < 30) {
        node = sub_9BCF0(pos, (float)sqrt(SQ(prop->pos.x - g_pathNodes[chr->unkBE0].pos.x) + SQ(prop->pos.y - g_pathNodes[chr->unkBE0].pos.y) + SQ(prop->pos.z - g_pathNodes[chr->unkBE0].pos.z)));
    } else {
        node = sub_9BCF0(pos, 0.0f);
        pos->x = g_pathNodes[node].pos.x;
        prop->pos.y = g_pathNodes[node].pos.y;
        prop->pos.z = g_pathNodes[node].pos.z;
        chr->node = node;
        chr->unk9AC = 0;
        chr->unk9A8 = 0;
        prop->roomNum = g_pathNodes[node].room;
        chr->unk9C8 = 0;
        sub_17570(chr, 0x40);
        sub_15AB80(prop, 1);
        return;
    }
    v.x = g_pathNodes[node].pos.x;
    v.y = g_pathNodes[node].pos.y;
    v.z = g_pathNodes[node].pos.z;
    sub_C5B50(chr->index, pos, &v, dword_53A3C8[chr->type48].unk1C, dword_53A3C8[chr->type48].unk24, 0, 0, 8);
    if (SQ(v.x - g_pathNodes[node].pos.x) + SQ(v.y - g_pathNodes[node].pos.y) + SQ(v.z - g_pathNodes[node].pos.z) < 0.45f * 0.45f) {
        chr->node = node;
        chr->unk9AC = 0;
        chr->unk9A8 = 0;
        chr->unk9C8 = 0;
        sub_17570(chr, 0x40);
    } else {
        chr->unk9C8++;
        chr->unkBE0 = node;
    }
}

void sub_27C0C0(Prop *prop)
{
    Chr *chr = prop->chr;
    chr->unkAD0 = chr->turnLimit;
    chr->flags28 &= ~0x800;
    sub_15B1B0(prop, 1);
    chr->unk030.x = g_pathNodes[chr->node].pos.x;
    chr->unk030.y = g_pathNodes[chr->node].pos.y;
    chr->unk030.z = g_pathNodes[chr->node].pos.z;
    if (chr->unk9B0 < 0.45f * 0.45f) {
        __int64 f = chr->flagsAB8; if (f) { sub_17570(chr, f); chr->flagsAB8 = 0; }
        else if ((byte_7DE455 == 1 && chr->unk080) || chr->target)
            sub_17570(chr, 8);
        else
            sub_17570(chr, 0x10);
        return;
    }
    if (chr == sub_277FE0())
        sub_276660(prop);
    if (chr->flagsAB8 & 0x800)
        return;
    if (byte_7DE455 != 6 && byte_7DE455 != 10) {
        Prop *old = chr->target;
        sub_2B4870(prop);
        if (!chr->target)
            chr->target = old;
    }
    if (chr->target && sub_15E120(chr, 0) && sub_277FE0() != chr
        && (chr->target->kind == 1 || (chr->target->kind == 8 && chr->team != chr->target->chr->team))) {
        if (byte_7DE455 == 6 || byte_7DE455 == 5) {
            { __int64 f = chr->flagsAB8; if (f) sub_17570(chr, f); }
            return;
        }
        if (sub_275620()) { __int64 f = chr->flagsAB8; if (f) { sub_17570(chr, f); return; } }
        if ((chr->gun[1].prop || chr->unk094 == 66 || chr->unk094 == 67) && !(byte_7DE455 == 2 && chr->unk080)) {
            sub_17570(chr, 4);
            return;
        }
    }
    if (chr->unkB30 > 1.5f && (chr->flags28 & 1)) {
        chr->unkB30 = 0.0f;
        sub_17570(chr, 32);
    }
}

/* when the character dword_7DE320 is hurt to death (a guess), its part goes to the character that did it, or to somebody else */
void sub_27C2F0(Damage *hit)
{
    Prop *next;
    if (hit->target != dword_7DE320)
        return;
    if (hit->target)
        sub_120FF0(&hit->target->chr->fx);
    if (hit->weapon && hit->weapon != hit->target && hit->weapon->kind == 8 && !(hit->weapon->chr->flags24 & 8))
        next = hit->weapon;
    else {
        next = hit->target;
        if (next)
            next = sub_64350(next->chr);
        if (!next) {
            next = dword_7DE320;
            if (!next)
                next = g_players[0].prop;
        }
    }
    dword_7DE320 = next;
    next->health = next->maxHealth;
    sub_120F70(&g_chrs[dword_7DE320->chr->index].fx);
}

/* length of the way between two path nodes; limit: give up when it is longer */
static float sub_27C3A0(int from, int to, float limit)
{
    NodeWalk walk;
    if (from == to)
        return 0.0f;
    walk.node = from;
    if (to >= 8000 && to < 8350) {
        PathNode *b = pathGetNode(to);
        PathNode *a = pathGetNode(from);
        walk.target = sub_9CC40(b->index);
        if (b->index == a->id)
            return (float)sqrt(SQ(b->pos.x - a->pos.x) + SQ(b->pos.y - a->pos.y) + SQ(b->pos.z - a->pos.z));
    } else
        walk.target = to;
    walk.unk330 = 0;
    walk.unk334 = 0;
    dword_715F44 = 0.0f;
    dword_715F48 = 0.0f;
    if (sub_159980(g_players[0].prop, &walk, limit) >= 0)
        return dword_715F48 + dword_715F44;
    return 3.4028235e38f;
}

static __inline NodeItems *itemsNear(int node)
{
    NodeItems *items = &dword_715F3C[node];
    return items;
}

/* finds for every path node the pick-ups near it: three weapons, a mounted gun(?), and the nearest of kind 8 and 0x10 */
void sub_27C4A0(void)
{
    int frame = dword_7497A8;
    int i, j, k;
    float dist;
    if (byte_7DE455 == 10)
        return;
    for (i = 0; i < dword_7B6664; i++) {
        float best[3];
        int item[3];
        int count = 0;
        if (!(g_pathNodes[i].flags & 1))
            continue;
        best[2] = 3.4028235e38f;
        for (j = 0; j < dword_7A2BCC; j++) {
            dist = sub_27C3A0(i, dword_7A2960[j].name, best[2]);
            if (dist < best[2]) {
                if (count - 1 == -1 || dist >= best[count - 1]) {
                    if (count - 1 < 2) {
                        item[count] = j;
                        best[count] = dist;
                        count++;
                    }
                } else {
                    for (k = 0; k < count; k++) {
                        if (best[k] > dist) {
                            int m;
                            for (m = count - 1; m >= k; m--) {
                                if (m < 2) {
                                    item[m + 1] = item[m];
                                    best[m + 1] = best[m];
                                }
                            }
                            item[k] = j;
                            best[k] = dist;
                            if (count - 1 < 2)
                                count++;
                            break;
                        }
                    }
                }
            }
        }
        for (k = 0; k < 3; k++) {
            if (k < count)
                itemsNear(i)->weapons[k] = dword_7A2960[item[k]].prop;
            else
                itemsNear(i)->weapons[k] = 0;
        }
        if (dword_74C398 > 0) {
            float nearest = 3.4028235e38f;
            itemsNear(i)->weapon = 0;
            for (j = 0; j < dword_74C398; j++) {
                dist = sub_27C3A0(i, dword_7A3620[j].name, nearest);
                if (dist < nearest) {
                    itemsNear(i)->weapon = (struct NodeWeapon *)&dword_7A3620[j];
                    nearest = dist;
                    itemsNear(i)->distance[2] = dist;
                }
            }
        }
        if (dword_74C390 > 0) {
            float near0 = 3.4028235e38f, near1 = 3.4028235e38f;
            itemsNear(i)->unk00 = 0;
            itemsNear(i)->unk04 = 0;
            for (j = 0; j < dword_74C390; j++) {
                switch (dword_7A36E0[j].prop->pickup->kind) {
                case 8:
                    dist = sub_27C3A0(i, dword_7A36E0[j].name, near0);
                    if (dist < near0) {
                        itemsNear(i)->unk00 = dword_7A36E0[j].prop;
                        near0 = dist;
                        itemsNear(i)->distance[0] = dist;
                    }
                    break;
                case 16:
                    dist = sub_27C3A0(i, dword_7A36E0[j].name, near1);
                    if (dist < near1) {
                        itemsNear(i)->unk04 = dword_7A36E0[j].prop;
                        near1 = dist;
                        itemsNear(i)->distance[1] = dist;
                    }
                    break;
                }
            }
        }
    }
}

/* time since it last moved more than 6 away */
void sub_27C8C0(Chr *chr)
{
    Prop *prop = chr->prop;
    int ticks = dword_7DE318 - chr->campTick;
    if (ticks < 1)
        return;
    chr->campTime += (1.0f / dword_4E8CEC) * dword_4E794C;
    if (SQ(prop->pos.x - chr->campPos.x) + SQ(prop->pos.y - chr->campPos.y) + SQ(prop->pos.z - chr->campPos.z) > 36.0f || ticks > dword_4E794C) {
        chr->campTime = 0.0f;
        chr->campPos.x = prop->pos.x;
        chr->campPos.y = prop->pos.y;
        chr->campPos.z = prop->pos.z;
    }
    chr->campTick = dword_7DE318;
}

/* stand about */
void sub_27C9A0(Prop *prop)
{
    Chr *chr = prop->chr;
    if (byte_7DE455 == 10) {
        if (sub_D6DD0(chr->unk04A)) {
            if (!modelIsPlaying(prop, 2475))
                sub_5F460(prop, 2475, 0.33f, 1.0f);
        } else if (!modelIsPlaying(prop, 37) && !modelIsPlaying(prop, 56) && !modelIsPlaying(prop, 55))
            sub_5F460(prop, 37, 0.33f, 1.0f);
        else if (modelIsPlaying(prop, 37) && sub_59DD0(prop->obj)) {
            int choice = syncRand() & 3;
            if (choice < 2)
                sub_5F460(prop, 37, 0.33f, 1.0f);
            else if (choice == 2)
                sub_5F460(prop, 56, 0.33f, (randomFloat() * 0.4f) + 0.4f);
            else
                sub_5F460(prop, 55, 0.33f, (randomFloat() * 0.4f) + 0.4f);
        }
    } else if (!modelIsPlaying(prop, 37))
        sub_5F460(prop, 37, 0.33f, 1.0f);
}

/* event handler of ordinary characters */
int sub_27CB10(Prop *prop, int event, int arg, int unused)
{
    int result = 0;
    switch (byte_7DE455) {
    case 2:
        result = sub_275BE0(prop, event, arg, unused);
        break;
    case 3:
    case 7:
        result = sub_272660(prop, event, arg, unused);
        break;
    }
    if (event == 4) {
        Chr *chr = prop->chr;
        if (chr->def->anim94 != -1) {
            sub_5F460(prop, chr->def->anim94, 0.0f, 1.0f);
            if (chr->def->anim94 == 2879)
                sub_219E0(840, (int)(dword_4E8CEC * 8.25f), &prop->pos);
            result = -1;
        }
    }
    return result;
}

int sub_27CCD0(Prop *prop, int event)
{
    Chr *chr;
    int result = 0;
    if (event == 1002) {
        chr = prop->chr;
        if (chr->unk9C0)
            g_pathNodes[sub_9CC40(chr->unk9C0->index)].flags &= ~0x40000000;
        sub_1B6650(chr);
        if (chr->unkC14 && (chrFlags(chr) & 1)) {
            Door *d = chr->unkC14->door;
            F32(d, 0x50) = F32(d, 0x50) > 0.0f ? 5.0f : -5.0f;
        }
        chr->unkC14 = 0;
        chr->unk9C0 = 0;
        result = -2;
    }
    return result;
}

int sub_27CDA0(Prop *prop, int event)
{
    Chr *chr;
    int result = 0;
    switch (event) {
    case 1:
    case 3:
        if (sub_26CC80(prop) || sub_26CD50(prop))
            prop->unk0C4 = wrap360(sub_5A220(prop) + prop->heading);
        result = -2;
        break;
    case 7:
        chr = prop->chr;
        chr->unkB30 = 0.0f;
        chr->unkB34 = (float)(syncRand() * 2.3283064e-10f); switch (chr->state) {
        case 1:
        case 7:
            chr->flags28 |= 0x10000;
            break;
        }
        askState(chr, 4);
        result = -1;
        break;
    }
    return result;
}

/* somebody makes noise(?): wake up the characters that can see it */
void sub_27E2F0(Prop *prop)
{
    Chr *chr = prop->chr;
    int i;
    for (i = g_numPlayers; i < dword_74C37C; i++) {
        Chr *c = dword_7A3580[i];
        Prop *p = c->prop;
        if (c->index == chr->index || (c->def->flags & 2))
            continue;
        if (!(chrFlags(c) & 0x1180200) && !(c->flagsAB8 & 0x200))
            continue;
        if (!isHostile(chr->index, c->index))
            continue;
        if (SQ(p->pos.x - prop->pos.x) + SQ(p->pos.y - prop->pos.y) + SQ(p->pos.z - prop->pos.z) > 1600.0f)
            continue;
        if (!sub_161730(c->prop, &prop->pos, chr->unk9BC) && !(c->flags28 & 0x400))
            continue;
        if (c->flags10 & 0x1000000) {
            sub_2603B0(c->prop, 1);
            sub_26D8B0(p, prop);
        } else if (((c->flagsAB8 & 0x200) || sub_174E0(c, 0x200)) && !sub_174E0(c, 1) && !(c->flags24 & 8) && !(c->flags28 & 0x40000000)) {
            sub_2603B0(c->prop, 1);
            c->target = sub_15A540(prop, g_players[0].prop, 0);
            sub_17570(c, 4);
        } else
            sub_160F00(c->def->alarms);
    }
}

/* change its turning speed */
void sub_27EE70(Prop *prop)
{
    Chr *chr = prop->chr;
    if (chr->flags24 & 1) {
        chr->turnSpeed += chr->unkB24;
        if (chr->turnSpeed > chr->unkAD0)
            chr->turnSpeed = chr->unkAD0;
        if (chr->turnSpeed < 0.0f - chr->unkAD0)
            chr->turnSpeed = 0.0f - chr->unkAD0;
    } else if (chr->flags24 & 0x10) {
        chr->unkAD0 = chr->unkB14;
        chr->turnSpeed -= chr->unkB24;
        if (chr->turnSpeed > chr->unkAD0)
            chr->turnSpeed = chr->unkAD0;
        if (chr->turnSpeed < 0.0f - chr->unkAD0)
            chr->turnSpeed = 0.0f - chr->unkAD0;
    } else if (chr->flags24 & 4) {
        if (chr->turnSpeed > 0.0f) {
            chr->turnSpeed -= chr->unkB24;
            if (chr->turnSpeed < 0.0f)
                chr->turnSpeed = 0.0f;
        } else if (chr->turnSpeed < 0.0f) {
            chr->turnSpeed += chr->unkB24;
            if (chr->turnSpeed > 0.0f)
                chr->turnSpeed = 0.0f;
        }
    }
}

/* has it stood still for the last 0.75 seconds although it walks? A guess */
void sub_27EFB0(Prop *prop)
{
    Chr *chr = prop->chr;
    float least, dist, x, y, z;
    chr->flags28 &= ~1;
    if (chr->unkB38 < 0.75f)
        return;
    least = chr->flags2C & 8 ? 0.45f : 0.05f;
    x = prop->pos.x - chr->progressPos.x;
    y = prop->pos.y - chr->progressPos.y;
    z = prop->pos.z - chr->progressPos.z;
    dist = (z * z) + (y * y) + (x * x);
    if (modelMainAnimHasFlags(prop, 0x200) && (!animStateIsBlending(prop->obj) || modelBlendAnimHasFlags(prop, 0x200))
        && !(chr->flags2C & 0x10000) && (dist < least * least || sub_160C60(prop))) {
        if (chrFlags(chr) & 0x40)
            chr->flags28 |= 1;
        else
            chr->flags28 |= 1;
    }
    chr->unkB38 = 0.0f;
    chr->progressPos.x = prop->pos.x;
    chr->progressPos.y = prop->pos.y;
    chr->progressPos.z = prop->pos.z;
}

#define TICK ((1.0f / dword_4E8CEC) * dword_4E794C)
#define FALL_ANIM(chr) (S32((chr)->def, 0x80) < 0 ? 0 : S32((chr)->def, 0x80))

/* script of a dying character: 1 it falls through the floor(?), 2 its animation, 3 a ragdoll, 4 lies there, 5 is taken away */
void sub_27F160(Prop *prop)
{
    Chr *chr = prop->chr;
    int owner;
    scriptUpdate(chr);
    if (byte_7DE455 == 10)
        sub_27E2F0(prop);
    switch (chr->state) {
    case 0:
        sub_15B1B0(prop, 8);
        chr->flags28 &= ~2;
        chr->unkBAC = 0;
        prop->flags &= ~0x40;
        if (sub_3520B0(&chr->ragdoll)) {
            sub_351F30(prop, chr->ragdoll);
            sub_351AF0(prop, chr->ragdoll, TICK);
            scriptSetState(chr, 3);
            break;
        }
        if (chr->flags2C & 0x80000000) {
            scriptSetState(chr, 5);
            break;
        }
        if (chr->def->anim94 != -1 && !sub_59F90(prop, 0x20))
            sub_D7D10(prop, 0);
        if (chr->flags2C & 0x80000) {
            sub_15F0D0(prop);
            prop->unk0B8 = 0.0f;
            scriptSetState(chr, 1);
            break;
        }
        if ((chr->flags2C & 0x40000000) && F32(chr->def, 0x84) == 0.0f) {
            owner = sub_351580();
            if (owner != -1) {
                chr->ragdoll = sub_352200(prop, owner, FALL_ANIM(chr));
                if (chr->ragdoll) {
                    sub_5BC20(prop, owner, 0.1f, 1.0f, sub_5A180(prop));
                    scriptSetState(chr, 3);
                } else {
                    sub_3515A0(owner);
                    sub_15F0D0(prop);
                    scriptSetState(chr, 2);
                }
                break;
            }
        } else if (!sub_59F90(prop, 0x180000000082)) {
            sub_A5CE0(prop, 11, sub_57200);
            prop->room |= 0xFFFF;
            chr->unkB3C = 0.0f;
            prop->pos.x = 0.0f;
            prop->pos.y = 0.0f;
            prop->pos.z = 0.0f;
            prop->prevPos.x = 0.00001f;
            prop->prevPos.y = 0.00001f;
            prop->prevPos.z = 0.00001f;
            prop->heading = 0.0f;
            prop->unk0C0 = 0.0f;
            prop->unk0C8 = 0.0f;
            prop->unk0C4 = 0.0f;
            sub_5C1C0(prop->obj, 1, 0.0f);
        }
        sub_15F0D0(prop);
        scriptSetState(chr, 2);
        break;
    case 1:
        prop->unk0B8 = clamp(prop->unk0B8 - dword_4E794C * 0.01f, -0.6f, 0.0f);
        prop->pos.x += prop->unk0B4 * dword_4E794C;
        prop->pos.y = prop->pos.y + prop->unk0B8;
        prop->pos.z += prop->unk0BC * dword_4E794C;
        if (chr->unkB30 > 5.0f)
            scriptSetState(chr, 5);
        break;
    case 2:
        sub_15F0D0(prop);
        if (chr->def->flags58 & 0x40)
            chr->unkB3C = 0.0f;
        else if (chr->def->flags58 & 0x800)
            chr->flags28 |= 0x4000;
        if ((chr->flags2C & 0x40000000) && F32(chr->def, 0x84) > 0.0f && animSlotGetProgress(prop->obj) > F32(chr->def, 0x84)) {
            owner = sub_351580();
            if (owner != -1) {
                chr->ragdoll = sub_352200(prop, owner, FALL_ANIM(chr));
                if (chr->ragdoll) {
                    sub_5BC20(prop, owner, 0.1f, 1.0f, sub_5A180(prop));
                    scriptSetState(chr, 3);
                } else
                    sub_3515A0(owner);
            }
        }
        if (sub_59DD0(prop->obj)) {
            if (chr->flags28 & 0x1000000)
                scriptSetState(chr, 5);
            else if (chr->def->flags58 & 0x40) {
                if (!sub_160A50(prop->roomNum, 1))
                    scriptSetState(chr, 5);
            } else if (g_roomVisible[prop->roomNum])
                scriptSetState(chr, 4);
            else
                scriptSetState(chr, 5);
        } else {
            if (chr->def->flags58 & 0x200) {
                prop->roomNum = sub_C3C50((Vec3 *)&prop->obj->mtx[12], 0.1f, 0.1f);
                if (!prop->roomNum)
                    prop->roomNum = 213;
            }
            sub_B2FD0(prop, 1);
        }
        if (sub_61430(prop)) {
            if (sub_61630(prop, 0x200, chr->unk9DC + 1)) {
                chr->flags28 |= 2;
                chr->unk9DC++;
            }
            if ((chr->gun[1].prop || chr->unk094 == 66 || chr->unk094 == 67) && sub_61630(prop, 0x4000, 1))
                sub_DAAE0(chr);
        }
        break;
    case 3:
        if (sub_3520B0(&chr->ragdoll)) {
            sub_351F30(prop, chr->ragdoll);
            sub_351AF0(prop, chr->ragdoll, TICK);
            if ((chr->def->flags58 & 0x2000) || !sub_351740(chr->ragdoll))
                break;
            sub_12E60(prop, 13, 0);
        }
        scriptSetState(chr, 5);
        break;
    case 4:
        if (sub_64D10() || ((prop->flags & 1) && (prop->room & 0xFFFF)))
            sub_3795D0(prop, sub_B3630(prop));
        scriptSetState(chr, 5);
        break;
    case 5:
        sub_15F0D0(prop);
        sub_27E980(prop);
        break;
    }
}
