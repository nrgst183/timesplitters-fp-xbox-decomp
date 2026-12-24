/* 0x26CB30 - 0x2718DF, characters that follow a list of steps. Names are guesses. */
#include "chrscript.h"
#include "j.h"
#include "weapons.h"
#include "level.h"
#include "maths.h"
#include "random.h"
#include <math.h>
#include "chrcalls.h"
#include "paths.h"

/* animations by what the character does, for weapons that are not small and for small ones. Meanings are guesses from the use:
   0 stands, 1 and 2 begin and end the walk, 3-5 turn round, right and left while it walks, 6-8 the same while it stands,
   9-29 looking for an enemy and going back */
#define ANIM(chr, n) dword_5202B8[n][isSmall((chr)->gun[1].weapon)]

extern int dword_520528[24];            /* rows of dword_5202B8 to choose from while it waits */
extern ScriptStep dword_520288[3];      /* steps of a character that only goes to one node; the node is filled in */


#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define SQ(x) ((x) * (x))
#define RANDOM_ROUND(lo, hi) ((int)((syncRand() * 2.3283064e-10f) * ((hi) - (lo)) + 0.5f) + (lo))

/* is it less than the root of distSq away from a path node, seen from above, and at about the same height */
#define NEAR_NODE(prop, num, distSq) \
    (absf(pathGetNode(num)->pos.y - (prop)->pos.y) < 0.5f \
     && SQ((prop)->pos.x - pathGetNode(num)->pos.x) + SQ((prop)->pos.z - pathGetNode(num)->pos.z) < (distSq))

static __forceinline float absf(float x)
{
    int i = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&i;
}

static __inline float wrap180(float x)
{
    return x - (float)floor((x - -180.0f) * (1.0f / 360.0f)) * 360.0f;
}

/* 1 for no weapon, too */
static __forceinline int isSmall(int weapon)
{
    return weapon == -1 || (off_4F9BAC[weapon].unk0C & 1);
}

/* the animation of a step of kind 8 or 9, or one of those for waiting */
static void sub_26CB30(Prop *prop, ScriptStep *steps)
{
    Chr *chr = prop->chr;
    ScriptStep *s = &steps[chr->step];
    int row;
    if ((s->kind == 8 || s->kind == 9) && sub_5F460(prop, s->arg, 0.0f, 1.0f))
        return;
    row = dword_520528[RANDOM_ROUND(0, 23)];
    sub_5F460(prop, ANIM(chr, row), 0.0f, 1.0f);
}

/* does it play an animation sub_26CB30 may have chosen */
static int sub_26CBE0(Prop *prop, ScriptStep *steps)
{
    Chr *chr = prop->chr;
    ScriptStep *s = &steps[chr->step];
    int i;
    if (s->kind == 8 || s->kind == 9)
        return modelIsPlaying(prop, s->arg);
    for (i = 0; i < 24; i++)
        if (modelIsPlaying(prop, ANIM(chr, dword_520528[i])))
            return 1;
    return 0;
}

int sub_26CC80(Prop *prop)
{
    Chr *chr = prop->chr;
    if (sub_59D70(prop, dword_5202B8[4][isSmall(chr->gun[1].weapon)])
        || sub_59D70(prop, dword_5202B8[5][isSmall(chr->gun[1].weapon)])
        || sub_59D70(prop, dword_5202B8[3][isSmall(chr->gun[1].weapon)]))
        return 1;
    return 0;
}

int sub_26CD50(Prop *prop)
{
    Chr *chr = prop->chr;
    if (modelIsPlaying(prop, dword_5202B8[8][isSmall(chr->gun[1].weapon)])
        || modelIsPlaying(prop, dword_5202B8[7][isSmall(chr->gun[1].weapon)])
        || modelIsPlaying(prop, dword_5202B8[6][isSmall(chr->gun[1].weapon)]))
        return 1;
    return 0;
}

/* how far the animation that it plays will have turned it at its end */
static float sub_26CE20(Prop *prop)
{
    Chr *chr = prop->chr;
    if (modelIsPlaying(prop, ANIM(chr, 5)))
        return -90.0f;
    else if (modelIsPlaying(prop, ANIM(chr, 4)))
        return 90.0f;
    else if (modelIsPlaying(prop, ANIM(chr, 3)))
        return 180.0f;
    else if (modelIsPlaying(prop, ANIM(chr, 8)))
        return -90.0f;
    else if (modelIsPlaying(prop, ANIM(chr, 7)))
        return 90.0f;
    else if (modelIsPlaying(prop, ANIM(chr, 6)))
        return 180.0f;
    else if (modelIsPlaying(prop, ANIM(chr, 16)))
        return 180.0f;
    else
        return 0.0f;
}

