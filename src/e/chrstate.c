/* State of the characters: flags, hostility between them, and their event handlers. */
#include <math.h>
#include <string.h>
#include "actors.h"
#include "game.h"
#include "system.h"
#include "level.h"
#include "weapons.h"
#include "sqrt.h"
#include "model.h"
#include "cpu.h"
#include <stdio.h>
#include "net.h"
#include "maths.h"
#include "paths.h"

#include "hits.h"
#include "chrcalls.h"
#include "drawcalls.h"
#include "effects.h"
#include "scenes.h"
#include "sound.h"
#include "animcalls.h"
#include "loading.h"
#include "propcalls.h"
#include "gamecalls.h"
#include "netcalls.h"
#include "matchvars.h"


extern int dword_7A2C48, dword_7A2880[30], dword_74C370;
extern Prop *dword_7A2C20[10], *dword_7A2B20[20];
extern int   dword_7A2B70[4], dword_7A2BA0[10], dword_74C380, dword_74C384, dword_4E7CA4, dword_7A3604, dword_74C3A0, dword_74C3A4, dword_7A2860, dword_7A292C;
extern short word_74C3A8;
void sub_162080(void);
void sub_25F6A0(void);
void sub_2B0A80(void);


Prop *sub_37A570(Prop *prop);
#define SQ(x) ((x) * (x))

extern int dword_6D6134;
extern Vec3 dword_74C350, dword_74C35C;


void sub_27CBD0(Prop *prop, int event, int, int);
int sub_27CEF0(Prop *prop, int event, int, int);
int sub_27CB10(Prop *prop, int event, int, int);
void sub_1620B0(void);
void sub_25F720(void);
void sub_2B0AF0(void);

extern int dword_7B6658, dword_7B65E0[];
void  sub_D73B0(int a, int type, int force);
void  sub_25F830(void);
void  sub_2B51E0(void);
void  sub_1620C0(void);
void  sub_389B0(void);
#define DIST_SQ(a, b) (SQ((a).x - (b).x) + SQ((a).y - (b).y) + SQ((a).z - (b).z))

static __inline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

extern int dword_7A3600, dword_7A36C4;
static int dword_74C38C;
void sub_2664D0(void);
void sub_15C1E0(void);
void sub_160D60(Prop *prop);
void sub_25FB70(void);
void sub_2B0B80(void);
void sub_27C8C0(Chr *chr);
void sub_27B8B0(Prop *prop);

int  sub_25F220(void);
int  sub_25F2A0(int node);
void sub_25F320(Prop *p);
int  sub_22DCC0(ChrDef *def);
int  sub_6AF90(int a);
int  sub_9B630(int from, int to, short *out, int max, float limit);
int  sub_9BBE0(int from, int to, short *out, int max, float limit);
void sub_1BC650(Prop *prop, Vec3 *dir, Prop *target, int hand);

#define CHR_FLAGS(chr) (byte_7DE455 == 10 ? (chr)->flags10 : (chr)->flags18)
#define MAX_CHRS (byte_7DE455 == 10 ? 32 : g_numPlayers + 10)

void debugNull();

/* load the sounds and models of the characters that can appear */
void sub_158BC0(void)
{
    if (g_gameFlags & 0x20000000)
        return;
    debugNull();
    if (byte_7DE455 == 10 && dword_79094C != 100) {
        int i;
        for (i = 0; i < sub_6BC00(); i++) {
            int type, look;
            sub_6BC50(i, &type, &look);
            sub_D7780(type, look);
        }
    } else if (dword_7A2958 > 0) {
        int i;
        for (i = 0; i < byte_7DE402; i++)
            sub_D7780(byte_7DE414[g_numPlayers + i], byte_7DE414[g_numPlayers + i]);
    }
    if (byte_7DE456 == 19)
        sub_D7780(93, 93);
}

/* clear the flags of the old state when a character changes state (guess); `now` and `before` are 64-bit state masks */
void sub_158D40(Prop *prop, __int64 now, __int64 before)
{
    Chr *chr = prop->chr;
    chr->flags28 &= ~0x44800;
    chr->flags28 &= ~3;
    chr->flags2C &= ~0x421;
    if ((before & 0xC000000) && !(now & 0xC000000))
        chr->flags28 &= ~0x80;
}

/* set a bit of flags24 and clear the ones that exclude it */
void sub_15B1B0(Prop *prop, int state)
{
    Chr *chr = prop->chr;
    switch (state) {
    case 1:
        chr->flags24 = (chr->flags24 & ~0x16) | 1;
        break;
    case 2:
        chr->flags24 |= 2;
        break;
    case 4:
        chr->flags24 = (chr->flags24 & ~0x11) | 4;
        break;
    case 8:
        chr->flags24 = (chr->flags24 & ~0x40) | 8;
        break;
    case 16:
        chr->flags24 = (chr->flags24 & ~5) | 0x10;
        break;
    }
}

/* first live bot of the team */
Prop *sub_15BA10(int team)
{
    int i;
    for (i = g_numPlayers; i < dword_7A2958 + g_numPlayers; i++) {
        Chr *chr = &g_chrs[i];
        if (CHR_FLAGS(chr) && chr->def->team == team && !(chr->flags24 & 8))
            return chr->prop;
    }
    return 0;
}

static __inline Relation *relation(int a, int b)
{
    int lo, hi;
    if (a > b) {
        hi = a;
        lo = b;
    } else {
        hi = b;
        lo = a;
    }
    return &dword_74C368[lo + (hi * (hi - 1) >> 1)];
}

/* set whether two characters are hostile; the callers pass a fourth argument that is not used */
void sub_15BD30(int a, int b, int hostile, int unused)
{
    Relation *r;
    if (a == b)
        return;
    if (a < g_numPlayers && hostile)
        g_chrs[b].flags28 |= 0x1000;
    else if (b < g_numPlayers && hostile)
        g_chrs[a].flags28 |= 0x1000;
    r = relation(a, b);
    r->checked = dword_7DE318;
    if (hostile != r->hostile)
        r->changed = dword_7DE318;
    r->hostile = hostile;
}

void sub_15BDC0(void)
{
    int i;
    for (i = 0; i < dword_74C37C; i++) {
        if (dword_7A3580[i] && !(dword_7A3580[i]->flags10 & 0x10800000000)) {
            sub_17570(dword_7A3580[i], 0x400);
            F32(dword_7A3580[i]->prop->obj, 0x108) *= 0.65f;
            F32(dword_7A3580[i]->prop->obj, 0x160) *= 0.65f;
        }
    }
}

/* send an event to a character: its own handler first, then the two general ones; -2 means not handled */
int sub_15C310(Prop *prop, int event, int c, int d)
{
    Chr *chr = prop->chr;
    int result;
    sub_27CBD0(prop, event, c, d);
    if (!chr->handler || (result = chr->handler(prop, event, c, d)) == 0 || result == -2)
        result = sub_27CEF0(prop, event, c, d);
    if (!result || result == -2)
        result = sub_27CB10(prop, event, c, d);
    if (result == -2 || result == -3)
        return 0;
    return result;
}

void sub_15C4E0(void)
{
    int i;
    for (i = 0; i < g_numPlayers + dword_7A2958; i++)
        if (!(g_chrs[i].flags2C & 2) && (CHR_FLAGS(&g_chrs[i]) || g_chrs[i].index < g_numPlayers))
            sub_15C3D0(g_chrs[i].prop);
}

void sub_15D490(Prop *prop)
{
    Chr *chr = prop->chr;
    if (sub_15C310(prop, 7, 0, 0) != -1) {
        if (byte_7DE455 == 10) {
            chr->flags28 |= 0x10000;
            sub_17570(chr, 0x200);
        } else {
            chr->flagsAB8 = chr->flags18;
            sub_17570(chr, 0x80);
        }
    }
}

