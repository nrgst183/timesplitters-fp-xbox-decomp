/* EXPECT: DIFFERENT sub_16A2F0
   a static function that returns a float in xmm0, not on the x87 stack; the sign of the result is wrong here */
#include <math.h>
typedef struct Body { char pad000[0x100]; float rotation[4]; } Body;
void quatConjugate(float *out, float *q), quatMul(float *out, float *a, float *b);

static float sub_16A2F0(Body *a, Body *b, float *axis, float *rotation)
{
    float p[4], r[4], q[4];
    float angle;

    if (b) {
        quatConjugate(p, a->rotation);
        quatMul(r, p, b->rotation);
        quatConjugate(p, rotation);
        quatMul(q, r, p);
    } else {
        quatConjugate(p, a->rotation);
        quatConjugate(r, rotation);
        quatMul(q, p, r);
    }
    if ((q[0] * axis[0]) + (q[1] * axis[1]) + (q[2] * axis[2]) >= 0.0f)
        angle = (float)atan2(sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2]), q[3]);
    else
        angle = (float)atan2(sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2]), -q[3]);
    angle *= 2.0f;
    if (angle > 3.1415927f)
        angle -= 6.2831855f;
    if (angle < -3.1415927f)
        angle += 6.2831855f;
    return angle;
}

float testOne(Body *a, Body *b, float *v) { return sub_16A2F0(a, b, v, v + 10); }
float testTwo(Body *a, Body *b, float *v) { return sub_16A2F0(a, b, v, v + 10) + 1.0f; }
