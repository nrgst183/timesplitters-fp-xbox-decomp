/* 0x28D6D0 and 0x292550 - 0x29372A, a boss of level 14 and its laser */
#include "k.h"
#include "game.h"
#include "maths.h"
#include "rooms.h"
#include "system.h"
#include "weapons.h"
#include "actors.h"
#include "effects.h"
#include "sound.h"
#include "level.h"
#include "hits.h"
#include <math.h>

/* see walker53.c */
static __inline float squareRoot(float x)
{
    double root = (float)sqrt(x);
    return (float)root;
}

static __forceinline void askState(Chr *chr, int state)
{
    if (chr->state != state)
        chr->nextState = state;
}

#include "../j/chrscript.h"
#include "random.h"
#include "embers.h"
#include "screen.h"
#include "paths.h"
#include "texture.h"
#define SQ(x) ((x) * (x))
void sub_2A7B90(Vec3 *source0, Vec3 *source1, Vec3 *source2, float ceiling, int *on);
void sub_2A65A0(void);
static int dword_75F5EC;             /* calls of sub_293100 since the last shot */
static float dword_75F5F0, dword_75F5F4;    /* 0 to 1, until it fires in the states 4 and 5 */
typedef struct Boss14 {         /* 76 bytes */
    int   unk00;
    Vec3  unk04, unk10;
    float unk1C, unk20, unk24, unk28, unk2C;
    int   unk30;
    int   unk34;
    int   unk38;                /* 1 after the first player has been hit */
    float unk3C, unk40;         /* flash: grows to 1, and its strength */
    int   unk44;
    int   unk48;
} Boss14;
ASSERT_SIZE(Boss14, 76);

extern Boss14 *dword_78B1DC;

void sub_293100(Prop *prop);

void sub_28D0C0(void);

/* the arena with the pillars, 0x2E04 bytes: see pillars.h */

void sub_28D6D0(void)
{
    if (byte_7DE455 == 10 && g_numPlayers > 1)
        sub_2A8300(1);
    else
        sub_2A8300(0);
    dword_75F5E8 = memAlloc(0x2E04, 1);
    sub_28D0C0();
}

void sub_292550(void)
{
    dword_78B1DC->unk00 = 0;
    dword_78B1DC->unk04.x = 0.0f;
    dword_78B1DC->unk04.y = 0.0f;
    dword_78B1DC->unk04.z = 0.0f;
    dword_78B1DC->unk10.x = 0.0f;
    dword_78B1DC->unk10.y = 0.0f;
    dword_78B1DC->unk10.z = 0.0f;
    dword_78B1DC->unk1C = 0.0f;
    dword_78B1DC->unk20 = 0.0f;
    dword_78B1DC->unk28 = 0.0f;
    dword_78B1DC->unk40 = 1.0f;
    dword_78B1DC->unk24 = 0.0f;
    dword_78B1DC->unk2C = 0.0f;
    dword_78B1DC->unk30 = 1;
    dword_78B1DC->unk34 = 0;
    dword_78B1DC->unk3C = 0.0f;
    dword_78B1DC->unk38 = 0;
    dword_78B1DC->unk44 = 0;
    dword_78B1DC->unk48 = 0;
}

void sub_292630(void)
{
    dword_78B1DC = memAlloc(sizeof(Boss14), 1);
    sub_292550();
}

void sub_292650(void)
{
    if (!propFindByName('MECH') || !dword_78B1DC || dword_78B1DC->unk48 != 1)
        return;
    if (byte_7DE455 == 10 && g_numPlayers > 1)
        return;
    sub_19D70(1);
    sub_2A7F30(dword_7B0CC0->mtx208, 2.5f);
}