/* clear the relations of character n: its row of the triangle, then its place in the row of each later character */
void sub_15E090(int n)
{
    int i;
    Relation *r;
    if (n > 0) {
        r = &dword_74C368[n * (n - 1) >> 1];
        memset(r, 0, n * sizeof(Relation));
        r += n * 2;
    } else {
        r = dword_74C368;
    }
    for (i = n + 1; i < MAX_CHRS; i++) {
        memset(r, 0, sizeof(Relation));
        r += i;
    }
}

/* the room for the relations of this many characters, a triangle of pairs */
static __inline int relationBytes(int count)
{
    return (count * (count - 1) / 2 * sizeof(Relation) + 15) & ~15;
}

/* allocate the relations, forget the objective states and run the set-up of the mode (guess) */
void sub_15E7C0(void)
{
    if (dword_7DE304) {
        dword_74C368 = memAlloc(relationBytes(MAX_CHRS), 1);
        sub_1620B0();
        if (byte_7DE455 == 10)
            sub_25F720();
        else
            sub_2B0AF0();
        sub_15E4F0();
    }
}

/* goes on to a neighbour of its node, if that is in the list at dword_7B65E0 */
void sub_15B580(Prop *prop)
{
    Chr *chr = prop->chr;
    int  list[20];
    int  i, j, count;

    for (i = 0; i < dword_7B6658; i++)
        if (chr->node == dword_7B65E0[i]) {
            /* so in the original: the neighbours are written from list[1] on, but read from list[0] on */
            count = sub_9D9E0(chr->node, &list[1], 20, 0x20000, 0);
            for (i = 0; i < count; i++)
                for (j = 0; j < dword_7B6658; j++)
                    if (list[i] != dword_7B65E0[j]) {
                        chr->node = list[i];
                        break;
                    }
            break;
        }
    chr->unk030.x = g_pathNodes[chr->node].pos.x;
    chr->unk030.y = g_pathNodes[chr->node].pos.y;
    chr->unk030.z = g_pathNodes[chr->node].pos.z;
    if (chr->unk9B0 > 0.20249999f) {
        prop->chr->flags24 = (prop->chr->flags24 & ~0x17) | 1;
        chr->unkAD0 = chr->unkB14;
    }
}

/* the prop of a character with this id; flags: 1 also those not in use, 2 also the dead, 4 also the players */
Prop *sub_15BA90(int id, int flags)
{
    int start = (flags & 4) ? 0 : g_numPlayers;
    int i;
    int end = (flags & 1) ? dword_7A2958 + g_numPlayers : dword_74C37C;

    for (i = start; i < end; i++) {
        Chr *chr = (flags & 1) ? &g_chrs[i] : dword_7A3580[i];
        if (chr->def && chr->def->team == id && CHR_FLAGS(chr) && (!(chr->flags24 & 8) || (flags & 2)))
            return chr->prop;
    }
    return 0;
}

/* a character that has moved away from the place whose heading it took forgets it */
void sub_15BB50(void)
{
    int i;

    for (i = g_numPlayers; i < dword_74C37C; i++) {
        Chr      *chr = dword_7A3580[i];
        Prop     *prop = chr->prop;
        PathNode *place;
        if (!(prop->u0A0.all & 0xFFFF))
            prop->flags &= ~0x2000000;
        place = chr->unkACC;
        if (place) {
            PathNode *node = &g_pathNodes[chr->node];
            if (DIST_SQ(place->pos, prop->pos) > 1.21f
                && !(absf(node->pos.x - chr->unk030.x) < 0.001f && absf(node->pos.y - chr->unk030.y) < 0.001f
                     && absf(node->pos.z - chr->unk030.z) < 0.001f)
                && !(chr->flags10 & 0x60000))
                chr->unkACC = 0;
        }
    }
}

void sub_15C430(void)
{
    int i;

    for (i = 0; i < dword_74C37C; i++) {
        Chr *chr = dword_7A3580[i];
        if (!(chr->flags2C & 2) && !(chr->flags10 & 0x200000) && !(CHR_FLAGS(chr) & 1)) {
            Chr *own = chr->prop->chr;
            if (!(own->flags2C & 4)) {
                own->flags2C |= 4;
                own->prop->flags &= ~0x61;
                if (own->index >= g_numPlayers) {
                    sub_15BCC0(own->prop);
                    i--;
                }
            }
        }
    }
}

/* the characters at the start of a level */
void sub_15C560(void)
{
    int i;
    int type, look;

    dword_74C36C = sub_6A850(dword_79094C);
    dword_74C37C = 0;
    memset(dword_7A3580, 0, sizeof(dword_7A3580));
    for (i = 0; i < 16; i++)
        if ((netIsActive() && sub_3568C0(i)) || (!netIsActive() && i < g_numPlayers))
            dword_7A3580[dword_74C37C++] = g_players[i].prop->chr;
    sub_389B0();
    if (byte_7DE455 == 10) {
        for (i = 0; i < sub_6BC00(); i++) {
            sub_6BC50(i, &type, &look);
            if (type != -1 && !sub_D7640(type))
                sub_D73B0(type, look, 0);
        }
    } else if (dword_7A2958 > 0) {
        for (i = 0; i < byte_7DE402; i++)
            sub_D73B0(byte_7DE414[g_numPlayers + i], byte_7DE414[g_numPlayers + i], 0);
    }
    if (byte_7DE455 == 10)
        sub_25F830();
    else
        sub_2B51E0();
    sub_1620C0();
}

/* the flags have changed: gets out of what it was doing */
void sub_15C700(Prop *prop)
{
    Chr *chr = prop->chr;

    if (CHR_FLAGS(chr) != chr->flagsAA8) {
        sub_158D40(prop, chr->flagsAA8, CHR_FLAGS(chr));
        chr->flagsAB0 = CHR_FLAGS(chr);
        if (byte_7DE455 == 10)
            chr->flags10 = chr->flagsAA8;
        else
            chr->flags18 = chr->flagsAA8;
        chr->unk9CC = 0.0f;
        chr->unkB30 = 0.0f;
        chr->unk9E0 = 0.0f;
        chr->unk9DC = 0;
        if (byte_7DE455 == 10) {
            if (chr->flags10 & 0x4000000) {
                chr->flags28 |= 0x80;
                sub_15BCC0(prop);
            } else if (chr->flagsAB0 == 0x4000000)
                dword_7A3580[dword_74C37C++] = prop->chr;
        }
        sub_27B8B0(prop);
    }
}

/* the nearest enemy that it knows to be hostile for less than a second, apart from its target */
Prop *sub_15D870(Prop *prop)
{
    Chr  *chr = prop->chr;
    Chr  *target = 0;
    Prop *best = 0;
    float nearest = 3.4028235e38f;
    int   i;

    if (chr->target && chr->target->kind == 8)
        target = chr->target->chr;
    for (i = 0; i < dword_74C37C; i++) {
        Chr *other = dword_7A3580[i];
        if (other->index == chr->index || (target && other->index == target->index))
            continue;
        if ((g_gameFlags & 1) && other->team == chr->team)
            continue;
        if (CHR_FLAGS(chr) & 1)
            continue;
        if (other->index < g_numPlayers && (other->flags24 & 8))
            continue;
        if (dword_7DE318 - relation(other->index, chr->index)->checked < dword_4E8CEC && relation(other->index, chr->index)->hostile) {
            float x = prop->pos.x - other->prop->pos.x;
            float y = prop->pos.y - other->prop->pos.y;
            float z = prop->pos.z - other->prop->pos.z;
            float distance = mathSqrt(z * z + y * y + x * x);
            if (nearest > distance) {
                nearest = distance;
                best = other->prop;
            }
        }
    }
    if (best)
        return best;
    return 0;
}

