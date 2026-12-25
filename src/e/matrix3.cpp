/* C++, because the original uses the inline float versions of sin and cos from the C++ <math.h>;
   (float)cos(x) in C is scheduled differently. */
#include <math.h>

extern "C" void matFromEuler(float *m, float pitch, float yaw, float roll);
extern "C" void sub_151790(float *m, float x, float y, float z, float pitch, float yaw, float roll);
extern "C" void sub_152A10(float *m, float *axis, float angle);

/* rotation from pitch, yaw, roll. The parentheses matter: without them the compiler regroups the products, and the last bit differs. */
void matFromEuler(float *m, float pitch, float yaw, float roll)
{
    float sx = sinf(pitch), cx = cosf(pitch);
    float sy = sinf(yaw), cy = cosf(yaw);
    float sz = sinf(roll), cz = cosf(roll);
    float a = sy * sx, b = cy * sx;
    m[0] = (a * sz) + (cz * cy);
    m[1] = (sz * cx);
    m[2] = (0.0f - (cz * sy)) + (b * sz);
    m[3] = 0.0f;
    m[4] = (0.0f - (sz * cy)) + (a * cz);
    m[5] = (cz * cx);
    m[6] = (b * cz) + (sz * sy);
    m[7] = 0.0f;
    m[8] = sy * cx;
    m[9] = 0.0f - sx;
    m[10] = cy * cx;
    m[11] = 0.0f;
    m[12] = 0.0f;
    m[13] = 0.0f;
    m[14] = 0.0f;
    m[15] = 1.0f;
}

/* the same with a place */
void sub_151790(float *m, float x, float y, float z, float pitch, float yaw, float roll)
{
    float sx = sinf(pitch), cx = cosf(pitch);
    float sy = sinf(yaw), cy = cosf(yaw);
    float sz = sinf(roll), cz = cosf(roll);
    float a = sy * sx, b = cy * sx;
    m[0] = (a * sz) + (cz * cy);
    m[1] = (sz * cx);
    m[2] = (0.0f - (cz * sy)) + (b * sz);
    m[3] = 0.0f;
    m[4] = (0.0f - (sz * cy)) + (a * cz);
    m[5] = (cz * cx);
    m[6] = (b * cz) + (sz * sy);
    m[7] = 0.0f;
    m[8] = sy * cx;
    m[9] = 0.0f - sx;
    m[10] = cy * cx;
    m[11] = 0.0f;
    m[12] = x;
    m[13] = y;
    m[14] = z;
    m[15] = 1.0f;
}

/* rotation of `angle` radians about a unit axis; like matFromAxisAngle, but reads the axis from memory */
void sub_152A10(float *m, float *axis, float angle)
{
    float v[3];
    float tx, ty;
    float c = cosf(angle);
    float s = sinf(angle);
    float t = 1.0f - c;
    v[0] = axis[0] * s;
    v[1] = axis[1] * s;
    v[2] = axis[2] * s;
    tx = axis[0] * t;
    ty = axis[1] * t;
    m[0] = (axis[0] * tx) + c;
    m[1] = (axis[1] * tx) - v[2];
    m[2] = (axis[2] * tx) + v[1];
    m[3] = 0.0f;
    m[4] = (axis[0] * ty) + v[2];
    m[5] = (axis[1] * ty) + c;
    m[6] = (axis[2] * ty) - v[0];
    m[7] = 0.0f;
    m[8] = (axis[2] * tx) - v[1];
    m[9] = (axis[2] * ty) + v[0];
    m[10] = (axis[2] * axis[2] * t) + c;
    m[11] = 0.0f;
    m[12] = 0.0f;
    m[13] = 0.0f;
    m[14] = 0.0f;
    m[15] = 1.0f;
}
