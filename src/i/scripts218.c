/* level scripts, 0x216E00 - 0x21A108 */
#include "i.h"
#include "../g/scripts.h"
#include "effects.h"
#include <string.h>
#include "actors.h"
#include "weapons.h"
#include "game.h"
#include "maths.h"
#include "random.h"
#include "rooms.h"
#include "cpu.h"
#include "propcalls.h"


/* a row of edges, 28 bytes: two of them that belong together are the sides of a surface */
typedef struct RowEdge { int joined; Vec3 a, b; } RowEdge;      /* joined: with the next one */
extern RowEdge dword_5078C8[12];

/* something that falls on that surface, near the player, and bursts */
typedef struct Falling {
    int   state;                /* 0x00 0: it waits for a place, 1 it goes on, 2 it falls, 3 it has hit */
    int   unk04;
    Vec3  pos;                  /* 0x08 */
    Vec3  speed;                /* 0x14 */
    float time;                 /* 0x20 */
    int   unk24;
    Fx   *fx;                   /* 0x28 */
} Falling;
extern Falling dword_78D0E0;

/* what the level keeps, 44 bytes */
extern EmitterDef dword_78D120, dword_78D380, dword_78D560, dword_78D640, dword_78D720;
extern ParticleDef dword_78D040, dword_78D2A0, dword_78D460, dword_78D800;
extern Emitter *dword_78D360, *dword_78D554;

/* the plane: its engines burn once at the start, and the smoke of part 10 goes along */
void sub_216E00(Prop *prop)
{
    float m[16];
    Vec3 down = { 0.0f, -1.0f, 0.0f };
    Vec3 smoke = { -4.55f, 1.27f, -4.4f };
    Vec3 back = { 0.0f, 0.0f, -1.0f };


    sub_A14B0((Mtx *)m, prop, 1, 0);
    if (prop->state) {
        Vec3 pos, dir;
        int i;

        pos.x = 8.8f;
        pos.y = -2.72f;
        pos.z = 13.2f;
        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = -1.0f;
        for (i = 1; i < prop->obj->model->numMatrices; i++) {
            Vec3 at;

            at.x = prop->obj->mtx[i * 16 + 12];
            at.y = prop->obj->mtx[i * 16 + 13];
            at.z = prop->obj->mtx[i * 16 + 14];
            matTransformPoint(m, &at);
            sub_111AE0(0, &dword_78D2A0, 1, &at, &down);
        }
        matTransformPoint(prop->obj->mtx, &pos);
        matTransformPoint(m, &pos);
        sub_111AE0(0, &dword_78D800, 1, &pos, &dir);
        prop->state = 0;
    }
    matTransformPoint(prop->obj->mtx + 10 * 16, &smoke);
    matTransformPoint(m, &smoke);
    matRotateVec(prop->obj->mtx + 10 * 16, &back);
    matRotateVec(m, &back);
    emitterSetPos(dword_78D554, &smoke);
    emitterSetRot(dword_78D554, &back);
}