/* turn it during the animation so that it faces the way to a path node at the end */
static void sub_26CFF0(Prop *prop, int id)
{
    Chr *chr = prop->chr;
    int next;
    if (id != sub_9A4C0(chr->unk684)) {
        int old = chr->unk684;
        SCRIPT_GO_TO(chr, sub_9CC40(id));
        next = sub_1596F0(prop, &chr->node, 0);
        if (next < 0)
            return;
        SCRIPT_GO_TO(chr, old);
    } else
        next = sub_1596F0(prop, &chr->node, 0);
    if (next >= 0) {
        float turn = sub_2661F0(&prop->pos, &pathGetNode(next)->pos, wrap180(sub_26CE20(prop) + prop->heading));
        if (absf(turn) > 0.3f) {
            int ticks = (int)((sub_59D50(prop) - prop->obj->slot[0].frame) * dword_4E8CEC);
            if (ticks > 0)
                prop->unk0C4 += MIN(0.5f, turn / ticks);
        }
    }
}

/* how far before the node it has to stop for the next step */
static float sub_26D1B0(int kind, Chr *chr, float size)
{
    AnimFrame first, last;
    switch (kind) {
    case 2:
    case 3:
    case 16:
        return 2.0f;
    case 4:
    case 5:
    case 6:
    case 7:
    case 17:
        sub_59320(g_animHeaders[g_animIndex[ANIM(chr, 2)]], 0, 0, &first, size);
        sub_59320(g_animHeaders[g_animIndex[ANIM(chr, 2)]], 0, g_animHeaders[g_animIndex[ANIM(chr, 2)]]->numKeys - 1, &last, size);
        return last.pos.z - first.pos.z;
    }
    return 0.0f;
}

/* has it come to the frame at which it can turn */
static int sub_26D2F0(Prop *prop, int kind)
{
    Chr *chr = prop->chr;
    if (prop->obj->slot[0].anim != ANIM(chr, 0))
        return 0;
    if (kind == 2)
        return sub_61570(prop, 2);
    if (kind == 16 && sub_2661F0(&prop->pos, &pathGetNode(chr->unk9DC)->pos, prop->heading) > 0.0f)
        return sub_61570(prop, 2);
    return sub_61570(prop, 1);
}

/* ask it (flag 0x400) to go to the node of the nearest prop in the list of this tick that belongs to one of its alarms: Prop.unk114
   has a bit for each alarm there, unk110 the node. Meanings are guesses. */
static void sub_26D390(Prop *prop)
{
    Chr *chr = prop->chr;
    float best = 3.4028235e38f;
    int found = -1;
    int list = !dword_7A295C;
    int i, j, k;
    for (i = 0; i < dword_7A2900[list * 11]; i++) {
        Prop *p = (Prop *)dword_7A2900[list * 11 + i + 1];
        if (p->unk114 >= 0 && p->unk114 < 0x100000) {
            for (j = 0; j < 20; j++) {
                if (p->unk114 & (1 << j)) {
                    for (k = 0; k < dword_7A2D80[j].count; k++) {
                        if (prop == dword_7A2D80[j].props[k]) {
                            float d = SQ(p->pos.x - prop->pos.x) + SQ(p->pos.y - prop->pos.y) + SQ(p->pos.z - prop->pos.z);
                            if (best > d) {
                                best = d;
                                found = i;
                            }
                        }
                    }
                }
            }
        }
    }
    if (found > -1) {
        Prop *p = (Prop *)dword_7A2900[list * 11 + found + 1];
        if (p->unk110 != -1) {
            chr->unkAC8 = p->unk110;
            chr->flags28 |= 0x400;
        }
    }
}

/* next step of a script; 12 goes back to the start, 13 jumps back a number of steps */
static __inline ScriptStep *nextStep(Prop *p, ScriptStep *steps)
{
    Chr *c = p->chr;
    ScriptStep *next = &steps[c->step + 1];
    switch (next->kind) {
    case 12:
        return &steps[1];
    case 13:
        return &steps[c->step - steps[c->step + 1].node + 1];
    default:
        return next;
    }
}

ScriptStep *sub_26D690(Prop *p, ScriptStep *steps)
{
    return nextStep(p, steps);
}

/* choose the step whose path node is nearest */
void sub_26D6D0(Prop *prop, ScriptStep *steps)
{
    Chr *chr = prop->chr;
    ChrDef *def = chr->def;
    int step = chr->step;
    int set = def->stepList;
    int id = 0;
    int i;
    if (set == -2) {
        id = def->node;
        step = 1;
    } else {
        int count = dword_74C36C->stepLists[set].count;
        float best = 3.4028235e38f;
        for (i = 0; i < count; i++) {
            ScriptStep *s = &steps[i];
            int node = s->node;
            if (node == id)
                continue;
            switch (s->kind) {
            case 0:
            case 2:
            case 3:
            case 12:
            case 13:
            case 16:
            case 18:
                break;
            default: {
                PathNode *p = sub_9CCA0(node);
                if (p) {
                    float dz = prop->pos.z - p->pos.z;
                    float dy = prop->pos.y - p->pos.y;
                    float dx = prop->pos.x - p->pos.x;
                    float d = dx * dx + dy * dy + dz * dz;
                    if (best > d || !id) {
                        best = d;
                        id = node;
                        step = i;
                    }
                }
                break;
            }
            }
        }
    }
    if (id) {
        SCRIPT_GO_TO(chr, sub_9CC40(id));
        chr->step = step;
        if (chr->state != 7)
            chr->nextState = 7;
    } else {
        if (chr->flagsAA8 == 1) {
            __int64 flags = byte_7DE455 == 10 ? chr->flags10 : chr->flags18;
            if (!(flags & 1))
                return;
        }
        chr->flagsAA8 = 8;
    }
}

