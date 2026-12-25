/* 0x03D370-0x03D6A4: the loop that loads a level and runs it */
#include "actors.h"
#include "cpu.h"
#include "game.h"
#include "draw.h"
#include "net.h"
#include "level.h"
#include "pak.h"
#include "drawstate.h"
#include "drawcalls.h"
#include "worldcalls.h"
#include "netcalls.h"

void debugNull();
int  printf(const char *format, ...);

extern int dword_4C0A28, dword_4C0A2C;          /* 1: the level is loaded; 1: leave it */
extern int dword_6B7ABC, dword_6B7AC0, dword_6B7AC4, dword_6B7AC8;    /* counts of what was drawn */
extern volatile int dword_6B7AD4;               /* 0 and 1 in turn, a frame each; volatile for the other thread (guess): without it two registers differ in sub_3D370 */

void sub_3C440(void);
void sub_153B00(void), sub_1538C0(void), sub_17D20(void), sub_17E90(int), sub_23230(void);

void heapReset(void), blockFreePools(void), sub_61680(void), sub_670C0(void);
void sub_1CDAF0(void), sub_1CDD60(void), sub_6ED70(void), memResetLevel(void), sub_3DB70(void), heapInit(void);
void blockClearPools(void), sub_69EE0(int keep), sub_18D20(void), pakCloseAll(void), sub_405B0(void), sub_56040(void);
int sub_35DE70(void);
void sub_156A80(void), loadScreenBegin(void), sub_356560(void), sub_67280(void), sub_1CDB80(void), sub_1CDC50(void), sub_454F0(void);
void sub_63390(void), sub_85B80(void), sub_63900(void), loadScreenFinish(void), sub_1CDE30(void), sub_6EC10(void), sub_68610(void);
void sub_837C0(void), clockSetFromSystem(void), sub_8BD20(void), sub_2FF60(void), sub_357540(void), sub_353BD0(void), sub_301B0(void);
void sub_65F40(void);

/* runs the level until somebody leaves it */
static void sub_3D370(void)
{
    int last = -1, before = -1;
    int i;

    __wbinvd();
    debugNull();
    while (!dword_4C0A2C) {
        debugNull();
        dword_6B7AB0 = 0;
        dword_6B7AB4 = 0;
        dword_6B7AB8 = 0;
        dword_6B7AC0 = 0;
        dword_6B7AC4 = 0;
        dword_6B7ABC = 0;
        dword_6B7AC8 = 0;
        dword_6B7AF0++;
        sub_3C440();
        sub_153B00();
        dword_6B7AD4 = 1 - dword_6B7AD4;
        sub_1538C0();
        sub_17D20();
        sub_232A0();
        sub_23300();
        sub_17E90(before);
        before = last;
        last = dword_7497B0;
    }
    for (i = 0; i < 5; i++) {
        debugNull();
        sub_232A0();
        sub_23300();
    }
    sub_23230();
}

/* loads a level, runs it, and so on for ever */
void sub_3D440(void)
{
    printf("cpu thread started\n");
    sub_1538C0();
    for (;;) {
        /* the escape sequences lack their first character: as in the original */
        printf("TF", "e[1;33m### ###  #  ##  ###\n#    #  # # # #  #\n###  #  ### ##   #\n  #  #  # # # #  #\n###  #  # # # #  #e[0m  %s\n\n",
               dword_6B7AA8 ? "restart" : "from scratch");
        printf("--- START LOADING LEVEL ---\n");
        screenSetRect(0.0f, 0.0f, (float)dword_4E8CF0, (float)dword_4E8CF4);
        if (dword_6B7AA8) {
            dword_4C0A28 = 1;
            debugNull();
            heapReset();
            blockFreePools();
            sub_61680();
            sub_670C0();
            sub_1CDAF0();
            sub_1CDD60();
            sub_6ED70();
        } else {
            if (onlineIsLive())
                sub_370C0();
            dword_4C0A28 = 0;
            memResetLevel();
            sub_3DB70();
            heapInit();
            blockClearPools();
            sub_61680();
            sub_69EE0(1);
            sub_18D20();
            sub_3E820(0);
            pakCloseAll();
            if (dword_7DE340.stage != 103)
                pakOpen("pak/arcade/l_103.pak", 0, 1);
            if (onlineIsLive())
                sub_370C0();
            sub_405B0();
            sub_56040();
            sub_156A80();
            loadScreenBegin();
            sub_356560();
            if (dword_7DE340.stage == 103)
                pakOpen("pak/arcade/l_103.pak", 1, 1);
            sub_67280();
            sub_1CDB80();
            if (onlineIsLive())
                sub_370C0();
            sub_1CDC50();
            sub_454F0();
            sub_63390();
            if (netIsActive() && onlineIsLive())
                sub_370C0();
            sub_85B80();
            if (netIsActive() && onlineIsLive())
                sub_370C0();
            sub_63900();
            if (netIsActive() && onlineIsLive())
                sub_370C0();
            dword_4C0A28 = 1;
            loadScreenFinish();
            if (sub_35DE70() && sub_64D10() && !(g_gameFlags & 0x20000000))
                debugNull(sub_64D90(dword_79094C)->introScene, 0);
            sub_1CDE30();
            sub_6EC10();
        }
        debugNull();
        sub_68610();
        sub_837C0();
        sub_153B00();
        clockSetFromSystem();
        sub_1538C0();
        dword_4C0A2C = 0;
        sub_8BD20();
        sub_2FF60();
        sub_357540();
        sub_3D370();
        sub_353BD0();
        sub_301B0();
        sub_65F40();
    }
}

void sub_3D6A0(int first) { sub_3D440(); }