/* turns two groups of its parts: towards a point, back to the heading of the body, or round and round while the laser burns */
void sub_2926B0(Prop *prop)
{
    float pitch = 0.0f, yaw;
    Mtx turn, tilt, old;
    Vec3 at, dir;
    int i;
    if (dword_78B1DC->unk48 == 1) {
        dword_78B1DC->unk28 = prop->heading;
        if (dword_78B1DC->unk28 > dword_78B1DC->unk20) {
            dword_78B1DC->unk20 += dword_78B1DC->unk40;
            if (dword_78B1DC->unk20 > dword_78B1DC->unk28)
                dword_78B1DC->unk20 = dword_78B1DC->unk28;
        } else if (dword_78B1DC->unk20 > dword_78B1DC->unk28) {
            dword_78B1DC->unk20 -= dword_78B1DC->unk40;
            if (dword_78B1DC->unk28 > dword_78B1DC->unk20)
                dword_78B1DC->unk20 = dword_78B1DC->unk28;
        }
    } else if (dword_78B1DC->unk34 && dword_78B1DC->unk38 != 1) {
        dword_78B1DC->unk20 += (dword_78B1DC->unk30 * 1.2f);
        if (dword_78B1DC->unk20 < 0.0f)
            dword_78B1DC->unk20 += 360.0f;
        else if (dword_78B1DC->unk20 > 360.0f)
            dword_78B1DC->unk20 -= 360.0f;
    } else {
        dir.x = dword_78B1DC->unk10.x - dword_78B1DC->unk04.x;
        dir.y = dword_78B1DC->unk10.y - (dword_78B1DC->unk04.y - 5.0f);
        dir.z = dword_78B1DC->unk10.z - dword_78B1DC->unk04.z;
        sub_153CD0(&dir, &pitch, &yaw);
        yaw += 20.0f;
        if (yaw < 0.0f)
            yaw += 360.0f;
        else if (yaw > 360.0f)
            yaw -= 360.0f;
        dword_78B1DC->unk1C = prop->heading;
        dword_78B1DC->unk28 = yaw;
        if (dword_78B1DC->unk20 - dword_78B1DC->unk28 > 180.0f)
            dword_78B1DC->unk20 -= 360.0f;
        else if (dword_78B1DC->unk20 - dword_78B1DC->unk28 < -180.0f)
            dword_78B1DC->unk20 += 360.0f;
        if (dword_78B1DC->unk28 > dword_78B1DC->unk20) {
            dword_78B1DC->unk20 += dword_78B1DC->unk40;
            dword_78B1DC->unk30 = 1;
            if (dword_78B1DC->unk20 > dword_78B1DC->unk28)
                dword_78B1DC->unk20 = dword_78B1DC->unk28;
        } else if (dword_78B1DC->unk20 > dword_78B1DC->unk28) {
            dword_78B1DC->unk20 -= dword_78B1DC->unk40;
            dword_78B1DC->unk30 = -1;
            if (dword_78B1DC->unk28 > dword_78B1DC->unk20)
                dword_78B1DC->unk20 = dword_78B1DC->unk28;
        }
        if (dword_78B1DC->unk38 == 1 && !dword_78B1DC->unk34)
            dword_78B1DC->unk38 = 0;
        else
            pitch = 0.0f;
    }
    yaw = dword_78B1DC->unk20 - prop->heading;
    sub_5CEF0(prop);
    if (dword_78B1DC->unk24 > pitch) {
        dword_78B1DC->unk24 -= 0.5f;
        if (pitch > dword_78B1DC->unk24)
            dword_78B1DC->unk24 = pitch;
    } else if (pitch > dword_78B1DC->unk24) {
        dword_78B1DC->unk24 += 0.5f;
        if (dword_78B1DC->unk24 > pitch)
            dword_78B1DC->unk24 = pitch;
    }
    sub_153440(&turn, yaw * 0.017453292f);
    sub_1533E0(&tilt, dword_78B1DC->unk24 * 0.017453292f);
    at.x = prop->obj->mtx[2 * 16 + 12];
    at.y = prop->obj->mtx[2 * 16 + 13];
    at.z = prop->obj->mtx[2 * 16 + 14];
    prop->obj->mtx[2 * 16 + 12] = 0.0f;
    prop->obj->mtx[2 * 16 + 13] = 0.0f;
    prop->obj->mtx[2 * 16 + 14] = 0.0f;
    matMul(&prop->obj->mtx[2 * 16], &prop->obj->mtx[2 * 16], &tilt);
    prop->obj->mtx[2 * 16 + 12] = at.x;
    prop->obj->mtx[2 * 16 + 13] = at.y;
    prop->obj->mtx[2 * 16 + 14] = at.z;
    old = *(Mtx *)&prop->obj->mtx[2 * 16];
    sub_286380(&prop->obj->mtx[2 * 16], (float *)&old, (float *)&turn);
    for (i = 3; i <= 12; i++) {
        prop->obj->mtx[i * 16 + 12] -= at.x;
        prop->obj->mtx[i * 16 + 13] -= at.y;
        prop->obj->mtx[i * 16 + 14] -= at.z;
        matMul(&prop->obj->mtx[i * 16], &prop->obj->mtx[i * 16], &tilt);
        prop->obj->mtx[i * 16 + 12] += at.x;
        prop->obj->mtx[i * 16 + 13] += at.y;
        prop->obj->mtx[i * 16 + 14] += at.z;
        matMul(&prop->obj->mtx[i * 16], &prop->obj->mtx[i * 16], &turn);
    }
}

