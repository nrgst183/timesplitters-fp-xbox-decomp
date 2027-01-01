/* level scripts, 0x2004E0 - 0x203340 */
#include <math.h>
#include "i.h"
#include "../g/scripts.h"
#include "screen.h"
#include "rooms.h"
#include "game.h"
#include "effects.h"
#include "maths.h"
#include "sound.h"
#include "physics.h"
#include "model.h"
#include "random.h"
#include "randomSigned.h"
#include "draw.h"
#include "scenes.h"
#include "texture.h"
#include "actors.h"
#include "propcalls.h"
#include "soundcalls.h"
#include "nearby.h"
#include "ballSpark.h"
#include "vertexPut.h"

void sub_A9030(Prop *p, int b, unsigned char c, unsigned char d, unsigned char e, int f, int g, int h);

static __inline float absF(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}



extern float dword_503AC0, dword_503AC4;
extern float dword_78DD10;
extern int   dword_78DD80;



void sub_201D70();
void sub_389B0();

/* a value that runs from 0 to 1 and around again */
typedef struct Slider { int part; float pos, speed; } Slider;
/* what the props that use sub_201D70 keep in Prop.data */
typedef struct ArmState {
    int   step;                 /* 0x00 */
    float yaw, pitch;           /* 0x04 degrees */
    int   moving;               /* 0x0C */
    float moved;                /* 0x10 */
    Vec3  goal;                 /* 0x14 */
    int   unk20;
    int   sliding;              /* 0x24 */
    Slider a, b;                /* 0x28, 0x34 */
} ArmState;

/* a part of the model blinks once a second */
void sub_2004E0(Prop *prop)
{
    prop->timer -= dword_4E794C * (1.0f / dword_4E8CEC);
    if (prop->timer <= 0.0f) {
        prop->obj->shownParts ^= 1;
        prop->timer = 1.0f;
    }
    if (sub_468A0(&prop->sound22C, &prop->pos, 12, 1.0f, 10.0f, 1.0f, 0))
        prop->flags018 |= 0x40;
}

void sub_200560(Prop *prop, KeyedProp *a, KeyedProp *b)
{
    prop->obj->shownParts = 0;
    if ((a->on && !b->on) || (b->on && !a->on)) {
        if (dword_503AC0 > 0.0f) {
            prop->obj->shownParts |= syncRand() & 2;
            dword_503AC0 -= dword_4E7944 * (1.0f / dword_4E8CEC);
        } else {
            prop->obj->shownParts |= 1;
        }
    } else if (a->on && b->on) {
        if (dword_503AC4 > 0.0f) {
            prop->obj->shownParts |= syncRand() & 1;
            dword_503AC4 -= dword_4E7944 * (1.0f / dword_4E8CEC);
        }
    } else {
        prop->obj->shownParts |= 3;
    }
}

void sub_200660(Prop *prop)
{
    float m[16];
    Vec3 c;

    c.x = partPoints(prop->obj->model, 0)->x;
    c.y = partPoints(prop->obj->model, 0)->y;
    c.z = partPoints(prop->obj->model, 0)->z;

    sub_151790(prop->obj->mtx + 4 * 16, c.x, c.y, c.z, 0.0f, DEG(prop->timer), 0.0f);
    sub_151790(prop->obj->mtx + 5 * 16, c.x, c.y, c.z, DEG(prop->timer), 0.0f, 0.0f);
    sub_153550(m, 0.0f - c.x, 0.0f - c.y, 0.0f - c.z);
    sub_153650(prop->obj->mtx + 4 * 16, m);
    sub_153650(prop->obj->mtx + 5 * 16, m);
    sub_153240(prop->obj->mtx + 16);
    sub_153240(prop->obj->mtx + 2 * 16);
    sub_153240(prop->obj->mtx + 3 * 16);
    sub_153240(prop->obj->mtx);
    prop->flags |= 0x200000;
}

#define SINE(x)   dword_7A38A0[(int)((x) * 325.94931f + 0.5f) & 0x7FF]
#define COSINE(x) dword_7A38A0[((int)((x) * 325.94931f + 0.5f) + 512) & 0x7FF]
#define RANDOM (syncRand() * 2.3283064e-10f)
#define SWAP_COLOUR(c) (((((c) << 16) | ((c) & 0xFF00)) << 8) | ((((c) >> 16) | ((c) & 0xFF0000)) >> 8))
#define PUT_FLOAT(v) { *g_vtxOut = (v); g_vtxOut++; }
#define PUT_INT(v)   { *(int *)g_vtxOut = (v); g_vtxOut++; }
#define NUM_SPARKS (byte_7DE455 == 10 && g_numPlayers > 1 ? 20 : 50)

static __inline void turnKeyed(KeyedProp *keyed)
{
    Prop *prop = keyed->prop;

    prop->timer += (1.0f / dword_4E8CEC) * dword_4E794C * 8.0f;
    if (prop->timer > 360.0f)
        prop->timer -= 360.0f;
    if (keyed->on)
        prop->obj->shownParts = 2;
    else
        prop->obj->shownParts = 5;
}

