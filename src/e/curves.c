/* Curves through and beside four points, and their direction. */
#include <math.h>
#include "vec.h"
#include "maths.h"

/* a point of the curve that goes through b (t 0) and c (t 1) */
void sub_154030(Vec3 *out, float t, Vec3 *a, Vec3 *b, Vec3 *c, Vec3 *d)
{
    float t2 = (t * t);
    float t3 = t2 * t;
    float wa = (((-t3) + (t2 * 2.0f) - t) * 0.5f);
    float wb = (((t3 * 3.0f) - (t2 * 5.0f)) + 2.0f) * 0.5f;
    float wc = (((t3 * -3.0f) + (t2 * 4.0f)) + t) * 0.5f;
    float wd = ((t3 - t2) * 0.5f);
    out->x = ((a->x * wa) + (b->x * wb) + (c->x * wc) + (d->x * wd));
    out->y = (a->y * wa + (b->y * wb) + (c->y * wc) + (d->y * wd));
    out->z = ((a->z * wa) + (b->z * wb) + (c->z * wc) + (d->z * wd));
}

/* its direction, and the length of that */
/* the squares lie together in one object: the original keeps y * y on the x87 stack until behind the root (0x1542E6), three locals do not (13 of 91 instructions
   differ). An array fits as well, and float or double cannot be told */
float sub_154170(Vec3 *dir, float t, Vec3 *a, Vec3 *b, Vec3 *c, Vec3 *d)
{
    float t2 = t * t;
    float wa = (((t2 * -3.0f) + (t * 4.0f)) - 1.0f) * 0.5f;
    float wb = ((t2 * 9.0f) - (t * 10.0f)) * 0.5f;
    float wc = (((t2 * -9.0f) + (t * 8.0f)) + 1.0f) * 0.5f;
    float wd = ((t2 * 3.0f) - (t * 2.0f)) * 0.5f;
    Vec3 v;
    Vec3 squares;
    v.x = ((a->x * wa) + (b->x * wb) + (c->x * wc) + (d->x * wd));
    v.y = ((a->y * wa) + (b->y * wb) + (c->y * wc) + (d->y * wd));
    v.z = ((a->z * wa) + (b->z * wb) + (c->z * wc) + (d->z * wd));
    if (dir)
        dir->x = v.x, dir->y = v.y, dir->z = v.z;
    squares.x = v.x * v.x;
    squares.y = v.y * v.y;
    squares.z = v.z * v.z;
    return (float)sqrt(squares.x + squares.y + squares.z);
}

/* sub_154030 for one number */
float sub_154300(float t, float a, float b, float c, float d)
{
    float t2 = t * t;
    float t3 = (t2 * t);
    return (((((-t3) + (t2 * 2.0f)) - t) * 0.5f) * a + ((((t3 * 3.0f) - (5.0f * t2)) + 2.0f) * 0.5f) * b + ((((t2 * 4.0f) + (t3 * -3.0f)) + t) * 0.5f) * c + (d * ((t3 - t2) * 0.5f)));
}

/* a point of the Bezier curve from a to d; two coordinates */
void sub_1543A0(float *out, float t, float *a, float *b, float *c, float *d)
{
    float u, t2, u2, t3, u3, wb, wc;
    t2 = t * t;
    t3 = t2 * t;
    u = 1.0f - t;
    u2 = u * u;
    u3 = u2 * u;
    wb = u2 * t * 3.0f;
    wc = u * t2 * 3.0f;
    out[0] = ((d[0] * t3) + (a[0] * u3 + (b[0] * wb) + (c[0] * wc)));
    out[1] = ((d[1] * t3) + (a[1] * u3 + (b[1] * wb) + (c[1] * wc)));
}

/* the same with three */
void sub_154470(float *out, float t, float *a, float *b, float *c, float *d)
{
    float u, t2, t3, u2, u3, wb, wc;
    t2 = t * t;
    t3 = t2 * t;
    u = 1.0f - t;
    u2 = u * u;
    u3 = u2 * u;
    wb = u2 * t * 3.0f;
    wc = u * t2 * 3.0f;
    out[0] = ((d[0] * t3) + (a[0] * u3 + (b[0] * wb) + (c[0] * wc)));
    out[1] = ((d[1] * t3) + (a[1] * u3 + (b[1] * wb) + (c[1] * wc)));
    out[2] = ((d[2] * t3) + (a[2] * u3 + (b[2] * wb) + (c[2] * wc)));
}

