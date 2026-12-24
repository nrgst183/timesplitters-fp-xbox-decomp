#ifndef VEC_H
#define VEC_H
#include <math.h>
#include "types.h"


static __forceinline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}
#endif
