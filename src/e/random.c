/* Two generators: a synchronised one (64-bit state, call counted) and a local one. */
#include "maths.h"
extern int dword_7497C8;               /* number of synchronised calls */
extern unsigned __int64 qword_4E7950;  /* synchronised state */
extern unsigned int dword_7497CC;      /* local state */
extern unsigned int dword_7497D0;      /* saved local state */

float sub_12010(float x);

unsigned int syncRand(void)
{
    dword_7497C8++;
    qword_4E7950 = qword_4E7950 * 214013 + 2531011;
    return (unsigned int)qword_4E7950;
}

void randSeed(unsigned int seed)
{
    dword_7497C8 = 0;
    qword_4E7950 = (unsigned __int64)seed + 1;
    dword_7497CC = 0;
    dword_7497D0 = 0;
}

unsigned int localRand(void)
{
    dword_7497CC = dword_7497CC * 214013 + 2531011;
    return (dword_7497CC >> 16) & 0x7FFF;
}

/* 0..1 */
float sub_153BD0(void)
{
    return localRand() * (1.0f / 32767.0f);
}

/* save (1) or restore (0) the local generator */
void sub_153C00(int save)
{
    if (save)
        dword_7497D0 = dword_7497CC;
    else
        dword_7497CC = dword_7497D0;
}

/* build the sine table */
void sineTableInit(void)
{
    int i;
    for (i = 0; i < 2048; i++) {
        float t = i * (1.0f / 2048.0f);
        dword_7A38A0[i] = sub_12010(t * 6.2831855f);
    }
}

float mathSin(float a);
float mathCos(float a);

__forceinline void sinCos(float degrees, float *s, float *c)
{
    degrees *= 0.017453292f;
    *s = mathSin(degrees);
    *c = mathCos(degrees);
}

/* direction of two angles in degrees */
void sub_153C60(Vec3 *out, float pitch, float yaw)
{
    float s, c, up, flat;

    sinCos(yaw, &s, &c);
    sinCos(pitch, &up, &flat);
    out->x = s * flat;
    out->y = up;
    out->z = c * flat;
}
