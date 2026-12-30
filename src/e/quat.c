/* Quaternions are (x, y, z, w); matrices are row-major 4x4 with the translation in m[12..14]. */
#include <math.h>
#include "vec.h"
#include "cpu.h"
#include "maths.h"

/* out = q * v * conjugate(q) */
void quatRotateVec(float *q, float *v, float *out)
{
    float x = (q[3] * v[0]) - (q[2] * v[1]) + (q[1] * v[2]);
    float y = (q[3] * v[1]) - (q[0] * v[2]) + (q[2] * v[0]);
    float z = (q[3] * v[2]) - (q[1] * v[0]) + (q[0] * v[1]);
    float w = (q[0] * v[0]) + (q[1] * v[1]) + (q[2] * v[2]);
    out[0] = (q[0] * w) + (q[1] * z) + (q[3] * x) - (q[2] * y);
    out[1] = (q[1] * w) + (q[2] * x) + (q[3] * y) - (q[0] * z);
    out[2] = (q[2] * w) + (q[0] * y) + (q[3] * z) - (q[1] * x);
}

/* out = a * b */
void quatMul(float *out, float *a, float *b)
{
    out[0] = (b[2] * a[1]) + (a[0] * b[3]) + (b[0] * a[3]) - (b[1] * a[2]);
    out[1] = (b[1] * a[3]) + (b[0] * a[2]) + (a[1] * b[3]) - (b[2] * a[0]);
    out[2] = (b[1] * a[0]) + (b[2] * a[3]) + (a[2] * b[3]) - (b[0] * a[1]);
    out[3] = (a[3] * b[3]) - (a[0] * b[0]) - (b[1] * a[1]) - (b[2] * a[2]);
}

void quatConjugate(float *out, float *q)
{
    out[0] = 0.0f - q[0];
    out[1] = 0.0f - q[1];
    out[2] = 0.0f - q[2];
    out[3] = q[3];
}

static __forceinline void quatSet(float *q, float x, float y, float z, float w)
{
    q[0] = x;
    q[1] = y;
    q[2] = z;
    q[3] = w;
}

/* the difference of two quaternions, each part squared in place, and below it the sum. So it is done in the preview build of Second Sight of June 2004, whose slerp (0xB5016) calls
   two small functions for it (0x1216E, 0x120E6). The original shows of it that the square of z stands in the later word of q[2] (0x150A2C).
   That they were functions here too, and their names, is a guess */
static __inline void quatDiffSq(float *out, float *a, float *b)
{
    out[0] = a[0] - b[0];
    out[1] = a[1] - b[1];
    out[2] = a[2] - b[2];
    out[3] = a[3] - b[3];
    out[0] = out[0] * out[0];
    out[1] = out[1] * out[1];
    out[2] = out[2] * out[2];
    out[3] = out[3] * out[3];
}

static __inline void quatSumSq(float *out, float *a, float *b)
{
    out[0] = a[0] + b[0];
    out[1] = a[1] + b[1];
    out[2] = a[2] + b[2];
    out[3] = a[3] + b[3];
    out[0] = out[0] * out[0];
    out[1] = out[1] * out[1];
    out[2] = out[2] * out[2];
    out[3] = out[3] * out[3];
}

/* the brackets are seen in the original at the arc cosine: its result is stored behind the four instructions that follow (0x150B75), without them at once; a guess for the sines */
#define TO_FLOAT(x) ((float)(x))

