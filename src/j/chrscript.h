#ifndef CHRSCRIPT_H
#define CHRSCRIPT_H
/* parts that the scripts of characters have in common (0x261000 - 0x28C000); inlined in each of them. Names are guesses. */
#include "actors.h"
#include "game.h"
#include "level.h"
#include "model.h"
#include "random.h"
#include "sound.h"


int  animStateNearEnd(ObjInst *state, float margin);
int  sub_15B240(Prop *prop);
void sub_15D470(Prop *prop);


/* take over the state asked for, and count the time since bit 0x80 was set */
static __forceinline void scriptAdvance(Chr *chr)
{
    if (chr->nextState >= 0) {
        if (chr->nextState != chr->state) {
            chr->stateTime = 0.0f;
            chr->prevState = chr->state;
            chr->state = chr->nextState;
        }
        chr->nextState = -1;
    }
    if (chr->flags2C & 0x80) {
        float tick = 1.0f / dword_4E8CEC;
        chr->unkA90 += tick * dword_4E794C;
    } else
        chr->unkA90 = 0.0f;
}

/* the same; returns the result of sub_15E120 */
static __forceinline int scriptUpdate(Chr *chr)
{
    int seen = sub_15E120(chr, 1);
    scriptAdvance(chr);
    return seen;
}

/* go to a path node, or to the first player when it is negative. A macro: the original works out the node twice. */
#define SCRIPT_GO_TO(who, path) { \
    if ((path) < 0) \
        (who)->unk684 = g_players[0].prop->chr->node; \
    else \
        (who)->unk684 = (path); \
    (who)->unk9AC = 0; \
    (who)->unk9A8 = 0; \
}

/* a new state from now on. A macro with do .. while (0), as 0x2998E0 (k/boss81.cpp) shows it for the same step: there the original reads a state that is a field again
   at each use (29C143, 29C15D), which a function does not, and joins two endings (29B4F1), which a plain block does not. In 0x2784D0 an inline function gives other code at four places. */
#define scriptSetState(chr, to) do { \
    if ((chr)->state != (to)) { \
        (chr)->prevState = (chr)->state; \
        (chr)->state = (to); \
        (chr)->stateTime = 0.0f; \
        (chr)->nextState = (to); \
    } \
} while (0)

/* dead or not in the game any more; only for characters that are not players */
static __forceinline int chrIsGone(Chr *chr)
{
    Prop *prop = chr->prop;
    return prop && chr->index >= g_numPlayers && ((prop->flags & 0x100) || !(prop->room & 0xFFFF));
}

/* put the usual flags of this mode aside, before the state 32 */
static __forceinline void scriptPutAside(Chr *chr)
{
    chr->flagsAB8 = byte_7DE455 == 10 ? chr->flags10 : chr->flags18;
}

/* give back the flags that were put aside */
static __forceinline void scriptRelease(Chr *chr)
{
    sub_17570(chr, chr->flagsAB8);
    chr->flagsAB8 = 0;
}

/* the target is dead */
static __forceinline int scriptTargetGone(Chr *chr)
{
    return chr->target && chr->target->chr && (chr->target->chr->flags24 & 8);
}

/* the script goes on once this much time has gone by, and up to twice as much */
static __forceinline void scriptWait(Chr *chr, float seconds)
{
    float end = randomFloat() * seconds + chr->unkB30;
    chr->unk9E0 = end + seconds;
}
#endif