static __forceinline float wrapped(float a)
{
    while (a <= -180.0f)
        a += 360.0f;
    while (a > 180.0f)
        a -= 360.0f;
    return a;
}

/* sub_154030 for angles in degrees: each is taken the short way round from the one before */
void sub_154570(Vec3 *out, float t, Vec3 *pa, Vec3 *pb, Vec3 *pc, Vec3 *pd)
{
    Vec3 a, b, c, d;
    float t2, t3, wa, wb, wc, wd;
    int i;
    t2 = t * t;
    t3 = t2 * t;
    a.x = pa->x;
    a.y = pa->y;
    a.z = pa->z;
    b.x = pb->x;
    b.y = pb->y;
    b.z = pb->z;
    c.x = pc->x;
    c.y = pc->y;
    c.z = pc->z;
    d.x = pd->x;
    d.y = pd->y;
    d.z = pd->z;
    for (i = 0; i < 3; i++) {
        (&b.x)[i] = (&a.x)[i] + (wrapped((&b.x)[i] - (&a.x)[i]));
        (&c.x)[i] = (&b.x)[i] + (wrapped((&c.x)[i] - (&b.x)[i]));
        (&d.x)[i] = (&c.x)[i] + (wrapped((&d.x)[i] - (&c.x)[i]));
    }
    wa = (((-t3) + (t2 * 2.0f)) - t) * 0.5f;
    wb = (((t3 * 3.0f) - (t2 * 5.0f)) + 2.0f) * 0.5f;
    wc = (((t3 * -3.0f) + (t2 * 4.0f)) + t) * 0.5f;
    wd = (t3 - t2) * 0.5f;
    t = (a.x * wa) + (b.x * wb) + (c.x * wc) + (d.x * wd);
    out->x = (t - (((float)floor((t * (1.0f / 360.0f)))) * 360.0f));
    t = a.y * wa + (b.y * wb) + (c.y * wc) + (d.y * wd);
    out->y = (t - (((float)floor((t * (1.0f / 360.0f)))) * 360.0f));
    t = (a.z * wa) + (b.z * wb) + (c.z * wc) + (d.z * wd);
    out->z = t - (((float)floor(t * (1.0f / 360.0f))) * 360.0f);
}

float levelTimerSeconds(void);
float sub_187C30(float x, float fall, int octaves);

/* what stands in an expression, 16 bytes; the names are guesses */
typedef struct Operator {
    int   number;               /* 0x00 */
    char *name;                 /* 0x04 */
    int   rank;                 /* 0x08 */
    int   numArgs;              /* 0x0C */
} Operator;
extern Operator dword_4E7A98[23];

/* the value of an operator; a is the argument that was given last */
static float sub_156F30(int number, float a, float b, float c)
{
    switch (number) {
    case 4:
        return a + b;
    case 5:
        return b - a;
    case 6:
        return a * b;
    case 7:
        return b / a;
    case 8:
        return (float)((int)b % (int)a);
    case 10:
        return (float)sin(a);
    case 11:
        return (float)cos(a);
    case 12:
        return (float)tan(a);
    case 9:
        return -a;
    case 13:
        a = sub_187C30(a, 0.5f, 1);
        return a;
    case 14:
        return (float)ceil(a);
    case 15:
        return (float)floor(a);
    case 16:
        return b > a ? a : b;
    case 17:
        return b > a ? b : a;
    case 18:
        if (c > a)
            return c;
        if (a > b)
            return b;
        return a;
    case 3:
        return levelTimerSeconds();
    case 19:
        return sub_153BD0() * a;
    default:
        return 0.0f;
    }
}

static __inline int operatorArgs(int number)
{
    int i;

    for (i = 0; i < 23; i++)
        if (dword_4E7A98[i].number == number)
            return dword_4E7A98[i].numArgs;
    return -1;
}

/* works out an expression, whose operators follow their arguments; they are written as numbers that are none (NaN) */
float sub_1570B0(int *keys, int count)
{
    float stack[50], args[3];
    float *top = stack;
    unsigned int i;
    int   k, n;

    for (i = 0; i < (unsigned int)count; i++) {
        union { int bits; float value; } key;

        key.bits = keys[i];
        if ((key.bits & 0x7F800000) == 0x7F800000) {
            int number = key.bits & 0x7FFFFF;

            n = operatorArgs(number);
            for (k = 0; k < n; k++)
                args[k] = *--top;
            *top++ = sub_156F30(number, args[0], args[1], args[2]);
        } else {
            *top++ = key.value;
        }
    }
    return stack[0];
}
