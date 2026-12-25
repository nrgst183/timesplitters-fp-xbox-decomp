/* 0x271950 - 0x27432D, groups of characters that share targets (game mode 3), and small animation tests */
#include <string.h>
#include "actors.h"
#include "game.h"
#include "level.h"
#include "paths.h"             /* here: 0x2735A0 depends on the place of pathGetNode */
#include "maths.h"
#include "weapons.h"
#include "rooms.h"
#include "chrscript.h"
#include "profile.h"
#include "scenes.h"
#include "chrcalls.h"
#include "gamecalls.h"
#include "worldcalls.h"


void sub_2737C0(Prop *prop, StageRec *rec, int);
void sub_272060(Chr *chr, Rec300 *group);
void sub_271B40(Rec300 *t, Prop *prop);

int  sub_271C70(int prop, float);


#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif
#define SQ(x) ((x) * (x))

/* 0xACC a path node to look along, not in Chr yet */
#define NODE_ACC(chr) (*(PathNode **)((char *)(chr) + 0xACC))

static __forceinline float floatAbs(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

static __forceinline float lenSq(Vec3 *v)
{
    return SQ(v->x) + SQ(v->y) + SQ(v->z);
}

/* its flags in this mode */
static __forceinline __int64 chrFlags(Chr *chr)
{
    return byte_7DE455 == 10 ? chr->flags10 : chr->flags18;
}

Rec300 *sub_271950(Chr *chr)
{
    Rec300 *list = 0;
    int count = 0;
    int i, j;
    switch (chr->team) {
    case 1:
        count = dword_74C3B4->numA;
        list = dword_74C3B4->a;
        break;
    case 2:
        count = dword_74C3B4->numB;
        list = dword_74C3B4->b;
        break;
    }
    for (i = 0; i < count; i++)
        for (j = 0; j < list[i].count; j++)
            if (list[i].item[j].chr == chr)
                return &list[i];
    return 0;
}

/* take a prop out of the targets */
void sub_271AB0(Rec300 *group, Prop *prop)
{
    int i;
    if (!group->numTargets)
        return;
    for (i = 0; i < group->numTargets; i++) {
        if (group->target[i].prop == prop) {
            for (; i < group->numTargets - 1; i++) {
                group->target[i].prop = group->target[i + 1].prop;
                group->target[i].time = group->target[i + 1].time;
            }
            group->target[group->numTargets - 1].prop = 0;
            group->target[group->numTargets - 1].time = -1000;
            group->numTargets--;
            return;
        }
    }
}

static __inline char *groupMember(Rec300 *group, Chr *chr)
{
    int i;
    for (i = 0; i < group->count; i++)
        if (group->item[i].chr == chr)
            return (char *)&group->item[i];
    return 0;
}

/* choose a target of the group that the character sees; keeps its present one if it can */
Prop *sub_271BB0(Prop *prop, int a)
{
    Chr *chr = prop->chr;
    Rec300 *group = sub_271950(chr);
    char *seen = groupMember(group, chr);
    Prop *list[10];
    Prop *old, *p;
    int i, count;
    old = chr->target;
    count = 0;
    for (i = 0; i < group->numTargets; i++) {
        p = group->target[i].prop;
        if (p && p->health > 0.0f && seen[i + 8]) {
            if (old == p)
                return old;
            list[count++] = p;
        }
    }
    if (count) {
        p = list[syncRand() % count];
        if (p)
            return p;
    }
    p = sub_27BA40(prop, a);
    if (p)
        return p;
    return old;
}

static __forceinline int nodeTaken(Chr *chr, int node)
{
    int i;
    for (i = g_numPlayers; i < dword_74C37C; i++) {
        Chr *c = dword_7A3580[i];
        if (chr != c && c->team == chr->team && (node == c->node || node == c->unk684))
            return 1;
    }
    return 0;
}

/* go to one of the path nodes of the record: the nearest one that nobody of the team holds; 0 none.
   how: 0 any, 1 the nearest to a player, 2 not far away in another group of nodes. Guesses */
static int sub_271CD0(Prop *prop, StageRec *rec, int how)
{
    int best = -1;
    int i = 0;
    Chr *chr = prop->chr;
    short *name = rec->node;
    PathNode *from = pathGetNode(chr->node);
    float bestDist = 3.4028235e38f;
    for (; *name >= 0 && i < 10; name++, i++) {
        int node = sub_9CC40(*name);
        PathNode *to = pathGetNode(node);
        float dist = MAX(1.0f, sub_275F40(sub_9D4A0(from), sub_9D4A0(to)));
        if (nodeTaken(chr, node))
            dist = 3.4028235e38f;
        else if (dist != 3.4028235e38f) {
            if ((how & 2) && sub_9D4A0(from) != sub_9D4A0(to) && (SQ(from->pos.z - to->pos.z)) + SQ(from->pos.x - to->pos.x) > 225.0f)
                dist = 3.4028235e38f;
            else if (how & 1) {
                int list[10];
                int count = sub_232F40(list, 0, 0, 10);
                int j;
                for (j = 0; j < count; j++) {
                    float d = sub_275F40(sub_9D4A0(pathGetNode(list[j])), sub_9D4A0(to));
                    if (d < 3.4028235e38f)
                        dist = d;
                }
            }
        }
        if (dist < bestDist) {
            best = node;
            bestDist = dist;
        }
    }
    if (best == -1) {
        if (how)
            return 0;
        best = sub_9CC40(rec->node[(int)((float)((syncRand() * 2.3283064e-10f) * (double)(i - 1)) + 0.5f)]);
    }
    if (best < 0)
        chr->unk684 = g_players[0].prop->chr->node;
    else
        chr->unk684 = best;
    chr->unk9A8 = chr->unk9AC = 0;
    return 1;
}

/* move up to n characters from one group to the other */
/* change places with the nearest living character of a later group */
void sub_272060(Chr *chr, Rec300 *group)
{
    Rec300 *list = 0, *found = 0;
    PathNode *node = pathGetNode(chr->unk684);
    float bestDist = 3.4028235e38f;
    int best = -1, passed = 0;
    int count, i, j;
    if (!group)
        return;
    count = 0;
    switch (chr->team) {
    case 1:
        list = dword_74C3B4->a;
        count = dword_74C3B4->numA;
        break;
    case 2:
        list = dword_74C3B4->b;
        count = dword_74C3B4->numB;
        break;
    }
    for (i = 0; i < count; i++) {
        Rec300 *g = &list[i];
        if (g == group) {
            passed = 1;
            continue;
        }
        if (!passed && g && (g->unk04 & 1))
            continue;
        for (j = 0; j < g->count; j++) {
            Chr *c = g->item[j].chr;
            Prop *p = c->prop;
            float dist;
            if (p->health <= 0.0f || (c->flags24 & 8))
                continue;
            dist = SQ(p->pos.x - node->pos.x) + SQ(p->pos.y - node->pos.y) + SQ(p->pos.z - node->pos.z);
            if (dist < bestDist) {
                found = g;
                best = j;
                bestDist = dist;
            }
        }
    }
    if (found) {
        char *mine = groupMember(group, chr);
        char *theirs = (char *)&found->item[best];
        Chr *other = (Chr *)S32(theirs, 0);
        S32(theirs, 0) = (int)chr;
        S32(theirs, 4) = 0;
        memset(theirs + 8, 0, 10);
        S32(mine, 0) = (int)other;
        S32(mine, 4) = 0;
        memset(mine + 8, 0, 10);
    }
}

Rec300 *sub_2723A0(Chr *chr)
{
    Rec300 *list = sub_271950(chr);
    int count, i;
    if (list)
        return list;
    count = 0;
    switch (chr->team) {
    case 1:
        list = dword_74C3B4->a;
        count = dword_74C3B4->numA;
        break;
    case 2:
        list = dword_74C3B4->b;
        count = dword_74C3B4->numB;
        break;
    }
    for (i = 0; i < count; i++) {
        if (list[i].count < list[i].unk0C) {
            list[i].item[list[i].count].chr = chr;
            list[i].count++;
            return &list[i];
        }
    }
    return 0;
}

int sub_272660(Prop *prop, int event)
{
    int result = 0;
    if (event == 3) {
        Chr *chr = prop->chr;
        Rec300 *group = sub_271950(chr);
        if (group && (group->unk04 & 1))
            sub_272060(chr, group);
        result = -2;
    }
    return result;
}

/* is a player near the exit of its node, or another character that goes back nearer to it than this one: a guess */
int sub_2726A0(Prop *prop)
{
    Chr *chr = prop->chr;
    int node = sub_233250(chr->node);
    Vec3 pos;
    int i;
    if (node < 0)
        return 0;
    pos.x = pathGetNode(node)->pos.x;
    pos.y = pathGetNode(node)->pos.y;
    pos.z = pathGetNode(node)->pos.z;
    for (i = 0; i < dword_74C37C; i++) {
        Chr *c = dword_7A3580[i];
        if (c->team == 2 || (c->flags24 & 8))
            continue;
        if (c->index < g_numPlayers) {
            if (SQ(c->prop->pos.x - pos.x) + SQ(c->prop->pos.z - pos.z) < 25.0f)
                return 1;
        } else if (c->flags18 & 0x200000) {
            float dist = SQ(c->prop->pos.x - pos.x) + SQ(c->prop->pos.z - pos.z);
            if (dist > 625.0f)
                continue;
            if ((SQ(prop->pos.x - pos.x) + SQ(prop->pos.z - pos.z)) * 0.8f > dist)
                return 1;
        }
    }
    return 0;
}

/* aim at the target while it is in sight; a guess */
static __forceinline void aimOnly(Prop *prop, Chr *chr, int seen)
{
    if (chr->target && sub_161730(prop, &chr->target->pos, chr->unk9BC)) {
        if (seen) {
            chr->flags28 &= ~0x40000;
            chr->flags28 |= 2;
        }
    } else
        chr->flags28 |= 0x40000;
}

static __forceinline void aimAnim(Prop *prop, Chr *chr)
{
    if (g_animFlags[g_animIndex[prop->obj->slot[0].anim]] & 0x100) {
        chr->flags28 &= ~0x40000;
        if (prop->obj->unk0D0 & 1)
            sub_5C1C0(prop->obj, 2, 0.4f);
    }
}

static __forceinline void aimAtTarget(Prop *prop, Chr *chr, int seen)
{
    aimOnly(prop, chr, seen);
    aimAnim(prop, chr);
}

/* script of an attacker in the missions with sections: 0 choose a goal, 1 go there, 2 fetch a weapon, 3 attack it, 4 use it
   NONMATCHING: 67 instructions at three places: 2729F2, counter and pointer of the loop over the weapons are exchanged; 272BAA, another scratch register;
   272CD0 to 272F7B, of the equal endings behind the aiming in states 2 and 1 the other copy stays. Constants, calls and stores are the same.
   1,200 records with valid pointers: every instruction of the original run, none different. difftest INCOMPLETE x3 (none different, 47 to 55% executed, instruction limit) */
void sub_272800(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = scriptUpdate(chr);
    if (chr->index == dword_7A3500)
        sub_2B53F0(prop);
    switch (chr->state) {
    case 0: {
        int unarmed = 0;
        int i = 0;
        Section *section = sub_232150();
        switch (section->kind) {
        default: {
            int nodes[10];
            Prop *props[10];
            Prop *goal = 0;
            float nearest = 3.4028235e38f;
            int node = -1;
            int count = sub_232F40(nodes, 0, props, 10);
            for (; i < count; i++) {
                float dist = sub_275F40(sub_9D4A0(pathGetNode(chr->node)), sub_9D4A0(pathGetNode(nodes[i])));
                if (dist < nearest) {
                    goal = props[i];
                    node = nodes[i];
                    nearest = dist;
                }
            }
            if (node < 0) {
                sub_17570(chr, 0x10);
                return;
            }
            if (goal)
                chr->unkAF0 = goal;
            SCRIPT_GO_TO(chr, node);
            break;
        }
        case 1: {
            int nodes[10];
            sub_232F40(nodes, 0, 0, 10);
            SCRIPT_GO_TO(chr, nodes[0]);
            chr->unkAF0 = 0;
            break;
        }
        }
        if (dword_79094C == 29 && !section->objective) {
            IdSet *set = sub_6BD30();
            int weapon = 0;
            unarmed = 1;
            for (i = 0; i < set->count && unarmed; i++) {
                if (chr->unk54C[set->item[i]]) {
                    switch (set->item[i]) {
                    case 43:
                    case 44:
                    case 46:
                    case 47:
                        weapon = set->item[i];
                        unarmed = 0;
                        break;
                    }
                }
            }
            if (!unarmed)
                chr->unk094 = weapon;
        }
        if (chr->index == dword_7A3500)
            sub_2B4870(prop);
        aimAtTarget(prop, chr, seen);
        sub_15B1B0(prop, 1);
        sub_1594E0(prop);
        sub_15CD00(prop);
        if (unarmed) {
            SCRIPT_GO_TO(chr, sub_9CC40(1008));
            scriptSetState(chr, 2);
        } else
            scriptSetState(chr, 1);
        break;
    }
    case 2: {
        int node = chr->unk684;

        if (sub_15D500(prop, node)) {
            IdSet *set = sub_6BD30();
            int weapon = 0, armed = 0;
            int i;
            for (i = 0; i < set->count && !armed; i++) {
                if (chr->unk54C[set->item[i]]) {
                    switch (set->item[i]) {
                    case 43:
                    case 44:
                    case 46:
                    case 47:
                        weapon = set->item[i];
                        armed = 1;
                        break;
                    }
                }
            }
            chr->unk094 = weapon;
            SCRIPT_GO_TO(chr, chr->unkAF0->unk110);
            scriptSetState(chr, 1);
        }
        if (chr->target && chr->target->kind == 8) {
            if (chr->index == dword_7A3500)
                sub_2B4870(prop);
            aimAtTarget(prop, chr, seen);
        } else {
            chr->flags28 &= ~0x60000;
            sub_5C1C0(prop->obj, 1, 0.4f);
        }
        sub_15B1B0(prop, 1);
        sub_1594E0(prop);
        sub_15CD00(prop);
        break;
    }
    case 1: {
        Prop *goal = chr->unkAF0;
        if (goal && goal->kind != 0x20000 && goal->kind != 0x40) {
            if (chr->target == goal) {
                if (seen)
                    scriptSetState(chr, 3);
            } else if (chr->index == dword_7A3500) {
                if (SQ(prop->pos.x - goal->pos.x) + SQ(prop->pos.z - goal->pos.z) < 400.0f)
                    chr->target = goal;
            }
        }
        if (sub_15D500(prop, chr->unk684)) {
            goal = chr->unkAF0;
            if (goal && (goal->flags & 1)) {
                if (goal->kind == 0x20000) {
                    KeyedProp *keyed = goal->keyed;
                    sub_15B1B0(prop, 4);
                    if (keyed->mode == 4 || (keyed->on && (keyed->flags & 0x20000)) || (!keyed->on && (keyed->flags & 0x10000))) {
                        chr->unk9E0 = 0.0f;
                        scriptSetState(chr, 4);
                    } else {
                        sub_B88D0(chr->unkAF0, prop);
                        sub_17570(chr, 4);
                    }
                } else if (goal->kind != 0x40) {
                    chr->target = goal;
                    scriptSetState(chr, 3);
                } else {
                    chr->unk030.x = goal->pos.x;
                    chr->unk030.y = goal->pos.y;
                    chr->unk030.z = goal->pos.z;
                }
            } else
                sub_17570(chr, 0x100000);
        }
        if (chr->target != chr->unkAF0 && chr->index == dword_7A3500)
            sub_2B4870(prop);
        if (chr->target && chr->target->kind == 8) {
            if (chr->index == dword_7A3500)
                sub_2B4870(prop);
            aimAtTarget(prop, chr, seen);
        } else {
            chr->flags28 &= ~0x60000;
            sub_5C1C0(prop->obj, 1, 0.4f);
        }
        sub_15B1B0(prop, 1);
        sub_1594E0(prop);
        sub_15CD00(prop);
        break;
    }
    case 3:
        if (!chr->target || chr->target->health <= 0.0f) {
            chr->target = sub_27BA40(prop, 0);
            sub_17570(chr, 4);
            return;
        }
        if (seen && !(dword_79094C == 29 && SQ(prop->pos.x - chr->target->pos.x) + SQ(prop->pos.z - chr->target->pos.z) > 100.0f)) {
            sub_27C9A0(prop);
            sub_158DB0(prop, 0);
            if (floatAbs(chr->unkAE0) < 10.0f)
                chr->flags28 |= 2;
        } else {
            sub_15D500(prop, chr->target->unk110);
            sub_15B1B0(prop, 1);
            sub_1594E0(prop);
            sub_15CD00(prop);
        }
        if (sub_271C70((int)chr->target, 2.25f)) {
            chr->target = sub_27BA40(prop, 0);
            sub_17570(chr, 4);
        }
        aimAnim(prop, chr);
        break;
    case 4: {
        KeyedProp *keyed = chr->unkAF0->keyed;
        sub_B8C60(chr->unkAF0, prop);
        if (keyed->on)
            sub_17570(chr, 0x10);
        if (chr->index == dword_7A3500)
            sub_2B4870(prop);
        aimOnly(prop, chr, seen);
        sub_27C9A0(prop);
        aimAnim(prop, chr);
        sub_158F80(prop, chr->unkAF0, 0);
        break;
    }
    default:
        break;
    }
    if (chr->flags28 & 1) {
        scriptPutAside(chr);
        sub_17570(chr, 32);
    }
}

/* once in every tick: which of the targets of its group the character dword_7A3500 sees; the group forgets those it has not seen for two seconds */
void sub_273240(void)
{
    Chr *chr = &g_chrs[dword_7A3500];
    Rec300 *group = sub_271950(chr);
    StageRec *rec = sub_271950(chr)->rec;
    char *seen = groupMember(group, chr);
    int i, n, done;
    if (!dword_4E7944)
        return;
    if (rec->unk06 == 1) {
        for (i = 0; i < dword_74C37C; i++) {
            Chr *c = dword_7A3580[i];
            if (chr->team != c->team && sub_9C590(sub_9D4A0(pathGetNode(c->node))) == rec->unk08) {
                Prop *p = c->prop;
                if (p->health >= 0.0f)
                    sub_271B40(group, p);
            }
        }
    }
    switch (rec->unk06) {
    case 1:
        for (i = 0; i < 10 && group->numTargets > 0; i++) {
            Prop *p = group->target[i].prop;
            if (p && !(p->health > 0.0f && dword_7DE318 - group->target[i].time <= dword_4E8CEC * 2))
                sub_271AB0(group, p);
        }
    }
    if (group->numTargets <= 0)
        return;
    done = 0;
    n = S32(seen, 4);
    if (n > group->numTargets)
        n = 0;
    for (i = 0; i < group->numTargets && !done; i++) {
        Prop *p = group->target[n].prop;
        if (p && p->health > 0.0f) {
            int flags = chr->prop->flags;
            Vec3 from, hit, dir;
            Prop *other;
            from.x = chr->neckPos.x;
            from.y = chr->neckPos.y;
            from.z = chr->neckPos.z;
            dir.x = p->centre.x + p->pos.x;
            dir.y = p->centre.y + p->pos.y;
            dir.z = p->centre.z + p->pos.z;
            dir.x -= from.x;
            dir.y -= from.y;
            dir.z -= from.z;
            chr->prop->flags &= ~0x60;
            other = sub_88C60(chr->prop->roomNum, &from, &dir, 0, &hit, 0, 0, 0x2000070, 0, 0);
            hit.x -= from.x;
            hit.y -= from.y;
            hit.z -= from.z;
            if (!other || other == p || lenSq(&dir) < lenSq(&hit))
                seen[n + 8] = 1;
            else
                seen[n + 8] = 0;
            chr->prop->flags = flags;
            done = 1;
        }
        n = (n + 1) % group->numTargets;
    }
    S32(seen, 4) = n;
    if (!done) {
        group->numTargets = 0;
        return;
    }
    if (!(chr->flags18 & 0x200000)) {
        Prop *p = sub_271BB0(chr->prop, 0);
        if (p)
            chr->target = p;
    }
}

static __forceinline float nodeDistSq(int node, float *x, float *z)
{
    return SQ(*x - pathGetNode(node)->pos.x) + SQ(*z - pathGetNode(node)->pos.z);
}

/* may the character give up its place: a guess */
int sub_2735A0(Prop *prop, StageRec *rec)
{
    Chr *chr = prop->chr;
    int found = 0, near = 0;
    int time, section, node, i;
    if (chr->team == 2)
        return 0;
    section = sub_232100();
    if (!section)
        time = dword_7DE318;
    else
        time = dword_7DE318 - S32(&dword_78CECC[dword_74C3B0->sections[section - 1].objective], 0x34);
    for (i = 0; i < g_numPlayers && !found; i++)
        if (dword_7A3580[i]->team == 1)
            found = 1;
    node = sub_233250(chr->node);
    if (node >= 0)
        near = nodeDistSq(node, &prop->pos.x, &prop->pos.z) < 64.0f;
    if ((!found && time / dword_4E8CEC > 20.0f) || near || time / dword_4E8CEC > chr->unkB04 * 4.0f + 60.0f) {
        if (sub_2726A0(prop))
            return 0;
        for (i = g_numPlayers; i < dword_74C37C; i++) {
            Chr *c = dword_7A3580[i];
            if (c->team != 2 && !(c->flags24 & 8) && (c->flags18 & 0x200000))
                return 0;
        }
        return 1;
    }
    return 0;
}

static __forceinline void askState(Chr *chr, int state)
{
    if (chr->state != state)
        chr->nextState = state;
}

/* choose what the character does for the place of its group */
void sub_2737C0(Prop *prop, StageRec *rec, int force)
{
    Chr *chr = prop->chr;
    PathNode *node;
    Prop *target;
    float dist;
    if (sub_2735A0(prop, rec)) {
        sub_17570(chr, 0x200000);
        return;
    }
    if (!(chr->flags18 & 0x100000))
        return;
    if (chr->index == dword_7A3500 || force) {
        short *name = rec->node;
        int i = 0;
        int present = sub_9A4C0(chr->unk684);
        int missing = 1;
        for (; *name >= 0 && i < 10 && missing; i++, name++)
            if (*name == present)
                missing = 0;
        if (missing) {
            sub_271CD0(prop, rec, 0);
            askState(chr, 1);
            return;
        }
    }
    if (chr->state == 1 || chr->state == 4)
        return;
    node = pathGetNode(chr->unk684);
    if (chr->index == dword_7A3500) {
        switch (rec->kind) {
        case 2:
        case 3:
            if (chr->unkB30 > 5.0f && sub_271CD0(prop, rec, 2)) {
                askState(chr, 4);
                return;
            }
            break;
        case 1:
            if (sub_2726A0(prop)) {
                target = sub_271BB0(prop, 0);
                if (target) {
                    chr->target = target;
                    sub_17570(chr, 8);
                    return;
                }
            }
            if (chr->unkB30 > 7.0f && sub_271CD0(prop, rec, 1)) {
                askState(chr, 1);
                return;
            }
            break;
        case 0:
            if (chr->unkB30 > 10.0f) {
                target = sub_271BB0(prop, 0);
                if (target) {
                    chr->target = target;
                    sub_17570(chr, 8);
                    return;
                }
            }
            break;
        }
    }
    dist = SQ(prop->pos.x - node->pos.x) + SQ(prop->pos.z - node->pos.z);
    switch (rec->kind) {
    case 2:
    case 3:
        if (dist > 0.25f && !g_roomVisible[prop->roomNum] && !g_roomVisible[node->room]) {
            prop->pos.x = node->pos.x;
            prop->pos.y = node->pos.y;
            prop->pos.z = node->pos.z;
            return;
        }
        if (dist > 2.25f)
            askState(chr, 1);
        break;
    case 0:
    case 1:
        if (dist > 9.0f)
            askState(chr, 1);
        break;
    }
}

/* script of a character of a group: 0 choose a place, 1 go there, 2 stand, 3 crouch(?), 4 go there on guard */
void sub_273A20(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = scriptUpdate(chr);
    StageRec *rec = sub_271950(chr)->rec;
    if (chr->index == dword_7A3500)
        sub_2B53F0(prop);
    switch (chr->state) {
    case 0:
        if (sub_2735A0(prop, rec))
            sub_17570(chr, 0x200000);
        else {
            sub_271CD0(prop, rec, 0);
            scriptSetState(chr, 1);
        }
        sub_15B1B0(prop, 1);
        sub_1594E0(prop);
        sub_15CD00(prop);
        break;
    case 1:
        if (chr->index == dword_7A3500)
            sub_2B4870(prop);
        aimAtTarget(prop, chr, seen);
        sub_15B1B0(prop, 1);
        sub_1594E0(prop);
        sub_15CD00(prop);
        if (!chr->target || chr->target->health <= 0.0f || chr->index == dword_7A3500)
            sub_2B4870(prop);
        else if (seen) {
            switch (rec->kind) {
            case 0:
            case 1:
                sub_17570(chr, 4);
                return;
            }
        }
        if (sub_15D500(prop, chr->unk684)) {
            chr->unkB30 = 0.0f;
            sub_15B1B0(prop, 4);
            switch (rec->kind) {
            case 1:
            case 3:
                scriptSetState(chr, 2);
                break;
            default:
                scriptSetState(chr, 3);
                break;
            }
        }
        if (chr->index == dword_7A3500)
            sub_2737C0(prop, rec, 0);
        break;
    case 2:
        if (!modelIsPlaying(prop, 451))
            sub_5F460(prop, 451, 0.33f, 1.0f);
        if (!chr->target || chr->target->health <= 0.0f || chr->index == dword_7A3500)
            sub_2B4870(prop);
        else if (seen) {
            if (rec->kind == 1)
                sub_17570(chr, 4);
        }
        if (seen) {
            sub_158DB0(prop, 0);
            chr->unkB30 = 0.0f;
        } else if (NODE_ACC(chr))
            sub_159300(prop, NODE_ACC(chr)->heading, 0);
        else
            sub_159300(prop, chr->unk67C->heading, 0);
        if (chr->index == dword_7A3500)
            sub_2B4870(prop);
        aimAtTarget(prop, chr, seen);
        if (chr->index == dword_7A3500)
            sub_15D470(prop);
        sub_2737C0(prop, rec, 0);
        break;
    case 3:
        if (!chr->target || chr->target->health <= 0.0f || chr->index == dword_7A3500)
            sub_2B4870(prop);
        else if (seen) {
            switch (rec->kind) {
            case 0:
            case 1:
                sub_17570(chr, 4);
            }
        }
        if (seen) {
            sub_158DB0(prop, 0);
            chr->unkB30 = 0.0f;
        } else if (NODE_ACC(chr))
            sub_159300(prop, NODE_ACC(chr)->heading, 0);
        else
            sub_159300(prop, chr->unk67C->heading, 0);
        if (chr->index == dword_7A3500)
            sub_2B4870(prop);
        aimAtTarget(prop, chr, seen);
        sub_27C9A0(prop);
        if (chr->index == dword_7A3500)
            sub_15D470(prop);
        sub_2737C0(prop, rec, 0);
        break;
    case 4:
        if (chr->index == dword_7A3500)
            sub_2B4870(prop);
        aimAtTarget(prop, chr, seen);
        sub_15B1B0(prop, 1);
        sub_1594E0(prop);
        sub_15CD00(prop);
        if (!chr->target || chr->target->health <= 0.0f || chr->index == dword_7A3500)
            sub_2B4870(prop);
        if (seen || sub_15D500(prop, chr->unk684)) {
            chr->unkB30 = 0.0f;
            sub_15B1B0(prop, 4);
            if (rec->kind == 2)
                scriptSetState(chr, 3);
            else
                scriptSetState(chr, 2);
        }
        if (chr->index == dword_7A3500)
            sub_2737C0(prop, rec, 0);
        break;
    }
    if (chr->flags28 & 1) {
        scriptPutAside(chr);
        sub_17570(chr, 32);
    }
}

/* give a group another record of the level */
void sub_2740F0(int id, int recId)
{
    Rec300 *group = sub_271A40(id);
    StageRec *rec = sub_2719F0(recId);
    Prop *list[10];
    int i;
    if (!group || !rec || group->rec == rec)
        return;
    group->rec = rec;
    memset(group->target, 0, 10 * sizeof(int));     /* the original clears only half of them */
    if (!S16(rec, 6)) {
        group->numTargets = propGroupList(S32(rec, 8), list, 10);
        for (i = 0; i < group->numTargets; i++) {
            group->target[i].prop = list[i];
            group->target[i].time = dword_7DE318;
        }
    }
    for (i = 0; i < group->count; i++) {
        Chr *chr = group->item[i].chr;
        if (!(chr->flags24 & 8) && !((byte_7DE455 == 10 ? chr->flags10 : chr->flags18) & 1) && (chr->flags18 & 0x100000))
            sub_2737C0(chr->prop, rec, 1);
    }
}

void sub_274210(void)
{
    LevelSetup *setup = sub_6A850(dword_79094C);
    int i;
    if (!setup || setup->numUnkEC <= 0 || byte_7DE455 != 3)
        return;
    for (i = 0; i < setup->numUnkEC; i++) {
        Rec300Def *def = &setup->unkEC[i];
        Rec300 *group;
        switch (def->kind) {
        case 0:
            group = &dword_74C3B4->b[dword_74C3B4->numB++];
            break;
        case 1:
            group = &dword_74C3B4->a[dword_74C3B4->numA++];
            break;
        default:
            continue;
        }
        group->id = def->id;
        group->unk0C = def->numNodes;
        group->count = 0;
        group->unk04 = def->unk0C;
        sub_2740F0(group->id, def->rec);
    }
    dword_74C3B4->total = dword_74C3B4->numB + dword_74C3B4->numA;
    for (i = g_numPlayers; i < dword_74C37C; i++)
        sub_2723A0(dword_7A3580[i]);
}

/* a target for a turret: one of the props its team has seen, or an enemy in sight */
Prop *sub_272450(Prop *prop)
{
    Unit *unit = prop->unit;
    Prop *seen[40];
    Prop *result = 0;
    int numSeen = 0;
    Rec300 *list = 0;
    int count = 0;
    int i, j;
    switch (unit->team) {
    case 1:
        count = dword_74C3B4->numA;
        list = dword_74C3B4->a;
        break;
    case 2:
        count = dword_74C3B4->numB;
        list = dword_74C3B4->b;
        break;
    }
    for (i = 0; i < count; i++) {
        for (j = 0; j < 10; j++) {
            Prop *p = list[i].target[j].prop;
            if (p && p->health > 0.0f)
                seen[numSeen++] = p;
        }
    }
    if (numSeen)
        result = seen[syncRand() % numSeen];
    for (i = 0; i < dword_74C37C; i++) {
        Chr *c;
        if (result)
            return result;
        c = dword_7A3580[i];
        if (c) {
            Prop *p = c->prop;
            if (!(c->flags24 & 8) && !(chrFlags(c) & 1) && c->team != unit->team && sub_244B20(prop, p, 1, 0))
                return p;
        }
    }
    return result;
}

void sub_271FB0(int from, int n, int to)
{
    Rec300 *a = sub_271A40(from);
    Rec300 *b = sub_271A40(to);
    int i;
    if (a && b) {
        n = MIN(a->count, n);
        n = MIN(b->unk0C - b->count, n);
        for (i = a->count - 1; i >= a->count - n; i--) {
            b->item[b->count].chr = a->item[i].chr;
            b->item[b->count].unk04 = 0;
            memset(b->item[b->count].unk08, 0, 10);
            b->count++;
            a->item[i].chr = 0;
        }
        a->count -= n;
    }
}
