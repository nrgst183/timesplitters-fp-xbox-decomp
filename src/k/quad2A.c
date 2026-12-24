/* 0x2A5DF0, write four vertices to the push buffer */
#include "types.h"
#include "draw.h"
#include "drawcalls.h"

#define PUT_FLOAT(v) { *g_vtxOut = (v); g_vtxOut++; }
#define PUT_INT(v)   { *(int *)g_vtxOut = (v); g_vtxOut++; }

void sub_2A5DF0(float x0, float y0, float z0, int colour0, float u0, float v0,
                float x1, float y1, float z1, int colour1, float u1, float v1,
                float x2, float y2, float z2, int colour2, float u2, float v2,
                float x3, float y3, float z3, int colour3, float u3, float v3)
{
    PUT_FLOAT(x0);
    PUT_FLOAT(y0);
    PUT_FLOAT(z0);
    PUT_INT(colour0);
    PUT_FLOAT(u0);
    PUT_FLOAT(v0);
    PUT_FLOAT(x1);
    PUT_FLOAT(y1);
    PUT_FLOAT(z1);
    PUT_INT(colour1);
    PUT_FLOAT(u1);
    PUT_FLOAT(v1);
    PUT_FLOAT(x2);
    PUT_FLOAT(y2);
    PUT_FLOAT(z2);
    PUT_INT(colour2);
    PUT_FLOAT(u2);
    PUT_FLOAT(v2);
    PUT_FLOAT(x3);
    PUT_FLOAT(y3);
    PUT_FLOAT(z3);
    PUT_INT(colour3);
    PUT_FLOAT(u3);
    PUT_FLOAT(v3);
}
