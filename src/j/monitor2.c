/* 0x246DC0 - 0x248910 */
#include "j.h"
#include "sound.h"
#include "actors.h"
#include "pool.h"
#include "maths.h"
#include "physics.h"
#include "level.h"


extern int dword_51ACB0[], dword_51AD60[];


/* blinking lamps: two patterns of part masks, one step every 30 calls */
void sub_246DC0(Prop *p)
{
    if (++dword_75EAE0 >= 30) {
        dword_75EAE0 = 0;
        if (!dword_51ACB0[++dword_75EAEC])
            dword_75EAEC = 0;
        if (dword_51AD60[++dword_75EAF0] == -1)
            dword_75EAF0 = 0;
        p->obj->shownParts = dword_51ACB0[dword_75EAEC] | dword_51AD60[dword_75EAF0] | 0x40000;
    }
}

Prop *sub_247A10(int id)
{
    MountedGun *mem = sub_156E50(&dword_78B720);
    int i = poolCapacity(&dword_78B720);
    while (i) {
        i--;
        if (mem[i].state && mem[i].prop && mem[i].prop->netId == id)
            return mem[i].prop;
    }
    return 0;
}

int sub_247A70(Prop *p, int *out)
{
    MountedGun *d = p->mount;
    if (p->kind == 0x10000000 && d && d->state && d->owner && d->owner->player && d->owner->player->controller >= 0) {
        if (out)
            *out = d->owner->player->controller;
        return 1;
    }
    return 0;
}

void sub_247AC0(Prop *p, Vec3 *out)
{
    float *m = bodyGet(p->body)->unk000;
    out->x = -0.16f;
    out->y = 0.45f;
    out->z = 0;
    matTransformPoint(m, out);
    out->x = p->pos.x + out->x;
    out->y = p->pos.y + out->y;
    out->z = p->pos.z + out->z;
}

void sub_2488D0(void)
{
    int i;
    for (i = 0; i < 4; i++) {
        MountedGun *d = (MountedGun *)sub_156E50(&dword_78B720) + i;
        if (d->state)
            sub_247F90(d->prop);
    }
}

/* prop used by an owner whose player is in state 0x1000 */
Prop *sub_248910(Prop *o)
{
    Prop *result = 0;
    int i;
    if (o->player->state != 0x1000)
        return 0;
    for (i = 0; i < 4; i++) {
        MountedGun *d = (MountedGun *)sub_156E50(&dword_78B720) + i;
        if (d->state && d->owner == o) {
            result = d->prop;
            break;
        }
    }
    return result;
}