void sub_26D8B0(Prop *p, Prop *target)
{
    Chr *c = p->chr;
    if (c->state == 1) {
        c->unkAC8 = target->chr->node;
        if (c->unkAC8 >= 0)
            c->unk684 = c->unkAC8;
        else
            c->unk684 = g_players->prop->chr->node;
        c->unk9AC = 0;
        c->unk9A8 = 0;
        c->unkB30 = 0;
        c->nextState = 6;
        sub_267FF0(0, p, c->unkAC8);
    }
}

/* begin with the step it stands at */
static void sub_26D930(Prop *prop, ScriptStep *steps)
{
    Chr *chr = prop->chr;
    switch (steps[chr->step].kind) {
    case 0:
    case 2:
    case 3:
    case 12:
    case 13:
    case 16:
    case 18:
        sub_17570(chr, 8);
        break;
    case 1: {
        int next;
        chr->node = chr->unk684;
        SCRIPT_GO_TO(chr, sub_9CC40(steps[chr->step].arg));
        next = sub_1596F0(prop, &chr->node, 0);
        if (next < 0)
            sub_15D490(prop);
        else {
            Vec3 d;
            float yaw;
            d.x = pathGetNode(next)->pos.x - pathGetNode(chr->node)->pos.x;
            d.y = pathGetNode(next)->pos.y - pathGetNode(chr->node)->pos.y;
            d.z = pathGetNode(next)->pos.z - pathGetNode(chr->node)->pos.z;
            sub_153CD0(&d, 0, &yaw);
            if (absf(mathAngleDiffDeg(prop->heading, yaw)) < 30.0f) {
                sub_5F460(prop, ANIM(chr, 0), 0.33f, 1.0f);
                if (chr->state != 1)
                    chr->nextState = 1;
            } else {
                chr->unk9E0 = yaw;
                sub_5F460(prop, ANIM(chr, 2), 0.0f, 1.0f);
                if (chr->state != 8)
                    chr->nextState = 8;
            }
        }
        break;
    }
    default:
        chr->unk9E0 = pathGetNode(chr->unk684)->heading;
        sub_5F460(prop, ANIM(chr, 2), 0.0f, 1.0f);
        if (chr->state != 8)
            chr->nextState = 8;
        break;
    }
}

/* react to an enemy; 1 when it did */
int sub_26DBE0(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = sub_15FE00(prop, 1);
    int result = 0;
    if ((chr->flags28 & 0x80000000) && sub_160EC0(chr->unkBEC))
        chr->flags28 &= ~0x80000000;
    switch (seen) {
    case 3:
        if (chr->flags28 & 0x80000000)
            break;
    default:
        if (chr->state == 5) {
            if (chr->unkADC)
                chr->nextState = 3;
            else
                sub_17570(chr, 8);
            result = 1;
            break;
        }
        if (chr->unkB30 > 1.0f && !(chr->def->flags & 0x20)) {
            chr->unkB30 = 0.0f;
            chr->unkAC8 = chr->target->chr->node;
            SCRIPT_GO_TO(chr, chr->unkAC8);
            sub_5F460(prop, ANIM(chr, 14), 0.333f, 1.0f);
            if (chr->state != 5)
                chr->nextState = 5;
            result = 1;
            break;
        }
        break;
    case 1:
        if (!(chr->flags28 & 0x80000000)) {
            chr->unkB30 = 0.0f;
            if (chr->state != 3)
                chr->nextState = 3;
            result = 1;
            break;
        }
        break;
    case 0:
        break;
    }
    return result;
}

/* look out for the character of this tick */
static void sub_26DD80(Prop *prop)
{
    Chr *chr = prop->chr;
    if (sub_26DBE0(prop))
        return;
    if (dword_7A3500 != chr->index) {
        Chr *other = &g_chrs[dword_7A3500];
        int index = other->index;
        if (sub_15BD00(chr->index, index)->hostile && sub_161630(prop, &other->prop->pos, chr->unk9BC)) {
            if (sub_174E0(other, 0x7120C))
                sub_17570(chr, 8);
            else if (sub_174E0(other, 0x400001))
                sub_26D8B0(prop, other->prop);
        }
    }
}

/* go on to the next step */
void sub_26DE30(Prop *prop, ScriptStep *steps)
{
    Chr *chr = prop->chr;
    chr->step++;
    switch (steps[chr->step].kind) {
    case 12:
        chr->step = 1;
        break;
    case 13:
        chr->step -= steps[chr->step].node;
        break;
    case 18:
        chr->step++;
        break;
    }
    switch (steps[chr->step].kind) {
    case 16:
    case 17: {
        NodeWalk walk;
        int next;
        int id = sub_26D690(prop, steps)->arg;
        walk.node = chr->node;
        walk.target = sub_9CC40(id);
        walk.unk330 = 0;
        walk.unk334 = 0;
        next = sub_1596F0(0, &walk.node, 0);
        if (next < 0) {
            sub_15D490(prop);
            return;
        }
        chr->unk9DC = next;
    }
    default:
        SCRIPT_GO_TO(chr, sub_9CC40(steps[chr->step].node));
        break;
    case 1:
        SCRIPT_GO_TO(chr, sub_9CC40(steps[chr->step].arg));
        break;
    }
}

