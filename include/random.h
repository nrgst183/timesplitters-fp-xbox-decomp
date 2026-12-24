#ifndef RANDOM_H
#define RANDOM_H
/* Synchronised random numbers in a range; inlined everywhere.
   0 to 1. Returning through a local keeps the scale separate from constants at the call. */
#include "maths.h"
static __forceinline float randomFloat(void)
{
    float value = syncRand() * 2.3283064e-10f;
    return value;
}

/* lo up to hi, not including hi */
static __forceinline int randomInt(int lo, int hi)
{
    float f = randomFloat();
    int value = lo + (int)(f * (hi - lo));
    return value;
}

static __forceinline float randomRange(float lo, float hi)
{
    float f = randomFloat();
    float value = lo + f * (hi - lo);
    return value;
}
#endif
