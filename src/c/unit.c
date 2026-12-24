#include "actors.h"
#include "level.h"
#include "sound.h"
#include "effects.h"
#include "spawn.h"

/* Turrets and other units as a level places them. sub_B3D60 is a real call here, so it comes from another file than src/c/objective.c. */

int  sub_B3D60(int type, int b);

/* loads what a unit needs */
void sub_B3B20(UnitSetup *setup)
{
    sub_A5E40(setup->model);
    if (setup->weapon != -1)
        sub_1B6010(setup->weapon);
    if (setup->flags & 0x40) {
        sub_45590(sub_B3D60(setup->model, 0));
        sub_45590(sub_B3D60(setup->model, 1));
    }
}

/* makes a unit */
Prop *sub_B3B80(UnitSetup *setup, Vec3 *pos, float heading)
{
    Vec3 rot;
    Prop *p;
    rot.x = 0.0f;
    rot.y = heading;
    rot.z = 0.0f;
    p = propCreate(setup->model, pos, &rot, (int)setup, 0);
    p->name = setup->name;
    ownerDisableEmitters(p);
    return p;
}