/* turn while walking */
static void sub_26DFB0(Prop *prop, int kind, ScriptStep *steps)
{
    Chr *chr = prop->chr;
    switch (kind) {
    case 16: {
        float turn = sub_2661F0(&prop->pos, &pathGetNode(chr->unk9DC)->pos, prop->heading);
        if (absf(turn) < 45.0f)
            sub_26DE30(prop, steps);
        else if (absf(turn) > 135.0f)
            sub_5F460(prop, ANIM(chr, 3), 0.0f, 1.0f);
        else if (turn > 0.0f)
            sub_5F460(prop, ANIM(chr, 4), 0.0f, 1.0f);
        else
            sub_5F460(prop, ANIM(chr, 5), 0.0f, 1.0f);
        break;
    }
    case 3:
        sub_5F460(prop, ANIM(chr, 5), 0.0f, 1.0f);
        break;
    case 2:
        sub_5F460(prop, ANIM(chr, 4), 0.0f, 1.0f);
        break;
    }
}

int sub_26E100(Prop *p, ScriptStep *steps)
{
    return nextStep(p, steps)->kind;
}

/* the animations of the current step */
static void sub_26E150(Prop *prop, ScriptStep *steps)
{
    Chr *chr = prop->chr;
    int kind = steps[chr->step].kind;
    if (chr->flags28 & 0x100000) {
        if (!modelIsPlaying(prop, ANIM(chr, 30)))
            sub_5F460(prop, ANIM(chr, 30), 0.33f, 1.0f);
        return;
    }
    switch (kind) {
    case 12:
        chr->step = 1;
        break;
    case 1:
        if (modelIsPlaying(prop, ANIM(chr, 1))) {
            if (sub_59DD0(prop->obj))
                sub_5F460(prop, ANIM(chr, 0), 0.0f, 1.0f);
        } else if (!modelIsPlaying(prop, ANIM(chr, 0)))
            sub_5F460(prop, ANIM(chr, 0), 0.0f, 1.0f);
        break;
    case 4:
        if (!sub_26CBE0(prop, steps) || sub_59DD0(prop->obj))
            sub_26CB30(prop, steps);
        sub_159300(prop, g_pathNodes[chr->node].heading, 0);
        break;
    case 2:
    case 3:
    case 16:
        if (!sub_26CC80(prop) && sub_26D2F0(prop, kind))
            sub_26DFB0(prop, kind, steps);
        else if (sub_26CC80(prop)) {
            ScriptStep *next = sub_26D690(prop, steps);
            if (kind == 16)
                sub_26CFF0(prop, sub_9A4C0(chr->unk9DC));
            else
                sub_26CFF0(prop, next->arg);
        }
        break;
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 17:
        if (!modelIsPlaying(prop, ANIM(chr, 2)) && !modelIsPlaying(prop, ANIM(chr, 1)) && !sub_26CBE0(prop, steps) && !sub_26CD50(prop)) {
            if (modelIsPlaying(prop, ANIM(chr, 0))) {
                if (sub_26D2F0(prop, kind))
                    sub_5F460(prop, ANIM(chr, 2), 0.0f, 1.0f);
            } else
                sub_26CB30(prop, steps);
        } else if (modelIsPlaying(prop, ANIM(chr, 2)) && sub_59DD0(prop->obj)) {
            sub_26CB30(prop, steps);
        } else if (sub_26CBE0(prop, steps) && sub_59DD0(prop->obj)) {
            switch (kind) {
            case 8:
                if (sub_26E100(prop, steps) == 1)
                    sub_5F460(prop, ANIM(chr, 1), 0.0f, 1.0f);
                else {
                    sub_26DE30(prop, steps);
                    sub_26CB30(prop, steps);
                }
                break;
            case 17: {
                float turn = sub_2661F0(&prop->pos, &pathGetNode(chr->unk9DC)->pos, prop->heading);
                if (absf(turn) < 45.0f)
                    sub_5F460(prop, ANIM(chr, 1), 0.0f, 1.0f);
                else if (turn > 0.0f)
                    sub_5F460(prop, ANIM(chr, 7), 0.0f, 1.0f);
                else
                    sub_5F460(prop, ANIM(chr, 8), 0.0f, 1.0f);
                break;
            }
            case 6:
                sub_5F460(prop, ANIM(chr, 7), 0.0f, 1.0f);
                break;
            case 7:
                sub_5F460(prop, ANIM(chr, 8), 0.0f, 1.0f);
                break;
            case 5:
                sub_5F460(prop, ANIM(chr, 6), 0.0f, 1.0f);
                break;
            }
        } else if (sub_26CD50(prop)) {
            ScriptStep *next = sub_26D690(prop, steps);
            switch (next->kind) {
            default:
                if (sub_59DD0(prop->obj)) {
                    sub_26DE30(prop, steps);
                    sub_26CB30(prop, steps);
                }
                break;
            case 1:
                if (sub_59DD0(prop->obj))
                    sub_5F460(prop, ANIM(chr, 1), 0.0f, 1.0f);
                else
                    sub_26CFF0(prop, next->arg);
                break;
            }
        }
        break;
    }
}