/* the characters of a level, once in every update */
void sub_15E830(void)
{
    int i, j, k;

    if (!dword_74C36C || dword_4E7944 < 1)
        return;
    if (dword_74C36C->numUpdates > 0) {
        dword_74C36C->updates[dword_74C38C++]();
        if (dword_74C38C >= dword_74C36C->numUpdates)
            dword_74C38C = 0;
    }
    if (byte_7DE455 == 10) {
        sub_2664D0();
        if (!(S32(dword_7B0CC0, 0x21C) & 1) && dword_74C37C > sub_163810())
            sub_15C1E0();
        for (i = 0; i < dword_7A2900[dword_7A295C * 11]; i++) {
            Prop *source = (Prop *)dword_7A2900[dword_7A295C * 11 + i + 1];
            if (source->unk114 >= 0 && source->unk114 < 0x100000)
                for (j = 0; j < 20; j++)
                    if (source->unk114 & (1 << j)) {
                        sub_160F00(source->unk114);
                        for (k = 0; k < dword_7A2D80[j].count; k++)
                            if (dword_7A2D80[j].props[k] && dword_7A2D80[j].props[k]->chr)
                                dword_7A2D80[j].props[k]->chr->unkAC8 = source->unk110;
                    }
        }
        dword_7A295C = dword_7A295C == 0;
        dword_7A2900[dword_7A295C * 11] = 0;
    }
    sub_15D1F0();
    if (byte_7DE455 == 10) {
        sub_25FB70();
        for (i = 0; i < 20; i++)
            if (dword_7A2D80[i].active) {
                dword_7A2D80[i].time -= (1.0f / (float)dword_4E8CEC) * dword_4E794C;
                if (dword_7A2D80[i].time <= 0.0f) {
                    dword_7A2D80[i].time = 0.0f;
                    dword_7A2D80[i].active = 0;
                }
            }
    } else {
        sub_2B0B80();
        if (byte_7DE455 != 10)
            for (i = 0; i < g_numPlayers; i++)
                sub_27C8C0(&g_chrs[i]);
    }
    dword_74C388++;
    if (dword_74C388 >= dword_7A2958 + g_numPlayers)
        dword_74C388 = g_numPlayers;
    dword_7A3600 = 0;
    for (i = 0; i < dword_7A2958; i++)
        if (dword_7A2D00[i] && (dword_7A2D00[i]->room & 0xFFFF))
            dword_7A3600++;
    for (i = 0; i < dword_74C37C; i++)
        dword_7A3580[i]->prop->u0A0.all = 0;
    if (!dword_7A36C4 && !dword_7A3600)
        dword_7A36C4 = 1;
}

/* index of a free character, or of a new one; -1 when there are 30 */
static __forceinline int chrFindFree(void)
{
    int i;

    for (i = g_numPlayers; i < dword_7A2958 + g_numPlayers; i++)
        if (!CHR_FLAGS(&g_chrs[i]))
            return i;
    return -1;
}

/* makes a character of the level; returns its index, -1 when it is not possible */
int sub_15DF20(ChrDef *def, int node, int type, int look, int unused, int unk96)
{
    int   before = dword_7A2958;
    int   index = chrFindFree();
    Chr  *chr;
    Prop *prop;

    if (index == -1) {
        if (dword_7A2958 >= 30)
            return -1;
        index = dword_7A2958++ + g_numPlayers;
        if (index == -1)
            return -1;
    }
    chr = &g_chrs[index];
    if (chr->prop) {
        propFree(chr->prop);
        chr->prop = 0;
    }
    prop = sub_DAC30(type, look, index, 0.0f, 0.0f, 0.0f, 0.0f, node, 1, unk96);
    dword_7A2D00[index - g_numPlayers] = prop;
    if (!prop) {
        dword_7A2958 = before;
        return -1;
    }
    sub_D7570(prop->chr);
    sub_DAAE0(chr);
    chr->def = def;
    if (def->anim48 != -1) {
        if (animGetHeader(def->anim48))
            sub_5BC20(chr->prop, chr->def->anim48, 0.0f, 0.0f, 1.0f);
        else
            sub_5BC20(chr->prop, 37, 0.0f, 0.0f, 1.0f);
    }
    if (chr->def->unk88 != -1)
        sub_A7070(chr->prop, chr->def->unk88);
    return index;
}

/* is nobody else in sight nearer than its target? */
int sub_15B670(Prop *prop)
{
    Chr  *chr = prop->chr;
    float x, z, distance;
    int   i;

    if (!chr->target)
        return 0;
    x = prop->pos.x - chr->target->pos.x;
    z = prop->pos.z - chr->target->pos.z;
    distance = z * z + x * x;
    for (i = g_numPlayers; i < dword_74C37C; i++) {
        Chr  *other = dword_7A3580[i];
        float d, minDot;
        Vec3  pos;
        if (other == chr || other->prop == chr->target || !(CHR_FLAGS(other) & 0x204))
            continue;
        if (absf(prop->pos.y - other->prop->pos.y) > 1.0f)
            continue;
        x = prop->pos.x - other->prop->pos.x;
        z = prop->pos.z - other->prop->pos.z;
        d = z * z + x * x;
        minDot = 0.996f;
        if (d < 1.0f)
            minDot = 0.906f;
        else if (d < 4.0f)
            minDot = 0.966f;
        else if (d < 64.0f)
            minDot = 0.94f;
        pos.x = other->prop->pos.x;
        pos.y = prop->pos.y;
        pos.z = other->prop->pos.z;
        if (sub_161630(prop, &pos, minDot) && distance > d)
            return 0;
    }
    return 1;
}

/* what a new character gets: weapon, ammunition, something to wear, flags */
void sub_15B830(Chr *chr)
{
    Prop   *prop = chr->prop;
    IdSet  *set = sub_6BD30();
    ChrDef *def = chr->def;

    if (!def)
        return;
    chr->flags28 |= def->flags & 0xFF000000;
    chr->flags2C |= def->flags58 & 0xE0000000;
    prop->name = def->team;
    if (def->unk18 != -1) {
        WeaponDef *weapon;
        chr->unk094 = S32(set, def->unk18 * 4 + 8);
        weapon = &off_4F9BAC[dword_4FA128[chr->unk094].weapons[1]];
        sub_1BA220(chr, weapon->ammo, 10000);
        sub_1BA220(chr, weapon->ammo2, 10);
    } else if (sub_D6EC0(chr->unk04A)) {
        chr->unk094 = 64;
        sub_1BA220(chr, off_4F9BAC[dword_4FA128[64].weapons[1]].ammo, 10000);
    } else if (chr->unk04A == 96) {
        chr->unk094 = 66;
        sub_1BA220(chr, off_4F9BAC[dword_4FA128[66].weapons[1]].ammo, 10000);
    } else if (chr->unk04A == 98) {
        chr->unk094 = 67;
        sub_1BA220(chr, off_4F9BAC[dword_4FA128[67].weapons[1]].ammo, 10000);
    } else
        chr->unk094 = 0;
    if (def->unk14 != -1) {
        Vec3 pos;
        pos.x = 0.0f;
        pos.y = 0.0f;
        pos.z = 0.0f;
        chrHitsAdd(&chr->hits, sub_C1950(0, 512, def->unk14, 0, &pos, sub_BDA30(0), 0, 0, 0, 0));
    }
    if (byte_7DE455 == 10)
        chr->flags10 = def->unk00;
    if (def->unk50 && def->unk50 != -1)
        chr->goal = sub_9CC40(def->unk50);
    else
        chr->goal = 0;
    chr->flags24 = 1;
    if (def->alarms) {
        sub_160D60(prop);
        chr->unkBEC = chr->def->alarms;
    }
}

