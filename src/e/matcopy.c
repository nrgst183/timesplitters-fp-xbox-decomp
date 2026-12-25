/* Matrix copy, fill, transpose, multiply and turn. The copies are the original's inline assembly, see cpu.h. */
#include <math.h>
#include "cpu.h"
#include "maths.h"

extern __declspec(align(16)) float dword_4E78C0[16], dword_4E7900[16];  /* two copies of the identity matrix */
extern float dword_749768[16];                                          /* result when out is also an input */

#define SIN(x) ((float)sin(x))   /* names are guesses */
#define COS(x) ((float)cos(x))

/* rotation of `angle` radians about a unit axis. Stands in this file because the code of 0x1536E0 shows that the compiler had seen its body. */
void matFromAxisAngle(float *m, float *axis, float angle)
{
    float s = SIN(angle), c = COS(angle);
    float t = 1.0f - c;
    float x = axis[0], y = axis[1], z = axis[2];
    m[0] = ((x * x) * t) + c;
    m[1] = ((y * x) * t) - (z * s);
    m[2] = (y * s) + ((z * x) * t);
    m[4] = (z * s) + ((y * x) * t);
    m[5] = ((y * y) * t) + c;
    m[6] = ((z * y) * t) - (x * s);
    m[8] = ((z * x) * t) - (y * s);
    m[9] = (x * s) + ((z * y) * t);
    m[10] = ((z * z) * t) + c;
    m[3] = m[7] = m[11] = 0.0f;
    m[12] = m[13] = m[14] = 0.0f;
    m[15] = 1.0f;
}

void sub_1530E0(void *dst, void *src)
{
    asmMatTranspose(dst, src);
}

/* fill an array with one matrix */
void sub_153190(void *dst, void *src, int count)
{
    asmMatFill(dst, src, count)
}

void sub_1531D0(void *dst, void *src)
{
    asmMatCopy(dst, src);
}

/* fill an array with identity matrices */
void sub_153200(float *dst, int count)
{
    asmMatSetArray(dst, dword_4E78C0, count)
}

/* identity */
void sub_153240(void *matrix)
{
    asmMatSet(matrix, dword_4E7900)
}

/* out = a * b; out may be the same matrix as a or b */
void matMul(void *out, void *a, void *b)
{
    float *dst = 0;
    if (out == a || out == b) {
        dst = out;
        out = dword_749768;
    }
    asmMatMul(out, a, b);
    if (dst)
        asmMatCopy(dst, out);
}

/* the identity, turned about x, y or z */
void sub_1533E0(void *matrix, float angle)
{
    float *m = matrix, s, c;
    asmMatSet(matrix, dword_4E7900)
    s = SIN(angle);
    c = COS(angle);
    m[5] = c;
    m[6] = s;
    m[9] = -s;
    m[10] = c;
}

void sub_153440(void *matrix, float angle)
{
    float *m = matrix, s, c;
    asmMatSet(matrix, dword_4E7900)
    s = SIN(angle);
    c = COS(angle);
    m[10] = c;
    m[8] = s;
    m[2] = -s;
    m[0] = c;
}

void sub_153490(void *matrix, float angle)
{
    float *m = matrix, s, c;
    asmMatSet(matrix, dword_4E7900)
    s = SIN(angle);
    c = COS(angle);
    m[0] = c;
    m[1] = s;
    m[4] = -s;
    m[5] = c;
}

/* a place, turned about y */
void sub_1534E0(void *matrix, float x, float y, float z, float angle)
{
    float *m = matrix, s, c;
    asmMatSet(matrix, dword_4E7900)
    s = SIN(angle);
    m[12] = x;
    m[13] = y;
    m[14] = z;
    c = COS(angle);
    m[2] = -s;
    m[0] = c;
    m[10] = c;
    m[8] = s;
}

void sub_153550(void *matrix, float x, float y, float z)
{
    float *m = matrix;
    asmMatSet(matrix, dword_4E7900)
    m[12] = x;
    m[13] = y;
    m[14] = z;
}

void sub_1535B0(void *matrix, float scale)
{
    float *m = matrix;
    asmMatSet(matrix, dword_4E7900)
    m[0] = scale;
    m[5] = scale;
    m[10] = scale;
}

void sub_153600(void *matrix, float x, float y, float z)
{
    float *m = matrix;
    asmMatSet(matrix, dword_4E7900)
    m[0] = x;
    m[5] = y;
    m[10] = z;
}

/* a = b * a */
void sub_153650(void *a, void *b)
{
    float t[16];
    matMul(t, b, a);
    asmMatCopy(a, t);
}

/* a rotation about an axis that goes through a point */
void sub_1536E0(void *matrix, float angle, Vec3 *axis, Vec3 *centre)
{
    float step[16], t[16];
    asmMatSet(matrix, dword_4E7900)
    sub_153550(step, centre->x, centre->y, centre->z);
    matMul(t, step, matrix);
    asmMatCopy(matrix, t);
    matFromAxisAngle(step, &axis->x, 0.0f - angle);
    matMul(t, step, matrix);
    asmMatCopy(matrix, t);
    sub_153550(step, 0.0f - centre->x, 0.0f - centre->y, 0.0f - centre->z);
    matMul(t, step, matrix);
    asmMatCopy(matrix, t);
}