/* a point on the ball, from its middle */
static __inline void onBall(Vec3 *out, float pitch, float yaw)
{
    int p = (int)(pitch * 325.94931f + 0.5f);
    float *c = &dword_7A38A0[(p + 512) & 0x7FF];
    int y = (int)(yaw * 325.94931f + 0.5f);

    out->x = dword_7A38A0[y & 0x7FF] * *c * 2.85f;
    out->y = dword_7A38A0[(y + 512) & 0x7FF] * *c * 2.85f;
    out->z = dword_7A38A0[p & 0x7FF] * 2.85f;
}

static __inline void addTo(Vec3 *out, Vec3 *a, Vec3 *b)
{
    float x = a->x, y = a->y, z = a->z;

    out->x = x + b->x;
    out->y = y + b->y;
    out->z = z + b->z;
}

static __inline float lengthOf(float x, float y, float z)
{
    return ((float)sqrt(((x * x) + (y * y)) + (z * z)));
}

/* take out the part along the normal */
static __inline void alongFace(Vec3 *v, float x, float y, float z, Vec3 *normal)
{
    float along = ((x * normal->x) + (y * normal->y)) + (z * normal->z);     /* in the original's order: it goes into the speed */

    v->x = (0.0f - along) * normal->x + x;
    v->y = (0.0f - along) * normal->y + y;
    v->z = (0.0f - along) * normal->z + z;
}

/* a ball that turns and throws sparks at the walls around it; two switches decide which way.
   NONMATCHING: same size, 16 of 659 instructions, 15 without registers: where the part along the normal is taken out y and z of the speed are loaded in another
   order, as are base and index of the room's flag. The second point on the ball is a vector of its own in the PS2 demo of the same game; onBall, addTo and its name are guesses. The sums are added in the original's order: (y + z) + x for the new speed, (x + y) + z for
   the push; both orders are stated by a pair of brackets.
   Differential test: INCOMPLETE with the seeds 1, 77 and 5303 (instruction limit, none different, at most 13% executed); on 1,000 made-up valid records
   the same, 99% of the code (evidence, not a verdict) */
void sub_2007D0(Prop *prop)
{
    float turn = (1.0f / dword_4E8CEC) * dword_4E794C * 8.0f;
    KeyedProp *a = sub_B7600('PRIS');
    KeyedProp *b = sub_B7600('SECS');

    turnKeyed(a);
    turnKeyed(b);
    sub_200560(prop, a, b);
    prop->timer += turn;
    if (prop->timer > 360.0f)
        prop->timer -= 360.0f;

    if (dword_7B0CC0->roomVisible[prop->roomNum]) {
        int i;

        for (i = 0; i < NUM_SPARKS; i++) {
            BallSpark *s = &dword_75C040[i];

            s->time -= (1.0f / dword_4E8CEC) * dword_4E7944;
            if (s->time <= 0.0f) {
                Vec3 dir, at;
                Prop *hit;

                s->pitch = RANDOM * 3.1415927f - 1.5707964f;
                s->yaw = RANDOM * 6.2831855f - 3.1415927f;
                s->time = RANDOM * 5.0f;
                onBall(&dir, s->pitch, s->yaw);
                addTo(&at, &prop->pos, &dir);
                addTo(&at, &prop->centre, &at);
                at.y += SINE((prop->timer * 4.0f) * 0.017453292f) * 0.5f;
                if (prop->obj->shownParts == 3) {
                    dir.x *= 2.5f;
                    dir.y *= 2.5f;
                    dir.z *= 2.5f;
                } else if (prop->obj->shownParts == 0) {
                    dir.x *= 10.0f;
                    dir.y *= 10.0f;
                    dir.z *= 10.0f;
                } else {
                    Vec3 axis;
                    float along;

                    axis.x = 0.0f;
                    axis.y = 0.0f;
                    axis.z = -1.0f;
                    if (prop->obj->shownParts == 1)
                        axis.z = 1.0f;
                    along = ((axis.x * dir.x) + (axis.y * dir.y) + (axis.z * dir.z));
                    if (along > 0.0f) {
                        dir.x = (along * 7.5f + 2.5f) * dir.x;
                        dir.y = (along * 7.5f + 2.5f) * dir.y;
                        dir.z = (along * 7.5f + 2.5f) * dir.z;
                    } else {
                        dir.x *= 2.5f;
                        dir.y *= 2.5f;
                        dir.z *= 2.5f;
                    }
                }
                hit = sub_A7A00(prop->roomNum, &at, &dir, 0, (Vec3 *)s->pos, &s->normal, -3, 0, 0);
                if (hit) {
                    RayHit ray;
                    RoomModel *model;
                    RoomMesh *part;
                    PartFaces *faces;
                    Face *face;
                    ModelSurface *strip;
                    signed char *corner;
                    void *vertices;
                    int j;

                    rayHitGet(&ray);
                    model = (RoomModel *)hit->obj->model;
                    part = (RoomMesh *)model + (ray.part - model->numParts);
                    faces = part->faces;
                    face = &faces->faces[ray.unk10];
                    strip = &part->unk60[face->unk04 >> 6][face->strip];
                    vertices = &part->unk00[face->unk04 >> 6];
                    corner = &faces->corners[face->corners];
                    for (j = 0; j < face->numCorners; j++)
                        vtxReadPos(s->corner[j], hit->obj->model, vertices, strip, corner[j]);
                    s->numCorners = face->numCorners;
                    s->u = face->unk04 & 3;
                    s->v = (face->unk04 >> 2) & 3;
                    s->length = lengthOf(at.x - s->pos[0], at.y - s->pos[1], at.z - s->pos[2]);
                } else {
                    s->time = 0.0f;
                }
                {
                    float x, y, z, along;

                    s->velocity.x = randomSigned();
                    s->velocity.y = randomSigned();
                    s->velocity.z = randomSigned();
                    x = s->velocity.x;
                    y = s->velocity.y;
                    z = s->velocity.z;
                    along = (x * s->normal.x) + ((y * s->normal.y) + (z * s->normal.z));     /* a guess: the pair states the original's order, it goes when a plain text gives it */
                    s->velocity.x = (0.0f - along) * s->normal.x + x;
                    s->velocity.y = (0.0f - along) * s->normal.y + y;
                    s->velocity.z = (0.0f - along) * s->normal.z + z;
                }
            } else {
                Vec3 at, ball, push;
                int j, u, v;
                float *last;

                s->pitch += (RANDOM - 0.5f) * (1.0f / dword_4E8CEC) * dword_4E7944 * 0.7853982f;
                s->yaw += (RANDOM - 0.5f) * (1.0f / dword_4E8CEC) * dword_4E7944 * 0.7853982f;
                onBall(&ball, s->pitch, s->yaw);
                addTo(&at, &prop->pos, &ball);
                addTo(&at, &prop->centre, &at);
                at.y += SINE((prop->timer * 4.0f) * 0.017453292f) * 0.5f;
                sub_12B840(&at, (Vec3 *)s->pos, 1.0f);
                casingSetScale(1.0f);
                sub_12B960(0x7F5F7F6F);

                push.x = randomSigned();
                push.y = randomSigned();
                push.z = randomSigned();
                push.x = ((1.0f / dword_4E8CEC) * dword_4E7944 * 10.0f) * push.x;
                push.y = ((1.0f / dword_4E8CEC) * dword_4E7944 * 10.0f) * push.y;
                push.z = ((1.0f / dword_4E8CEC) * dword_4E7944 * 10.0f) * push.z;
                alongFace(&push, push.x, push.y, push.z, &s->normal);
                s->velocity.x += push.x;
                s->velocity.y += push.y;
                s->velocity.z += push.z;
                s->pos[0] += (1.0f / dword_4E8CEC) * dword_4E7944 * s->velocity.x;
                s->pos[1] += (1.0f / dword_4E8CEC) * dword_4E7944 * s->velocity.y;
                s->pos[2] += (1.0f / dword_4E8CEC) * dword_4E7944 * s->velocity.z;

                u = s->u;
                v = s->v;
                last = s->corner[s->numCorners - 1];
                for (j = 0; j < s->numCorners; j++) {
                    float *here = s->corner[j];
                    if ((last[u] - here[u]) * (s->pos[v] - last[v]) + (here[v] - last[v]) * (s->pos[u] - last[u]) > 0.0f)
                        s->time = 0.0f;
                    last = here;
                }
            }
        }
    }
    if (sub_468A0(&prop->sound22C, &prop->pos, 1245, 1.5f, 50.0f, 1.0f, 0))
        prop->flags018 |= 0x40;
}