/* whether a model is read from loose files: only in the story */
static __inline int modelIsLoose(int model)
{
    if ((g_gameFlags & 0x40) || dword_79094C == 100 || dword_79094C == 56 || (byte_7DE455 != 10 && dword_79094C != 102))
        return 0;
    return dword_791D4C[word_78B860[model]].flags & 0x2000000;
}

/* can a character of this definition be made: is its model there? */
static int sub_163F10(ChrDef *def)
{
    int  type, look, model;
    char path[200];

    sub_6BC50(def->unk16, &type, &look);
    model = dword_53A3C8[type].model;
    if (modelIsLoose(model) && sub_61D20(sub_66560())) {
        /* the path is not used in the original either */
        sprintf(path, "assets/ts/models/%s/xbox/output/%s.xbr", dword_791D4C[word_78B860[model]].tex0,
                sub_62FB0(dword_791D4C[word_78B860[model]].tex0));
        return 0;
    }
    return 1;
}

/* more characters than this at once are too many: one less in level 4 */
static __inline int crowdLimit(int level)
{
    if (level == 4)
        return 7;
    return 8;
}

/* makes the characters of the level when their time has come */
void sub_164010(void)
{
    int i;

    if (!sub_25F220())
        return;
    for (i = 0; i < dword_74C36C->numObjectives; i++) {
        ChrDef   *def = &dword_74C36C->objectives[i];
        ChrGroup *group = &((ChrGroup *)dword_7A2820)[i];
        PathNode *place;
        int       node, index, type, look;

        if (group->made >= def->maxMade || group->alive >= def->maxAlive)
            continue;
        if (!sub_6C890(def->unk0C, def->unk2C))
            continue;
        if ((def->flags & 0x1000) && (g_gameFlags & 0x40000000))
            continue;
        if (byte_7DE455 == 10 && g_numPlayers > 1 && sub_2776F0(def))
            continue;
        if (def->unk6C)
            def->handler(i);
        if (!group->state || group->state == 2 || !sub_163F10(def))
            continue;
        if (dword_74C37C >= 20 && !(def->unk0C & 0x20000))
            continue;
        group->delay -= (1.0f / (float)dword_4E8CEC) * dword_4E794C;
        if (group->delay > 0.0f)
            continue;
        node = sub_6AF90(def->node);
        if (!node)
            continue;
        place = sub_9CCA0(node);
        if (!place)
            continue;
        if ((def->flags & 0x10) && sub_25F2A0(pathGetNodeNum(place))) {
            group->delay = 1.0f;
            group->state = 2;
            continue;
        }
        if ((g_gameFlags & 0x40) && !sub_22DCC0(def))
            continue;
        if (dword_79094C == 100 && dword_74C37C > 20)
            continue;
        sub_6BC50(def->unk16, &type, &look);
        index = sub_15DF20(def, node, type, look, -1, def->unk96);
        if (dword_74C37C > crowdLimit(dword_79094C))
            sub_15C1E0();
        if (index != -1) {
            Chr *chr = &g_chrs[index];

            dword_74C378++;
            group->made++;
            group->alive++;
            chr->group = group;
            chr->def = def;
            sub_25F320(chr->prop);
            group->delay = def->delay;
            if (def->unk00 & 0x82000) {
                chr->setup = def->patrolRoute;
                if (def->unk00 & 0x2000)
                    chr->team = g_players->prop->chr->team;
            }
        }
        return;
    }
}

/* finds the next part of the way: 1, or -1 when it is there and -2 when there is none */
int sub_159980(Prop *prop, NodeWalk *route, float limit)
{
    if (route->node == route->target || route->target < 0) {
        route->unk330 = 0;
        route->unk334 = 0;
        return -1;
    }
    if (route->node == -1) {
        route->unk330 = 0;
        route->unk334 = 0;
        return -2;
    }
    if (!route->unk330 && !route->unk334) {
        if (g_pathNodes[route->node].index != g_pathNodes[route->target].index) {
            route->unk334 = sub_9B630(route->node, route->target, route->areas, 100, limit);
            if (!route->unk334)
                return -2;
        } else {
            route->unk330 = sub_9BBE0(route->node, route->target, route->links, 100, limit);
            if (!route->unk330)
                return -2;
        }
    }
    if (!route->unk330) {
        int       from = route->node;
        int       room = g_pathNodes[from].index;
        PathLink *link;
        int       to;
        route->unk334--;
        route->links[0] = route->areas[route->unk334];
        link = &g_pathLinks[route->links[0]];
        to = g_pathNodes[link->nodeA].index == room ? link->nodeA : link->nodeB;
        if (from == to)
            route->unk330 = 1;
        else
            route->unk330 = sub_9BBE0(from, to, route->links + 1, 99, limit) + 1;
    }
    return 1;
}

/* throws something at its target, higher the further away that is (guess) */
void sub_161D40(Prop *prop, int low, int hand)
{
    Chr  *chr = prop->chr;
    Vec3  dir;
    float lengthSq;

    dir.x = chr->target->pos.x - prop->pos.x;
    dir.y = chr->target->pos.y - prop->pos.y;
    dir.z = chr->target->pos.z - prop->pos.z;
    if (low)
        dir.y += (float)sqrt(dir.x * dir.x + dir.z * dir.z) * 0.5f;
    else
        dir.y += (float)sqrt(dir.x * dir.x + dir.z * dir.z);
    lengthSq = dir.y * dir.y + dir.x * dir.x + dir.z * dir.z;
    if (lengthSq > 1e-7f) {
        float scale = divSqrt(1.0f, lengthSq);
        dir.x *= scale;
        dir.y *= scale;
        dir.z *= scale;
    }
    sub_1BC650(prop, &dir, chr->target, hand);
}

static __inline int inRange(int n, int lo, int hi)
{
    return n >= lo && n < hi;
}

