/* 0x274690 - 0x275EE1, the tasks of the characters in the capture mode */
#include <string.h>
#include "j.h"
#include "level.h"
#include "actors.h"
#include "game.h"
#include "maths.h"
#include "chrscript.h"
#include "paths.h"
#include "spawn.h"
#include "scenes.h"
#include "chrcalls.h"

void *memAlloc(int size, int memType);

typedef struct HostageScore { int unk0, unk4, unk8; } HostageScore;

extern HostageScore *dword_74C3BC;
extern int dword_520588[];      /* four numbers of characters by the state of the flag */

int   sub_274350(int player);
int   sub_274400(int player);
int   sub_274450(int player);
Prop *sub_2744F0(int player);
int   sub_2744A0(int player);
Prop *sub_274570(int player);

#define SQ(x) ((x) * (x))
#define DIST_SQ(a, b) ((SQ((a)->pos.x - (b)->pos.x)) + (SQ((a)->pos.y - (b)->pos.y)) + (SQ((a)->pos.z - (b)->pos.z)))

/* its flags in this mode */
static __forceinline __int64 chrFlags(Chr *chr)
{
    return byte_7DE455 == 10 ? chr->flags10 : chr->flags18;
}

static __forceinline HostageScore *chrScore(Chr *chr)
{
    return byte_7DE455 != 2 ? 0 : &dword_74C3BC[chr->index - g_numPlayers];
}

/* aim at the target while it is in sight; a guess */
static __forceinline void lookAtTarget(Prop *prop, Chr *chr, int seen)
{
    if (chr->index == dword_7A3500)
        sub_2B4870(prop);
    if (chr->target && sub_161730(prop, &chr->target->pos, chr->unk9BC)) {
        if (seen) {
            chr->flags28 &= ~0x40000;
            chr->flags28 |= 2;
        }
    } else
        chr->flags28 |= 0x40000;
}

/* walk on without aiming */
static __forceinline void walkOn(Prop *prop, Chr *chr)
{
    sub_15B1B0(prop, 1);
    sub_1594E0(prop);
    sub_15CD00(prop);
    chr->flags28 |= 0x40000;
    sub_5C1C0(prop->obj, 2, 0.4f);
}

/* the counters of the two teams, and one for each player who is not at a pad */
void sub_274650(void)
{
    dword_74C3B8 = memAlloc(0x100, 1);
    dword_74C3BC = memAlloc((byte_7DE402 * sizeof(HostageScore) + 15) & ~15, 1);
}

static __forceinline int isHostile(int a, int b)
{
    return sub_15BD00(a, b)->hostile;
}

/* script: goes with the character Chr.unkA98 */
void sub_274690(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = scriptUpdate(chr);
    Chr *leader;
    int visible;
    if (!chr->unkA98) {
        sub_17570(chr, 0x10);
        return;
    }
    leader = ((Prop *)chr->unkA98)->chr;
    visible = isHostile(chr->index, leader->index);
    if (chr->target && seen && !(chr->target->chr->flags24 & 8)) {
        sub_17570(chr, 4);
        return;
    }
    if (chr->index == dword_7A3500)
        sub_2B53F0(prop);
    switch (chr->state) {
    case 2:
        if (DIST_SQ(chr->prop, (Prop *)chr->unkA98) > 144.0f || !visible) {
            SCRIPT_GO_TO(chr, leader->node);
            scriptSetState(chr, 1);
        }
        lookAtTarget(prop, chr, seen);
        sub_27C9A0(prop);
        chr->flags28 |= 0x40000;
        sub_5C1C0(prop->obj, 2, 0.4f);
        if (chr->unkA98) {
            float matrix[16];
            Vec3 at;
            at.x = 0.0f;
            at.y = 0.0f;
            at.z = 10.0f;
            sub_153440(matrix, ((Prop *)chr->unkA98)->heading * 0.017453292f);
            matRotateVec(matrix, &at);
            at.x += ((Prop *)chr->unkA98)->pos.x;
            at.y += ((Prop *)chr->unkA98)->pos.y;
            at.z += ((Prop *)chr->unkA98)->pos.z;
            sub_159150(prop, &at, 0);
        }
        break;
    case 1:
        if (sub_9D4A0(pathGetNode(chr->unk684)) != sub_9D4A0(pathGetNode(leader->node)))
            SCRIPT_GO_TO(chr, leader->node);
        if (sub_15D500(prop, chr->unk684) || (visible && DIST_SQ(prop, (Prop *)chr->unkA98) < 64.0f))
            scriptSetState(chr, 2);
        lookAtTarget(prop, chr, seen);
        walkOn(prop, chr);
        break;
    case 0:
        if (!chr->unkA98) {
            sub_17570(chr, 0x10);
            return;
        }
        SCRIPT_GO_TO(chr, leader->node);
        scriptSetState(chr, 1);
        break;
    }
    if (chr->flags28 & 1) {
        scriptPutAside(chr);
        sub_17570(chr, 32);
    }
}