/* the ball of sub_2007D0 bobs and turns; all its parts move together */
void sub_2012F0(Prop *prop)
{
    float m[16];
    Vec3 bob;

    bob.x = 0.0f;
    bob.y = (float)sin((prop->timer * 4.0f) * 0.017453292f) * 0.5f;
    bob.z = 0.0f;
    sub_153440(prop->obj->mtx + 16, prop->timer * 0.017453292f);
    if (prop->body)
        sub_165D80(prop->body, prop->obj->mtx + 16, 0);
    sub_153550(m, bob.x, bob.y, bob.z);
    sub_153650(prop->obj->mtx + 16, m);
    sub_1531D0(prop->obj->mtx + 2 * 16, prop->obj->mtx + 16);
    sub_1531D0(prop->obj->mtx + 3 * 16, prop->obj->mtx + 16);
    sub_1531D0(prop->obj->mtx + 4 * 16, prop->obj->mtx + 16);
    sub_1531D0(prop->obj->mtx, prop->obj->mtx + 16);
    sub_1531D0(prop->obj->mtx + 5 * 16, prop->obj->mtx + 16);
    sub_153240(prop->obj->mtx);
    prop->flags |= 0x200000;
}

void sub_201410(Prop *prop)
{
    Vec3 dir;

    dir.x = 0.0f;
    dir.y = -1.0f;
    dir.z = 0.0f;
    sub_EFBD0(33, 23, &prop->pos, &dir, 0, prop, 0.0f, 1);
    if (prop->body)
        bodyClearFlags(prop->body, 0x4000000);
    sub_A5CE0(prop, 3, sub_389B0);
    sub_A5CE0(prop, 2, 0);
    sub_9E720(prop, 0);
    sub_2274C0(1, 1.0f);
    sub_46A00(1264, 0.1f, 1.0f, 0.95f);
    propFree(prop);
}

static __inline float distanceSq(Vec3 *a, Vec3 *b)
{
    float x = a->x - b->x, y = a->y - b->y, z = a->z - b->z;
    return x * x + y * y + z * z;
}

