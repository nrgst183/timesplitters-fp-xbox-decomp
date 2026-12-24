/* 0x2A0D10 - 0x2A5DE5, characters that shoot from behind cover: names and meanings are guesses */
#include "../j/chrscript.h"
#include "model.h"
#include "weapons.h"
#include "maths.h"
#include "physics.h"
#include "actors.h"
#include "random.h"
#include "cpu.h"
#include "sqrt.h"
#include "state.h"
#include <math.h>
#include <string.h>
#include "chrcalls.h"
#include "level.h"
#include "paths.h"

int  sub_161A30(PathNode *node, Vec3 *pos, float minDot);

/* animations, a pair for Chr 0x9E0 = 1 and the rest */
extern int dword_5208D8, dword_5208DC, dword_5208E0, dword_5208E4, dword_5208E8, dword_5208EC, dword_5208F0, dword_5208F4, dword_5208F8, dword_5208FC, dword_520900, dword_520904, dword_520908, dword_52090C;

/* the same for the two scripts 0x2A29B0 and 0x2A4120, one row for each step */
extern int dword_520910[][2];
extern int dword_5209E8[][2], dword_520A18[][2];    /* by angle, 0x2A1910 */
#define SIDE(chr, n)   ((chr)->unk9E0i == 1 ? dword_520910[n][0] : dword_520910[n][1])
#define SIDE_GT(chr, n) ((chr)->unk9E0i > 0 ? dword_520910[n][0] : dword_520910[n][1])

#define SQ(x) ((x) * (x))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define RANDOM_RANGE(lo, hi) ((syncRand() * 2.3283064e-10f) * ((hi) - (lo)) + (lo))
#define RANDOM_ROUND(lo, hi) ((int)((syncRand() * 2.3283064e-10f) * ((hi) - (lo)) + 0.5f) + (lo))

