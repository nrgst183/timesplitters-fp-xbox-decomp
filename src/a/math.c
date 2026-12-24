#include <math.h>
#include <string.h>
#include "maths.h"
#include "draw.h"
#include "prims.h"
#include "drawcalls.h"
#include "model.h"
#include "worldcalls.h"

/* small maths helpers and access to packed vertex formats */


float mathCos(float a) { return (float)cos(a); }
float mathSin(float a) { return (float)sin(a); }

void vtxWritePos(int *v)
{
    *(int *)g_vtxOut = v[0]; g_vtxOut++;
    *(int *)g_vtxOut = v[1]; g_vtxOut++;
    *(int *)g_vtxOut = v[2]; g_vtxOut++;
}

void vtxWriteUV(float u, float v)
{
    *g_vtxOut = u; g_vtxOut++;
    *g_vtxOut = v; g_vtxOut++;
}



/* a square round a point: the card turns the corners to us; width and height are half of its sides */
void sub_12060(float x, float y, float z, unsigned int colour, float width, float height, float angle)
{
    float c = ((float)cos(angle));
    float s = ((float)sin(angle));
    float cw = c * width;
    float ch = c * height;
    float sw = s * width;
    float sh = s * height;

    PUT(x); PUT(y); PUT(z); PUT_COLOUR(colour); PUT(0.0f); PUT(0.0f); PUT((0.0f - cw) + sh); PUT(sw + ch);
    PUT(x); PUT(y); PUT(z); PUT_COLOUR(colour); PUT(1.0f); PUT(0.0f); PUT(sh + cw); PUT(ch - sw);
    PUT(x); PUT(y); PUT(z); PUT_COLOUR(colour); PUT(1.0f); PUT(1.0f); PUT(cw - sh); PUT((0.0f - ch) - sw);
    PUT(x); PUT(y); PUT(z); PUT_COLOUR(colour); PUT(0.0f); PUT(1.0f); PUT((0.0f - cw) - sh); PUT((0.0f - ch) + sw);
}

/* random number in lo..hi, avoiding `except` when it is in range */
int mathRandomExcept(int lo, int hi, int except)
{
    int r;
    if (except >= lo && except <= hi && lo < hi) {
        r = localRand() % (hi - lo) + lo;
        return r + (r >= except);
    }
    return localRand() % (hi - lo + 1) + lo;
}

static __forceinline float signOf(float a)
{
    int i = (*(int *)&a & 0x80000000) | 0x3F800000;
    return *(float *)&i;
}

static __forceinline float absOf(float a)
{
    int i = *(int *)&a & 0x7FFFFFFF;
    return *(float *)&i;
}

/* 1 with the sign of a */
float mathSign(float a)
{
    return signOf(a);
}

static __forceinline float sqrtGuess(float a)
{
    int i = (*(int *)&a >> 1) + 0x1FC00000;
    return *(float *)&i;
}

/* approximate square root */
float mathSqrtApprox(float a)
{
    float r = sqrtGuess(a);
    return (r * r + a) / (r + r);
}

/* difference b - a, wrapped to -180..180 */
float mathAngleDiffDeg(float a, float b)
{
    b -= a;
    while (b <= -180.0f)
        b += 360.0f;
    while (b > 180.0f)
        b -= 360.0f;
    return b;
}

float mathAngleDiffRad(float a, float b)
{
    b -= a;
    while (b <= -3.14159265f)
        b += 6.2831853f;
    while (b > 3.14159265f)
        b -= 6.2831853f;
    return b;
}

#define MIN(a, b) ((a) > (b) ? (b) : (a))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

float mathClamp(float x, float lo, float hi)
{
    return MAX(lo, MIN(x, hi));
}

float mathWrap(float x, float lo, float hi)
{
    hi -= lo;
    return x - (float)floor((x - lo) / hi) * hi;
}