/* script: fetches the flag of the others and takes it home */
void sub_274BA0(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = scriptUpdate(chr);
    Prop *holder = sub_274510(chr->team);
    Prop *flag;
    if (holder && prop != holder) {
        chr->unkA98 = (int)holder;
        sub_17570(chr, 0x8000000);
        return;
    }
    if (chr->index == dword_7A3500)
        sub_2B53F0(prop);
    switch (chr->state) {
    case 2:
        if (holder && prop != holder) {
            chr->unkA98 = (int)holder;
            sub_17570(chr, 0x8000000);
        } else if (sub_15D500(prop, chr->unk684)) {
            int node = sub_2744C0(chr->team);
            SCRIPT_GO_TO(chr, node);
            scriptSetState(chr, 1);
        }
        lookAtTarget(prop, chr, seen);
        walkOn(prop, chr);
        break;
    case 1:
        flag = sub_2744F0(chr->team);
        if (!holder) {
            int node = sub_274450(chr->team);
            if (node != chr->unk684)
                SCRIPT_GO_TO(chr, node);
        }
        if (sub_15D500(prop, chr->unk684) || (holder && prop == holder)) {
            int node = sub_2744A0(chr->team);
            SCRIPT_GO_TO(chr, node);
            scriptSetState(chr, 2);
        } else if (DIST_SQ(chr->prop, flag) > 900.0f) {
            if (chr->target && seen && chr->unkAF4 < 900.0f && !(chr->target->chr->flags24 & 8))
                sub_17570(chr, 4);
        }
        lookAtTarget(prop, chr, seen);
        walkOn(prop, chr);
        break;
    case 0:
        if (holder && prop == holder) {
            int node = sub_2744A0(chr->team);
            SCRIPT_GO_TO(chr, node);
            scriptSetState(chr, 2);
        } else {
            int node = sub_274450(chr->team);
            SCRIPT_GO_TO(chr, node);
            scriptSetState(chr, 1);
        }
        break;
    }
    if (chr->flags28 & 1) {
        scriptPutAside(chr);
        sub_17570(chr, 32);
    }
}

/* script: brings the own flag back, or attacks who carries it */
void sub_275050(Prop *prop)
{
    Chr *chr = prop->chr;
    int seen = scriptUpdate(chr);
    Prop *thief = sub_274570(chr->team);
    int node;
    if (chr->index == dword_7A3500)
        sub_2B53F0(prop);
    switch (chr->state) {
    case 2:
        if (thief) {
            chr->target = thief;
            SCRIPT_GO_TO(chr, thief->chr->node);
            scriptSetState(chr, 1);
        } else {
            node = sub_274400(chr->team);
            if (chr->unk684 != node)
                SCRIPT_GO_TO(chr, node);
        }
        if (sub_15D500(prop, chr->unk684))
            sub_17570(chr, 0x10);
        lookAtTarget(prop, chr, seen);
        walkOn(prop, chr);
        break;
    case 1:
        if (!thief) {
            chr->unkAF0 = sub_2744E0(chr->team);
            node = sub_274400(chr->team);
            SCRIPT_GO_TO(chr, node);
            scriptSetState(chr, 2);
        } else {
            if (chr->unk684 != thief->chr->node)
                SCRIPT_GO_TO(chr, thief->chr->node);
            if (sub_15D500(prop, chr->unk684) || DIST_SQ(chr->prop, thief) < 225.0f) {
                chr->target = thief;
                sub_17570(chr, 4);
            }
        }
        lookAtTarget(prop, chr, seen);
        walkOn(prop, chr);
        break;
    case 0:
        if (thief) {
            chr->target = thief;
            SCRIPT_GO_TO(chr, thief->chr->node);
            scriptSetState(chr, 1);
        } else {
            chr->unkAF0 = sub_2744E0(chr->team);
            node = sub_274400(chr->team);
            SCRIPT_GO_TO(chr, node);
            scriptSetState(chr, 2);
        }
        lookAtTarget(prop, chr, seen);
        walkOn(prop, chr);
        break;
    }
    if (chr->flags28 & 1) {
        scriptPutAside(chr);
        sub_17570(chr, 32);
    }
}

