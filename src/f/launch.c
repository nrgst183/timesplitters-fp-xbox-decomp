/* The game that starts at once, from the arguments of the command line. */
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include "system.h"
#include "game.h"
#include "level.h"
#include "actors.h"
#include "maths.h"
#include "profile.h"
#include "loading.h"
#include "rules.h"
#include "matchvars.h"

/* isdigit as <ctype.h> has it without threads; with them it is a function */
#define IS_DIGIT(c) (MB_CUR_MAX > 1 ? _isctype(c, _DIGIT) : (_pctype[c] & _DIGIT))


void sub_302A20(void);
void sub_9E2C0(int i, int (*a)(int));
void sub_9E380(int (*a)(PropSpawnSetup *));
void sub_242680(void), sub_2426B0(void), sub_2426D0(Prop *p);
int  sub_242BA0(void);
int  sub_3D360(int i);
void sub_389B0();
int  sub_6A580(char *text);
Stage *stageFind(int id);

/* set the functions called with props and items */
void sub_1B5260(void)
{
    sub_302A20();
    sub_9E2C0(0, (int (*)(int))sub_242680);
    sub_9E2C0(1, (int (*)(int))sub_242BA0);
    sub_9E2C0(2, (int (*)(int))sub_2426B0);
    propSetHandler(0x2000, 0, sub_2426D0);
    sub_9E380((int (*)(PropSpawnSetup *))sub_35DE60);
}

/* the setup of the first level that is shown */
void sub_1B52B0(GameSetup *setup)
{
    memset(setup, 0, sizeof(*setup));
    setup->stage = 101;
    setup->unk00 = 1;
    setup->unk01 = 1;
    setup->unk02 = 0;
    setup->flags = 0xD840A;
    setup->mode = 9;
    setup->unk60 = 0;
    setup->difficulty = 1;
    setup->unk64 = 0;
    setup->unk90 = setup->cutscene = -1;
}

/* arguments: number of the stage, number of players */
/* NONMATCHING: the original keeps 0 in ebx for the whole function, ours uses `test` and constants. Differential test: INCOMPLETE with seeds 1, 77 and 5303 (87, 69 and 67% executed, nothing different) */
int sub_1B5300(int count, char **arguments)
{
    int i, n;

    sub_1B52B0(&dword_7EB300);
    dword_7EB300.stage = 103;
    if (count > 1 && IS_DIGIT(arguments[1][0]))
        dword_7EB300.stage = sub_6A580(arguments[1]);
    if (!(dword_7EB300.flags & 0x40) && stageFind(dword_7EB300.stage)->unk00 == 10) {
        dword_7EB300.flags = 0;
        dword_7EB300.mode = 10;
    }
    if (count > 2 && IS_DIGIT(arguments[2][0]))
        dword_7EB300.unk00 = dword_7EB300.unk01 = atoi(arguments[2]);
    if ((unsigned int)(dword_7EB300.unk00 - 1) >= 4)
        sub_389B0(0);
    n = 4;
    if (dword_7EB300.unk00 >= 4)
        n = dword_7EB300.unk00;
    for (i = 0; i < n; i++)
        if (!sub_696D0(i)) {
            char *name = strFormat("Player %d", i + 1);

            sub_69D90(i, name, 0);
        }
    sub_69A60(1);
    if (dword_7EB300.mode == 10) {
        if (!(dword_7EB300.flags & 0x40)) {
            n = sub_3C230("") && dword_7EB300.stage != 100 ? 2 : dword_7EB300.unk00;
            for (i = 0; i < n; i++)
                dword_7EB300.chr[i] = sub_64DD0(i, dword_7EB300.stage);
            dword_7EB300.mode = 10;
            dword_7EB300.flags &= 0xFFFE7BFD;
            if (!sub_3D360(4))
                dword_7EB300.difficulty = 1;
            if (sub_1CEB00(dword_7EB300.stage)) {
                dword_7EB300.flags |= 0x20000000;
                dword_7EB300.cutscene = 0;
                return 0;
            }
        }
    } else if (!(dword_7EB300.flags & 0x40)) {
        LevelSetup *setup = sub_6A7B0(dword_7EB300.stage);
        int set = setup ? setup->chrSet : 29;
        if (!sub_3D360(5))
            for (i = 0; i < dword_7EB300.unk00; i++)
                dword_7EB300.chr[i] = (unsigned char)dword_53D2D0[set].entry[i].type;
        if (!sub_3D360(6))
            for (i = 0; i < 10 - dword_7EB300.unk00; i++)
                dword_7EB300.chr[dword_7EB300.unk00 + i] = (unsigned char)dword_53D2D0[set].entry[i].type;
    }
    return 0;
}
