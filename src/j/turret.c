/* 0x249580 - 0x249880: handlers of prop kind 0x10000000, pool of four 92-byte records */
#include "j.h"
#include "pool.h"
#include "actors.h"
#include "level.h"
#include "physics.h"
#include "maths.h"
#include "nearby.h"
#include "contact.h"


void  sub_248D90(Prop *p);
void  sub_2493E0(Prop *p);

void sub_249580(Prop *p, void *arg)
{
    MountedGun *d;
    sub_247F90(p);
    d = p->mount;
    d->state = 0;
    poolFree(&dword_78B720, d);
}


#define MIN(a, b) ((a) > (b) ? (b) : (a))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* what a small ball in its middle touches on the way of this tick */
int sub_2495B0(Prop *p, ContactQuery *query, float dt)
{
    Body *b = bodyGet(p->body);
    int id = p->body & 0xFFFF;
    int skip = 56;
    int i, count, hit;
    float radius;
    Vec3 move, centre, from, to;
    float box[6];
    Prop *list[20];
    if (b->flags & 0x20000)
        skip = 58;
    move.x = b->velocity[0] * dt;
    move.y = b->velocity[1] * dt;
    move.z = b->velocity[2] * dt;
    radius = ((b->velocity[2] * b->velocity[2]) + (b->velocity[1] * b->velocity[1]) + (b->velocity[0] * b->velocity[0])) * dt * 0.15f + 0.05f;
    radius = MAX(0.05f, MIN(radius, 0.2f));
    centre.x = 0.0f;
    centre.y = -0.35f;
    centre.z = 0.0f;
    matRotateVec(b, &centre);
    from.x = b->pos[0] - centre.x;
    from.y = b->pos[1] - centre.y;
    from.z = b->pos[2] - centre.z;
    to.x = from.x + move.x;
    to.y = from.y + move.y;
    to.z = from.z + move.z;
    box[0] = MIN(to.x, from.x) - radius;
    box[1] = MIN(to.y, from.y) - radius;
    box[2] = MIN(to.z, from.z) - radius;
    box[3] = MAX(from.x, to.x) + radius;
    box[4] = MAX(from.y, to.y) + radius;
    box[5] = MAX(from.z, to.z) + radius;
    count = 0;
    for (i = 0; i < p->numRooms; i++) {
        if (p->rooms[i] > 0 && p->rooms[i] <= 200)
            count = sub_A2EE0(p->rooms[i], box, (void **)list, count, 20, skip);
    }
    hit = 0;
    for (i = 0; i < count; i++) {
        Prop *other = list[i];
        if ((other->body & 0xFFFF) < id || (other->body && sub_1679A0(other->body)))
            hit |= sub_92360(list[i]->obj, &from, &move, radius, 0, p, query, 1, 0x24000);
    }
    return hit;
}

void sub_249880(void)
{
    propSetHandler(0x10000000, 3, sub_248D90);
    propSetHandler(0x10000000, 0, sub_2493E0);
    propSetHandler(0x10000000, 1, sub_249580);
}