/* goes to a path node, or to a place with a number from 8000 to 8369 (guess): 1 once it is there */
int sub_15D500(Prop *prop, int node)
{
    Chr      *chr = prop->chr;
    PathNode *place = 0;

    chr->flags28 &= ~0x800;
    if (inRange(node, 8000, 8350) || inRange(node, 8350, 8370)) {
        place = pathGetNode(node);
        if (!place)
            node = g_chrs->node;
        else
            node = sub_9CC40(place->index);
    }
    if (chr->unkACC && chr->unkACC != place && (chr->unk684 != node || (!chr->unk9A8 && !chr->unk9AC))) {
        PathNode *at = &g_pathNodes[chr->node];
        float reach = (chr->flags2C & 0x100) ? 0.1f : 0.45f;
        if (chr->unk9B0 > reach * reach) {
            chr->unk030.x = at->pos.x;
            chr->unk030.y = at->pos.y;
            chr->unk030.z = at->pos.z;
            sub_15B1B0(prop, 1);
            chr->unkAD0 = chr->unkB14;
            return 0;
        }
        chr->unkACC = 0;
        return 0;
    }
    if (chr->unk684 != node && (!place || pathGetNode(chr->unk684) != place)) {
        if (node < 0)
            chr->unk684 = g_players->prop->chr->node;
        else
            chr->unk684 = node;
        chr->unk9AC = 0;
        chr->unk9A8 = 0;
    }
    chr->nextNode = sub_1596F0(prop, &chr->node, 1);
    if (chr->nextNode == -2) {
        sub_160B00(0);
        chr->unk9AC = 0;
        chr->unk9A8 = 0;
        chr->nextNode = sub_1596F0(prop, &chr->node, 0);
        sub_160B00(1);
        if (chr->nextNode < -1) {
            sub_15D490(prop);
            return 0;
        }
        return 0;
    }
    if (chr->nextNode > -1) {
        chr->unk030.x = g_pathNodes[chr->nextNode].pos.x;
        chr->unk030.y = g_pathNodes[chr->nextNode].pos.y;
        chr->unk030.z = g_pathNodes[chr->nextNode].pos.z;
        sub_15A050(prop);
    }
    if (chr->nextNode == -1 && (chr->node == chr->unk684 || (place && sub_9A4C0(chr->node) == place->index))) {
        if (place && place->index == g_pathNodes[chr->node].id) {
            float x, y, z;
            chr->unk030.x = place->pos.x;
            chr->unk030.y = place->pos.y;
            chr->unk030.z = place->pos.z;
            z = prop->pos.z - chr->unk030.z;
            y = prop->pos.y - chr->unk030.y;
            x = prop->pos.x - chr->unk030.x;
            if (x * x + y * y + z * z > 1.21f) {
                sub_15B1B0(prop, 1);
                chr->unkAD0 = chr->unkB14;
                return 0;
            }
            chr->unkACC = place;
            return 1;
        }
        chr->unkACC = 0;
        return 1;
    }
    sub_15B1B0(prop, 1);
    chr->unkAD0 = chr->unkB14;
    if (sub_15A180(prop, chr->node, chr->nextNode)) {
        chr->unkACC = 0;
        chr->node = chr->nextNode;
        chr->unk9A8--;
    }
    sub_15BE70(prop);
    return 0;
}

/* a character is killed */
void sub_15DB20(Damage *hit)
{
    Prop *prop = hit->target;
    Chr  *chr = prop->chr;
    Chr  *killer = 0;

    if (sub_15C310(prop, 2, (int)hit, 0) == -1)
        return;
    sub_1642C0(prop);
    if (byte_7DE456 == 18)
        sub_27C2F0(hit);
    if (hit->weapon && hit->weapon->kind == 8)
        killer = hit->weapon->chr;
    sub_8E970(prop->obj);
    sub_238E00(killer, chr);
    if (hit->direction) {
        chr->hitDirection.x = hit->direction->x;
        chr->hitDirection.y = hit->direction->y;
        chr->hitDirection.z = hit->direction->z;
    }
    if (modelIsPlaying(prop, 2804)) {
        AnimSlot *slot = modelGetAnimSlot(prop);
        int frames = sub_613D0(slot->anim, 0x200, 1);
        int frame;
        animSlotGetFrames(slot, &frame, 0);
        if (frame < frames)
            sub_161D40(prop, 1, 0);
    }
    sub_D7D10(prop, hit);
    sub_17570(chr, 1);
    sub_15B1B0(prop, 8);
    if (!sub_59E00(prop, (__int64)0x8000 << 32))
        sub_DAAE0(chr);
    if (hit->direction) {
        float lengthSq;
        hit->direction->y = 0.0f;
        lengthSq = (hit->direction->x * hit->direction->x) + (hit->direction->y * hit->direction->y) + (hit->direction->z * hit->direction->z);
        if (lengthSq > 1e-7f) {
            float scale = divSqrt(1.0f, lengthSq);
            hit->direction->x *= scale;
            hit->direction->y *= scale;
            hit->direction->z *= scale;
        }
        dword_74C350.x = hit->direction->x;
        dword_74C350.y = hit->direction->y;
        dword_74C350.z = hit->direction->z;
    }
    if (hit->position) {
        dword_74C35C.x = hit->position->x;
        dword_74C35C.y = hit->position->y;
        dword_74C35C.z = hit->position->z;
    }
    if (sub_D6DD0(chr->type48) && byte_7DE455 == 10) {
        if (chr->type48 == 96)
            sub_11ECE0(prop, 3.0f, 0);
        else
            sub_11E7B0(prop, 3.0f, 0);
    }
    sub_15C310(prop, 3, (int)hit, 0);
}

#define HIGH(flag) ((__int64)(flag) << 32)
#define ANIM_FLAGS(prop) g_animFlags[g_animIndex[(prop)->obj->slot[0].anim]]

/* a character was hit: it turns against the attacker, sounds the alarm and shows that it was hit (guess) */
void sub_160020(Prop *prop, int a2, Damage *hit)
{
    Prop *attacker = hit->attacker;
    Chr  *chr = prop->chr;
    int   type = hit->type;
    int   behind;

    if (attacker) {
        if (attacker->kind != 8)
            attacker = 0;
        else if (!sub_161730(prop, &attacker->pos, chr->unk9BC))
            chr->flags28 &= ~0x8000000;
    }
    if (byte_7DE455 == 10) {
        if (!sub_45540(chr->unkE8C) && hit->attacker && hit->attacker->player
            && sub_D6F00(hit->attacker->player, chr) && !sub_174E0(chr, HIGH(1) | 3))
            sub_1648D0(prop);
    }
    if (byte_7DE455 == 10 && attacker && attacker->kind == 0x200 && !sub_174E0(chr, 0x800) && chr->unk044 != 1
        && (attacker->unit->flags & 1)) {
        chr->target = attacker;
        sub_17570(chr, 4);
    }
    if (chr && chr->prop && chr->index >= g_numPlayers && ((chr->prop->flags & 0x100) || !(chr->prop->room & 0xFFFF)))
        return;
    if (chr->fx.flags & 4) {
        chr->flags28 |= 0x10000000;
        if (byte_7DE455 != 5 && !(chr->flags10 & HIGH(0x401)) && !sub_174E0(chr, 0x1000) && !sub_350E70(chr, 2)
            && !(chr->flags28 & 0x4000000) && !sub_D6DD0(chr->unk04A)) {
            if (attacker && !sub_D6D00(chr->unk04A) && attacker->obj && !(attacker->flags & 0x80000000)
                && (attacker->kind != 8 || !(attacker->chr->flags24 & 8)))
                chr->target = attacker;
            if (byte_7DE455 == 10) {
                if (sub_278040(chr)) {
                    if (!modelIsPlaying(prop, 1603))
                        sub_5F460(prop, 1603, 0.333f, 1.0f);
                } else if (!sub_D6D00(chr->unk04A) && !sub_D6DC0(chr->unk04A) && !sub_D6EC0(chr->unk04A)) {
                    sub_BABA0(hit);
                }
                return;
            }
            goto stunned;
        }
    }
    if ((chr->flags10 & HIGH(1)) && chr->unk044 == 1) {
        chr->flags28 |= 0x8000;
        return;
    }
    if ((damageTypeGetFlags(type) & 0x200) && byte_7DE455 != 5 && !(CHR_FLAGS(chr) & 0x1000) && !(chr->flags28 & 0x4000000)) {
        if (attacker && attacker->kind == 8 && attacker->chr->team != chr->team
            && (!(chr->def->flags & 0x800000) || !attacker->player))
            chr->target = attacker;
        chr->flags28 |= 0x2000;
        if (byte_7DE455 == 10)
            sub_267FF0(0, prop, chr->node);
        if (byte_7DE455 == 10 && (chr->unk044 == 2 || sub_D6DD0(chr->unk04A)))
            return;
stunned:
        chr->flagsAB8 = CHR_FLAGS(chr);
        sub_17570(chr, 0x1000);
        return;
    }
    if (sub_D6DD0(chr->unk04A) && byte_7DE455 == 10) {
        chr->flags28 |= 0x8000;
        if (chr->flags10 & HIGH(1))
            sub_267FF0(0, prop, chr->node);
        if (chr->flags10 & HIGH(0x40000000)) {
            sub_267FF0(0, prop, chr->node);
            return;
        }
    }
    if ((chr->def->flags & 0x200) || (chr->flags10 & HIGH(1)) || sub_160F50(prop)) {
        chr->flags28 |= 0x8000;
        return;
    }
    if (sub_D6C90(chr->type48) && (g_gameFlags & 0x40) && dword_7DE470 == 16)
        return;
    if (sub_15C310(prop, 1, (int)hit, 0) == -1)
        return;
    if (attacker && prop != attacker)
        behind = !sub_161630(prop, &attacker->pos, 0.0f);
    else
        behind = 0;
    if (!(ANIM_FLAGS(prop) & 0x1C00) && (chr->unkB48 > 0.0f || dword_6D6134 == 1)) {
        sub_5F570(prop, a2, hit);
        if (byte_7DE455 != 10 && byte_7DE455 != 5 && byte_7DE457 != 2 && !(chr->flags28 & 0x10000000)
            && !(ANIM_FLAGS(prop) & 0x10000) && !behind)
            sub_158F80(prop, attacker, 1);
    }
    if ((sub_174E0(chr, 0x1C) || sub_17510(chr, 0x9000000) || sub_17540(chr, 0x44000)
            || (sub_17510(chr, HIGH(1)) && sub_D6DD0(chr->unk04A)))
        && attacker && attacker->kind == 8) {
        Chr *other = attacker->chr;
        if (chr->team != other->team && byte_7DE456 != 19) {
            int to;
            if (byte_7DE455 == 2 && (chr->unk080 || (chr->target && chr->target->kind != 8)))
                return;
            if (other->index < g_numPlayers || !chr->target || !sub_15E120(chr, 0))
                chr->target = sub_15A540(prop, attacker, 3);
            if (!chr->target)
                chr->target = attacker;
            to = (chr->target->kind == 8 && chr->target->chr->node >= 0) ? chr->target->chr->node : chr->target->unk110;
            if (chr->unk684 != to) {
                if (to < 0)
                    chr->unk684 = g_players->prop->chr->node;
                else
                    chr->unk684 = to;
                chr->unk9AC = 0;
                chr->unk9A8 = 0;
            }
            if (byte_7DE456 == 18 && attacker == dword_7DE320 && attacker->health * 0.5f >= prop->health) {
                if (!sub_174E0(chr, 0x800))
                    sub_17570(chr, 0x800);
            } else if (chr->def->flags & 0x4000) {
                sub_17570(chr, 0x200);
            } else if (other->index < g_numPlayers) {
                if (!sub_174E0(chr, 0xC))
                    sub_17570(chr, 8);
            }
        }
    }
    if (byte_7DE455 == 10) {
        if (chr->target && chr->target->kind == 8)
            sub_267FF0(0, prop, chr->target->chr->node);
        else
            sub_267FF0(0, prop, chr->node);
    }
}