float mathStepClamped(float a, float b, float t, float lo, float hi)
{
    float x = (b - a) * t + a;
    return MAX(lo, MIN(x, hi));
}

/* signed distance from a to b on a circular range lo..hi, taking the short way round */
float mathWrapDiff(float a, float b, float lo, float hi)
{
    float range = hi - lo;
    float direct = b - a;
    float up = b - (range + a);
    float down = b - (a - range);
    return absOf(direct) < absOf(up) ? (absOf(direct) < absOf(down) ? direct : down) : (absOf(up) < absOf(down) ? up : down);
}

float mathWrapLerp(float a, float b, float t, float lo, float hi)
{
    return mathWrap(mathWrapDiff(a, b, lo, hi) * t + a, lo, hi);
}

float mathWrapStep(float a, float b, float step, float lo, float hi)
{
    return mathWrap(mathSign(mathWrapDiff(a, b, lo, hi)) * step + a, lo, hi);
}

float mathMoveClamped(float a, float b, float step, float lo, float hi)
{
    float x = mathSign(b - a) * step + a;
    return MAX(lo, MIN(x, hi));
}

typedef struct { int pad0; char *data; } VtxBuffer;
typedef struct { unsigned short pad[3]; unsigned short first; } VtxRange;

/* bit 0x10: positions are 8 bytes (4 shorts, 1/1024 units) in place of 4 floats */
char *vtxGetPos(ObjModel *model, VtxBuffer *vb, VtxRange *range)
{
    if (model->flags & 0x10)
        return vb->data + range->first * 8;
    else
        return vb->data + range->first * 16;
}

char *vtxGetExtra(ObjModel *model, VtxBuffer *vb, VtxRange *range)
{
    if (model->flags & 0x10) {
        if (vb->data)
            return vb->data + range->first * 8 + 2;
    } else {
        if (vb->data)
            return vb->data + range->first * 16 + 12;
    }
    return 0;
}

void vtxReadPos(float *out, ObjModel *model, void *vertices, void *strip, int index)
{
    VtxBuffer *vb = vertices;
    VtxRange *range = strip;
    if (model->flags & 0x10) {
        short *v = (short *)(vb->data + (range->first + index) * 8);
        out[0] = v[0] * (1.0f / 1024) + model->origin.x;
        out[1] = v[1] * (1.0f / 1024) + model->origin.y;
        out[2] = v[2] * (1.0f / 1024) + model->origin.z;
    } else {
        int *v = (int *)(vb->data + (range->first + index) * 16);
        ((int *)out)[0] = v[0];
        ((int *)out)[1] = v[1];
        ((int *)out)[2] = v[2];
    }
}

void vtxWritePacked(float *in, ObjModel *model, float *origin, short *out)
{
    if (model->flags & 0x10) {
        if (origin) {
            out[0] = (short)((in[0] - origin[0]) * 1024.0f);
            out[1] = (short)((in[1] - origin[1]) * 1024.0f);
            out[2] = (short)((in[2] - origin[2]) * 1024.0f);
        } else {
            out[0] = (short)((in[0] - model->origin.x) * 1024.0f);
            out[1] = (short)((in[1] - model->origin.y) * 1024.0f);
            out[2] = (short)((in[2] - model->origin.z) * 1024.0f);
        }
    } else {
        ((int *)out)[0] = ((int *)in)[0];
        ((int *)out)[1] = ((int *)in)[1];
        ((int *)out)[2] = ((int *)in)[2];
    }
}

void vtxReadPos4(float *out, ObjModel *model, void *vertices, void *strip, int index)
{
    VtxBuffer *vb = vertices;
    VtxRange *range = strip;
    if (model->flags & 0x10) {
        short *v = (short *)(vb->data + (range->first + index) * 8);
        out[0] = v[0] * (1.0f / 1024) + model->origin.x;
        out[1] = v[1] * (1.0f / 1024) + model->origin.y;
        out[2] = v[2] * (1.0f / 1024) + model->origin.z;
        ((int *)out)[3] = v[3] | 0x3F800000;
    } else {
        int *v = (int *)(vb->data + (range->first + index) * 16);
        ((int *)out)[0] = v[0];
        ((int *)out)[1] = v[1];
        ((int *)out)[2] = v[2];
        ((int *)out)[3] = v[3];
    }
}