/* the way from node to node */
static void sub_26EA00(Prop *prop, ScriptStep *steps)
{
    Chr *chr = prop->chr;
    int next;
    float dx, dy, dz, d, limit;
    if (sub_26CC80(prop)) {
        if (sub_59DD0(prop->obj)) {
            sub_5F460(prop, ANIM(chr, 0), 0.0f, 1.0f);
            sub_26DE30(prop, steps);
        }
    } else if (modelIsPlaying(prop, ANIM(chr, 1))) {
        if (sub_59DD0(prop->obj)) {
            sub_5F460(prop, ANIM(chr, 0), 0.0f, 1.0f);
            sub_26DE30(prop, steps);
        }
    } else {
        next = sub_1596F0(prop, &chr->node, 0);
        if (next == -2) {
            sub_267FF0(0, prop, chr->node);
            sub_15D490(prop);
            return;
        }
        if (chr->state < 5 || chr->state > 7) {
            if (steps[chr->step].kind == 0)
                sub_26DE30(prop, steps);
            else if (steps[chr->step].kind == 1) {
                switch (sub_26E100(prop, steps)) {
                case 1:
                    if (NEAR_NODE(prop, chr->unk684, SQ(0.45f))) {
                        chr->node = chr->unk684;
                        sub_26DE30(prop, steps);
                        return;
                    }
                    break;
                case 2:
                case 3:
                case 16:
                    if (NEAR_NODE(prop, chr->unk684, SQ(3.0f))) {
                        chr->node = chr->unk684;
                        sub_26DE30(prop, steps);
                        return;
                    }
                    break;
                case 5:
                case 6:
                case 7:
                case 8:
                case 9:
                case 17:
                    if (NEAR_NODE(prop, chr->unk684, SQ(1.8f))) {
                        chr->node = chr->unk684;
                        sub_26DE30(prop, steps);
                        return;
                    }
                    break;
                }
            }
        }
        if (next == -1) {
            chr->unkAD0 = 1.4f;
            chr->unk030.x = chr->unk67C->pos.x;
            chr->unk030.y = chr->unk67C->pos.y;
            chr->unk030.z = chr->unk67C->pos.z;
            return;
        }
        chr->nextNode = next;
        sub_15BE70(prop);
        if ((chr->state == 3 || chr->state == 2) && chr->target) {
            chr->unk030.x = chr->target->pos.x;
            chr->unk030.y = chr->target->pos.y;
            chr->unk030.z = chr->target->pos.z;
        } else {
            chr->unk030.x = g_pathNodes[next].pos.x;
            chr->unk030.y = g_pathNodes[next].pos.y;
            chr->unk030.z = g_pathNodes[next].pos.z;
        }
        dx = prop->pos.x - chr->unk030.x;
        dy = prop->pos.y - chr->unk030.y;
        dz = prop->pos.z - chr->unk030.z;
        d = dx * dx + dy * dy + dz * dz;
        limit = chr->flags2C & 0x100 ? 0.1f : 0.45f;
        limit *= limit;
        if (chr->nextNode == chr->unk684 && chr->state == 1) {
            switch (sub_26E100(prop, steps)) {
            case 2:
            case 3:
            case 16:
                limit = SQ(2.5f);
                break;
            case 5:
            case 6:
            case 7:
            case 17:
                limit = SQ(1.5f);
                break;
            }
        }
        if (d < limit) {
            chr->node = next;
            chr->unk9A8--;
    }
}
}

/* one tick of a character that patrols. States: 0 begins, 1 walks its steps, 2 has seen somebody and sets off the alarm, 3 is about to, 4 stands on
   guard, 5 goes to a noise(?), 6 the same slower(?), 7 goes back, 8 turns. Flag 0x400 asks for state 3 or 5.
   NONMATCHING: 5 instructions of 2,761 differ, constants, calls, stores and their targets are the same: in state 1 the value just put into
   unkAC8 is read back where the original keeps it in eax. Written out in both branches it stays in eax, but the four loads round it take
   eax and edx the other way round (9). difftest INCOMPLETE (seeds 1, 77, 5303). */
