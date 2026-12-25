/* 0x2719F0 - 0x27FE30 */
#include "j.h"
#include "level.h"
#include "actors.h"
#include "game.h"
#include "model.h"
#include "maths.h"
#include "effects.h"
#include "../e/vehicle.h"
#include "chrscript.h"
#include "cpu.h"
#include "random.h"
#include "weapons.h"
#include "paths.h"
#include "spawn.h"
#include <math.h>
#include "chrcalls.h"
#include "scenes.h"
#include "loading.h"
#include "propcalls.h"
#include "drawcalls.h"
#include "worldcalls.h"

#define TO_FLOAT(x) ((float)(x))

typedef struct State16 { int hidden; int time; int unk8, unkC; } State16;
typedef struct AnimSet { int unk0; int a; int unk8, unkC; int b; int unk14[4]; } AnimSet;

extern Chr *dword_78B2C8;
extern int   dword_520660[13][3][3];                        /* animations by sub_2771C0: walking, the same with dword_78B250, standing */

int   sub_2771C0(void);
void  sub_2774D0(void);
int   sub_9C5F0(int area, int *groups, int max);

extern int dword_78B200, dword_78B208;

#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif

#define SQ(x) ((x) * (x))
#define SETUP(p) dword_74C36C->chrs[(p)->chr->setup]

/* its flags in this mode */
static __forceinline __int64 chrFlags(Chr *chr)
{
    return byte_7DE455 == 10 ? chr->flags10 : chr->flags18;
}

StageRec *sub_2719F0(int id)
{
    LevelSetup *s = sub_6A850(dword_79094C);
    int i;
    for (i = 0; i < s->numRecs; i++)
        if (s->recs[i].id == id)
            return &s->recs[i];
    return 0;
}

Rec300 *sub_271A40(int id)
{
    int i;
    for (i = 0; i < dword_74C3B4->numA; i++)
        if (dword_74C3B4->a[i].id == id)
            return &dword_74C3B4->a[i];
    for (i = 0; i < dword_74C3B4->numB; i++)
        if (dword_74C3B4->b[i].id == id)
            return &dword_74C3B4->b[i];
    return 0;
}

/* remembers when something was last seen, at most ten entries */
void sub_271B40(Rec300 *t, Prop *prop)
{
    int i;
    if (t->numTargets == 10)
        return;
    for (i = 0; i < t->numTargets; i++) {
        if (t->target[i].prop == prop) {
            t->target[i].time = dword_7DE318;
            return;
        }
    }
    t->target[t->numTargets].time = dword_7DE318;
    t->target[t->numTargets].prop = prop;
    t->numTargets++;
}

Prop *sub_274510(int team)
{
    int i;
    for (i = 0; i < dword_74C37C; i++) {
        Chr *c = dword_7A3580[i];
        if (byte_7DE455 == 1) {
            if (c->unk080)
                return c->prop;
        } else if (byte_7DE455 == 2) {
            if (c->unk080 && c->team == team)
                return c->prop;
        }
    }
    return 0;
}

static __inline int isTeamMode(void)
{
    if (!byte_7DE402)
        return 0;
    return byte_7DE455 == 2;
}

void sub_275640(int player)
{
    int hidden;
    if (isTeamMode()) {
        hidden = !sub_274380(player);
        if (hidden != dword_74C3B8[player * 4 - 2]) {
            dword_74C3B8[player * 4 - 2] = hidden;
            dword_74C3B8[player * 4 - 1] = dword_7DE318;
        }
    }
}

static __forceinline void askState(Chr *chr, int state)
{
    if (chr->state != state)
        chr->nextState = state;
}

static __forceinline int isHostile(int a, int b) { return sub_15BD00(a, b)->hostile; }
static __forceinline int lastLook(int a, int b) { return sub_15BD00(a, b)->checked; }      /* the tick at which b was last looked for by a */

static __forceinline int firstFrom(int setup)
{
    int i;
    for (i = 0; i < dword_78B210; i++)
        if (setup <= dword_78B240[i])
            return i;
    return -1;
}

int sub_276A10(Prop *p)
{
    float dz = p->pos.z - dword_78B2C8->prop->pos.z;
    float dy = p->pos.y - dword_78B2C8->prop->pos.y;
    float dx = p->pos.x - dword_78B2C8->prop->pos.x;
    if (dx * dx + dy * dy + dz * dz > dword_78B204)
        return 1;
    return dword_74C36C->chrs[p->chr->setup].unk3E;
}

/* count the characters of each team: players in the second number, the others in the first */
void sub_274590(void)
{
    int i;
    dword_74C3B8[0] = 0;
    dword_74C3B8[1] = 0;
    dword_74C3B8[4] = 0;
    dword_74C3B8[5] = 0;
    for (i = 0; i < g_numPlayers; i++)
        dword_74C3B8[dword_7A3580[i]->team * 4 - 3]++;
    for (i = g_numPlayers; i < dword_74C37C; i++)
        dword_74C3B8[dword_7A3580[i]->team * 4 - 4]++;
}

/* the prop with an id, 0 when it is gone; the id is then cleared */
static __forceinline Prop *propOf(unsigned int *id)
{
    Prop *found;
    if (*id) {
        Prop *slot = &g_props[*id >> 22];
        if (slot->id == *id)
            found = slot;
        else {
            *id = 0;
            found = 0;
        }
    } else
        found = 0;
    return found;
}

/* gives the character a seat in the vehicle of dword_78B2C8, by kind in one of two orders */
void sub_276660(Prop *prop)
{
    Chr *chr = prop->chr;
    ChrSetup *setup = &SETUP(prop);
    Prop *vehicle;
    int seat, first[4], second[5];
    int *order;
    int i, found;
    if (setup->type != 2)
        return;
    vehicle = propOf(&dword_78B2C8->unkC08);
    seat = sub_17A0A0(dword_78B2C8);
    first[0] = 4;
    first[1] = 3;
    first[2] = 1;
    first[3] = 1;
    second[0] = 0;
    second[1] = 4;
    second[2] = 3;
    second[3] = 1;
    second[4] = 1;
    if (!vehicle)
        return;
    if (setup->flags & 0x8000000) {
        if (seat)
            return;
        order = first;
    } else {
        if (!(setup->flags & 0x4000000))
            return;
        if (seat <= -1)
            return;
        if (!seat || !sub_177E90(vehicle))
            order = first;
        else {
            if (dword_79094C == 4) {
                Vec3 lo, hi;
                hi.x = lo.x = vehicle->centre.x + vehicle->pos.x;
                hi.z = lo.z = vehicle->centre.z + vehicle->pos.z;
                hi.x += vehicle->unk1C0.x;
                lo.x -= vehicle->unk1C0.x;
                hi.z += vehicle->unk1C0.z;
                lo.z -= vehicle->unk1C0.z;
                if (lo.x > 18.0f && hi.x < 57.5f && lo.z > -42.5f && hi.z < -13.5f)
                    return;
                order = second;
            } else
                order = second;
        }
    }
    i = 0;
    found = -1;
    vehicle = objFromId(&dword_78B2C8->unkC08);
    do {
        int next = 0;
        do {
            int number = next;
            Seat *s = sub_172C80(vehicle, &next);
            if (s->kind == order[i] && !propOf(&s->rider)) {
                found = number;
                break;
            }
        } while (next);
        i++;
    } while (found == -1 && i < 3 && order[i] >= 0);
    sub_17CF30(vehicle, prop, found);
    sub_17570(chr, 0x8000);
}

/* length of the way from one path node to another, 0 when they are the same place */
static float sub_276250(int from, int to)
{
    NodeWalk walk;
    int result;
    walk.node = from;
    walk.target = to;
    walk.unk330 = 0;
    walk.unk334 = 0;
    dword_715F44 = 0.0f;
    dword_715F48 = 0.0f;
    result = sub_1596F0(g_players[0].prop, (int *)&walk, 0);
    if (result == -1)
        return 0.0f;
    if (result > -1)
        return MAX(dword_715F48, dword_715F44);
    return 3.4028235e38f;
}

static __forceinline float distXZ(Vec3 *a, Vec3 *b)
{
    return (float)sqrt(SQ(a->x - b->x) + SQ(a->z - b->z));
}

