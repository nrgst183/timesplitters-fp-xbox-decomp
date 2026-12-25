#include "online.h"
#include "game.h"
#include "system.h"
#include "menu.h"
#include "net.h"
#include "netcalls.h"
#include "frontvars.h"


int sub_35E950(void)
{
    return dword_774024 == 0;
}

int onlineIsLive(void)
{
    return dword_774024 == 1;
}

int sub_35E970(void)
{
    return dword_76BBC8;
}

/* the connection was lost, with the reason kept by sub_35EA20 */
void sub_35E980(void)
{
    if (dword_76BBD8 && !(frontVars.changed & 1)) {
        dword_76BBC8 = dword_76BBD8;
        dword_76BBD8 = 0;
        if (!sub_356DE0() && dword_79094C != 102 && !(g_gameFlags & 0x40)) {
            sub_356BB0("d:/build/game/online/shared_online.c", 436, 1);
            if (dword_76BBC8 == 1) {
                sub_35E900();
                frontGoto(0, 149);
            } else if (dword_76BBC8 == 2)
                frontGoto(0, 150);
        } else if (dword_76BBC8 != 3 || dword_79094C == 102)
            sub_65420();
    }
}

void sub_35EA20(int value)
{
    dword_76BBD8 = value;
}

void sub_35EA30(void)
{
    if (dword_774024 == 1) {
        sub_370E0();
        sub_372F0();
        sub_35E550();
        sub_35DE70();
        sub_389B0();
        sub_300D0();
        sub_389B0();
        sub_35FBA0();
        sub_35E980();
        sub_35E6D0();
    }
}

void sub_35E760(void)
{
    sub_389B0();
    sub_35EA70();
    sub_2FFD0();
    sub_389B0();
    dword_76BBD4 = 1;
    dword_76BBCC = 0;
    dword_76BBD0 = 0;
}

void  sub_2F920(void);
void  sub_35E530(void);
void  sub_35E150(void);
void  sub_362F0(void);
void  sub_35F1A0(void);
void  sub_371D0(void);
void  sub_352850(int value);
void  sub_34920(void);
int   sub_36240(void);
void  sub_35E510(void);
int   sub_3ACB0(void);
void  sub_3B370(void);
int   sub_3C070(void);
int   sub_35FA30(void);
int   sub_35FD00(void);

/* one step of the start after signing in: 1 going on, 2 done, -1 failed or too slow */
int sub_35E790(void)
{
    int result;

    dword_76BBCC++;
    dword_76BBD0++;
    switch (dword_76BBD4) {
    case 1:
        dword_76BBD4 = 2;
        dword_76BBCC = 0;
        break;
    case 2:
        dword_774020 = sub_35FA30();
        dword_76BBD4 = 3;
        dword_76BBCC = 0;
        sub_34920();
        break;
    case 3:
        result = sub_36240();
        if (result == 2) {
            dword_76BBD4 = 4;
            dword_76BBCC = 0;
        } else if (result == -1)
            return -1;
        break;
    case 4:
        sub_35E510();
        dword_76BBD4 = 5;
        dword_76BBCC = 0;
        break;
    case 5:
        result = sub_3ACB0();
        if (result == 2) {
            dword_76BBD4 = 6;
            dword_76BBCC = 0;
        } else if (result == -1)
            return -1;
        break;
    case 6:
        sub_3B370();
        dword_76BBD4 = 7;
        dword_76BBCC = 0;
        break;
    case 7:
        if (sub_3C070()) {
            dword_76BBD4 = 8;
            dword_76BBCC = 0;
        }
        break;
    case 8:
        if (!dword_774020 || !sub_35FD00() || dword_76BBCC > dword_4E8CEC * 15) {
            dword_76BBD4 = 9;
            dword_76BBCC = 0;
        }
        break;
    case 9:
        return 2;
    }
    if (dword_76BBCC > dword_4E8CEC * 15 || dword_76BBD0 > dword_4E8CEC * 30)
        return -1;
    return 1;
}

/* leaves Live */
void sub_35E900(void)
{
    sub_356BB0("d:/build/game/online/shared_online.c", 303, 1);
    sub_389B0();
    sub_2F920();
    sub_35E530();
    sub_35E150();
    sub_362F0();
    sub_35F1A0();
    sub_371D0();
    dword_774024 = 0;
    sub_352850(0);
}