void sub_2014C0(Damage *hit)
{
    Prop *prop = hit->target;

    if (((hit->type == 23 && hit->unk14 == 14) || (hit->type == -1 && hit->unk14 == -1))
        && (hit->type != -1 || (hit->attacker && hit->attacker->name == '110H')) && prop) {
        float x = (prop->centre.x + prop->pos.x) - hit->position->x;
        float y = (prop->centre.y + prop->pos.y) - hit->position->y;
        float z = (prop->centre.z + prop->pos.z) - hit->position->z;
        if (!(absf((z * z) + (y * y) + (x * x)) > 6.25f)) {
            prop->health -= hit->amount;
            if (prop->health < 0.0f) {
                sub_201410(prop);
                if (hit->attacker && hit->attacker->name == '110H')
                    propFree(hit->attacker);
            }
        }
    }
}

static __inline void slide(Slider *s)
{
    s->pos += s->speed * dword_4E794C;
    if (s->pos > 1.0f)
        s->pos -= 1.0f;
    else if (s->pos < 0.0f)
        s->pos += 1.0f;
}

static __inline void slideSetSpeed(Slider *s, float speed)
{
    s->speed = speed;
}

static __inline float signOf(float x)
{
    int bits = *(int *)&x & 0x80000000 | 0x3F800000;
    return *(float *)&bits;
}

static __inline float clampF(float x, float lo, float hi)
{
    return lo > (x > hi ? hi : x) ? lo : (x > hi ? hi : x);
}
/* a heavy arm that swings to a random place of its animation, rests there and goes on; the noise follows its speed */
void sub_2015D0(Prop *prop)
{
    float step = (1.0f / dword_4E8CEC) * dword_4E794C;
    float effort = -1.0f;
    AnimSlot *slot = &prop->obj->slot[0];
    Vec3 pos;

    pos.x = -29.47f;
    pos.y = 41.19f;
    pos.z = 253.36f;
    slot->unk34 = 0.0f;
    if (prop->timer > 0.0f) {
        prop->timer -= step;
    } else {
        float frames = g_animHeaders[slot->index]->numFrames;
        float now = slot->frame / frames;

        if (absF(now - prop->unk0CC) < 0.01f || prop->unk0D0 == 0.0f) {
            float sign = signOf(RANDOM - 0.5f);

            float goal = (RANDOM * 0.6f + 0.2f) * sign + prop->unk0CC;

            prop->unk0CC = goal - (float)floor(goal * 360.0f * (1.0f / 360.0f)) * 360.0f * (1.0f / 360.0f);
            prop->unk0D0 = absF(prop->unk0CC - now);
            prop->timer = RANDOM * 3.0f + 2.0f;
        } else {
            float speed = clampF(SINE(absF(prop->unk0CC - now) / prop->unk0D0 * 3.1415927f) * 0.45f, 0.007f, 0.09f);

            slot->frame = (mathMoveClamped(now, prop->unk0CC, speed * step, 0.0f, 1.0f)) * (frames);
            effort = (speed - 0.007f) * (1.0f / (0.09f - 0.007f));
        }
    }
    approachValue(&prop->unk0E0, effort, dword_4E794C * 0.05f);
    if (sub_468A0(&prop->sound22C, &pos, 1254, clampF(prop->unk0E0, -0.5f, 0.5f) * 4.0f, 50.0f, 1.0f, 0)) {
        sub_454B0(prop->sound22C, (prop->unk0E0 + 1.0f) * 0.5f);
        prop->flags018 |= 0x40;
    }
}

int sub_201960(Prop *prop, float limit, int dir, int step)
{
    ArmState *arm = prop->data;

    if (step != arm->step)
        return 0;
    arm->yaw += dir * (1.0f / dword_4E8CEC) * dword_4E794C * 3.5f;
    slideSetSpeed(&arm->a, dir * (1.0f / dword_4E8CEC) * 0.7f);
    slideSetSpeed(&arm->b, -dir * (1.0f / dword_4E8CEC) * 0.7f);
    slide(&arm->a);
    slide(&arm->b);
    if ((dir == 1 && arm->yaw > limit) || (dir == -1 && arm->yaw < limit))
        arm->step++;
    return 1;
}

/* the same for a step that moves the prop forward; at the end it plays a sound if wanted */
int sub_201A90(Prop *prop, float distance, int step, int loud)
{
    ArmState *arm = prop->data;
    float m[16];
    Vec3 dir;
    Vec3 v;
    float move;

    dir.x = 0.0f;
    dir.y = 0.0f;
    dir.z = 1.0f;
    if (step != arm->step)
        return 0;
    move = dword_4E794C * (1.0f / dword_4E8CEC) * 1.5f;
    slideSetSpeed(&arm->a, (1.0f / dword_4E8CEC) * 0.3f);
    slideSetSpeed(&arm->b, (1.0f / dword_4E8CEC) * 0.3f);
    slide(&arm->a);
    slide(&arm->b);
    matFromEuler(m, DEG(arm->pitch), DEG(arm->yaw), 0.0f);
    matRotateVec(m, &dir);
    if (!arm->moving) {
        v.x = dir.x * distance;
        v.y = dir.y * distance;
        v.z = dir.z * distance;
        arm->goal.x = prop->pos.x + v.x;
        arm->goal.y = prop->pos.y + v.y;
        arm->goal.z = prop->pos.z + v.z;
        arm->moving = 1;
    }
    v.x = move * dir.x;
    v.y = move * dir.y;
    v.z = move * dir.z;
    prop->pos.x += v.x;
    prop->pos.y += v.y;
    prop->pos.z += v.z;
    arm->moved += move;
    if (arm->moved > distance) {
        if (loud) {
            sub_46570(&prop->sound22C, 1.0f, 0.05f, 0);
            sub_21800(1271, sub_A5A60(prop));
        }
        arm->step++;
        arm->moving = 0;
        arm->moved = 0.0f;
    }
    return 1;
}