/* whom a character goes for: `target`, or the nearest player or friend (guess). why: 1, 3 and 4 keep the target */
Prop *sub_15A540(Prop *prop, Prop *target, int why)
{
    Chr  *chr = prop->chr;
    Chr  *friend;
    int   i, found;
    float nearest;

    if (sub_D6EA0(chr->unk04A))
        return sub_37A570(prop);
    if (chr->def->findTarget) {
        Prop *other = chr->def->findTarget(prop);
        if (!other)
            return g_players->prop;
        return other;
    }
    if ((chr->flags10 & 0x82000) && dword_74C36C->chrs[chr->setup].aim)
        return dword_520648[dword_74C36C->chrs[chr->setup].aim](prop);
    if (byte_7DE455 == 10) {
        if (why == 3 || why == 4 || why == 1)
            return target;
        if (target == g_players->prop) {
            friend = sub_277FE0();
            if (g_numPlayers <= 1 && (!friend || chr == friend)) {
                if (chr->team == g_players->prop->chr->team)
                    return 0;
            } else {
            nearest = 3.4028235e38f;
            found = -1;
            for (i = 0; i < g_numPlayers; i++) {
                if (g_players[i].state != 16) {
                    float distance = DIST_SQ(g_chrs[i].prop->pos, prop->pos);
                    if (distance < nearest) {
                        nearest = distance;
                        found = i;
                    }
                }
            }
            if (friend) {
                float distance = DIST_SQ(friend->prop->pos, prop->pos);
                if (distance < nearest) {
                    nearest = distance;
                    found = friend->index;
                }
            }
            if (found == -1) {
                for (i = 0; i < g_numPlayers; i++) {
                    float distance = DIST_SQ(g_chrs[i].prop->pos, prop->pos);
                    if (i == 0 || distance < nearest) {
                        nearest = distance;
                        found = i;
                    }
                }
            }
            return g_chrs[found].prop;
            }
        }
    }
    return target;
}

/* a player has come to the path node the character waits for, or near to it (guess): then it gets a target, 1 */
int sub_15B240(Prop *prop)
{
    Chr *chr = prop->chr;
    int  i;

    dword_74C36C = sub_6A850(dword_79094C);
    for (i = 0; i < g_numPlayers; i++) {
        if (dword_79094C == 100) {
            if (!(chr->flags10 & ((__int64)1 << 32)))
                continue;
        } else {
            if (!(chr->flags10 & ((__int64)0x1000 << 32)) && g_chrs[i].node == chr->goal) {
                chr->target = sub_15A540(prop, g_chrs[i].prop, 1);
                return 1;
            } else if (chr->flags28 & 0x20000000) {
                chr->target = sub_15A540(prop, g_chrs[i].prop, 1);
                return 1;
            }
            if (chr->flags10 & ((__int64)1 << 32))
                continue;
        }
        if (SQ(g_players[i].unk0A8 - prop->pos.x) + SQ(g_players[i].unk0AC - prop->pos.y) + SQ(g_players[i].unk0B0 - prop->pos.z) < 16.0f)
            return 1;
    }
    if (dword_79094C == 17) {
        Prop *other = propFindByName('PCZ2');
        if (other && other->chr->node == chr->goal) {
            chr->target = sub_15A540(prop, other, 1);
            return 1;
        }
    }
    return 0;
}

#define CHR_HEIGHT(chr) dword_53A3C8[(chr)->type48].unk1C
#define CHR_RADIUS(chr) dword_53A3C8[(chr)->type48].unk24

/* takes a character that has no place back out of the game, for good. A guess, name included: written out in both places it gives every byte as well. The original has the body once (0x15FC5E), entered from 0x15F975
   and out of the test in front of it. That it is called in two places shows in the scratch registers: the load at 0x15FACB takes edx only if the values of a copy
   stand in the source between 0x15FA9E and 0x15FAA7, where the else of sub_6C890 ends; with a goto it is ecx, with the copy in front of sub_15B830 the registers from 0x15F981 on are others */
static __inline void removeChr(Prop *prop)
{
    dword_7A3580[dword_74C37C++] = prop->chr;
    sub_15DDA0(prop);
}

