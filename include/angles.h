#ifndef ANGLES_H
#define ANGLES_H

#include "maths.h"

/* two small functions whose bodies stand in a header, because the original shows that callers in other files know them: 0x284A00 (k/bossreact.c) gives the address of yaw
   to 0x153CD0 (0x285BF0) and still keeps its value in esi over the calls at 0x285C0B (mathWrapDiff) and 0x285C17 (mathSign) up to 0x285C34; 0x269240 (j/chrscript26.c)
   keeps two such values in esi and ebp over 0x269B0B, up to 0x269BD2. Every file that calls them sends out a copy and the linker keeps one: config/shared.csv, owner a/math.c.
   The names of the header and of the two helpers are guesses.
   Not in maths.h: 0xB6430 (c/unittick.c), 0x1353B0 (d/hud.c) and 0x179130 (e/vehicle.c) call them and do not know the bodies; with them they lose their match */
static __forceinline float floatSign(float a)
{
    int i = (*(int *)&a & 0x80000000) | 0x3F800000;
    return *(float *)&i;
}

static __forceinline float floatPositive(float a)
{
    int i = *(int *)&a & 0x7FFFFFFF;
    return *(float *)&i;
}

/* 1 with the sign of a */
extern __inline float mathSign(float a)
{
    return floatSign(a);
}

/* signed distance from a to b on a circular range lo..hi, taking the short way round */
extern __inline float mathWrapDiff(float a, float b, float lo, float hi)
{
    float range = hi - lo;
    float direct = b - a;
    float up = b - (range + a);
    float down = b - (a - range);
    return floatPositive(direct) < floatPositive(up) ? (floatPositive(direct) < floatPositive(down) ? direct : down) : (floatPositive(up) < floatPositive(down) ? up : down);
}

#endif