static __forceinline float floatAbs(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

static __forceinline float nodeDist(float *z, float *x, Chr *chr)
{
    return (float)sqrt(SQ(*x - pathGetNode(chr->node)->pos.x) + SQ(*z - pathGetNode(chr->node)->pos.z));
}

/* how the character that goes with the first player has to walk: 0 as usual, 1 run, 2 wait, 3 faster. A guess */
static int sub_2762E0(Prop *prop)
{
    Chr *chr = prop->chr;
    Chr *leader = g_players[0].prop->chr;
    float mine = sub_276250(chr->node, chr->unk684);
    float his = sub_276250(leader->node, chr->unk684);
    float apart = TO_FLOAT(sqrt(SQ(g_players[0].prop->pos.x - prop->pos.x) + SQ(g_players[0].prop->pos.z - prop->pos.z)));
    float off = TO_FLOAT(sqrt((SQ(g_players[0].prop->pos.x - pathGetNode(leader->node)->pos.x)) + (SQ(g_players[0].prop->pos.z - pathGetNode(leader->node)->pos.z))));
    float gap = floatAbs(mine - his);
    float own;
    own = nodeDist(&prop->pos.z, &prop->pos.x, leader);
    if (own > apart) {
        if (mine > his)
            his = off + his;
        else
            his = his - off;
    } else {
        if (his > mine)
            his = off + his;
        else
            his = his - off;
    }
    if (mine - (float)sqrt(SQ(prop->pos.x - chr->unk67C->pos.x) + SQ(prop->pos.z - chr->unk67C->pos.z)) > his && gap > 3.0f)
        return 3;
    if (gap > 15.0f)
        return 2;
    if (gap > 8.0f)
        return 1;
    return 0;
}

/* is the character dword_78B2C8 far away, or at one of four path nodes of the setup */
int sub_2768F0(Prop *p)
{
    Chr *chr = p->chr;
    int node = dword_78B2C8->node;
    float dz = p->pos.z - dword_78B2C8->prop->pos.z;
    float dy = p->pos.y - dword_78B2C8->prop->pos.y;
    float dx = p->pos.x - dword_78B2C8->prop->pos.x;
    if (dx * dx + dy * dy + dz * dz > dword_78B204)
        return 1;
    if (node == sub_9CC40(dword_74C36C->chrs[chr->setup].name))
        return 1;
    if (dword_74C36C->chrs[chr->setup].nodes[1] != -1 && node == sub_9CC40(dword_74C36C->chrs[chr->setup].nodes[1]))
        return 1;
    if (dword_74C36C->chrs[chr->setup].nodes[2] != -1 && node == sub_9CC40(dword_74C36C->chrs[chr->setup].nodes[2]))
        return 1;
    if (dword_74C36C->chrs[chr->setup].nodes[3] != -1 && node == sub_9CC40(dword_74C36C->chrs[chr->setup].nodes[3]))
        return 1;
    return 0;
}

/* the same with three path nodes */
int sub_276A80(Prop *p)
{
    Chr *chr = p->chr;
    int node = dword_78B2C8->node;
    float dz = p->pos.z - dword_78B2C8->prop->pos.z;
    float dy = p->pos.y - dword_78B2C8->prop->pos.y;
    float dx = p->pos.x - dword_78B2C8->prop->pos.x;
    if (dx * dx + dy * dy + dz * dz > dword_78B204)
        return 1;
    if (node == sub_9CC40(dword_74C36C->chrs[chr->setup].nodes[1]))
        return 1;
    if (dword_74C36C->chrs[chr->setup].nodes[2] != -1 && node == sub_9CC40(dword_74C36C->chrs[chr->setup].nodes[2]))
        return 1;
    if (dword_74C36C->chrs[chr->setup].nodes[3] != -1 && node == sub_9CC40(dword_74C36C->chrs[chr->setup].nodes[3]))
        return 1;
    return 0;
}

void sub_276B60(Prop *prop)
{
    Chr *chr = prop->chr;
    int node = dword_78B2C8->node;
    int first = firstFrom(chr->setup);
    int last, i;
    if (first == -1)
        return;
    last = first + 4;
    if (last >= dword_78B210)
        last = dword_78B210 - 1;
    dword_78B220++;
    if (dword_78B220 > last)
        dword_78B220 = first;
    i = dword_78B240[dword_78B220];
    if (dword_74C36C->chrs[i].unk3E)
        return;
    if (dword_74C36C->chrs[i].unk0C != 3 && node == sub_9CC40(dword_74C36C->chrs[i].name)) {
        dword_74C36C->chrs[i].unk3E = 1;
        return;
    }
    if (dword_74C36C->chrs[i].nodes[1] != -1 && node == sub_9CC40(dword_74C36C->chrs[i].nodes[1])) {
        dword_74C36C->chrs[i].unk3E = 1;
        return;
    }
    if (dword_74C36C->chrs[i].nodes[2] != -1 && node == sub_9CC40(dword_74C36C->chrs[i].nodes[2])) {
        dword_74C36C->chrs[i].unk3E = 1;
        return;
    }
    if (dword_74C36C->chrs[i].nodes[3] != -1 && node == sub_9CC40(dword_74C36C->chrs[i].nodes[3]))
        dword_74C36C->chrs[i].unk3E = 1;
}

/* the nearest character of the type the setup names: an enemy, or if there is none another one */
Prop *sub_276D10(Prop *p)
{
    Chr *chr = p->chr;
    int enemy = -1, other = -1;
    float enemyDist = 3.4028235e38f, otherDist = 3.4028235e38f;
    int i;
    for (i = 0; i < dword_74C37C; i++) {
        Chr *c = dword_7A3580[i];
        float d;
        if (c->index == chr->index || i < g_numPlayers)
            continue;
        if (c->def->type != SETUP(p).name || (c->flags24 & 8))
            continue;
        if ((c->fx.flags & 4) && !sub_D6D00(c->type48) && !sub_350E70(c, 2) && !(c->flags28 & 0x4000000))
            continue;
        if (isHostile(chr->index, c->index)) {
            d = SQ(chr->prop->pos.x - c->prop->pos.x) + SQ(chr->prop->pos.y - c->prop->pos.y) + SQ(chr->prop->pos.z - c->prop->pos.z);
            if (chr->target == c->prop)
                d *= 0.8f;
            if (d < enemyDist) {
                enemyDist = d;
                enemy = i;
            }
        } else if (enemy == -1) {
            d = SQ(chr->prop->pos.x - c->prop->pos.x) + SQ(chr->prop->pos.y - c->prop->pos.y) + SQ(chr->prop->pos.z - c->prop->pos.z);
            if (d < otherDist) {
                otherDist = d;
                other = i;
            }
        }
    }
    if (enemy != -1)
        return dword_7A3580[enemy]->prop;
    return other != -1 ? dword_7A3580[other]->prop : 0;
}

Prop *sub_276F80(Prop *prop, int any)
{
    Chr *chr = prop->chr;
    float bestDist = 3.4028235e38f;
    Prop *best = 0;
    int i;
    for (i = 0; i < dword_74C37C; i++) {
        Chr *c = dword_7A3580[i];
        if (c != chr && c->team != chr->team && c->prop && !c->prop->player
            && !(chrFlags(c) & 0x100400001) && !(c->def->flags58 & 0x80000)
            && (any || (sub_12FA0(c->index, chr->index) && dword_7DE318 - sub_12FC0(c->index, chr->index) < 30))) {
            Prop *p = c->prop;
            float dist = SQ(prop->pos.x - p->pos.x) + SQ(prop->pos.y - p->pos.y) + SQ(prop->pos.z - p->pos.z);
            if (dist < bestDist) {
                bestDist = dist;
                best = p;
            }
        }
    }
    return best;
}

/* the first character, not a player, with that ChrDef.team */
static __forceinline Prop *findByTeam(int id)
{
    int i;
    for (i = g_numPlayers; i < dword_74C37C; i++) {
        Chr *c = dword_7A3580[i];
        if (c->def && c->def->team == id)
            return c->prop;
    }
    return 0;
}

/* is dword_78B2C8 far away, or the character that the setup names gone */
int sub_2770D0(Prop *p)
{
    int id = SETUP(p).name;
    float dz = p->pos.z - dword_78B2C8->prop->pos.z;
    float dy = p->pos.y - dword_78B2C8->prop->pos.y;
    float dx = p->pos.x - dword_78B2C8->prop->pos.x;
    Prop *other;
    if (dx * dx + dy * dy + dz * dz > dword_78B204)
        return 1;
    other = findByTeam(id);
    if (other) {
        if (chrFlags(other->chr) & 1)
            return 1;
        return 0;
    }
    return 1;
}

int sub_2771C0(void)
{
    switch (dword_79094C) {
    case 9: return 1;
    case 11: return 2;
    case 18: return 3;
    case 1: return 4;
    case 17: return 5;
    case 6: return 6;
    case 22: return 7;
    case 5: return 8;
    case 14: return 9;
    case 2: return 10;
    case 26: return 11;
    case 81: return 12;
    case 4: return 0;
    }
    return 0;
}

/* lists the character setups of type 1 and 3 */
void sub_2774D0(void)
{
    int i = 0;
    dword_78B210 = 0;
    do {
        if (dword_74C36C->chrs[i].unk0C == 1 || dword_74C36C->chrs[i].unk0C == 3) {
            dword_78B240[dword_78B210] = i;
            if (dword_78B210 < 100)
                dword_78B210++;
        }
        i++;
    } while (dword_74C36C->chrs[i].type != 12);
}

void sub_277600(Prop *prop, int n)
{
    Chr *chr = prop->chr;
    int i;
    for (i = 0; dword_74C36C->chrs[i].type != 12; i++)
        if (dword_74C36C->chrs[i].id == ('CPC\0' | (char)('0' + n)))
            break;
    chr->setup = i;
    sub_2774D0();
    dword_78B2C8 = g_players[0].prop->chr;
    chr->team = dword_78B2C8->team;
    chr->target = sub_276F80(prop, 1);
    dword_78B234 = 0;
}

void sub_277690(Prop *p, int id)
{
    Chr *c = p->chr;
    int i;
    for (i = 0; dword_74C36C->chrs[i].type != 12; i++)
        if (dword_74C36C->chrs[i].id == id)
            break;
    if (c->setup != i) {
        c->setup = i;
        if (c->state != 1)
            c->nextState = 1;
    }
}

int sub_2776F0(ChrDef *def)
{
    switch (dword_79094C) {
    case 4: return def->team == 'CPTA';
    case 11:
    case 18: return def->team == 'HTIP';
    case 1:
    case 17: return def->team == 'JBTH';
    case 6:
    case 22: return def->team == 'ACHN';
    case 5:
    case 9:
    case 14:
    case 81: return def->team == 'R110';
    }
    return 0;
}

int sub_2778A0(Prop *prop, int event)
{
    Chr *chr;
    int result = 0;
    switch (event) {
    case 1:
        chr = prop->chr;
        if (dword_74C36C->chrs[chr->setup].flags & 0x100000) {
            prop->pos.y = chr->floorHeight = sub_C3E60(&prop->pos, dword_53A3C8[chr->type48].unk1C, dword_53A3C8[chr->type48].unk24, 0, 0, 0);
            prop->roomNum = sub_C3C50(&prop->pos, 0.1f, 0.1f);
            chr->node = sub_9BCF0(&prop->pos, 0.0f);
            chr->setup++;
            askState(chr, 1);
        }
        if (dword_78B2CC >= 0) {
            chr->setup = dword_78B2CC;
            askState(chr, 1);
        }
        result = -2;
        chr->flags28 |= 0x8000;
        switch (chr->state) {
        case 6:
        case 7:
        case 9:
        case 10:
        case 11:
            if (chr->unkB34 < 3.0f)
                result = -1;
            else
                chr->unkB34 = 0.0f;
            break;
        }
        break;
    case 7:
        chr = prop->chr;
        chr->flags28 |= 0x10000;
        askState(chr, 13);
        result = -1;
        break;
    }
    return result;
}

/* choose the nearest of a list as target, first of those it has just seen. 1 when that is one. */
int sub_277BC0(Prop *prop, int count, Prop **list)
{
    int seen = 0;
    float nearSeen = 3.4028235e38f, nearOther = 3.4028235e38f;
    Prop *best = 0;
    int i;
    Chr *chr = prop->chr;
    for (i = 0; i < count; i++) {
        Prop *p = list[i];
        Chr *c = p->chr;
        if ((chrFlags(c) & 0x100400001) || (c->def->flags58 & 0x80000))
            continue;
        if (isHostile(c->index, chr->index) && dword_7DE318 - lastLook(c->index, chr->index) < 30) {
            float z = prop->pos.z - p->pos.z, x = prop->pos.x - p->pos.x;
            float dist = x * x + z * z;
            if (dist < nearSeen) {
                nearSeen = dist;
                seen = 1;
                best = p;
            }
        } else if (!best) {
            float z = prop->pos.z - p->pos.z, x = prop->pos.x - p->pos.x;
            float dist = x * x + z * z;
            if (dist < nearOther) {
                nearOther = dist;
                seen = 0;
                best = p;
            }
        }
    }
    if (best)
        chr->target = best;
    return seen;
}

void sub_277D90(Prop *p, float a)
{
    int set = sub_2771C0();
    if (!dword_78B250) {
        if (!modelIsPlaying(p, dword_520660[set][0][0]))
            sub_5F460(p, dword_520660[set][0][0], a, 1.0f);
    } else {
        if (!modelIsPlaying(p, dword_520660[set][1][0]))
            sub_5F460(p, dword_520660[set][1][0], a, 1.0f);
    }
}

/* walk with the first player. It is given his character too, and does not read it */
void sub_277E00(Prop *prop, Chr *leader)
{
    int set = sub_2771C0();
    Chr *chr = prop->chr;
    int anim;
    sub_15B1B0(prop, 1);
    if (dword_78B208 != -1) {
        if (!modelIsPlaying(prop, dword_78B208)) {
            int result = sub_5F460(prop, dword_78B208, 0.33f, 1.0f);
            if (result != 1 && result != 0 && modelIsPlaying(prop, 38))
                sub_5F460(prop, 38, 0.33f, 1.0f);
        }
        return;
    }
    if (dword_78B200 != -1) {
        if (!modelIsPlaying(prop, dword_78B200)) {
            int result = sub_5F460(prop, dword_78B200, 0.33f, 1.0f);
            if (result != 1 && result != 0 && modelIsPlaying(prop, 42))
                sub_5F460(prop, 42, 0.33f, 1.0f);
        }
        return;
    }
    anim = !dword_78B250 ? dword_520660[set][0][2] : dword_520660[set][1][2];
    if ((dword_74C36C->chrs[chr->setup].flags & 0x200000) && (chr->flags10 & 0x2000)) {
        switch (sub_2762E0(prop)) {
        case 1:
            anim = !dword_78B250 ? dword_520660[set][0][1] : dword_520660[set][1][1];
            break;
        case 2:
            askState(chr, 13);
            return;
        case 3:
            sub_5A070(prop->obj, 1.2f);
            break;
        case 0:
            sub_5A070(prop->obj, 1.0f);
            break;
        }
    }
    if (!modelIsPlaying(prop, anim))
        sub_5F460(prop, anim, 0.33f, 1.0f);
}

Chr *sub_277FE0(void)
{
    int i, n;
    if (byte_7DE455 != 10)
        return 0;
    if (g_numPlayers != 1)
        return 0;
    n = dword_74C37C;
    for (i = 1; i < n; i++)
        if (sub_2776F0(dword_7A3580[i]->def))
            return dword_7A3580[i];
    return 0;
}

static __forceinline int anyNear(Prop *prop, int count, Prop **list)
{
    float x = prop->pos.x, z = prop->pos.z;
    int i;
    for (i = 0; i < count; i++)
        if (SQ(list[i]->pos.x - x) + SQ(list[i]->pos.z - z) < 6.25f)
            return 1;
    return 0;
}

/* go to the path node of its areas that lies nearest to the character and 10 to 15 from the nearest of a list; 0 when it can stay */
int sub_278070(Prop *prop, int count, Prop **list)
{
    float bestDist = 3.4028235e38f;
    int best = -1;
    LevelSetup *level = sub_6A850(dword_79094C);
    Chr *chr = prop->chr;
    ChrSetup *setup = &level->chrs[chr->setup];
    int i, j, k, area;
    if (count <= 0)
        return 0;
    for (area = 0; area < level->numAreas; area++) {
        int groups[10];
        int numGroups;
        if (!(setup->nodes[2] & (1 << area)))
            continue;
        numGroups = sub_9C5F0(area, groups, 10);
        for (i = 0; i < numGroups; i++) {
            int *nodes;
            int numNodes = sub_9C550(groups[i], &nodes);
            for (j = 0; j < numNodes; j++) {
                PathNode *node = pathGetNode(nodes[j]);
                float nearest = 3.4028235e38f;
                float dist;
                for (k = 0; k < count; k++) {
                    Prop *p = list[k];
                    if (!(chrFlags(p->chr) & 0x400001)) {
                        dist = SQ(node->pos.x - p->pos.x) + SQ(node->pos.z - p->pos.z);
                        if (dist < nearest)
                            nearest = dist;
                    }
                }
                if (best > -1) {
                    if (nearest < 100.0f || nearest > 225.0f)
                        continue;
                    dist = SQ(node->pos.x - prop->pos.x) + SQ(node->pos.z - prop->pos.z);
                    if (dist > bestDist)
                        continue;
                    bestDist = dist;
                }
                best = nodes[j];
            }
        }
    }
    if (best < 0)
        best = dword_78B2C8->node;
    if (best == chr->unk684 && !anyNear(prop, count, list))
        return 0;
    SCRIPT_GO_TO(chr, best);
    return 1;
}

int   sub_261990(Prop *prop);
int   sub_21970(int sound, int delay, float volume, Vec3 *pos);

extern int dword_78B230, dword_78B254, dword_78B258, dword_78B25C, dword_78B260, dword_78B264, dword_78B26C, dword_78B2C0, dword_78B2C4, dword_78B2D0, dword_78B2D4;
extern int dword_78B268;                                        /* the step it left before its end */
extern struct { Action *action; int step; } dword_78B280[8];    /* where to go on once an action has happened */
extern int (*dword_520628[8])(Prop *prop);                      /* tests that end a step, by ChrSetup.unk0C */
extern int dword_5205B8[4], dword_5205C8[4], dword_5205D8[4], dword_5205E8[4], dword_5205F8[4], dword_520608[4], dword_520618[4];       /* animations by size of the weapon */


static __forceinline void normalize(Vec3 *v)
{
    float len = (v->x * v->x) + (v->y * v->y) + (v->z * v->z);
    if (len > 1e-7f) {
        float scale = divSqrt(1.0f, len);
        v->x = scale * v->x;
        v->y = scale * v->y;
        v->z = scale * v->z;
    }
}

static __forceinline int propIsDead(Prop *prop)
{
    return !prop || prop->health <= 0.0f;
}

static __forceinline float distXZSq(Prop *a, Prop *b)
{
    float z = a->pos.z - b->pos.z;
    float x = a->pos.x - b->pos.x;
    return x * x + z * z;
}

static __forceinline float length(float x, float y, float z)
{
    return (float)sqrt(x * x + y * y + z * z);
}

static __forceinline float distance(Vec3 *a, Vec3 *b)
{
    float z = a->z - b->z, y = a->y - b->y, x = a->x - b->x;
    return (float)sqrt(x * x + y * y + z * z);
}

static __forceinline float clamp(float x, float lo, float hi)
{
    return lo > (x > hi ? hi : x) ? lo : (x > hi ? hi : x);
}

static __forceinline void playIfNot(Prop *prop, int anim)
{
    if (!modelIsPlaying(prop, anim))
        sub_5F460(prop, anim, 0.33f, 1.0f);
}

#define RANDOM_ROUND(lo, hi) ((int)((syncRand() * 2.3283064e-10f) * ((hi) - (lo)) + 0.5f) + (lo))
#define DIST_SQ(a, b) (SQ((a)->pos.x - (b)->pos.x) + SQ((a)->pos.y - (b)->pos.y) + SQ((a)->pos.z - (b)->pos.z))

/* does it look at the first player, who is less than 3 away */
static int sub_276540(Prop *prop)
{
    Vec3 *at = &g_players[0].prop->pos;
    Vec3 way;
    way.x = prop->chr->unk030.x - prop->pos.x;
    way.y = prop->chr->unk030.y - prop->pos.y;
    way.z = prop->chr->unk030.z - prop->pos.z;
    normalize(&way);
    if (length(prop->pos.x - at->x, prop->pos.y - at->y, prop->pos.z - at->z) < 3.0f && sub_161570(&prop->pos.x, &way.x, &at->x, 0.7f))
        return 1;
    return 0;
}

/* lists characters: 0 those of a group, 1 all but itself */
static int sub_276F20(Prop *prop, int kind, int group, Prop **list, int max)
{
    int i, count;
    Chr *chr;
    switch (kind) {
    case 0:
        return propGroupList(group, list, max);
    case 1:
        count = 0;
        chr = prop->chr;
        for (i = g_numPlayers; i < dword_74C37C && count < max; i++)
            if (chr->index != dword_7A3580[i]->index)
                list[count++] = dword_7A3580[i]->prop;
        return count;
    }
    return 0;
}

/* somebody ran into it: it steps aside(?), 1 while it does */
static int sub_2772B0(Prop *prop)
{
    Chr *leader = g_players[0].prop->chr;
    Chr *chr = prop->chr;
    float turn;
    if (dword_78B258)
        return 0;
    if (modelIsPlaying(prop, 43) || modelIsPlaying(prop, 42) || modelIsPlaying(prop, 45) || modelIsPlaying(prop, 44)) {
        sub_15D470(prop);
        if (sub_59DD0(prop->obj) && dword_78B26C)
            askState(chr, 13);
    } else
        dword_78B26C = 0;
    if ((chr->moveHitChr && chr->lastChrHit < g_numPlayers) || (leader->moveHitChr && leader->lastChrHit == chr->index)) {
        turn = sub_2661F0(&prop->pos, (Vec3 *)&g_players[0].unk0A8, prop->heading);
        chr->unkB34 = 0.0f;
        dword_78B26C = 1;
        if (floatAbs(turn) > 135.0f)
            playIfNot(prop, 42);
        else if (floatAbs(turn) > 45.0f) {
            if (turn > 0.0f)
                playIfNot(prop, 45);
            else
                playIfNot(prop, 44);
        } else
            playIfNot(prop, 43);
        return 1;
    }
    return 0;
}

/* one of three animations of the set for this level */
static void sub_277530(Prop *prop)
{
    int again = 0;
    int set = sub_2771C0();
    if (sub_59DB0(prop, dword_520660[set][2][0]) || sub_59DB0(prop, dword_520660[set][2][1]) || sub_59DB0(prop, dword_520660[set][2][2]))
        again = 1;
    if (!modelIsPlaying(prop, dword_520660[set][2][0]) && !modelIsPlaying(prop, dword_520660[set][2][1]) && !modelIsPlaying(prop, dword_520660[set][2][2]))
        sub_5F460(prop, dword_520660[set][2][syncRand() % 3], 0.33f, 1.0f);
    else if (again)
        sub_5F460(prop, dword_520660[set][2][syncRand() % 3], 0.0f, 1.0f);
}

static __forceinline float perTick(float x)
{
    return (1.0f / dword_4E8CEC) * x * dword_4E794C;
}

/* how much health it gets back in this tick */
static float sub_2777E0(Prop *prop)
{
    float slower = 1.0f;
    switch (dword_79094C) {
    case 1: case 4: case 5: case 6: case 9: case 11: case 14: case 17: case 18: case 22: case 81:
        slower = 3.0f;
        break;
    }
    return perTick(prop->maxHealth / slower);
}

/* has the one character with this id at least two of a list near it */
static int sub_2779F0(Prop *prop, int count, Prop **list)
{
    int i, n = 0;
    if (prop->chr->def->team != 'JBTH')
        return 0;
    for (i = 0; i < count; i++) {
        float z = list[i]->pos.z - prop->pos.z;
        float x = list[i]->pos.x - prop->pos.x;
        if (x * x + z * z < 6.25f)
            n++;
    }
    return n >= 2;
}

/* is one of a list near it */
static int sub_277B60(Prop *prop, int count, Prop **list)
{
    return anyNear(prop, count, list);
}

/* is the group of its step gone.
   Shown by the original: a second case that gives 0 like the end (`sub ecx, 0` at 0x277D57; a switch with one case alone tests), and that the element is
   written out again beside s (chrs is loaded a second time at 0x277D60). Not shown: the number of the second case, 1 is a guess, and which places say step,
   which chr->setup and which s. This mixture was found among 912 small copies; step everywhere differs in 2 of 30 instructions, s everywhere in 13,
   chr->setup everywhere in 16 */
static int sub_277D30(Prop *prop)
{
    int all;
    Chr *chr = prop->chr;
    int step = chr->setup;
    ChrSetup *s = &dword_74C36C->chrs[chr->setup];
    int n;
    if (dword_74C36C->chrs[chr->setup].flags & 0x10000000)
        return 0;
    switch (s->name) {
    case 0:
        n = sub_25F370(dword_74C36C->chrs[step].nodes[1], &all);
        return n == all;
    case 1:
        return 0;
    }
    return 0;
}

static __forceinline void startStep(Chr *chr, int step)
{
    chr->setup = step;
    scriptSetState(chr, 1);
}

static __forceinline void endStep(Chr *chr, int reason)
{
    if (reason == 1)
        chr->setup++;
    else {
        dword_78B268 = chr->setup;
        chr->setup = dword_74C36C->chrs[chr->setup].next;
    }
    scriptSetState(chr, 1);
}

static __forceinline void turnOff(Prop *prop, Chr *chr)
{
    chr->flags28 &= ~0x60000;
    sub_5C1C0(prop->obj, 1, 0.4f);
}

/* once its animation has flag 0x100 */
static __forceinline void lowerWeapon(Prop *prop, Chr *chr)
{
    if (g_animFlags[g_animIndex[prop->obj->slot[0].anim]] & 0x100) {
        chr->flags28 &= ~0x40000;
        if (U8(prop->obj, 0xD0) & 1)
            sub_5C1C0(prop->obj, 2, 0.4f);
    }
}

static __forceinline void turnToNode(Prop *prop, Chr *chr)
{
    if (chr->unkACC)
        sub_159300(prop, chr->unkACC->heading, 0);
    else
        sub_159300(prop, chr->unk67C->heading, 0);
}

/* 0 for three of the weapons, 1 for no weapon or a small one, 2 for the others */
static __forceinline int weaponSize(Chr *chr)
{
    if (off_4F9BAC[chr->gun[1].weapon].unk0C & 1)
        return 1;
    if (chr->unk094 == 14 || chr->unk094 == 53 || chr->unk094 == 15)
        return 0;
    return 2;
}

/* until its next shot */
#define WAIT_FOR_SHOT(chr) (chr)->unkB30 = randomRange(0.2f, 0.6f) / (!byte_7DE457 ? 0.8f : 1.0f)

#define NODE_DIST(prop, num) (SQ((prop)->pos.x - pathGetNode(num)->pos.x) + SQ((prop)->pos.y - pathGetNode(num)->pos.y) + SQ((prop)->pos.z - pathGetNode(num)->pos.z))
#define LIST() sub_276F20(prop, s->name, s->nodes[1], list, 10)

/* state 1: chooses the state for the present step, or carries the step out at once and goes on to the next; 1 when nothing more is to be done in this tick.
   A function of its own by the jumps: the original keeps the last of its settings of the state (0x278B60), written out in the switch the first one stays */
static __forceinline int startState(Prop *prop, Chr *chr, ChrSetup *s)
{
    int reason;
    chr->unkB30 = 0.0f;
    chr->flags28 &= ~2;
    switch (s->type) {
    case 0:
        scriptSetState(chr, 2);
        return 0;
    case 1:
        if (chr->unk684 < 0)
            SCRIPT_GO_TO(chr, chr->node);
        scriptSetState(chr, 4);
        return 0;
    case 41:
        if (chr->unk684 < 0)
            SCRIPT_GO_TO(chr, chr->node);
        chr->target = 0;
        chr->unkB30 = 0.0f;
        chr->unkB34 = 0.0f;
        scriptSetState(chr, 6);
        return 0;
    case 2:
        scriptSetState(chr, 3);
        return 0;
    case 5: {
        int anim = s->anim;
        if (sub_59DB0(prop, anim)) {
            if (s->flags & 4)
                sub_5F460(prop, anim, 0.33f, 1.0f);
            else
                sub_5F460(prop, anim, 0.0f, 1.0f);
        }
        scriptSetState(chr, 12);
        return 0;
    }
    case 12:
        sub_15DDA0(prop);
        return 0;
    case 3:
        chr->target = 0;
        scriptSetState(chr, 5);
        return 0;
    case 6:
        scriptSetState(chr, 14);
        return 0;
    case 24:
        if (s->next != -1) {
            dword_78B260 = sub_9CC40(s->nodes[0]);
            if (s->nodes[1] != -1)
                dword_78B2C4 = sub_9CC40(s->nodes[1]);
            else
                dword_78B2C4 = -1;
            if (s->nodes[3] != -1)
                dword_78B2D0 = sub_9CC40(s->nodes[3]);
            else
                dword_78B2D0 = -1;
            dword_78B25C = s->next;
        } else
            dword_78B260 = dword_78B2C4 = dword_78B2D0 = dword_78B25C = -1;
        chr->setup++;
        return 0;
    case 25:
        if (s->next != -1) {
            dword_78B2C0 = sub_9CC40(s->nodes[0]);
            if (s->nodes[1] != -1)
                dword_78B254 = sub_9CC40(s->nodes[1]);
            else
                dword_78B254 = -1;
            if (s->nodes[3] != -1)
                dword_78B264 = sub_9CC40(s->nodes[3]);
            else
                dword_78B264 = -1;
            dword_78B2D4 = s->next;
        } else
            dword_78B2C0 = dword_78B254 = dword_78B264 = dword_78B2D4 = -1;
        chr->setup++;
        return 0;
    case 37:
        dword_78B260 = dword_78B2C4 = dword_78B2D0 = dword_78B25C = -1;
        chr->setup++;
        return 0;
    case 38:
        dword_78B2C0 = dword_78B254 = dword_78B264 = dword_78B2D4 = -1;
        chr->setup++;
        return 0;
    case 7:
        scriptSetState(chr, 15);
        return 0;
    case 23:
        scriptSetState(chr, 16);
        return 0;
    case 11:
        scriptSetState(chr, 19);
        return 0;
    case 26:
        scriptSetState(chr, 20);
        return 0;
    case 30:
        scriptSetState(chr, 21);
        return 0;
    case 42: {
        Prop *vehicle = propFindByName(s->name);
        if (vehicle) {
            Vec3 *at = (Vec3 *)sub_1679D0(vehicle->body);
            int node = sub_9BCF0(at, 0.0f);
            sub_177EC0(vehicle, node, s->nodes[1], s->nodes[2]);
            chr->setup++;
        } else if (!modelIsPlaying(chr->prop, 37))
            sub_5F460(chr->prop, 37, 0.3f, 1.0f);
        return 0;
    }
    case 9:
        dword_78B250 = 0;
        chr->setup++;
        return 0;
    case 35:
        dword_78B2CC = s->next;
        chr->setup++;
        return 0;
    case 36:
        dword_78B2CC = -1;
        chr->setup++;
        return 0;
    case 33:
        dword_78B258 = 1;
        chr->setup++;
        return 0;
    case 34:
        dword_78B258 = 0;
        chr->setup++;
        return 0;
    case 31: {
        int slot = s->nodes[1] - 1;
        if (slot == -2)
            slot = 0;
        dword_78B280[slot].action = actionFind(s->name);
        dword_78B280[slot].step = s->next;
        chr->setup++;
        return 0;
    }
    case 32: {
        int slot = s->nodes[1] - 1;
        if (slot == -2)
            slot = 0;
        dword_78B280[slot].action = 0;
        dword_78B280[slot].step = -1;
        chr->setup++;
        return 0;
    }
    case 10:
        dword_78B250 = 1;
        dword_78B230 = s->alarms;
        chr->setup++;
        return 0;
    case 13:
        dword_78B208 = s->anim;
        chr->setup++;
        return 0;
    case 14:
        dword_78B200 = s->anim;
        chr->setup++;
        return 0;
    case 15:
        dword_78B208 = -1;
        chr->setup++;
        return 0;
    case 16:
        dword_78B200 = -1;
        chr->setup++;
        return 0;
    case 17:
        chr->flags2C |= 0x1000;
        chr->setup++;
        return 0;
    case 18:
        chr->flags2C |= 0x4000;
        chr->setup++;
        return 0;
    case 19:
        chr->flags2C &= ~0x5000;
        chr->setup++;
        return 0;
    case 20:
        dword_78B204 = s->distance * s->distance;
        chr->setup++;
        return 0;
    case 27:
        reason = sub_261990(prop);
        if (reason) {
            endStep(chr, reason);
            return 1;
        }
        chr->setup++;
        return 0;
    case 22:
        chr->setup = dword_78B268;
        return 0;
    case 21: {
        int node;
        if (s->anim != -1 && !modelIsPlaying(prop, s->anim)) {
            if (!modelIsPlaying(prop, s->anim))
                sub_5F460(prop, s->anim, 0.0f, 0.0f);
            return 0;
        }
        node = sub_9CC40(s->name);
        sub_DA280(chr, node, (s->flags & 0x20000) != 0);
        if (chr->unk684 != node)
            SCRIPT_GO_TO(chr, node);
        if (s->anim != -1) {
            prop->heading = 0.0f;
            prop->unk0C4 = 0.0f;
        }
        chr->setup++;
        return 0;
    }
    case 45:
        sub_21970(s->name, (int)(dword_4E8CEC * s->wait), 1.5f, &prop->pos);
        chr->setup++;
        return 0;
    }
    return 0;
}

/* NONMATCHING: 4 of 13280 bytes with the tables: the order of two loads in one loop (279379). Constants, calls and offsets agree.
   State 13: the five statements stand once behind the inner switch and once in the arm of the flag 0x200000, as the original has two copies (27B291, 27B378) and 27B275 jumps to the second.
   With one copy for both ways of the default step 27B275 jumps to the first; with three copies it is right, but the sum at 278578 adds in another order.
   Mistakes planted into each statement of both copies, the two tests and the two ways out are seen (14 of 14).
   The division into functions is a guess (names too); only that state 1 is one shows in the jumps.
   difftest INCOMPLETE x3 (285, 232 and 266 runs the same with 1, 77 and 5303, none different, only 9% executed: the state is made up).
   With made-up but valid records (x87 at 24 bits) 600 runs over all states are the same, and 300 more each aimed at single states or a few at once,
   all states in turn (places equally far or at the limit): calls, arguments, the character and its prop at every call, everything written.
   In an earlier text 740 of 896 blocks have a planted mistake that was seen, 10 one that was not, 146 were not run or have nothing to change
   a character that goes with the player by the steps of the level (ChrSetup): 1 chooses the state for its step, 2 and 4 walk, 3 keeps near the player,
   5 aims, 6 to 9 come to the help of somebody, 10 and 11 shoot standing and kneeling(?), 12 plays an animation, 13 waits, 17 and 18 a list of nodes, 20 waits for a vehicle */
void sub_2784D0(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = scriptUpdate(chr);
    Prop *list[10];
    ChrSetup *s;
    float dist;
    int i, count, reason;
    if (chr->flags2C & 4)
        return;
    dword_78B2C8 = g_players[0].prop->chr;
    dist = DIST_SQ(prop, dword_78B2C8->prop);
    if (dword_78B25C != -1 || dword_78B2D4 != -1) {
        for (i = 0; i < g_numPlayers; i++) {
            Chr *player = dword_7A3580[i];
            if (player->node == dword_78B260 || player->node == dword_78B2C4 || player->node == dword_78B2D0) {
                startStep(chr, dword_78B25C);
                dword_78B260 = dword_78B2C4 = dword_78B2D0 = dword_78B25C = -1;
                break;
            }
            if (player->node == dword_78B2C0 || player->node == dword_78B254 || player->node == dword_78B264) {
                startStep(chr, dword_78B2D4);
                dword_78B2C0 = dword_78B254 = dword_78B264 = dword_78B2D4 = -1;
                break;
            }
        }
    }
    for (i = 0; i < 8; i++) {
        if (dword_78B280[i].action && sub_234270(dword_78B280[i].action)) {
            startStep(chr, dword_78B280[i].step);
            dword_78B280[i].action = 0;
            dword_78B280[i].step = -1;
        }
    }
    chr->unkB3C = 0.0f;
    sub_276B60(prop);
    if (dword_78B250 == 1 && dword_78B230 != -1 && sub_160EC0(dword_78B230)) {
        dword_78B250 = 0;
        dword_78B230 = -1;
    }
    sub_276660(prop);
    s = &dword_74C36C->chrs[chr->setup];
    if (chr->unkB44 > 5.0f && dword_7B0C7C->target != prop && dword_79094C != 26)
        prop->health = clamp(prop->health + sub_2777E0(prop), 0.0f, prop->maxHealth);
    switch (chr->state) {
    case 0:
        if (dword_78B234) {
            sub_2774D0();
            chr->team = dword_78B2C8->team;
            chr->target = sub_276F80(prop, 1);
            chr->unkB30 = 0.0f;
            dword_78B234 = 0;
            dword_78B268 = -1;
        }
        chr->flagsAB8 = 0x2000;
        scriptSetState(chr, 1);
        break;
    case 1:
        if (startState(prop, chr, s))
            return;
        break;
    case 2: {
        PathNode *node;
        int id;
        if (sub_2772B0(prop)) {
            sub_158DB0(prop, 0);
            break;
        }
        node = sub_9CCA0(s->name);
        if (node->flags & 0x800)
            id = sub_9CC40(node->index);
        else
            id = pathGetNodeNum(node);
        if (chr->unk684 != id)
            SCRIPT_GO_TO(chr, id);
        if (sub_276540(prop))
            scriptSetState(chr, 13);
        if (sub_15D500(prop, chr->unk684)) {
            float left = DIST_SQ(prop, node);
            chr->unk030.x = node->pos.x;
            chr->unk030.y = node->pos.y;
            chr->unk030.z = node->pos.z;
            if (left < 0.45f) {
                chr->setup++;
                scriptSetState(chr, 1);
            }
        }
        sub_277E00(prop, dword_78B2C8);
        sub_15CD00(prop);
        turnOff(prop, chr);
        break;
    }
    case 3: {
        PathNode *goal = pathGetNode(chr->unk684);
        PathNode *here = pathGetNode(chr->node);
        int hostile = isHostile(chr->index, dword_78B2C8->index);
        if (sub_2772B0(prop))
            break;
        if (distance(&here->pos, &dword_78B2C8->prop->pos) < 10.0f && hostile) {
            SCRIPT_GO_TO(chr, chr->node);
        } else if (!goal || distance(&goal->pos, &dword_78B2C8->prop->pos) > 10.0f || (chr->node == chr->unk684 && !hostile)) {
            /* the node that lies nearest to the present player, without the one of the first player */
            float bestDist = 3.4028235e38f;
            PathNode *without = pathGetNode(dword_78B2C8->node);
            int best = -1;
            int *nodes;
            int j, n = sub_9C550(sub_9D4A0(without), &nodes);
            for (j = 0; j < n; j++) {
                PathNode *node = &g_pathNodes[nodes[j]];
                float x = dword_7B0C7C->prop->pos.x - node->pos.x;
                float z = dword_7B0C7C->prop->pos.z - node->pos.z;
                float away = z * z + x * x;
                if (node != without && (bestDist > away || best < 0)) {
                    bestDist = away;
                    best = nodes[j];
                }
            }
            if (best < 0)
                best = chr->node;
            SCRIPT_GO_TO(chr, best);
        }
        if (chr->node != chr->unk684) {
            sub_15D500(prop, chr->unk684);
            sub_277E00(prop, dword_78B2C8);
            sub_15CD00(prop);
        } else {
            if ((s->flags & 1) && chr->target && chr->target->health > 0.0f) {
                sub_277530(prop);
                if (seen)
                    chr->flags28 |= 2;
                chr->flags28 |= 0x40000;
                sub_5C1C0(prop->obj, 2, 0.4f);
            } else {
                sub_277D90(prop, 0.33f);
                turnOff(prop, chr);
            }
            sub_158F80(prop, g_players[0].prop, 0);
        }
        if (s->unk0C && dword_520628[s->unk0C](prop)) {
            chr->setup++;
            scriptSetState(chr, 1);
        }
        break;
    }
    case 6:
        count = LIST();
        if (sub_2779F0(prop, count, list)) {
            chr->unkB30 = 0.0f;
            scriptSetState(chr, 8);
        } else if (sub_278070(prop, count, list)) {
            chr->unkB30 = 0.0f;
            scriptSetState(chr, 7);
        } else if (seen) {
            chr->unkB30 = 0.0f;
            scriptSetState(chr, 10);
        } else {
            chr->unkB30 = 0.0f;
            scriptSetState(chr, 9);
        }
        if (sub_277D30(prop)) {
            chr->setup++;
            scriptSetState(chr, 1);
        } else if (!chr->target) {
            sub_277BC0(prop, count, list);
            if (!chr->target)
                scriptSetState(chr, 13);
        }
        break;
    case 8:
        sub_15CD00(prop);
        if (!modelIsPlaying(prop, 433))
            sub_5F460(prop, 433, 0.33f, 1.0f);
        if (chr->index == dword_7A3500 && chr->unkB30 > 4.0f) {
            /* how many of the list are nearer than 2.5 */
            int near = 0;
            count = LIST();
            for (i = 0; i < count; i++) {
                float z = list[i]->pos.z - prop->pos.z;
                float x = list[i]->pos.x - prop->pos.x;
                if (x * x + z * z < 6.25f)
                    near++;
            }
            if (!near)
                scriptSetState(chr, 6);
        }
        if (sub_277D30(prop)) {
            chr->setup++;
            scriptSetState(chr, 1);
        }
        break;
    case 7:
        sub_277E00(prop, dword_78B2C8);
        sub_15CD00(prop);
        if (sub_15D500(prop, chr->unk684) || ((chr->flags28 & 0x8000) && chr->unkB30 > 2.0f)) {
            int found;
            count = LIST();
            found = sub_277BC0(prop, count, list);
            chr->flags28 &= ~0x8000;
            if (found) {
                chr->unkB30 = 0.0f;
                scriptSetState(chr, 10);
            } else
                scriptSetState(chr, 9);
        } else if (chr->index == dword_7A3500 && chr->unkB30 > 4.0f) {
            int found;
            count = LIST();
            found = sub_277BC0(prop, count, list);
            chr->flags28 &= ~0x8000;
            if (found && SQ(prop->pos.x - chr->target->pos.x) + SQ(prop->pos.z - chr->target->pos.z) < 100.0f) {
                chr->unkB30 = 0.0f;
                scriptSetState(chr, 10);
            }
        }
        if (sub_277D30(prop)) {
            chr->setup++;
            scriptSetState(chr, 1);
        }
        break;
    case 9: {
        Chr *enemy;
        if (!chr->target) {
            count = LIST();
            sub_277BC0(prop, count, list);
            scriptSetState(chr, 6);
            break;
        }
        enemy = chr->target->chr;
        sub_277E00(prop, dword_78B2C8);
        sub_15CD00(prop);
        if (chr->unk684 != enemy->node)
            SCRIPT_GO_TO(chr, enemy->node);
        if (seen) {
            chr->unkB30 = 0.0f;
            scriptSetState(chr, 10);
        } else if (sub_15D500(prop, chr->unk684))
            scriptSetState(chr, 6);
        if (chr->index == dword_7A3500) {
            count = LIST();
            if (sub_277BC0(prop, count, list)) {
                chr->unkB30 = 0.0f;
                scriptSetState(chr, 10);
            }
        }
        if (sub_277D30(prop)) {
            chr->setup++;
            scriptSetState(chr, 1);
        }
        break;
    }
    case 10: {
        int size = weaponSize(chr);
        int aims = modelIsPlaying(prop, dword_5205B8[size]);
        int lowers = modelIsPlaying(prop, dword_520618[size]);
        int shoots = modelIsPlaying(prop, dword_520608[size]);
        int rises = modelIsPlaying(prop, dword_5205F8[size]);
        int kneels = chr->def->team != 'R110';
        sub_15D470(prop);
        sub_158DB0(prop, 0);
        if (!shoots && !aims && !lowers && !rises) {
            if (size && kneels && RANDOM_ROUND(0, 1) != 1) {
                scriptSetState(chr, 11);
                sub_5F460(prop, dword_5205C8[size], 0.33f, 1.0f);
            } else {
                chr->unkB30 = 0.0f;
                chr->unk9DC = 1;
                sub_5F460(prop, dword_5205B8[size], 0.33f, 1.0f);
            }
        } else if (sub_59DB0(prop, dword_5205F8[size])) {
            chr->unkB30 = 0.0f;
            chr->unk9DC = 1;
            sub_5F460(prop, dword_5205B8[size], 0.0f, 1.0f);
        } else if (aims || lowers || shoots) {
            if (sub_59DD0(prop->obj) && (!aims || chr->unkB30 > 0.6f)) {
                if (size == 1 && chr->unk9DC < 7 && !lowers && chr->target) {
                    chr->unk9DC++;
                    sub_5F460(prop, dword_520608[1], 0.0f, 1.0f);
                    WAIT_FOR_SHOT(chr);
                } else if (size == 0 && chr->unk9DC < 2 && !lowers) {
                    chr->unk9DC++;
                    sub_5F460(prop, dword_520608[0], 0.0f, 1.0f);
                } else if (shoots) {
                    chr->unk9DC = 0;
                    chr->unkB30 = randomFloat() * 0.2f;
                    sub_5F460(prop, dword_520618[size], 0.0f, 1.0f);
                } else if (size && kneels && RANDOM_ROUND(0, 1) != 1) {
                    chr->unk9DC = 0;
                    sub_5F460(prop, dword_5205C8[size], 0.0f, 1.0f);
                    scriptSetState(chr, 11);
                } else {
                    chr->unk9DC = 0;
                    sub_5F460(prop, dword_520608[size], 0.0f, 1.0f);
                    WAIT_FOR_SHOT(chr);
                }
            } else if (size == 1 && shoots && chr->unk9DC < 7 && chr->unkB30 > 0.8f && chr->target) {
                chr->unk9DC++;
                sub_5F460(prop, dword_520608[1], 0.0f, 1.0f);
                WAIT_FOR_SHOT(chr);
            }
        }
        if (shoots) {
            chr->flags2C |= 0x400;
            chr->flags28 |= 2;
        } else {
            chr->flags28 &= ~2;
            chr->flags2C &= ~0x400;
        }
        if ((chr->stateTime > 3.0f || !chr->target) && chr->index == dword_7A3500) {
            count = LIST();
            if (sub_277B60(prop, count, list)) {
                chr->flags28 &= ~2;
                chr->flags2C &= ~0x400;
                scriptSetState(chr, 6);
            } else if (!seen) {
                chr->unkB30 = 0.0f;
                scriptSetState(chr, 9);
            }
        }
        if (sub_277D30(prop)) {
            chr->setup++;
            scriptSetState(chr, 1);
        }
        break;
    }
    case 11: {
        int size = weaponSize(chr);
        int aims = modelIsPlaying(prop, dword_5205D8[size]);
        int shoots = modelIsPlaying(prop, dword_5205E8[size]);
        int kneels = modelIsPlaying(prop, dword_5205C8[size]);
        sub_15D470(prop);
        sub_158DB0(prop, 0);
        if (!shoots && !aims && !kneels) {
            if (RANDOM_ROUND(0, 1) == 1) {
                chr->unkB30 = 0.0f;
                chr->unk9DC = 1;
                sub_5F460(prop, dword_5205E8[size], 0.33f, 1.0f);
            } else {
                chr->unk9DC = 0;
                scriptSetState(chr, 10);
                sub_5F460(prop, dword_5205F8[size], 0.33f, 1.0f);
            }
        } else if (sub_59DB0(prop, dword_5205C8[size])) {
            chr->unkB30 = 0.0f;
            chr->unk9DC = 0;
            sub_5F460(prop, dword_5205D8[size], 0.0f, 1.0f);
        } else if (aims || shoots) {
            if ((sub_59DD0(prop->obj) && !aims) || (!sub_59DD0(prop->obj) && aims && chr->unkB30 > 0.6f)) {
                if (size == 1) {
                    if (chr->unk9DC < 7 && chr->target) {
                        chr->unk9DC++;
                        sub_5F460(prop, dword_5205E8[1], 0.0f, 1.0f);
                        WAIT_FOR_SHOT(chr);
                    } else {
                        chr->unkB30 = 0.0f;
                        chr->unk9DC = 0;
                        sub_5F460(prop, dword_5205D8[1], 0.0f, 1.0f);
                    }
                } else if (size == 2) {
                    if (chr->unk9DC < RANDOM_ROUND(1, 3) && chr->target) {
                        chr->unk9DC++;
                        sub_5F460(prop, dword_5205E8[2], 0.0f, 1.0f);
                        WAIT_FOR_SHOT(chr);
                    } else {
                        chr->unkB30 = 0.0f;
                        chr->unk9DC = 0;
                        sub_5F460(prop, dword_5205D8[2], 0.0f, 1.0f);
                    }
                } else {
                    int again = RANDOM_ROUND(0, 1);
                    chr->unk9DC = 0;
                    if (again == 1) {
                        sub_5F460(prop, dword_5205E8[size], 0.0f, 1.0f);
                        WAIT_FOR_SHOT(chr);
                    } else {
                        scriptSetState(chr, 10);
                        sub_5F460(prop, dword_5205F8[size], 0.0f, 1.0f);
                    }
                }
            } else if (size == 1 && shoots && chr->unk9DC < 7 && chr->unkB30 > 0.8f && chr->target) {
                chr->unk9DC++;
                sub_5F460(prop, dword_5205E8[1], 0.0f, 1.0f);
                WAIT_FOR_SHOT(chr);
            }
        }
        if (shoots) {
            chr->flags2C |= 0x400;
            chr->flags28 |= 2;
        } else {
            chr->flags28 &= ~2;
            chr->flags2C &= ~0x400;
        }
        if ((chr->stateTime > 3.0f || !chr->target) && chr->index == dword_7A3500) {
            count = LIST();
            if (sub_277B60(prop, count, list)) {
                chr->flags28 &= ~2;
                chr->flags2C &= ~0x400;
                scriptSetState(chr, 6);
            } else if (!seen) {
                chr->unkB30 = 0.0f;
                scriptSetState(chr, 9);
            }
        }
        if (sub_277D30(prop)) {
            chr->setup++;
            scriptSetState(chr, 1);
        }
        break;
    }
    case 4: {
        float left = NODE_DIST(prop, chr->unk684);
        int fights = s->flags & 1;
        if (sub_2772B0(prop)) {
            if (left > 0.9f * 0.9f)
                sub_15CD00(prop);
            else
                sub_158DB0(prop, 0);
            break;
        }
        if (s->flags & 0x40000)
            sub_266250(prop, chr->unk67C, 0.01f);
        if (chr->target && chr->target->kind == 8 && sub_174E0(chr->target->chr, 0x400001))
            chr->target = 0;
        if (!seen || (fights && chr->index == dword_7A3500 && chr->unkB30 > 4.0f)) {
            float targetDist = 3.4028235e38f;
            Prop *enemy;
            if (chr->target && seen)
                targetDist = distXZSq(prop, chr->target);
            enemy = sub_276F80(prop, 0);
            if (enemy && (!seen || distXZSq(prop, enemy) < targetDist * 0.9f)) {
                chr->target = enemy;
                chr->unkB30 = 0.0f;
            }
        }
        if (s->unk0C && dword_520628[s->unk0C](prop)) {
            chr->setup++;
            scriptSetState(chr, 1);
        }
        reason = sub_261990(prop);
        if (reason) {
            endStep(chr, reason);
            return;
        }
        if ((!fights || !seen || !chr->target) && left > 0.9f * 0.9f && !sub_276540(prop)) {
            sub_15CD00(prop);
            sub_277E00(prop, dword_78B2C8);
            if (sub_15D500(prop, chr->unk684)) {
                chr->unk030.x = pathGetNode(chr->unk684)->pos.x;
                chr->unk030.y = pathGetNode(chr->unk684)->pos.y;
                chr->unk030.z = pathGetNode(chr->unk684)->pos.z;
            }
            return;
        }
        if (seen && fights) {
            sub_158DB0(prop, 0);
            chr->flags28 |= 0x20000;
            lowerWeapon(prop, chr);
        } else if (left > 0.9f * 0.9f) {
            sub_15CD00(prop);
            turnOff(prop, chr);
        } else if (s->flags & 2) {
            sub_158F80(prop, dword_78B2C8->prop, 0);
            turnOff(prop, chr);
        } else {
            turnToNode(prop, chr);
            turnOff(prop, chr);
        }
        if (fights && seen) {
            if (chr->target)
                chr->flags28 |= 2;
            sub_277530(prop);
        } else
            sub_277D90(prop, 0.33f);
        break;
    }
    case 5:
        if (sub_2772B0(prop)) {
            sub_158DB0(prop, 0);
            break;
        }
        if (s->aim)
            chr->target = dword_520648[s->aim](prop);
        if (s->flags & 0x40000)
            sub_266250(prop, chr->unk67C, 0.01f);
        if (propIsDead(chr->target) || !chr->target || (!sub_15E120(chr, 0) && (s->flags & 0x400000))) {
            chr->setup++;
            scriptSetState(chr, 1);
        }
        if (seen) {
            sub_158DB0(prop, 0);
            chr->flags28 |= 2;
            lowerWeapon(prop, chr);
            chr->flags2C |= 0x400;
        } else
            turnOff(prop, chr);
        sub_277530(prop);
        reason = sub_261990(prop);
        if (reason) {
            endStep(chr, reason);
            return;
        }
        break;
    case 12: {
        int anim, test;
        if (prop->obj->blend > 0.0f && (s->flags & 4)) {
            prop->obj->slot[0].moved.x = 0.0f;
            prop->obj->slot[1].moved.x = 0.0f;
            prop->obj->slot[0].moved.z = 0.0f;
            prop->obj->slot[1].moved.z = 0.0f;
        }
        if (s->flags & 2) {
            if (!sub_158F80(prop, dword_78B2C8->prop, 0))
                break;
        } else if (s->flags & 0x20000)
            turnToNode(prop, chr);
        if (s->flags & 0x40000)
            sub_266250(prop, chr->unk67C, 0.01f);
        if (sub_61570(prop, 0x200)) {
            if (s->aim)
                chr->target = dword_520648[s->aim](prop);
            if (!chr->target)
                chr->target = prop;
            chr->flags28 |= 2;
            chr->flags2C |= 0x400;
            sub_1BB5C0(prop, 1, 0, 0);
            chr->flags28 &= ~2;
            chr->flags2C &= ~0x400;
        } else
            chr->flags28 &= ~2;
        reason = sub_261990(prop);
        if (reason) {
            endStep(chr, reason);
            return;
        }
        anim = s->anim;
        if (!g_animHeaders[g_animIndex[anim]]) {
            if (sub_61CB0(sub_66560()) && !modelIsPlaying(prop, 37))
                sub_5F460(prop, 37, 0.33f, 1.0f);
            break;
        }
        if (!modelIsPlaying(prop, s->anim)) {
            if (s->flags & 4)
                sub_5F460(prop, anim, 0.0f, 1.0f);
            else
                sub_5F460(prop, anim, 0.33f, 1.0f);
        }
        test = s->unk0C;
        if (test) {
            if (dword_520628[test](prop)) {
                int node = sub_9BCF0(&prop->pos, 0.0f);
                if (node != chr->node) {
                    chr->node = node;
                    chr->unk9AC = 0;
                    chr->unk9A8 = 0;
                }
                chr->setup++;
                scriptSetState(chr, 1);
            }
        } else if (sub_59DB0(prop, anim)) {
            int node = sub_9BCF0(&prop->pos, 0.0f);
            if (node != chr->node) {
                chr->node = node;
                chr->unk9AC = 0;
                chr->unk9A8 = 0;
            }
            if (sub_59E00(prop, 0x800000) && !sub_59E00(prop, 0x40)) {
                float ground = sub_C3E60(&prop->pos, dword_53A3C8[chr->type48].unk1C, dword_53A3C8[chr->type48].unk24, 0, 0, 0);
                if (ground == -3.4028235e38f)
                    sub_277D90(prop, 0.0f);
                else if (!(floatAbs(prop->pos.y - ground) < 0.1f)) {
                    chr->floorHeight = ground;
                    prop->pos.y = ground;
                    prop->roomNum = sub_C3C50(&prop->pos, dword_53A3C8[chr->type48].unk1C, dword_53A3C8[chr->type48].unk24);
                    sub_277D90(prop, 0.0f);
                }
            }
            chr->setup++;
            scriptSetState(chr, 1);
        }
        prop->obj->slot[0].unk34 = 1.0f;
        break;
    }
    case 13:
        if (!sub_2772B0(prop))
            sub_277D90(prop, 0.33f);
        sub_158F80(prop, g_players[0].prop, 0);
        turnOff(prop, chr);
        if (chr->flags28 & 0x10000) {
            if (chr->index == dword_7A3500) {
                int opened = 0;
                chr->nextNode = sub_1596F0(prop, &chr->node, 1);
                if (chr->nextNode == -2) {
                    for (i = 0; i < 3; i++) {
                        if (chr->unkE78[i]) {
                            Prop *door = objFromId(&chr->unkE78[i]);
                            if (sub_B0F60(door)) {
                                pathEnableLink(S32(door->data, 0x44));
                                chr->unkE78[i] = 0;
                                opened = 1;
                            }
                        }
                    }
                    if (!opened)
                        return;
                }
                chr->unk9AC = 0;
                chr->unk9A8 = 0;
                chr->nextNode = sub_1596F0(prop, &chr->node, 0);
                if (chr->nextNode >= 1) {
                    chr->unkB34 = 0.0f;
                    dword_78B26C = 0;
                    chr->flags28 &= ~0x10000;
                    scriptSetState(chr, 1);
                }
            }
            return;
        }
        switch (s->type) {
        case 1:
        case 3:
            if (dist > 36.0f || chr->unkB34 > 2.0f)
                break;
            return;
        case 41:
            count = LIST();
            sub_277BC0(prop, count, list);
            if (chr->target) {
                chr->unkB30 = 0.0f;
                scriptSetState(chr, 6);
                chr->unk9AC = 0;
                chr->unk9A8 = 0;
            }
            return;
        default:
            if (sub_276540(prop))
                return;
            if (s->flags & 0x200000) {
                int walk = sub_2762E0(prop);
                if (walk && walk != 3)
                    return;
                chr->unkB34 = 0.0f;
                dword_78B26C = 0;
                scriptSetState(chr, 1);
                chr->unk9AC = 0;
                chr->unk9A8 = 0;
                return;
            }
            break;
        }
        chr->unkB34 = 0.0f;
        dword_78B26C = 0;
        scriptSetState(chr, 1);
        chr->unk9AC = 0;
        chr->unk9A8 = 0;
        return;
    case 14:
        chr->setup = s->next;
        scriptSetState(chr, 1);
        break;
    case 15:
        if (sub_160EC0(s->alarms)) {
            chr->setup = s->next;
            scriptSetState(chr, 1);
        } else {
            chr->setup++;
            scriptSetState(chr, 1);
        }
        break;
    case 16:
        if (sub_2273C0(s->name)) {
            chr->setup = s->next;
            scriptSetState(chr, 1);
        } else {
            chr->setup++;
            scriptSetState(chr, 1);
        }
        break;
    case 17: {
        RouteStep *steps = dword_74C36C->patrolRoutes[chr->unk9DC].steps;
        if (steps[chr->step].kind == 18) {
            chr->setup++;
            scriptSetState(chr, 1);
            break;
        }
        SCRIPT_GO_TO(chr, sub_9CC40(steps[chr->step].arg));
        chr->step++;
        scriptSetState(chr, 18);
        break;
    }
    case 18:
        if (sub_15D500(prop, chr->unk684)) {
            scriptSetState(chr, 17);
            break;
        }
        sub_277E00(prop, dword_78B2C8);
        sub_15CD00(prop);
        break;
    case 19: {
        int id = g_pathNodes[dword_78B2C8->node].id;
        if (id == s->nodes[0] || id == s->nodes[1] || id == s->nodes[2])
            chr->setup += s->nodes[3];
        else
            chr->setup++;
        scriptSetState(chr, 1);
        break;
    }
    case 20:
        turnToNode(prop, chr);
        turnOff(prop, chr);
        sub_277D90(prop, 0.33f);
        if (DIST_SQ(prop, dword_78B2C8->prop) > dword_78B204 || !sub_17C6A0(&prop->pos, 10.0f)) {
            chr->setup++;
            scriptSetState(chr, 1);
        } else {
            Prop *vehicle = objFromId(&dword_78B2C8->unkC08);
            if (vehicle) {
                sub_17570(chr, 0x4000);
                chr->unkC08 = vehicle->id;
                chr->setup++;
            }
        }
        break;
    case 21: {
        Prop *vehicle = propFindByName(s->name);
        if (vehicle) {
            sub_17570(chr, 0x4000);
            chr->unkC08 = vehicle->id;
            chr->setup++;
        }
    }
    }
    if (!dword_78B26C && (chr->flags28 & 1)) {
        chr->flagsAB8 = chrFlags(chr);
        if (chr->flagsAA8 != 1 || (chrFlags(chr) & 1))
            chr->flagsAA8 = 32;
    }
}

void sub_27CBD0(Prop *p, int event, int unused1, int unused2)
{
    int i;
    if (event == 5) {
        Chr *c = p->chr;
        for (i = 0; i < dword_74C37C; i++)
            if (c->index != dword_7A3580[i]->index)
                sub_15BD30(c->index, dword_7A3580[i]->index, 0, 0);
    }
}

int sub_27D490(Prop *p, int anim)
{
    Chr *c = p->chr;
    if ((c->gun[1].prop || c->gun[0].prop) && c->unk094 != 54 && (g_animFlags[g_animIndex[anim]] & 0x100)
        && !(c->flags10 & 0x400000000000000) && c->gun[1].prop && (sub_15E120(c, 0) || (c->flags28 & 0x20000)))
        return 1;
    return 0;
}