#define RANDOM_FLOAT (syncRand() * 2.3283064e-10f)

/* fire from the parts 10 and 16 of the model, scattered a little, at the first player */
void sub_292BF0(Prop *prop)
{
    Prop *target;
    Vec3 left, right, pos, dir, way;
    float m[16], r[16];
    RoomMesh *part;
    float seconds;
    left.x = 2.0f;
    left.y = 0.0f;
    left.z = 0.0f;
    right.x = 2.0f;
    right.y = 0.0f;
    right.z = 0.0f;
    target = g_players[0].prop;
    seconds = dword_78B1DC->unk44 == 1 ? 0.4f : 0.5f;
    sub_A14B0((Mtx *)r, prop, 1, 0);
    part = (RoomMesh *)prop->obj->model + (10 - prop->obj->model->numParts);
    matTransformPoint(prop->obj->mtx + part->matrix * 16, &left);
    matTransformPoint(r, &left);
    pos.x = left.x;
    pos.y = left.y;
    pos.z = left.z;
    matMul(m, prop->obj->mtx + part->matrix * 16, r);
    way.x = m[0];
    way.y = m[1];
    way.z = m[2];
    dir.x = RANDOM_FLOAT * 0.1f + way.x - 0.05f;
    dir.y = RANDOM_FLOAT * 0.1f + way.y - 0.05f;
    dir.z = RANDOM_FLOAT * 0.1f + way.z - 0.05f;
    sub_DFEC0(0, 0, 2.0f, -1, &pos, &dir, -1);
    FIELD(Prop *, sub_EA9C0(11, &pos, &dir, seconds, prop, 0, 6, 0, prop->roomNum, 0x10000E, 22, 0.1f), 0x19C) = target;
    part = (RoomMesh *)prop->obj->model + (16 - prop->obj->model->numParts);
    matTransformPoint(prop->obj->mtx + part->matrix * 16, &right);
    matTransformPoint(r, &right);
    pos.x = right.x;
    pos.y = right.y;
    pos.z = right.z;
    matMul(m, prop->obj->mtx + part->matrix * 16, r);
    way.x = m[0];
    way.y = m[1];
    way.z = m[2];
    dir.x = RANDOM_FLOAT * 0.1f + way.x - 0.05f;
    dir.y = RANDOM_FLOAT * 0.1f + way.y - 0.05f;
    dir.z = RANDOM_FLOAT * 0.1f + way.z - 0.05f;
    sub_DFEC0(0, 0, 2.0f, -1, &pos, &dir, -1);
    FIELD(Prop *, sub_EA9C0(11, &pos, &dir, seconds, prop, 0, 6, 0, prop->roomNum, 0x10000E, 22, 0.1f), 0x19C) = target;
}

