#ifndef K_STATE_H
#define K_STATE_H
#include "actors.h"
#include "game.h"

/* take over the state asked for: the second part of scriptUpdate in j/chrscript.h. The scripts that use this change the result of its first part */
static __forceinline void takeNextState(Chr *chr)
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
#endif
