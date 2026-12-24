/* 0x046F40: a sound that fills some rooms. sub_468A0 is called, not inlined: another file than music2.c */
#include "types.h"
#include "sound.h"
#include "maths.h"
#include "game.h"
#include "actors.h"
#include "../i/i.h"

/* a sound that fills some rooms: rooms ends with -100; -101 makes the rooms behind it half as loud */
void sub_46F40(int sound, LoopSound *state, int *rooms, float elsewhere)
{
    float volume = 0.0f;
    int i, count;

    if (rooms) {
        float sum = 0.0f;
        count = 0;
        for (i = 0; i < g_numPlayers; i++) {
            if (g_players[i].controller > -1) {
                int *r = rooms;
                float here = 1.0f;
                while (*r != -100) {
                    if (*r == -101)
                        here = 0.5f;
                    else if (*r == g_players[i].view->room)
                        goto found;
                    r++;
                }
                here = elsewhere;
found:
                sum += here;
                count++;
            }
        }
        volume = sum / count;
    }
    approachValue(&state->volume, volume, 0.025f);
    sub_468A0(&state->handle, 0, sound, state->volume, 50.0f, 1.0f, 0);
}
