/* a synchronised random number from -1 to 1. Not in random.h: one more function there and sub_30D7B0 (mapDraw.c) no longer matches. kind1b2.c, turret2.c,
   walker53.c and scripts207.c write the same value in another way */
#ifndef RANDOMSIGNED_H
#define RANDOMSIGNED_H
#include "maths.h"

static __forceinline float randomSigned(void)
{
    return ((syncRand() * 2.3283064e-10f) - 0.5f) * 2.0f;
}

#endif