/* start of the level: its effects */
void sub_218EB0(void)
{
    Vec3 a, b;

    a.x = 7.0f;
    a.y = 0.0f;
    a.z = 0.0f;
    b.x = 10.0f;
    b.y = 0.0f;
    b.z = 2.0f;
    memset(&dword_78D0E0, 0, sizeof(dword_78D0E0));
    emitterHandleInit(&dword_78D554);
    emitterHandleInit(&dword_78D360);
    emitterDefInit(&dword_78D120, 0, 0, 1, 2.0f, 809, 0, 1.0f);
    sub_111680(0xFFA00000, 0x100C0800, 0x20181000, 1.0f, 0.0f, 0.0f, 0.7f);
    sub_1117D0(0x19140D00, 0.1f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(0.001f, 0.75f, 1.2f, 0.0f);
    sub_1117F0(1.0f, 0.04958f, 10.0f, 0.1f, 1.0f, 3.0f);
    sub_111960(100.0f);
    particleDefInit(&unk_78D200, (int)&dword_78D120, 0, 0x4000000, 1.0f, 0.0f, 0.01f);
    sub_111510(5.0f, 0.0f, 65.0f, 0.0f);
    sub_1114F0(5.0f, 0.0f);
    emitterDefInit(&dword_78D640, 0, 0, 1, 0.5f, 809, 0, 1.0f);
    sub_111680(0x7F500000, 0x100C0800, 0x20181000, 1.0f, 0.0f, 0.0f, 0.7f);
    sub_1117D0(0x19140D00, 0.6f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(0.001f, 0.75f, 1.2f, 0.0f);
    sub_1117F0(0.3f, 0.04958f, 3.0f, 0.1f, 1.0f, 3.0f);
    sub_111960(90.0f);
    particleDefInit(&dword_78D460, (int)&dword_78D640, 0, 0x20000001, 16.0f, 0.5f, 0.01f);
    sub_111510(15.0f, 0.0f, 30.0f, 0.0f);
    sub_1114F0(15.0f, 0.0f);
    emitterDefInit(&dword_78D380, 2, 1, 1, 0.5f, 817, 0, 1.0f);
    sub_111680(0x0F0F6F00, 0x00006F00, 0x00001000, 1.0f, 0.0f, 0.0f, 0.7f);
    sub_111920(0.001f, 0.75f, 18.0f, 0.0f);
    sub_111840(0.05f, 0.05f);
    particleDefInit(&dword_78D800, (int)&dword_78D380, 0, 0x20000000, 16.0f, 0.5f, 0.1f);
    sub_111510(15.0f, 0.0f, 60.0f, 0.0f);
    sub_1114F0(15.0f, 0.0f);
    emitterDefInit(&dword_78D560, 0, 0, 1, 4.0f, 809, 0, 1.0f);
    sub_111680(0x40302000, 0x100C0800, 0x20181000, 1.0f, 0.0f, 0.0f, 0.3f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(1.4f, 0.75f, 5.0f, 0.0f);
    sub_1117F0(2.0f, 0.04958f, 3.0f, 0.1f, 1.0f, 3.0f);
    sub_111960(50.0f);
    particleDefInit(&dword_78D2A0, (int)&dword_78D560, 3, 1, 1.0f, 0.0f, 0.5f);
    sub_111510(0.0f, 0.0f, 20.0f, 0.0f);
    particleDefSetScale(&a);
    emitterDefInit(&dword_78D720, 0, 0, 1, 3.0f, 771, 0, 1.0f);
    sub_111680(0x7F643C10, 0x7F643C10, 0, 0.125f, 0.0f, 0.0f, 0.5f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(1.4f, 0.75f, 0.0f, 0.0f);
    sub_1117F0(20.0f, 0.4958f, 30.0f, 1.0f, 1.0f, 30.0f);
    sub_111960(50.0f);
    particleDefInit(&dword_78D040, (int)&dword_78D720, 3, 1, 1.0f, 0.0f, 0.5f);
    sub_111510(3.0f, 0.0f, 75.0f, 0.0f);
    particleDefSetScale(&b);
}

static __forceinline void fallingNormalise(Vec3 *v)
{
    float square = (v->z * v->z + v->y * v->y) + v->x * v->x;

    if (square > 0.0000001f) {
        float inv = divSqrt(1.0f, square);

        v->x = inv * v->x;
        v->y = inv * v->y;
        v->z = inv * v->z;
    }
}

static __forceinline void fallingCross(Vec3 *out, Vec3 *a, Vec3 *b)
{
    out->x = a->y * b->z - a->z * b->y;
    out->y = a->z * b->x - a->x * b->z;
    out->z = a->x * b->y - a->y * b->x;
}

#define SINE(a) dword_7A38A0[(int)((a) * 325.94931f + 0.5f) & 0x7FF]
#define COSINE(a) dword_7A38A0[((int)((a) * 325.94931f + 0.5f) + 512) & 0x7FF]

/* choose a place on the surface, and a way from above to it */
void sub_2196B0(Falling *thing)
{
    int i = syncRand() % 11;
    int first = syncRand() & 1;
    Vec3 normal, along, corner, across, at;
    float part, other, dx, dz, square;
    float yaw, pitch, x, y, z, dot;

    if (!dword_5078C8[i].joined)
        return;
    if (first) {
        along.x = dword_5078C8[i + 1].a.x - dword_5078C8[i].a.x;
        along.y = dword_5078C8[i + 1].a.y - dword_5078C8[i].a.y;
        along.z = dword_5078C8[i + 1].a.z - dword_5078C8[i].a.z;
        across.x = dword_5078C8[i].b.x - dword_5078C8[i].a.x;
        across.y = dword_5078C8[i].b.y - dword_5078C8[i].a.y;
        across.z = dword_5078C8[i].b.z - dword_5078C8[i].a.z;
        corner.x = dword_5078C8[i].a.x;
        corner.y = dword_5078C8[i].a.y;
        corner.z = dword_5078C8[i].a.z;
        normal.x = along.y * across.z - along.z * across.y;
        normal.y = along.z * across.x - along.x * across.z;
        normal.z = along.x * across.y - along.y * across.x;
    } else {
        along.x = dword_5078C8[i + 1].b.x - dword_5078C8[i].b.x;
        along.y = dword_5078C8[i + 1].b.y - dword_5078C8[i].b.y;
        along.z = dword_5078C8[i + 1].b.z - dword_5078C8[i].b.z;
        across.x = dword_5078C8[i + 1].b.x - dword_5078C8[i + 1].a.x;
        across.y = dword_5078C8[i + 1].b.y - dword_5078C8[i + 1].a.y;
        across.z = dword_5078C8[i + 1].b.z - dword_5078C8[i + 1].a.z;
        corner.x = dword_5078C8[i].b.x;
        corner.y = dword_5078C8[i].b.y;
        corner.z = dword_5078C8[i].b.z;
        normal.x = along.y * across.z - along.z * across.y;
        normal.y = along.z * across.x - along.x * across.z;
        normal.z = along.x * across.y - along.y * across.x;
    }
    fallingNormalise(&normal);
    if (normal.y < 0.0f) {
        normal.x = 0.0f - normal.x;
        normal.y = 0.0f - normal.y;
        normal.z = 0.0f - normal.z;
    }
    part = randomFloat();
    if (first)
        other = randomFloat() * (1.0f - part);
    else
        other = -(randomFloat() * part);
    at.x = part * along.x + corner.x;
    at.y = part * along.y + corner.y;
    at.z = part * along.z + corner.z;
    at.x += other * across.x;
    at.y += other * across.y;
    at.z += other * across.z;
    dz = at.z - dword_7B0CC0->unk27C.z;
    dx = at.x - dword_7B0CC0->unk27C.x;
    square = dx * dx + dz * dz;
    if (square > 1600.0f || square < 225.0f)
        return;
    for (i = g_numPlayers; i < dword_74C37C; i++) {
        dz = at.z - dword_7A3580[i]->prop->pos.z;
        dx = at.x - dword_7A3580[i]->prop->pos.x;
        if (dx * dx + dz * dz < 225.0f)
            return;
    }
    yaw = randomFloat();
    yaw *= 6.2831855f;
    pitch = randomFloat() * 3.1415927f;
    x = SINE(yaw) * SINE(pitch);
    y = COSINE(pitch);
    z = COSINE(yaw) * SINE(pitch);
    dot = (z * normal.z + y * normal.y) + x * normal.x;
    if (dot < -0.9f && dot > -1.0f) {
        thing->speed.x = x * 30.0f;
        thing->speed.y = y * 30.0f;
        thing->speed.z = z * 30.0f;
        thing->pos.x = at.x - thing->speed.x;
        thing->pos.z = at.z - thing->speed.z;
        thing->pos.y = at.y - thing->speed.y + 4.9f;
        thing->time = 0.0f;
        thing->state = 2;
        thing->unk04 = 0;
        if (thing->fx)
            fxFree(thing->fx);
        thing->fx = sub_101660(&thing->fx, 126, 0, &thing->pos, 0xFFFF);
        fxSetConeAngle(thing->fx, 40.0f);
    }
}

/* the lower and the upper corner of the box round a way */
static __inline void lowerCorner(Vec3 *corner, Vec3 *from, Vec3 *way)
{
    int i;

    for (i = 0; i < 3; i++)
        if ((&from->x)[i] < (&from->x)[i] + (&way->x)[i])
            (&corner->x)[i] = (&from->x)[i];
        else
            (&corner->x)[i] = (&from->x)[i] + (&way->x)[i];
}

static __inline void upperCorner(Vec3 *corner, Vec3 *from, Vec3 *way)
{
    int i;

    for (i = 0; i < 3; i++)
        if ((&from->x)[i] > (&from->x)[i] + (&way->x)[i])
            (&corner->x)[i] = (&from->x)[i];
        else
            (&corner->x)[i] = (&from->x)[i] + (&way->x)[i];
}

#define TICK ((1.0f / dword_4E8CEC) * dword_4E794C)

/* NONMATCHING: 38 of 248 instructions, 14 besides registers. Left: from 219d5c to 219da0 the original loads pos.x in front of the store of speed.y and multiplies speed.y by the tick,
   ours loads it behind and multiplies the tick by speed.y; at 219de7, 219e41 and 219e57 ours copies pos.y and pos.z once more. lowerCorner and upperCorner are a guess, names and the
   loop over the axes included: the original works pos + step out again behind each comparison; lines share the sum, and so does the same loop written in the case itself.
   difftest INCOMPLETE (seeds 1, 77, 5303); 1,000 runs on made-up valid records, all of the code executed, are the same */
/* one tick of it */
void sub_219CA0(void)
{
    dword_78D0E0.time += TICK;
    switch (dword_78D0E0.state) {
    case 0:
        sub_2196B0(&dword_78D0E0);
        break;
    case 1:
        dword_78D0E0.pos.x += TICK * dword_78D0E0.speed.x;
        dword_78D0E0.pos.y += TICK * dword_78D0E0.speed.y;
        dword_78D0E0.pos.z += TICK * dword_78D0E0.speed.z;
        if (dword_78D0E0.time > 3.0f)
            dword_78D0E0.state = 0;
        break;
    case 2: {
        Vec3 step, hit, normal, box[2];
        int rooms[10];
        int count, i;

        hit.x = 0.0f;
        hit.y = 0.0f;
        hit.z = 0.0f;
        dword_78D0E0.speed.y -= TICK * 9.8f;
        step.x = TICK * dword_78D0E0.speed.x;
        step.y = TICK * dword_78D0E0.speed.y;
        step.z = TICK * dword_78D0E0.speed.z;
        lowerCorner(&box[0], &dword_78D0E0.pos, &step);
        upperCorner(&box[1], &dword_78D0E0.pos, &step);
        count = bgFindRooms(0, box, rooms, 10);
        for (i = 0; i < count; i++) {
            if (sub_88C60(rooms[i], &dword_78D0E0.pos, &step, 0, &hit, &normal, 0, 0x2000070, 0, 0)) {
                float loud;

                syncRand();
                loud = (1200.0f - (((hit.x - dword_7B0CC0->unk27C.x) * (hit.x - dword_7B0CC0->unk27C.x))
                                   + ((hit.y - dword_7B0CC0->unk27C.y) * (hit.y - dword_7B0CC0->unk27C.y))
                                   + ((hit.z - dword_7B0CC0->unk27C.z) * (hit.z - dword_7B0CC0->unk27C.z)))) * 0.00083333335f;
                dword_78D0E0.state = 3;
                dword_78D0E0.pos.x = hit.x;
                dword_78D0E0.pos.y = hit.y;
                dword_78D0E0.pos.z = hit.z;
                sub_EFBD0(39, -1, &hit, &normal, 0, 0, 0.0f, 1);
                if (loud > 0.0f) {
                    playerSetShake(g_players, loud * 0.5f, loud, loud * 0.2f);
                    g_players->unkFBC = 2.75f;
                    g_players->unkFC0 = MIN(0.9f, loud);
                }
                fallingNormalise(&step);
                goto done;
            }
        }
        if (dword_78D0E0.time > 10.0f) {
            dword_78D0E0.state = 0;
        } else {
            dword_78D0E0.pos.x += step.x;
            dword_78D0E0.pos.y += step.y;
            dword_78D0E0.pos.z += step.z;
        }
    done:
        fxSetPos(dword_78D0E0.fx, &dword_78D0E0.pos);
        break;
    }
    case 3:
        dword_78D0E0.state = 0;
        break;
    }
}
