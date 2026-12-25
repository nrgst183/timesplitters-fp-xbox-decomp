#include "system.h"
#include "level.h"
#include "sound.h"
#include "game.h"
#include "cpu.h"
#include "loading.h"
#include "drawcalls.h"
extern int dword_7497B4;    /* pause state: 0 running, 1 paused, -1 resume requested */
extern int dword_74A9B8;    /* level timer, frames */
extern int dword_6D60F0;

int musicIsMuted(void);

void gameSetPaused(int pause)
{
    if (dword_7497B4 == 0 && pause)
        dword_7497B4 = 1;
    if (dword_7497B4 != 0 && !pause)
        dword_7497B4 = -1;
}

int gameIsPaused(void)
{
    return dword_7497B4 != 0;
}

void levelTimerReset(void)
{
    dword_74A9B8 = 0;
}

void levelTimerUpdate(void)
{
    if (sub_45AA0() || !dword_535EA8[sub_6A590()][0] || (dword_6D60F0 && sub_1CEB00(dword_79094C)) || musicIsMuted())
        dword_74A9B8 += dword_4E7940;
}

/* level time in seconds */
float levelTimerSeconds(void)
{
    return dword_74A9B8 * (dword_4E8CEC == 50 ? 0.02f : 0.016683351f);
}

extern int   dword_7A58A0[5];                   /* times of the last frames */
extern float dword_7A58C0[5], dword_7A58E0[5];  /* parts of a frame that were used; dword_7A58D0 is the last of the first */
extern int   dword_7497AC, dword_7497B8, dword_7497BC;
void sub_455B0(void);
void sub_455C0(void);
void sub_150190(void);

/* the clock of the game: waits for a new frame and counts how many went by */
void sub_1538C0(void)
{
    int i;

    for (i = 0; i < 4; i++) {
        dword_7A58A0[i] = dword_7A58A0[i + 1];
        dword_7A58E0[i] = dword_7A58E0[i + 1];
        dword_7A58C0[i] = dword_7A58C0[i + 1];
    }
    do {
        dword_7497A8 = sub_22030();
        dword_4E7940 = dword_7497A8 - dword_7A58A0[3];
    } while (dword_4E7940 < 1);
    dword_4E7940 = dword_7497A8 - dword_7A58A0[3];
    dword_7A58A0[4] = dword_7497A8;
    dword_7A58E0[4] = (float)((float)asmCycles() / (double)(733333333 / dword_4E8CEC));
    dword_7497AC = dword_7A58A0[4];
    if (dword_4E7940 > 3)
        dword_4E7940 = 3;
    else if (dword_4E7940 == 0)
        dword_4E7940 = 1;
    dword_4E7948 = (float)dword_4E7940;
    dword_7497B8++;
    if (dword_4E7940 > 1)
        dword_7497BC++;
    switch (dword_7497B4) {
    case 0:
        dword_4E7944 = dword_4E7940;
        dword_4E794C = dword_4E7948;
        break;
    case -1:
        dword_4E7940 = 1;
        dword_4E7944 = 1;
        dword_4E7948 = 1.0f;
        dword_4E794C = 1.0f;
        dword_7497B4 = 0;
        sub_455C0();
        break;
    default:
        if (dword_4E7944)
            sub_455B0();
        dword_4E7944 = 0;
        dword_4E794C = 0.0f;
        break;
    }
    dword_7497B0 += dword_4E7940;
    sub_150190();
}