/* fire from part 4 of the model */
void sub_292FA0(Prop *prop)
{
    Prop *target;
    Vec3 pos, dir;
    float m[16], r[16];
    RoomMesh *part;
    struct Projectile *shot;
    pos.x = 0.5f;
    pos.y = 0.3f;
    pos.z = 3.5f;
    target = g_players[0].prop;
    sub_A14B0((Mtx *)r, prop, 1, 0);
    part = (RoomMesh *)prop->obj->model + (4 - prop->obj->model->numParts);
    matTransformPoint(prop->obj->mtx + part->matrix * 16, &pos);
    matTransformPoint(r, &pos);
    matMul(m, prop->obj->mtx + part->matrix * 16, r);
    dir.x = m[8] * 0.2f;
    dir.y = m[9] * 0.2f - 1.0f;
    dir.z = m[10] * 0.2f;
    sub_DFEC0(0, 0, 2.0f, -1, &pos, &dir, -1);
    shot = sub_EA9C0(9, &pos, &dir, 1.0f, prop, 0, 6, 0, prop->roomNum, 0x10000E, 22, 0.1f);
    FIELD(Prop *, shot, 0x19C) = target;
}

#define SUM_SQ(x, y, z) (SQ(x) + SQ(y) + SQ(z))
#define TO_FLOAT(x) ((float)(x))
#define LENGTH(x, y, z) TO_FLOAT(sqrt(SUM_SQ(x, y, z)))
/* one axis of a shot: mostly forward, a part towards the target, and a part at random */
#define SPREAD(forward, aim) ((RANDOM_FLOAT * 0.15f + (forward) * 0.7f + (aim) * 0.3f) - 0.075f)

/* every third call: fire from the same two parts towards the point at Boss14.unk10. For the second one the original takes x of the direction for y and z as well */
void sub_293100(Prop *prop)
{
    Vec3 left, right, pos, dir, way, front;
    float m[16], r[16];
    RoomMesh *part;
    float inv;
    left.x = 2.0f;
    left.y = -1.0f;
    left.z = 0.0f;
    right.x = 2.0f;
    right.y = -1.0f;
    right.z = 0.0f;
    dword_78B1DC->unk2C += 1.5f;
    if (dword_78B1DC->unk2C > 90.0f) {
        dword_78B1DC->unk30 = -dword_78B1DC->unk30;
        dword_78B1DC->unk2C = 0.0f;
    }
    dword_75F5EC++;
    if (dword_75F5EC > 2) {
        SoundRequest s;
        sub_A14B0((Mtx *)r, prop, 1, 0);
        part = (RoomMesh *)prop->obj->model + (10 - prop->obj->model->numParts);
        matTransformPoint(prop->obj->mtx + part->matrix * 16, &left);
        matTransformPoint(r, &left);
        pos.x = left.x;
        pos.y = left.y;
        pos.z = left.z;
        way.x = dword_78B1DC->unk10.x - pos.x;
        way.y = dword_78B1DC->unk10.y - pos.y;
        way.z = dword_78B1DC->unk10.z - pos.z;
        inv = 1.0f / LENGTH(way.x, way.y, way.z);
        way.x = inv * way.x;
        way.y = inv * way.y;
        way.z = inv * way.z;
        matMul(m, prop->obj->mtx + part->matrix * 16, r);
        front.x = m[0];
        front.y = m[1];
        front.z = m[2];
        dir.x = SPREAD(front.x, way.x);
        dir.y = SPREAD(front.y, way.y);
        dir.z = SPREAD(front.z, way.z);
        sub_45390(&s);
        s.hasPos = 1;
        s.id = 1255;
        s.pos.x = prop->pos.x;
        s.pos.y = prop->pos.y;
        s.pos.z = prop->pos.z;
        sub_45820(&s);
        sub_DFEC0(0, 0, 1.0f, -1, &pos, &dir, -1);
        sub_EA9C0(4, &pos, &dir, 0.8f, prop, 0, 6, 0, prop->roomNum, 0x10000E, 2, 0.1f);
        part = (RoomMesh *)prop->obj->model + (16 - prop->obj->model->numParts);
        matTransformPoint(prop->obj->mtx + part->matrix * 16, &right);
        matTransformPoint(r, &right);
        pos.x = right.x;
        pos.y = right.y;
        pos.z = right.z;
        way.x = dword_78B1DC->unk10.x - right.x;
        way.y = dword_78B1DC->unk10.y - right.y;
        way.z = dword_78B1DC->unk10.z - right.z;
        inv = 1.0f / LENGTH(way.x, way.y, way.z);
        way.x = inv * way.x;
        matMul(m, prop->obj->mtx + part->matrix * 16, r);
        front.x = m[0];
        front.y = m[1];
        front.z = m[2];
        dir.x = SPREAD(front.x, way.x);
        dir.y = SPREAD(front.y, way.x);
        dir.z = SPREAD(front.z, way.x);
        sub_DFEC0(0, 0, 1.0f, -1, &pos, &dir, -1);
        sub_EA9C0(4, &pos, &dir, 0.8f, prop, 0, 6, 0, prop->roomNum, 0x10000E, 2, 0.1f);
        dword_75F5EC = 0;
    }
}