/* puts a character that was made into the game, at its first path node */
void sub_15F8C0(Prop *prop)
{
    Chr      *chr = prop->chr;
    ChrDef   *def;
    PathNode *node;

    if (!sub_35CF80(chr))
        return;
    if (dword_7DE474 && !chr->score) {
        prop->flags &= ~0x60;
        return;
    }
    chr->flagsAA8 = chr->flags10;
    def = chr->def;
    if (def) {
        propSetName(def->team, prop);
        sub_240360(def->type, prop);
        chr->handler = (int (*)())chr->def->unk7C;
        if (!chr->target)
            chr->target = sub_15A540(prop, g_players->prop, 0);
        debugNull(prop);
        if (sub_6C890(def->unk0C, def->unk2C)) {
            sub_15B830(chr);
            if ((chr->def->flags & 8) || sub_17510(chr, (__int64)0x4000000 << 32))
                chr->unkAE8 = sub_B7600(def->target)->prop;
            {
                __int64 flags = chr->flags10;
                if (flags & 0x800000) {
                    chr->flagsAC0 = flags & ~(__int64)0x10800000;
                    chr->flags10 = flags & ~chr->flagsAC0;
                } else if (sub_17510(chr, 0x100000)) {
                    chr->flagsAC0 = flags & ~(__int64)0x10100000;
                    chr->flags10 = flags & ~chr->flagsAC0;
                }
            }
            if (chr->flags10 & 0x10000000) {
                chr->flags10 &= ~(__int64)0x10000000;
                chr->flagsAB8 = 0;
                chr->flagsAA8 = chr->flags10;
            } else {
                chr->flagsAB8 = chr->flags10;
                chr->flagsAA8 = chr->flags10 = 0x4000000;
            }
            if (!chr->flags10)
                chr->flags10 = 4;
            sub_15A2E0(prop);
        } else {
            removeChr(prop);
            return;
        }
    }
    chr->flags24 = 1;
    prop->health = prop->maxHealth = sub_B9A90(prop);
    chr->maxArmour = difficultyValueB();
    chr->armour = 0.0f;
    chr->unk9C0 = 0;
    chr->unkAD0 = chr->unkB14;
    chr->unkB70 = 3.4028235e38f;
    node = sub_160B80(chr);
    prop->pos.x = node->pos.x;
    prop->pos.y = node->pos.y;
    prop->pos.z = node->pos.z;
    prop->unk0C4 = prop->heading = node->heading;
    sub_15AB80(prop, 1);
    {
        Vec3 at, to;
        at.x = prop->pos.x;
        at.y = prop->pos.y;
        at.z = prop->pos.z;
        sub_C5A50(chr->index, &prop->pos, &at, CHR_HEIGHT(chr), CHR_RADIUS(chr), &to, 0, 0, 0);
        sub_C5A50(chr->index, &at, &to, CHR_HEIGHT(chr), CHR_RADIUS(chr), 0, 0, 0, 0);
        prop->pos.x = to.x;
        prop->pos.y = to.y;
        prop->pos.z = to.z;
    }
    chr->neckHeight = chr->floorHeight = chr->unkB70 = sub_C3E60(&prop->pos, CHR_HEIGHT(chr), CHR_RADIUS(chr), &chr->unkC00, &chr->unkC04, 0);
    prop->prevPos.x = prop->pos.x;
    prop->prevPos.y = prop->pos.y;
    prop->prevPos.z = prop->pos.z;
    chr->shotPos.x = prop->pos.x;
    chr->shotPos.y = prop->pos.y;
    chr->shotPos.z = prop->pos.z;
    if (chr->unkB70 < -1.7014117e38f) {
        removeChr(prop);
        return;
    }
    if ((chr->def->flags & 0x100) && chr->target)
        sub_158DB0(prop, 1);
    prop->flags &= ~1;
    chr->progressPos.x = prop->pos.x;
    chr->progressPos.y = prop->pos.y;
    chr->progressPos.z = prop->pos.z;
    chr->unkACC = (node->flags & 0x800) ? node : 0;
    chr->flagsAB0 = 0;
    chr->nextState = 0;
    chr->state = 0;
    chr->unkADC = 0;
    chr->unkBAC = 0;
    chr->unkB38 = 0.0f;
    chr->scriptAnim = 0;
    sub_9FBE0(prop);
    sub_15AB80(prop, 1);
    if (!prop->numRooms)
        prop->roomNum = 213;
    chr->flags28 &= ~0x100;
    chr->flags2C &= ~0x40000;
    if (!(chr->flags10 & 0x4000000))
        dword_7A3580[dword_74C37C++] = prop->chr;
    sub_126740(&chr->fx);
    if (chr->flags28 & 0x10000000)
        sub_126260(&chr->fx, 0);
    else
        chr->fx.flags &= ~4;
    if ((chr->flags10 & 0x1000000) && sub_160E80(chr->unkBEC))
        chr->flags28 |= 0x400;
    sub_2663D0(prop);
    sub_15C310(prop, 6, 0, 0);
    chr->flagsAA8 = chr->flags10;
    chr->flags10 = 2;
}

/* everything about the characters, the objects of the mode and their lists as at the start of a level.
   Where the last two memsets stand among the counters shows only in the last store of dword_7A3560 (0x15E65C, behind that of dword_7A36C8) */
void sub_15E4F0(void)
{
    int i;
    int bots, players;

    if (dword_79094C <= 100)
        bots = byte_7DE402;
    else
        bots = 0;
    dword_7A2958 = bots;
    players = g_numPlayers;
    memset(dword_7A2960, 0, sizeof(dword_7A2960));
    memset(dword_7A2BE0, 0, 6 * sizeof(NamedObj));
    memset(dword_7A36E0, 0, sizeof(dword_7A36E0));
    memset(dword_7A2C60, 0, sizeof(dword_7A2C60));
    memset(dword_7A2C20, 0, sizeof(dword_7A2C20));
    memset(dword_7A3620, 0, sizeof(dword_7A3620));
    memset(dword_7A2B70, 0, sizeof(dword_7A2B70));
    dword_74C380 = 0;
    dword_74C384 = 0;
    dword_4E7CA4 = 4;
    dword_74C388 = players;
    dword_74C38C = 0;
    dword_7A2BCC = 0;
    dword_74C390 = 0;
    dword_74C394 = 0;
    dword_74C398 = 0;
    dword_74C370 = 0;
    dword_7A3604 = 0;
    dword_7A36C8 = 0;
    memset(dword_7A3560, 0, sizeof(dword_7A3560));
    memset(dword_7A2880, 0, sizeof(dword_7A2880));
    dword_74C36C = 0;
    dword_74C3A0 = 0;
    dword_74C3A4 = 0;
    dword_74C378 = 0;
    dword_7A2860 = 0;
    dword_7A3500 = players;
    dword_7A2B80 = 0;
    word_74C3A8 = 0;
    dword_7A36C4 = 1;
    dword_7A295C = 0;
    dword_7A2900[0] = 0;
    dword_7A292C = 0;
    dword_7A2C48 = 0;
    for (i = 0; i < 16; i++)
        dword_7A3520[i] = 0;
    for (i = 0; i < g_numPlayers + dword_7A2958; i++) {
        sub_D7BC0(&g_chrs[i]);
        g_chrs[i].flags28 &= ~2;
    }
    for (i = 0; i < 10; i++)
        dword_7A2BA0[i] = 0;
    dword_74C36C = sub_6A850(dword_79094C);
    memset(dword_74C368, 0, relationBytes(MAX_CHRS));
    memset(dword_7A2B20, 0, sizeof(dword_7A2B20));
    sub_162080();
    if (byte_7DE455 == 10)
        sub_25F6A0();
    else
        sub_2B0A80();
}

static __inline float square(float x)
{
    return x * x;
}

static __inline void targetAdd(int *list, int *count, int player, int index)
{
    if (sub_12FA0(player, index))
        list[(*count)++] = player;
}

/* does the character see its target? change: it may go over to another player, or to the friend, who is nearer (guess)
   NONMATCHING: registers: chr is in ebx, the friend in ebp and count only on the stack in the original; ours has chr in ebp, count in esi, the target's index in ebx and the friend only on the stack. Constants and calls compared. Differential test: INCOMPLETE with seeds 1, 77 and 5303 (12 to 18% of the code run), none differs */
