/* 0x2603B0 - 0x26CB2F, scripts of characters. One file with the former area26.c, area26b.c and the functions to 0x26C9A0 of chr27.c: their addresses alternate,
   and 0x267CA0 takes its argument in eax from 0x26C5E0 */
#include <math.h>
#include "chrscript.h"
#include "model.h"
#include "random.h"
#include "cpu.h"
#include "effects.h"
#include "weapons.h"
#include "rooms.h"
#include "hits.h"
#include "../d/projectile.h"
#include "actors.h"
#include "game.h"
#include "level.h"
#include "maths.h"
#include "physics.h"
#include "j.h"
#include "curves.h"
#include "paths.h"
#include "spawn.h"
#include "chrcalls.h"
#include "scenes.h"
#include "sound.h"
#include "animcalls.h"
#include "propcalls.h"
#include "drawcalls.h"
#include "worldcalls.h"
#include "gamecalls.h"
#include "angles.h"



#define SQ(x) ((x) * (x))

extern int dword_7A36C4;

static __forceinline __int64 chrFlags(Chr *chr)
{
    return byte_7DE455 == 10 ? chr->flags10 : chr->flags18;
}

static __forceinline void askState(Chr *chr, int state)
{
    if (chr->state != state)
        chr->nextState = state;
}

static __forceinline void soundAt(int id, Vec3 *pos)
{
    SoundRequest s;
    sub_45390(&s);
    s.hasPos = 1;
    s.id = id;
    s.pos.x = pos->x;
    s.pos.y = pos->y;
    s.pos.z = pos->z;
    sub_45820(&s);
}

/* is one of the players within a distance */
static __forceinline int playerNear(Prop *prop, float range)
{
    int i;
    for (i = 0; i < g_numPlayers; i++) {
        Prop *p = g_players[i].prop;
        if (SQ(prop->pos.x - p->pos.x) + SQ(prop->pos.y - p->pos.y) + SQ(prop->pos.z - p->pos.z) < range * range)
            return 1;
    }
    return 0;
}

static __forceinline Chr *hitBy(Damage *hit)
{
    Chr *chr = 0;
    if (hit && hit->weapon && hit->weapon->kind == 8)
        chr = hit->weapon->chr;
    return chr;
}

static __forceinline void soundRange(int id, Vec3 *pos, float range)
{
    SoundRequest s;
    sub_45390(&s);
    s.range = range;
    s.hasPos = 1;
    s.id = id;
    s.pos.x = pos->x;
    s.pos.y = pos->y;
    s.pos.z = pos->z;
    sub_45820(&s);
}

extern short word_7E1BB6;
extern int dword_5201F8[4], dword_520208[4];        /* animations by size of the weapon: a guess */
extern Vec3 dword_520218[3];

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