int sub_293660(Prop *prop)
{
    dword_78B1DC->unk3C += 0.0075f;
    sub_293100(prop);
    if (dword_78B1DC->unk3C > 1.0f) {
        dword_78B1DC->unk3C = 0.0f;
        dword_78B1DC->unk34 = 0;
        return 1;
    }
    return 0;
}

void sub_2936C0(Damage *hit)
{
    hit->target->health -= hit->amount;
    if (hit->target->health < 0.0f)
        hit->target->health = 0.0f;
    if ((Prop *)hit->unk0C == g_players[0].prop) {
        dword_78B1DC->unk38 = 1;
        dword_78B1DC->unk3C = 0.0f;
        dword_78B1DC->unk40 = 1.5f;
    }
}

/* the middle of a part, in the world */
#define PART_CENTRE(prop, n, m, out) { \
    RoomMesh *mesh = (RoomMesh *)(prop)->obj->model + ((n) - (prop)->obj->model->numParts); \
    Vec3 *box = mesh->box2; \
    (out).x = box[1].x - box[0].x; \
    (out).y = box[1].y - box[0].y; \
    (out).z = box[1].z - box[0].z; \
    (out).x = (out).x * 0.5f + box[0].x; \
    (out).y = (out).y * 0.5f + box[0].y; \
    (out).z = (out).z * 0.5f + box[0].z; \
    matTransformPoint((prop)->obj->mtx + mesh->matrix * 16, &(out)); \
    matTransformPoint(m, &(out)); \
}

#define TARGET_DIST (SQ(dword_78B1DC->unk04.x - dword_78B1DC->unk10.x) + SQ(dword_78B1DC->unk04.z - dword_78B1DC->unk10.z))