int sub_15E120(Chr *chr, int change)
{
    Chr *target;

    if (g_gameFlags & 0x40000000)
        return 0;
    if (!chr->target)
        return 0;
    if (chr->target == chr->prop)
        return 1;
    if (chr->target->kind == 8 && (target = chr->target->chr) != 0) {
        Chr *friend = sub_277FE0();
        if (!chr->def->findTarget && change && byte_7DE455 == 10 && !(friend && chr->index == friend->index)
            && (target->index < g_numPlayers || (friend && target->index == friend->index))) {
            if (g_numPlayers > 1 || friend) {
                Prop *prop;
                Chr  *list;
                int   first, index, i, count, best, found;
                int   near[2];
                float distance;

                prop = chr->prop;
                index = chr->index;
                first = target->index;
                distance = DIST_SQ(prop->pos, target->prop->pos);
                count = 0;
                best = first;
                found = sub_12FA0(first, index);
                for (i = 0, list = g_chrs; i < g_numPlayers; i++, list++) {
                    int player;
                    if (count >= 2)
                        break;
                    player = list->index;
                    if (player != first)
                        targetAdd(near, &count, player, index);
                }
                if (friend && count < 2) {
                    int player = friend->index;
                    targetAdd(near, &count, player, index);
                }
                for (i = 0; i < count; i++) {
                    Chr  *other = &g_chrs[near[i]];
                    float d = DIST_SQ(prop->pos, other->prop->pos);
                    Vec3 *at = &other->prop->pos;
                    int   better = 0;
                    if (other->index < g_numPlayers) {
                        if (distance * 1.1f > d && (sub_161630(prop, at, 0.0f) || other->unkB4C < 0.2f || other->unkB44 < 0.3f))
                            better = 1;
                    } else {
                        if (distance * 0.9f > d && sub_161630(prop, at, 0.0f))
                            better = 1;
                    }
                    if (!found || better) {
                        distance = d;
                        best = other->index;
                        found = 1;
                    }
                }
                if (best != target->index)
                    chr->target = g_chrs[best].prop;
                return found;
            }
        } else {
            return sub_12FA0(target->index, chr->index);
        }
    }
    return chr->unkADC;
}

/* does it notice its target? 1 it sees it, 2 it heard a noise, 3 it is close, 0 no (guess) */
int sub_15FE00(Prop *prop, int change)
{
    Chr  *chr = prop->chr;
    float scale = 1.0f;
    float minDot = chr->unk9BC;

    if (!chr->target) {
        int seen = sub_15E120(chr, change);
        if (!chr->target || !seen)
            return 0;
    }
    if (chr->def->flags & 0x200)
        return 0;
    if ((chr->def->flags58 & 1) && sub_15E120(chr, 0))
        return 1;
    if (sub_15E120(chr, change)) {
        int   ahead;
        Prop *target = chr->target;
        if (target->kind == 8) {
            Chr *other = target->chr;
            scale = other->turnSpeed * (1.0f / 30.0f) + 1.0f;
            minDot -= other->turnSpeed * (1.0f / 30.0f);
            if (minDot < 0.0f)
                minDot = 0.0f;
        }
        if (chr->unkAF4 < 8.0f)
            minDot = 0.0f;
        ahead = sub_161730(prop, &target->pos, minDot);
        if ((chr->flags10 & 0x1000000) && (chr->state == 2 || chr->state == 5) && ahead) {
            if (square(scale * 22.0f) > chr->unkAF4)
                return 1;
        }
        if ((!(chr->def->flags58 & 0x100) || !(absf(chr->target->pos.y - prop->pos.y) > 0.7f))
            && (chr->unk094 == 18 || square(scale * 18.0f) > chr->unkAF4) && ahead)
            return 1;
    }
    if (chr->noiseTick == dword_7DE318 - dword_4E7944)
        return 2;
    if (square(scale * 2.0f) > chr->unkAF4 && sub_15E120(chr, change))
        return 3;
    return 0;
}


/* how far a character has to turn: chr->unkAE0 to its target, chr->unkAE4 to where it goes; the second is done, as far as its speed allows */
void sub_15CD00(Prop *prop)
{
    Chr  *chr = prop->chr;
    float turn = 0.0f, most = 0.0f;
    float x, z;                 /* a way; later x is its heading */
    float diff;
    __int64 anim;

    while (prop->heading < 0.0f)
        prop->heading += 360.0f;
    if (chr->target) {
        float heading;

        x = chr->target->pos.x - prop->pos.x;
        z = chr->target->pos.z - prop->pos.z;
        if (CHR_FLAGS(chr) & 0x800)
            heading = (float)atan2(-x, -z) * 57.2957764f;
        else
            heading = (float)atan2(x, z) * 57.2957764f;
        if (heading < 0.0f)
            heading += 360.0f;
        diff = heading - prop->heading;
        while (diff <= -180.0f)
            diff += 360.0f;
        while (diff > 180.0f)
            diff -= 360.0f;
    } else {
        diff = -999.0f;
    }
    chr->unkAE0 = diff;
    if ((chr->flags28 & 0x800) || (chr->flags24 & 0x40))
        return;
    if ((chr->flags10 & 0x1000000) && !(chr->flags28 & 0x800000)
        && (prop->obj->blend != 0.0f || !(ANIM_FLAGS(prop) & 0x2000)))
        return;
    anim = ANIM_FLAGS(prop);
    if ((anim & 0x4000) || (prop->obj->blend > 0.0f && (g_animFlags[g_animIndex[prop->obj->slot[1].anim]] & 0x4000)))
        return;
    if ((anim & 0x1C00) && !(prop->obj->slot[0].flags & 4))
        return;
    if (prop->obj->blend > 0.0f && (g_animFlags[g_animIndex[prop->obj->slot[1].anim]] & 0x1C00) && !(prop->obj->slot[1].flags & 4))
        return;
    if (anim & 0x20)
        return;
    x = chr->unk030.x - prop->pos.x;
    z = chr->unk030.z - prop->pos.z;
    if (sub_17510(chr, 0x8000000)) {
        chr->unkAE4 = chr->unkAE0 = mathAngleDiffDeg(prop->heading, chr->unk67C->heading);
    } else if (z * z + x * x >= 0.01f) {
        if (chr->flags24 & 0x10)
            x = (float)atan2(-x, -z) * 57.2957764f;
        else
            x = (float)atan2(x, z) * 57.2957764f;
        if (x < 0.0f)
            x += 360.0f;
        chr->unkAE4 = mathAngleDiffDeg(prop->heading, x);
    } else {
        chr->unkAE4 = 0.0f;
    }
    if (chr->flags24 & 0x35) {
        float speed = chr->unkB2C;

        turn = chr->unkAE4;
        if ((g_gameFlags & 0x800) && !(dword_7DE45C & 0x2000000) && sub_C6140() && sub_C6140()->unk218 != 27)
            speed *= dword_7DE4A4;
        if (turn > 0.0f)
            most = dword_4E794C * speed;
        else
            most = 0.0f - dword_4E794C * speed;
    }
    if (sub_17510(chr, 0x1000000)) {
        switch (chr->state) {
        case 2:
        case 6:
            break;
        default:
            most *= 0.4f;
            break;
        }
    }
    if (sub_174E0(chr, 0x40))
        most *= 2.0f;
    if (chr->flags2C & 1)
        most *= 1.5f;
    if (absf(turn) >= absf(most))
        prop->unk0C4 += most;
    else
        prop->unk0C4 += turn;
    if (prop->unk0C4 > 360.0f)
        prop->unk0C4 -= 360.0f;
    if (prop->unk0C4 < 0.0f)
        prop->unk0C4 += 360.0f;
}
