#include "vec.h"
#include "maths.h"
#include "curves.h"


/* step *value towards target; returns 1 once it arrives */
int approachValue(float *value, float target, float step)
{
    if (step > absf(target - *value)) {
        *value = target;
        return 1;
    }
    if (target > *value)
        *value += step;
    else
        *value -= step;
    return 0;
}

void matSetPosition(float *m, float x, float y, float z)
{
    m[12] = x;
    m[13] = y;
    m[14] = z;
}

void matScaleColumns(float *m, float x, float y, float z)
{
    m[0] *= x;
    m[4] *= x;
    m[8] *= x;
    m[12] *= x;
    m[1] *= y;
    m[5] *= y;
    m[9] *= y;
    m[13] *= y;
    m[2] *= z;
    m[6] *= z;
    m[10] *= z;
    m[14] *= z;
}

void matLookAt(float *m, float *eye, float *target, float *up)
{
    matLookAlong(m, eye[0], eye[1], eye[2], target[0] - eye[0], target[1] - eye[1], target[2] - eye[2], up[0], up[1], up[2]);
}

/* perspective projection */
void matPerspective(void *matrix, float aspect, float fovY, float zNear, float zFar)
{
    float *m = matrix;
    float half = fovY * 0.5f;
    float s = (float)sin(half), c = (float)cos(half);
    float cot = c / s;
    float q = zFar / (zFar - zNear);
    m[0] = cot / aspect;
    m[1] = 0.0f;
    m[2] = 0.0f;
    m[3] = 0.0f;
    m[4] = 0.0f;
    m[5] = cot;
    m[6] = 0.0f;
    m[7] = 0.0f;
    m[8] = 0.0f;
    m[9] = 0.0f;
    m[10] = 0.0f - q;
    m[11] = -1.0f;
    m[12] = 0.0f;
    m[13] = 0.0f;
    m[14] = 0.0f - q * zNear;
    m[15] = 0.0f;
}

/* orthographic projection */
void matOrtho(void *matrix, float left, float bottom, float right, float top, float zNear, float zFar)
{
    float *m = matrix;
    m[0] = 2.0f / (right - left);
    m[1] = 0.0f;
    m[2] = 0.0f;
    m[3] = 0.0f;
    m[4] = 0.0f;
    m[5] = 2.0f / (top - bottom);
    m[6] = 0.0f;
    m[7] = 0.0f;
    m[8] = 0.0f;
    m[9] = 0.0f;
    m[10] = 2.0f / (zNear - zFar);
    m[11] = 0.0f;
    m[12] = (left + right) / (left - right);
    m[13] = (bottom + top) / (bottom - top);
    m[14] = zNear / (zFar - zNear);
    m[15] = 1.0f;
}

/* transform a point in place */
void matTransformPoint(void *matrix, Vec3 *p)
{
    float *m = matrix;
    float x = p->x, y = p->y, z = p->z;
    p->x = m[0] * x + m[4] * y + m[8] * z + m[12];
    p->y = m[1] * x + m[5] * y + m[9] * z + m[13];
    p->z = m[2] * x + m[6] * y + m[10] * z + m[14];
}

/* inverse transform of a point in place, rotation part assumed orthonormal */
void matInvTransformPoint(float *m, float *p)
{
    float x = p[0] - m[12], y = p[1] - m[13], z = p[2] - m[14];
    p[0] = m[0] * x + m[1] * y + m[2] * z;
    p[1] = m[4] * x + m[5] * y + m[6] * z;
    p[2] = m[8] * x + m[9] * y + m[10] * z;
}

/* transform a point to homogeneous coordinates */
void matTransformPoint4(void *matrix, Vec3 *p, Vec4 *out)
{
    float *m = matrix;
    float x = p->x, y = p->y, z = p->z;
    out->x = m[0] * x + m[4] * y + m[8] * z + m[12];
    out->y = m[1] * x + m[5] * y + m[9] * z + m[13];
    out->z = m[2] * x + m[6] * y + m[10] * z + m[14];
    out->w = m[3] * x + m[7] * y + m[11] * z + m[15];
}

/* rotate a direction in place */
void matRotateVec(void *matrix, Vec3 *v)
{
    float *m = matrix;
    float x = v->x, y = v->y, z = v->z;
    float a = m[0] * x + m[4] * y + m[8] * z;
    float b = m[1] * x + m[5] * y + m[9] * z;
    float c = m[2] * x + m[6] * y + m[10] * z;
    v->x = a;
    v->y = b;
    v->z = c;
}

void sub_152120(float *m, Vec4 *v, Vec4 *out)
{
    *out = *v;
    matRotateVec(m, (Vec3 *)out);
}

/* inverse-rotate a direction in place */
void matInvRotateVec(float *m, float *v)
{
    float x = v[0], y = v[1], z = v[2];
    v[0] = m[0] * x + m[1] * y + m[2] * z;
    v[1] = m[4] * x + m[5] * y + m[6] * z;
    v[2] = m[8] * x + m[9] * y + m[10] * z;
}

/* build a rotation from three axes */
void matFromAxes(float *m, Vec3 *x, Vec3 *y, Vec3 *z)
{
    m[0] = x->x;
    m[1] = x->y;
    m[2] = x->z;
    m[3] = 0.0f;
    m[4] = y->x;
    m[5] = y->y;
    m[6] = y->z;
    m[7] = 0.0f;
    m[8] = z->x;
    m[9] = z->y;
    m[10] = z->z;
    m[11] = 0.0f;
    m[12] = 0.0f;
    m[13] = 0.0f;
    m[14] = 0.0f;
    m[15] = 1.0f;
}
