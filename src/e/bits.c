/* ceil(log2(n)) */
#include "maths.h"
#include "system.h"
int log2Ceil(unsigned int n)
{
    if (n) {
        float f = (float)n;
        int bits = (*(unsigned int *)&f >> 23) - 127;
        if (1 << bits != n)
            bits++;
        return bits;
    }
    return 0;
}

/* population count */
unsigned int popCount(unsigned int n)
{
    n = ((n >> 1) & 0x55555555) + (n & 0x55555555);
    n = ((n >> 2) & 0x33333333) + (n & 0x33333333);
    n = ((n >> 4) & 0x0F0F0F0F) + (n & 0x0F0F0F0F);
    n = ((n >> 8) & 0x00FF00FF) + (n & 0x00FF00FF);
    n = (n >> 16) + (n & 0xFFFF);
    return n;
}

float min3(float a, float b, float c)
{
    if (a < b) {
        if (a < c)
            return a;
    } else {
        if (b < c)
            return b;
    }
    return c;
}

float max3(float a, float b, float c)
{
    if (a > b) {
        if (a > c)
            return a;
    } else {
        if (b > c)
            return b;
    }
    return c;
}

void *sub_151640(void)
{
    return dbAlloc(64);
}