/* how well one of the four tasks suits the character: 0 fetch, 1 bring home; a guess */
static float sub_275530(Chr *chr, int task)
{
    float value = 0.0f;
    int team = chr->team;
    int node;
    Prop *holder;
    switch (task) {
    case 0:
        if (sub_274330(team))
            node = sub_274570(team)->chr->node;
        else
            node = sub_274400(team);
        value = 1000.0f - sub_275F40(sub_9D4A0(pathGetNode(chr->node)), sub_9D4A0(pathGetNode(node)));
        break;
    case 1:
        if (sub_274350(team)) {
            holder = sub_274510(team);
            if (chr->prop == holder)
                return 3.4028235e38f;
            node = holder->chr->node;
        } else
            node = sub_274450(team);
        value = 1000.0f - sub_275F40(sub_9D4A0(pathGetNode(chr->node)), sub_9D4A0(pathGetNode(node)));
        break;
    case 2:
        value = 0.0f;
        break;
    case 3:
        value = 0.0f;
        break;
    }
    return value;
}

/* 1 when it need not go on waiting: nobody of its team waits for the same thing. A guess */
int sub_2756A0(Chr *chr, int *key)
{
    HostageScore *s = chrScore(chr);
    int i;
    if (s->unk0 == 1)
        return 1;
    for (i = g_numPlayers; i < dword_74C37C; i++) {
        Chr *c = dword_7A3580[i];
        s = chrScore(c);
        if (c != chr && c->team == chr->team && !(c->flags24 & 8) && s->unk0 == 2 && c->unkA98 == *key)
            return 0;
    }
    return 1;
}

static __inline float sumSq(float x, float y, float z)
{
    return x * x + y * y + z * z;
}

/* the same added up in steps, y first */
static __inline float lengthSq(float x, float y, float z)
{
    float square = y * y;
    square += z * z;
    square += x * x;
    return square;
}

/* what a character of the capture mode does for its task, at once when that has changed */
static void sub_275760(int changed, Chr *chr)
{
    HostageScore *s = chrScore(chr);
    Prop *holder, *base;
    int now;
    if (chr->flags24 & 8)
        return;
    if (chrFlags(chr) & 0xE2)
        return;
    switch (s->unk0) {
    case 2:
        if (changed || dword_7DE318 - s->unk4 > dword_4E8CEC * 0.5f) {
            Prop *leader;
            Chr *lead;
            now = dword_7DE318;
            if (sub_174E0(chr, 0x8000004))
                return;
            leader = (Prop *)chr->unkA98;
            lead = 0;
            if (chr->unkA98)
                lead = ((Prop *)chr->unkA98)->chr;
            if (!leader || (lead->flags24 & 8) || sumSq(chr->prop->pos.x - leader->pos.x, chr->prop->pos.y - leader->pos.y, chr->prop->pos.z - leader->pos.z) > 144.0f) {
                int best = -1, other = -1;
                float bestDist = 3.4028235e38f, otherDist = 3.4028235e38f;
                int i;
                s->unk4 = now;
                for (i = 0; i < g_numPlayers; i++) {
                    Chr *c = g_players[i].prop->chr;
                    if (chr->team == c->team && !(c->flags24 & 8)) {
                        float dist = sumSq(chr->prop->pos.x - c->prop->pos.x, chr->prop->pos.y - c->prop->pos.y, chr->prop->pos.z - c->prop->pos.z);
                        if (!sub_2756A0(chr, (int *)c)) {
                            if (best == -1 && dist < otherDist) {
                                otherDist = dist;
                                other = i;
                            }
                        } else if (dist < bestDist) {
                            bestDist = dist;
                            best = i;
                        }
                    }
                }
                if (best == -1)
                    best = other;
                if (best >= 0) {
                    chr->unkA98 = (int)g_players[best].prop;
                    sub_17570(chr, 0x8000000);
                }
            }
        }
        break;
    case 1:
        if (changed || dword_7DE318 - s->unk4 > dword_4E8CEC * 0.5f) {
            if (sub_17540(chr, 0x2000000))
                return;
            holder = sub_274510(chr->team);
            base = sub_2744F0(chr->team);
            s->unk4 = dword_7DE318;
            if (holder && chr->prop == holder)
                sub_17570(chr, 0x2000000);
            else if (!holder) {
                if (lengthSq(chr->prop->pos.x - base->pos.x, chr->prop->pos.y - base->pos.y, chr->prop->pos.z - base->pos.z) < 400.0f)
                    sub_17570(chr, 0x2000000);
                else if (!sub_174E0(chr, 0xC40004))
                    sub_17570(chr, 0x2000000);
            } else if (!sub_174E0(chr, 0x8000004)) {
                chr->unkA98 = (int)holder;
                sub_17570(chr, 0x8000000);
            }
        }
        break;
    case 0:
        if (sub_274380(chr->team)) {
            sub_17570(chr, 0x10);
            return;
        }
        if (changed || dword_7DE318 - s->unk4 > dword_4E8CEC * 0.5f) {
            if (sub_17540(chr, 0x4000000))
                return;
            holder = sub_274570(chr->team);
            s->unk4 = dword_7DE318;
            if (!sub_174E0(chr, 4) || (holder && sumSq(chr->prop->pos.x - holder->pos.x, chr->prop->pos.y - holder->pos.y, chr->prop->pos.z - holder->pos.z) > 272.25f))
                sub_17570(chr, 0x4000000);
        }
        break;
    }
}

