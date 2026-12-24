#ifndef SQRT_H
#define SQRT_H
#include <math.h>
/* Square root as the original's own helper seems to do it. A guess: only the detour through float and back to double is certain
   (sub_1058A0, sub_22B7D0 and sub_2572A0 match with it), not the name or the shape. */
static __inline float mathSqrt(float x)
{
    double root = (float)sqrt(x);
    return (float)root;
}
#endif