void sub_201CD0(Prop *prop)
{
    ArmState *arm = prop->data;

    matFromEuler(prop->obj->mtx, DEG(arm->pitch), DEG(arm->yaw), 0.0f);
    if (arm->sliding) {
        void *m = sub_151640();
        sub_153550(m, arm->a.pos, 0.0f, 0.0f);
        objSetPartAnim(prop->obj, arm->a.part, m);
        m = sub_151640();
        sub_153550(m, arm->b.pos, 0.0f, 0.0f);
        objSetPartAnim(prop->obj, arm->b.part, m);
    }
    prop->flags |= 0x200000;
}

static __inline int soundPlayLoud(int id, Vec3 *pos, float volume, float range)
{
    SoundRequest sound;

    sub_45390(&sound);
    sound.range = range;
    sound.volume = volume;
    sound.hasPos = 1;
    sound.id = id;
    sound.pos.x = pos->x;
    sound.pos.y = pos->y;
    sound.pos.z = pos->z;
    return sub_45820(&sound);
}

/* the arms and plates of a machine: left and right side, step by step */
void sub_201D70(Prop *prop)
{
    ArmState *arm;
    Prop *part;

    if (prop->sound22C >= 0)
        sub_45610(prop->sound22C, sub_A5A60(prop));
    switch (prop->setup->unk04) {
    case 'LTKB':
    case 'RTKB':
        sub_201A90(prop, 21.0f, 0, 0);
        break;
    case 'LTKF':
        sub_201960(prop, 15.0f, 1, 0);
        sub_201A90(prop, 4.0f, 1, 0);
        sub_201960(prop, 0.0f, -1, 2);
        sub_201A90(prop, 7.5f, 3, 0);
        if (prop->modelNum == 1183) {
            arm = (ArmState *)prop->data;
            if (arm->step == 4) {
                {
                float turn = (1.0f / dword_4E8CEC) * dword_4E794C * -3.5f;
                arm->pitch += turn;
                }
                if (arm->pitch < -20.0f)
                    arm->step = 5;
                part = propFindByName('LTBT');
                sub_A5CE0(part, 3, sub_201D70);
                sub_A5CE0(part, 2, sub_201CD0);
                part = propFindByName('LTBR');
                sub_A5CE0(part, 3, sub_201D70);
                sub_A5CE0(part, 2, sub_201CD0);
            }
            sub_201A90(prop, 9.0f, 4, 0);
            sub_201A90(prop, 15.0f, 5, 0);
            arm = (ArmState *)prop->data;
            if (arm->step == 6) {
                arm->pitch += (1.0f / dword_4E8CEC) * dword_4E794C * 3.5f;
                if (arm->pitch > 0.0f)
                    arm->step = 7;
            }
            sub_201A90(prop, 9.0f, 6, 0);
            sub_201A90(prop, 13.0f, 7, 0);
        } else {
            sub_201A90(prop, 9.0f, 4, 0);
        }
        break;
    case 'RTKF':
        arm = (ArmState *)prop->data;
        if (arm->step == 0) {
            {
            float turn = (1.0f / dword_4E8CEC) * dword_4E794C * -3.5f;
            arm->yaw += turn;
            }
            slideSetSpeed(&arm->a, -1 * (1.0f / dword_4E8CEC) * 0.7f);
            slideSetSpeed(&arm->b, 1 * (1.0f / dword_4E8CEC) * 0.7f);
            slide(&arm->a);
            slide(&arm->b);
            if (arm->yaw < -15.0f)
                arm->step++;
        }
        sub_201A90(prop, 8.0f, 1, 0);
        sub_201960(prop, 0.0f, 1, 2);
        sub_201A90(prop, 3.5f, 3, 0);
        if (prop->modelNum == 1181) {
            arm = (ArmState *)prop->data;
            if (arm->step == 4) {
                {
                float turn = (1.0f / dword_4E8CEC) * dword_4E794C * -3.5f;
                arm->pitch += turn;
                }
                if (arm->pitch < -20.0f)
                    arm->step = 5;
                part = propFindByName('RTBT');
                sub_A5CE0(part, 3, sub_201D70);
                sub_A5CE0(part, 2, sub_201CD0);
                part = propFindByName('RTBR');
                sub_A5CE0(part, 3, sub_201D70);
                sub_A5CE0(part, 2, sub_201CD0);
            }
            sub_201A90(prop, 9.0f, 4, 0);
            sub_201A90(prop, 15.0f, 5, 0);
            arm = (ArmState *)prop->data;
            if (arm->step == 6) {
                arm->pitch += (1.0f / dword_4E8CEC) * dword_4E794C * 3.5f;
                if (arm->pitch > 0.0f)
                    arm->step = 7;
            }
            sub_201A90(prop, 9.0f, 6, 0);
            sub_201A90(prop, 13.0f, 7, 1);
        } else {
            sub_201A90(prop, 9.0f, 4, 0);
        }
        break;
    }
}