void vtxUnpackPos4(float *out, ObjModel *model, void *in)
{
    if (model->flags & 0x10) {
        short *v = in;
        out[0] = v[0] * (1.0f / 1024) + model->origin.x;
        out[1] = v[1] * (1.0f / 1024) + model->origin.y;
        out[2] = v[2] * (1.0f / 1024) + model->origin.z;
        ((int *)out)[3] = v[3] | 0x3F800000;
    } else {
        int *v = in;
        ((int *)out)[0] = v[0];
        ((int *)out)[1] = v[1];
        ((int *)out)[2] = v[2];
        ((int *)out)[3] = v[3];
    }
}

/* bit 0x40: normals are packed 11:11:10 */
void vtxPackNormal(float *in, ObjModel *model, int *out)
{
    if (model->flags & 0x40) {
        unsigned int v = ((((unsigned int)(in[1] * 1023.0f) & 0x7FF) | ((unsigned int)(in[2] * 511.0f) << 11)) << 11) | ((unsigned int)(in[0] * 1023.0f) & 0x7FF);
        out[0] = v;
    } else {
        out[0] = ((int *)in)[0];
        out[1] = ((int *)in)[1];
        out[2] = ((int *)in)[2];
    }
}

/* three signed fields, 1023 and 511 stand for 1 */

/* two normals that follow each other */
void sub_12BE0(float *out, ObjModel *model, void *in)
{
    if (model->flags & 0x40) {
        PackedNormal *n = in;
        out[0] = n[0].x * (1.0f / 1023.0f);
        out[1] = n[0].y * (1.0f / 1023.0f);
        out[2] = n[0].z * (1.0f / 511.0f);
        out[3] = n[1].x * (1.0f / 1023.0f);
        out[4] = n[1].y * (1.0f / 1023.0f);
        out[5] = n[1].z * (1.0f / 511.0f);
    } else {
        int *v = in;
        ((int *)out)[0] = v[0];
        ((int *)out)[1] = v[1];
        ((int *)out)[2] = v[2];
        ((int *)out)[3] = v[3];
        ((int *)out)[4] = v[4];
        ((int *)out)[5] = v[5];
    }
}

static __inline void packNormal(float *in, unsigned int *out)
{
    unsigned int v = ((((unsigned int)(in[1] * 1023.0f) & 0x7FF) | ((unsigned int)(in[2] * 511.0f) << 11)) << 11) | ((unsigned int)(in[0] * 1023.0f) & 0x7FF);
    out[0] = v;
}

void sub_12CB0(float *in, ObjModel *model, unsigned int *out)
{
    if (model->flags & 0x40) {
        packNormal(in, out);
        packNormal(in + 3, out + 1);
    } else {
        out[0] = ((int *)in)[0];
        out[1] = ((int *)in)[1];
        out[2] = ((int *)in)[2];
        out[3] = ((int *)in)[3];
        out[4] = ((int *)in)[4];
        out[5] = ((int *)in)[5];
    }
}

/* position `index` of a list, packed as shorts or not */
void sub_12D80(float *out, void *in, float *origin, int packed, int index)
{
    if (packed) {
        short *v = (short *)((char *)in + index * 8);
        out[0] = v[0] * (1.0f / 1024) + origin[0];
        out[1] = v[1] * (1.0f / 1024) + origin[1];
        out[2] = v[2] * (1.0f / 1024) + origin[2];
    } else {
        int (*v)[4] = in;
        ((int *)out)[0] = v[index][0];
        ((int *)out)[1] = v[index][1];
        ((int *)out)[2] = v[index][2];
    }
}
