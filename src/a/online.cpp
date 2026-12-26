#include <string.h>
#include <stdio.h>
#include <xtl.h>

/* online session glue: result callbacks store a status and a value that the menus poll */

#include "engine.h"

extern "C" {
#include "net.h"

extern int dword_665908, dword_66591C, dword_665920;
extern int dword_666040[], dword_686644;

int  sub_2DFC0(void);
int  sub_2EBC0(void);
void sub_2E280(void);

int  sub_2B8F0(void) { return 3; }
int  sub_2D090(void) { return 2; }
void sub_2DC50(void) { dword_665908 = 1; }
int  sub_2DC60(void) { dword_665908 = 2; return 1; }

void sub_2E1D0(void)
{
    int tries = 20;
    do {
        if (!sub_2DFC0())
            break;
    } while (tries--);
    if (sub_2EBC0()) {
        do {
        } while (sub_2EBC0());
    }
}

void sub_2E200(void) { dword_66591C = 1; }
int  sub_2E210(void) { dword_66591C = 2; return 1; }
void sub_2E220(void) { dword_665920 = 1; }
int  sub_2E230(void) { dword_665920 = 2; return 1; }
void sub_2E240(void) { dword_665920 = 0; dword_66591C = 0; }

int sub_2E250(void)
{
    if (dword_665920 || dword_66591C)
        return 0;
    sub_2E280();
    return 1;
}

int  sub_2E4A0(void) { return dword_666040[dword_774040.client]; }
void sub_2E510(void) { dword_686644 = 1; }
int  sub_2E520(void) { return 36; }

/* leave to the dashboard */
void sub_31AB0(void)
{
    LAUNCH_DATA d;
    LD_LAUNCH_DASHBOARD *p = (LD_LAUNCH_DASHBOARD *)&d;
    p->dwReason = 8;
    p->dwContext = 0;
    p->dwParameter1 = 0;
    p->dwParameter2 = 0;
    XLaunchNewImage(0, &d);
}

void sub_31AE0(void)
{
    LAUNCH_DATA d;
    LD_LAUNCH_DASHBOARD *p = (LD_LAUNCH_DASHBOARD *)&d;
    p->dwReason = 6;
    p->dwContext = 0;
    p->dwParameter1 = 0;
    p->dwParameter2 = 0;
    XLaunchNewImage(0, &d);
}

int sub_31FE0(void) { return ((unsigned char *)sub_35E240(0))[18] & 1; }
int sub_32000(unsigned char *a) { return a[18] & 1; }
int sub_32010(void) { return !(sub_35E240(0)->flags & 0x80000); }

extern int dword_66648C[][4];

void sub_31B10(void)
{
    LAUNCH_DATA d;
    LD_LAUNCH_DASHBOARD *p = (LD_LAUNCH_DASHBOARD *)&d;
    p->dwReason = 7;
    p->dwContext = 0;
    p->dwParameter1 = 0;
    p->dwParameter2 = 0;
    XLaunchNewImage(0, &d);
}

void sub_30990(int player);

void sub_2E360(int player)
{
    dword_666040[player] = 0;
    memset(dword_66648C[player], 0, 4);
    sub_30990(player);
}

void sub_2F110(void);

void sub_2E270(void)
{
    while (sub_2EBC0())
        ;
    sub_2F110();
}

extern unsigned int dword_4C0458, dword_4C045C;
int sub_3C400(void) { return dword_4C0458; }
int sub_3C410(void) { return dword_4C045C; }
bool sub_3C420(void) { return dword_4C045C == 9 && dword_4C0458 == 16; }

/* command line switches */
extern int dword_6B7A8C, dword_6B7A94, dword_6B7A98, dword_4C0468, dword_6B7A9C, dword_6B7AA0, dword_6B7AA4, dword_6B7A28[];
int sub_3D2B0(char *arg) { dword_6B7A8C = strcmp(arg, "server") == 0; return 1; }
int sub_3D300(void) { dword_6B7A94 = 1; return 1; }
int sub_3D310(void) { dword_6B7A98 = 1; return 1; }
int sub_3D320(void) { dword_4C0468 = 0; return 1; }
int sub_3D330(void) { dword_6B7A9C = 1; return 1; }
int sub_3D340(void) { dword_6B7AA0 = 1; return 1; }
int sub_3D350(void) { dword_6B7AA4 = 1; return 1; }
int sub_3D360(int i) { return dword_6B7A28[i]; }

}