/* the script of the boss */
void sub_293730(Prop *prop)
{
    Chr *chr = prop->chr;
    Prop *target;
    scriptUpdate(chr);
    target = g_players[0].prop;
    chr->unkB2C = 1.1f;
    dword_78B1DC->unk10.x = target->pos.x;
    dword_78B1DC->unk10.y = target->pos.y;
    dword_78B1DC->unk10.z = target->pos.z;
    dword_78B1DC->unk04.x = prop->pos.x;
    dword_78B1DC->unk04.y = prop->pos.y;
    dword_78B1DC->unk04.z = prop->pos.z;
    chr->flags28 |= 0x4000;
    chr->unkB3C = 0.0f;
    switch (chr->state) {
    case 0:
        dword_78B1DC->unk00 = 1;
        chr->flags28 |= 0x4000000;
        sub_9E720(prop, sub_BC470);
        sub_2A62F0(0.0f, 0.0f, 0.0f, texGetId(771), 1.0f);
        sub_2A65A0();
        prop->maxHealth = prop->health = 55.0f;
        dword_7B0C7C->target = prop;
        scriptSetState(chr, 1);
        break;
    case 1:
        if (!modelIsPlaying(prop, 2055))
            sub_5F460(prop, 2055, 0.0f, 1.0f);
        if (sub_59DD0(prop->obj)) {
            sub_A5CE0(prop, 2, sub_2926B0);
            scriptSetState(chr, 2);
            sub_9E720(prop, sub_2936C0);
            sub_5F460(prop, 2056, 0.0f, 1.425f);
            SCRIPT_GO_TO(chr, sub_9CC40(1134));
        }
        break;
    case 2:
        if (sub_59DB0(prop, 2056)) {
            float dist = TARGET_DIST;
            if (dist < 350.0f && !dword_78B1DC->unk34) {
                if (dist < 64.0f) {
                    dword_78B1DC->unk40 = 1.5f;
                    scriptSetState(chr, 5);
                } else if (dist < 164.0f) {
                    dword_78B1DC->unk34 = 1;
                    dword_78B1DC->unk40 = 1.5f;
                    scriptSetState(chr, 3);
                } else if (dist < 400.0f && RANDOM_FLOAT < 0.5f) {
                    dword_78B1DC->unk40 = 1.5f;
                    scriptSetState(chr, 4);
                } else {
                    dword_78B1DC->unk34 = 1;
                    sub_5F460(prop, 2056, 0.0f, 1.425f);
                }
            } else if (dword_78B1DC->unk44 || RANDOM_FLOAT < 0.25f) {
                dword_78B1DC->unk40 = 1.5f;
                scriptSetState(chr, 4);
            } else
                sub_5F460(prop, 2056, 0.0f, 1.425f);
        }
        if (chr->node == chr->unk684 && !chr->goal && chr->target && chr->unk684 != chr->target->chr->node) {
            int node = chr->target->chr->node;
            if (g_pathNodes[node].pos.z > 230.0f) {
                if (g_pathNodes[node].pos.z < 265.0f) {
                    dword_78B1DC->unk44 = 0;
                    SCRIPT_GO_TO(chr, chr->target->chr->node);
                } else {
                    dword_78B1DC->unk44 = 1;
                    if (g_pathNodes[node].pos.x < 2.0f) {
                        SCRIPT_GO_TO(chr, sub_9CC40(1700));
                    } else if (g_pathNodes[node].pos.x > -2.0f) {
                        SCRIPT_GO_TO(chr, sub_9CC40(1125));
                    } else {
                        SCRIPT_GO_TO(chr, sub_9CC40(1126));
                    }
                }
            } else {
                dword_78B1DC->unk44 = 1;
                if (g_pathNodes[node].pos.x < 2.0f) {
                    SCRIPT_GO_TO(chr, sub_9CC40(1139));
                } else if (g_pathNodes[node].pos.x > -2.0f) {
                    SCRIPT_GO_TO(chr, sub_9CC40(1128));
                } else {
                    SCRIPT_GO_TO(chr, sub_9CC40(1680));
                }
            }
        }
        if (dword_78B1DC->unk34 == 1 && sub_293660(prop) == 1)
            dword_78B1DC->unk34 = 0;
        sub_15D500(prop, chr->unk684);
        sub_15CD00(prop);
        sub_15D470(prop);
        break;
    case 3:
        if (dword_78B1DC->unk34 == 1) {
            if (sub_293660(prop) == 1) {
                float dist = TARGET_DIST;
                if (dist > 164.0f) {
                    sub_5F460(prop, 2056, 0.0f, 1.425f);
                    dword_78B1DC->unk40 = 1.0f;
                    scriptSetState(chr, 2);
                } else if (dist < 64.0f) {
                    dword_78B1DC->unk40 = 1.5f;
                    scriptSetState(chr, 5);
                }
            }
        } else {
            dword_78B1DC->unk3C += 0.01f;
            if (dword_78B1DC->unk3C > 1.0f) {
                dword_78B1DC->unk34 = 1;
                dword_78B1DC->unk3C = 0.0f;
            }
        }
        break;
    case 4:
        dword_75F5F0 += 0.06f;
        if (dword_75F5F0 > 1.0f) {
            sub_292BF0(prop);
            dword_75F5F0 = 0.0f;
            dword_78B1DC->unk40 = 1.0f;
            sub_5F460(prop, 2056, 0.0f, 1.425f);
            scriptSetState(chr, 2);
        }
        break;
    case 5:
        dword_75F5F4 += 0.02f;
        if (dword_75F5F4 > 1.0f) {
            float dist;
            sub_292FA0(prop);
            dword_78B1DC->unk40 = 1.0f;
            dword_75F5F4 = 0.0f;
            dist = TARGET_DIST;
            if (dist > 64.0f) {
                if (dist < 164.0f) {
                    dword_78B1DC->unk34 = 1;
                    dword_78B1DC->unk40 = 1.5f;
                    scriptSetState(chr, 3);
                } else {
                    sub_5F460(prop, 2056, 0.0f, 1.425f);
                    scriptSetState(chr, 2);
                }
            }
        }
        break;
    case 6: {
        float progress = animSlotGetProgress(prop->obj);
        Vec3 a;
        int on[3];
        float r[16];
        on[1] = 1;
        if (progress > 0.9f) {
            Vec3 b, c;
            on[0] = 1;
            on[2] = 1;
            sub_A14B0((Mtx *)r, prop, 1, 0);
            PART_CENTRE(prop, 8, r, c);
            PART_CENTRE(prop, 0, r, b);
            PART_CENTRE(prop, 21, r, a);
            sub_2A7B90(&c, &b, &a, 61.0f, on);
        } else {
            on[2] = 0;
            if (progress > 0.5f) {
                Vec3 b, c;
                on[0] = 1;
                a.x = 0.0f;
                a.y = 0.0f;
                a.z = 0.0f;
                sub_A14B0((Mtx *)r, prop, 1, 0);
                PART_CENTRE(prop, 8, r, b);
                PART_CENTRE(prop, 0, r, c);
                sub_2A7B90(&b, &c, &a, 61.0f, on);
            } else {
                Vec3 b, c;
                on[0] = 0;
                a.x = 0.0f;
                a.y = 0.0f;
                a.z = 0.0f;
                b.x = 0.0f;
                b.y = 0.0f;
                b.z = 0.0f;
                sub_A14B0((Mtx *)r, prop, 1, 0);
                PART_CENTRE(prop, 0, r, c);
                sub_2A7B90(&a, &c, &b, 61.0f, on);
            }
        }
        if (dword_53A3C8[chr->type48].unk24 < 3.5f)
            dword_53A3C8[chr->type48].unk24 += 0.075f;
        if (sub_59DD0(prop->obj)) {
            sub_462B0(0);
            sub_2274C0(2, 0.5f);
            dword_7B0C7C->target = 0;
        }
        break;
    }
    }
}