static __inline float absFloat(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

static __forceinline void playIfNot(Prop *prop, int anim, float blend, float speed)
{
    if (!modelIsPlaying(prop, anim))
        sub_5F460(prop, anim, blend, speed);
}

/* the point a character looks at: a guess */
static __forceinline void scriptLookAt(Chr *chr, Prop *at)
{
    chr->unk030.x = at->pos.x;
    chr->unk030.y = at->pos.y;
    chr->unk030.z = at->pos.z;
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

static __forceinline float animLength(int anim)
{
    AnimHeader *header = g_animHeaders[g_animIndex[anim]];
    return header ? header->numFrames : 0.0f;
}

/* play one animation once, then the other one in a loop: a guess */
static __forceinline void playTwo(Prop *prop, Chr *chr, int first, int loop)
{
    if (!modelIsPlaying(prop, first) && !modelIsPlaying(prop, loop))
        sub_5F460(prop, first, 0.333f, 1.0f);
    else if (sub_59DB0(prop, loop))
        sub_5F460(prop, first, 0.0f, 1.0f);
    else if (sub_59DD0(prop->obj)) {
        sub_5F460(prop, loop, 0.0f, 1.0f);
        chr->flags2C |= 0x400;
    }
}

/* place beside the submarine */
#define RIDE(prop, sub, i) { \
    (prop)->pos.x = (sub)->pos.x + dword_520218[i].x; \
    (prop)->pos.y = (sub)->pos.y + dword_520218[i].y; \
    (prop)->pos.z = (sub)->pos.z + dword_520218[i].z; \
}

/* the prop with that id, or 0; then the id is cleared */
static __forceinline Prop *propGet(unsigned int *id)
{
    if (*id) {
        Prop *p = &g_props[*id >> 22];
        if (p->id == *id)
            return p;
        *id = 0;
    }
    return 0;
}

void sub_2603B0(Prop *p, int event)
{
    switch (event) {
    case 1:
        if (!dword_7A2B80 && dword_7A36C4) {
            sub_D82F0(p->chr, 1);
            dword_7A36C4 = 0;
        }
    }
}

/* go to the prop at Chr 0xAE8 and use it */
void sub_2603F0(Prop *prop)
{
    Chr *chr = prop->chr;
    int *goal;
    scriptUpdate(chr);
    goal = FIELD(Prop *, chr, 0xAE8)->data;
    chr->unkAD0 = chr->turnLimit * 0.2f;
    sub_5C1C0(prop->obj, 1, 0.4f);
    switch (chr->state) {
    case 0:
        if (chr->def->flags & 8)
            scriptSetState(chr, 2);
        else
            scriptSetState(chr, 1);
        playIfNot(prop, 42, 0.3f, 1.0f);
        break;
    case 1:
        if (sub_15B240(prop))
            scriptSetState(chr, 2);
        break;
    case 2:
        if (sub_15D500(prop, goal[1])) {
            float dx, dz;
            chr->unkB30 = 0.0f;
            scriptLookAt(chr, FIELD(Prop *, chr, 0xAE8));
            dx = prop->pos.x - chr->unk030.x;
            dz = prop->pos.z - chr->unk030.z;
            if (dx * dx + dz * dz < 0.6f) {
                playIfNot(prop, 37, 0.3f, 1.0f);
                scriptSetState(chr, 3);
            } else
                playIfNot(prop, 42, 0.25f, 1.0f);
        } else
            playIfNot(prop, 42, 0.3f, 1.0f);
        break;
    case 3:
        scriptLookAt(chr, FIELD(Prop *, chr, 0xAE8));
        if (!modelIsPlaying(prop, 119))
            sub_5F460(prop, 119, 0.333f, 1.0f);
        else if (sub_59DD0(prop->obj)) {
            sub_B88D0(FIELD(Prop *, chr, 0xAE8), prop);
            scriptSetState(chr, 4);
        }
        break;
    case 4:
        scriptLookAt(chr, chr->target);
        if (absFloat(F32(chr, 0xAE0)) < 5.0f)
            sub_17570(chr, 8);
        break;
    }
    sub_15D470(prop);
}

/* handler of a character that fades in when it is hit(?).
   NONMATCHING: the original finishes the random number before it prepares the sound, ours after. difftest INCOMPLETE (seeds 1 and 5303 SAME, seed 77 executes only 24%) */
/* lo up to hi, the ends half as likely as the others */
static __forceinline int randomNear(int lo, int hi)
{
    float f = randomFloat();
    int value = lo + (unsigned int)(f * (hi - lo) + 0.5f);
    return value;
}

/* one of its six cries (guess) */
static __forceinline void cry(Vec3 *pos)
{
    soundAt(randomNear(5104, 5109), pos);
}

int sub_260760(Prop *prop, int event)
{
    Chr *chr = prop->chr;
    int result = 0;
    switch (event) {
    case 2:
        sub_11F710(&chr->fx);
        break;
    case 6:
        chr->fx.flags |= 0x10;
        chr->fx.fadeState = 1;
        chr->fx.unk028 = 1.5f;
        chr->fx.fadeTime = 0.0f;
        result = -1;
        cry(&prop->pos);
        break;
    }
    return result;
}

/* it bites one way or the other (guess) */
static void sub_260860(Chr *chr)
{
    if (randomFloat() > 0.5f)
        sub_5F460(chr->prop, 1411, 0.0f, 1.3f);
    else
        sub_5F460(chr->prop, 1412, 0.0f, 1.3f);
    cry(&chr->prop->pos);
}

/* is its target within 22, or within 8 for one with the flag 0x80000 */
static __forceinline int targetNear(Chr *chr)
{
    return chr->unkAF4 < 484.0f || ((chr->def->flags & 0x80000) && chr->unkAF4 < 64.0f);
}

/* the script of the types of sub_D6EC0. States: 0 looks for a target, 1 waits, 2 stands up on its hind legs (guess), 3 runs, 4 rests, 5 attacks, 6 calls */
void sub_260940(Prop *prop)
{
    Chr *chr = prop->chr;
    int next;
    scriptUpdate(chr);
    chr->unk030.x = prop->pos.x;
    chr->unk030.y = prop->pos.y;
    chr->unk030.z = prop->pos.z;
    chr->flags28 |= 0x4000;
    sub_11F670(&chr->fx, 4.0f, 0.25f);
    switch (chr->state) {
    case 0:
        if (dword_79094C == 100) {
            sub_DAAE0(chr);
            chr->unk094 = 64;
            sub_1BA220(chr, off_4F9BAC[dword_4FA128[64].weapons[1]].ammo, 10000);
        }
        sub_158DB0(prop, 1);
        chr->target = sub_15A540(prop, g_players[0].prop, 0);
        if (chr->target) {
            if (!targetNear(chr)) {
                sub_5F460(prop, 1418, 0.0f, 1.3f);
                sub_161430(prop, &chr->campPos);
                scriptSetState(chr, 3);
            } else {
                scriptWait(chr, 0.25f);
                scriptSetState(chr, 1);
                sub_5F460(prop, 1409, 0.33f, 1.3f);
            }
        }
        break;
    case 1:
        sub_158DB0(prop, 0);
        if (!modelIsPlaying(prop, 1409) && !modelIsPlaying(prop, 1410)) {
            sub_5F460(prop, 1409, 0.0f, 1.3f);
        } else if (sub_59DB0(prop, 1409) || sub_59DB0(prop, 1410)) {
            if (chr->unkB30 > chr->unk9E0 || chr->unkAF4 > 484.0f) {
                next = (unsigned int)(randomFloat() * 5.0f + 0.5f);
                if (chr->unkAF4 < 16.0f)
                    next = 6;
                if ((chr->def->flags & 0x80000) && next > 3)
                    next = 3;
                switch (next) {
                case 0:
                case 1:
                case 2:
                    if (randomFloat() > 0.5f)
                        sub_5F460(prop, 1422, 0.0f, 1.3f);
                    else
                        sub_5F460(prop, 1425, 0.0f, 1.3f);
                    scriptSetState(chr, 4);
                    chr->unkB30 = randomFloat();
                    break;
                case 3:
                    sub_5F460(prop, 1413, 0.0f, 1.3f);
                    scriptSetState(chr, 6);
                    break;
                case 4:
                    sub_5F460(prop, 1418, 0.0f, 1.3f);
                    sub_161430(prop, &chr->campPos);
                    scriptSetState(chr, 3);
                    break;
                case 5:
                    sub_5F460(prop, 1414, 0.0f, 1.3f);
                    scriptSetState(chr, 2);
                    break;
                case 6:
                    sub_260860(chr);
                    scriptSetState(chr, 5);
                    break;
                }
            } else if (modelIsPlaying(prop, 1410) || randomFloat() > 0.3f) {
                sub_5F460(prop, 1409, 0.0f, 1.3f);
            } else {
                sub_5F460(prop, 1410, 0.0f, 1.3f);
            }
        }
        break;
    case 2:
        sub_158DB0(prop, 0);
        if (!modelIsPlaying(prop, 1414) && !modelIsPlaying(prop, 1419) && !modelIsPlaying(prop, 1407)
            && !modelIsPlaying(prop, 1406) && !modelIsPlaying(prop, 1417) && !modelIsPlaying(prop, 1408)) {
            sub_5F460(prop, 1414, 0.0f, 1.3f);
        } else if (sub_59DB0(prop, 1414)) {
            sub_5F460(prop, 1406, 0.0f, 1.3f);
        } else if (sub_59DB0(prop, 1408)) {
            scriptWait(chr, 0.25f);
            scriptSetState(chr, 1);
            sub_5F460(prop, 1409, 0.0f, 1.3f);
        } else if (sub_59DB0(prop, 1417)) {
            scriptSetState(chr, 3);
            sub_161430(prop, &chr->campPos);
            sub_5F460(prop, 1415, 0.0f, 1.3f);
        } else if (sub_59DB0(prop, 1406) || sub_59DB0(prop, 1407)) {
            next = (unsigned int)(randomFloat() * 7.0f + 0.5f);
            if (chr->unkAF4 < 484.0f)
                next = 0;
            switch (next) {
            case 0:
                sub_5F460(prop, 1408, 0.0f, 1.3f);
                break;
            case 1:
                sub_5F460(prop, 1417, 0.0f, 1.3f);
                break;
            case 2:
            case 3:
            case 4:
                sub_5F460(prop, 1406, 0.0f, 1.3f);
                break;
            default:
                sub_5F460(prop, 1407, 0.0f, 1.3f);
                break;
            }
        }
        break;
    case 3:
        if (chr->unkAF4 < 64.0f) {
            chr->campPos.x = chr->target->pos.x;
            chr->campPos.y = chr->target->pos.y;
            chr->campPos.z = chr->target->pos.z;
        } else if (sub_59DD0(prop->obj)
                   || SQ(chr->campPos.x - prop->pos.x) + SQ(chr->campPos.y - prop->pos.y) + SQ(chr->campPos.z - prop->pos.z) < 9.0f) {
            if (chr->unkAF4 > 225.0f || randomFloat() > 0.7f)
                sub_161430(prop, &chr->campPos);
        }
        sub_159150(prop, &chr->campPos, 0);
        if ((modelIsPlaying(prop, 1418) || modelIsPlaying(prop, 1417) || modelIsPlaying(prop, 1415) || modelIsPlaying(prop, 1419) || modelIsPlaying(prop, 1416))
            && !sub_59DB0(prop, 1417) && !sub_59DB0(prop, 1418)) {
            if (sub_59DB0(prop, 1416)) {
                scriptWait(chr, 0.25f);
                scriptSetState(chr, 1);
                sub_5F460(prop, 1409, 0.0f, 1.3f);
            } else if (sub_59DB0(prop, 1419)) {
                scriptSetState(chr, 2);
                sub_5F460(prop, 1407, 0.0f, 1.3f);
            } else if (sub_59DB0(prop, 1415)) {
                if (chr->unkAF4 < 16.0f) {
                    sub_260860(chr);
                    scriptSetState(chr, 5);
                    return;
                }
                if (targetNear(chr))
                    sub_5F460(prop, 1416, 0.0f, 1.3f);
            }
        } else {
            sub_5F460(prop, 1415, 0.0f, 1.3f);
        }
        break;
    case 6:
        sub_158DB0(prop, 0);
        if (modelIsPlaying(prop, 1413) || modelIsPlaying(prop, 1404) || modelIsPlaying(prop, 1403)) {
            if (sub_59DB0(prop, 1413)) {
                chr->flags2C |= 0x400;
                chr->flags28 |= 2;
                sub_5F460(prop, 1404, 0.0f, 1.3f);
                sub_1BB5C0(prop, 0, 0, 0);
                sub_21910(3376, 2.5f, &prop->pos);
            } else if (sub_59DB0(prop, 1404)) {
                sub_5F460(prop, 1403, 0.0f, 1.3f);
            } else if (sub_59DB0(prop, 1403)) {
                scriptWait(chr, 0.25f);
                scriptSetState(chr, 1);
                sub_5F460(prop, 1409, 0.0f, 1.3f);
            }
        } else {
            sub_5F460(prop, 1413, 0.0f, 1.3f);
        }
        break;
    case 5:
        if (!modelIsPlaying(prop, 1411) && !modelIsPlaying(prop, 1412)) {
            scriptWait(chr, 0.25f);
            scriptSetState(chr, 1);
            sub_5F460(prop, 1409, 0.33f, 1.3f);
        } else if (modelIsPlaying(prop, 1411) || modelIsPlaying(prop, 1412)) {
            if (sub_59DD0(prop->obj)) {
                scriptWait(chr, 0.25f);
                scriptSetState(chr, 1);
                sub_5F460(prop, 1409, 0.0f, 1.3f);
            } else {
                sub_160F80(prop, 1, 0);
            }
        }
        break;
    case 4:
        sub_158DB0(prop, 0);
        if (!modelIsPlaying(prop, 1422) && !modelIsPlaying(prop, 1420) && !modelIsPlaying(prop, 1421)
            && !modelIsPlaying(prop, 1425) && !modelIsPlaying(prop, 1423) && !modelIsPlaying(prop, 1424)) {
            if (randomFloat() > 0.5f)
                sub_5F460(prop, 1422, 0.0f, 1.3f);
            else
                sub_5F460(prop, 1425, 0.0f, 1.3f);
        } else if (sub_59DB0(prop, 1422)) {
            sub_5F460(prop, 1420, 0.0f, 1.0f);
        } else if (sub_59DB0(prop, 1425)) {
            sub_5F460(prop, 1423, 0.0f, 1.0f);
        } else if (sub_59DB0(prop, 1421) || sub_59DB0(prop, 1424)) {
            scriptSetState(chr, 6);
            sub_5F460(prop, 1413, 0.0f, 1.3f);
        } else if (!modelIsPlaying(prop, 1421) && !modelIsPlaying(prop, 1424) && chr->unkB30 > 1.0f) {
            if (modelIsPlaying(prop, 1420) || modelIsPlaying(prop, 1422))
                sub_5F460(prop, 1421, 0.0f, 1.3f);
            else
                sub_5F460(prop, 1424, 0.0f, 1.3f);
        }
        break;
    }
}

/* walk to a path node */
void sub_261750(Prop *prop)
{
    Chr *chr = prop->chr;
    scriptUpdate(chr);
    switch (chr->state) {
    case 0:
        SCRIPT_GO_TO(chr, sub_9CC40(chr->def->node));
        scriptSetState(chr, 1);
        break;
    case 1:
        if (sub_15D500(prop, chr->unk684))
            scriptSetState(chr, 2);
        if (chr->unk044 == 1) {
            if (!modelIsPlaying(prop, 275))
                sub_5F460(prop, 275, 0.33f, 1.0f);
        } else {
            if (!modelIsPlaying(prop, 38))
                sub_5F460(prop, 38, 0.333f, 1.0f);
        }
        break;
    case 2:
        if (!modelIsPlaying(prop, 37))
            sub_5F460(prop, 37, 0.33f, 1.0f);
        if (sub_15E120(chr, 0)) {
            sub_17570(chr, 8);
            return;
        }
        break;
    }
    if (!(prop->room & 0xFFFF)) {
        if (!chr->flagsAB8)
            chr->flagsAB8 = 8;
        sub_17570(chr, 0x4000000);
    }
}

void sub_261C70(Prop *p, int setup)
{
    Chr *c = p->chr;
    __int64 flags = byte_7DE455 == 10 ? c->flags10 : c->flags18;
    if (flags & 0x80000) {
        c->setup = setup;
        if (c->state != 1)
            c->nextState = 1;
    }
}

int sub_261CD0(Prop *prop, int event, int *arg)
{
    int result = 0;
    Chr *chr;
    switch (event) {
    case 1:
        chr = prop->chr;
        if (dword_74C36C->chrs[chr->setup].flags & 0x100000) {
            prop->pos.y = chr->floorHeight = sub_C3E60(&prop->pos, dword_53A3C8[chr->type48].unk1C, dword_53A3C8[chr->type48].unk24, 0, 0, 0);
            prop->roomNum = sub_C3C50(&prop->pos, 0.1f, 0.1f);
            chr->node = sub_9BCF0(&prop->pos, 0.0f);
            chr->setup++;
            if (chr->state != 1)
                chr->nextState = 1;
            result = -2;
        }
        break;
    case 1002:
        if (!(prop->chr->def->flags58 & 0x400))
            prop->flags |= 1;
        result = -2;
        break;
    case 1003:
        chr = prop->chr;
        if (chr->state != 100)
            chr->nextState = 100;
        chr->step = *arg;
        result = -2;
        break;
    }
    return result;
}


#define DIST_SQ(a, b) ((SQ((a)->pos.x - (b)->pos.x)) + (SQ((a)->pos.y - (b)->pos.y)) + (SQ((a)->pos.z - (b)->pos.z)))

static __forceinline int isHostile(int a, int b)
{
    return sub_15BD00(a, b)->hostile;
}

/* why the present step of the script is over, 0 when it is not */
int sub_261990(Prop *prop)
{
    Chr *chr = prop->chr;
    ChrSetup *s = &dword_74C36C->chrs[chr->setup];
    int i;
    Prop *p;
    if ((s->flags & 0x8000) && chr->unkB30 >= s->seconds)
        return 1;
    if ((s->flags & 0x2000) && !propGroupCount(s->nodes[3]))
        return 10;
    if (s->flags & 0x800) {
        if (sub_2273C0(s->unk28))
            return 8;
    } else if (s->flags & 0x1000) {
        if (sub_160E80(s->alarms))
            return 9;
    }
    if (s->flags & 0x20) {
        for (i = 0; i < g_numPlayers; i++) {
            Chr *other = g_players[i].prop->chr;
            if (isHostile(chr->index, other->index))
                return 2;
        }
    } else if (s->flags & 0x40) {
        if (sub_15FE00(prop, 0) == 1)
            return 2;
    } else if (s->flags & 0x80) {
        if (sub_15FE00(prop, 0))
            return 3;
    }
    if (s->flags & 0x400) {
        for (i = 0; i < g_numPlayers; i++) {
            p = g_players[i].prop;
            if (p->health > 0.0f && DIST_SQ(prop, p) < s->unk28 * s->unk28)
                return 6;
        }
    } else if (s->flags & 0x4000) {
        if (chr->target && chr->target->health > 0.0f && DIST_SQ(prop, chr->target) < s->unk28 * s->unk28)
            return 7;
    } else if (s->flags & 0x200) {
        Chr *friend = sub_277FE0();
        if (friend && friend->node == sub_9CC40(s->unk28))
            return 5;
    } else if (s->flags & 0x100) {
        for (i = 0; i < g_numPlayers; i++) {
            Chr *c;
            p = g_players[i].prop;
            c = p->chr;
            if (p->health > 0.0f && c->node == sub_9CC40(s->unk28))
                return 4;
        }
    }
    return 0;
}

/* the best node in up to four lists: away from the target, near the character, not where another one goes. -1 without one */
static int sub_261DE0(Prop *prop, ChrSetup *s)
{
    Chr *chr = prop->chr;
    int best = -1;
    int lists[4];
    float bestScore;
    int k;
    if (!chr->target)
        return best;
    k = 0;
    bestScore = -3.4028235e38f;
    lists[0] = s->nodes[0];
    lists[1] = s->nodes[1];
    lists[2] = s->nodes[2];
    lists[3] = s->nodes[3];
    do {
        int *nodes = 0;
        int n = sub_9C550(lists[k], &nodes);
        int i, j;
        for (i = 0; i < n; i++) {
            float others = 3.4028235e38f;
            float fromTarget, own, score;
            if (nodes[i] == chr->node)
                continue;
            fromTarget = SQ(chr->target->pos.x - pathGetNode(nodes[i])->pos.x) + SQ(chr->target->pos.z - pathGetNode(nodes[i])->pos.z);
            own = SQ(prop->pos.x - pathGetNode(nodes[i])->pos.x) + SQ(prop->pos.z - pathGetNode(nodes[i])->pos.z);
            for (j = 0; j < dword_74C37C; j++) {
                Chr *c = dword_7A3580[j];
                if (chr != c && chr->target != c->prop && !(c->flags24 & 8) && c->unk684 >= 0) {
                    float dist = SQ(pathGetNode(nodes[i])->pos.x - pathGetNode(c->unk684)->pos.x) + SQ(pathGetNode(nodes[i])->pos.z - pathGetNode(c->unk684)->pos.z);
                    if (dist < others)
                        others = dist;
                }
            }
            if (others == 3.4028235e38f)
                others = 0.0f;
            if (own > 400.0f)
                own = own * own;
            if (fromTarget < 100.0f)
                fromTarget = fromTarget * fromTarget;
            score = fromTarget - own * 0.5f + others;
            if (score > bestScore) {
                bestScore = score;
                best = nodes[i];
            }
        }
        k++;
    } while (lists[k] >= 0 && k < 4);
    return best;
}

/* the animations of a character that shoots from its place: 0 waiting, 5 shooting; by the kind of its weapon */
static void sub_2621A0(Prop *prop, int seen, ChrSetup *s)
{
    Chr *chr = prop->chr;
    int kind = 0;
    if (off_4F9BAC[chr->gun[1].weapon].unk0C & 1)
        kind = 1;
    else if (chr->unk094 == 14 || chr->unk094 == 53 || chr->unk094 == 15)
        kind = 2;
    if (seen || (s->flags & 0x80000)) {
        chr->aimed = 0.0f;
        seen = 1;
    } else {
        chr->aimed += (1.0f / dword_4E8CEC) * dword_4E794C;
        if (chr->aimed < 1.0f)
            seen = 1;
    }
    chr->flags28 &= ~2;
    if (modelIsPlaying(prop, sub_2AEFB0(kind, 5))) {
        if (seen)
            chr->flags28 |= 2;
        if (s->flags & 0x80000) {
            chr->flags2C |= 0x400;
            chr->flags28 |= 2;
        }
    }
    if (!modelIsPlaying(prop, sub_2AEFB0(kind, 0)) && !modelIsPlaying(prop, sub_2AEFB0(kind, 5))) {
        sub_5F460(prop, sub_2AEFB0(kind, 0), 0.33f, 1.0f);
        chr->unkB30 = 0.0f;
        return;
    }
    if (kind == 1 && chr->step > 0 && chr->unkB34 > chr->campTime && seen && modelIsPlaying(prop, sub_2AEFB0(kind, 5))) {
        sub_5F460(prop, sub_2AEFB0(kind, 5), 0.0f, 1.0f);
        chr->unkB34 = 0.0f;
        chr->campTime = randomFloat() * 0.3f + 0.2f;
        chr->step--;
        return;
    }
    if (!sub_59DD0(prop->obj))
        return;
    if (!modelIsPlaying(prop, sub_2AEFB0(kind, 5)) && seen && sub_59D50(prop) * 1.5f > chr->stateTime) {
        sub_5F460(prop, sub_2AEFB0(kind, 5), 0.0f, 1.0f);
        chr->unkB34 = 0.0f;
        chr->campTime = randomFloat() * 0.3f + 0.2f;
        chr->step = kind == 0 ? 0 : kind == 1 ? 8 : 2;
        return;
    }
    if (modelIsPlaying(prop, sub_2AEFB0(kind, 5)) && chr->step > 0 && seen) {
        sub_5F460(prop, sub_2AEFB0(kind, 5), 0.0f, 1.0f);
        chr->unkB34 = 0.0f;
        chr->campTime = randomFloat() * 0.3f + 0.2f;
        chr->step--;
        return;
    }
    if (!modelIsPlaying(prop, sub_2AEFB0(kind, 0))) {
        sub_5F460(prop, sub_2AEFB0(kind, 0), 0.0f, 1.0f);
        chr->unkB30 = 0.0f;
        return;
    }
    if (modelIsPlaying(prop, sub_2AEFB0(kind, 0)) && (kind == 0 ? 0.5f : 1.0f) > chr->unkB30) {
        sub_5F460(prop, sub_2AEFB0(kind, 0), 0.0f, 1.0f);
        return;
    }
    if (seen) {
        sub_5F460(prop, sub_2AEFB0(kind, 5), 0.0f, 1.0f);
        chr->step = kind == 0 ? 0 : kind == 1 ? 8 : 2;
        if (kind == 1) {
            chr->unkB34 = 0.0f;
            chr->campTime = randomFloat() * 0.3f + 0.2f;
        }
    }
}

/* let a character say something, when a player is near enough to hear it: a guess */
int sub_2625A0(Prop *prop, int line, int show, float range)
{
    Chr *chr = prop->chr;
    int id = sub_461C0(line);
    int i;
    SoundRequest s;
    if (range > 0.0f && !playerNear(prop, range))
        return 0;
    if (show && sub_64CD0())
        for (i = 0; i < g_numPlayers; i++)
            sub_148A40(i, 9, line, 0.0f);
    if (id < 0)
        return 0;
    if (chr->unkE8C >= 0)
        sub_1642C0(prop);
    sub_45390(&s);
        s.hasPos = 1;
    s.flags |= 0xA0;
    s.id = id; s.range = range;
    s.volume = 1.5f;
    s.pos.x = prop->pos.x; s.pos.y = prop->pos.y; s.pos.z = prop->pos.z;
    chr->unkE8C = sub_45820(&s);
    return 1;
}

/* follow the steps of the character's record */
void sub_262720(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = scriptUpdate(chr);
    ChrDef *def = chr->def;
    RouteStep *steps = dword_74C36C->patrolRoutes[def->patrolRoute].steps;
    int kind = steps[chr->step].kind;
    if (def->flags & 0x20000) {
        Prop *p = propGet(&chr->unk090);
        if (p) {
            chr->target = p;
            sub_17570(chr, 8);
            return;
        }
    }
    switch (chr->state) {
    case 0:
        chr->step = 0;
        scriptSetState(chr, 1);
        break;
    case 1:
        switch (kind) {
        case 18:
            scriptSetState(chr, 4);
            break;
        case 11:
            sub_15DDA0(prop);
            break;
        case 8:
            scriptSetState(chr, 2);
            break;
        case 1:
            SCRIPT_GO_TO(chr, sub_9CC40(steps[chr->step].arg));
            chr->step++;
            scriptSetState(chr, 3);
            break;
        }
        break;
    case 2:
        if (!sub_59F90(prop, 8)) {
            if (!modelIsPlaying(prop, steps[chr->step].arg)) {
                sub_5F460(prop, steps[chr->step].arg, 0.33f, 1.0f);
                break;
            }
            if (!sub_59DD0(prop->obj))
                break;
        }
        chr->step++;
        scriptSetState(chr, 1);
        break;
    case 3:
        if (sub_15D500(prop, chr->unk684)) {
            scriptSetState(chr, 1);
            break;
        }
        sub_15B1B0(prop, 1);
        sub_1594E0(prop);
        sub_15CD00(prop);
        if (chr->target && sub_161730(prop, &chr->target->pos, chr->unk9BC)) {
            if (seen) {
                chr->flags28 &= ~0x40000;
                chr->flags28 |= 2;
            }
        } else {
            chr->flags28 &= ~2;
            chr->flags28 |= 0x40000;
        }
        if (chr->flags28 & 1) {
            scriptPutAside(chr);
            sub_17570(chr, 32);
        }
        break;
    case 4:
        if (chr->flagsAC0 & 1) {
            sub_DAAE0(chr);
            sub_15B1B0(prop, 8);
            sub_5F460(prop, chr->def->target, 0.0f, 1.0f);
        }
        sub_17570(chr, chr->flagsAC0);
        break;
    }
}

/* play one animation to its end */
void sub_262B20(Prop *prop)
{
    Chr *chr = prop->chr;
    scriptUpdate(chr);
    if ((chr->flags2C & 0x80000000) || !chr->scriptAnim) {
        sub_15DDA0(prop);
        return;
    }
    if (chr->type48 == 36)
        prop->pos.y = 23.0f;
    if (!modelIsPlaying(prop, chr->scriptAnim)) {
        sub_15B1B0(prop, 8);
        sub_5BC20(prop, chr->scriptAnim, 0.0f, 1.0f, 1.0f);
    } else if (sub_59DB0(prop, chr->scriptAnim))
        sub_15DDA0(prop);
}

void sub_262C20(Prop *prop)
{
    Chr *chr = prop->chr;
    scriptUpdate(chr);
    if (!modelIsPlaying(prop, chr->def->anim4C))
        sub_5F460(prop, chr->def->anim4C, 0.3f, 1.0f);
    else if (modelIsPlaying(prop, chr->def->anim4C) && animStateNearEnd(prop->obj, 0.33f))
        scriptRelease(chr);
}

/* ride on the submarine and its crane */
void sub_262D40(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = scriptUpdate(chr);
    Prop *sub = propFindByName('SUBM');
    char *crane = propFindByName('CCRA')->data;
    int second = 0;
    if (prop == propFindByName('TUR2'))
        second = 1;
    switch (chr->state) {
    case 0:
        RIDE(prop, sub, second);
        scriptSetState(chr, 2);
        return;
    case 1:
        prop->obj->slot[0].unk34 = 0.5f;
        if (sub_59DD0(prop->obj))
            scriptSetState(chr, 2);
        RIDE(prop, sub, second);
        break;
    case 2:
        if (crane[second + 0x34]) {
            playIfNot(prop, 2856, 0.33f, 1.0f);
            chr->flags28 &= ~0x60000;
            sub_5C1C0(prop->obj, 1, 0.4f);
        } else {
            if (!modelIsPlaying(prop, 37))
                sub_5F460(prop, 37, 0.0f, 0.0f);
            else
                prop->obj->slot[0].unk34 = 0.0f;
            lowerWeapon(prop, chr);
        }
        RIDE(prop, sub, second);
        sub_158DB0(prop, 0);
        if (seen)
            chr->flags28 |= 2;
        if (S32(crane, 0) == 3 && FIELD(Prop *, crane, 0x38) == prop)
            scriptSetState(chr, 3);
        return;
    case 3:
        playIfNot(prop, 2854, 0.3f, 2.0f);
        prop->pos.x = F32(crane, 0x10) + dword_520218[2].x;
        prop->pos.y = F32(crane, 0x14) + dword_520218[2].y;
        prop->pos.z = F32(crane, 0x18) + dword_520218[2].z;
        prop->heading = prop->unk0C4 = F32(crane, 0x40);
        if (!FIELD(Prop *, crane, 0x38)) {
            chr->unkB30 = 0.0f;
            scriptSetState(chr, 4);
        }
        break;
    case 4:
        playIfNot(prop, 2857, 0.0f, 1.0f);
        prop->pos.y -= 0.1f * dword_4E794C;
        if (prop->pos.y < -32.0f)
            sub_15DDA0(prop);
        break;
    }
}

static __forceinline float clampf(float x, float lo, float hi)
{
    return MAX(lo, MIN(hi, x));
}

/* turn what hangs on the cable, from the height of its joint down: called for the prop of sub_263260. A guess */
void sub_263150(Prop *prop)
{
    Mtx second, first;
    Vec3 centre, axis;
    int i;
    axis.x = 0.0f;
    axis.y = 0.0f;
    axis.z = 1.0f;
    centre.x = 0.0f;
    centre.y = F32(prop->def->unk20, 8);
    centre.z = 0.0f;
    sub_1536E0(&first, unk_78F000.angleZ, &axis, &centre);
    axis.z = 0.0f;
    axis.x = 1.0f;
    sub_1536E0(&second, unk_78F000.angleX, &axis, &centre);
    matMul(&first, &first, &second);
    sub_5CEF0(prop);
    for (i = 0; i < prop->obj->model->numMatrices; i++) {
        float *m = &prop->obj->mtx[i * 16];
        if (centre.y > m[13])
            matMul(m, m, &first);
    }
}

/* hangs below the prop of unk_78F000 and swings: a guess */
void sub_263260(Prop *prop)
{
    Chr *chr = prop->chr;
    Vec3 offset;
    scriptUpdate(chr);
    switch (chr->state) {
    case 0:
        if (unk_78F000.prop && word_7E1BB6 >= 0) {
            offset.x = 0.0f;
            offset.y = -1.2f;
            offset.z = 0.0f;
            sub_5F460(prop, 3067, 0.0f, 1.0f);
            prop->pos.x = unk_78F000.pos.x;
            prop->pos.y = unk_78F000.pos.y;
            prop->pos.z = unk_78F000.pos.z;
            matRotateVec(unk_78F000.prop->matrix, &offset);
            prop->pos.x += offset.x;
            prop->pos.y += offset.y;
            prop->pos.z += offset.z;
            sub_9FBE0(prop);
            prop->heading = prop->unk0C4 = unk_78F000.prop->heading;
            prop->unk0C0 = unk_78F000.prop->unk0C0;
            prop->unk0C8 = unk_78F000.prop->unk0C8;
            unk_78F000.angleX = 0.0f;
            unk_78F000.angleZ = 0.0f;
            scriptSetState(chr, 1);
            sub_A5CE0(prop, 2, sub_263150);
            scriptSetState(chr, 1);
        }
        break;
    case 1:
        if (unk_78F000.prop) {
            offset.x = 0.0f;
            offset.y = -1.2f;
            offset.z = 0.0f;
            prop->pos.x = unk_78F000.pos.x;
            prop->pos.y = unk_78F000.pos.y;
            prop->pos.z = unk_78F000.pos.z;
            matRotateVec(unk_78F000.prop->matrix, &offset);
            prop->pos.x += offset.x;
            prop->pos.y += offset.y;
            prop->pos.z += offset.z;
            prop->rooms[0] = 0;
            prop->roomNum = 0;
            prop->flags &= ~0x40020000;
            sub_9FBE0(prop);
            if (!prop->roomNum)
                prop->roomNum = prop->rooms[0] = 213;
            prop->heading = prop->unk0C4 = unk_78F000.prop->heading;
            prop->unk0C0 = unk_78F000.prop->unk0C0;
            prop->unk0C8 = unk_78F000.prop->unk0C8;
            unk_78F000.speedX -= (((0.0f - prop->unk0C0) * 0.017453292f + unk_78F000.angleX) * (1.0f / dword_4E8CEC)) * dword_4E794C * 10.0f;
            unk_78F000.speedZ -= (((0.0f - prop->unk0C8) * 0.017453292f + unk_78F000.angleZ) * (1.0f / dword_4E8CEC)) * dword_4E794C * 10.0f;
            unk_78F000.speedX = (float)pow(0.98f, dword_4E794C) * unk_78F000.speedX;
            unk_78F000.speedZ = (float)pow(0.98f, dword_4E794C) * unk_78F000.speedZ;
            unk_78F000.angleX += (1.0f / dword_4E8CEC) * unk_78F000.speedX * dword_4E794C;
            unk_78F000.angleX = clampf(unk_78F000.angleX, -0.5235988f, 0.5235988f);
            unk_78F000.angleZ += (1.0f / dword_4E8CEC) * unk_78F000.speedZ * dword_4E794C;
            unk_78F000.angleZ = clampf(unk_78F000.angleZ, -0.5235988f, 0.5235988f);
            sub_A5CE0(prop, 2, sub_263150);
        }
        break;
    }
    sub_15AF30(prop);
}

void sub_263710(Prop *prop)
{
    Chr *chr = prop->chr;
    scriptUpdate(chr);
    switch (chr->state) {
    case 0:
        if (!modelIsPlaying(prop, 3059))
            sub_5BC20(prop, 3059, 0.0f, 1.0f, 1.0f);
        if (prop->health <= 0.0f) {
            sub_5BC20(prop, chr->scriptAnim, 0.0f, 1.0f, 1.0f);
            scriptSetState(chr, 1);
        }
        chr->flags28 &= ~0x60000;
        sub_5C1C0(prop->obj, 1, 0.4f);
        break;
    case 1:
        if (sub_59DB0(prop, chr->scriptAnim))
            sub_15DDA0(prop);
        break;
    }
}

/* carried along by the animation that sub_2113E0 chooses, until it gets up */
void sub_263870(Prop *prop)
{
    Chr *chr = prop->chr;
    scriptUpdate(chr);
    switch (chr->state) {
    case 0:
        prop->roomNum = 6;
        sub_5F460(prop, 524, 0.0f, 1.0f);
        sub_5BA00(prop->obj);
        sub_58670(prop->obj, 1.0f);
        prop->pos.x = prop->unk0A8.x;
        prop->pos.y = prop->unk0A8.y;
        prop->pos.z = prop->unk0A8.z;
        prop->health = 0.01f;
        chr->flags2C |= 0x40000000;
        scriptSetState(chr, 1);
        break;
    case 1: {
        float frame;
        int anim;
        Vec3 angles, move, other;
        int again = 0;
        int next;
        sub_2113E0(&prop->pos, &move, &angles, &other, &anim, &frame);
        next = 524;
        if (frame != 3.4028235e38f) {
            prop->unk0C0 = angles.x;
            prop->unk0C4 = prop->heading = angles.y + 180.0f;
            prop->unk0C8 = angles.z;
            prop->unk032 = 2;
            prop->pos.x += move.x;
            prop->pos.y += move.y;
            prop->pos.z += move.z;
            if (anim != 524) {
                if ((anim == 528 || anim == 527) ? frame < animLength(anim) * 0.25f : frame < animLength(anim) * 0.5f) {
                    next = anim;
                    if (!modelIsPlaying(prop, anim))
                        again = 1;
                }
            }
        }
        if (!modelIsPlaying(prop, 524)) {
            prop->unk0C0 = 0.0f;
            prop->unk0C8 = 0.0f;
        }
        if ((modelIsPlaying(prop, 528) || modelIsPlaying(prop, 527)) && animSlotIsFinished(prop->obj))
            scriptSetState(chr, 2);
        else if (animSlotIsFinished(prop->obj) || again) {
            sub_5F460(prop, next, 1.0f / dword_4E8CEC, 1.0f);
            sub_5BA00(prop->obj);
            sub_58670(prop->obj, 1.0f);
        }
        break;
    }
    case 2:
        if (!modelIsPlaying(prop, 529)) {
            sub_5F460(prop, 529, 1.0f / dword_4E8CEC, 1.0f);
            chr->flags2C &= ~0x40000000;
            prop->health = prop->maxHealth;
            prop->pos.y = chr->floorHeight = chr->unkB70 = sub_C3E60(&prop->pos, dword_53A3C8[chr->type48].unk1C, dword_53A3C8[chr->type48].unk24, 0, 0, 0);
        } else if (animSlotIsFinished(prop->obj))
            sub_17570(chr, 4);
        break;
    }
}

int sub_263C80(Prop *p, int event)
{
    int result = 0;
    switch (event) {
    case 1:
        result = -1;
        break;
    case 2:
        if (p->obj->slot[0].anim == 1598)
            result = -1;
        break;
    case 4:
        if (p->obj->slot[0].anim == 1601 && animSlotGetProgress(p->obj) < 0.5f) {
            sub_5F460(p, 1599, 0.33f, 1.0f);
            result = -1;
        }
        break;
    }
    return result;
}

void sub_263D00(Prop *prop)
{
    Chr *chr = prop->chr;
    scriptUpdate(chr);
    switch (chr->state) {
    case 0:
        if (chr->type48 != 67)
            sub_5F460(prop, 37, 0.33f, 1.0f);
        else
            sub_5F460(prop, 2035, 0.33f, 1.0f);
        sub_15F0D0(prop);
        break;
    case 1:
        if (F32(prop, 0x2DC) <= 0.0f)
            scriptSetState(chr, 2);
        sub_15F0D0(prop);
        break;
    case 2:
        sub_17570(chr, chr->flagsAB8);
        sub_15F0D0(prop);
        break;
    }
}

void sub_263E20(Prop *prop)
{
    scriptUpdate(prop->chr);
    if (!modelIsPlaying(prop, 37) && prop->modelNum != 1514)
        sub_5F460(prop, 37, 0.0f, 1.0f);
}

void sub_264740(Prop *p)
{
    Chr *c = p->chr;
    if (c->state >= 0 && (c->state <= 2 || c->state == 4)) {
        if (c->state != 3)
            c->nextState = 3;
    }
}

void sub_2648C0(Prop *prop)
{
    Chr *chr = prop->chr;
    int anim;
    scriptUpdate(chr);
    anim = -1;
    if (chr->state == 0) {
        AnimFrame f;
        if (chr->def && chr->def->anim94 != -1)
            anim = chr->def->anim94;
        sub_59320(g_animHeaders[g_animIndex[anim]], 0, 0, &f, chr->size);
        F32(prop->obj, 0xF4) = f.pos.y;
        if (!modelIsPlaying(prop, anim))
            sub_5F460(prop, anim, 0.0f, 0.0f);
        sub_15B1B0(prop, 1);
        prop->flags &= ~0x40;
    }
}

void matInvTransformPoint(void *matrix, Vec3 *v);
void sub_20FA50(Prop *prop, int);

static __forceinline float floatAbs(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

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

void sub_2649D0(Prop *p)
{
    Chr *c = p->chr;
    if (!(c->flags10 & 0x1000000000000) && c->state != 4) {
        c->nextState = 4;
        c->unk9E0 = 1.0f;
    }
}

/* event handler: a hit makes it fall over to one of two sides, or back */
int sub_265460(Prop *prop, int event, Damage *hit)
{
    Chr *chr = prop->chr;
    int result = 0;
    switch (event) {
    case 1:
        if (hit) {
            if (hit->unk24 == 25) {
                sub_5F460(prop, 1892, 0.0f, 1.0f);
                askState(chr, 3);
            } else if (hit->type != 21) {
                ObjInst *obj = prop->obj;
                float matrix[16];
                Vec3 at, dir;
                sub_A14B0((Mtx *)matrix, prop, 1, 0);
                at.x = hit->position->x;
                at.y = hit->position->y;
                at.z = hit->position->z;
                matInvTransformPoint(matrix, &at);
                if (!modelIsPlaying(prop, 1891) && !modelIsPlaying(prop, 1890) && !modelIsPlaying(prop, 1892)) {
#define PART_Z(part) obj->mtx[obj->bones->part * 16 + 14]
                    float d = PART_Z(head) - PART_Z(unk34[6]);
                    if (floatAbs(at.z - PART_Z(unk34[6])) < floatAbs(d) * 0.333f)
                        sub_5F460(prop, 1891, 0.33f, 1.0f);
                    else if (floatAbs(at.z - PART_Z(head)) < floatAbs(d) * 0.333f)
                        sub_5F460(prop, 1890, 0.33f, 1.0f);
                    else
                        sub_5F460(prop, 1892, 0.0f, 1.0f);
#undef PART_Z
                }
                dir.x = ((sub_153BD0() * 2.0f) - 1.0f) * 0.2f;
                dir.y = 1.0f;
                dir.z = ((sub_153BD0() * 2.0f) - 1.0f) * 0.2f;
                normalize(&dir);
                if (randomFloat() > 0.75f)
                    sub_217B0((syncRand() & 3) + 1597, hit->position);
                sub_345B60(0, 0, 0, hit->position, &dir);
            }
        }
        result = -1;
        break;
    case 4: {
        Vec3 at, up;
        at.x = prop->centre.x + prop->pos.x;
        at.y = prop->centre.y + prop->pos.y;
        at.z = prop->centre.z + prop->pos.z;
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        sub_EFBD0(44, 23, &at, &up, prop, prop, 0.0f, 1);
        chr->flags2C |= 0x100000;
        result = -1;
        break;
    }
    case 1007:
        if (dword_79094C == 22)
            sub_20FA50(prop, (int)hit);
        break;
    }
    return result;
}

void sub_265820(Prop *prop)
{
    Chr *chr = prop->chr;
    scriptUpdate(chr);
    switch (chr->state) {
    case 0:
        if (sub_5F460(prop, 1603, 0.333f, 1.0f) == 1)
            scriptSetState(chr, 1);
        break;
    case 1:
        if (sub_59DB0(prop, 1603))
            sub_17570(chr, chr->flagsAB8);
        else if (!modelIsPlaying(prop, 1603))
            scriptSetState(chr, 0);
        break;
    }
}

/* is it in the game and sees its target */
static __forceinline int inView(Chr *chr, int seen)
{
    if (chrIsGone(chr))
        return 0;
    return seen;
}

/* the time of its next shot */
#define NEXT_SHOT(chr) ((chr)->unk9E0 = (chr)->unkB30 + (randomFloat() * 5.0f) + 5.0f)

/* script: 1 comes nearer, 2 shoots, 3 blows itself up beside the player(?), 4 grows and bursts */
void sub_264A10(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = scriptUpdate(chr);
    if (!chr->target) {
        chr->target = sub_15A540(prop, g_players[0].prop, 0);
        if (!chr->target)
            chr->target = g_players[0].prop;
    }
    switch (chr->state) {
    case 0:
        chr->target = sub_15A540(prop, g_players[0].prop, 0);
        sub_15B1B0(prop, 1);
        chr->flags28 |= 0x4000000;
        sub_11F670(&chr->fx, 0.5f, 4.0f);
        if (chr->def->flags & 0x100000) {
            sub_2649D0(prop);
            return;
        }
        sub_5F460(prop, 1899, 0.33f, 1.0f);
        scriptSetState(chr, 1);
        NEXT_SHOT(chr);
        return;
    case 1:
        if (!modelIsPlaying(prop, 1899)) {
            sub_15B1B0(prop, 1);
            sub_5F460(prop, 1899, 0.33f, 1.0f);
        }
        if (!inView(chr, seen)) {
            SCRIPT_GO_TO(chr, chr->target->chr->node);
            sub_15D500(prop, chr->unk684);
        } else {
            sub_15D470(prop);
            scriptLookAt(chr, chr->target);
        }
        if (seen) {
            if (chr->unkAF4 < 9.0f) {
                if (chr->target->kind == 8 && chr->target->chr && chr->target->chr->index < g_numPlayers) {
                    sub_2649D0(prop);
                    return;
                }
                scriptSetState(chr, 3);
                return;
            }
            if (chr->unkB30 > chr->unk9E0) {
                sub_5F460(prop, 1900, 0.33f, 1.0f);
                scriptSetState(chr, 2);
                sub_15B1B0(prop, 4);
            }
        }
        sub_15CD00(prop);
        break;
    case 2:
        if (!modelIsPlaying(prop, 1900)) {
            sub_5F460(prop, 1900, 0.33f, 1.0f);
        } else if (sub_59D70(prop, 1900) && sub_61570(prop, 0x200)) {
            Vec3 pos, dir;
            pos.x = prop->pos.x;
            pos.y = prop->pos.y + 1.0f;
            pos.z = prop->pos.z;
            dir.x = chr->target->pos.x - pos.x;
            dir.y = chr->target->pos.y - pos.y;
            dir.z = chr->target->pos.z - pos.z;
            sub_21910(3376, 2.5f, &pos);
            sub_EA9C0(48, &pos, &dir, 4.0f, 0, chr, 2, 0, prop->roomNum, 0, 2, 0.0f);
        } else if (sub_59D70(prop, 1900) && animStateNearEnd(prop->obj, 0.33f)) {
            sub_15B1B0(prop, 1);
            sub_5F460(prop, 1899, 0.33f, 1.0f);
            scriptSetState(chr, 1);
            NEXT_SHOT(chr);
        }
        sub_158DB0(prop, 0);
        break;
    case 3:
        if (!modelIsPlaying(prop, 1903))
            sub_5F460(prop, 1903, 0.33f, 1.0f);
        if (chr->unkAF4 > 9.0f) {
            scriptSetState(chr, 1);
            NEXT_SHOT(chr);
            break;
        }
        sub_160F80(prop, 0, 0);
        sub_158DB0(prop, 0);
        break;
    case 4: {
        float matrix[16];
        float pitch;
        int i;
        sub_153600(matrix, 1.0f, chr->unk9E0, chr->unk9E0);
        for (i = 0; i < prop->obj->model->numMatrices; i++)
            sub_153650(&prop->obj->mtx[i * 16], matrix);
        chr->unk9E0 += dword_4E794C * dword_7DE4A4 * 0.015f;
        pitch = chr->unk9E0 * 0.33333334f + 0.5f;
        sub_468A0(&prop->sound22C, &prop->pos, 1584, pitch - 0.25f, 30.0f, 1.0f, 0);
        if (prop->sound22C >= 0)
            sub_454B0(prop->sound22C, pitch);
        if (!modelIsPlaying(prop, 1901))
            sub_5F460(prop, 1901, 0.33f, 1.0f);
        else if (sub_59D70(prop, 1901) && animSlotGetProgress(prop->obj) > 0.5f) {
            Vec3 pos, dir;
            pos.x = prop->centre.x + prop->pos.x;
            pos.y = prop->centre.y + prop->pos.y;
            pos.z = prop->centre.z + prop->pos.z;
            dir.x = 0.0f;
            dir.y = 1.0f;
            dir.z = 0.0f;
            sub_EFBD0(44, 23, &pos, &dir, prop, prop, 0.0f, 1);
            sub_27E980(prop);
            return;
        }
        sub_158DB0(prop, 0);
        break;
    }
    }
}

void sub_2651A0(Prop *prop)
{
    Chr *chr = prop->chr;
    scriptUpdate(chr);
    switch (chr->state) {
    case 0:
        sub_15B1B0(prop, 4);
        sub_5F460(prop, 1893, 0.33f, 1.0f);
        scriptSetState(chr, 1);
        chr->unk9E0 = chr->unkB30 + (randomFloat() * 1.5f) + 1.5f;
        break;
    case 1:
        if (chr->unkB30 > chr->unk9E0) {
            scriptSetState(chr, 2);
            sub_5F460(prop, 1894, 0.33f, 1.0f);
            return;
        }
        if (modelIsPlaying(prop, 1893))
            return;
        if (!sub_59DD0(prop->obj))
            return;
        sub_5F460(prop, 1893, 0.33f, 1.0f);
        return;
    case 2:
        if (sub_59DD0(prop->obj)) {
            scriptSetState(chr, 1);
            chr->unk9E0 = chr->unkB30 + (randomFloat() * 1.5f) + 1.5f;
            sub_5F460(prop, 1893, 0.33f, 1.0f);
        }
        break;
    case 3:
        if (sub_59DD0(prop->obj)) {
            Vec3 pos, dir;
            pos.x = prop->centre.x + prop->pos.x;
            pos.y = prop->centre.y + prop->pos.y;
            pos.z = prop->centre.z + prop->pos.z;
            dir.x = 0.0f;
            dir.y = 1.0f;
            dir.z = 0.0f;
            sub_EFBD0(44, 23, &pos, &dir, prop, prop, 0.0f, 1);
            sub_27E980(prop);
        }
        break;
    }
}

/* keep near the target, or walk to it when it is far */
void sub_265960(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = scriptUpdate(chr);
    int node;
    scriptLookAt(chr, chr->target);
    node = chr->target->chr->node;
    if (node != chr->unk684)
        SCRIPT_GO_TO(chr, node);
    switch (chr->state) {
    case 0:
        chr->target = sub_15A540(prop, g_players[0].prop, 0);
        if (chr->unkAF4 < 100.0f)
            scriptSetState(chr, 2);
        else
            scriptSetState(chr, 1);
        break;
    case 1:
        playTwo(prop, chr, 1790, 1789);
        if (chr->unkAF4 < 100.0f)
            scriptSetState(chr, 2);
        sub_15CD00(prop);
        break;
    case 2:
        playTwo(prop, chr, 1579, 1580);
        if (chr->unkAF4 > 100.0f * 1.2f)
            scriptSetState(chr, 1);
        sub_158DB0(prop, 0);
        break;
    }
    sub_15D470(prop);
    if (chr->flags28 & 1) {
        sub_17570(chr, 16);
        return;
    }
    if (!seen) {
        if (chr->unkB30 > 1.0f)
            sub_17570(chr, 16);
    } else
        chr->unkB30 = 0.0f;
}

/* what it does while it waits; 12 bytes */
typedef struct IdleAnim {
    int   anim;                 /* 0x00 */
    float seconds;              /* 0x04 */
    int   whole;                /* 0x08 it ends with the animation, not after the seconds */
} IdleAnim;
ASSERT_SIZE(IdleAnim, 12);
extern IdleAnim dword_520240[6];

/* five characters that each go to a place of their own, turn to it, and pass the time there */
void sub_265CC0(Prop *prop)
{
    Chr *chr = prop->chr;
    int node;
    int anim;

    scriptUpdate(chr);
    node = -1;
    switch (chr->state) {
    case 0:
        chr->nextState = 1;
        break;
    case 1:                                                 /* it stands and turns */
        playIfNot(prop, 364, 0.0f, 1.0f);
        switch (chr->index) {
        case 1:
            node = sub_9CC40(1003);
            break;
        case 2:
            node = sub_9CC40(1183);
            break;
        case 3:
            node = sub_9CC40(1180);
            break;
        case 4:
            node = sub_9CC40(1149);
            break;
        case 5:
            node = sub_9CC40(1150);
            break;
        }
        if (chr->node != node)
            sub_DA280(chr, node, 1);
        SCRIPT_GO_TO(chr, sub_9CC40(1001));
        if (chr->unkACC)
            sub_159300(prop, chr->unkACC->heading, 0);
        else
            sub_159300(prop, chr->unk67C->heading, 0);
        break;
    case 2:                                                 /* it walks to its place */
        anim = 42;
        switch (chr->index) {
        case 1:
            SCRIPT_GO_TO(chr, sub_9CC40(1003));
            anim = 369;
            break;
        case 2:
            SCRIPT_GO_TO(chr, sub_9CC40(1183));
            anim = 42;
            break;
        case 3:
            SCRIPT_GO_TO(chr, sub_9CC40(1180));
            anim = 275;
            break;
        case 4:
            SCRIPT_GO_TO(chr, sub_9CC40(1149));
            anim = 1727;
            break;
        case 5:
            SCRIPT_GO_TO(chr, sub_9CC40(1150));
            anim = 42;
            break;
        }
        if (sub_15D500(prop, chr->unk684)) {
            askState(chr, 1);
        } else {
            playIfNot(prop, anim, 0.33f, 1.0f);
            sub_15F0D0(prop);
            sub_15CD00(prop);
        }
        break;
    case 3:                                                 /* the same, then it passes the time */
        anim = 42;
        if (sub_15D500(prop, chr->unk684)) {
            int which = randomNear(0, 5);

            askState(chr, 4);
            prop->state = which;
            sub_5F460(prop, dword_520240[which].anim, 0.33f, 1.0f);
        } else {
            switch (chr->index) {
            case 1:
                anim = 369;
                break;
            case 3:
                anim = 275;
                break;
            case 4:
                anim = 1727;
                break;
            case 2:
            case 5:
                anim = 42;
                break;
            }
        }
        playIfNot(prop, anim, 0.33f, 1.0f);
        sub_15F0D0(prop);
        sub_15CD00(prop);
        break;
    case 4:
        if (dword_520240[prop->state].whole) {
            if (sub_59DD0(prop->obj)) {
                askState(chr, 2);
                break;
            }
        } else if (chr->stateTime >= dword_520240[prop->state].seconds) {
            chr->nextState = 2;
            break;
        }
        if (!modelIsPlaying(prop, dword_520240[prop->state].anim))
            sub_5F460(prop, dword_520240[prop->state].anim, 0.33f, 1.0f);
        break;
    }
}

/* heading change needed to face a point */
float sub_2661F0(Vec3 *from, Vec3 *to, float heading)
{
    Vec3 d;
    float yaw;
    d.x = to->x - from->x;
    d.y = 0;
    d.z = to->z - from->z;
    sub_153CD0(&d, 0, &yaw);
    return mathWrapDiff(heading, yaw, -180.0f, 180.0f);
}

static __inline float absf(float x)
{
    int i = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&i;
}

/* moves a prop part of the way towards a node */
void sub_266250(Prop *p, PathNode *node, float amount)
{
    float dx = p->pos.x - node->pos.x;
    float dz = p->pos.z - node->pos.z;
    if (!(absf(dx) <= 0.01f) || !(absf(dz) <= 0.01f)) {
        p->pos.x -= dx * amount;
        p->pos.z -= dz * amount;
    }
}

/* fight the target from a distance: a guess */
void sub_266620(Prop *prop)
{
    Chr *chr = prop->chr;
    Prop *at;
    int i;
    scriptUpdate(chr);
    at = chr->target;
    if (!at || chrIsGone(chr))
        at = chr->prop;
    scriptLookAt(chr, at);
    sub_15B1B0(prop, 4);
    if (sub_161FD0(prop)) {
        chr->unk9AC = 0;
        chr->unk9A8 = 0;
        sub_17570(chr, chr->flagsAB8);
        return;
    }
    if (chr->flags28 & 0x200) {
        int next;
        if (chr->target && chr->target->kind == 8) {
            int node = chr->target->chr->node;
            SCRIPT_GO_TO(chr, node);
        }
        sub_160B00(0);
        chr->unk9AC = 0;
        chr->unk9A8 = 0;
        next = sub_1596F0(prop, &chr->node, 0);
        sub_160B00(1);
        if (next > -2) {
            sub_17570(chr, chr->flagsAB8);
            return;
        }
        sub_15B580(prop);
        if (sub_15E120(chr, 1) && chr->unkB4C > 0.3f)
            chr->flags28 |= 2;
        return;
    }
    switch (chr->state) {
    case 0:
        scriptSetState(chr, 3);
        chr->unk9E0 = randomFloat() * 2.0f + 0.5f;
        chr->unkB30 = 0.0f;
        chr->node = sub_9BCF0(&prop->pos, 0.0f);
        break;
    case 1:
        if (absFloat(chr->unkAE0) < 5.0f) {
            if (sub_15E120(chr, 0))
                scriptSetState(chr, 4);
            else
                scriptSetState(chr, 2);
        }
        if (chr->index == dword_74C388 && !sub_15E120(chr, 0))
            scriptSetState(chr, 2);
        return;
    case 2:
        if (byte_7DE455 == 1 || byte_7DE455 == 2) {
            for (i = 0; i < 6; i++) {
                Prop *p = dword_7A2BE0[i].prop;
                if (p && p->pickup->flags == 1 && p->pickup->team != chr->team && (p->flags & 1)) {
                    sub_17570(chr, 16);
                    return;
                }
            }
        }
        at = sub_15D870(prop);
        if (at)
            chr->target = at;
        if (chr->target) {
            int node;
            scriptSetState(chr, 1);
            node = chr->target->chr->node;
            SCRIPT_GO_TO(chr, node);
            if (sub_1596F0(prop, &chr->node, 0) >= 0)
                sub_17570(chr, 8);
        }
        break;
    case 3:
        if (chr->target && sub_15E120(chr, 1)) {
            if (chr->unkB30 > chr->unk9E0) {
                chr->flags28 |= 2;
                scriptSetState(chr, 4);
            }
        } else
            scriptSetState(chr, 2);
        break;
    case 4:
        if (!(chr->flags28 & 2)) {
            scriptSetState(chr, 3);
            chr->unk9E0 = randomFloat() * 0.5f + 0.2f;
            chr->unkB30 = 0.0f;
        }
        break;
    }
}

/* walk to the path node of the character's record */
void sub_266B10(Prop *prop)
{
    Chr *chr = prop->chr;
    scriptUpdate(chr);
    switch (chr->state) {
    case 0:
        if (!modelIsPlaying(prop, 38))
            sub_5F460(prop, 38, 0.33f, 1.0f);
        chr->unkAD0 = chr->unkB14;
        sub_15B1B0(prop, 1);
        if (chr->unk684 >= 0)
            scriptSetState(chr, 1);
        else if (chr->def->unk50) {
            SCRIPT_GO_TO(chr, sub_9CC40(chr->def->unk50));
            scriptSetState(chr, 1);
        } else
            scriptSetState(chr, 2);
        break;
    case 1:
        if (sub_15D500(prop, chr->unk684)) {
            scriptSetState(chr, 2);
            sub_15B1B0(prop, 4);
        }
        if (chr->unkB30 > 2.5f && (chr->flags28 & 1)) {
            chr->flagsAB8 = 0x800;
            sub_17570(chr, 32);
            return;
        }
        if (sub_59DD0(prop->obj) && !modelIsPlaying(prop, 38))
            sub_5F460(prop, 38, 0.33f, 1.0f);
        break;
    case 2:
        if (!modelIsPlaying(prop, 37) && sub_59DD0(prop->obj))
            sub_5F460(prop, 37, 0.33f, 1.0f);
        break;
    }
    if (chr->unkB3C > 10.0f)
        sub_15DDA0(prop);
}

/* the walk of a character on its way to a target. The original reads the weapon (Chr.unk094) in front of the last test and drops it:
   two branches with the same animation. What it is compared with is lost, 54 is a guess */
static __forceinline void playWalk(Prop *prop, Chr *chr)
{
    if (chr->unk044 == 1)
        sub_2836D0(prop);
    else if (sub_D6DD0(chr->type48))
        sub_283ED0(prop);
    else if (chr->type48 == 81)
        playIfNot(prop, 1790, 0.33f, 1.0f);
    else if (off_4F9BAC[chr->gun[1].weapon].unk0C & 1)
        playIfNot(prop, 2772, 0.33f, 1.0f);
    else if (chr->unk094 == 54)
        playIfNot(prop, 2771, 0.33f, 1.0f);
    else
        playIfNot(prop, 2771, 0.33f, 1.0f);
}

/* order 8: go to where the target was seen last, and attack it when it comes in sight */
void sub_266DD0(Prop *prop)
{
    Chr *chr = prop->chr;
    int node, seen;
    scriptUpdate(chr);
    node = sub_15A270(prop);
    if (chr->unk044 == 1) {
        seen = sub_15E120(chr, 1);
        if (seen) {
            if (chr->unkB34 < 0.75f)
                seen = 0;
        } else
            chr->unkB34 = 0.0f;
    } else
        seen = sub_15E120(chr, 1);
    if (!chr->target) {
        sub_17570(chr, 0x10);
        return;
    }
    if (sub_D6DD0(chr->unk04A) && (chr->def->flags58 & 0x800000)) {
        sub_17570(chr, 4);
        return;
    }
    if (node != chr->unk684)
        SCRIPT_GO_TO(chr, node);
    if (chr->index == dword_7A3500 && chr->def->findTarget) {
        Prop *target = chr->def->findTarget(prop);
        if (target)
            chr->target = target;
    }
    switch (chr->state) {
    case 2:
        playWalk(prop, chr);
        sub_15CD00(prop);
        if (!sub_D6D00(chr->type48) && !sub_D6DD0(chr->type48) && chr->type48 != 81 && chr->gun[1].weapon != -1 && chr->unkAF4 > 100.0f
            && !dword_4ECA78[chr->gun[1].weapon].kind)
            sub_17570(chr, 0x2000000);
        else
            sub_17570(chr, 4);
        break;
    case 1:
        if (seen)
            scriptSetState(chr, 2);
        else if (sub_15D500(prop, chr->unk684)) {
            float range = chr->flags2C & 0x100 ? 0.1f : 0.45f;
            if (sub_D6D00(chr->unk04A) && chr->unkAF4 < 4.0f)
                sub_17570(chr, 4);
            if (chr->unk9B0 > range * range) {
                chr->unk030.x = chr->unk67C->pos.x;
                chr->unk030.y = chr->unk67C->pos.y;
                chr->unk030.z = chr->unk67C->pos.z;
            } else {
                if (chr->unk044 == 1)
                    sub_2836D0(prop);
                if (off_4F9BAC[chr->gun[1].weapon].unk0C & 1)
                    playIfNot(prop, 1547, 0.33f, 1.0f);
                else
                    playIfNot(prop, 1529, 0.33f, 1.0f);
                sub_158DB0(prop, 0);
                break;
            }
        }
        playWalk(prop, chr);
        sub_15CD00(prop);
        break;
    case 0:
        sub_15D500(prop, chr->unk684);
        if (chr->flags28 & 0x10000)
            sub_158DB0(prop, 0);
        else {
            playWalk(prop, chr);
            sub_15CD00(prop);
        }
        scriptSetState(chr, 1);
        break;
    }
    if (chr->unkB30 > 0.3f && (chr->flags28 & 1)) {
        chr->flagsAB8 = 4;
        sub_17570(chr, 32);
    }
}


static __inline float wrap180(float x)
{
    float n = (float)floor((x - -180.0f) * (1.0f / 360.0f));
    return x - n * 360.0f;
}

/* can a mounted gun turn to that angle */
static int sub_2662E0(Prop *gun, float angle)
{
    if (gun->unit->unk3C != 0.0f || gun->unit->unk40 != 0.0f) {
        float hi = wrap180(gun->unit->unk40 + gun->heading);
        float lo = wrap180(gun->unit->unk3C + gun->heading);
        if (absFloat(hi - lo) < 0.01f)
            return 1;
        if (lo > hi)
            return angle > lo || hi > angle;
        return angle > lo && hi > angle;
    }
    return 1;
}

/* is there a free gun near it that can turn to its target: go there */
int sub_2663D0(Prop *prop)
{
    Chr *chr = prop->chr;
    Prop *gun;
    if (chr->def->flags58 & 0x1000)
        return 0;
    gun = sub_2B3F80(prop);
    if (gun && chr->target) {
        Unit *unit = gun->unit;
        Vec3 pos;
        float dx, dz;
        sub_242E60(gun, &pos);
        dx = chr->target->pos.x - pos.x;
        dz = chr->target->pos.z - pos.z;
        if ((float)sqrt(dx * dx + dz * dz) > 4.0f) {
            float angle = sub_2661F0(&pos, &chr->target->pos, 0.0f);
            angle = mathWrap(angle, -180.0f, 180.0f);
            if (sub_2662E0(gun, angle)) {
                sub_17570(chr, 0x100);
                chr->unk9C0 = sub_9CCA0(unit->nodeId);
                return 1;
            }
        }
    }
    return 0;
}

/* attack the target from where it stands */
void sub_267450(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = scriptUpdate(chr);
    int set = 0;
    if (!chr->target) {
        chr->target = sub_15A540(prop, g_players[0].prop, 0);
        return;
    }
    if (sub_2663D0(prop) || sub_2A5C30(prop))
        return;
    if (chr->unkAF4 < 16.0f) {
        sub_17570(chr, 4);
        return;
    }
    if (seen && !chrIsGone(chr)) {
        sub_15D470(prop);
        scriptLookAt(chr, chr->target);
    } else
        sub_15D500(prop, sub_15A270(prop));
    if (off_4F9BAC[chr->gun[1].weapon].unk0C & 1)
        set = 1;
    else if (chr->unk094 == 14 || chr->unk094 == 53 || chr->unk094 == 15)
        set = 2;
    if (!modelIsPlaying(prop, dword_5201F8[set]) && !modelIsPlaying(prop, dword_520208[set]))
        sub_5F460(prop, dword_5201F8[set], 0.33f, 1.3f);
    else if (sub_59DB0(prop, dword_5201F8[set]) || sub_59DB0(prop, dword_520208[set])) {
        if (!(int)(randomFloat() + 0.5f))
            sub_5F460(prop, dword_5201F8[set], 0.0f, 1.3f);
        else
            sub_5F460(prop, dword_520208[set], 0.0f, 1.3f);
    }
    if (seen)
        chr->flags28 |= 2;
    if (!sub_59E00(prop, 8))
        chr->flags2C |= 0x400;
    else
        chr->flags2C &= ~0x400;
    if (chr->unkB30 > 0.3f && (chr->flags28 & 1))
        sub_17570(chr, 8);
    if (chr->index == dword_7A3500 && chr->def->findTarget) {
        Prop *target = chr->def->findTarget(prop);
        if (target)
            chr->target = target;
    }
}


static __forceinline void cross(Vec3 *out, Vec3 *a, Vec3 *b)
{
    out->x = a->y * b->z - a->z * b->y;
    out->y = a->z * b->x - a->x * b->z;
    out->z = a->x * b->y - a->y * b->x;
}

static __forceinline float length(float x, float y, float z)
{
    return (float)sqrt(x * x + y * y + z * z);
}

/* the first point of a part of its model */
#define MUZZLE(prop, part) (((RoomMesh *)(prop)->obj->model + ((part) - (prop)->obj->model->numParts))->points[0].pos)

/* the walker fires a grenade(?) from one of its two muzzles, towards its target */
void sub_264030(Prop *prop)
{
    Chr *chr = prop->chr;
    Vec3 from, dir, v;
    int room;
    if (!modelIsPlaying(prop, 2601) && !modelIsPlaying(prop, 2603))
        return;
    if (!sub_61570(prop, 1) && !sub_61570(prop, 2))
        return;
    if ((prop->room | prop->unk00C) & 0xFFFF) {
        int part;
        float dist;
        v.x = 1.0f;
        v.y = 0.0f;
        v.z = 0.0f;
        if (sub_61570(prop, 1)) {
            part = 3;
            from.x = MUZZLE(prop, 4).x;
            from.y = MUZZLE(prop, 4).y;
            from.z = MUZZLE(prop, 4).z;
        } else {
            part = 4;
            from.x = MUZZLE(prop, 3).x;
            from.y = MUZZLE(prop, 3).y;
            from.z = MUZZLE(prop, 3).z;
        }
        matTransformPoint(prop->obj->mtx + part * 16, &from);
        matRotateVec(prop->matrix, &from);
        from.x = prop->pos.x + from.x;
        from.y = prop->pos.y + from.y;
        from.z = prop->pos.z + from.z;
        matRotateVec(prop->obj->mtx + part * 16, &v);
        matRotateVec(prop->matrix, &v);
        normalize(&v);
        dist = (length(prop->pos.x - chr->target->chr->neckPos.x, prop->pos.y - chr->target->chr->neckPos.y, prop->pos.z - chr->target->chr->neckPos.z));
        dist = clampf(dist - 2.5f, 0.5f, 10.0f) + dist;
        v.x *= dist;
        v.y *= dist;
        v.z *= dist;
        v.x = prop->pos.x + v.x;
        v.y = prop->pos.y + v.y;
        v.z = prop->pos.z + v.z;
        v.y += 1.0f;
        dir.x = v.x - from.x;
        dir.y = v.y - from.y;
        dir.z = v.z - from.z;
        normalize(&dir);
        from.x += dir.x * 0.2f;
        from.y += dir.y * 0.2f;
        from.z += dir.z * 0.2f;
    } else {
        float m[16];
        sub_153440(m, (chr->unk9E0 + prop->heading) * 0.017453292f);
        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 1.0f;
        matRotateVec(m, &dir);
        from.x = prop->pos.x;
        from.y = prop->pos.y;
        from.z = prop->pos.z;
        from.y += 1.0f;
        normalize(&dir);
        from.x += dir.x * 0.3f;
        from.y += dir.y * 0.3f;
        from.z += dir.z * 0.3f;
    }
    v.x = from.x - prop->pos.x;
    v.y = from.y - prop->pos.y;
    v.z = from.z - prop->pos.z;
    room = sub_88430(&prop->pos, &v, prop->roomNum, 0, 0, 0, 0);
    soundAt(3243, &from);
    sub_DFEC0(0, 0, 1.0f, -1, &from, &dir, -1);
    sub_EA9C0(4, &from, &dir, 6.0f, prop, chr, 2, 0, room, 0x184, 2, 0.0f);
}

/* where it walks to, or what it looks at when it stands */
static void sub_263ED0(Prop *prop, RouteStep *steps)
{
    Chr *chr = prop->chr;
    if (chr->def->patrolRoute == -2)
        return;
    switch (steps[chr->step].kind) {
    case 0:
        sub_26DE30(prop, steps);
        break;
    case 1: {
        AnimFrame first, last;
        float dx, dz, step;
        sub_59320(g_animHeaders[g_animIndex[2596]], 0, 0, &first, chr->size);
        sub_59320(g_animHeaders[g_animIndex[2596]], 0, g_animHeaders[g_animIndex[2596]]->numKeys - 1, &last, chr->size);
        step = last.pos.z - first.pos.z;
        dz = prop->pos.z - g_pathNodes[chr->unk684].pos.z;
        dx = prop->pos.x - g_pathNodes[chr->unk684].pos.x;
        if (dx * dx + dz * dz < step * step) {
            chr->node = chr->unk684;
            sub_26DE30(prop, steps);
        } else
            sub_15D500(prop, chr->unk684);
        break;
    }
    default:
        if (modelIsPlaying(prop, 2597)) {
            chr->unk030.x = g_pathNodes[chr->unk684].pos.x;
            chr->unk030.y = g_pathNodes[chr->unk684].pos.y;
            chr->unk030.z = g_pathNodes[chr->unk684].pos.z;
        } else {
            chr->unk030.x = prop->pos.x;
            chr->unk030.y = prop->pos.y;
            chr->unk030.z = prop->pos.z;
        }
        break;
    }
}

/* turn the upper part towards an angle, one degree in each sixtieth of a second */
static void sub_264620(Prop *prop, float angle)
{
    Chr *chr = prop->chr;
    float tick = 1.0f / dword_4E8CEC;
    float step = tick * dword_4E794C * dword_7DE4A4 * 60.0f;
    float diff = angle - chr->unk9E0;
    while (diff <= -180.0f)
        diff += 360.0f;
    while (diff > 180.0f)
        diff -= 360.0f;
    if (diff < 0.0f - step)
        chr->unk9E0 = chr->unk9E0 - step;
    else if (diff > step)
        chr->unk9E0 = chr->unk9E0 + step;
    else
        chr->unk9E0 = angle;
}

/* the angle to its target, from where the upper part is now */
static float sub_2646E0(Prop *prop)
{
    Chr *chr = prop->chr;
    float yaw;
    sub_1528A0(prop->obj->mtx, 0, &yaw, 0);
    return ((float)atan2(chr->target->pos.x - prop->pos.x, chr->target->pos.z - prop->pos.z) - yaw) * 57.295776f - prop->heading;
}

/* its gun has cooled down(?) */
void sub_264720(Prop *prop)
{
    Chr *chr = prop->chr;
    if (chr->state == 3)
        chr->nextState = 1;
}

/* what it says now and then, by its state */
static void sub_264850(Prop *prop)
{
    Chr *chr = prop->chr;
    float pause;
    int line;
    switch (chr->state) {
    case 1:
        pause = 15.0f;
        line = 4278;
        break;
    case 2:
        pause = 10.0f;
        line = 4280;
        break;
    case 4:
        pause = 10.0f;
        line = 4281;
        break;
    default:
        return;
    }
    if (chr->unkB34 >= pause) {
        sub_2625A0(prop, line, 0, 20.0f);
        chr->unkB34 = 0.0f;
    }
}

int sub_267710(Chr *c)
{
    if (byte_7DE455 == 10)
        return 0;
    if (sub_27D510(c) && c->target && c->unkAF4 < 900.0f && sub_15E120(c, 0) && c->unkA90 < 1.0f)
        return 0;
    sub_17570(c, 0x40000);
    return 1;
}

/* choose a target and go on with the state that was put aside, or attack */
static void sub_267CA0(Prop *prop)
{
    Chr *chr = prop->chr;
    if (chr->flags2C & 4)
        return;
    if (chr->flags28 & 0x80) {
        sub_17570(chr, chr->flagsAB8);
        chr->flagsAB8 = 0;
        return;
    }
    if (chr->def->findTarget)
        chr->target = chr->def->findTarget(prop);
    if (!chr->target)
        chr->target = sub_15A540(prop, g_players[0].prop, 0);
    if (chr->flagsAB8 & 0x101160000) {
        sub_17570(chr, chr->flagsAB8);
        chr->flagsAB8 = 0;
    } else
        sub_17570(chr, 0x8000000);
}

#define RANDOM_ADD(range, from) ((syncRand() * 2.3283064e-10f) * (range) + (from))

/* the animation of a character that has nothing to do */
void sub_267D50(Prop *prop)
{
    Chr *chr = prop->chr;
    if (byte_7DE455 == 10) {
        if (chr->unk044 == 1) {
            if (!(chr->flags10 & 0x100000000) && !(chr->flagsAB8 & 0x100000000)) {
                if (!modelIsPlaying(prop, 274))
                    sub_5F460(prop, 274, 0.0f, RANDOM_ADD(0.4f, 1.0f));
            } else {
                if (!modelIsPlaying(prop, 283)) {
                    AnimFrame frame;
                    sub_59320(g_animHeaders[g_animIndex[283]], 0, 0, &frame, chr->size);
                    prop->obj->slot[0].prevPos.y = frame.pos.y;
                    sub_5F460(prop, 283, 0.0f, 0.0f);
                }
            }
        } else if (chr->def->anim48 != -1) {
            if (!modelIsPlaying(prop, chr->def->anim48)) {
                if (!sub_5F460(prop, chr->def->anim48, 0.3f, 1.0f))
                    sub_5F460(prop, 37, 0.3f, 1.0f);
            } else if (modelIsPlaying(prop, chr->def->anim48) || modelIsPlaying(prop, chr->def->anim4A)) {
                if (sub_59DD0(prop->obj)) {
                    if (chr->def->anim4A != -1) {
                        if (!(syncRand() & 1))
                            sub_5F460(prop, chr->def->anim48, 0.3f, 1.0f);
                        else
                            sub_5F460(prop, chr->def->anim4A, 0.3f, 1.0f);
                    } else
                        sub_5F460(prop, chr->def->anim48, 0.3f, 1.0f);
                }
            }
            prop->obj->slot[0].unk34 = 1.0f;
        } else if (!modelIsPlaying(prop, 37))
            sub_5F460(prop, 37, 0.0f, RANDOM_ADD(0.4f, 1.0f));
    } else {
        if (modelIsPlaying(prop, 37) && sub_59DD0(prop->obj))
            sub_5F460(prop, 37, 0.0f, RANDOM_ADD(0.4f, 0.8f));
    }
}

/* sets off alarms; kind 0: source is the Prop of a character, 1 a AlarmState, 2 something else with a mask and a node.
   Who waits for one of them comes to the node, who is there already attacks */
void sub_267FF0(int kind, void *source, int target)
{
    int mask = -1, self = -1, node = -1;
    int i, j;
    if (byte_7DE455 != 10 || (g_gameFlags & 0x40000000))
        return;
    switch (kind) {
    case 0: {
        Chr *chr = ((Prop *)source)->chr;
        if (chr->def->flags & 1)
            return;
        self = chr->index;
        mask = chr->unkBEC;
        node = target;
        sub_25FAF0(mask);
        break;
    }
    case 1: {
        AlarmState *slot = (AlarmState *)source;
        mask = slot->alarms;
        if (slot->prop && slot->prop->kind == 8)
            node = slot->prop->chr->node;
        else if (slot->prop)
            node = slot->prop->unk110;
        break;
    }
    case 2:
        mask = S32(source, 0xC);
        node = sub_9CC40(S32(source, 0x10));
        sub_25FAF0(mask);
        break;
    }
    for (i = 0; i < 20; i++) {
        if (mask & (1 << i)) {
            dword_7A2D80[i].active = 1;
            dword_7A2D80[i].triggered = 1;
            dword_7A2D80[i].time = 15.0f;
            for (j = 0; j < dword_7A2D80[i].count; j++) {
                Chr *c = dword_7A2D80[i].props[j]->chr;
                if (c->index == self)
                    continue;
                if ((c->flags10 & 0x1000000) && !(c->flags28 & 0x400)) {
                    if (!kind)
                        c->unkAC8 = node;
                    else if (c->target->kind == 8)
                        c->unkAC8 = c->target->chr->node;
                    else
                        c->unkAC8 = c->target->unk110;
                    c->flags28 |= 0x400;
                    if (c->unkBEC & ~mask) {
                        sub_160CF0(c->prop, c->unkBEC & ~mask);
                        c->unkBEC &= mask;
                    }
                } else if ((c->flags10 & 0x1000000) && (c->flags28 & 0x400) && !(c->def->flags & 8)) {
                    if (sub_15E120(c, 0)) {
                        if (c->def->flags & 0x4000)
                            sub_17570(c, 0x200);
                        else if (!sub_59E00(c->prop, 0x20))
                            sub_17570(c, 4);
                    } else if (!sub_59E00(c->prop, 0x20))
                        sub_17570(c, 8);
                } else if ((c->flags10 & 0x100000000) && sub_D6DD0(c->unk04A))
                    c->flags28 |= 0x400;
            }
        }
    }
}

void sub_26A500(Body *body)
{
    int i;
    for (i = g_numPlayers; i < dword_74C37C; i++) {
        Chr *chr = dword_7A3580[i];
        Prop *prop = chr->prop;
        Prop *hit = sub_1656B0(body->unk1E4);
        if (!(chrFlags(chr) & 0x27FE7FFC078B403) && !(chr->flags24 & 8) && chr->type48 != 81 && !sub_278040(chr)) {
            if (!(SQ(prop->pos.x - hit->pos.x) + SQ(prop->pos.y - hit->pos.y) + SQ(prop->pos.z - hit->pos.z) > 225.0f))
                sub_161630(prop, &hit->pos, 0.7f);
        }
    }
}

/* where a projectile that falls comes down at the height of a prop, how far from it that is, squared, and how far it would have to turn towards it */
static void sub_26A5F0(Prop *prop, Projectile *p, float *distSq, float *turn, Vec3 *place)
{
    float gravity = -27.0f;
    float speed, top, x, time;
    Vec3 at, way, from;
    if (!p || (!distSq && !turn))
        return;
    if (p->type == 12)
        gravity = p->unk1FC * 10.0f - 27.0f;
    top = 0.0f - (1.0f / gravity) * (p->way.y * dword_4E8CEC);
    speed = p->way.y * dword_4E8CEC;
    x = SQ(top) * gravity * 0.5f;
    x += speed * top;
    x += p->unk01C.y - prop->pos.y;
    x = x * (1.0f / gravity) * -2.0f;
    x = clampf(x, 0.0f, 3.4028235e38f);
    way.x = p->way.x;
    way.y = 0.0f;
    way.z = p->way.z;
    from.x = p->unk01C.x;
    from.y = p->unk01C.y;
    from.z = p->unk01C.z;
    time = (float)sqrt(x) + top;
    at.x = (dword_4E8CEC * time) * way.x + from.x;
    at.y = (dword_4E8CEC * time) * way.y + from.y;
    at.z = (dword_4E8CEC * time) * way.z + from.z;
    if (distSq)
        *distSq = SQ(prop->pos.x - at.x) + SQ(prop->pos.z - at.z);
    if (turn)
        *turn = sub_2661F0(&prop->pos, &at, prop->heading);
    if (place) {
        place->x = at.x;
        place->y = at.y;
        place->z = at.z;
    }
}

static __forceinline float dot(Vec3 *a, Vec3 *b)
{
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

/* 1 or -1, by the sign bit */
static __forceinline float signOf(float x)
{
    int bits = (*(int *)&x & 0x80000000) | 0x3F800000;
    return *(float *)&bits;
}

/* it jumps out of the way of a projectile: to the side it stands on when there is a node, else away from it or to the other side. 2 jumps, 5 gets up, 6 and 7 dead */
void sub_26A7A0(Prop *prop)
{
    Chr *chr = prop->chr;
    scriptUpdate(chr);
    switch (chr->state) {
    case 0:
        sub_5F460(prop, 1600, 0.33f, chr->index * 0.05f + 0.8f);
        chr->unkB30 = 0.0f;
        scriptSetState(chr, 1);
        break;
    case 1:
        if (!modelIsPlaying(prop, 1600))
            sub_5F460(prop, 1600, 0.33f, chr->index * 0.05f + 0.8f);
        else if (sub_59DB0(prop, 1600)) {
            int best = -1, found = 0, back = 0, other = 0;
            int list[20];
            Vec3 way, side, from, dir, goal;
            float which, turn;
            int i, n;
            sub_15D470(prop);
            {
                float distSq, landTurn;
                Vec3 place;
                sub_26A5F0(prop, chr->unkAEC, &distSq, &landTurn, &place);
            }
            way.x = chr->unkAEC->way.x;
            way.y = chr->unkAEC->way.y;
            way.z = chr->unkAEC->way.z;
            normalize(&way);
            side.x = 0.0f - way.z;
            side.y = 0.0f;
            side.z = way.x;
            normalize(&side);
            from.x = prop->pos.x - chr->unkAEC->unk01C.x;
            from.y = prop->pos.y - chr->unkAEC->unk01C.y;
            from.z = prop->pos.z - chr->unkAEC->unk01C.z;
            normalize(&from);
            which = from.x * side.x + from.y * side.y + from.z * side.z;
            n = sub_9D9E0(chr->node, list, 20, 0x1C0020, 0);
            for (i = 0; i < n; i++) {
                PathNode *node;
                if (found)
                    break;
                node = pathGetNode(list[i]);
                dir.x = node->pos.x - prop->pos.x;
                dir.y = node->pos.y - prop->pos.y;
                dir.z = node->pos.z - prop->pos.z;
                normalize(&dir);
                goal.x = signOf(which) * side.x;
                goal.y = signOf(which) * side.y;
                goal.z = signOf(which) * side.z;
                if (absFloat(((float)acos(clampf(dot(&goal, &dir), -1.0f, 1.0f)))) < 0.7853982f) {
                    best = list[i];
                    found = 1;
                } else if (!back) {
                    goal.x = way.x * -1.0f;
                    goal.y = way.y * -1.0f;
                    goal.z = way.z * -1.0f;
                    if (absFloat(((float)acos(mathClamp(dot(&goal, &dir), -1.0f, 1.0f)))) < 0.7853982f) {
                        back = 1;
                        best = list[i];
                    } else if (!other) {
                        float s = mathSign(which) * -1.0f;
                        goal.x = s * side.x;
                        goal.y = s * side.y;
                        goal.z = s * side.z;
                        if (absFloat(((float)acos(mathClamp(dot(&goal, &dir), -1.0f, 1.0f)))) < 0.7853982f) {
                            other = 1;
                            best = list[i];
                        }
                    }
                }
            }
            if (best >= 0)
                turn = sub_2661F0(&prop->pos, &pathGetNode(best)->pos, prop->heading);
            else {
                Vec3 away;
                away.x = prop->pos.x - chr->unkAEC->unk01C.x;
                away.y = prop->pos.y - chr->unkAEC->unk01C.y;
                away.z = prop->pos.z - chr->unkAEC->unk01C.z;
                sub_153CD0(&away, 0, &turn);
            }
            if (absFloat(turn) > 135.0f) {
                sub_5F460(prop, 1594, 0.0f, 1.0f);
                scriptSetState(chr, 2);
            } else if (turn < -45.0f) {
                sub_5F460(prop, 1596, 0.0f, 1.0f);
                scriptSetState(chr, 2);
            } else if (turn > 45.0f) {
                sub_5F460(prop, 1597, 0.0f, 1.0f);
                scriptSetState(chr, 2);
            } else {
                sub_5F460(prop, 1595, 0.0f, 1.0f);
                scriptSetState(chr, 2);
            }
        }
        break;
    case 2:
        if (sub_59DB0(prop, 1594) || sub_59DB0(prop, 1595) || sub_59DB0(prop, 1597) || sub_59DB0(prop, 1596))
            sub_5F460(prop, 1598, 0.0f, 1.0f);
        else if (sub_59DB0(prop, 1598)) {
            if (prop->health <= 0.0f) {
                sub_5F460(prop, 1599, 0.0f, 1.0f);
                scriptSetState(chr, 6);
            } else if (chr->target && sub_161630(prop, &chr->target->pos, 0.0f)) {
                sub_5F460(prop, 1602, 0.0f, 1.0f);
                scriptSetState(chr, 5);
                return;
            } else {
                sub_5F460(prop, 1601, 0.0f, 1.0f);
                scriptSetState(chr, 5);
            }
        }
        break;
    case 5:
        if (sub_59DD0(prop->obj))
            sub_17570(chr, 4);
        break;
    case 6:
        if (sub_59DB0(prop, 1599)) {
            sub_B3630(prop);
            scriptSetState(chr, 7);
        }
        break;
    case 7:
        sub_27E980(prop);
        break;
    }
}

/* the animation for the present step */
static void sub_26B130(Prop *prop, RouteStep *steps)
{
    Chr *chr = prop->chr;
    int kind;
    if (chr->def->patrolRoute == -2)
        kind = 4;
    else
        kind = steps[chr->step].kind;
    switch (kind) {
    case 4:
        playIfNot(prop, 2602, 0.333f, 1.0f);
        break;
    case 1:
        if (modelIsPlaying(prop, 2597)) {
            if (sub_59DD0(prop->obj))
                sub_5F460(prop, 2595, 0.0f, 1.0f);
        } else
            playIfNot(prop, 2595, 0.333f, 1.0f);
        break;
    case 5:
    case 6:
    case 7:
        if (!modelIsPlaying(prop, 2596) && !modelIsPlaying(prop, 2597) && !modelIsPlaying(prop, 2598)
            && !modelIsPlaying(prop, 2599) && !modelIsPlaying(prop, 2600))
            sub_5F460(prop, 2596, 0.0f, 1.0f);
        else if (sub_59DB0(prop, 2596)) {
            switch (kind) {
            case 7:
                sub_21BB0(859, 20.0f, &prop->pos);
                sub_5F460(prop, 2599, 0.0f, 1.0f);
                break;
            case 6:
                sub_21BB0(859, 20.0f, &prop->pos);
                sub_5F460(prop, 2598, 0.0f, 1.0f);
                break;
            case 5:
                sub_21BB0(860, 20.0f, &prop->pos);
                sub_5F460(prop, 2600, 0.0f, 1.0f);
                break;
            }
        } else if (sub_59DB0(prop, 2599) || sub_59DB0(prop, 2598) || sub_59DB0(prop, 2600)) {
            if (!modelIsPlaying(prop, 2596)) {
                kind = sub_26E100(prop, steps);
                sub_26DE30(prop, steps);
            }
            switch (kind) {
            case 1:
                sub_5F460(prop, 2597, 0.0f, 1.0f);
                sub_264850(prop);
                break;
            case 7:
                sub_5F460(prop, 2599, 0.0f, 1.0f);
                break;
            case 6:
                sub_5F460(prop, 2598, 0.0f, 1.0f);
                break;
            case 5:
                sub_5F460(prop, 2600, 0.0f, 1.0f);
                break;
            }
        }
        break;
    }
}

static __forceinline void useMatrix(ObjInst *obj, int part)
{
    ObjPartAnim *a = &obj->partAnim[part];
    int flags = S32(a, 0x1C);
    S32(a, 0x1C) = flags | 0x8000;
}

/* turn the two halves of the walker(?) */
static void sub_264770(Prop *prop)
{
    float a, b;
    if (prop->kind == 8) {
        a = F32(prop->chr, 0x9DC);
        b = F32(prop->chr, 0xA80);
    } else {
        a = prop->unit->unk24;
        b = F32(prop->unit, 0x48);
    }
    if (prop->obj->partAnim || sub_94410(prop->obj)) {
        void *m = sub_151640();
        void *r = sub_151640();
        useMatrix(prop->obj, 0);
        sub_153550(m, 0.0f, b, 0.0f);
        objSetPartAnim(prop->obj, 0, m);
        useMatrix(prop->obj, 2);
        sub_153550(r, 0.0f, a, 0.0f);
        objSetPartAnim(prop->obj, 2, r);
    }
}

#define SUM_SQ(x, z) (SQ(x) + SQ(z))
#define LENGTH(x, z) ((float)sqrt(SUM_SQ(x, z)))

/* the part behind the point, from 0 to 1 */
static __inline float fraction(float t)
{
    float whole = (float)floor(t);
    return t - whole;
}

void sub_26B420(Prop *prop)
{
    float angle;
    float m[16];
    int i;
    if (prop->kind == 8)
        angle = prop->chr->unk9E0;
    else
        angle = F32(prop->unit, 0x20);
    sub_5CEF0(prop);
    if (prop->kind == 8) {
        AnimHeader *h = g_animHeaders[prop->obj->slot[0].index];
        Chr *chr = prop->chr;
        float now = sub_58690(h, prop->obj->slot[0].frame);
        float before = sub_58690(h, prop->obj->slot[0].frame2);
        float turn = (prop->heading - prop->prevAngles[1] + (now - before)) * 0.017453292f;
        float speed = -LENGTH(prop->velocity.x, prop->velocity.z);
        if (absFloat(turn) > 0.7853982f)
            turn = 0.0f;
        turn *= 0.5f;
        F32(chr, 0x9DC) = fraction((F32(chr, 0x9DC) + turn) + speed);
        F32(chr, 0xA80) = fraction(F32(chr, 0xA80) + speed - turn);
    }
    sub_153440(m, angle * 0.017453292f);
    for (i = 1; i <= 4; i++)
        matMul(prop->obj->mtx + i * 16, prop->obj->mtx + i * 16, m);
    sub_264770(prop);
}

int sub_26B5E0(Prop *prop, int event, Damage *hit)
{
    Chr *chr = prop->chr;
    int result = 0;
    switch (event) {
    case 1:
        if (chr->state == 1) {
            if (hit && hit->target && hit->target->player)
                sub_160F00(chr->unkBEC);
            askState(chr, 4);
            chr->unkB30 = 0.0f;
        } else result = -1; break;
    case 2: {
        Vec3 pos;
        sub_238E00(hitBy(hit), chr);
        prop->flags &= ~0x40;
        sub_15B1B0(prop, 8);
        sub_5F460(prop, 2604, 0.0f, 1.0f);
        askState(chr, 5);
        soundRange(861, &prop->centre, 100.0f);
        pos.x = prop->pos.x + prop->centre.x;
        pos.y = prop->centre.y + prop->pos.y;
        pos.z = prop->centre.z + prop->pos.z;
        sub_100260(0, 21, sub_1CDAE0() == 1 ? 0 : 0x80000, &pos, 0, 0.0f);
        result = -1; break;
    }
    case 7:
        if (chr->state == 3)
            chr->nextState = 1;
        result = -1; break;
    }
    return result;
}

/* a walker that goes round by its steps, turns to its target and shoots: 1 on its round, 2 shoots, 3 out of order for a while(?), 4 looks for the target, 5 falls, 6 gone */
void sub_26B7A0(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = scriptUpdate(chr);
    float volume = 1.0f;
    RouteStep *steps = 0;
    if (chr->index == dword_7A3500 || !chr->target) {
        chr->target = chr->def->findTarget ? chr->def->findTarget(prop) : sub_163AF0(prop);
        if (!chr->target)
            return;
    }
    if (chr->def->patrolRoute != -2)
        steps = dword_74C36C->patrolRoutes[chr->def->patrolRoute].steps;
    sub_264030(prop);
    if (chr->unkC00) {
        Vec3 a, b;
        a.x = chr->unkC00->points[1].pos.x - chr->unkC00->points[2].pos.x;
        a.y = chr->unkC00->points[1].pos.y - chr->unkC00->points[2].pos.y;
        a.z = chr->unkC00->points[1].pos.z - chr->unkC00->points[2].pos.z;
        b.x = chr->unkC00->points[1].pos.x - chr->unkC00->points[0].pos.x;
        b.y = chr->unkC00->points[1].pos.y - chr->unkC00->points[0].pos.y;
        b.z = chr->unkC00->points[1].pos.z - chr->unkC00->points[0].pos.z;
        if (a.y == 0.0f && b.y == 0.0f)
            prop->unk032 = 1;
        else {
            Vec3 n, side, along, up;
            float yaw, len, s, c, square, across, ahead;
            cross(&n, &a, &b);
            up.x = 0.0f;
            up.y = 1.0f;
            up.z = 0.0f;
            cross(&side, &n, &up);
            cross(&along, &side, &n);
            sub_153CD0(&along, 0, &yaw);
            len = n.x * n.x + n.y * n.y + n.z * n.z;
            if (len > 1e-7f) {
                float scale = divSqrt(1.0f, len);
                n.x = scale * n.x;
                n.y = scale * n.y;
                n.z = scale * n.z;
            }
            yaw = (yaw + prop->heading) * 0.017453292f;
            s = (float)sin(yaw);
            c = (float)cos(yaw);
            square = n.y * n.y;
            across = (float)acos(n.y / (float)sqrt(n.x * n.x + square)) * 57.295776f;
            ahead = (float)acos(n.y / (float)sqrt(n.z * n.z + square)) * 57.295776f;
            prop->unk032 = 2;
            prop->unk0C8 = c * ahead + across * s;
            prop->unk0C0 = across * c + ahead * s;
        }
    }
    switch (chr->state) {
    case 0:
        chr->flags28 |= 0x6000000;
        sub_A5CE0(prop, 2, sub_26B420);
        chr->unkB30 = 0.0f;
        chr->unk9E0 = 0.0f;
        sub_264620(prop, 0.0f);
        chr->unkB2C *= 0.25f;
        scriptSetState(chr, 1);
        dword_53A3C8[chr->type48].unk24 = 0.7f;
        dword_53A3C8[chr->type48].unk28 = 1.2f;
        break;
    case 1:
        sub_26B130(prop, steps);
        sub_263ED0(prop, steps);
        sub_264620(prop, 0.0f);
        switch (sub_15FE00(prop, 0)) {
        case 1:
            scriptSetState(chr, 2);
            chr->unkB30 = 0.0f;
            chr->unkB34 = 6.0f;
            if (chr->target->player)
                sub_160F00(chr->unkBEC);
            break;
        case 0:
            if (sub_160E80(chr->unkBEC)) {
                scriptSetState(chr, 4);
                chr->unkB30 = 0.0f;
                chr->unkB34 = 6.0f;
            }
            break;
        default:
            scriptSetState(chr, 4);
            chr->unkB30 = 0.0f;
            chr->unkB34 = 6.0f;
            if (chr->target->player)
                sub_160F00(chr->unkBEC);
            break;
        }
        sub_15CD00(prop);
        break;
    case 2:
        playIfNot(prop, 2601, 0.0f, 1.0f);
        sub_264620(prop, sub_2646E0(prop));
        if (!seen || DIST_SQ(prop, chr->target) >= 64.0f) {
            scriptSetState(chr, 4);
            chr->unkB34 = 6.0f;
        }
        sub_264850(prop);
        break;
    case 4:
        if (!modelIsPlaying(prop, 2603) && !modelIsPlaying(prop, 2603))
            sub_5F460(prop, 2594, 0.0f, 1.0f);
        sub_264620(prop, sub_2646E0(prop));
        if (chr->unk684 != chr->target->chr->node)
            SCRIPT_GO_TO(chr, chr->target->chr->node);
        sub_15D500(prop, chr->unk684);
        if (sub_59DD0(prop->obj)) {
            if (seen) {
                chr->unkB30 = 0.0f;
                playIfNot(prop, 2603, 0.0f, 1.0f);
            } else
                playIfNot(prop, 2594, 0.0f, 1.0f);
        }
        if (seen) {
            if (DIST_SQ(prop, chr->target) < 64.0f) {
                scriptSetState(chr, 2);
                chr->unkB34 = 6.0f;
            }
        } else if (chr->unkB30 > 45.0f)
            sub_264720(prop);
        sub_15CD00(prop);
        sub_264850(prop);
        break;
    case 3:
        volume = -1.0f;
        playIfNot(prop, 2602, 0.333f, 1.0f);
        break;
    case 5:
        volume = -1.0f;
        if (sub_59DD0(prop->obj)) {
            Prop *left = sub_B3630(prop);
            Unit *unit;
            sub_A5CE0(left, 2, sub_26B420);
            unit = left->unit;
            F32(unit, 0x20) = chr->unk9E0;
            unit->unk24 = F32(chr, 0x9DC);
            F32(unit, 0x48) = chr->campTime;
            scriptSetState(chr, 6);
            return;
        }
        break;
    case 6:
        sub_228B40(prop);
        sub_15DDA0(prop);
        return;
    }
    sub_468A0(&prop->sound22C, &prop->pos, 858, volume, 50.0f, 1.0f, 0);
}

/* order 4 against something that is no character: 1 and 7 go nearer, 2 shoot on the way, 3 and 5 stand and shoot, 4 crouch(?), 6 lost it */
void sub_267790(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = scriptUpdate(chr);
    float dist, far, near;
    sub_5C1C0(prop->obj, 2, 0.4f);
    if (chr->unk094 != 20) {
        far = 225.0f;
        near = 81.0f;
    } else {
        far = 81.0f;
        near = 25.0f;
    }
    if (!chr->target || chr->target->health <= 0.0f) {
        chr->target = sub_15A540(prop, g_players[0].prop, 0);
        sub_17570(chr, 0x10);
        return;
    }
    dist = SQ(prop->pos.x - chr->target->pos.x) + SQ(prop->pos.z - chr->target->pos.z);
    if (seen && (!chr->unk044 || (chr->unk044 == 1 && chr->unkB4C > 2.0f)))
        chr->flags28 |= 2;
    sub_15D470(prop);
    switch (chr->state) {
    case 0:
        scriptSetState(chr, 1);
        break;
    case 1:
        if (dist < far)
            scriptSetState(chr, 2);
        else {
            chr->turnSpeed = chr->unkB14;
            sub_15B1B0(prop, 1);
            chr->unk030.x = chr->target->pos.x;
            chr->unk030.y = chr->target->pos.y;
            chr->unk030.z = chr->target->pos.z;
        }
        break;
    case 2:
        chr->unkAD0 = chr->turnLimit;
        chr->unk030.x = chr->target->pos.x;
        chr->unk030.y = chr->target->pos.y;
        chr->unk030.z = chr->target->pos.z;
        if (dist < near) {
            scriptSetState(chr, 3);
            chr->unkB30 = 0.0f;
        } else if (dist < far) {
            sub_15B1B0(prop, 1);
            if (chr->unkB30 > 0.6f || chr->unkB4C > 0.6f) {
                chr->flags28 |= 2;
                chr->unkB30 = 0.0f;
            }
        } else
            scriptSetState(chr, 1);
        break;
    case 3:
        sub_15B1B0(prop, 4);
        if (floatAbs(chr->unkAE0) < 10.0f) {
            chr->flags28 |= 2;
            scriptSetState(chr, 5);
            chr->unkB30 = 0.0f;
        }
        break;
    case 4:
        if (!(chr->flags24 & 2))
            chr->unkB30 = 0.0f;
        sub_15B1B0(prop, 2);
        if (chr->unkB30 > 3.5f) {
            chr->flags24 &= ~2;
            chr->unkB30 = 0.0f;
            scriptSetState(chr, 1);
        }
        break;
    case 5:
        if (dist > far + 1.0f)
            scriptSetState(chr, 7);
        else
            sub_15B1B0(prop, 4);
        if (chr->unkB30 > 0.2f) {
            chr->unkB30 = 0.0f;
            scriptSetState(chr, 3);
        }
        break;
    case 6:
        sub_15B1B0(prop, 4);
        if (chr->unkB30 > 1.0f && !seen) {
            sub_17570(chr, 0x10);
            return;
        }
        if (seen)
            scriptSetState(chr, 7);
        break;
    case 7:
        if (dist > far)
            scriptSetState(chr, 1);
        else
            scriptSetState(chr, 2);
        break;
    }
    if (!chr->gun[1].prop && !chr->gun[0].prop && sub_267710(chr))
        return;
    if (!seen && chr->state != 6) {
        scriptSetState(chr, 6);
        chr->unkB30 = 0.0f;
    }
}

/* the next step, or the one named in the step when it ended for a reason other than time */
static __forceinline void nextSetup(Chr *chr, ChrSetup *s, int reason)
{
    if (reason == 1)
        chr->setup++;
    else {
        chr->unk9DC = chr->setup;
        chr->setup = s->next;
    }
}

static __forceinline int animHas(ObjInst *obj, __int64 flags)
{
    return (g_animFlags[g_animIndex[obj->slot[0].anim]] & flags) || (obj->blend > 0.0f && (g_animFlags[g_animIndex[obj->slot[1].anim]] & flags));
}

static __forceinline void turnOn(Prop *prop, Chr *chr)
{
    chr->flags28 &= ~0x60000;
    sub_5C1C0(prop->obj, 1, 0.4f);
}

static __forceinline void stopShooting(Chr *chr)
{
    scriptSetState(chr, 1);
    chr->flags28 &= ~2;
    chr->flags2C &= ~0x400;
}

/* script: goes through the steps that the level gives it, LevelSetup.chrs.
   NONMATCHING: one jump: step 21 without an animation goes to another copy of the same shared ending (0x2686EE instead of 0x268821).
   difftest INCOMPLETE x3 (124 to 166 runs the same, none different, 39 to 50% executed) */
void sub_2682A0(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = scriptUpdate(chr);
    ChrSetup *s = &dword_74C36C->chrs[chr->setup];
    int found = -1;
    int reason;
    float blend;
    chr->unk030.x = pathGetNode(chr->node)->pos.x;
    chr->unk030.y = pathGetNode(chr->node)->pos.y;
    chr->unk030.z = pathGetNode(chr->node)->pos.z;
    if (chr->flags2C & 0x8000) {
        if (!chr->target) {
            chr->target = g_players[0].prop;
            chr->unkAF4 = DIST_SQ(prop, chr->target);
            found = sub_15FE00(prop, 0);
            chr->unkAF4 = 0.0f;
            chr->target = 0;
        } else
            found = sub_15FE00(prop, 0);
        if (found) {
            sub_17570(chr, 4);
            return;
        }
    }
    if (!sub_160E80(chr->unkBEC) && (!chr->target || chr->target->kind == 8)) {
        Chr *enemy;
        if (!chr->target) {
            chr->target = g_players[0].prop;
            chr->unkAF4 = DIST_SQ(prop, chr->target);
            enemy = chr->target->chr;
            if (found == -1)
                found = sub_15FE00(prop, 0);
            chr->unkAF4 = 0.0f;
            chr->target = 0;
        } else {
            enemy = chr->target->chr;
            if (found == -1)
                found = sub_15FE00(prop, 0);
        }
        if (found == 1) {
            if ((1.0f / dword_4E8CEC) * 3.0f > enemy->unkB4C)
                sub_267FF0(0, prop, enemy->node);
        } else if (found == 2)
            sub_267FF0(0, prop, enemy->node);
    }
    switch (chr->state) {
    case 0:
        chr->target = 0;
        chr->unk9E0i = -1;
        if (chr->def->team == 'DB01')
            sub_9E720(prop, sub_BC470);
        if (s->type != 5)
            prop->flags |= 1;
        scriptSetState(chr, 1);
        break;
    case 1:
        switch (s->type) {
        case 0:
            chr->unkB30 = 0.0f;
            if (s->flags & 0x10000) {
                int node = sub_261DE0(prop, s);
                if (node >= 0) {
                    SCRIPT_GO_TO(chr, node);
                    scriptSetState(chr, 3);
                } else if (!modelIsPlaying(prop, 37))
                    sub_5F460(prop, 37, 0.33f, 1.0f);
            } else {
                SCRIPT_GO_TO(chr, sub_9CC40(s->name));
                scriptSetState(chr, 3);
            }
            break;
        case 5:
            chr->unkB30 = -1.0f;
            scriptSetState(chr, 4);
            chr->flags28 |= 0x4000;
            if (s->aim)
                chr->target = dword_520648[s->aim](prop);
            break;
        case 15:
        case 16:
            chr->unk9E0i = -1;
        case 46:
        case 47:
            chr->setup++;
            break;
        case 13:
        case 14:
            chr->unk9E0i = s->anim;
            chr->setup++;
            break;
        case 23:
            if (sub_2273C0(s->name))
                chr->setup = s->next;
            else
                chr->setup++;
            break;
        case 3:
            if (seen)
                chr->aimed = 0.0f;
            else
                chr->aimed = 10.0f;
            chr->unkB30 = 0.0f;
            chr->target = 0;
            scriptSetState(chr, 2);
            break;
        case 6:
            chr->setup = s->next;
            break;
        case 29:
            if ((int)(randomFloat() + 0.5f))
                chr->setup++;
            else
                chr->setup = s->next;
            break;
        case 18:
            chr->flags2C &= ~0x1000;
            chr->flags2C |= 0x20004000;
            chr->setup++;
            break;
        case 17:
            chr->flags2C &= ~0x20004000;
            chr->flags2C |= 0x1000;
            chr->setup++;
            break;
        case 19:
            chr->flags2C &= ~0x5000;
            if (!(chr->def->flags58 & 0x20000000))
                chr->flags2C &= ~0x20000000;
            chr->setup++;
            break;
        case 28:
            chr->setup++;
            chr->flagsAB8 = chr->flags10;
            chr->target = propFindByName(s->name);
            sub_17570(chr, s->chrFlags);
            break;
        case 27:
            reason = sub_261990(prop);
            if (reason) {
                nextSetup(chr, s, reason);
                scriptSetState(chr, 1);
            } else
                chr->setup++;
            break;
        case 39:
            chr->flags2C |= 0x8000;
            chr->setup++;
            break;
        case 40:
            chr->flags2C &= ~0x8000;
            chr->setup++;
            break;
        case 43:
            sub_11F670(&chr->fx, 4.0f, 0.5f);
            chr->setup++;
            break;
        case 44: {
            Damage hit;
            sub_B91F0(&hit);
            hit.unk48 = 0;
            hit.unk24 = 7;
            hit.position = 0;
            hit.direction = 0;
            hit.unk34 = 0.0f;
            switch (dword_79094C) {
            case 26: {
                Prop *other = sub_15BA10('PTCZ');
                if (other) {
                    hit.target = other;
                    hit.weapon = other;
                    hit.attacker = other;
                    hit.type = 30;
                    hit.amount = 10.000001f;
                    sub_BB6C0(&hit);
                }
                break;
            }
            case 6: {
                Chr *friend = sub_277FE0();
                if (friend) {
                    hit.target = friend->prop;
                    hit.attacker = hit.weapon = friend->prop;
                    hit.type = 4;
                    hit.amount = 10.000001f;
                    sub_BB6C0(&hit);
                }
                break;
            }
            }
            chr->setup++;
            break;
        }
        case 21: {
            int node = sub_9CC40(s->name);
            sub_DA280(chr, node, (s->flags & 0x20000) != 0);
            SCRIPT_GO_TO(chr, node);
            if (s->anim == -1) {
                chr->setup++;
                break;
            }
            sub_5F460(prop, s->anim, 0.0f, 0.0f);
            prop->heading = 0.0f;
            prop->unk0C4 = 0.0f;
            chr->setup++;
            break;
        }
        case 22:
            chr->setup = chr->unk9DC;
            break;
        case 12:
            sub_15DDA0(prop);
            break;
        }
        break;
    case 5:
        sub_15DDA0(prop);
        break;
    case 3:
        reason = sub_261990(prop);
        blend = s->flags & 4 ? 0.0f : 0.33f;
        chr->flags28 &= ~2;
        chr->flags2C &= ~0x400;
        if (sub_15D500(prop, chr->unk684)) {
            chr->setup++;
            scriptSetState(chr, 1);
        } else if (reason) {
            nextSetup(chr, s, reason);
            scriptSetState(chr, 1);
        } else {
            if (chr->unk9E0i != -1) {
                if (!modelIsPlaying(prop, chr->unk9E0i)) {
                    if (!sub_5F460(prop, chr->unk9E0i, blend, 1.0f) && !sub_59E00(prop, 8)) {
                        sub_5F460(prop, 37, 0.33f, 1.0f);
                        scriptSetState(chr, 100);
                        chr->step = chr->unk9E0i;
                    }
                }
            } else if (!modelIsPlaying(prop, 42))
                sub_5F460(prop, 42, blend, 1.0f);
            turnOn(prop, chr);
            sub_15CD00(prop);
            sub_15F0D0(prop);
        }
        break;
    case 2:
        reason = sub_261990(prop);
        if (reason) {
            nextSetup(chr, s, reason);
            stopShooting(chr);
            return;
        }
        sub_2621A0(prop, seen, s);
        if ((chr->target && chr->target->health <= 0.0f) || !chr->target || chr->index == dword_7A3500) {
            if (s->aim)
                chr->target = dword_520648[s->aim](prop);
            if (!chr->target || (!sub_15E120(chr, 0) && (s->flags & 0x400000))) {
                chr->setup++;
                stopShooting(chr);
                return;
            }
        }
        if (s->flags & 0x40000)
            sub_266250(prop, chr->unk67C, 0.01f);
        if (!seen && !(s->flags & 0x80000) && chr->target != propFindByName('TRCP')) {
            turnOn(prop, chr);
        } else {
            sub_158DB0(prop, 0);
            turnOn(prop, chr);
        }
        sub_15F0D0(prop);
        break;
    case 4:
        reason = sub_261990(prop);
        if (s->flags & 0x20000) {
            if (PTR(chr, 0xACC))
                sub_159300(prop, chr->unkACC->heading, 0);
            else
                sub_159300(prop, chr->unk67C->heading, 0);
        } else if (s->flags & 2)
            sub_158F80(prop, g_players[0].prop, 0);
        if (s->flags & 0x40000)
            sub_266250(prop, chr->unk67C, 0.01f);
        turnOn(prop, chr);
        if (!animHas(prop->obj, 0x10000000000000)) {
            if (s->flags & 0x80000) {
                chr->flags28 |= 2;
                if (seen && sub_161630(prop, &chr->target->pos, 0.7f))
                    ;
                else
                    chr->flags2C |= 0x400;
            } else {
                chr->flags28 &= ~2;
                chr->flags2C &= ~0x400;
            }
        } else if (!(s->flags & 0x80000) && seen && sub_161630(prop, &chr->target->pos, 0.7f)) {
            chr->flags28 |= 2;
            chr->flags2C &= ~0x400;
        } else {
            chr->flags28 |= 2;
            chr->flags2C |= 0x400;
        }
        if (chr->flags28 & 2) {
            if (s->aim)
                chr->target = dword_520648[s->aim](prop);
            if (!chr->target)
                chr->target = prop;
        }
        if (modelIsPlaying(prop, s->anim) && !(chr->unkB30 < 0.0f)) {
            if (reason) {
                nextSetup(chr, s, reason);
                scriptSetState(chr, 1);
                chr->flags28 &= ~0x4000;
            } else if (sub_59DB0(prop, s->anim) && !(g_animFlags[g_animIndex[prop->obj->slot[0].anim]] & 1)) {
                chr->setup++;
                scriptSetState(chr, 1);
                chr->flags28 &= ~0x4000;
            }
        } else {
            blend = s->flags & 4 ? 0.0f : 0.33f;
            if (!(s->flags & 0x2000000) || sub_61570(prop, 1)) {
                if (!sub_5F460(prop, s->anim, blend, 1.0f) && !sub_59E00(prop, 8)) {
                    sub_5F460(prop, 37, 0.33f, 1.0f);
                    scriptSetState(chr, 100);
                    chr->step = s->anim;
                }
                prop->flags |= 1;
                chr->unkB30 = 0.0f;
            }
        }
        sub_15F0D0(prop);
        break;
    case 100:
        if (g_animHeaders[g_animIndex[chr->step]])
            scriptSetState(chr, 1);
        break;
    }
}


#define SINE(a)   dword_7A38A0[(int)((a) * 325.94931f + 0.5f) & 0x7FF]
#define COSINE(a) dword_7A38A0[((int)((a) * 325.94931f + 0.5f) + 512) & 0x7FF]
#define CLAMP(x, lo, hi) (MAX(x, lo) > (hi) ? (hi) : MAX(x, lo))

#define NORMALIZE(v) { \
    float len = (((v).x * (v).x) + ((v).y * (v).y)) + ((v).z * (v).z); \
    if (len > 1e-7f) { \
        float scale = divSqrt(1.0f, len); \
        (v).x = scale * (v).x; \
        (v).y = scale * (v).y; \
        (v).z = scale * (v).z; \
    } \
}

static __forceinline float sqrtGuess(float x)
{
    int bits = (*(int *)&x >> 1) + 0x1FC00000;
    return *(float *)&bits;
}

/* is it one of the guns of this level(?) */
static __forceinline int gunIsListed(Prop *gun)
{
    int i;
    for (i = 0; i < dword_7A36C8; i++)
        if (dword_7A3560[i] == gun)
            return 1;
    return 0;
}

/* how fast the pitch changes: by the difference of the heights that it aims at */
static __forceinline float pitchDrop(float from, float to, float dist)
{
    float turn = mathWrapDiff(from, to, 0.0f, 360.0f);
    return sqrtGuess(absFloat(((float)tan(turn * 0.017453292f) - ((float)tan(to * 0.017453292f))) * dist * 0.2f));
}

/* NONMATCHING: 3 of 1,178 instructions besides registers and stack slots (10 with the registers): one zero is set two instructions later (0x269C15),
   y and z of NORMALIZE(chr->aim) have each other's register (0x269DDA), and one filler.
   difftest: seeds 77 and 5303 INCOMPLETE, none different; seed 1 has one run (20) that ends in made-up code behind def->findTarget, on both sides, in another way.
   With made-up but valid records 1,000 runs are the same, 14 of them end at 0x26A0C4 on both sides
   order 4: go to a mounted gun and shoot with it. 0 choose the node, 1 on the way, 2 waits for a target, 3 aims beside it(?), 4 shoots, 5 lost it */
void sub_269240(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = sub_15E120(chr, 1);
    float dt;
    Unit *unit;
    Vec3 from;
    __int64 flags;
    int i;
    scriptAdvance(chr);
    unit = 0;
    dt = (1.0f / dword_4E8CEC) * dword_4E794C;
    chr->flags28 &= ~2;
    if (chr->def->findTarget && (chr->index == dword_7A3500 || !chr->target))
        chr->target = chr->def->findTarget(prop);
    if (chr->unkC14 && !gunIsListed(chr->unkC14)) {
        sub_17570(chr, 4);
        return;
    }
    flags = chr->flagsAB0;
    if (flags & 0x80000) {
        ChrSetup *last = &dword_74C36C->chrs[chr->setup - 1];
        if (chr->target != propFindByName(last->name)) {
            sub_17570(chr, 0x80000);
            chr->target = 0;
            return;
        }
        seen = 1;
    } else if (flags & 0x100000)
        seen = 1;
    if (!chr->target)
        seen = 0;
    switch (chr->state) {
    case 2:
    case 3:
    case 4:
    case 5: {
        TypeDef *def;
        Vec3 place, way;
        float pitch, yaw, wantPitch, wantYaw, dist, speed;
        unit = chr->unkC14->unit;
        def = propGetTypeDef(chr->unkC14);
        sub_242E60(chr->unkC14, &from);
        sub_243700(chr->unkC14, prop->heading, &place);
        prop->pos.x = place.x;
        prop->pos.y = place.y;
        prop->pos.z = place.z;
        if (unit->flags & 0x4000)
            prop->pos.y -= 1.0f;
        if (seen)
            seen = sub_161730(prop, &chr->target->pos, COSINE(unit->unkC8 * 0.017453292f)) || chr->target->chr->unkB4C < 2.5f || chr->target->chr->unkB44 < 2.5f;
        if (def->unk38 >= 0) {
            if (!modelIsPlaying(prop, def->unk38))
                sub_5F460(prop, def->unk38, 0.0f, 1.0f);
            prop->obj->slot[0].unk34 = 0.0f;
        } else
            playIfNot(prop, 37, 0.3f, 1.0f);
        if (seen) {
            chr->aimed += dt * 0.22f;
            if (chr->aimed > 1.0f)
                chr->aimed = 1.0f;
        } else {
            chr->aimed -= dt * 0.35f;
            if (chr->aimed < 0.0f)
                chr->aimed = 0.0f;
            if (!(chr->aimed > 0.0f) || chr->state == 5 || !chr->target)
                break;
        }
        speed = sqrtGuess(chr->aimed);
        sub_153CD0(&chr->aim, &pitch, &yaw);
        way.x = chr->target->centre.x + chr->target->pos.x;
        way.y = chr->target->centre.y + chr->target->pos.y;
        way.z = chr->target->centre.z + chr->target->pos.z;
        way.x -= from.x;
        way.y -= from.y;
        way.z -= from.z;
        dist = LENGTH(way.x, way.z);
        normalize(&way);
        if (chr->state == 3) {
            Vec3 back, goal;
            float heading;
            back.x = 3.0f;
            back.y = 0.0f;
            back.z = -6.0f;
            heading = sub_2661F0(&from, &chr->target->pos, 0.0f);
            normalize(&back);
            if (dist < 21.0f) {
                scriptSetState(chr, 4);
                break;
            } else {
                float m[16];
                float reach;
                Vec3 ahead;
                sub_153440(m, heading * 0.017453292f);
                matRotateVec(m, &back);
                reach = chr->unk9DC > 0 ? COSINE((200 - chr->unk9DC) * 0.020943951f) * 6.0f : 6.0f;
                ahead.x = SINE(chr->target->heading * 0.017453292f);
                ahead.y = 0.0f;
                ahead.z = COSINE(chr->target->heading * 0.017453292f);
                normalize(&ahead);
                ahead.x = ahead.x * 8.0f + chr->target->pos.x;
                ahead.y = ahead.y * 8.0f + chr->target->pos.y;
                ahead.z = ahead.z * 8.0f + chr->target->pos.z;
                goal.x = (reach * back.x) + ahead.x;
                goal.y = (reach * back.y) + ahead.y;
                goal.z = (reach * back.z) + ahead.z;
                goal.x -= from.x;
                goal.y -= from.y;
                goal.z -= from.z;
                dist = LENGTH(way.x, way.z);
                normalize(&goal);
                if (!chr->unk9DC) {
                    float goalYaw;
                    sub_153CD0(&goal, 0, &goalYaw);
                    if (absFloat(goalYaw - yaw) < 1.0f) {
                        chr->unkB30 = 0.0f;
                        chr->unk9DC = 200;
                    }
                } else if (--chr->unk9DC == 0)
                    scriptSetState(chr, 4);
                way.x = goal.x;
                way.y = goal.y;
                way.z = goal.z;
            }
        }
        {
            float dot, drop;
            sub_153CD0(&way, &wantPitch, &wantYaw);
            drop = pitchDrop(pitch, wantPitch, dist);
            /* the sum in steps, in the order of the original (0x269B16, 0x269B26, 0x269B38) */
            dot = chr->aim.y * way.y;
            dot += chr->aim.x * way.x;
            dot += chr->aim.z * way.z;
            pitch = mathWrapStep(pitch, wantPitch, (1.5f - absFloat(dot)) * drop * speed * dt * 75.0f, -180.0f, 180.0f);
            yaw = mathWrapStep(yaw, wantYaw, speed * dt * 75.0f, -180.0f, 180.0f);
        }
        if (unit->unk34 != 0.0f || unit->unk38 != 0.0f)
            pitch = CLAMP(pitch, unit->unk34, unit->unk38);
        if (unit->unk3C != 0.0f || unit->unk40 != 0.0f) {
            float hi = mathWrap(chr->unkC14->unit->unk40 + chr->unkC14->heading, -180.0f, 180.0f);
            float lo = mathWrap(chr->unkC14->unit->unk3C + chr->unkC14->heading, -180.0f, 180.0f);
            if (!(absFloat(hi - lo) < 0.01f)) {
                if (lo > hi) {
                    if (yaw > hi && lo > yaw) {
                        if (absFloat(hi - lo) * 0.5f + hi > yaw)
                            yaw = hi;
                        else
                            yaw = lo;
                    }
                } else
                    yaw = CLAMP(yaw, lo, hi);
            }
        }
        sub_153C60(&chr->aim, pitch, yaw);
        NORMALIZE(chr->aim);
        chr->unkAE0 = mathWrapDiff(prop->heading, yaw, 0.0f, 360.0f);
        prop->unk0C4 = mathWrapLerp(prop->unk0C4, yaw, unit->unk5C * speed * dt, 0.0f, 360.0f);
        break;
    }
    }
    switch (chr->state) {
    case 0:
        if (chr->unk9C0) {
            if (g_pathNodes[sub_9CC40(chr->unk9C0->index)].flags & 0x40000000) {
                chr->unk9C0 = 0;
                sub_17570(chr, 4);
                return;
            }
            scriptSetState(chr, 1);
            g_pathNodes[sub_9CC40(chr->unk9C0->index)].flags |= 0x40000000;
        } else {
            int node;
            if (!chr->unkC14 && !(chr->def->unk00 & 0x100) && !(chr->flagsAB0 & 0x80000)) {
                chr->unk9C0 = 0;
                sub_17570(chr, 4);
                return;
            }
            node = chr->node;
            if (g_pathNodes[node].flags & 0x40000000) {
                chr->unk9C0 = 0;
                sub_17570(chr, 4);
                return;
            }
            g_pathNodes[node].flags |= 0x40000000;
            chr->unk9C0 = pathFindPickupNode(sub_9A4C0(node));
            chr->aimed = 1.0f;
            if (chr->unkC14)
                scriptSetState(chr, 2);
            else
                scriptSetState(chr, 1);
        }
        if (chr->flagsAB0 & 0x80000)
            prop->roomNum = sub_C3C50(&prop->pos, 0.1f, 0.1f);
        break;
    case 1:
        if (chr->target && sub_161730(prop, &chr->target->pos, chr->unk9BC)) {
            if (seen) {
                chr->flags28 &= ~0x40000;
                chr->flags28 |= 2;
            }
        } else
            chr->flags28 |= 0x40000;
        sub_15B1B0(prop, 1);
        sub_1594E0(prop);
        sub_15D500(prop, sub_9CC40(chr->unk9C0->id));
        sub_15CD00(prop);
        sub_15F0D0(prop);
        if (chr->unkC14) {
            scriptSetState(chr, 2);
            chr->flags28 &= ~2;
            if (seen)
                chr->aimed = 1.0f;
        }
        break;
    case 2:
        if (seen) {
            chr->unk9DC = 0;
            sub_B6140(chr->unkC14, 0, 0, 0, &chr->aim);
            scriptSetState(chr, 3);
        } else {
            if (dword_7A3500 == chr->index)
                for (i = 0; i < g_numPlayers; i++)
                    if (DIST_SQ(prop, g_players[i].prop) < 49.0f)
                        chr->target = g_players[i].prop;
            if (!chr->target || chr->target->health <= 0.0f)
                chr->target = sub_15A540(prop, g_players[0].prop, 0);
        }
        break;
    case 3:
        if (seen) {
            float turn = sub_2661F0(&from, &chr->target->pos, 0.0f);
            if (!sub_2662E0(chr->unkC14, turn)) {
                sub_17570(chr, 4);
                return;
            }
            if (chr->unk9DC > 0 && unit->unk1C4 <= 0.0f) {
                unit->room = prop->roomNum;
                chr->flags28 |= 2;
            }
        } else
            scriptSetState(chr, 5);
        break;
    case 4:
        if (seen) {
            float turn = sub_2661F0(&from, &chr->target->pos, 0.0f);
            if (!sub_2662E0(chr->unkC14, turn)) {
                sub_17570(chr, 4);
                return;
            }
            if (unit->unk1C4 <= 0.0f) {
                unit->room = prop->roomNum;
                chr->flags28 |= 2;
            }
        } else
            scriptSetState(chr, 5);
        break;
    case 5:
        if (chr->flagsAB0 & 0x80000) {
            sub_17570(chr, 0x80000);
            return;
        }
        if (seen) {
            scriptSetState(chr, 3);
            return;
        }
        if (unit->unk1C4 <= 0.0f) {
            float step = dt * 75.0f;
            unit->unk4C = mathWrapLerp(unit->unk4C, SINE(dword_7DE318 * 0.03f) * 0.001f, step, -180.0f, 180.0f);
            unit->unk50 = mathWrapLerp(unit->unk50, SINE(dword_7DE318 * 0.05f) * 4.0f, step, 0.0f, 360.0f);
            unit->room = prop->roomNum;
            chr->flags28 |= 2;
        }
        if (chr->stateTime > 20.0f)
            scriptSetState(chr, 2);
        break;
    }
}

static __forceinline void aimAnim(Prop *prop, Chr *chr)
{
    if (g_animFlags[g_animIndex[prop->obj->slot[0].anim]] & 0x100) {
        chr->flags28 &= ~0x40000;
        if (prop->obj->unk0D0 & 1)
            sub_5C1C0(prop->obj, 2, 0.4f);
    }
}

static __forceinline int wasHit(Chr *chr)
{
    return chr->unkB4C < 0.2f || chr->unkB44 < 0.5f;
}

/* script: stands where it was put and shoots */
void sub_26C0E0(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = scriptUpdate(chr);
    if (seen)
        sub_267FF0(0, prop, chr->target->chr->node);
    if (!chr->target)
        chr->target = sub_15A540(prop, g_players[0].prop, 0);
    switch (chr->state) {
    case 3:
        if ((chr->flags28 & 0x1000) && !(chr->flags28 & 0x10000) && !seen && !(chr->flags28 & 0x40000000)) {
            int since = dword_7DE318 - sub_12FE0(chr->target->chr->index, chr->index);
            if (since > (16 - chr->unkB04) * 60) {
                sub_17570(chr, 4);
                return;
            }
        }
        if (chr->def->unk00 & 0x1000000) {
            int alarm = sub_160E80(chr->unkBEC);
            if (seen || alarm)
                chr->unkB34 = 0.0f;
            if (chr->unkB34 > 10.0f) {
                chr->unkAC8 = -1;
                chr->step = 0;
                chr->flags28 &= ~0x10400;
                sub_17570(chr, 0x1000000);
                return;
            }
        }
        sub_27C9A0(prop);
        if (chr->flags28 & 0x8000000) {
            int hit = 0;
            if (chr->target->chr->unkB4C < 0.2f)
                hit = 1;
            else if (chr->target->chr->unkB44 < 0.5f)
                hit = 1;
            else if (g_chrs[dword_7A3500].unkB4C < 0.2f)
                hit = 1;
            else if (g_chrs[dword_7A3500].unkB44 < 0.5f)
                hit = 1;
            if (chr->target && seen && (hit || sub_161730(prop, &chr->target->pos, chr->unk9BC))) {
                aimAnim(prop, chr);
                sub_158DB0(prop, 0);
                chr->flags28 |= 2;
            } else {
                if (S32(chr, 0xACC))
                    sub_159300(prop, ((PathNode *)S32(chr, 0xACC))->heading, 0);
                else
                    sub_159300(prop, chr->unk67C->heading, 0);
                chr->flags28 |= 0x40000;
                sub_5C1C0(prop->obj, 2, 0.4f);
            }
        } else {
            aimAnim(prop, chr);
            sub_158DB0(prop, 0);
            if (seen)
                chr->flags28 |= 2;
        }
        if (chr->index == dword_7A3500 && chr->def->findTarget) {
            Prop *target = chr->def->findTarget(prop);
            if (target)
                chr->target = target;
        }
        break;
    case 1:
        chr->target = chr->unkAE8;
        sub_27C9A0(prop);
        aimAnim(prop, chr);
        sub_158DB0(prop, 0);
        if (seen)
            chr->flags28 |= 2;
        if (chr->target->health <= 0.0f)
            scriptSetState(chr, 0);
        break;
    case 0:
        chr->unkB34 = 0.0f;
        if (chr->flagsAB0 & 0x100000)
            prop->pos.y = chr->floorHeight = chr->unkB70 = sub_C3E60(&prop->pos, dword_53A3C8[chr->type48].unk1C, dword_53A3C8[chr->type48].unk24, 0, 0, 0);
        chr->unk030.x = prop->pos.x;
        chr->unk030.y = prop->pos.y;
        chr->unk030.z = prop->pos.z;
        sub_15B1B0(prop, 4);
        chr->unkAE8 = 0;
        if (chr->def->flags & 0x40) {
            Prop *target = propFindByName(chr->def->target);
            if (target->health > 0.0f)
                chr->unkAE8 = target;
        }
        if (chr->unkAE8)
            scriptSetState(chr, 1);
        else
            scriptSetState(chr, 3);
        break;
    }
}

void sub_26C5E0(Prop *prop)
{
    Chr *chr = prop->chr;
    sub_15B1B0(prop, 4);
    if ((prop->room & 0xFFFF) || ((chr->def->flags & 0x400) && sub_160E80(chr->unkBEC)))
        sub_267CA0(prop);
}

void sub_26C630(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = sub_15FE00(prop, 1);
    if (!seen && (chr->def->flags & 0x400) && chr->index == dword_7A3500)
        seen = sub_160E80(chr->unkBEC);
    sub_15B1B0(prop, 4);
    if (chr->def->findTarget) {
        chr->target = chr->def->findTarget(prop);
        seen = 2;
    }
    chr->unk030.x = prop->pos.x;
    chr->unk030.y = prop->pos.y;
    chr->unk030.z = prop->pos.z;
    if ((chr->flags28 & 0x80) && sub_15E120(chr, 1)) {
        sub_17570(chr, chr->flagsAB8);
        chr->flagsAB8 = 0;
        sub_267FF0(0, prop, chr->target->chr->node);
    } else if (seen) {
        if (chr->def->anim4C == -1) {
            sub_17570(chr, chr->flagsAB8);
            chr->flagsAB8 = 0;
        } else
            sub_17570(chr, (__int64)0x800 << 32);
        if (seen == 1)
            sub_267FF0(0, prop, chr->target->chr->node);
        else
            sub_267FF0(0, prop, chr->node);
    } else {
        __int64 flags = chr->flagsAB8;
        if ((flags & ((__int64)0x4000001 << 32)) || chr->def->team == 'ECIV' || chr->def->team == 'OCIV') {
            sub_17570(chr, flags);
            chr->flagsAB8 = 0;
        } else
            sub_267D50(prop);
    }
}

/* hit by a projectile that explodes: does it fall near enough. NOTE: without a projectile the original compares a number it has not set and reads address 0 */
void sub_26C7E0(Prop *prop, Projectile *p)
{
    Chr *chr = prop->chr;
    float range, dist;
    if (sub_15C310(prop, 1004, (int)p, 0))
        return;
    range = 10.0f;
    sub_26A5F0(prop, p, &dist, 0, 0);
    if (p->type == 14)
        range = 7.0f;
    if (dist < range * range) {
        S32(chr, 0xAEC) = (int)p;
        sub_17570(chr, 0x80000000);
    } else {
        chr->noiseTick = dword_7DE318;
        chr->unkB64 = p->type;
    }
    if (!sub_45540(chr->unkE8C))
        sub_164920((char *)prop);
}

/* warn the characters near a projectile */
void sub_26C9A0(Projectile *p, int always)
{
    int i;
    if (p->target && p->target->index >= g_numPlayers)
        return;
    if (p->unk108 && !p->unk108->player)
        return;
    for (i = g_numPlayers; i < dword_74C37C; i++) {
        Chr *chr = dword_7A3580[i];
        Prop *prop = chr->prop;
        if (!(chrFlags(chr) & 0x27FE7FFC078B403) && !(chr->flags24 & 8) && chr->type48 != 81 && !sub_278040(chr)
            && !sub_D6D00(chr->type48) && !sub_D6DD0(chr->type48) && !sub_D6DC0(chr->type48) && !sub_D6EC0(chr->type48)) {
float z = prop->pos.z - p->unk01C.z, y = prop->pos.y - p->unk01C.y, x = prop->pos.x - p->unk01C.x;
 float dist = (x * x) + (y * y) + (z * z);
            if (!(dist > 225.0f) && (sub_161630(prop, &p->unk01C, 0.7f) || (always && !(dist > 16.0f))))
                sub_26C7E0(prop, p);
        }
    }
}