void sub_26EFC0(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = scriptUpdate(chr);
    ScriptStep *steps;
    int kind, set;
    chr->flags28 |= 0x4000;
    set = chr->def->stepList;
    if (set == -2) {
        steps = dword_520288;
        steps[0].node = chr->def->node;
        steps[1].node = chr->def->node;
    } else
        steps = dword_74C36C->stepLists[set].steps;
    if (!chr->target || chr->index == dword_7A3500)
        chr->target = sub_15A540(prop, g_players[0].prop, 0);
    kind = steps[chr->step].kind;
    if (modelIsPlaying(prop, ANIM(chr, 0)) && !(prop->obj->slot[0].flags & 0x20)) {
        PathNode *node = pathGetNode(chr->unk684);
        float dz = prop->pos.z - node->pos.z;
        float dx = prop->pos.x - node->pos.x;
        float dist = dx * dx + dz * dz;
        int frame = 0;
        int next = sub_26E100(prop, steps);
        float tick;
        if (next == 2)
            frame = sub_613D0(ANIM(chr, 0), 2, 1);
        dist = (float)sqrt(dist) - sub_26D1B0(next, chr, chr->size);
        tick = 1.0f / dword_4E8CEC;
        sub_5BA40(prop, frame * tick, 2, chr->size, dist, tick * 0.3f);
    }
    switch (chr->state) {
    case 0:
        if (chr->flagsAB0 & 0x200) {
            sub_5F460(prop, ANIM(chr, 30), 0.33f, 1.0f);
            sub_26D6D0(prop, steps);
        } else if (chr->def->flags & 0x40000) {
            if (chr->def->unk50 >= 0)
                chr->unkAC8 = sub_9CC40(chr->def->unk50);
            else if (chr->target)
                chr->unkAC8 = chr->target->chr->node;
            else
                chr->unkAC8 = dword_7A3580[0]->node;
            chr->unkB30 = 2.0f;
            SCRIPT_GO_TO(chr, chr->unkAC8);
            sub_5F460(prop, ANIM(chr, 10), 0.0f, 1.0f);
            scriptSetState(chr, 6);
        } else if (chr->def->flags & 0x20) {
            if (chr->def->unk50 >= 0)
                chr->unkAC8 = sub_9CC40(chr->def->unk50);
            else if (chr->target)
                chr->unkAC8 = chr->target->chr->node;
            else
                chr->unkAC8 = dword_7A3580[0]->node;
            chr->unkB30 = 2.0f;
            if (chr->def->stepList == -2) {
                SCRIPT_GO_TO(chr, sub_9CC40(steps[chr->step].node));
                sub_5F460(prop, ANIM(chr, 28), 0.0f, 1.0f);
                scriptSetState(chr, 4);
            } else {
                SCRIPT_GO_TO(chr, chr->unkAC8);
                sub_5F460(prop, ANIM(chr, 21), 0.0f, 1.0f);
                scriptSetState(chr, 5);
            }
        } else {
            int node = sub_9CC40(steps[chr->step].node);
            chr->unk684 = node < 0 ? g_players[0].prop->chr->node : node;
            chr->unk9AC = 0;
            chr->unk9A8 = 0;
            chr->unkB30 = 2.0f;
            scriptSetState(chr, 1);
        }
        break;
    case 1:
        sub_26D390(prop);
        sub_26E150(prop, steps);
        sub_26EA00(prop, steps);
        if (chr->flags28 & 0x400) {
            if (chr->unkAC8 < 0)
                chr->unkAC8 = dword_7A3580[0]->node;
            SCRIPT_GO_TO(chr, chr->unkAC8);
            chr->unkB30 = 0.0f;
            if (seen)
                scriptSetState(chr, 3);
            else {
                sub_5F460(prop, ANIM(chr, 14), 0.333f, 1.0f);
                scriptSetState(chr, 5);
            }
        }
        sub_26DD80(prop);
        if (kind == 11)
            sub_15DDA0(prop);
        break;
    case 6:
        sub_26EA00(prop, steps);
        if (!modelIsPlaying(prop, ANIM(chr, 10)) && !modelIsPlaying(prop, ANIM(chr, 9)) && !modelIsPlaying(prop, ANIM(chr, 11)))
            sub_5F460(prop, ANIM(chr, 9), 0.0f, 1.0f);
        else if (sub_59DB0(prop, ANIM(chr, 9)))
            sub_5F460(prop, ANIM(chr, 10), 0.0f, 1.0f);
        else if (sub_59DB0(prop, ANIM(chr, 11))) {
            sub_5F460(prop, ANIM(chr, 15), 0.0f, 1.0f);
            chr->unkAC8 = chr->target->chr->node;
            SCRIPT_GO_TO(chr, chr->unkAC8);
            chr->unkB30 = 0.0f;
            scriptSetState(chr, 5);
        }
        if (modelIsPlaying(prop, ANIM(chr, 10)) && !sub_59D90(prop, ANIM(chr, 11))
            && (NEAR_NODE(prop, chr->unk684, SQ(2.0f)) || (chr->flags28 & 1))) {
            if (chr->target)
                sub_5F460(prop, ANIM(chr, 11), 0.33f, 1.0f);
            else
                sub_26D6D0(prop, steps);
        }
        sub_26DD80(prop);
        return;
    case 4:
        if (!modelIsPlaying(prop, ANIM(chr, 28)) && !modelIsPlaying(prop, ANIM(chr, 27)) && !modelIsPlaying(prop, ANIM(chr, 29)))
            sub_5F460(prop, ANIM(chr, 28), 0.33f, 1.0f);
        if (sub_59D70(prop, ANIM(chr, 28)) && chr->unkB34 > 3.0f && !modelIsPlaying(prop, ANIM(chr, 29)))
            sub_5F460(prop, ANIM(chr, 29), 0.33f, 1.0f);
        else if (sub_59DB0(prop, ANIM(chr, 29))) {
            chr->unkB34 = randomFloat();
            sub_5F460(prop, ANIM(chr, 28), 0.0f, 1.0f);
        }
        if (chr->unkB30 > 15.0f && !(chr->def->flags & 0x20) && !(chr->flags28 & 0x10000)) {
            sub_5F460(prop, ANIM(chr, 17), 0.33f, 1.0f);
            sub_26D6D0(prop, steps);
        }
        sub_26DD80(prop);
        return;
    case 5:
        sub_26EA00(prop, steps);
        if (!modelIsPlaying(prop, ANIM(chr, 15)) && !modelIsPlaying(prop, ANIM(chr, 21)) && !modelIsPlaying(prop, ANIM(chr, 22))
            && !modelIsPlaying(prop, ANIM(chr, 23)) && !modelIsPlaying(prop, ANIM(chr, 20)) && !modelIsPlaying(prop, ANIM(chr, 19))
            && !modelIsPlaying(prop, ANIM(chr, 13)) && !modelIsPlaying(prop, ANIM(chr, 14)))
            sub_5F460(prop, ANIM(chr, 15), 0.0f, 1.0f);
        else if (sub_59DB0(prop, ANIM(chr, 15)) || sub_59DB0(prop, ANIM(chr, 13)) || sub_59DB0(prop, ANIM(chr, 14))) {
            float turn = sub_2661F0(&prop->pos, &pathGetNode(chr->unk684)->pos, prop->heading);
            if (absf(turn) > 90.0f)
                sub_5F460(prop, ANIM(chr, 19), 0.0f, 1.0f);
            else
                sub_5F460(prop, ANIM(chr, 20), 0.0f, 1.0f);
        } else if (sub_59DB0(prop, ANIM(chr, 20)) || sub_59DB0(prop, ANIM(chr, 19)) || sub_59DB0(prop, ANIM(chr, 22))
            || sub_59DB0(prop, ANIM(chr, 23)))
            sub_5F460(prop, ANIM(chr, 21), 0.0f, 1.0f);
        else if (modelIsPlaying(prop, ANIM(chr, 21)) && sub_61570(prop, 1)) {
            switch (RANDOM_ROUND(0, 6)) {
            case 1:
            case 2:
                sub_5F460(prop, ANIM(chr, 22), 0.0f, 1.0f);
                break;
            case 0:
                if (!NEAR_NODE(prop, chr->unk684, SQ(6.0f)))
                    sub_5F460(prop, ANIM(chr, 23), 0.0f, 1.0f);
                break;
            }
        }
        if (modelIsPlaying(prop, ANIM(chr, 20)) || modelIsPlaying(prop, ANIM(chr, 19)) || modelIsPlaying(prop, ANIM(chr, 21))
            || modelIsPlaying(prop, ANIM(chr, 22))) {
            if ((NEAR_NODE(prop, chr->unk684, SQ(4.0f)) || (chr->flags28 & 1) || (chr->unkB30 > 20.0f && !(chr->def->flags & 0x20)))
                && sub_61570(prop, 1)) {
                float blend = 0.0f;
                if (modelIsPlaying(prop, ANIM(chr, 22)))
                    blend = 0.33f;
                sub_5F460(prop, ANIM(chr, 18), blend, 1.0f);
                sub_26D6D0(prop, steps);
            }
        }
        sub_26DD80(prop);
        return;
    case 7:
        if (!modelIsPlaying(prop, ANIM(chr, 24)) && !modelIsPlaying(prop, ANIM(chr, 25)) && !modelIsPlaying(prop, ANIM(chr, 26))
            && !modelIsPlaying(prop, ANIM(chr, 18)) && !modelIsPlaying(prop, ANIM(chr, 17)) && !modelIsPlaying(prop, ANIM(chr, 16)))
            sub_5F460(prop, ANIM(chr, 18), 0.0f, 1.0f);
        else if (sub_59DB0(prop, ANIM(chr, 18))) {
            int next;
            int node = sub_9BCF0(&prop->pos, 0.0f);
            if (node != chr->node) {
                chr->node = node;
                chr->unk9AC = 0;
                chr->unk9A8 = 0;
            }
            next = sub_1596F0(prop, &chr->node, 0);
            if (next > -1 && absf(sub_2661F0(&prop->pos, &pathGetNode(next)->pos, prop->heading)) > 90.0f)
                sub_5F460(prop, ANIM(chr, 16), 0.0f, 1.0f);
            else if (next == -1 && absf(sub_2661F0(&prop->pos, &pathGetNode(chr->node)->pos, prop->heading)) > 90.0f)
                sub_5F460(prop, ANIM(chr, 16), 0.0f, 1.0f);
            else
                sub_5F460(prop, ANIM(chr, 17), 0.0f, 1.0f);
        } else if (sub_59DB0(prop, ANIM(chr, 17)) || sub_59DB0(prop, ANIM(chr, 16)) || sub_59DB0(prop, ANIM(chr, 25))
            || sub_59DB0(prop, ANIM(chr, 26))) {
            if (NEAR_NODE(prop, chr->unk684, SQ(3.0f))) {
                chr->flags28 &= ~0x400;
                sub_26D930(prop, steps);
            } else
                sub_5F460(prop, ANIM(chr, 24), 0.0f, 1.0f);
        } else if (modelIsPlaying(prop, ANIM(chr, 24)) && sub_61570(prop, 1)) {
            switch (RANDOM_ROUND(0, 6)) {
            case 1:
            case 2:
                sub_5F460(prop, ANIM(chr, 25), 0.0f, 1.0f);
                break;
            case 0:
                if (!NEAR_NODE(prop, chr->unk684, SQ(8.0f)))
                    sub_5F460(prop, ANIM(chr, 26), 0.0f, 1.0f);
                break;
            }
        }
        sub_26EA00(prop, steps);
        if (modelIsPlaying(prop, ANIM(chr, 16)) || modelIsPlaying(prop, ANIM(chr, 17)))
            sub_26CFF0(prop, sub_9A4C0(chr->unk684));
        if ((modelIsPlaying(prop, ANIM(chr, 24)) || modelIsPlaying(prop, ANIM(chr, 25))) && NEAR_NODE(prop, chr->unk684, SQ(3.0f))
            && sub_61570(prop, 1)) {
            chr->flags28 &= ~0x400;
            sub_26D930(prop, steps);
        }
        sub_26DD80(prop);
        return;
    case 8:
        if (!modelIsPlaying(prop, ANIM(chr, 30)) && !modelIsPlaying(prop, ANIM(chr, 2)) && !sub_26CD50(prop))
            sub_5F460(prop, ANIM(chr, 30), 0.33f, 1.0f);
        else if (sub_59DB0(prop, ANIM(chr, 30)) || sub_59DB0(prop, ANIM(chr, 2))) {
            float turn = mathAngleDiffDeg(chr->unk9E0, prop->heading);
            if (absf(turn) > 135.0f)
                sub_5F460(prop, ANIM(chr, 6), 0.0f, 1.0f);
            else if (absf(turn) > 30.0f) {
                if (turn > 0.0f)
                    sub_5F460(prop, ANIM(chr, 8), 0.0f, 1.0f);
                else
                    sub_5F460(prop, ANIM(chr, 7), 0.0f, 1.0f);
            } else {
                if (kind == 1) {
                    sub_5F460(prop, ANIM(chr, 1), 0.0f, 1.0f);
                    scriptSetState(chr, 1);
                } else
                    scriptSetState(chr, 1);
            }
        } else if (sub_26CD50(prop)) {
            if (sub_59DD0(prop->obj))
                sub_5F460(prop, ANIM(chr, 30), 0.33f, 1.0f);
            else {
                float turn = mathWrap(chr->unk9E0 - (sub_26CE20(prop) + prop->heading), -180.0f, 180.0f);
                if (absf(turn) > 0.3f) {
                    int ticks = (int)((sub_59D50(prop) - prop->obj->slot[0].frame) * dword_4E8CEC);
                    if (ticks > 0) {
                        float step = turn / ticks;
                        if (step > 0.5f)
                            step = 0.5f;
                        prop->unk0C4 += step;
                    }
                }
            }
        }
        sub_26DD80(prop);
        return;
    case 3:
        if (!modelIsPlaying(prop, ANIM(chr, 12)) && !modelIsPlaying(prop, ANIM(chr, 27))) {
            if (modelIsPlaying(prop, ANIM(chr, 28)) || modelIsPlaying(prop, ANIM(chr, 29)))
                sub_5F460(prop, ANIM(chr, 27), 0.33f, 1.0f);
            else
                sub_5F460(prop, ANIM(chr, 12), 0.33f, 1.0f);
        }
        if (sub_59D70(prop, ANIM(chr, 12)) || sub_59D70(prop, ANIM(chr, 27)))
            scriptSetState(chr, 2);
        break;
    case 2:
        if (sub_59DB0(prop, ANIM(chr, 12)) || sub_59DB0(prop, ANIM(chr, 27))) {
            if (chr->target->kind == 8)
                chr->unkAC8 = chr->target->chr->node;
            else
                chr->unkAC8 = chr->target->unk110;
            if (!seen) {
                SCRIPT_GO_TO(chr, chr->unkAC8);
                chr->unkB30 = 0.0f;
                sub_5F460(prop, ANIM(chr, 13), 0.0f, 1.0f);
                scriptSetState(chr, 5);
                return;
            }
            if (chr->def->flags & 8) {
                sub_267FF0(0, prop, chr->unkAC8);
                sub_17570(chr, (__int64)0x4000000 << 32);
            } else if (chr->def->flags & 0x4000) {
                sub_267FF0(0, prop, chr->unkAC8);
                sub_17570(chr, 0x200);
            } else {
                chr->unkAD0 = chr->unkB14;
                sub_267FF0(0, prop, chr->unkAC8);
                sub_17570(chr, 4);
            }
        }
        if (seen)
            sub_158DB0(prop, 0);
        break;
    }
}