int sub_294520(Prop *prop, int event, Damage *hit)
{
    Chr *chr, *who;
    int i;
    int result = 0;
    switch (event) {
    case 1:
        result = -1;
        break;
    case 2:
        chr = prop->chr;
        who = 0;
        if (chr->state != 6) {
            SoundRequest s;
            if (hit && hit->weapon && hit->weapon->kind == 8)
                who = hit->weapon->chr;
            sub_238E00(who, chr);
            for (i = 0; i < g_numPlayers; i++) {
                float x = prop->pos.x - g_players[i].unk0A8, z = prop->pos.z - g_players[i].unk0B0;
                float dist = squareRoot(x * x + z * z);
                if (dist < 70.0f) {
                    float near = (70.0f - dist) * (1.0f / 70.0f);
                    playerSetShake(g_players, near * 0.3f, near * 0.7f, near * 0.15f);
                    g_players->unkFBC = 1.5f;
                    g_players->unkFC0 = near > 0.8f ? 0.8f : near;
                }
            }
            dword_78B1DC->unk48 = 1;
            sub_45390(&s);
            s.range = 150.0f;
            s.volume = 1.5f;
            s.hasPos = 1;
            s.id = 1258;
            s.pos.x = prop->pos.x;
            s.pos.y = prop->pos.y;
            s.pos.z = prop->pos.z;
            sub_45820(&s);
            sub_5F460(prop, 2057, 0.0f, 1.0f);
            askState(chr, 6);
            sub_11E7B0(prop, 3.0f, 0);
        }
        result = -1;
        break;
    case 7:
        return -1;
    }
    return result;
}