void sub_2021B0(Action *action)
{
    Prop *prop = propFindByName(action->def->target);

    if (prop) {
        prop->sound22C = soundPlayLoud(1270, sub_A5A60(prop), 1.4f, 90.0f);
        sub_A5CE0(prop, 3, sub_201D70);
        sub_A5CE0(prop, 2, sub_201CD0);
    }
}

typedef struct Push { int name; int unk04[2]; float amount; int unk10[3]; Vec3 dir; } Push;

void sub_202260(int unused, Push *push)
{
    Prop *prop;

    if (push->name == 'INTL')
        prop = propFindByName('RTFT');
    else
        prop = propFindByName('LTFT');
    if (prop) {
        Vec3 move;

        move.x = push->dir.x * push->amount;
        move.y = push->dir.y * push->amount;
        move.z = push->dir.z * push->amount;
        prop->pos.x = prop->unk0A8.x + move.x;
        prop->pos.y = prop->unk0A8.y + move.y;
        prop->pos.z = prop->unk0A8.z + move.z;
    }
}

void sub_2022E0(Prop *prop)
{
    sub_A5820(prop, 1, 0, 0, 0, 0, 117, 127, 98, prop->unk1A4);
    prop->unk1A4 -= 3;
    if (prop->unk1A4 < 0) {
        Prop *list[3];
        int i, n;

        prop->obj->shownParts = 0;
        n = propGroupList(prop->name, list, 3);
        for (i = 0; i < n; i++)
            S32(S32(list[i]->data, 0x18), 0) &= ~0x90;
        sub_A5CE0(prop, 3, 0);
    }
}

void sub_2023A0(Damage *hit)
{
    if (hit->unk14 == 26) {
        hit->target->timer += dword_4E7944 * (1.0f / dword_4E8CEC) * 4.0f;
        if (hit->position) {
            hit->target->unk0D4.x = hit->position->x;
            hit->target->unk0D4.y = hit->position->y;
            hit->target->unk0D4.z = hit->position->z;
        }
    }
}

static __inline void soundAt(int id, Vec3 *pos)
{
    SoundRequest request;

    sub_45390(&request);
    request.hasPos = 1;
    request.id = id;
    request.pos.x = pos->x;
    request.pos.y = pos->y;
    request.pos.z = pos->z;
    sub_45820(&request);
}
static __inline float heatOf(Prop *prop)
{
    return prop->timer * 0.25f;
}

/* one of the three machines that overheat when they are shot at, sub_2023A0; it blows up when it is too hot */
void sub_202420(Prop *prop)
{
    float volume = -1.0f;
    Vec3 centre;
    int i;

    centre.x = prop->centre.x + prop->pos.x;
    centre.y = prop->centre.y + prop->pos.y;
    centre.z = prop->centre.z + prop->pos.z;
    for (i = 0; i < prop->numEmitters; i++)
        if (emitterValid(prop->emitters[i]))
            sub_10EB10(prop->emitters[i], 0.075f, 0.075f);
    if (prop->state == 0) {
        prop->timer -= (1.0f / dword_4E8CEC) * dword_4E7944;
        if (prop->timer < 0.0f)
            prop->timer = 0.0f;
        if (prop->timer > 4.0f) {
            Vec3 pos, dir;

            dir.x = 0.0f;
            dir.y = 0.0f;
            dir.z = 1.0f;
            prop->state = 1;
            prop->obj->shownParts = 0;
            switch (prop->modelNum) {
            case 1186:
                pos.x = prop->pos.x;
                pos.y = prop->pos.y + 3.8f;
                pos.z = prop->pos.z;
                break;
            case 1187:
                pos.x = prop->pos.x - 1.55f;
                pos.y = prop->pos.y + 2.3f;
                pos.z = prop->pos.z - 0.91f;
                break;
            case 1188:
                pos.x = prop->pos.x;
                pos.y = prop->pos.y + 2.95f;
                pos.z = prop->pos.z;
                break;
            }
            sub_EFBD0(1, 23, &pos, 0, 0, prop, 0.0f, 1);
            soundAt(syncRand() % 6 + 3123, &pos);
            soundAt(1248, &centre);
            sub_AD510(13, &pos, &dir, syncRand() % 10 + 10, prop->unk218, 0);
            sub_100260(0, 21, sub_1CDAE0() != 1 ? 0x80000 : 0, &pos, 0, 0.0f);
            actionStartByName(prop->name);
            ownerDisableEmitters(prop);
            volume = 1.0f;
            sub_2274C0(10, 0.0f);
        } else {
            if (prop->timer > 0.0f) {
                unsigned char glow = (unsigned int)((prop->timer * 0.25f) * 63.0f);

                sub_A9030(prop, 3, glow >> 2, glow >> 2, glow, 0, 0, 0);
            }
            prop->obj->shownParts = 1;
            volume = prop->timer * 0.25f + 1.0f;
            if (RANDOM < (1.0f / dword_4E8CEC) * (prop->timer * 0.25f) * dword_4E794C * 7.0f)
                soundAt((int)(RANDOM * 3.0f + 0.5f) + 1249, &centre);
        }
    }
    if (sub_468A0(&prop->sound22C, &centre, 1247, volume, 15.0f, 1.0f, 0))
        prop->flags018 |= 0x40;
}