/* from a (t 0) to b (t 1) on the shorter way */
void sub_150960(float *a, float *b, float t, float *out)
{
    float q[4], sum[4];
    float cosine, wa, wb;
    if (t == 0.0f) {
        float x = a[0], y = a[1], z = a[2], w = a[3];
        out[0] = x;
        out[1] = y;
        out[2] = z;
        out[3] = w;
        return;
    }
    if (t == 1.0f) {
        float x = b[0], y = b[1], z = b[2], w = b[3];
        out[0] = x;
        out[1] = y;
        out[2] = z;
        out[3] = w;
        return;
    }
    quatDiffSq(q, a, b);
    quatSumSq(sum, a, b);
    if (q[0] + q[1] + q[2] + q[3] > sum[0] + sum[1] + sum[2] + sum[3]) {
        quatSet(q, 0.0f - b[0], 0.0f - b[1], 0.0f - b[2], 0.0f - b[3]);
    } else {
        q[0] = b[0];
        q[1] = b[1];
        q[2] = b[2];
        q[3] = b[3];
    }
    cosine = (a[0] * q[0]) + (a[1] * q[1]) + (a[2] * q[2]) + (a[3] * q[3]);
    if (cosine + 1.0f > 0.00000011920929f) {
        if (1.0f - cosine > 0.00000011920929f) {
            float angle = TO_FLOAT(acos(cosine));
            float inv = divSqrt(1.0f, 1.0f - cosine * cosine);
            wa = TO_FLOAT(sin((1.0f - t) * angle)) * inv;
            wb = TO_FLOAT(sin(angle * t)) * inv;
        } else {
            wa = 1.0f - t;
            wb = t;
        }
        out[0] = (a[0] * wa) + (q[0] * wb);
        out[1] = (a[1] * wa) + (q[1] * wb);
        out[2] = (a[2] * wa) + (q[2] * wb);
        out[3] = (a[3] * wa) + (q[3] * wb);
    } else {
        wa = TO_FLOAT(sin((1.0f - t) * 1.57079637f));
        wb = TO_FLOAT(sin(t * 1.57079637f));
        out[0] = (a[0] * wa) - (q[0] * wb);
        out[1] = (a[1] * wa) - (q[1] * wb);
        out[2] = (a[2] * wa) - (q[2] * wb);
        out[3] = (a[3] * wa) - (q[3] * wb);
    }
}

/* normalise in place */
void quatNormalise(float *q)
{
    float s = divSqrt(1.0f, (q[0] * q[0]) + (q[1] * q[1]) + (q[2] * q[2]) + (q[3] * q[3]));
    q[0] = q[0] * s;
    q[1] = q[1] * s;
    q[2] = q[2] * s;
    q[3] = q[3] * s;
}

/* rotation of `angle` radians around `axis`; normalises the axis in place */
void quatFromAxisAngle(float *out, float *axis, float angle)
{
    float half = angle * 0.5f;
    float len2 = (axis[0] * axis[0]) + (axis[1] * axis[1]) + (axis[2] * axis[2]);
    float s = (float)sin(half);
    float c = (float)cos(half);
    if (len2 > 0.0000001f) {
        float inv = divSqrt(1.0f, len2);
        axis[0] = axis[0] * inv;
        axis[1] = axis[1] * inv;
        axis[2] = axis[2] * inv;
    }
    out[0] = axis[0] * s;
    out[1] = axis[1] * s;
    out[2] = axis[2] * s;
    out[3] = c;
}

void quatToMatrix(float *m, float *q)
{
    float s = 2.0f / ((q[0] * q[0]) + (q[1] * q[1]) + (q[2] * q[2]) + (q[3] * q[3]));
    float xs = q[0] * s; float ys = q[1] * s; float zs = q[2] * s;
    float wx = q[3] * xs; float wy = q[3] * ys; float wz = q[3] * zs;
    float xx = q[0] * xs; float xy = q[0] * ys; float xz = q[0] * zs;
    float yy = q[1] * ys; float yz = q[1] * zs; float zz = q[2] * zs;
    m[0] = 1.0f - (yy + zz);
    m[1] = xy + wz;
    m[2] = xz - wy;
    m[4] = xy - wz;
    m[5] = 1.0f - (xx + zz);
    m[6] = yz + wx;
    m[8] = xz + wy;
    m[9] = yz - wx;
    m[10] = 1.0f - (xx + yy);
    m[3] = m[7] = m[11] = 0.0f; m[12] = m[13] = m[14] = 0.0f;
    m[15] = 1.0f;
}
