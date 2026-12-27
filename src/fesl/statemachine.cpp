/* flags: /GS */
/* a state and who wants to know when it changes */
#include "fesl/base.h"
#define SOURCE FESL_SOURCE("statemachine.cpp")
#define END_OF(array) ((array) + sizeof(array) / sizeof((array)[0]))

StateMachine::StateMachine()
{
    state = 0;
}

int StateMachine::get()
{
    return state;
}

void StateMachine::set(int newState, int *status)
{
    if (newState != state) {
        state = newState;
        for (Listener *l = listeners; l < END_OF(listeners); l++) {
            if (l->who)
                l->who->v00(newState, l->arg, status);
        }
    }
}

void StateMachine::add(FeslStateListener *who, int arg)
{
    for (Listener *l = listeners; l < END_OF(listeners); l++) {
        if (!l->who) {
            l->who = who;
            l->arg = arg;
            return;
        }
    }
    FESL_ASSERT(false, 107);
}

void StateMachine::remove(FeslStateListener *who)
{
    for (Listener *l = listeners; l < END_OF(listeners); l++) {
        if (l->who == who) {
            l->who = 0;
            l->arg = 0;
            return;
        }
    }
}

StateMachine *sub_3C1260()
{
    return new StateMachine;
}