/* a machine that is getting hot: a waving ribbon of light round it and a glow */
void sub_202890(Prop *prop)
{
    if (prop->state == 0 && prop->timer > 0.0f) {
        float heat = prop->timer * 0.25f;
        float u = RANDOM;
        float v = RANDOM;
        float phase = sub_153890() * (1.0f / dword_4E8CEC) * heat * 2.0f;
        Vec3 side, out, pos, corner;
        float bright, upper, lower, lowerY, upperY, shift;
        unsigned int glow;
        int i;

        side.x = 1.0f;
        side.y = 0.0f;
        side.z = 0.0f;
        out.x = 0.0f;
        out.y = 0.0f;
        out.z = 1.0f;
        bright = MIN(1.0f, heat * 2.0f);
        glow = (unsigned int)(bright * 127.0f) & 0xFF | 0x3F3F7F00;
        upper = 0.0f;
        lower = 0.0f;
        lowerY = 0.0f;
        upperY = 0.0f;
        shift = 0.0f;
        switch (prop->modelNum) {
        case 1186:
            upper = 3.66f;
            lower = 3.23f;
            lowerY = 0.5f;
            upperY = 2.8f;
            break;
        case 1187:
            side.x = 0.0f;
            side.y = 0.0f;
            side.z = 1.0f;
            out.x = 1.0f;
            out.y = 0.0f;
            out.z = 0.0f;
            shift = 3.3649998f;
            upper = 5.53f;
            lower = 5.97f;
            lowerY = 0.42f;
            upperY = 2.77f;
            break;
        case 1188:
            upper = 4.0f;
            lower = 4.0f;
            lowerY = 0.4f;
            upperY = 2.89f;
            break;
        }
        pos.x = prop->unk0D4.x;
        pos.y = prop->unk0D4.y;
        pos.z = prop->unk0D4.z;
        matRotateVec(prop->matrix, &side);
        matRotateVec(prop->matrix, &out);
        sub_19D70(2);
        sub_19650(2);
        sub_1CD90(2, 146, 0, 20, texGetId(822));
        for (i = 0; i < 10; i++) {
            float along = i * (1.0f / 9.0f);
            float middle = along - 0.5f;
            unsigned char alpha = (unsigned int)((1.0f - absF(middle) * 2.0f) * heat * 127.0f);
            unsigned int colour;
            float w = 0.0f - middle * lower;
            float *wave = &COSINE((along + phase) * 6.2831855f);
            float o = *wave * heat * 0.4f;

            corner.x = w * side.x + prop->pos.x;
            corner.y = w * side.y + prop->pos.y;
            corner.z = w * side.z + prop->pos.z;
            corner.x += o * out.x;
            corner.y += o * out.y;
            corner.z += o * out.z;
            corner.y += lowerY;
            corner.z += shift;
            PUT_FLOAT(corner.x);
            PUT_FLOAT(corner.y);
            PUT_FLOAT(corner.z);
            colour = alpha | 0xE0FE9800;
            PUT_INT(SWAP_COLOUR(colour));
            PUT_FLOAT(along * 2.0f + u);
            PUT_FLOAT(v);
            w = 0.0f - middle * upper;
            o = *wave * heat * 0.4f;
            corner.x = w * side.x + prop->pos.x;
            corner.y = w * side.y + prop->pos.y;
            corner.z = w * side.z + prop->pos.z;
            corner.x += o * out.x;
            corner.y += o * out.y;
            corner.z += o * out.z;
            corner.y += upperY;
            corner.z += shift;
            PUT_FLOAT(corner.x);
            PUT_FLOAT(corner.y);
            PUT_FLOAT(corner.z);
            colour = alpha | 0xE0FE9800;
            PUT_INT(SWAP_COLOUR(colour));
            PUT_FLOAT(along * 2.0f + u);
            PUT_FLOAT(v + 2.0f);
        }
        sub_1D380();
        sub_1CD90(2, 146, 0, 4, texGetId(656));
        corner.x = pos.x - dword_7B0CC0->unk370.x * 1.5f;
        corner.y = pos.y - dword_7B0CC0->unk370.y * 1.5f;
        corner.z = pos.z - dword_7B0CC0->unk370.z * 1.5f;
        corner.x += dword_7B0CC0->unk364.x * 1.5f;
        corner.y += dword_7B0CC0->unk364.y * 1.5f;
        corner.z += dword_7B0CC0->unk364.z * 1.5f;
        PUT_FLOAT(corner.x);
        PUT_FLOAT(corner.y);
        PUT_FLOAT(corner.z);
        PUT_INT(SWAP_COLOUR(glow));
        PUT_FLOAT(0.0f);
        PUT_FLOAT(1.0f);
        corner.x += dword_7B0CC0->unk370.x * 3.0f;
        corner.y += dword_7B0CC0->unk370.y * 3.0f;
        corner.z += dword_7B0CC0->unk370.z * 3.0f;
        PUT_FLOAT(corner.x);
        PUT_FLOAT(corner.y);
        PUT_FLOAT(corner.z);
        PUT_INT(SWAP_COLOUR(glow));
        PUT_FLOAT(1.0f);
        PUT_FLOAT(1.0f);
        corner.x = pos.x - dword_7B0CC0->unk370.x * 1.5f;
        corner.y = pos.y - dword_7B0CC0->unk370.y * 1.5f;
        corner.z = pos.z - dword_7B0CC0->unk370.z * 1.5f;
        corner.x -= dword_7B0CC0->unk364.x * 1.5f;
        corner.y -= dword_7B0CC0->unk364.y * 1.5f;
        corner.z -= dword_7B0CC0->unk364.z * 1.5f;
        PUT_FLOAT(corner.x);
        PUT_FLOAT(corner.y);
        PUT_FLOAT(corner.z);
        PUT_INT(SWAP_COLOUR(glow));
        PUT_FLOAT(0.0f);
        PUT_FLOAT(0.0f);
        corner.x += dword_7B0CC0->unk370.x * 3.0f;
        corner.y += dword_7B0CC0->unk370.y * 3.0f;
        corner.z += dword_7B0CC0->unk370.z * 3.0f;
        PUT_FLOAT(corner.x);
        PUT_FLOAT(corner.y);
        PUT_FLOAT(corner.z);
        PUT_INT(SWAP_COLOUR(glow));
        PUT_FLOAT(1.0f);
        PUT_FLOAT(0.0f);
        sub_1D380();
    }
}

