/* EXPECT: DIFFERENT sub_1058A0
   a length on the x87 with its squares added in another order: seen only with the 24 bits the game sets (0x23944), not with 53 */
#include "types.h"
#include "effects.h"
#include "maths.h"
#include "cpu.h"
#include "sqrt.h"

void sub_1058A0(Fx *fx, Vec3 *pos)
{
    struct { int unk00[5]; float length; int unk18[6]; Vec3 start; int unk3C; } *d = fx->data;
    Vec3 v;

    d->unk3C = 1;
    fx->pos.x = pos->x;
    fx->pos.y = pos->y;
    fx->pos.z = pos->z;
    v.x = fx->pos.x - d->start.x;
    v.y = fx->pos.y - d->start.y;
    v.z = fx->pos.z - d->start.z;
    d->length = mathSqrt(v.z * v.z + (v.x * v.x + v.y * v.y));
}
