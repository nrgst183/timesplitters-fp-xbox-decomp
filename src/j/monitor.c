/* 0x246D10 - 0x247B30 */
#include <string.h>
#include "j.h"
#include "sound.h"
#include "pool.h"
#include "system.h"
#include "actors.h"
#include "physics.h"
#include "level.h"


extern int dword_75EB00;
extern int  dword_51AE34;
extern void *dword_75EB04;
extern int  dword_75EB08;

int sub_246D10(void)
{
    return dword_75EAF8 == 0;
}

int sub_246D20(Prop *c)
{
    dword_75EAF8 = c;
    dword_75EB00 = 1;
    if (!dword_75EAE4)
        dword_75EAE4 = 1;
    return 1;
}

void sub_246E40(void)
{
    if (dword_75EAF8) {
        padConsumeAll(dword_75EAF8->player->num);
        sub_D4BE0(dword_75EAF8->player);
        dword_75EB00 = 0;
        dword_75EAF8 = 0;
        if (dword_75EAE4 == 1)
            dword_75EAE4 = 0;
    }
}

Prop *sub_246EA0(void)
{
    return dword_75EAF8;
}

int sub_2474E0(void)
{
    int i;
    for (i = 0; i < 3; i++) {
        if (dword_75EAB0[i].spinning)
            return 0;
        if (dword_75EAB0[i].angle != dword_75EAB0[i].target)
            return 0;
    }
    return 1;
}

void sub_247510(void)
{
    if (dword_51AE34 < 0) {
        SoundRequest s;
        sub_45390(&s);
        s.id = 925;
        dword_51AE34 = sub_45820(&s);
    }
}

void sub_2479D0(void)
{
    dword_75EB08 = 0;
    memset(dword_75EB04, 0, 4 * 92);
    poolReset(&dword_78B720);
    poolInit(&dword_78B720, 92, dword_75EB04, 4);
}

void sub_247B30(Prop *p, Vec3 *out)
{
    Vec3 *m = (Vec3 *)bodyGet(p->body);
    out->x = 0.0f - m->x;
    out->y = 0.0f - m->y;
    out->z = 0.0f - m->z;
}

void sub_248970(void)
{
    dword_75EB04 = memAlloc(4 * 92, 1);
    poolInit(&dword_78B720, 92, dword_75EB04, 4);
    sub_2479D0();
}