int sub_275BB0(Chr *chr)
{
    int result = 1;
    if (byte_7DE455 == 2) {
        if (!chrScore(chr)->unk0)
            result = 0;
    }
    return result;
}

int sub_275BE0(Prop *prop, int event, int unused1, int unused2)
{
    int result = 0;
    if (event == 1002) {
        Chr *chr = prop->chr;
        HostageScore *s = chrScore(chr);
        switch ((unsigned __int64)chr->flagsAA8) {
        case 1:
        case 2:
        case 4:
        case 0x2000000:
        case 0x4000000:
            return 0;
        }
        if (chrFlags(chr) & 2)
            return 0;
        if (chr->flags24 & 8)
            return 0;
        switch (s->unk0) {
        case 0:
            s->unk4 = dword_7DE318;
            sub_17570(chr, 0x4000000);
            result = -2;
            break;
        case 1:
        case 2:
        case 3:
            return 0;
        }
    }
    return result;
}

/* choose the task of a character: the first one that has too few of its team, or that suits it better than another */
void sub_275CC0(Chr *chr)
{
    int task = 3;
    int changed = 0;
    int hidden = dword_74C3B8[chr->team * 4 - 2];
    HostageScore *s = chrScore(chr);
    int count[4];
    int i, j;
    memset(count, 0, sizeof(count));
    for (i = g_numPlayers; i < dword_74C37C; i++) {
        Chr *c = dword_7A3580[i];
        if (chr->team == c->team && chr->index != c->index && !(c->flags24 & 8))
            count[chrScore(c)->unk0]++;
    }
    if (chr->unk080)
        task = 1;
    else {
        for (j = 0; j < 4; j++) {
            int need = dword_520588[hidden * 4 + j];
            if (j == 2)
                need = dword_74C3B8[chr->team * 4 - 3];
            else if (j == 3)
                need = dword_74C3B8[chr->team * 4 - 4];
            if (count[j] < need) {
                task = j;
                break;
            }
            if (s->unk0 >= j) {
                float value = sub_275530(chr, j);
                int better = 0;
                for (i = g_numPlayers; i < dword_74C37C && better < need; i++) {
                    Chr *c = dword_7A3580[i];
                    if (c->team == chr->team && chr->index != c->index && chrScore(c)->unk0 == j && sub_275530(c, j) >= value)
                        better++;
                }
                if (better < need) {
                    task = j;
                    break;
                }
            }
        }
    }
    if (s->unk0 != task) {
        s->unk4 = dword_7DE318;
        s->unk0 = task;
        changed = 1;
    }
    sub_275760(changed, chr);
}