static __inline float absFloat(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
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

/* frames left of the animation it plays */
static __forceinline int framesLeft(Prop *prop)
{
    int frame;
    AnimSlot *slot = &prop->obj->slot[0];
    AnimHeader *anim = g_animHeaders[slot->index];
    animSlotGetFrames(slot, &frame, 0);
    return anim->unk0C - frame;
}

static __forceinline float wrap180(float x)
{
    while (x <= -180.0f)
        x += 360.0f;
    while (x > 180.0f)
        x -= 360.0f;
    return x;
}

/* turn it so that it faces its target when its animation ends; left and right: degrees to add for the side it comes out on */
static void sub_2A0D10(Prop *prop, float left, float right)
{
    Chr *chr = prop->chr;
    int frames = framesLeft(prop);
    float turn = sub_2661F0(&prop->pos, &chr->target->pos, chr->unk9C0->heading);
    if (chr->unk9E0i == -1)
        turn += left;
    else
        turn += right;
    turn = MAX(-30.0f, MIN(30.0f, turn));
    turn = wrap180(chr->unk9C0->heading + turn - prop->heading);
    if (frames > 0)
        turn /= frames;
    prop->unk0C4 += turn;
}

/* the same towards the heading of the node */
static void sub_2A0E20(Prop *prop)
{
    Chr *chr = prop->chr;
    int frames = framesLeft(prop);
    float turn = wrap180(chr->unk9C0->heading - prop->heading);
    if (frames > 0)
        turn /= frames;
    prop->unk0C4 += turn;
}

/* the ways out of a cover: 2 and 4 a neighbour in front to the right or left, 8 and 0x10 another cover beside it */
static int sub_2A0ED0(PathNode *node)
{
    int nodes[20];
    int i, count;
    PathNode *self = sub_9CCA0(node->index);
    int result = 0;
    count = sub_9D9E0(pathGetNodeNum(self), nodes, 20, 0x1C0020, 0);
    for (i = 0; i < count; i++) {
        int near = nodes[i];
        float angle = sub_2661F0(&node->pos, &g_pathNodes[near].pos, node->heading);
        if (angle > 30.0f && angle < 60.0f)
            result |= 2;
        else if (angle > -60.0f && angle < -30.0f)
            result |= 4;
        else if (pathGetNode(near)->flags & 0x30000) {
            PathNode *cover = pathFindPickupNode(sub_9A4C0(near));
            angle = sub_2661F0(&node->pos, &cover->pos, node->heading);
            if (angle > 88.0f && angle < 92.0f)
                result |= 8;
            else if (angle < -88.0f && angle > -92.0f)
                result |= 0x10;
        }
    }
    return result;
}

/* the free covers it can change to from this one, with the angle (1, 5, 30, 45, 60 or 90, negative to the left); returns their number */
static int sub_2A1010(PathNode *node, int (*found)[2], int max)
{
    int nodes[20], others[20];
    int i, j, count, num;
    PathNode *self = sub_9CCA0(node->index);
    int n = 0;
    count = sub_9D9E0(pathGetNodeNum(self), nodes, 20, 0x1C0020, 0);
    for (i = 0; i < count; i++) {
        int near = nodes[i];
        float angle = sub_2661F0(&node->pos, &g_pathNodes[near].pos, node->heading);
        if (absFloat(angle) > 30.0f && absFloat(angle) < 60.0f) {
            num = sub_9D9E0(near, others, 20, 0x1C0020, 0);
            for (j = 0; j < num; j++) {
                if ((pathGetNode(others[j])->flags & 0x30000) && !(pathGetNode(others[j])->flags & 0x40000000)) {
                    float turn = sub_2661F0(&g_pathNodes[near].pos, &g_pathNodes[others[j]].pos, node->heading);
                    if (absFloat(turn) > -35.0f && absFloat(turn) < 88.0f) {
                        if (turn < 5.0f)
                            found[n][1] = 1;
                        else if (turn < 20.0f)
                            found[n][1] = 5;
                        else if (turn < 37.0f)
                            found[n][1] = 30;
                        else if (turn < 52.0f)
                            found[n][1] = 45;
                        else
                            found[n][1] = 60;
                        if (angle < 0.0f)
                            found[n][1] = -found[n][1];
                        found[n][0] = others[j];
                        n++;
                        if (n == max)
                            break;
                    }
                }
            }
        } else if ((pathGetNode(near)->flags & 0x30000) && !(pathGetNode(near)->flags & 0x40000000)) {
            PathNode *cover = pathFindPickupNode(sub_9A4C0(near));
            angle = sub_2661F0(&node->pos, &cover->pos, node->heading);
            if (absFloat(angle) > 88.0f && absFloat(angle) < 92.0f) {
                found[n][0] = near;
                found[n][1] = angle > 0.0f ? 90 : -90;
                n++;
                if (n == max)
                    break;
            }
        }
    }
    return n;
}

/* is what the node hides behind still there? 1 when it needs nothing */
int sub_2A1370(PathNode *node)
{
    PathNode *at = pathFindPickupNode(node->id);
    int num = pathGetNodeNum(node);
    int result = 0;
    int i, count;
    Prop **list;
    if (!(node->flags & 0x40000))
        return 1;
    count = dword_7B54E0[node->room];
    list = dword_7B5F00[node->room];
    for (i = 0; i < count; i++) {
        Prop *p = list[i];
        if (S32(p, 0x110) == num) {
            result = 1;
            if (p->body && (bodyGetFlags(p->body) & 0x800100)) {
                if (SQ(p->pos.x - at->pos.x) + SQ(p->pos.z - at->pos.z) > SQ(node->flags & 0x20000 ? 1.5f : 2.0f) || !sub_161A30(at, &p->pos, 0.866f))
                    return 0;
            }
        }
    }
    return result;
}

/* the state of a character behind cover, or the one before while it goes from one to the other */
static __forceinline int coverState(Chr *chr, int between)
{
    int state = chr->state;
    if (state == between)
        state = chr->prevState;
    return state;
}

static __forceinline void normalize(Vec3 *v)
{
    float sq = (v->x * v->x) + (v->y * v->y) + (v->z * v->z);
    if (sq > 1e-7f) {
        float inv = divSqrt(1.0f, sq);
        v->x = inv * v->x;
        v->y = inv * v->y;
        v->z = inv * v->z;
    }
}

static __forceinline float clampFloat(float x, float lo, float hi) { return MAX(lo, MIN(hi, x)); }
static __forceinline float angleOf(float x) { return (float)acos(MAX(-1.0f, MIN(1.0f, x))); }
/* about its target: whether that aims at it (within 10 degrees), the distance, the angle from the heading of the cover, and the
   angle at which it has to leave, 40 to 45 degrees by the distance */
static void sub_2A14B0(Prop *prop, int *aimed, float *dist, float *angle, float *limit)
{
    Chr *chr = prop->chr;
    if (aimed) {
        Prop *target = chr->target;
        Vec3 aim, to;
        float dot;
        aim.x = target->chr->unkB88.x - target->pos.x;
        aim.y = target->chr->unkB88.y - target->pos.y;
        aim.z = target->chr->unkB88.z - target->pos.z;
        to.x = prop->pos.x - target->pos.x;
        to.y = prop->pos.y - target->pos.y;
        to.z = prop->pos.z - target->pos.z;
        normalize(&aim);
        normalize(&to);
        dot = aim.x * to.x + aim.z * to.z;
        *aimed = (float)acos(MAX(-1.0f, MIN(1.0f, dot))) < 0.17453294f;
    }
    if (dist)
        *dist = mathSqrt(SQ(prop->pos.x - chr->target->pos.x) + SQ(prop->pos.z - chr->target->pos.z));
    if (angle)
        *angle = sub_2661F0(&chr->unk9C0->pos, &chr->target->pos, chr->unk9C0->heading);
    if (limit) {
        float far = *dist - 5.0f;
        far = MAX(0.0f, MIN(20.0f, far));
        *limit = far * 0.25f + 40.0f;
    }
}

/* does it have to leave its cover? */
static int sub_2A16D0(Prop *prop, float angle, float dist, int seen, float limit)
{
    Chr *chr = prop->chr;
    if (!sub_2A1370(sub_9CCA0(chr->unk9C0->index)))
        return 1;
    if (absFloat(angle) > limit) {
        if ((seen && absFloat(angle) < 90.0f) || chr->target->chr->unkB4C < 0.2f || chr->target->chr->unkB44 < 0.5f || dist < 2.0f)
            return 1;
    } else if (dist < 5.0f)
        return 1;
    return 0;
}

/* the side to come out on: 1 right, -1 left, 0 none; from the ways of 0x2A0ED0 */
static int sub_2A17B0(Prop *prop, float angle, int near)
{
    Chr *chr = prop->chr;
    int result = 0;
    int right, left;
    if (near) {
        right = 2;
        left = 4;
    } else {
        right = 0xA;
        left = 0x14;
    }
    if (absFloat(angle) > 90.0f) {
        if (chr->unk9DC & right)
            result = 1;
        if ((!result || RANDOM_ROUND(0, 1) == 1) && (chr->unk9DC & left))
            result = -1;
    } else if (angle > 0.0f) {
        if (chr->unk9DC & right)
            result = 1;
        else if (chr->unk9DC & left)
            result = -1;
    } else {
        if (chr->unk9DC & left)
            result = -1;
        else if (chr->unk9DC & right)
            result = 1;
    }
    return result;
}

static __forceinline int randomRound(int lo, int hi)
{
    float f = randomFloat();
    float range = (float)(hi - lo);
    return (int)(f * range + 0.5f) + lo;
}

/* choose one of the entries from first on by their weights, -1 none */
static __forceinline int pickByWeight(int *weights, int first, int count)
{
    int i, pick;
    int total = 0, sum = 0;
    for (i = first; i < count; i++)
        total += weights[i];
    pick = randomRound(1, total);
    for (i = first; i < count; i++) {
        sum += weights[i];
        if (pick <= sum)
            return i;
    }
    return -1;
}

static int sub_2A1880(int *weights, int first, int count)
{
    int i = pickByWeight(weights, first, count);
    if (i == -1)
        i = 0;
    return i;
}

/* the animation for going to another cover at an angle */
static int sub_2A1910(int angle, int first)
{
    int row = 6;
    int size = angle;
    if (size < 0)
        size = -size;
    switch (size) {
    case 90: row = 0; break;
    case 60: row = 1; break;
    case 45: row = 2; break;
    case 30: row = 3; break;
    case 5:  row = 4; break;
    case 1:  row = 5; break;
    }
    if (first) {
        if (size > 0)
            return dword_5209E8[row][0];
        return dword_5209E8[row][1];
    }
    if (size > 0)
        return dword_520A18[row][0];
    return dword_520A18[row][1];
}

/* time to go back behind the cover? */
static int sub_2A1A00(Prop *prop, int aimed, float angle)
{
    Chr *chr = prop->chr;
    int result = 0;
    if (chr->unkB30 > 8.0f)
        result = 1;
    else if (absFloat(angle) < 90.0f) {
        if ((aimed && chr->unkB30 > 5.0f) || (chr->unk9E0i == 1 && angle < -1.0f) || (chr->unk9E0i == -1 && angle > 1.0f))
            result = 1;
    }
    return result;
}

/* time to shoot again? */
static int sub_2A1A90(Prop *prop, int seen, float angle)
{
    Chr *chr = prop->chr;
    int result = 0;
    if (seen && absFloat(angle) < 90.0f && chr->unkB30 >= chr->unkAA0)
        result = 1;
    return result;
}

/* when the animation of coming out has ended: play the one that goes back */
int sub_2A1AE0(Prop *prop)
{
    Chr *chr = prop->chr;
    if (chr->flags10 & 0x20000) {
        switch (coverState(chr, 10)) {
        case 7:
        case 8:
            sub_5F460(prop, chr->unk9E0i == 1 ? dword_5208E8 : dword_5208EC, 0.0f, 1.0f);
            return 1;
        case 9:
        case 10:
            if (chr->unkB30 > 3.0f)
                return 0;
            sub_5F460(prop, chr->unk9E0i == 1 ? dword_5208E8 : dword_5208EC, 0.0f, 1.0f);
            return 1;
        }
    } else if (chr->flags10 & 0x40000) {
        switch (coverState(chr, 12)) {
        case 8:
        case 9:
            sub_5F460(prop, chr->unk9E0i == 1 ? dword_520900 : dword_520904, 0.0f, 1.0f);
            return 1;
        case 11:
        case 12:
            if (chr->unkB30 > 3.0f)
                return 0;
        case 4:
        case 5:
            sub_5F460(prop, chr->unk9E0i == 1 ? dword_520908 : dword_52090C, 0.0f, 1.0f);
            return 1;
        }
    }
    return 0;
}

/* can it hide at this node from its target? */
static int sub_2A1DA0(PathNode *node, Prop *prop)
{
    Chr *chr = prop->chr;
    if (!node)
        return 0;
    if (!(node->flags & 0x800))
        return 0;
    else {
        float dist;
        if (!chr->target)
            return 0;
        if (!(sub_9CCA0(node->index)->flags & 0x30000))
            return 0;
        if ((sub_9CCA0(node->index)->flags & 0x40000000) && (!chr->unk9C0 || chr->unk9C0->id != node->id))
            return 0;
        if (SQ(node->pos.x - prop->pos.x) + SQ(node->pos.z - prop->pos.z) > 2.0f
            && absFloat(sub_2661F0(&node->pos, &prop->pos, node->heading)) < 75.0f)
            return 0;
        dist = SQ(node->pos.x - chr->target->pos.x) + SQ(node->pos.z - chr->target->pos.z);
        if (dist < 40.0f)
            return 0;
        if (absFloat(sub_2661F0(&node->pos, &chr->target->pos, node->heading)) > (mathClamp(dist - 40.0f, 0.0f, 400.0f) * 0.0025f) * 30.0f + 40.0f)
            return 0;
        return sub_2A1370(sub_9CCA0(node->index)) != 0;
    }
}

/* go to the cover */
void sub_2A1F30(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = scriptUpdate(chr);
    if (seen)
        chr->unkB34 = 0.0f;
    if ((dword_7A3500 == chr->index && !sub_2A1DA0(chr->unk9C0, prop)) || !chr->unk9C0) {
        sub_17570(chr, 4);
        return;
    }
    switch (chr->state) {
    case 0:
        g_pathNodes[sub_9CC40(chr->unk9C0->index)].flags |= 0x40000000;
        SCRIPT_GO_TO(chr, sub_9CC40(chr->unk9C0->id));
        scriptSetState(chr, 1);
        sub_15CD00(prop);
        break;
    case 1: {
        float dist = SQ(prop->pos.x - chr->unk9C0->pos.x) + SQ(prop->pos.y - chr->unk9C0->pos.y) + SQ(prop->pos.z - chr->unk9C0->pos.z);
        if (!modelIsPlaying(prop, 1520) && !modelIsPlaying(prop, 1521) && !modelIsPlaying(prop, 1522))
            sub_5F460(prop, 1520, 0.333f, 1.0f);
        if (modelIsPlaying(prop, 1520))
            sub_15D500(prop, sub_9CC40(chr->unk9C0->id));
        else {
            chr->unk030.x = chr->unk9C0->pos.x;
            chr->unk030.y = chr->unk9C0->pos.y;
            chr->unk030.z = chr->unk9C0->pos.z;
            sub_15D470(prop);
        }
        sub_15CD00(prop);
        chr->flags28 |= 2;
        lowerWeapon(prop, chr);
        if (chr->flags28 & 1) {
            scriptPutAside(chr);
            sub_17570(chr, 32);
            return;
        }
        if (dist <= 0.6f) {
            if (g_pathNodes[sub_9CC40(chr->unk9C0->index)].flags & 0x20000)
                sub_17570(chr, 0x40000);
            else
                sub_17570(chr, 0x20000);
            chr->flags28 &= ~0x40000;
        }
        break;
    }
    }
}

/* hit while behind the cover: play an animation for the part of the body */
static int sub_2A1C10(Prop *prop, int part)
{
    Chr *chr = prop->chr;
    if (chr->flags10 & 0x10000) {
        sub_5F460(prop, 1434, 0.0f, 1.0f);
        return 1;
    }
    if (chr->flags10 & 0x20000) {
        switch (coverState(chr, 10)) {
        case 7:
        case 8:
            if (part == 4)
                sub_5F460(prop, chr->unk9E0i == 1 ? dword_5208D8 : dword_5208DC, 0.0f, 1.0f);
            else
                sub_5F460(prop, chr->unk9E0i == 1 ? dword_5208E0 : dword_5208E4, 0.0f, 1.0f);
            return 1;
        case 9:
        case 10:
            if (chr->unkB30 > 3.0f)
                sub_5F460(prop, 1434, 0.0f, 1.0f);
            else if (part == 4)
                sub_5F460(prop, chr->unk9E0i == 1 ? dword_5208D8 : dword_5208DC, 0.0f, 1.0f);
            else
                sub_5F460(prop, chr->unk9E0i == 1 ? dword_5208E0 : dword_5208E4, 0.0f, 1.0f);
            return 1;
        }
    } else if (chr->flags10 & 0x40000) {
        switch (coverState(chr, 12)) {
        case 8:
        case 9:
            sub_5F460(prop, chr->unk9E0i == 1 ? dword_5208F0 : dword_5208F4, 0.0f, 1.0f);
            return 1;
        case 4:
        case 5:
            sub_5F460(prop, chr->unk9E0i == 1 ? dword_5208F8 : dword_5208FC, 0.0f, 1.0f);
            return 1;
        case 11:
        case 12:
            sub_5F460(prop, 1434, 0.0f, 1.0f);
            return 1;
        }
    }
    return 0;
}

/* what to do next, by weights: 0-5 from this cover, 6 and 7 go to another one, which is stored.
   The weights start at 0x01010101: a memset with 1 */
static int sub_2A2290(Prop *prop, int seen, float angle, float limit, float dist)
{
    Chr *chr = prop->chr;
    int weights[8];
    int i, pick, count;
    int found[10][2];
    memset(weights, 1, sizeof(weights));
    if (dist > 30.0f)
        weights[6] += 4;
    else if (dist > 23.0f)
        weights[6] += 2;
    else if (dist < 15.0f)
        weights[6] -= 1;
    if (chr->prevState != 3)
        weights[0] += 6;
    if (absFloat(angle) > limit) {
        weights[6]++;
        weights[2]--;
        weights[1]--;
        weights[4] += 3;
        weights[3] += 3;
    } else if (seen) {
        weights[2] += 3;
        weights[7] -= 2;
        weights[6] -= 2;
        weights[3]++;
        weights[4] += 2;
        weights[0]--;
        weights[1] += 2;
        weights[5] += 2;
    } else {
        weights[2] += 3;
        weights[4] += 3;
        weights[3] += 3;
    }
    if (!(chr->unk9DC & 6)) {
        weights[4] = 0;
        weights[5] = 0;
    }
    if (weights[5] > 0 && (!(chr->def->flags & 4) || dist < 10.0f))
        weights[5] = 0;
    for (i = 0; i < 8; i++)
        if (weights[i] < 0)
            weights[i] = 0;
    pick = sub_2A1880(weights, 0, 8);
    if (pick >= 6) {
        count = sub_2A1010(chr->unk9C0, found, 10);
        for (i = 0; i < count; i++) {
            PathNode *node = pathFindPickupNode(pathGetNode(found[i][0])->id);
            if ((pick != 7 || found[i][1] == 90 || found[i][1] == -90) && sub_2A1DA0(node, prop)) {
                float other = sub_2661F0(&node->pos, &chr->target->pos, node->heading);
                if (absFloat(angle) > absFloat(other + 5.0f) || !RANDOM_ROUND(0, 5)) {
                    chr->unk9E0i = found[i][1];
                    chr->unk9C0 = node;
                    return pick;
                }
            }
        }
        return sub_2A1880(weights, 0, 6);
    }
    return pick;
}

/* the same for the higher kind of cover: 0-7 from this one, 8 and 9 go to another */
static int sub_2A2590(Prop *prop, int seen, float dist, float angle, float limit)
{
    int out = 0;
    Chr *chr = prop->chr;
    int weights[10];
    int found[10][2];
    int i, pick, count;
    if (modelIsPlaying(prop, SIDE(chr, 19)) || modelIsPlaying(prop, chr->unk9E0i == 1 ? dword_520900 : dword_520904) || modelIsPlaying(prop, 1426))
        out = 1;
    memset(weights, 1, sizeof(weights));
    if (dist > 30.0f)
        weights[8] += 4;
    else if (dist > 23.0f)
        weights[8] += 2;
    else if (dist < 15.0f)
        weights[8] -= 1;
    if (chr->prevState != 3)
        weights[0] += 6;
    if (absFloat(angle) > limit) {
        weights[3] += 4;
        weights[8]++;
        weights[1] -= 5;
        weights[6] = 0;
        weights[2] = 0;
        weights[5] -= 5;
    } else if (seen) {
        weights[8] -= 2;
        weights[9] -= 2;
        weights[1] += 4;
        weights[2]++;
        weights[3] += 2;
        weights[5] += 4;
        weights[6]++;
        weights[0]++;
        weights[7]++;
        weights[4]++;
    } else {
        weights[1] += 2;
        weights[5] += 2;
        weights[3]++;
        weights[7]++;
        weights[4]++;
    }
    if (out) {
        weights[1] = 0;
        weights[2] = 0;
        weights[3] = 0;
        weights[4] = 0;
        weights[8] = 0;
        weights[9] = 0;
        weights[7]++;
    } else {
        weights[4]++;
        weights[5] = 0;
        weights[6] = 0;
        weights[7] = 0;
    }
    if (weights[6] > 0 || weights[2] > 0) {
        if (!(chr->def->flags & 4)) {
            weights[6] = 0;
            weights[2] = 0;
        } else if (dist < 10.0f) {
            weights[6] = 0;
            weights[2] = 0;
        }
    }
    if (!(chr->unk9DC & 6)) {
        weights[4] = 0;
        weights[5] = 0;
        weights[6] = 0;
    }
    for (i = 0; i < 10; i++)
        if (weights[i] < 0)
            weights[i] = 0;
    pick = sub_2A1880(weights, 0, 10);
    if (pick >= 8) {
        count = sub_2A1010(chr->unk9C0, found, 10);
        for (i = 0; i < count; i++) {
            PathNode *node = pathFindPickupNode(pathGetNode(found[i][0])->id);
            if ((pick != 9 || found[i][1] == 90 || found[i][1] == -90) && sub_2A1DA0(node, prop)) {
                float other = sub_2661F0(&node->pos, &chr->target->pos, node->heading);
                if (absFloat(angle) > absFloat(other + 5.0f) || !RANDOM_ROUND(0, 5)) {
                    chr->unk9E0i = found[i][1];
                    chr->unk9C0 = node;
                    return pick;
                }
            }
        }
        return sub_2A1880(weights, 0, 8);
    }
    return pick;
}

/* stand at the cover, turned as its node is */
static __forceinline void holdStill(Prop *prop, Chr *chr)
{
    sub_159300(prop, chr->unk9C0->heading, 0);
    chr->flags28 &= ~0x60000;
    sub_5C1C0(prop->obj, 1, 0.4f);
}

/* the animations of leaving for another cover have ended, or it is there: walk on by the script for going to one */
static __forceinline void walkToCover(Prop *prop, Chr *chr)
{
    sub_9CCA0(chr->unk9C4->index)->flags &= ~0x40000000;
    sub_17570(chr, 0x10000);
}

/* the script behind a low cover */
void sub_2A29B0(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = sub_15E120(chr, 1);
    float dist, limit, angle;
    int aimed;
    takeNextState(chr);
    dist = limit = angle = 0.0f;
    aimed = 0;
    sub_15D470(prop);
    if (chr->index == dword_7A3500 && chr->unk9C0) {
        if (seen)
            sub_267FF0(0, prop, chr->target->chr->node);
        if (chr->index == dword_7A3500 && chr->def->findTarget) {
            Prop *target = chr->def->findTarget(prop);
            if (target)
                chr->target = target;
        }
        if (!chr->target) {
            sub_17570(chr, 0x200);
            return;
        }
        sub_2A14B0(prop, &aimed, &dist, &angle, &limit);
        if (sub_2A16D0(prop, angle, dist, seen, limit))
            scriptSetState(chr, 10);
    }
    switch (chr->state) {
    case 0: {
        __int64 flags = chr->def->unk00;
        if ((flags & 0x20000) && !chr->unk9C0) {
            if (flags & 0x800000)
                chr->unk9C0 = pathFindPickupNode(sub_9A4C0(chr->node));
            else {
                chr->unk9C0 = sub_160B80(chr);
                if (!(chr->unk9C0->flags & 0x800))
                    chr->unk9C0 = pathFindPickupNode(sub_9A4C0(chr->node));
            }
            g_pathNodes[sub_9CC40(chr->unk9C0->index)].flags |= 0x40000000;
            chr->unk030.x = chr->unk9C0->pos.x;
            chr->unk030.y = chr->unk9C0->pos.y;
            chr->unk030.z = chr->unk9C0->pos.z;
        }
        chr->unk9DC = sub_2A0ED0(chr->unk9C0);
        chr->unk9C4 = chr->unk9C0;
        if (!modelIsPlaying(prop, 1443))
            sub_5F460(prop, 1443, 0.333f, 1.0f);
        chr->unk030.x = chr->unk9C0->pos.x;
        chr->unk030.y = chr->unk9C0->pos.y;
        chr->unk030.z = chr->unk9C0->pos.z;
        chr->flags28 |= 0x20000;
        scriptSetState(chr, 1);
        sub_15CD00(prop);
        break;
    }
    case 1:
        if (SQ(prop->pos.x - chr->unk9C0->pos.x) + SQ(prop->pos.z - chr->unk9C0->pos.z) <= 0.1f)
            scriptSetState(chr, 2);
        else
            sub_266250(prop, chr->unk9C0, 0.05f);
        sub_159300(prop, chr->unk9C0->heading, 0);
        break;
    case 2:
        if (sub_59DD0(prop->obj)) {
            int pick;
            if (chr->index != dword_7A3500)
                sub_2A14B0(prop, &aimed, &dist, &angle, &limit);
            pick = sub_2A2290(prop, aimed, angle, limit, dist);
            if (pick >= 6) {
                int node = sub_9CC40(chr->unk9C0->index);
                SCRIPT_GO_TO(chr, node);
                pathGetNode(node)->flags |= 0x40000000;
            }
            chr->unkB30 = (syncRand() * 2.3283064e-10f) * 0.5f;
            switch (pick) {
            case 0:
                sub_5F460(prop, 1443, 0.0f, 1.0f);
                scriptSetState(chr, 3);
                break;
            case 1:
                sub_5F460(prop, 1450, 0.0f, 1.0f);
                scriptSetState(chr, 4);
                break;
            case 2:
                sub_5F460(prop, 1444, 0.0f, 1.0f);
                scriptSetState(chr, 6);
                break;
            case 3:
                sub_5F460(prop, 1453, 0.0f, 1.0f);
                chr->flags2C &= ~0x20000;
                chr->unkB30 = 0.0f;
                scriptSetState(chr, 5);
                break;
            case 4:
                chr->unk9E0i = sub_2A17B0(prop, angle, 1);
                sub_5F460(prop, SIDE(chr, 0), 0.0f, 1.0f);
                chr->unkB34 = 0.0f;
                scriptSetState(chr, 7);
                break;
            case 5:
                chr->unk9E0i = sub_2A17B0(prop, angle, 1);
                sub_5F460(prop, SIDE(chr, 0), 0.0f, 1.0f);
                chr->unkB34 = 0.0f;
                scriptSetState(chr, 8);
                break;
            case 6:
            case 7:
                sub_5F460(prop, SIDE_GT(chr, 0), 0.0f, 1.0f);
                scriptSetState(chr, 9);
                break;
            default:
                sub_17570(chr, 4);
            }
        }
        sub_266250(prop, chr->unk9C0, 0.01f);
        holdStill(prop, chr);
        break;
    case 3:
        if (chr->unkB30 >= 1.5f)
            scriptSetState(chr, 2);
        if (!modelIsPlaying(prop, 1443))
            sub_5F460(prop, 1443, 0.0f, 1.0f);
        sub_266250(prop, chr->unk9C0, 0.01f);
        holdStill(prop, chr);
        break;
    case 5:
        if (sub_59DD0(prop->obj) && !modelIsPlaying(prop, 1452))
            sub_5F460(prop, 1452, 0.333f, 1.0f);
        if (chr->unkB30 > 6.0f || ((chr->flags2C & 0x20000) && chr->unkB30 > 1.0f)) {
            sub_5F460(prop, 1451, 0.0f, 1.0f);
            chr->flags2C &= ~0x20000;
            scriptSetState(chr, 2);
        }
        sub_266250(prop, chr->unk9C0, 0.01f);
        holdStill(prop, chr);
        return;
    case 6:
        if (!modelIsPlaying(prop, 1444) && !modelIsPlaying(prop, 1445) && !modelIsPlaying(prop, 1446)) {
            if (off_4F9BAC[chr->gun[1].weapon].unk0C & 1)
                sub_5F460(prop, 1445, 0.333f, 1.0f);
            else
                sub_5F460(prop, 1446, 0.333f, 1.0f);
        } else if (sub_59DB0(prop, 1444)) {
            if (off_4F9BAC[chr->gun[1].weapon].unk0C & 1)
                sub_5F460(prop, 1445, 0.0f, 1.0f);
            else
                sub_5F460(prop, 1446, 0.0f, 1.0f);
        } else if (sub_59DB0(prop, 1445) || sub_59DB0(prop, 1446)) {
            chr->flags2C &= ~0x400;
            sub_5F460(prop, 1447, 0.0f, 1.0f);
            scriptSetState(chr, 2);
        }
        if (modelIsPlaying(prop, 1445) || modelIsPlaying(prop, 1446)) {
            chr->unkA90 = 0.0f;
            chr->flags2C |= 0x400;
        }
        sub_266250(prop, chr->unk9C0, 0.01f);
        holdStill(prop, chr);
        break;
    case 4:
        if (!modelIsPlaying(prop, 1450) && !modelIsPlaying(prop, 1449))
            sub_5F460(prop, 1449, 0.333f, 1.0f);
        else if (sub_59DB0(prop, 1450))
            sub_5F460(prop, 1449, 0.0f, 1.0f);
        if (chr->unkB30 > 8.0f) {
            sub_5F460(prop, 1448, 0.0f, 1.0f);
            scriptSetState(chr, 2);
        }
        sub_266250(prop, chr->unk9C0, 0.01f);
        holdStill(prop, chr);
        break;
    case 7:
        if (!modelIsPlaying(prop, SIDE(chr, 0)) && !modelIsPlaying(prop, SIDE(chr, 4)) && !modelIsPlaying(prop, SIDE(chr, 5))
            && !modelIsPlaying(prop, SIDE(chr, 6)) && !modelIsPlaying(prop, SIDE(chr, 7)) && !modelIsPlaying(prop, SIDE(chr, 8)))
            sub_5F460(prop, SIDE(chr, 5), 0.333f, 1.0f);
        if (sub_59DB0(prop, SIDE(chr, 0)))
            sub_5F460(prop, SIDE(chr, 4), 0.0f, 1.0f);
        else if (sub_59DB0(prop, SIDE(chr, 4)))
            sub_5F460(prop, SIDE(chr, 5), 0.0f, 1.0f);
        else if (sub_59DB0(prop, SIDE(chr, 6)) || sub_59DB0(prop, SIDE(chr, 7))) {
            if (!modelIsPlaying(prop, SIDE(chr, 8)))
                sub_5F460(prop, SIDE(chr, 5), 0.0f, 1.0f);
        } else if (sub_59DB0(prop, SIDE(chr, 8))) {
            sub_5F460(prop, SIDE(chr, 1), 0.0f, 1.0f);
            scriptSetState(chr, 2);
            chr->flags2C &= ~0x400;
            return;
        }
        if (modelIsPlaying(prop, SIDE(chr, 8)))
            sub_266250(prop, chr->unk9C0, 0.01f);
        else if (modelIsPlaying(prop, SIDE(chr, 5)) || modelIsPlaying(prop, SIDE(chr, 6)) || modelIsPlaying(prop, SIDE(chr, 7))) {
            chr->flags2C |= 0x400;
            if (chr->index != dword_7A3500)
                sub_2A14B0(prop, &aimed, 0, &angle, 0);
            if (seen)
                chr->unkB34 = 0.0f;
            else if (chr->unkB34 < 2.0f)
                seen = 1;
            if (sub_2A1A00(prop, aimed, angle)) {
                if (modelIsPlaying(prop, SIDE(chr, 6)) || modelIsPlaying(prop, SIDE(chr, 7)))
                    sub_5F460(prop, SIDE(chr, 8), 0.333f, 1.0f);
                else
                    sub_5F460(prop, SIDE(chr, 8), 0.0f, 1.0f);
            } else if (sub_2A1A90(prop, seen, angle)) {
                if (off_4F9BAC[chr->gun[1].weapon].unk0C & 1) {
                    sub_5F460(prop, SIDE(chr, 6), 0.0f, 1.0f);
                    chr->unkAA0 = chr->unkB30 + RANDOM_RANGE(0.3f, 0.8f);
                } else {
                    sub_5F460(prop, SIDE(chr, 7), 0.0f, 1.0f);
                    chr->unkAA0 = chr->unkB30 + RANDOM_RANGE(1.5f, 2.0f);
                }
            }
        }
        if (modelIsPlaying(prop, SIDE(chr, 4)))
            sub_2A0D10(prop, 12.0f, 0.0f);
        else if (modelIsPlaying(prop, SIDE(chr, 8)))
            sub_2A0E20(prop);
        else if (!modelIsPlaying(prop, SIDE(chr, 4)) && !modelIsPlaying(prop, SIDE(chr, 5)) && !modelIsPlaying(prop, SIDE(chr, 6))
                 && !modelIsPlaying(prop, SIDE(chr, 7)))
            sub_159300(prop, chr->unk9C0->heading, 0);
        break;
    case 8:
        if (!modelIsPlaying(prop, SIDE(chr, 0)) && !modelIsPlaying(prop, SIDE(chr, 2)) && !modelIsPlaying(prop, SIDE(chr, 9))
            && !modelIsPlaying(prop, SIDE(chr, 3)))
            sub_5F460(prop, SIDE(chr, 3), 0.333f, 1.0f);
        if (sub_59DB0(prop, SIDE(chr, 0)))
            sub_5F460(prop, SIDE(chr, 2), 0.0f, 1.0f);
        else if (sub_59DB0(prop, SIDE(chr, 2)))
            sub_5F460(prop, SIDE(chr, 9), 0.0f, 1.0f);
        else if (sub_59DB0(prop, SIDE(chr, 9))) {
            if (!modelIsPlaying(prop, SIDE(chr, 3)))
                sub_5F460(prop, SIDE(chr, 3), 0.0f, 1.0f);
        } else if (sub_59DB0(prop, SIDE(chr, 3))) {
            sub_5F460(prop, SIDE(chr, 1), 0.0f, 1.0f);
            scriptSetState(chr, 2);
            return;
        }
        if (modelIsPlaying(prop, SIDE(chr, 3)))
            sub_266250(prop, chr->unk9C0, 0.01f);
        else if (modelIsPlaying(prop, SIDE(chr, 9))) {
            if (chr->index != dword_7A3500)
                sub_2A14B0(prop, &aimed, 0, &angle, 0);
            if (seen)
                chr->unkB34 = 0.0f;
            if (sub_61570(prop, 0x200))
                sub_161D40(prop, 1, 0);
        }
        if (modelIsPlaying(prop, SIDE(chr, 2)))
            sub_2A0D10(prop, 0.0f, 0.0f);
        else if (modelIsPlaying(prop, SIDE(chr, 3)))
            sub_2A0E20(prop);
        else if (!modelIsPlaying(prop, SIDE(chr, 9)))
            sub_159300(prop, chr->unk9C0->heading, 0);
        break;
    case 9:
        if (chr->index != dword_7A3500)
            angle = sub_2661F0(&prop->chr->unk9C0->pos, &prop->chr->target->pos, prop->chr->unk9C0->heading);
        if (sub_59DD0(prop->obj)
            || SQ(prop->pos.x - chr->unk9C0->pos.x) + SQ(prop->pos.y - chr->unk9C0->pos.y) + SQ(prop->pos.z - chr->unk9C0->pos.z) <= 0.8f) {
            if (modelIsPlaying(prop, SIDE_GT(chr, 0)))
                sub_5F460(prop, SIDE_GT(chr, 2), 0.0f, 1.0f);
            else if (sub_59DB0(prop, SIDE_GT(chr, 2))) {
                sub_5F460(prop, sub_2A1910(chr->unk9E0i, 1), 0.0f, 1.0f);
                if (chr->unk9E0i < 10 && chr->unk9E0i > -10)
                    chr->unk9E0i = 0;
            } else {
                switch (chr->unk9E0i) {
                default:
                    if (!modelIsPlaying(prop, 1520))
                        sub_5F460(prop, 1520, 0.333f, 1.0f);
                    sub_159300(prop, chr->unk9C0->heading, 0);
                    break;
                case 90:
                    if (modelIsPlaying(prop, 1472))
                        sub_5F460(prop, 1521, 0.0f, 1.0f);
                    else
                        sub_5F460(prop, 1521, 0.333f, 1.0f);
                    break;
                case -90:
                    if (modelIsPlaying(prop, 1459))
                        sub_5F460(prop, 1522, 0.0f, 1.0f);
                    else
                        sub_5F460(prop, 1522, 0.333f, 1.0f);
                    break;
                }
                walkToCover(prop, chr);
            }
        }
        if (chr->stateTime > 0.5f && absFloat(angle) < 70.0f) {
            chr->flags28 |= 2;
            lowerWeapon(prop, chr);
        } else {
            chr->flags28 &= ~0x60000;
            sub_5C1C0(prop->obj, 1, 0.4f);
        }
        sub_15CD00(prop);
        break;
    case 10:
        if (chr->unkB44 > 0.3f)
            sub_2B02A0(prop);
        if (chr->stateTime > 0.3f && sub_59DD0(prop->obj)) {
            if (chr->unk9C4)
                sub_9CCA0(chr->unk9C4->index)->flags &= ~0x40000000;
            chr->unk9C0 = 0;
            if (seen)
                sub_17570(chr, 4);
            else
                sub_17570(chr, 8);
        }
        sub_15CD00(prop);
        break;
    }
}

/* the script behind a high cover, where it comes out at the side */
void sub_2A4120(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = sub_15E120(chr, 1);
    float dist, limit, angle;
    int aimed;
    takeNextState(chr);
    dist = limit = angle = 0.0f;
    aimed = 0;
    sub_15D470(prop);
    if (chr->index == dword_7A3500 && chr->unk9C0) {
        if (seen)
            sub_267FF0(0, prop, chr->target->chr->node);
        if (chr->index == dword_7A3500 && chr->def->findTarget) {
            Prop *target = chr->def->findTarget(prop);
            if (target)
                chr->target = target;
        }
        if (!chr->target) {
            sub_17570(chr, 0x200);
            return;
        }
        sub_2A14B0(prop, &aimed, &dist, &angle, &limit);
        if (sub_2A16D0(prop, angle, dist, seen, limit))
            scriptSetState(chr, 12);
    }
    switch (chr->state) {
    case 0: {
        __int64 flags = chr->def->unk00;
        if ((flags & 0x40000) && !chr->unk9C0) {
            if (flags & 0x800000)
                chr->unk9C0 = pathFindPickupNode(sub_9A4C0(chr->node));
            else {
                chr->unk9C0 = sub_160B80(chr);
                if (!(chr->unk9C0->flags & 0x800))
                    chr->unk9C0 = pathFindPickupNode(sub_9A4C0(chr->node));
            }
            if (!chr->unk9C0) {
                sub_17570(chr, 4);
                return;
            }
            g_pathNodes[sub_9CC40(chr->unk9C0->index)].flags |= 0x40000000;
            chr->unk030.x = chr->unk9C0->pos.x;
            chr->unk030.y = chr->unk9C0->pos.y;
            chr->unk030.z = chr->unk9C0->pos.z;
        }
        chr->unk9DC = sub_2A0ED0(chr->unk9C0);
        chr->unk9C4 = chr->unk9C0;
        if (!chr->unk9DC) {
            sub_17570(chr, 4);
            return;
        }
        chr->unk9E0i = sub_2A17B0(prop, angle, 0);
        if (!modelIsPlaying(prop, SIDE(chr, 10)))
            sub_5F460(prop, SIDE(chr, 10), 0.333f, 1.0f);
        chr->unk030.x = chr->unk9C0->pos.x;
        chr->unk030.y = chr->unk9C0->pos.y;
        chr->unk030.z = chr->unk9C0->pos.z;
        chr->flags28 |= 0x20000;
        scriptSetState(chr, 1);
        sub_159300(prop, chr->unk9C0->heading, 0);
        break;
    }
    case 1:
        if (SQ(prop->pos.x - chr->unk9C0->pos.x) + SQ(prop->pos.y - chr->unk9C0->pos.y) + SQ(prop->pos.z - chr->unk9C0->pos.z) <= 0.1f)
            scriptSetState(chr, 2);
        else
            sub_266250(prop, chr->unk9C0, 0.05f);
        sub_159300(prop, chr->unk9C0->heading, 0);
        break;
    case 2:
        if (sub_59DD0(prop->obj)) {
            int pick;
            if (dword_7A3500 != chr->index)
                sub_2A14B0(prop, &aimed, &dist, &angle, &limit);
            pick = sub_2A2590(prop, aimed, dist, angle, limit);
            if (pick >= 8) {
                int node = sub_9CC40(chr->unk9C0->index);
                SCRIPT_GO_TO(chr, node);
                pathGetNode(node)->flags |= 0x40000000;
            } else {
                switch (pick) {
                case 4:
                case 5:
                case 6:
                    chr->unk9E0i = sub_2A17B0(prop, angle, 1);
                    break;
                case 1:
                case 2:
                case 3:
                case 7:
                case 8:
                case 9:
                    chr->unk9E0i = sub_2A17B0(prop, angle, 0);
                    break;
                case 0:
                    break;
                default:
                    sub_17570(chr, 4);
                    return;
                }
                if (!chr->unk9E0i) {
                    sub_17570(chr, 4);
                    return;
                }
            }
            chr->unkB30 = (syncRand() * 2.3283064e-10f) * 0.5f;
            switch (pick) {
            case 0:
                scriptSetState(chr, 3);
                break;
            case 1:
                chr->unkAA0 = 0.0f;
                chr->unkB34 = 0.0f;
                sub_5F460(prop, SIDE(chr, 12), 0.0f, 1.0f);
                scriptSetState(chr, 4);
                break;
            case 3:
                sub_5F460(prop, SIDE(chr, 11), 0.0f, 1.0f);
                scriptSetState(chr, 6);
                break;
            case 4:
                sub_5F460(prop, SIDE(chr, 18), 0.0f, 1.0f);
                scriptSetState(chr, 7);
                break;
            case 5:
                chr->unkAA0 = 0.0f;
                chr->unkB34 = 0.0f;
                sub_5F460(prop, SIDE(chr, 20), 0.0f, 1.0f);
                scriptSetState(chr, 8);
                break;
            case 6:
                chr->unkAA0 = 0.0f;
                chr->unkB34 = 0.0f;
                sub_5F460(prop, SIDE(chr, 24), 0.0f, 1.0f);
                scriptSetState(chr, 9);
                break;
            case 2:
                chr->unkAA0 = 0.0f;
                chr->unkB34 = 0.0f;
                sub_5F460(prop, SIDE(chr, 16), 0.0f, 1.0f);
                scriptSetState(chr, 5);
                break;
            case 7:
                sub_5F460(prop, SIDE(chr, 26), 0.0f, 1.0f);
                scriptSetState(chr, 10);
                break;
            case 8:
            case 9:
                sub_5F460(prop, sub_2A1910(chr->unk9E0i, 1), 0.0f, 1.0f);
                if (chr->unk9E0i < 10 && chr->unk9E0i > -10)
                    chr->unk9E0i = 0;
                scriptSetState(chr, 11);
                break;
            default:
                sub_17570(chr, 4);
                return;
            }
        }
        sub_266250(prop, chr->unk9C0, 0.05f);
        holdStill(prop, chr);
        break;
    case 3:
        if (chr->unkB30 >= 1.0f)
            scriptSetState(chr, 2);
        if (sub_59DD0(prop->obj) && !modelIsPlaying(prop, SIDE(chr, 19)) && !modelIsPlaying(prop, SIDE(chr, 10))) {
            if (modelIsPlaying(prop, 1426))
                sub_5F460(prop, SIDE(chr, 19), 0.333f, 1.0f);
            else
                sub_5F460(prop, SIDE(chr, 10), 0.333f, 1.0f);
        }
        sub_266250(prop, chr->unk9C0, 0.01f);
        holdStill(prop, chr);
        break;
    case 6:
        if (sub_59DD0(prop->obj))
            scriptSetState(chr, 2);
        holdStill(prop, chr);
        break;
    case 4:
        if (!modelIsPlaying(prop, SIDE(chr, 12)) && !modelIsPlaying(prop, SIDE(chr, 13)) && !modelIsPlaying(prop, SIDE(chr, 14))
            && !modelIsPlaying(prop, SIDE(chr, 15)) && !modelIsPlaying(prop, SIDE(chr, 17)))
            sub_5F460(prop, SIDE(chr, 13), 0.333f, 1.0f);
        if (sub_59DB0(prop, SIDE(chr, 12)))
            sub_5F460(prop, SIDE(chr, 13), 0.0f, 1.0f);
        else if (sub_59DB0(prop, SIDE(chr, 14)) || sub_59DB0(prop, SIDE(chr, 15))) {
            if (!modelIsPlaying(prop, SIDE(chr, 17)))
                sub_5F460(prop, SIDE(chr, 13), 0.0f, 1.0f);
        } else if (sub_59DB0(prop, SIDE(chr, 17))) {
            sub_5F460(prop, SIDE(chr, 10), 0.0f, 1.0f);
            chr->flags2C &= ~0x400;
            scriptSetState(chr, 2);
            return;
        }
        if (modelIsPlaying(prop, SIDE(chr, 17)))
            sub_266250(prop, chr->unk9C0, 0.01f);
        else if (modelIsPlaying(prop, SIDE(chr, 13)) || modelIsPlaying(prop, SIDE(chr, 14)) || modelIsPlaying(prop, SIDE(chr, 15))) {
            chr->flags2C |= 0x400;
            if (chr->index != dword_7A3500)
                sub_2A14B0(prop, &aimed, 0, &angle, 0);
            if (seen)
                chr->unkB34 = 0.0f;
            else if (chr->unkB34 < 2.0f)
                seen = 1;
            if (sub_2A1A00(prop, aimed, angle)) {
                if (modelIsPlaying(prop, SIDE(chr, 14)) || modelIsPlaying(prop, SIDE(chr, 15)))
                    sub_5F460(prop, SIDE(chr, 17), 0.333f, 1.0f);
                else
                    sub_5F460(prop, SIDE(chr, 17), 0.0f, 1.0f);
            } else if (sub_2A1A90(prop, seen, angle)) {
                if (off_4F9BAC[chr->gun[1].weapon].unk0C & 1) {
                    sub_5F460(prop, SIDE(chr, 14), 0.0f, 1.0f);
                    chr->unkAA0 = chr->unkB30 + RANDOM_RANGE(0.3f, 0.8f);
                } else {
                    sub_5F460(prop, SIDE(chr, 15), 0.0f, 1.0f);
                    chr->unkAA0 = chr->unkB30 + RANDOM_RANGE(1.5f, 2.0f);
                }
            }
        }
        if (modelIsPlaying(prop, SIDE(chr, 12)))
            sub_2A0D10(prop, 0.0f, 0.0f);
        else if (modelIsPlaying(prop, SIDE(chr, 17)))
            sub_2A0E20(prop);
        return;
    case 5:
        if (!modelIsPlaying(prop, SIDE(chr, 16)) && !modelIsPlaying(prop, SIDE(chr, 10)))
            sub_5F460(prop, SIDE(chr, 10), 0.333f, 1.0f);
        if (sub_59DB0(prop, SIDE(chr, 16)) || sub_59DB0(prop, SIDE(chr, 10))) {
            sub_5F460(prop, SIDE(chr, 10), 0.0f, 1.0f);
            scriptSetState(chr, 2);
            return;
        }
        if (modelIsPlaying(prop, SIDE(chr, 10)))
            sub_266250(prop, chr->unk9C0, 0.01f);
        else if (modelIsPlaying(prop, SIDE(chr, 16))) {
            if (chr->index != dword_7A3500)
                sub_2A14B0(prop, &aimed, 0, &angle, 0);
            if (seen)
                chr->unkB34 = 0.0f;
            if (sub_61570(prop, 0x200))
                sub_161D40(prop, 1, 0);
        }
        sub_159300(prop, chr->unk9C0->heading, 0);
        break;
    case 7:
        sub_266250(prop, chr->unk9C0, 0.01f);
        holdStill(prop, chr);
        if (sub_59DD0(prop->obj) && !modelIsPlaying(prop, SIDE(chr, 19))) {
            if (modelIsPlaying(prop, SIDE(chr, 18)))
                sub_5F460(prop, SIDE(chr, 19), 0.0f, 1.0f);
            else
                sub_5F460(prop, SIDE(chr, 19), 0.333f, 1.0f);
            return;
        }
        if (chr->unkB30 > 3.0f)
            scriptSetState(chr, 2);
        return;
    case 10:
        sub_266250(prop, chr->unk9C0, 0.01f);
        holdStill(prop, chr);
        if (sub_59DD0(prop->obj) && !modelIsPlaying(prop, SIDE(chr, 10))) {
            if (modelIsPlaying(prop, SIDE(chr, 26)))
                sub_5F460(prop, SIDE(chr, 10), 0.0f, 1.0f);
            else
                sub_5F460(prop, SIDE(chr, 10), 0.333f, 1.0f);
            return;
        }
        if (chr->unkB30 > 3.0f)
            scriptSetState(chr, 2);
        break;
    case 8:
        if (!modelIsPlaying(prop, SIDE(chr, 20)) && !modelIsPlaying(prop, SIDE(chr, 21)) && !modelIsPlaying(prop, SIDE(chr, 22))
            && !modelIsPlaying(prop, SIDE(chr, 23)) && !modelIsPlaying(prop, SIDE(chr, 25)))
            sub_5F460(prop, SIDE(chr, 21), 0.333f, 1.0f);
        if (sub_59DB0(prop, SIDE(chr, 20)))
            sub_5F460(prop, SIDE(chr, 21), 0.0f, 1.0f);
        else if (sub_59DB0(prop, SIDE(chr, 22)) || sub_59DB0(prop, SIDE(chr, 23))) {
            if (!modelIsPlaying(prop, SIDE(chr, 25)))
                sub_5F460(prop, SIDE(chr, 21), 0.0f, 1.0f);
        } else if (sub_59DB0(prop, SIDE(chr, 25))) {
            sub_5F460(prop, SIDE(chr, 19), 0.0f, 1.0f);
            chr->flags2C &= ~0x400;
            scriptSetState(chr, 2);
            return;
        }
        if (modelIsPlaying(prop, SIDE(chr, 25)))
            sub_266250(prop, chr->unk9C0, 0.01f);
        else if (modelIsPlaying(prop, SIDE(chr, 21)) || modelIsPlaying(prop, SIDE(chr, 22)) || modelIsPlaying(prop, SIDE(chr, 23))) {
            chr->flags2C |= 0x400;
            if (chr->index != dword_7A3500)
                sub_2A14B0(prop, &aimed, 0, &angle, 0);
            if (seen)
                chr->unkB34 = 0.0f;
            else if (chr->unkB34 < 2.0f)
                seen = 1;
            if (sub_2A1A00(prop, aimed, angle)) {
                if (modelIsPlaying(prop, SIDE(chr, 22)) || modelIsPlaying(prop, SIDE(chr, 23)))
                    sub_5F460(prop, SIDE(chr, 25), 0.333f, 1.0f);
                else
                    sub_5F460(prop, SIDE(chr, 25), 0.0f, 1.0f);
            } else if (sub_2A1A90(prop, seen, angle)) {
                if (off_4F9BAC[chr->gun[1].weapon].unk0C & 1) {
                    sub_5F460(prop, SIDE(chr, 22), 0.0f, 1.0f);
                    chr->unkAA0 = chr->unkB30 + RANDOM_RANGE(0.3f, 0.8f);
                } else {
                    sub_5F460(prop, SIDE(chr, 23), 0.0f, 1.0f);
                    chr->unkAA0 = chr->unkB30 + RANDOM_RANGE(1.5f, 2.0f);
                }
            }
        }
        if (modelIsPlaying(prop, SIDE(chr, 20)))
            sub_2A0D10(prop, 12.0f, 0.0f);
        else if (modelIsPlaying(prop, SIDE(chr, 25)))
            sub_2A0E20(prop);
        break;
    case 9:
        if (!modelIsPlaying(prop, SIDE(chr, 24)) && !modelIsPlaying(prop, SIDE(chr, 19)))
            sub_5F460(prop, SIDE(chr, 19), 0.333f, 1.0f);
        if (sub_59DB0(prop, SIDE(chr, 24)) || sub_59DB0(prop, SIDE(chr, 19))) {
            sub_5F460(prop, SIDE(chr, 19), 0.0f, 1.0f);
            scriptSetState(chr, 2);
            return;
        }
        if (modelIsPlaying(prop, SIDE(chr, 19)))
            sub_266250(prop, chr->unk9C0, 0.01f);
        else if (modelIsPlaying(prop, SIDE(chr, 24))) {
            if (chr->index != dword_7A3500)
                sub_2A14B0(prop, &aimed, 0, &angle, 0);
            if (seen)
                chr->unkB34 = 0.0f;
            if (sub_61570(prop, 0x200))
                sub_161D40(prop, 1, 0);
        }
        sub_159300(prop, chr->unk9C0->heading, 0);
        break;
    case 11: {
        float distSq = SQ(prop->pos.x - chr->unk9C0->pos.x) + SQ(prop->pos.y - chr->unk9C0->pos.y) + SQ(prop->pos.z - chr->unk9C0->pos.z);
        if (chr->index != dword_7A3500)
            angle = sub_2661F0(&chr->unk9C0->pos, &chr->target->pos, chr->unk9C0->heading);
        if (sub_59DD0(prop->obj) || distSq <= 0.8f) {
            switch (chr->unk9E0i) {
            default:
                sub_159300(prop, chr->unk9C0->heading, 0);
                if (!modelIsPlaying(prop, 1520))
                    sub_5F460(prop, 1520, 0.333f, 1.0f);
                break;
            case 90:
                if (modelIsPlaying(prop, 1518))
                    sub_5F460(prop, 1521, 0.0f, 1.0f);
                else
                    sub_5F460(prop, 1521, 0.333f, 1.0f);
                break;
            case -90:
                if (modelIsPlaying(prop, 1498))
                    sub_5F460(prop, 1522, 0.0f, 1.0f);
                else
                    sub_5F460(prop, 1522, 0.333f, 1.0f);
                break;
            }
            walkToCover(prop, chr);
        }
        if (chr->stateTime > 0.5f && absFloat(angle) < 70.0f) {
            chr->flags28 |= 2;
            lowerWeapon(prop, chr);
        } else {
            chr->flags28 &= ~0x60000;
            sub_5C1C0(prop->obj, 1, 0.4f);
        }
        sub_15CD00(prop);
        break;
    }
    case 12:
        if (chr->unkB44 > 0.3f)
            sub_2B02A0(prop);
        if (chr->stateTime > 0.3f) {
            if (chr->unk9C4)
                sub_9CCA0(chr->unk9C4->index)->flags &= ~0x40000000;
            chr->unk9C0 = 0;
            chr->flags28 &= ~0x60000;
            sub_5C1C0(prop->obj, 1, 0.4f);
            sub_17570(chr, 4);
        }
        sub_15CD00(prop);
        break;
    }
}

/* handler for events */
int sub_2A5C00(Prop *prop, int event, Damage *hit)
{
    int result = 0;
    if (event == 4 && sub_2A1C10(prop, hit->unk48))
        result = -1;
    return result;
}

static __forceinline void takeCover(Chr *chr, PathNode *node)
{
    chr->unk9C0 = node;
    g_pathNodes[sub_9CC40(chr->unk9C0->index)].flags |= 0x40000000;
    SCRIPT_GO_TO(chr, sub_9CC40(chr->unk9C0->index));
    sub_17570(chr, 0x10000);
}

/* look for cover near it; 1 when there is some */
int sub_2A5C30(Prop *prop)
{
    Chr *chr = prop->chr;
    PathNode *node;
    int nodes[20];
    int i, count;
    if (chr->def->flags & 0x10000) {
        node = pathFindPickupNode(sub_9A4C0(chr->node));
        if (sub_2A1DA0(node, prop)) {
            takeCover(chr, node);
            return 1;
        }
        count = sub_9D9E0(chr->node, nodes, 20, 0x1C0020, 0);
        for (i = 0; i < count; i++) {
            PathNode *near = &g_pathNodes[nodes[i]];
            node = pathFindPickupNode(near->id);
            if (sub_2A1DA0(node, prop)) {
                takeCover(chr, node);
                return 1;
            }
        }
    }
    return 0;
}
