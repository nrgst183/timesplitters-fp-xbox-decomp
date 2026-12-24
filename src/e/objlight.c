/* the light of an object as the vertex shader wants it: three lamps of 40 bytes and the plain light (0x18E910-0x18EA8F) */
#include "actors.h"
#include "model.h"
#include "system.h"
#include "maths.h"

/* one lamp: direction in the view, colour, and three factors; returns whether it is on */
int sub_18E910(float *out, int on, Vec3 *dir, Vec3 *colour)
{
    if (on) {
        matTransformPoint4(dword_7B0CC0->mtx208, dir, (Vec4 *)out);
        out += 4;
        *out++ = colour->x;
        *out++ = colour->y;
        *out++ = colour->z;
        *out++ = 0.5f;
        *out++ = 0.0f;
        *out++ = 0.0f;
        return 1;
    }
    *out++ = 0.0f;
    *out++ = 0.0f;
    *out++ = 0.0f;
    *out++ = 0.5f;
    *out++ = 0.0f;
    *out++ = 0.0f;
    *out++ = 0.0f;
    *out++ = 1.0f;
    *out++ = 0.0f;
    *out++ = 1.0f;
    return 0;
}

/* a lamp is on when its colour is not black; the third argument is not used, the directions come last */
void sub_18E9E0(ObjInst *o, int arg, Vec3 **dirs, Vec3 **colours, Vec3 **places)
{
    int i;
    float *p;

    o->unk078 = (int)dbAlloc(128);
    p = (float *)o->unk078;
    for (i = 0; i < 3; i++) {
        sub_18E910(p, colours[i]->x * colours[i]->x + colours[i]->y * colours[i]->y + colours[i]->z * colours[i]->z > 0.0f, places[i], colours[i]);
        p += 10;
    }
    o->ambient.x = colours[3]->x;
    o->ambient.y = colours[3]->y;
    o->ambient.z = colours[3]->z;
}