void sub_203190(Prop *prop)
{
    if (prop->timer > 0.0f) {
        Vec3 up;

        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        prop->timer -= dword_4E7944 * (1.0f / dword_4E8CEC);
        if (prop->timer <= 0.0f) {
            propFree(prop);
            actionStartByName('PWCR');
            sub_EFBD0(37, 23, &prop->hitPos, &up, 0, 0, 0.0f, 1);
            sub_EFBD0(38, 23, &prop->hitPos, &up, 0, 0, 0.0f, 1);
        }
    }
}

void sub_203250(Damage *hit)
{
    RayHit ray;

    rayHitGet(&ray);
    if (hit->position && hit->unk0C && hit->unk0C->modelNum == 1169 && ray.part == 1) {
        dword_78DD10 = 1.5707964f - (float)atan2(hit->position->x - 20.4f, hit->position->z - 164.9f);
        dword_78DD10 -= (hit->position->y - 38.6f) * 3.3963163f;
        dword_78DD80 = (int)((hit->position->y - 38.6f) * 12.972973f);
        hit->target->timer = 0.5f;
        hit->target->hitPos.x = hit->position->x;
        hit->target->hitPos.y = hit->position->y;
        hit->target->hitPos.z = hit->position->z;
        sub_218D0(1262, 1.2f);
    }
}

/* a band that winds six times round the core of the level and is brightest where it was shot last, sub_2023A0 */
void sub_2035D0(void)
{
    Vec3 pos, d;
    float angle;
    int first;
    Prop *core;

    pos.x = 20.4f;
    pos.y = 38.6f;
    pos.z = 164.9f;
    angle = dword_78DD10;
    first = dword_78DD80;
    core = propFindByName('CORE');
    if (core && !(core->timer <= 0.0f)) {
        float width = core->timer * 2.0f;
        float sharp;
        int i;

        width = width < 1.0f ? width : 1.0f;
        sharp = 1.0f - width;
        sub_19650(2);
        sub_19D70(2);
        sub_1CD90(2, 146, 0, 288, texGetId(0));
        angle = (int)(angle * 3.8197186f) * 0.2617994f;
        for (i = 0; i < 144; i++) {
            Vec3 inner, outer;
            float dark = absF((i - first) * (1.0f / 144.0f));

            dark *= 1.0f / sharp;
            dark = dark < 1.0f ? dark : 1.0f;
            d.x = COSINE(angle) * 1.3f;
            d.z = SINE(angle) * 1.3f;
            inner.x = d.x + pos.x;
            inner.y = pos.y;
            inner.z = d.z + pos.z;
            putVec(&inner);
            if (i == 0 || i == 143) {
                PUT_INT(0xFFFFFF);
            } else {
                unsigned int colour = (unsigned int)((1.0f - dark) * 127.0f) & ~0x80;

                PUT_INT(SWAP_COLOUR(colour));
            }
            PUT_FLOAT(0.0f);
            PUT_FLOAT(0.0f);
            d.y = (pos.y - (38.6f + 5.55f)) * 0.1f;
            outer.x = d.x * (10.0f / 1.3f) + pos.x;
            outer.y = d.y * (10.0f / 1.3f) + pos.y;
            outer.z = d.z * (10.0f / 1.3f) + pos.z;
            putVec(&outer);
            PUT_INT(0xFFFFFF);
            PUT_FLOAT(0.0f);
            PUT_FLOAT(0.0f);
            pos.y += 11.1f / 144.0f;
            angle += 0.2617994f;
        }
        sub_1D380();
    }
}
