/* 0x271910 - 0x27EF70 */
#include <string.h>
#include "j.h"
#include "level.h"
#include "actors.h"
#include "system.h"
#include "game.h"
#include "chrcalls.h"
#include "propcalls.h"



extern int dword_75F5E4;
extern float **dword_78B2D8;
extern int   dword_78B244, dword_78B248, dword_78B24C;

void  sub_E06A0(int, float, int *);
void  sub_275640(int player);
int   sub_240120(int name, Vec3 *pos, int);
Prop *sub_27E6C0(Prop *prop, int name, int group);

#define SETUP(p) dword_74C36C->chrs[(p)->chr->setup]

extern int dword_78B200, dword_78B208, dword_78B230, dword_78B254, dword_78B258, dword_78B25C, dword_78B260, dword_78B264, dword_78B26C, dword_78B2C0, dword_78B2C4, dword_78B2D0, dword_78B2D4;
extern struct { Action *action; int step; } dword_78B280[8];    /* where to go on once an action has happened */

/* its flags in this mode */
static __forceinline __int64 chrFlags(Chr *chr)
{
    return byte_7DE455 == 10 ? chr->flags10 : chr->flags18;
}

#define SQ(x) ((x) * (x))

static __forceinline float vecDistSq(Vec3 *a, Vec3 *b)
{
    return SQ(a->x - b->x) + SQ(a->y - b->y) + SQ(a->z - b->z);
}

/* numbers of two characters */
static __forceinline int isHostileTo(int a, int b)
{
    return sub_15BD00(a, b)->hostile;
}

void sub_271910(void)
{
    dword_74C3B0 = memAlloc(1360, 1);
    if (byte_7DE402 > 0)
        dword_74C3B4 = memAlloc(2416, 1);
}

int sub_271C70(int a, float b)
{
    int v[7];
    sub_E06A0(a, b, v);
    return v[0] + v[1] + v[2] + v[3] > 0;
}

int sub_271CB0(Prop *p, int event)
{
    int result = 0;
    switch (event) {
    case 1:
        if (p->chr->state == 4)
            result = -1;
    }
    return result;
}

StageRec *sub_272430(Chr *chr)
{
    return sub_271950(chr)->rec;
}

int sub_275620(void)
{
    if (!byte_7DE402)
        return 0;
    return byte_7DE455 == 2;
}

void sub_275EF0(void)
{
    if (dword_7DE30C == 7 && dword_4E7944 > 0) {
        sub_275640(1);
        sub_275640(2);
        if (++dword_75F5E4 == g_numPlayers)
            dword_75F5E4 = 0;
    }
}

float sub_275F40(int a, int b)
{
    if (a < dword_7B666C && b < dword_7B666C && dword_78B2D8)
        return dword_78B2D8[a][b];
    return -1.0f;
}

void sub_2760F0(void)
{
    dword_78B240 = 0;
    dword_78B244 = 0;
    dword_78B248 = 0;
    dword_78B24C = 0;
    dword_78B240 = memAlloc(400, 1);
}

void sub_276120(void)
{
    int i;
    if (dword_74C36C)
        for (i = 0; i < dword_74C36C->numChrs; i++)
            dword_74C36C->chrs[i].unk3E = 0;
}

static __forceinline void setDistance(int a, int b, float distance)
{
    if (a < dword_7B666C && b < dword_7B666C)
        dword_78B2D8[a][b] = distance;
}

/* make the table of distances between the groups of path nodes */
void sub_275F70(void)
{
    int size = (dword_7B666C + 1) * dword_7B666C * 4;
    float **table = memAlloc((size + 15) & ~15, 1);
    float *row;
    int i, j;
    memset(table, 0, size);
    dword_78B2D8 = table;
    row = (float *)(table + dword_7B666C);
    for (i = 0; i < dword_7B666C; i++) {
        dword_78B2D8[i] = row;
        row += dword_7B666C;
    }
    for (i = 0; i < dword_7B666C; i++) {
        NodeWalk walk;
        int *from;
        sub_9C550(i, &from);
        walk.node = from[0];
        setDistance(i, i, 0.0f);
        for (j = 0; j < dword_7B666C; j++) {
            if (i != j) {
                int *to;
                sub_9C550(j, &to);
                walk.target = to[0];
                walk.unk330 = 0;
                walk.unk334 = 0;
                dword_715F44 = 0.0f;
                dword_715F48 = 0.0f;
                if (sub_1596F0(g_players[0].prop, (int *)&walk, 0) >= 0)
                    setDistance(i, j, dword_715F48 + dword_715F44);
                else
                    setDistance(i, j, 3.4028235e38f);
            }
        }
    }
}

