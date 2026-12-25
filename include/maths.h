#ifndef MATHS_H
#define MATHS_H
#include "types.h"
/* matrices are float[16], row vectors; random numbers */

int approachValue(float *value, float target, float step);     /* 1 once the target is reached */
void *sub_151640(void);                                     /* a temporary matrix, 64 bytes */
void matMul(void *dst, void *a, void *b);
void sub_153240(void *matrix);                              /* identity */
void sub_153650(void *a, void *matrix);                     /* matrix = matrix * a */
unsigned int syncRand(void);                              /* synchronised random number */
unsigned int localRand(void);                              /* local random number */
void randSeed(unsigned int seed);
unsigned int colourScaleAlpha(unsigned int colour, float alpha);
void matFromEuler(void *matrix, float pitch, float yaw, float roll);
void sub_1533E0(void *matrix, float angle);
void sub_153550(void *matrix, float x, float y, float z);
void sub_1536E0(void *matrix, float angle, Vec3 *axis, Vec3 *centre);
void quatMul(float *out, float *a, float *b);
void quatConjugate(float *out, float *q);
void matInvRotateVec(float *m, float *v);                   /* in place */

void sub_9E840(void *matrix, Vec3 *half, Vec3 *centre);     /* turn a box */
void sub_1530E0(void *dst, void *src);                      /* transpose */

float sub_153BD0(void);                                     /* random, 0 to 1 */
void sub_153440(void *matrix, float angle);
void matTransformPoint(void *matrix, Vec3 *v);              /* in place */
void matTransformPoint4(void *matrix, Vec3 *v, Vec4 *out);
void matRotateVec(void *matrix, Vec3 *v);                   /* in place */
void matFromAxisAngle(float *matrix, float *axis, float angle);

void sub_150960(float *a, float *b, float t, float *out);   /* quaternions */
void quatToMatrix(float *matrix, float *quat);

float mathWrapDiff(float a, float b, float lo, float hi);
int sub_47560(float *aMin, float *aMax, float *bMin, float *bMax);
unsigned int dateNow(void);
char *strFormat(char *format, ...);                         /* sprintf into a shared buffer */
void matSetPosition(float *m, float x, float y, float z);
void sub_1528A0(float *m, float *a, float *b, float *c);
void sub_1534E0(void *mtx, float x, float y, float z, float angle);
void sub_153600(void *matrix, float x, float y, float z);
float sub_153890(void);
void sub_153C60(Vec3 *out, float, float);
unsigned int sub_154D50(unsigned int, unsigned int, float);

char *dateToString(unsigned int date);
unsigned char *latin1ToUtf8(unsigned char *text);
void sub_153490(void *matrix, float angle);

void sub_153200(float *dst, int count);
void sub_153CD0(Vec3 *dir, float *pitch, float *yaw);

void matOrtho(void *matrix, float left, float bottom, float right, float top, float zNear, float zFar);
void matInterpolate(void *a, void *b, void *out, float t);

void sub_151790(void *matrix, float x, float y, float z, float rx, float ry, float rz);
void matPerspective(void *matrix, float aspect, float fovY, float zNear, float zFar);
float matInvertAffine(float *out, float *m);
void quatFromMatrix(float *q, void *matrix);
void sub_153190(void *dst, void *src, int count);
void sub_1531D0(void *dst, void *src);

extern float dword_7A38A0[2048];                            /* sine table */
unsigned int sub_154E90(unsigned int colour, float light);
float mathSign(float a);
float mathAngleDiffDeg(float a, float b);
float mathWrap(float x, float lo, float hi);
float mathWrapLerp(float a, float b, float t, float lo, float hi);

unsigned int popCount(unsigned int n);
float sub_49370(Vec3 *p, Vec3 *a, Vec3 *b, Vec3 *nearest, float *t);
int sub_151190(float x, float z, float, float, float, float, float, float, float, float);/* sides of a rectangle that a point lies beyond (guess) */

float mathSqrtApprox(float x);
float sub_153F90(float x, float lo, float hi);
void quatFromAxisAngle(float *out, float *axis, float angle);

void sub_154BC0(unsigned int colour, float *hsv);
float max3(float a, float b, float c);

/* an angle in degrees from -180 to 180; needs floor of math.h */
#define WRAP_ANGLE(a) ((a) - (((float)floor(((a) - -180.0f) * 0.0027777778f)) * 360.0f))

/* out = a x b */
#define CROSS(out, a, b) { \
    (out)->x = ((a)->y * (b)->z) - ((a)->z * (b)->y); \
    (out)->y = ((a)->z * (b)->x) - ((a)->x * (b)->z); \
    (out)->z = ((a)->x * (b)->y) - ((a)->y * (b)->x); \
}

/* a x one of the axes. A macro with an axis of its own: as an inline function it loads the parts of a in another order (0xEC120, 0xE17C0) */
#define CROSS_AXIS(out, a, x_, y_, z_) { \
    Vec3 axis; \
    axis.x = x_; \
    axis.y = y_; \
    axis.z = z_; \
    (out)->x = (axis.z * (a)->y) - (axis.y * (a)->z); \
    (out)->y = (axis.x * (a)->z) - (axis.z * (a)->x); \
    (out)->z = (axis.y * (a)->x) - (axis.x * (a)->y); \
}
#endif
