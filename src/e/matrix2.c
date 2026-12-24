#include "vec.h"
#include "maths.h"


/* angle to turn from `from` to `to` (degrees) while staying inside [lo, hi] */
float angleTurnInRange(float from, float to, float lo, float hi)
{
    float d, other;
    if (absf(to - from) < 0.00000011920929f || from < lo || from > hi || to < lo || to > hi)
        return 0.0f;
    d = mathAngleDiffDeg(from, to);
    other = mathWrap(d + 360.0f, -180.0f, 180.0f);
    if (d < 0.0f) {
        if (d + from < lo) {
            if (other + from > lo && other + from < hi)
                return other;
            return mathWrap(lo - from, -180.0f, 180.0f);
        }
    } else {
        if (d + from > hi) {
            if (other + from > lo && other + from < hi)
                return other;
            return mathWrap(hi - from, -180.0f, 180.0f);
        }
    }
    return d;
}

/* determinant of the 2x2 matrix with the rows a b and c d */
static __inline float det2(float a, float b, float c, float d)
{
    return a * d - b * c;
}

/* affine inverse; returns the determinant, 0 if singular */
float matInvertAffine(float *out, float *m)
{
    float det;
    float m00 = m[0], m10 = m[4], m20 = m[8];
    float m01 = m[1], m11 = m[5], m21 = m[9];
    float m02 = m[2], m12 = m[6], m22 = m[10];
    float inv;
    int i, j;

    det = 0.0f;
    if (m00 != 0.0f)
        det = det2(m11, m12, m21, m22) * m00;
    if (m01 != 0.0f)
        det -= det2(m10, m12, m20, m22) * m01;
    if (m02 != 0.0f)
        det += det2(m10, m11, m20, m21) * m02;
    if (absf(det) < 0.00000011920929f)
        return 0.0f;
    out[0] = m[10] * m[5] - m[9] * m[6];
    out[1] = m[9] * m[2] - m[10] * m[1];
    out[2] = m[6] * m[1] - m[5] * m[2];
    out[4] = m[8] * m[6] - m[10] * m[4];
    out[5] = m[10] * m[0] - m[8] * m[2];
    out[6] = m[4] * m[2] - m[0] * m[6];
    out[8] = m[9] * m[4] - m[5] * m[8];
    out[9] = m[8] * m[1] - m[9] * m[0];
    out[10] = m[5] * m[0] - m[4] * m[1];
    inv = 1.0f / det;
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++)
            out[i * 4 + j] *= inv;
    }
    out[12] = -(m[12] * out[0] + m[13] * out[4] + m[14] * out[8]);
    out[13] = -(m[12] * out[1] + m[13] * out[5] + m[14] * out[9]);
    out[14] = -(m[12] * out[2] + m[13] * out[6] + m[14] * out[10]);
    out[3] = out[7] = out[11] = 0.0f;
    out[15] = 1.0f;
    return det;
}

/* quaternion from a rotation matrix */
void quatFromMatrix(float *q, void *matrix)
{
    float *m = matrix;
    int next[3] = { 1, 2, 0 };
    float s;
    float trace = m[0] + m[5] + m[10];
    if (trace > 0.0f) {
        s = (float)sqrt(trace + 1.0f);
        q[3] = s * 0.5f;
        s = 0.5f / s;
        q[0] = (m[6] - m[9]) * s;
        q[1] = (m[8] - m[2]) * s;
        q[2] = (m[1] - m[4]) * s;
    } else {
        float t[3];
        int i = 0, j, k;
        if (m[5] > m[0])
            i = 1;
        if (m[10] > m[i * 5])
            i = 2;
        j = next[i];
        k = next[j];
        s = (float)sqrt(m[i * 5] - (m[j * 5] + m[k * 5]) + 1.0f);
        t[i] = s * 0.5f;
        s = 0.5f / s;
        t[j] = (m[i * 4 + j] + m[j * 4 + i]) * s;
        t[k] = (m[i * 4 + k] + m[k * 4 + i]) * s;
        q[0] = t[0];
        q[1] = t[1];
        q[2] = t[2];
        q[3] = (m[j * 4 + k] - m[k * 4 + j]) * s;
    }
}

/* interpolate between two matrices */
void matInterpolate(void *matrixA, void *matrixB, void *matrix, float t)
{
    float *a = matrixA, *b = matrixB, *out = matrix;
    float qb[4], qa[4], q[4];
    quatFromMatrix(qb, b);
    quatFromMatrix(qa, a);
    sub_150960(qa, qb, t, q);
    quatToMatrix(out, q);
    out[12] = (a[12] - b[12]) * (1.0f - t) + b[12];
    out[13] = (a[13] - b[13]) * (1.0f - t) + b[13];
    out[14] = (a[14] - b[14]) * (1.0f - t) + b[14];
}

/* multiply an array of matrices by one matrix */
void matMulArray(float *out, float *in, float *m, int count)
{
    Mtx *to = (Mtx *)out, *from = (Mtx *)in;
    int i;
    for (i = 0; i < count; i++)
        matMul(to++, from++, m);
}