/* reset the state of the escort: a guess */
void sub_276160(void)
{
    int i;
    dword_78B234 = 1;
    dword_78B250 = 0;
    dword_78B230 = -1;
    dword_78B26C = 0;
    dword_78B208 = -1;
    dword_78B200 = -1;
    dword_78B2CC = -1;
    dword_78B204 = 400.0f;
    dword_78B258 = 0;
    dword_78B25C = -1;
    dword_78B260 = -1;
    dword_78B2C4 = -1;
    dword_78B2D0 = -1;
    dword_78B2D4 = -1;
    dword_78B2C0 = -1;
    dword_78B254 = -1;
    dword_78B264 = -1;
    for (i = 0; i < 8; i++) {
        dword_78B280[i].action = 0;
        dword_78B280[i].step = -1;
    }
    dword_78B210 = 0;
    dword_78B220 = 0;
    if (dword_78B240)
        memset(dword_78B240, 0, 400);
}

int sub_2768C0(Prop *p)
{
    Chr *c = p->chr;
    return sub_234290(dword_74C36C->chrs[c->setup].name);
}

int sub_276A00(Prop *p)
{
    return sub_59DD0(p->obj);
}

Prop *sub_276CA0(void)
{
    return g_players->prop;
}

Prop *sub_276CB0(Prop *p)
{
    return propFindByName(SETUP(p).name);
}

int sub_276CE0(Prop *p)
{
    return sub_240120(SETUP(p).name, &p->pos, 1);
}

int sub_276EF0(Prop *p)
{
    return (int)sub_2401F0(SETUP(p).name);
}

int sub_278040(Chr *c)
{
    ChrDef *l = c->def;
    if (!l)
        return 0;
    if (byte_7DE455 != 10)
        return 0;
    if (g_numPlayers != 1)
        return 0;
    return sub_2776F0(l);
}

int sub_27CE70(Prop *p, int event)
{
    int result = 0;
    if (event == 1003) {
        p->chr->flags2C |= 0x100000;
        p->flags &= ~1;
        result = -2;
    }
    return result;
}

int sub_27CEA0(Prop *p, int event)
{
    int result = 0;
    if (event == 1002) {
        Chr *c = p->chr;
        if (!(c->flagsAA8 & 0x20000080000) && !(c->def->flags58 & 0x400)) {
            p->flags |= 1;
            result = -1;
        }
    }
    return result;
}

/* the nearest of the players, their friend and the props of a name; it has to be hostile and in sight */
Prop *sub_27E6C0(Prop *prop, int name, int group)
{
    Chr *chr = prop->chr;
    Prop *list[10];
    int count, total, best, i;
    float bestDist;
    Chr *friend = sub_277FE0();
    if (friend) {
        list[0] = g_chrs[0].prop;
        count = 2; list[1] = friend->prop;
    } else if (g_numPlayers > 1 && chrFlags(&g_chrs[1]) && g_chrs[0].team == g_chrs[1].team) {
        list[0] = g_chrs[0].prop;
        count = 2; list[1] = g_chrs[1].prop;
    } else {
        count = 1; list[0] = g_chrs[0].prop;
    }
    if (F32(chr, 0xA94) > (chr->target && chr->target->kind == 8 && chr->target->chr->index < g_numPlayers ? 10.0f : 1.0f)) {
        if (group)
            total = propGroupList(name, &list[count], 10 - count);
        else {
            list[count] = propFindByName(name);
            total = list[count] != 0;
        }
        total += count;
        F32(chr, 0xA94) = 0.0f;
    } else
        total = count;
    best = -1;
    bestDist = 3.4028235e38f;
    for (i = 0; i < total; i++) {
float dist = vecDistSq(&prop->pos, &list[i]->pos);
        if (list[i]->kind == 8) {
            if (!isHostileTo(list[i]->chr->index, prop->chr->index))
                dist = 3.4028235e38f;
            if (SQ(prop->pos.x - list[i]->pos.x) + SQ(prop->pos.y - list[i]->pos.y) + SQ(prop->pos.z - list[i]->pos.z) > 8.0f
                && !sub_161630(prop, &list[i]->pos, chr->unk9BC))
                dist = 3.4028235e38f;
        }
        if (list[i] == chr->target)
            dist *= 0.5f;
        if (dist < bestDist) {
            bestDist = dist;
            best = i;
        }
    }
    if (best != -1)
        return list[best];
    return 0;
}

void sub_27E940(Prop *prop, int name)
{
    sub_27E6C0(prop, name, 0);
}

void sub_27E960(Prop *prop, int name)
{
    sub_27E6C0(prop, name, 1);
}

void sub_27EF70(Prop *p)
{
    Chr *c = p->chr;
    c->flagsAB8 = byte_7DE455 == 10 ? c->flags10 : c->flags18;
    sub_17570(c, 0x20000000);
}
