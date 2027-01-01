#include <string.h>
#include <math.h>
#include "system.h"
#include "scripts.h"
#include "actors.h"
#include "level.h"
#include "loadList.h"
#include "maths.h"
#include "sound.h"
#include "game.h"
#include "physics.h"
#include "rooms.h"
#include "effects.h"
#include "weapons.h"
#include "cpu.h"
#include "random.h"
#include "../d/projectile.h"
#include "blast.h"
#include "scenes.h"
#include "spawn.h"
#include "chrcalls.h"
#include "menu.h"
#include "hits.h"
#include "propcalls.h"
#include "drawcalls.h"
#include "gamecalls.h"
#include "worldcalls.h"
#include "contact.h"

extern CsPak unk_4FE568[8], unk_4FE628[8];
extern Vec3 unk_4FEA40, unk_75BC14;
extern float flt_4FE460[];
void bgSetRoomFlags(int room, unsigned short flags);
void sub_1E8BD0(void *objective, int event);
void sub_256040(Prop *prop, void *projectile);
void sub_227BE0(void *p, int size);
void sub_227C00(void);
void sub_2532D0(void *objective, int event);

/* Level scripts, 0x1DE4C0 to 0x1E8FF0. One source file in the original: dword_75BC04 is a file-private variable of all
   its functions (0x1E4A10 only matches with a static one). */

static LevelProps *dword_75BC04;
void  sub_1E0990(void);

/* what level 4 keeps at a checkpoint (0x1E9CC0 names its place and its 120 bytes): sub_227C00 clears it, sub_227C90 copies
   it away and sub_227D60 back. The original names neither unk0C nor unk1C */
typedef struct Rec75B628 {
    int mover;                 /* 0x00: state of the mover 'DRAW'; 0x80 when the prop of 'B_DB' has a body (sub_1E4740) */
    int hatches;               /* 0x04: hatchBits() */
    int unk08;                 /* 0x08: bits 1, 2: 'POR1', 'POR2'; 4, 8: unk65C, unk660 of the level (sub_1E4660) */
    int unk0C;
    int unk10;                 /* 0x10: 1 once 'CMDR' was hit (sub_1E4030) */
    int unk14;                 /* 0x14: 1 once animation 2831 of 'CPTA' has come to its place (sub_1E40D0) */
    int doors;                 /* 0x18: doorBits() */
    int unk1C[23];
} Rec75B628;
static Rec75B628 dword_75B628;
extern Vec3  unk_4FE710[13][2];
extern EmitterDef unk_75B558;
extern ParticleDef unk_75B910, unk_75BAF8;
extern CameraDef unk_4FE4A0[1];
extern int   dword_4FE700[3];          /* the parts of the three fingers of the grab */
int   sub_9E960(Prop *a, Prop *b);

extern EmitterDef dword_75B6A0, dword_75B770, dword_75B840, dword_75BA20;
extern int   unk_4FEA58[];

void  sub_1DFA60(Prop *prop);
void  sub_1DF370(Prop *prop);
void  sub_1E1740(KeyedProp *spawn, Prop *user);
void  sub_1E1860(int joint, int body);
void  sub_1E77E0(Prop *prop);
void  sub_1DF8E0(Prop *prop);
void  sub_1DF970(Prop *prop);
int   sub_2533E0(void);
void  sub_1E8210(Prop *);
int   propGetTarget(Prop *);
int   sub_228010(int *);

static float dword_75BC08;
extern ParticleDef unk_7B0760, unk_75BB80, unk_75B998, unk_75B4D0;
extern Vec3  dword_4FE6E8;                                        /* the camera of the crane: added to its place, */
static float dword_4FE6F4[3] = { 0.0f, -3.0f, -2.0f };          /* and to its direction (guess) */

static __forceinline void normalize(Vec3 *v)
{
    float lenSq = v->x * v->x + v->y * v->y + v->z * v->z;

    if (lenSq > 0.0000001f) {
        float s = divSqrt(1.0f, lenSq);

        v->x *= s;
        v->y *= s;
        v->z *= s;
    }
}

#define DISTSQ(a, b) (((a)->x - (b)->x) * ((a)->x - (b)->x) + ((a)->y - (b)->y) * ((a)->y - (b)->y) + ((a)->z - (b)->z) * ((a)->z - (b)->z))
void  sub_277690(Prop *prop, int name);
extern Emitter *dword_78F22C;

/* point n of a part of a model */
static __inline Vec3 *modelPoint(struct ObjModel *model, int part, int n)
{
    return PART_POINTS(model, part) + n;
}

static __inline float tickLength(void)
{
    float dt = 1.0f / dword_4E8CEC;
    dt *= dword_4E7944;
    return dt;
}

void  sub_1E2B80(void);
void  sub_1E5EB0(Prop *prop);
void  sub_234B50(Prop *prop);
void  ownerRandomiseEmitters(Prop *prop);
extern int   dword_4FEA1C[5], dword_4FEA30;
extern Vec3  dword_4FEA34[];
static int   dword_75BC0C, dword_75BC10;
int   sub_21860(int sound, int delay, float volume);
float emitterTime(Emitter *e);

static __inline Prop *propOf(unsigned int *id)
{
    unsigned int n = *id;

    if (n) {
        Prop *prop = &g_props[n >> 22];

        if (prop->id == n)
            return prop;
        *id = 0;
    }
    return 0;
}

/* an actor of the cutscene changes his weapon when his animation gets to the place (guess) */
static __forceinline void swapWeapon(int name, int anim, int anim2)
{
    Prop *prop = sub_163730(name);

    if (prop && sub_61570(prop, 1)) {
        AnimSlot *slot = modelGetAnimSlot(prop);

        if (S32(slot, 0) == anim) {
            Chr *chr = prop->chr;

            chr->unk094 = 0;
            U8(chr, 0x57C) = 0;
        }
        if (S32(slot, 0) == anim2) {
            Chr *chr = prop->chr;

            chr->unk094 = 48;
            U8(chr, 0x54C) = 0;
        }
    }
}

static Emitter *dword_75BAEC, *dword_75BAF0;    /* steam at both sides of the hatch (guess) */
int   emitterRunning(Emitter *e);
void  sub_22BDF0(int model, Vec3 *pos);
typedef struct PlanePiece { int model; int weight; } PlanePiece;      /* a piece a plane breaks into; 8 bytes */
extern PlanePiece dword_4FE848[5], dword_4FE870[5];
Prop *sub_A6FD0(int model, Vec3 *pos, Vec3 *rot, int arg, void *setup);
#define SUM_A(x, y, z) ((x) * (x) + (y) * (y) + (z) * (z))
#define DIST_A(a, b) SUM_A((a).x - (b).x, (a).y - (b).y, (a).z - (b).z)
static void sub_1E0A70(Prop *prop);
void sub_1E20B0(Prop *prop);

static __inline void vecAdd(Vec3 *out, Vec3 *a, Vec3 *b)
{
    out->x = a->x + b->x;
    out->y = a->y + b->y;
    out->z = a->z + b->z;
}

/* seconds since the last tick */
static __inline float tickSeconds(void)
{
    float dt = 1.0f / dword_4E8CEC;
    dt *= dword_4E794C;
    return dt;
}

/* point of a model by part << 16 | point */
static __inline Vec3 *modelNumPoint(struct ObjModel *model, int n)
{
    return PART_POINTS(model, n >> 16) + (n & 0xFFFF) * 2;
}

void sub_1DE4C0(Prop *prop)
{
    if (prop->modelNum == 171) {
        prop->obj->shownParts = 3;
        sub_9E720(prop, sub_BD190);
        prop->health = prop->maxHealth = 2.0f;
        prop->unk1DC = 0.5f;
    }
}

void sub_1DE520(void)
{
    sub_3445E0(dword_75BC04->timer, 0.5f);
}

void sub_1DE540(void)
{
    sub_341A10(dword_75BC04->timer, 0.5f);
}

int sub_1DE560(void)
{
    return propFindByName('DRAW')->mover->state == 0;
}

void sub_1DE580(Prop *prop)
{
    prop->unk1C0.x = 3.43418002f;
    prop->unk1C0.y = 4.4383550f;
    prop->unk1C0.z = 5.1678572f;
    prop->centre.x = -0.83052200f;
    prop->centre.y = 0.426290005f;
    prop->centre.z = -4.4068990f;
}

/* start the four emitters of the machine; user: shown to him, too */
static void sub_1DE5F0(Prop *user)
{
    Prop *prop;
    BreakData *data;
    Vec3 *pos[4];
    Vec3 up, down;
    int i;

    sub_227740(0);
    prop = sub_227980(dword_78CED0, 596, 0);
    data = prop->data;
    prop->flags |= 0x4000000;
    S32(data, 0xAC) = 1;
    dword_75BC04->unk654 = 1;
    pos[0] = sub_877C0(65, 6);
    pos[1] = sub_877C0(65, 7);
    pos[2] = sub_877C0(65, 8);
    pos[3] = sub_877C0(65, 9);
    up.x = 0.0f;
    up.y = 0.0f;
    up.z = 1.0f;
    down.x = 0.0f;
    down.y = 0.0f;
    down.z = -1.0f;
    for (i = 0; i < 4; i++) {
        if (emitterValid(data->emitters[i]))
            emitterEnable(data->emitters[i]);
        else
            sub_111AE0(&data->emitters[i], &dword_75BC04->unk0CC, 0, pos[i], i < 2 ? &down : &up);
    }
    if (user && user->player) {
        prop = propFindByName('SUBM');
        if (prop && prop->mover->speed < 0.02f) {
            CameraDef *camera = sub_C6100('RSUB');
            Vec3 **path = (Vec3 **)camera->unkA8;

            path[0][0].y = prop->pos.y + 4.3f;
            path[0][2].z = prop->pos.y + 6.0f;
            sub_D4B00(user->player, camera, 0, 0, 11, 0);
        }
    }
}

void sub_1DE790(Prop *prop)
{
    sub_1DE5F0(0);
}

/* can the prop see the other one, within 25 units in front of it? */
int sub_1DE7A0(Prop *prop, Prop *target)
{
    if (!dword_6D6128) {
        Vec3 axis, to, dir, n;
        float m[16];
        float lenSq;

        to.x = target->pos.x;
        to.y = (syncRand() * (1.0f / 4294967296.0f)) * 0.5f + target->pos.y + 1.0f;
        to.z = target->pos.z;
        dir.x = to.x - prop->pos.x;
        dir.y = to.y - (prop->pos.y + 0.5f);
        dir.z = to.z - prop->pos.z;
        lenSq = dir.x * dir.x + dir.y * dir.y + dir.z * dir.z;
        if (lenSq < 625.0f) {
            float s;

            axis.x = -1.0f;
            axis.y = 0.0f;
            axis.z = 0.0f;
            s = 1.0f / (float)sqrt(lenSq);
            n.x = s * dir.x;
            n.y = s * dir.y;
            n.z = s * dir.z;
            sub_153440(m, DEG(prop->heading));
            matRotateVec(m, &axis);
            if (n.x * axis.x + n.y * axis.y + n.z * axis.z > 0.9f && absf((float)(n.y < 0.2f)) != 0.0f) {
                int flags = prop->flags;
                Prop *seen;

                prop->flags = flags & ~0x60;
                seen = sub_88C60(prop->roomNum, &prop->pos, &dir, 0, 0, 0, 0, 1, 1, 0);
                prop->flags = flags;
                if (seen == target)
                    return 1;
            }
        }
    }
    return 0;
}

/* the hatch falls shut (guess); steam comes out at both sides until it lies still */
void sub_1DFA60(Prop *prop)
{
    Vec3 *place = sub_877C0(15, 0);
    Vec3 up, at, move;

    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    prop->unk0C8 += (-10.0f - prop->unk0C8) * 0.05f;
    prop->unk032 = 2;
    prop->pos.y += (-0.02f - (prop->pos.y - place->y)) * 0.05f;
    prop->pos.x = (syncRand() * 2.3283064e-10f) * prop->unk0C8 * 0.001f + prop->unk0A8.x;
    prop->pos.z = (syncRand() * 2.3283064e-10f) * prop->unk0C8 * 0.001f + prop->unk0A8.z;
    if (absf(prop->unk0C8 - -10.0f) < 0.1f) {
        Vec3 dir;
        KeyedProp *keyed;

        dir.x = 0.0f;
        dir.y = 0.5f;
        dir.z = -0.86603f;
        keyed = sub_B7600('WLFT');
        at.x = FIELD(Prop *, keyed, 8)->pos.x;
        at.y = FIELD(Prop *, keyed, 8)->pos.y;
        at.z = FIELD(Prop *, keyed, 8)->pos.z;
        at.x += FIELD(Prop *, keyed, 8)->centre.x;
        at.y += FIELD(Prop *, keyed, 8)->centre.y;
        at.z += FIELD(Prop *, keyed, 8)->centre.z;
        sub_111AE0(0, &dword_75BC04->unk3F0, 0, &at, &dir);
        emitterHandleInit(&dword_75BAEC);
        emitterHandleInit(&dword_75BAF0);
        sub_A5CE0(prop, 3, 0);
    } else if (!emitterValid(dword_75BAEC)) {
        Vec3 *point = partPoints(prop->obj->model, 0);

        at.x = point->x;
        at.y = point->y;
        at.z = point->z;
        emitterHandleInit(&dword_75BAEC);
        emitterHandleInit(&dword_75BAF0);
        move.x = at.x * 0.5555556f + prop->pos.x;
        at.y -= 0.02f;
        move.y = prop->pos.y + at.y;
        move.z = prop->pos.z;
        vecAdd(&at, &prop->centre, &move);
        sub_111AE0(&dword_75BAEC, &dword_75BC04->unk36C, 0, &at, &up);
        sub_111AE0(&dword_75BAF0, &dword_75BC04->unk36C, 0, &at, &up);
        prop->flags018 |= 2;
    } else {
        Vec3 *point = partPoints(prop->obj->model, 0);

        at.x = point->x;
        at.y = point->y;
        move.x = at.x * 0.5555556f + prop->pos.x;
        at.y -= (0.02f - (prop->unk0C8 * 0.017453292f) * 1.5f);
        move.y = prop->pos.y + at.y;
        move.z = (prop->pos.z + 0.72f);
        vecAdd(&at, &prop->centre, &move);
        sub_10EB90(dword_75BAEC, prop->unk0C8 * -0.1f);
        emitterSetPos(dword_75BAEC, &at);
        at.x = point->x;
        at.y = point->y;
        move.x = at.x * 0.5555556f + prop->pos.x;
        at.y -= (0.02f - (prop->unk0C8 * 0.017453292f) * 1.5f);
        move.y = prop->pos.y + at.y;
        move.z = (prop->pos.z - 0.74f);
        vecAdd(&at, &prop->centre, &move);
        sub_10EB90(dword_75BAF0, prop->unk0C8 * -0.1f);
        emitterSetPos(dword_75BAF0, &at);
        prop->flags018 |= 2;
    }
}

/* is a player near the window while the door is shut? The captain says something the first time (guess) */
int sub_1DFF20(void)
{
    int near = 0;
    int i;

    if (!sub_B0F60(sub_B2350('WLDR'))) {
        Prop *prop = propFindByName('WNLF');

        for (i = 0; i < g_numPlayers; i++) {
            Chr *chr = dword_7A3580[i];
            Vec3 at;

            at.x = prop->centre.x + prop->pos.x;
            at.y = prop->centre.y + prop->pos.y;
            at.z = prop->centre.z + prop->pos.z;
            if (DISTSQ((Vec3 *)&chr->prop->player->unk0A8, &at) < 0.7f)
                near = 1;
        }
        if (near && !dword_75BC04->spoken) {
            Prop *captain = sub_163730('CPTA');

            if (captain) {
                sub_277690(captain, 'ONWL');
                dword_75BC04->spoken = 1;
            }
        }
    }
    return near;
}

void sub_1E01F0(void)
{
    SoundRequest sound;
    Prop *prop = propFindByName('WNLF');

    prop->mover->state = 1;
    if (prop->sound22C < 0) {
        sub_45390(&sound);
        sound.id = 839;
        prop->sound22C = sub_45820(&sound);
    }
}

void sub_1E0250(void)
{
    Prop *prop = propFindByName('WNLF');
    Mover *data = prop->mover;
    Vec3 *pos = sub_877C0(15, 0);

    data->state = 0;
    data->pos = 1.0f;
    prop->pos.x = pos->x;
    prop->pos.y = pos->y;
    prop->pos.z = pos->z;
}

/* two wheels that turn against each other, by the height of the prop or all the time */
void sub_1E02A0(Prop *prop)
{
    float m[16];
    float angle;
    Vec3 *point;

    sub_153240(prop->obj->mtx);
    if (prop->unk0C8 == 0.0f)
        angle = (prop->pos.y - prop->unk0AC) * 7.142857f;
    else
        angle = sub_153890() * 0.05f;
    point = partPoints(prop->obj->model, 0);
    sub_153550(prop->obj->mtx + 16, point->x, point->y, point->z);
    sub_153490(m, 0.0f - angle);
    sub_153650(prop->obj->mtx + 16, m);
    sub_153550(m, 0.0f - point->x, 0.0f - point->y, 0.0f - point->z);
    sub_153650(prop->obj->mtx + 16, m);
    point = partPoints(prop->obj->model, 0) + 2;
    sub_153550(prop->obj->mtx + 48, point->x, point->y, point->z);
    sub_153490(m, angle);
    sub_153650(prop->obj->mtx + 48, m);
    sub_153550(m, 0.0f - point->x, 0.0f - point->y, 0.0f - point->z);
    sub_153650(prop->obj->mtx + 48, m);
    sub_1531D0(prop->obj->mtx + 64, prop->obj->mtx + 48);
    sub_1531D0(prop->obj->mtx + 32, prop->obj->mtx + 16);
    sub_153240(prop->obj->mtx + 80);
    prop->flags |= 0x200000;
}

void sub_1E0490(void)
{
    int i;

    for (i = 0; i < 13; i++) {
        sub_111AE0(0, &unk_75B910, 0, &unk_4FE710[i][0], &unk_4FE710[i][1]);
        sub_10E660(randf() * 3.0f);
    }
}

#define RANDOM() (syncRand() * 2.3283064e-10f)

/* flames for half a minute; 1 when it is over */
int sub_1E04F0(void)
{
    Vec3 pos, up;
    float dt;

    pos.x = -17.85f;
    pos.y = -5.07f;
    pos.z = 50.44f;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    if (dword_75BC04->unk768 == 30.0f && dword_4E7944)
        sub_111AE0(0, &dword_78E260, 0x1000, &pos, &up);
    dt = 1.0f / dword_4E8CEC;
    dword_75BC04->unk764 -= dt * dword_4E794C;
    dt = 1.0f / dword_4E8CEC;
    dword_75BC04->unk768 -= dt * dword_4E794C;
    if (dword_75BC04->unk764 <= 0.0f) {
        Vec3 dir;
        Projectile *p;

        dir.x = RANDOM() - 0.5f;
        dir.y = 1.0f;
        dir.z = RANDOM() - 0.5f + 0.5f;
        normalize(&dir);
        dword_75BC04->unk764 = 0.2f + RANDOM() * 0.2f + (1.0f - dword_75BC04->unk768 / 30.0f);
        p = sub_EA9C0(41, &pos, &dir, 0.2f, 0, 0, 0, 0, 83, 0, -1, 0.0f);
        S32(p, 4) = 1;
        sub_E10E0(p, RANDOM() - 0.5f + 2.0f);
    }
    return dword_75BC04->unk768 <= 0.0f;
}

/* something with a trail that falls into the water and fades; unk1A4 counts down in ticks */
void sub_1E07B0(Prop *prop)
{
    BreakData *data = prop->data;
    Vec3 *at = (Vec3 *)sub_1679D0(prop->body);
    Vec3 *speed = (Vec3 *)sub_1679F0(prop->body);
    Vec3 pos;

    pos.x = prop->pos.x;
    pos.y = prop->pos.y;
    pos.z = prop->pos.z;
    prop->unk1A4 -= dword_4E7944;
    if (prop->data) {
        Vec3 up;

        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        if (!emitterValid(data->emitters[0])) {
            sub_111AE0(&data->emitters[0], &unk_75BAF8, 0, &pos, &up);
        } else {
            emitterSetPos(data->emitters[0], &pos);
            if (speed->x * speed->x + speed->y * speed->y + speed->z * speed->z < 1.0f)
                emitterDisable(data->emitters[0]);
            else
                emitterEnable(data->emitters[0]);
        }
    }
    if (at->y < -50.0f && prop->flags & 1) {
        sub_EFBD0(25, 0, at, 0, 0, 0, 0.0f, 1);
        prop->flags &= ~1;
        if (data)
            sub_10EB90(data->emitters[0], 0.0f);
    } else if (at->y < -150.0f) {
        propFree(prop);
    } else if (prop->unk1A4 < 0) {
        if (prop->unk1A4 > -dword_4E8CEC)
            objSetTint(prop->obj, 15, -1, -1, ((float)prop->unk1A4 / dword_4E8CEC + 1.0f) * 127.0f);
        else
            propFree(prop);
    }
}

/* -1 to 1 in each direction */
static __forceinline void vecRandom(Vec3 *v)
{
    v->x = (randomFloat() - 0.5f) * 2.0f;
    v->y = (randomFloat() - 0.5f) * 2.0f;
    v->z = (randomFloat() - 0.5f) * 2.0f;
}

/* one of the cranes (guess): shakes and turns at random while its emitter runs, otherwise it goes back to its place */
void sub_1E0E20(Prop *prop)
{
    Mover *data = prop->mover;
    Vec3 *point = partPoints(prop->obj->model, 0);
    Vec3 dir, axis, shake;
    float m[16];
    int i, camera;
    float x, y, z, k;

    dir.x = -1.0f;
    dir.y = 0.0f;
    dir.z = 0.0f;
    axis.x = 0.0f;
    axis.y = 1.0f;
    axis.z = 0.0f;
    sub_153440(m, prop->heading * 0.017453292f);
    matRotateVec(m, &dir);
    sub_1536E0(prop->matrix, prop->heading * 0.017453292f, &axis, point);
    camera = S32(dword_7B0CC0, 0x2A0);
    if (camera == 4 && prop->state == 1) {
        for (i = 0; i < prop->numEmitters; i++)
            sub_10EB90(prop->emitters[i], 0.0f);
        return;
    }
    if (prop->state == 1) {
        for (i = 0; i < prop->numEmitters; i++)
            sub_10EB90(prop->emitters[i], 1.0f);
    }
    if (prop->emitters && emitterRunning(prop->emitters[0])) {
        shake.x = ((syncRand() * 2.3283064e-10f) - 0.5f) * 2.0f;
        shake.y = ((syncRand() * 2.3283064e-10f) - 0.5f) * 2.0f;
        shake.z = ((syncRand() * 2.3283064e-10f) - 0.5f) * 2.0f;
        shake.x *= 0.3f;
        shake.y *= 0.3f;
        shake.z *= 0.3f;
        dir.x += shake.x;
        dir.y += shake.y;
        dir.z += shake.z;
        prop->pos.x = prop->unk0A8.x;
        prop->pos.y = prop->unk0A8.y;
        prop->pos.z = prop->unk0A8.z;
        data->unk50 = 0.0f;
        switch (prop->name) {
        case 'CANL':
            prop->unk0C4 = ((syncRand() * 2.3283064e-10f) - 0.5f) * 22.0f - 60.0f;
            break;
        case 'CANN':
            prop->unk0C4 = ((syncRand() * 2.3283064e-10f) - 0.5f) * 22.0f;
            break;
        case 'CANR':
            prop->unk0C4 = ((syncRand() * 2.3283064e-10f) - 0.5f) * 5.5f + 55.0f;
            break;
        case 'CNR2':
            prop->unk0C4 = ((syncRand() * 2.3283064e-10f) - 0.5f) * 22.0f - 20.0f;
            break;
        case 'CNL2':
            prop->unk0C4 = ((syncRand() * 2.3283064e-10f) - 0.5f) * 22.0f + 20.0f;
            break;
        }
    } else {
        data->unk50 += dword_4E7940 * 0.01f;
        if (data->unk50 > 0.5f)
            data->unk50 = 0.5f;
        x = prop->unk0A8.x;
        y = prop->unk0A8.y;
        z = prop->unk0A8.z;
        prop->pos.x = x;
        prop->pos.y = y;
        prop->pos.z = z;
        k = data->unk50;
        shake.x = k * dir.x;
        shake.y = k * dir.y;
        shake.z = k * dir.z;
        x += shake.x;
        y += shake.y;
        z += shake.z;
        prop->pos.x = x;
        prop->pos.y = y;
        prop->pos.z = z;
    }
    if (prop->heading > prop->unk0C4 + 0.05f)
        prop->heading -= dword_4E7940 * 0.05f;
    else if (prop->heading < prop->unk0C4 - 0.05f)
        prop->heading += dword_4E7940 * 0.05f;
    else
        prop->heading = prop->unk0C4;
}

/* splashes(?) on a wide surface, while the view is in one of these rooms */
void sub_1E12C0(void)
{
    if (dword_7B0CC0 && (dword_7B0CC0->room == 72 || dword_7B0CC0->room == 73 || dword_7B0CC0->room == 74 || dword_7B0CC0->room == 75 ||
                         dword_7B0CC0->room == 77 || dword_7B0CC0->room == 81 || dword_7B0CC0->room == 82)) {
        dword_75BC08 -= (1.0f / dword_4E8CEC) * dword_4E7944;
        if (dword_75BC08 < 0.0f) {
            Vec3 pos, up;

            up.x = 0.0f;
            up.y = 1.0f;
            up.z = 0.0f;
            vecRandom(&pos);
            pos.x *= 150.0f;
            pos.z *= 150.0f;
            pos.x -= 391.39f;
            pos.y = -49.6f;
            pos.z -= 160.8f;
            sub_111AE0(0, &unk_7B0760, 0, &pos, &up);
            sub_10EAE0(2.0f, 2.0f);
            dword_75BC08 = randf() * 0.5f + 0.2f;
        }
    }
}

/* the emitters of the level */
void sub_1E1470(void)
{
    Vec3 up, a, b, c, d, e, f, back, down, slope;

    a.x = -40.24f;
    a.y = -40.0f;
    a.z = -4.48f;
    b.x = -27.4f;
    b.y = -30.4f;
    b.z = -12.5f;
    c.x = -28.0f;
    c.y = -32.0f;
    c.z = 5.55f;
    d.x = -32.5f;
    d.y = -35.6f;
    d.z = -25.55f;
    e.x = -25.59f;
    e.y = -42.72f;
    e.z = 14.7f;
    f.x = -25.96f;
    f.y = -49.51f;
    f.z = 13.57f;
    back.x = -0.06f;
    back.y = 0.0f;
    back.z = -1.0f;
    slope.x = 0.0f;
    slope.y = 0.38f;
    slope.z = 0.93f;
    down.x = 0.0f;
    down.y = -1.0f;
    down.z = 0.0f;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    sub_111AE0(0, &unk_75BB80, 0, &a, &slope);
    sub_111AE0(0, &unk_75B998, 0, &b, &down);
    sub_111AE0(0, &unk_75B998, 0, &c, &down);
    sub_10E660(randf() * 0.5f);
    sub_10EB70(randf() * 2.0f + 0.1f);
    sub_111AE0(0, &unk_75B998, 0, &d, &down);
    sub_10E660(randf() * 0.5f);
    sub_10EB70(randf() * 2.0f + 0.1f);
    sub_111AE0(0, &dword_75BC04->unk0CC, 0, &e, &back);
    sub_111AE0(0, &unk_75B4D0, 0, &f, &up);
}

void sub_1E1740(KeyedProp *spawn, Prop *user)
{
    Unit *unit;
    Prop *prop;
    int id = propGetTarget(spawn->prop);

    sub_B86A0(spawn, user);
    if (id >= 0) {
        unit = propDataByName(id);
        if (unit) {
            prop = spawn->prop;
            prop->heading = mathWrapDiff(unit->unk80, unit->unk24, -180.0f, 180.0f) + prop->unk0CC;
        }
    }
}

void sub_1E1860(int joint, int body)
{
    bodyAddFlags(body, 0x800100);
    jointFree(joint);
    sub_165D50(body, 0, 0);
}

void sub_1E1890(Damage *hit)
{
    Prop *prop;
    int id, handle;

    if (hit->type == 23) {
        prop = hit->target;
        id = sub_16B8C0(prop->name);
        if (id >= 0) {
            handle = prop->body;
            bodyAddFlags(handle, 0x800100);
            jointFree(id);
            sub_165D50(handle, 0, 0);
        }
        sub_172170(hit);
    }
}

void sub_1E18F0(Prop *prop, Contact *contact, float speed)
{
    Prop *other;
    int id;

    switch (contact->kind) {
    case 1:
    case 4:
        other = contact->b;
        if (prop == other)
            other = contact->a;
        if (other->kind == 0x400000) {
            id = sub_16B8C0(prop->name);
            if (speed < -4.8f) {
                sub_16B870(id, -0.39269909f, 0.39269909f);
                sub_16B7C0(id, sub_1E1860);
            }
        }
        break;
    }
}

/* the body that falls past the window (guess): turns, throws up a splash and is killed at the bottom */
void sub_1E1960(Prop *prop)
{
    Vec3 at;

    prop->unk0B8 -= tickLength() * -36.734695f;
    prop->pos.x += (tickLength() * 0.75f) * prop->unk0B4;
    prop->pos.y += (tickLength() * 0.75f) * prop->unk0B8;
    prop->pos.z += (tickLength() * 0.75f) * prop->unk0BC;
    prop->heading = 180.0f;
    prop->unk032 = 2;
    prop->timer += tickLength() * 0.75f;
    if (prop->timer > 0.7f)
        prop->timer = 0.0f;
    prop->unk0C8 = sineOf((prop->timer * 1.4285715f) * 6.2831855f - 3.1415927f) * 30.0f;
    prop->unk0C0 = -10.0f;
    emitterSetPos(FIELD(Emitter *, dword_75BC04, 0x650), &prop->pos);
    if (prop->pos.z < 8.29f && prop->pos.z > -2.0f) {
        at.x = -7.5f;
        at.y = -0.17f;
        at.z = prop->pos.z;
        emitterSetPos(dword_78F22C, &at);
        emitterEnable(dword_78F22C);
    }
    if (prop->pos.z < -12.0f) {
        Prop *other = sub_163730('DED1');
        Damage hit;

        at.x = 0.0f;
        at.y = 1.0f;
        at.z = 0.0f;
        sub_B91F0(&hit);
        hit.target = prop;
        hit.amount = 1000.0f;
        hit.unk14 = 4;
        hit.type = 4;
        hit.position = &prop->pos;
        hit.direction = &at;
        sub_BB6C0(&hit);
        emitterRelease(dword_78F22C);
        emitterDisable(FIELD(Emitter *, dword_75BC04, 0x650));
        playersSetShake(1.0f, 0.45f, 0.135f);
        if (other && other->chr)
            sub_1252C0(&FIELD(ChrFx, other->chr, 0xC68), 1.0f, 0);
    }
}

/* load what the level needs */
void sub_1E1C50(void)
{
    dword_75BC04 = memAlloc(2000, 1);
    sub_A5E40(589);
    sub_45590(412);
    sub_45590(3183);
    sub_A5E40(623);
    sub_A5E40(624);
    sub_A5E40(642);
    sub_A5E40(643);
    sub_A5E40(645);
    sub_A5E40(646);
    sub_A5E40(647);
    sub_A5E40(1859);
    sub_A5E40(648);
    sub_A5E40(649);
    sub_A5E40(650);
    sub_A5E40(651);
    sub_A5E40(652);
    sub_A5E40(653);
    sub_A5E40(654);
    sub_A5E40(655);
    sub_A5E40(656);
    sub_A5E40(657);
    sub_A5E40(627);
    sub_A5E40(683);
    sub_A5E40(661);
    sub_A5E40(663);
    sub_A5E40(664);
    sub_A5E40(641);
    sub_A5E40(626);
    sub_A5E40(604);
    sub_45590(423);
    sub_45590(422);
    sub_45590(486);
    sub_45590(3179);
    sub_45590(3143);
}

void sub_1E1DC0(Prop *prop)
{
    sub_27E960(prop, 'PLNE');
}

void sub_1E1DE0(Prop *prop)
{
    sub_27E940(prop, 'PLNS');
}

int sub_1E1FD0(void)
{
    if (g_chrs->node != -1) {
        switch (g_players->unk1568) {
        case 0:
        case 1:
        case 5:
        case 6:
        case 7:
        case 8:
            return 1;
        }
    }
    return 0;
}

/* a vector made 1 long; square: of its length */
static __inline void toUnit(Vec3 *v, float square)
{
    float inv = 1.0f / (float)sqrt(square);

    v->x = inv * v->x;
    v->y = inv * v->y;
    v->z = inv * v->z;
}

/* has a prop a model with matrices */
static __inline int hasMatrices(Prop *prop)
{
    return prop->obj && prop->obj->mtx;
}

/* a plane: fires at the planes of the other kind in front of it, and the fighters (model 624) at the player. */
void sub_1E21E0(Prop *prop)
{
    float *matrix;
    Vec3 pos, way;
    int i, n, fire, close;

    sub_1E1EE0(prop);
    if (prop->modelNum == 624)
        sub_1E0A70(prop);
    if (prop->name == 'SPEN') {
        sub_1E20B0(prop);
        return;
    }
    if (dword_4E7944) {
        prop->unk1A4++;
        if (dword_4E7944 && ((prop->unk1A4 % 8 == 0 && prop->modelNum == 624) || (prop->unk1A4 % 15 == 0 && prop->modelNum == 623))) {
            if (hasMatrices(prop)) {
                Prop *list[15];
                Vec3 dir;

                close = 0;
                matrix = prop->obj->mtx;
                dir.x = matrix[8];
                dir.y = matrix[9];
                dir.z = matrix[10];
                n = propGroupList('PLNE', list, 15);
                for (i = 0; i < n; i++) {
                    if (prop->modelNum != list[i]->modelNum) {
                        float square = DIST_A(list[i]->pos, prop->pos);

                        if (square < 90000.0f && square != 0.0f) {
                            way.x = list[i]->pos.x;
                            way.y = list[i]->pos.y;
                            way.z = list[i]->pos.z;
                            way.x -= prop->pos.x;
                            way.y -= prop->pos.y;
                            way.z -= prop->pos.z;
                            toUnit(&way, square);
                            if (way.z * dir.z + way.y * dir.y + way.x * dir.x > 0.8f)
                                goto fire;
                        }
                    }
                }
                if (prop->modelNum == 624) {
                    float square = DIST_A(prop->pos, *(Vec3 *)&dword_7B0C7C->unk0A8);

                    if (square < 40000.0f) {
                        way.x = dword_7B0C7C->unk0A8;
                        way.y = dword_7B0C7C->unk0AC;
                        way.z = dword_7B0C7C->unk0B0;
                        way.x -= prop->pos.x;
                        way.y -= prop->pos.y;
                        way.z -= prop->pos.z;
                        toUnit(&way, square);
                        if (way.z * dir.z + way.y * dir.y + way.x * dir.x > 0.9f)
                            close = 1;
                    }
                    if (square < 2500.0f || close) {
                        Vec3 shake;
fire:
                        fire = 0;
                        shake.x = ((syncRand() * 2.3283064e-10f) - 0.5f) * 2.0f;
                        shake.y = ((syncRand() * 2.3283064e-10f) - 0.5f) * 2.0f;
                        shake.z = ((syncRand() * 2.3283064e-10f) - 0.5f) * 2.0f;
                        shake.x *= 0.005f;
                        shake.y *= 0.005f;
                        shake.z *= 0.005f;
                        dir.x += shake.x;
                        dir.y += shake.y;
                        dir.z += shake.z;
                        normalize(&dir);
                        if (prop->unk1A4 % 16 == 0)
                            fire = 1;
                        if (prop->modelNum == 624) {
                            Vec3 *gun = (Vec3 *)sub_12E90(prop, 1);
                            float step;

                            pos.x = gun->x;
                            pos.y = gun->y;
                            pos.z = gun->z;
                            matTransformPoint(matrix, &pos);
                            step = dword_4E7944 * 0.1f;
                            pos.x += prop->pos.x;
                            pos.y += prop->pos.y;
                            pos.z += prop->pos.z;
                            pos.x += step * dir.x;
                            pos.y += step * dir.y;
                            pos.z += step * dir.z;
                            if (fire)
                                sub_EA9C0(4, &pos, &dir, 12.0f, prop, 0, 6, 0, dword_7B0C7C->prop->roomNum, 132, 2, 0.1f);
                            gun = (Vec3 *)sub_12E90(prop, 0);
                            pos.x = gun->x;
                            pos.y = gun->y;
                            pos.z = gun->z;
                            matTransformPoint(matrix, &pos);
                            pos.x += prop->pos.x;
                            pos.y += prop->pos.y;
                            pos.z += prop->pos.z;
                        } else {
                            float step;

                            pos.x = prop->pos.x;
                            pos.y = prop->pos.y;
                            pos.z = prop->pos.z;
                            pos.x += dir.x;
                            pos.y += dir.y;
                            pos.z += dir.z;
                            pos.x += dir.x;
                            pos.y += dir.y;
                            pos.z += dir.z;
                            step = dword_4E7944 * 0.1f;
                            pos.x += step * dir.x;
                            pos.y += step * dir.y;
                            pos.z += step * dir.z;
                            fire = 0;
                        }
                        if (sub_45310(&pos, 200.0f)) {
                            sub_46570(&prop->sound228, 0.4f, 0.04f, 0);
                            prop->sound228 = sub_21C10(412, 200.0f, 0.4f, &pos);
                        }
                        if (!fire)
                            sub_EA9C0(4, &pos, &dir, 12.0f, prop, 0, 6, 0, dword_7B0C7C->prop->roomNum, 132, 2, 0.1f);
                    }
                }
            }
        }
    }
}

/* the nearest prop 'PLNE' of model 624 that can be seen from his hand; the one he has counts as further away by the factor */
Prop *sub_1E2890(Prop *prop, int blind, float factor)
{
    Mover *data = prop->mover;
    Prop *list[15];
    float m[16];
    Vec3 from, way;
    int best = -1;
    float nearest, square;
    int i, n;

    sub_A14B0((Mtx *)m, prop, 1, 0);
    from.x = prop->obj->mtx[prop->obj->bones->neck * 16 + 12];
    from.y = prop->obj->mtx[prop->obj->bones->neck * 16 + 13];
    from.z = prop->obj->mtx[prop->obj->bones->neck * 16 + 14];
    matTransformPoint(m, &from);
    n = propGroupList('PLNE', list, 15);
    if (FIELD(Prop *, data, 4)) {
        way.x = FIELD(Prop *, data, 4)->pos.x - from.x;
        way.y = FIELD(Prop *, data, 4)->pos.y - from.y;
        way.z = FIELD(Prop *, data, 4)->pos.z - from.z;
        nearest = (way.z * way.z + way.y * way.y + way.x * way.x) * factor;
    } else {
        nearest = 3.4028235e38f;
    }
    for (i = 0; i < n; i++) {
        if (list[i]->modelNum == 624) {
            way.x = list[i]->pos.x - from.x;
            way.y = list[i]->pos.y - from.y;
            way.z = list[i]->pos.z - from.z;
            square = way.z * way.z + way.y * way.y + way.x * way.x;
            if (square < nearest) {
                int hidden = list[i]->flags & 0x60;

                list[i]->flags &= ~hidden;
                if (blind || !sub_88C60(prop->roomNum, &from, &way, 0, 0, 0, 0, 0x2410278, 0, 0)) {
                    best = i;
                    nearest = square;
                }
                list[i]->flags |= hidden;
            }
        }
    }
    if (best >= 0)
        return list[best];
    return 0;
}

int sub_1E2AD0(void)
{
    switch (dword_7B0C7C->unkF54) {
    case 62: case 63: case 64: case 85: case 88:
        return 1;
    case 65: case 66:
        return 2;
    case 68: case 69: case 72: case 73: case 74: case 75: case 77:
    case 81: case 82: case 83:
        return 3;
    case 1: case 5: case 7: case 9: case 10: case 11: case 13: case 14:
    case 15: case 16: case 20: case 21: case 22: case 23: case 24: case 25:
    case 26: case 27: case 28: case 29: case 31: case 32: case 33: case 34:
    case 39: case 40: case 41: case 47: case 51: case 92:
        return 4;
    }
    return 0;
}

/* thunder, blasts far away and rain where the player stands (guess), each tick.
   The place is copied and doubled in loops over the three axes, which the compiler writes out: seen only by the operands of the three sums (0x1E3407,
   0x1E3418, 0x1E342E: pos first in x and y, the player first in z), which none of the texts tried with three lines gives */
void sub_1E2B80(void)
{
    PlacedProp *placed;
    int i;

    dword_75BC04->unk674 = sub_1E2AD0();
    approachValue(&dword_75BC04->unk680, dword_4FEA1C[dword_75BC04->unk674] * 0.02f, 0.02f);
    if (dword_4FEA30 && (dword_75BC04->unk674 == 2 || dword_75BC04->unk674 == 1)) {
        int played;

        dword_75BC0C += dword_4E7944;
        if (dword_75BC0C > (dword_4E8CEC > 2) && (syncRand() * 2.3283064e-10f) > 0.98f) {
            Vec3 *target = &dword_4FEA34[dword_75BC10];
            Prop *prop = sub_2401F0('PLNE');

            if (prop && prop->obj && prop->obj->mtx) {
                Vec3 way, at;

                way.x = 0.0f;
                way.y = 0.0f;
                way.z = 1.0f;
                dword_75BC0C = 0;
                matRotateVec(prop->obj->mtx, &way);
                dword_75BC04->rows[dword_75BC04->nextRow].step.x = way.x;
                dword_75BC04->rows[dword_75BC04->nextRow].step.y = way.y;
                dword_75BC04->rows[dword_75BC04->nextRow].step.z = way.z;
                dword_75BC04->rows[dword_75BC04->nextRow].step.x *= 3.75;
                dword_75BC04->rows[dword_75BC04->nextRow].step.y *= 3.75;
                dword_75BC04->rows[dword_75BC04->nextRow].step.z *= 3.75;
                at.x = (float)(way.x * 50.0);
                at.y = (float)(way.y * 50.0);
                at.z = (float)(way.z * 50.0);
                dword_75BC04->rows[dword_75BC04->nextRow].pos.x = at.x + prop->pos.x;
                dword_75BC04->rows[dword_75BC04->nextRow].pos.y = at.y + prop->pos.y;
                dword_75BC04->rows[dword_75BC04->nextRow].pos.z = at.z + prop->pos.z;
                dword_75BC04->rows[dword_75BC04->nextRow].target.x = target->x;
                dword_75BC04->rows[dword_75BC04->nextRow].target.y = target->y;
                dword_75BC04->rows[dword_75BC04->nextRow].target.z = target->z;
                dword_75BC04->rows[dword_75BC04->nextRow].count = 5;
                dword_75BC04->rows[dword_75BC04->nextRow].wait = 0;
                dword_75BC04->nextRow = (dword_75BC04->nextRow + 1) % 5;
            }
        }
        played = (syncRand() * 2.3283064e-10f) > 0.5f;
        for (i = 0; i < 5; i++) {
            if (dword_75BC04->rows[i].count) {
                if (dword_75BC04->rows[i].wait) {
                    dword_75BC04->rows[i].wait--;
                } else {
                    Vec3 pos, way;

                    dword_75BC04->rows[i].wait = 10;
                    dword_75BC04->rows[i].count--;
                    pos.x = dword_75BC04->rows[i].pos.x;
                    pos.y = dword_75BC04->rows[i].pos.y;
                    pos.z = dword_75BC04->rows[i].pos.z;
                    pos.x += ((syncRand() * 2.3283064e-10f) - 0.5f) * 10.0f;
                    pos.y += ((syncRand() * 2.3283064e-10f) - 0.5f) * 10.0f;
                    pos.z += ((syncRand() * 2.3283064e-10f) - 0.5f) * 10.0f;
                    way.x = pos.x - dword_75BC04->rows[i].target.x;
                    way.y = pos.y - dword_75BC04->rows[i].target.y;
                    way.z = pos.z - dword_75BC04->rows[i].target.z;
                    normalize(&way);
                    sub_EFBD0(15, -1, &pos, &way, 0, 0, 0.0f, 1);
                    dword_75BC04->rows[i].pos.x += dword_75BC04->rows[i].step.x;
                    dword_75BC04->rows[i].pos.y += dword_75BC04->rows[i].step.y;
                    dword_75BC04->rows[i].pos.z += dword_75BC04->rows[i].step.z;
                    if (!played) {
                        SoundRequest sound;
                        float low, volume, pitch;

                        played = 1;
                        low = dword_75BC04->unk680 * 0.025f;
                        volume = ((syncRand() * 2.3283064e-10f) * low) + low;
                        pitch = (syncRand() * 2.3283064e-10f - 0.5f) * 0.1f + 1.0f;
                        sub_45390(&sound);
                        sound.id = 3183;
                        sound.unk14 = pitch;
                        sound.volume = volume;
                        sub_45820(&sound);
                    }
                }
            }
        }
    }
    if (dword_75BC04->unk674 == 1 && (syncRand() * 2.3283064e-10f) > 0.999f && dword_7B0C7C->state != 256 && dword_7B0C7C->view
        && dword_7B0C7C->view->shakeTime <= 0.0f) {
        float strength = (syncRand() * 2.3283064e-10f) * 0.7f + 0.3f;

        sub_218A0(422, strength * 0.5f);
        if ((syncRand() * 2.3283064e-10f) > 0.75f)
            sub_21860(423, (int)(dword_4E8CEC * 1.0f), 0.5f);
        playerSetShake(dword_7B0C7C, 0.6f, strength * 0.1f, strength * 0.03f);
        dword_7B0C7C->unkFBC = strength * 0.9f;
        dword_7B0C7C->unkFC0 = strength * 0.6f;
    }
    for (placed = dword_7A20C0; placed; placed = placed->next) {
        if (sub_1679D0(placed->body)[1] < -50.0f) {
            for (i = 0; i < 4; i++) {
                if (placed->parts[i].prop)
                    sub_BD090(propOf(&placed->parts[i].prop));
            }
        }
    }
    sub_468A0(&dword_75BC04->unk7B4, 0, 3, dword_75BC04->unk680, 50.0f, 1.0f, 0);
    sub_468A0(&dword_75BC04->unk7BC, 0, 33, dword_75BC04->unk7C0, 50.0f, 1.0f, 0);
    if (dword_75BC04->unk674 == 4) {
        Vec3 up, pos, way, normal;
        float height;

        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        emitterEnable(dword_75BC04->unk4F8);
        sub_10EB50(dword_75BC04->unk4F8, 1.0f);
        for (i = 0; i < 3; i++)
            (&pos.x)[i] = (&dword_7B0C7C->unk0B4.x)[i];
        for (i = 0; i < 3; i++)
            (&pos.x)[i] += (&dword_7B0C7C->unk0B4.x)[i];
        pos.x -= dword_7B0C7C->unk158.x;
        pos.y -= dword_7B0C7C->unk158.y;
        pos.z -= dword_7B0C7C->unk158.z;
        way.x = dword_7B0C7C->unk0C0;
        way.y = dword_7B0C7C->unk0C4;
        way.z = dword_7B0C7C->unk0C8;
        way.y = 0.0f;
        normalize(&way);
        way.x *= 4.0f;
        way.y *= 4.0f;
        way.z *= 4.0f;
        pos.x += way.x;
        pos.y += way.y;
        pos.z += way.z;
        sub_88C60(dword_7B0C7C->prop->roomNum, &dword_7B0C7C->unk0B4, &up, 1, &way, &normal, 0, -3, 0, 0);
        pos.y = way.y - 0.1f;
        emitterSetPos(dword_75BC04->unk4F8, &pos);
        height = way.y - dword_7B0C7C->unk0B4.y;
        if ((height > 10.0f || height < 0.1f || normal.y + 1.0f > 0.05f) && emitterTime(dword_75BC04->unk4F8) > 0.8f) {
            sub_10EB50(dword_75BC04->unk4F8, 0.0f);
        } else {
            if (emitterTime(dword_75BC04->unk4F8) < (1.0f / dword_4E8CEC) * dword_4E7944 && F32(dword_75BC04->unk4F8, 0x70) != 0.0f) {
                SoundRequest sound;

                sub_45390(&sound);
                sound.id = 422;
                sound.volume = 0.4f;
                sub_45820(&sound);
            }
            if (emitterTime(dword_75BC04->unk4F8) < 0.3f && F32(dword_75BC04->unk4F8, 0x70) != 0.0f)
                playersSetShake(0.1f, 0.1f, 0.1f);
        }
    } else {
        emitterDisable(dword_75BC04->unk4F8);
    }
}

/* the effects of the level */
void sub_1E3710(void)
{
    Vec3 five, a, b;

    five.x = 5.0f;
    five.y = 5.0f;
    five.z = 5.0f;
    a.x = 0.0f;
    a.y = 0.0f;
    a.z = 0.1f;
    b.x = 0.1f;
    b.y = 0.2f;
    b.z = 0.05f;
    particleDefInit(&dword_75BC04->unk474, (int)&dword_75BC04->unk21C, 0, 0, 7.0f, 0.2f, 0.1f);
    sub_111510(1.0f, 0.0f, 700.0f, 0.0f);
    sub_1114F0(1.0f, 0.0f);
    emitterDefInit(&dword_75BC04->unk500, 0, 0, 1, 3.0f, 809, 0, 1.0f);
    sub_111680(0xFFA00000, 0x202020FF, 0, 1.0f, 0.0f, 0.0f, 0.9f);
    sub_1117D0(0x0000007F, 0.2f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(0.001f, 0.75f, 1.2f, 0.0f);
    sub_1117F0(1.0f, 0.04958f, 15.0f, 0.1f, 1.0f, 3.0f);
    sub_111960(100.0f);
    particleDefInit(&dword_75BC04->unk5CC, (int)&dword_75BC04->unk500, 0, 1, 3.0f, 0.0f, 0.01f);
    sub_111510(5.0f, 0.0f, 75.0f, 0.0f);
    sub_1114F0(5.0f, 0.0f);
    emitterDefInit(&dword_75BA20, 0, 0, 1, 1.0f, 809, 0, 1.0f);
    sub_111680(0xFFA00000, 0x202020FF, 0, 1.0f, 0.0f, 0.0f, 0.9f);
    sub_1117D0(0x0000007F, 0.2f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(0.001f, 0.75f, -0.3f, 0.0f);
    sub_1117F0(4.0f, 0.04958f, 15.0f, 0.1f, 1.0f, 3.0f);
    sub_111960(100.0f);
    particleDefInit(&unk_75B910, (int)&dword_75BA20, 0, 0, 2.0f, 0.0f, 0.01f);
    sub_111510(0.0f, 0.0f, 1.0f, 0.0f);
    sub_1114F0(3.0f, 2.0f);
    emitterDefInit(&dword_75BC04->unk000, 0, 0, 1, 3.9f, 850, 0, 1.0f);
    sub_111680(0x41505000, 0x3C463C00, 0x3C2F2F00, 1.0f, 0.0f, 0.0f, 1.0f);
    sub_1117F0(2.0f, 0.0f, 2.0f, 0.0f, 1.0f, 0.5f);
    sub_111860(0.0f, 1.0f, 0.0f, 1.0f);
    sub_111920(1.3f, 0.0f, 8.5f, 3.0f);
    particleDefInit(&dword_75BC04->unk0CC, (int)&dword_75BC04->unk000, 0, 0, 1.5f, 1.0f, 0.065f);
    sub_1114D0(1.0f, 0.0f);
    sub_111510(50.0f, 0.0f, 20.0f, 0.0f);
    sub_1114F0(50.0f, 0.0f);
    emitterDefInit(&dword_75B770, 3, 0, 1, 1.0f, 870, 0, 1.0f);
    sub_111680(0x46504600, 0x46504600, 0, 0.3f, 0.0f, 0.1f, 0.2f);
    sub_1117F0(1.5f, 0.0f, 6.0f, 0.0f, 1.0f, 0.5f);
    particleDefInit(&unk_75B4D0, (int)&dword_75B770, 0, 0, 0.0f, 0.0f, 0.0f);
    sub_111510(50.0f, 0.0f, 4.0f, 0.0f);
    sub_1114F0(50.0f, 0.0f);
    emitterDefInit(&dword_75BC04->unk21C, 0, 1, 1, 0.7f, 817, 0, 1.0f);
    sub_111680(0x5F4A3F00, 0x5F4A3F00, 0x1E0F0A00, 0.9f, 0.0f, 0.1f, 0.1f);
    sub_1117F0(0.02f, 0.0f, 0.0f, 0.0f, 1.0f, 0.5f);
    sub_111860(180.0f, 360.0f, 0.0f, 2.0f);
    sub_111920(0.4f, 0.0f, 1.0f, 0.0f);
    sub_111960(2.0f);
    particleDefInit(&dword_75BC04->unk36C, (int)&dword_75BC04->unk21C, 3, 1, 2.0f, 0.3f, 0.1f);
    sub_111510(3.0f, 0.0f, 700.0f, 0.6f);
    sub_1114F0(0.0f, 0.0f);
    particleDefSetScale(&a);
    particleDefInit(&dword_75BC04->unk3F0, (int)&dword_75BC04->unk21C, 4, 1, 1.0f, 0.3f, 0.5f);
    sub_111510(0.0f, 0.0f, 100.0f, 0.3f);
    sub_1114F0(0.0f, 0.0f);
    particleDefSetScale(&b);
    emitterDefInit(&dword_75BC04->unk150, 0, 0, 1, 0.8f, 816, 0, 1.0f);
    sub_111680(0x46463C80, 0x46463C00, 0x05050500, 1.0f, 0.0f, 0.0f, 1.0f);
    sub_1117F0(1.5f, 0.0f, 1.5f, 0.0f, 1.0f, 0.5f);
    sub_111860(0.0f, 6.2831855f, 0.0f, 4.0f);
    sub_111920(1.3f, 0.0f, 1.5f, 0.5f);
    sub_111960(20.0f);
    particleDefInit(&dword_75BC04->unk2E8, (int)&dword_75BC04->unk150, 3, 0x1080, 1.0f, 1.0f, 0.065f);
    particleDefSetScale(&five);
    sub_111510(0.3f, 0.0f, 500.0f, 0.0f);
    sub_1114F0(40.0f, 30.0f);
    sub_111AE0(&dword_75BC04->unk4F8, &dword_75BC04->unk2E8, 0, &five, 0);
    emitterDisable(dword_75BC04->unk4F8);
    emitterDefInit(&dword_78EC00, 0, 0, 1, 7.0f, 809, 0, 1.0f);
    sub_111680(0x101010FF, 0x404040FF, 0, 1.0f, 0.0f, 0.0f, 0.4f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(0.001f, 0.75f, 1.2f, 0.0f);
    sub_1117F0(3.0f, 0.04958f, 5.0f, 0.1f, 1.0f, 3.0f);
    sub_111960(30.0f);
    particleDefInit(&dword_78E260, (int)&dword_78EC00, 0, 0x800, 3.0f, 0.0f, 0.01f);
    sub_111510(20.0f, 0.0f, 13.0f, 0.0f);
    emitterDefInit(&dword_75B6A0, 0, 0, 1, 1.0f, 809, 0, 1.0f);
    sub_111680(0x70707F00, 0x7F7F7FFF, 0, 0.6f, 0.0f, 0.0f, 0.5f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(0.001f, 0.75f, -4.0f, 0.0f);
    sub_1117F0(0.0f, 0.0f, 2.0f, 0.1f, 1.0f, 3.0f);
    sub_111960(20.0f);
    particleDefInit(&unk_75BB80, (int)&dword_75B6A0, 0, 0, 3.0f, 0.0f, 0.01f);
    sub_111510(5.0f, 0.0f, 25.0f, 0.0f);
    sub_1114F0(5.0f, 0.0f);
    emitterDefInit(&dword_75B840, 0, 0, 17, 10.0f, 849, 0, 1.0f);
    sub_111680(0x404060FF, 0x606070FF, 0x101010FF, 1.0f, 0.0f, 0.0f, 0.6f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(0.001f, 0.8f, 9.8f, 0.0f);
    sub_1117F0(0.064f, 0.02f, 0.096f, 0.02f, 4.0f, 0.2f);
    particleDefInit(&unk_75B998, (int)&dword_75B840, 0, 0, 0.5f, 0.0f, 0.01f);
    sub_111510(100.0f, 0.0f, 0.6f, 0.0f);
    sub_1114F0(100.0f, 0.0f);
    sub_1E0990();
}

/* a projectile hit something in level 4: the walking machine, or once the thing that ends objective 8 */
void sub_1E4030(Projectile *shot)
{
    if (shot->owner) {
        if (shot->owner == propFindByName('TANK')) {
            sub_256040(shot->owner, shot);
        } else if (shot->owner == propFindByName('CMDR') && !dword_75B628.unk10) {
            shot->owner->obj->shownParts = 2;
            sub_EFBD0(17, 0, &shot->unk01C, &shot->surface, 0, 0, 0.0f, 1);
            sub_1129B0(shot->owner);
            dword_75B628.unk10 = 1;
            sub_2274C0(8, 0.0f);
        }
    }
}

/* every tick of the level: the objectives */
void sub_1E40D0(void)
{
    Chr *chr = dword_7B0C7C->prop->chr;
    Prop *prop;
    int i;

    sub_1E2B80();
    sub_1E12C0();
    if (U8(chr, 0x57C) == 1)
        sub_2274C0(21, 0.0f);
    if (dword_7B0C7C->prop->health <= 10.5f)
        sub_2274C0(23, 0.0f);
    swapWeapon('SOLY', 2913, 2914);
    swapWeapon('LIEU', 2909, 2910);
    swapWeapon('COLO', 2911, 2912);
    if (!dword_75B628.unk14 || !dword_75BC04->unk668) {
        Prop *captain = sub_163730('CPTA');

        if (captain) {
            Chr *his = captain->chr;

            if (sub_61570(captain, 1)) {
                AnimSlot *slot = modelGetAnimSlot(captain);

                if (!dword_75B628.unk14 && S32(slot, 0) == 2831) {
                    his->unk094 = 7;
                    U8(his, 0x551) = 0;
                }
                if (S32(slot, 0) == 2895) {
                    his->unk094 = 60;
                    U8(his, 0x551) = 0;
                }
                if (S32(slot, 0) == 2904) {
                    his->unk094 = 5;
                    U8(his, 0x588) = 0;
                    sub_1BA220(his, 1, 1000);
                }
                if (S32(slot, 0) == 2956) {
                    his->unk094 = 0;
                    U8(his, 0x551) = 0;
                }
                if (S32(slot, 0) == 2957) {
                    his->unk094 = 5;
                    U8(his, 0x54C) = 0;
                    sub_1BA220(his, 1, 1000);
                }
                if (S32(slot, 0) == 2938) {
                    his->unk094 = 0;
                    U8(his, 0x551) = 0;
                }
            }
            if (sub_61570(captain, 0x2000)) {
                AnimSlot *slot = modelGetAnimSlot(captain);

                if (!dword_75B628.unk14 && S32(slot, 0) == 2831) {
                    Chr *mine = dword_7B0C7C->prop->chr;

                    sub_1BFCA0(mine, 56);
                    sub_1BA2B0(mine, 5, 8);
                    sub_1BFCA0(mine, 5);
                    sub_1BA130(his, 5);
                    sub_1BFC00(his, 7);
                    dword_75B628.unk14 = 1;
                }
                if (!dword_75BC04->unk668 && S32(slot, 0) == 2903)
                    dword_75BC04->unk668 = 1;
            }
        }
    }
    if (dword_7B0C7C->unkF54 == 63) {
        if (dword_75BC04->unk670 >= 1 && dword_75BC04->unk670 <= 3)
            dword_75BC04->unk670++;
        if (dword_75BC04->unk670 == 4 && !propFindByName('SRT2'))
            sub_2274C0(12, 0.0f);
    }
    for (i = 0; i < g_numPlayers; i++) {
        prop = g_players[i].prop;
        if (prop->health > 0.0f) {
            int node = prop->chr->node;

            if (node == sub_9CC40(2050)) {
                if (byte_7DE455 == 10 && g_numPlayers > 1)
                    sub_227650(1, 11.0f);
                else
                    sub_227650(1, 21.0f);
            }
            if (node == sub_9CC40(2697) || node == sub_9CC40(1153))
                sub_227650(2, 5.0f);
            if (node == sub_9CC40(2786))
                sub_227650(4, 3.0f);
            if (node == sub_9CC40(2507) || node == sub_9CC40(2528) || node == sub_9CC40(2626))
                sub_227650(10, 12.0f);
            sub_9CC40(1440);
            if (node == sub_9CC40(1602) || node == sub_9CC40(1847)) {
                sub_2274C0(20, 0.0f);
                dword_75BC04->unk670 = 1;
            }
        }
    }
    prop = propFindByName('BTOW');
    if (prop) {
        int seen = 0;

        for (i = 0; i < g_numViews && !seen; i++) {
            if ((g_views[i].flags & 0x80000000) && (g_views[i].flags & 1) &&
                (S32(&g_views[i], 0x2C0) == 1 || S32(&g_views[i], 0x2C0) == 2 || S32(&g_views[i], 0x2C0) == 3 ||
                 S32(&g_views[i], 0x2C0) == 12 || S32(&g_views[i], 0x2C0) == 255))
                seen = 1;
        }
        if (seen)
            prop->flags |= 1;
        else
            prop->flags &= ~1;
    }
}

int sub_1E4630(int unused)
{
    return sub_2273C0(5);
}

void sub_1E4640(Prop *prop)
{
    prop->flags018 |= 2;
    sub_A5CE0(prop, 3, 0);
}

void sub_1E4660(void)
{
    int mask = 0;
    void *a = sub_B2350('POR1');
    void *b = sub_B2350('POR2');

    if (!sub_B0F60(a))
        mask = 1;
    if (!sub_B0F60(b))
        mask |= 2;
    if (dword_75BC04->unk65C)
        mask |= 4;
    if (dword_75BC04->unk660)
        mask |= 8;
    dword_75B628.unk08 = mask;
}

void sub_1E46D0(void)
{
    Prop *first = sub_B2350('POR1');
    Prop *second = sub_B2350('POR2');

    if (dword_75B628.unk08 & 1)
        sub_B2330(first);
    if (dword_75B628.unk08 & 2)
        sub_B2330(second);
    if (dword_75B628.unk08 & 4)
        dword_75BC04->unk65C = 1;
    if (dword_75B628.unk08 & 8)
        dword_75BC04->unk660 = 1;
}

int sub_1E4740(void)
{
    Mover *data = propFindByName('DRAW')->mover;

    if (sub_B7600('B_DB')->prop->body)
        dword_75B628.mover = data->state | 0x80;
    else
        dword_75B628.mover = data->state;
    return 1;
}

/* restore the door and the target from dword_75B628.mover */
void sub_1E4790(int unused)
{
    Prop *prop = propFindByName('DRAW');
    Mover *data = prop->mover;
    KeyedProp *target = sub_B7600('B_DB');

    data->state = dword_75B628.mover & 0x7F;
    switch (data->state) {
    case 2:
    case 3:
        data->state = 3;
        prop->flags018 |= 2;
        pathEnableLink(sub_9D7C0(2187, 2242));
        break;
    case 0:
    case 1:
        data->state = 0;
        prop->flags018 |= 2;
        pathDisableLink(sub_9D7C0(2187, 2242));
        break;
    }
    if (dword_75B628.mover & 0x80)
        propFree(target->prop);
}

int sub_1E4850(void)
{
    int result = 0;
    Prop *door, *other;
    Mover *data;

    sub_227740(0);
    door = sub_227980(dword_78CED0, 596, 0);
    other = sub_227980(dword_78CED0, 598, 0);
    if (door) {
        data = door->mover;
        switch (data->state) {
        case 0:
        case 1:
            data->state = 0;
            result = 0;
            break;
        case 2:
        case 3:
            data->state = 3;
            result = 3;
            break;
        }
    }
    if (!other || (other->mover->state >= 6 && other->mover->state <= 7))
        result |= 0x100;
    return result;
}

static void sub_1E48F0(int bits)
{
    Prop *door, *other;
    Mover *data;

    sub_227740(0);
    door = sub_227980(dword_78CED0, 596, 0);
    other = sub_227980(dword_78CED0, 598, 0);
    if (door) {
        data = door->mover;
        data->state = bits & 0xFF;
        switch (data->state) {
        case 0:
        case 1:
            data->state = 0;
            data->pos = 1.0f;
            break;
        case 2:
        case 3:
            data->state = 3;
            data->pos = 0.0f;
            break;
        }
        if (bits & 0x100)
            if (other)
                propFree(other);
    }
}

int sub_1E4990(void)
{
    return dword_75BC04->unk658->mover->pos > 0.1f;
}

void sub_1E49C0(int on)
{
    Mover *data = dword_75BC04->unk658->mover;

    if (on) {
        data->state = 1;
        data->pos = 1.0f;
    } else {
        data->state = 0;
        data->pos = 0.0f;
    }
}

/* events of an objective; its byte 0x0A keeps the state */
void sub_1E4A10(void *objective, int event)
{
    switch (event) {
    case 1:
        sub_1E48F0(U8(objective, 10) & 0x1FF);
        sub_1E49C0(U8(objective, 10) & 0x100);  /* always 0: the field is a byte */
        break;
    case 2:
        U8(objective, 10) = sub_1E4850();
        if (sub_1E4990())
            U8(objective, 10) |= 0x100;         /* no effect: the field is a byte */
        break;
    case 3:
        if (sub_228010(unk_4FEA58))
            sub_2274C0(dword_78CED0, 0.0f);
        break;
    }
}

void sub_1E4AD0(void *objective, int event)
{
    Prop *a, *b, *c;

    switch (event) {
    case 2:
        U8(objective, 10) = sub_227980(dword_78CED0, 667, 0) != 0;
        break;
    case 1:
        if (U8(objective, 10)) {
            a = sub_227980(dword_78CED0, 667, 0);
            b = sub_227980(dword_78CED0, 673, 0);
            c = sub_227980(dword_78CED0, 674, 0);
            propFree(a);
            propFree(b);
            propFree(c);
        }
        break;
    }
}

void sub_1E4B70(void)
{
    Prop *prop = dword_7B0C7C->prop;
    sub_D4B00(prop->player, sub_C6100('CRCM'), 0, 4, 11, 0);
}

void sub_1E4BA0(Action *event)
{
    KeyedProp *spawn = sub_B7600('PER1');
    sub_B86A0(spawn, event->unk44);
}

void sub_1E4BC0(Action *event)
{
    KeyedProp *spawn = sub_B7600('PCL1');
    Prop *who = event->unk44;

    if (!dword_75BC04->unk660) {
        sub_CEED0(sub_C6100('PCEC'), 5.5f);
        sub_2274C0(11, 0.0f);
        soundPlayAt(487, &spawn->prop->pos);
        dword_75BC04->unk660 = 1;
    }
    sub_B8590(spawn, who);
}

void sub_1E4C80(Action *event)
{
    KeyedProp *spawn = sub_B7600('PCL2');
    Prop *who = event->unk44;

    if (!dword_75BC04->unk65C) {
        sub_D4B00(who->player, sub_C6100('RSUB'), 0, 0, 11, 0);
        sub_2274C0(10, 1.0f);
        soundPlayAt(487, &spawn->prop->pos);
        dword_75BC04->unk65C = 1;
    }
    sub_B8590(spawn, who);
}

void sub_1E4D50(void)
{
    Prop *prop = dword_7B0C7C->prop;
    sub_D4B00(prop->player, sub_C6100('BRSC'), 0, 4, 11, 0);
}

/* use the door: opening it throws the target */
void sub_1E4D80(void)
{
    Prop *door = propFindByName('DRAW');
    Mover *data = door->mover;

    switch (data->state) {
    case 0:
    case 1: {
        SoundRequest sound;
        Vec3 pos, force;
        KeyedProp *target = sub_B7600('B_DB');
        Prop *prop;

        force.x = 0.0f;
        force.y = 0.0f;
        force.z = 200.0f;
        pos.x = 0.0f;
        pos.y = 0.01f;
        pos.z = 0.0f;
        prop = target->prop;
        target->flags |= 1;
        data->state = 2;
        sub_45390(&sound);
        sound.id = 481;
        sub_45820(&sound);
        if (door->sound22C < 0) {
            sub_45390(&sound);
            sound.id = 482;
            door->sound22C = sub_45820(&sound);
        }
        door->flags |= 0x4000000;
        prop->body = sub_16C170(prop, 1);
        if (prop->body) {
            sub_172760(prop->body, prop, 1, 21, 0x800000);
            sub_171100(prop->body, &pos, &force);
        }
        break;
    }
    case 2:
    case 3:
        data->state = 1;
        door->flags |= 0x4000000;
        break;
    }
}

static __forceinline float length2(float x, float z)
{
    return (float)sqrt(x * x + z * z);
}

/* turn a part of a model about the point where it is fixed, with the axis across the way from the middle to it */
static __forceinline void turnBlade(Prop *prop, int part, int point, float angle)
{
    Vec3 *centre = modelPoint(prop->obj->model, 0, point);
    Vec3 axis;
    double length = length2(centre->x, centre->z);

    axis.x = (-1.0f / (float)length) * centre->z;
    axis.y = 0.0f;
    axis.z = (float)(centre->x / length);
    sub_1536E0(prop->obj->mtx + part * 16, angle, &axis, centre);
}

#define SQ(x) ((x) * (x))
#define DIST_SQ(a, b) ((SQ((a).x - (b).x)) + (SQ((a).y - (b).y)) + (SQ((a).z - (b).z)))

/* the platform of the silo (guess) goes up once all players are near; its eight blades turn with it.
   NONMATCHING: 8 of 637 instructions: the root of the first blade (0x1E7D8D). DIST_SQ is spelled as in h/tileCells.c; that the time of the picture is one macro, as in other files,
   was looked for because one step was wanted in front of the distances: which macro this file had is a guess.
   Differential test INCOMPLETE (seeds 1, 77, 5303: 360 runs each the same, but only 4% of the code); 200 made-up valid records the same, 631 of 637 instructions, 11 of 16 planted mistakes seen */
#define TICK ((1.0f / dword_4E8CEC) * dword_4E794C)
void sub_1E77E0(Prop *prop)
{
    Mover *data = prop->mover;
    float dt = TICK;
    Vec3 *top, *bottom;
    Prop *other;
    float before, angle;
    int i, sign, slow, back;

    top = sub_877C0(97, 0);
    bottom = sub_877C0(95, 0);
    if (!sub_2533E0())
        return;
    if (data->state == 0) {
        int away = 0;

        for (i = 0; i < g_numPlayers; i++) {
            if (DIST_SQ(prop->pos, g_players[i].place) > 30.25f)
                away = 1;
        }
        if (!away) {
            propFindByName('THTS')->obj->shownParts |= 1;
            data->state = 2;
        }
    }
    if (data->state == 3)
        return;
    switch (data->state) {
    case 0:
        data->speed = 0.0f;
        data->target = data->pos;
        if (prop->sound22C >= 0) {
            sub_45460(prop->sound22C);
            prop->sound22C = -1;
        }
        break;
    case 3:
        prop->flags &= ~0x4000000;
        data->target = data->pos;
        break;
    case 1:
    case 2:
        before = data->speed;
        if (data->state == 1) {
            sign = 1;
            slow = data->speed > 0.0f && data->pos > (1.0f - data->target) * 0.5f + data->target;
            back = data->speed < 0.0f;
        } else {
            sign = -1;
            slow = data->speed < 0.0f && data->target * 0.5f > data->pos;
            back = data->speed > 0.0f;
        }
        if (!slow) {
            if (back)
                data->speed += sign * dt * 0.02f;
            else
                data->speed += sign * dt * 0.005f;
        } else {
            float limit = sign * 0.005f;

            data->speed = (sign * dt * -0.005f) + data->speed;
            if (limit > absf(data->speed))
                data->speed = limit;
        }
        if ((data->speed >= 0.0f && before <= 0.0f) || (data->speed <= 0.0f && before >= 0.0f))
            data->target = data->pos;
        if (data->pos < 0.1f && data->pos > 0.0f) {
            Mover *otherData;

            other = propFindByName('TLDR');
            otherData = other->mover;
            otherData->state = 2;
            otherData->pos = 0.0f;
            if (!sub_12E30(other, 3)) {
                sub_A5CE0(other, 3, sub_1DF8E0);
                sub_A5CE0(other, 2, sub_1DF970);
                sub_1E1470();
            }
        }
        if (prop->sound22C < 0 && data->pos > 0.0f)
            prop->sound22C = sub_21780(502);
        data->pos += dt * data->speed;
        if (data->pos > 1.0f) {
            data->pos = 1.0f;
            data->target = 1.0f;
            data->speed = 0.0f;
            if (data->state == 1)
                data->state = 0;
        }
        if (data->pos < 0.0f) {
            data->pos = 0.0f;
            data->target = 0.0f;
            data->speed = 0.0f;
            if (prop->sound22C >= 0) {
                sub_45460(prop->sound22C);
                prop->sound22C = -1;
            }
            other = propFindByName('TLDR');
            if (other->sound22C < 0)
                other->sound22C = sub_21780(522);
        }
        break;
    }
    sub_153240(prop->obj->mtx);
    angle = (top->y - bottom->y) * data->pos / -0.47f;
    turnBlade(prop, 1, 0, angle);
    turnBlade(prop, 2, 2, angle);
    turnBlade(prop, 3, 4, angle);
    turnBlade(prop, 4, 6, angle);
    turnBlade(prop, 7, 12, angle);
    turnBlade(prop, 5, 8, angle);
    turnBlade(prop, 8, 14, angle);
    turnBlade(prop, 6, 10, angle);
    prop->flags018 |= 2;
    prop->flags |= 0x200000;
    prop->pos.y = (top->y - bottom->y) * data->pos + bottom->y;
}

void sub_1E80E0(Action *event)
{
    Prop *who = event->unk44;
    Prop *prop = propFindByName('WNLF');
    Mover *data = prop->mover;

    if (who->player && data->state == 0) {
        sub_A5CE0(prop, 3, sub_1DFA60);
        data->state = 4;
    }
}

/* the lift of the silo (guess): one of its two wheels turns forwards, the other backwards, as it goes up and down */
void sub_1DE9C0(Prop *prop)
{
    Mover *data = prop->mover;
    float dt = 1.0f / dword_4E8CEC;
    float m[16];
    Vec3 at, *place, *hook, *left, *right;
    Prop *turret, *label;
    Mover *turretData;
    Emitter **emitter;
    float before, angle, speed;
    int i, sign, slow, back;

    dt *= dword_4E794C;
    place = sub_877C0(65, 0);
    hook = modelPoint(prop->obj->model, 0, 10);
    left = modelPoint(prop->obj->model, 0, 0);
    right = modelPoint(prop->obj->model, 0, 2);
    turret = propFindByName('STur');
    label = propFindByName('SUBL');
    turretData = turret ? turret->mover : 0;
    sub_227740(0);
    sub_227980(dword_78CED0, 636, 0);
    switch (data->state) {
    case 0:
    case 3:
        data->speed = 0.0f;
        data->target = data->pos;
        prop->flags &= ~0x4000000;
        break;
    case 1:
    case 2:
        before = data->speed;
        if (data->state == 1) {
            sign = 1;
            slow = data->speed > 0.0f && data->pos > (1.0f - data->target) * 0.5f + data->target;
            back = data->speed < 0.0f;
            if (turretData && turretData->state == 0)
                turretData->state = 1;
        } else {
            sign = -1;
            slow = data->speed < 0.0f && data->target * 0.5f > data->pos;
            back = data->speed > 0.0f;
        }
        if (!slow) {
            if (back)
                data->speed += sign * dt * 0.02f;
            else
                data->speed += sign * dt * 0.015f;
        } else {
            float limit = sign * 0.015f;

            data->speed = (sign * dt * -0.015f) + data->speed;
            if (limit > absf(data->speed))
                data->speed = limit;
        }
        if ((data->speed >= 0.0f && before <= 0.0f) || (data->speed <= 0.0f && before >= 0.0f))
            data->target = data->pos;
        data->pos += dt * data->speed;
        if (data->pos > 1.0f) {
            data->pos = 1.0f;
            data->target = 1.0f;
            data->speed = 0.0f;
            if (data->state == 1) {
                data->state = 0;
                emitter = &FIELD(Emitter *, data, 0x128);
                for (i = 0; i < 4; i++, emitter++) {
                    if (emitterValid(*emitter))
                        emitterDisable(*emitter);
                }
            }
        }
        if (data->pos < 0.0f) {
            data->pos = 0.0f;
            data->target = 0.0f;
            data->speed = 0.0f;
            if (data->state == 2)
                data->state = 3;
        }
        break;
    }
    prop->pos.y = place->y - (1.0f - data->pos) * 10.0f;
    if (label) {
        label->pos.x = prop->pos.x;
        label->pos.y = prop->pos.y;
        label->pos.z = prop->pos.z;
    }
    if (turret && turretData->state != 6 && turretData->state != 7) {
        turret->pos.x = prop->pos.x + hook->x;
        turret->pos.y = prop->pos.y + hook->y;
        turret->pos.z = prop->pos.z + hook->z;
    }
    emitter = &FIELD(Emitter *, data, 0x128);
    for (i = 0; i < 4; i++, emitter++) {
        if (emitterValid(*emitter)) {
            float a = (1.0f - data->pos) * 2.0f;
            sub_10EB10(*emitter, MIN(a, 1.0f), 1.0f);
        }
    }
    sub_153240(prop->obj->mtx);
    angle = data->pos * 31.415928f;
    sub_153550(prop->obj->mtx + 16, left->x, left->y, left->z);
    matFromEuler(m, 0.0f - angle, 0.0f, 0.0f);
    sub_153650(prop->obj->mtx + 16, m);
    sub_153550(m, 0.0f - left->x, 0.0f - left->y, 0.0f - left->z);
    sub_153650(prop->obj->mtx + 16, m);
    sub_153550(prop->obj->mtx + 32, right->x, right->y, right->z);
    matFromEuler(m, angle, 0.0f, 0.0f);
    sub_153650(prop->obj->mtx + 32, m);
    sub_153550(m, 0.0f - right->x, 0.0f - right->y, 0.0f - right->z);
    sub_153650(prop->obj->mtx + 32, m);
    speed = data->speed * 16.666668f;
    at.x = 33.72f;
    at.y = -20.47f;
    at.z = 0.89f;
    sub_468A0(&prop->sound228, &at, 502, (float)sqrt(speed), 50.0f, speed * 0.5f + 0.7f, 1);
    at.y -= 5.0f;
    sub_468A0(&FIELD(int, dword_75BC04, 0x7B8), &at, 3068, speed, 50.0f, 1.0f, 0);
    at.y = prop->centre.y + prop->pos.y;
    sub_468A0(&prop->sound22C, &at, 503, speed * 0.8f + 0.5f, 25.0f, 1.0f, 0);
}

void sub_1DF0C0(Damage *hit)
{
    Prop *prop = hit->target;

    prop->health = 3.4028235e38f;
    if (hit->unk14 == 21) {
        Vec3 dir;
        Prop *a, *wall, *c;

        dir.x = 0.3f;
        dir.y = 0.3f;
        dir.z = -0.759f;
        a = propFindByName('JQDR');
        wall = propFindByName('WALL');
        c = propFindByName('CDH1');
        sub_EFBD0(21, 0, &prop->pos, &dir, 0, prop, 0.0f, 1);
        sub_46D80(478, 0.0f, 1.0f, 1.0f, 0, 0);
        sub_1129B0(wall);
        propFree(prop);
        wall->obj->shownParts = 2;
        c->obj->shownParts = 0;
        sub_58670(a->obj, 1.0f);
        sub_2274C0(18, 0.0f);
        sub_2274C0(7, 5.0f);
    } else {
        sub_2274C0(19, 0.0f);
        sub_AD910(hit);
    }
}

/* fall until the ground is reached */
void sub_1DF1D0(Prop *prop)
{
    if (prop->pos.y - prop->unk1C0.y - 0.1f > prop->timer) {
        float step;
        prop->pos.y -= dword_4E794C * prop->unk0B8;
        step = 0.5f / dword_4E8CEC;
        prop->unk0B8 += step * dword_4E794C;
        prop->heading += dword_4E794C * 5.0f;
        prop->unk0C0 += dword_4E794C * 5.0f;
    } else {
        prop->pos.y = prop->unk1C0.y + prop->timer + 0.1f;
        if (prop->flags09C & 4) {
            sub_EFBD0(27, 23, &prop->pos, 0, prop->unk210, prop, 0.0f, 1);
            prop->flags09C &= ~4;
        }
        sub_A5CE0(prop, 3, 0);
        propFree(prop);
    }
}

void sub_1DF2F0(Damage *hit)
{
    Prop *prop = hit->target;

    prop->health -= hit->amount;
    if (prop->health <= 0.0f) {
        prop->health = 0.0f;
        prop->flags |= 0x40020000;
        prop->flags09C |= 4;
        prop->timer = 3.89f;
        sub_9E720(prop, 0);
        sub_A5CE0(prop, 3, sub_1DF1D0);
    }
}

/* a gas bottle that burns out (guess) */
void sub_1DF370(Prop *prop)
{
    Vec3 dir, from;
    int i;

    prop->unk1A4 -= dword_4E7944;
    if (prop->unk1A4 < 0) {
        Mover *data = prop->mover;
        Emitter **emitter;
        Prop *list[10];
        Vec3 up;
        int n;

        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        sub_A5CE0(prop, 4, 0);
        sub_9E720(prop, 0);
        emitter = &FIELD(Emitter *, data, 0x128);
        for (i = 0; i < 10; i++, emitter++) {
            if (emitterValid(*emitter)) {
                emitterRelease(*emitter);
                emitterHandleInit(emitter);
            }
        }
        sub_EFBD0(26, 0, &prop->pos, &up, 0, prop, 0.0f, 1);
        sub_183E50(&prop->pos, 10.0f);
        prop->obj->shownParts = 2;
        n = propGroupList('RPTT', list, 10);
        for (i = 0; i < n; i++) {
            if (list[i]->unk0C0 != 0.0f && list[i]->pos.x == prop->pos.x && list[i]->pos.y == prop->pos.y &&
                list[i]->pos.z == prop->pos.z)
                list[i]->obj->shownParts = 2;
        }
        sub_1129B0(prop);
    }
    for (i = 0; i < 8; i++) {
        float radius;
        int angle = (int)(((((syncRand() * 2.3283064e-10f) * 6.2831855f - 3.1415927f) * 0.7f)) * 325.94931f + 0.5f);

        radius = prop->unk1C0.y - 0.2f;
        from.z = dword_7A38A0[angle & 0x7FF] * radius;
        from.y = dword_7A38A0[(angle + 512) & 0x7FF] * radius;
        from.x = ((syncRand() * 2.3283064e-10f) * 2.0f - 1.0f) * prop->unk1C0.x * 1.1f;
        dir.x = from.x;
        dir.y = from.y;
        dir.z = from.z;
        normalize(&dir);
        from.x += prop->pos.x;
        from.z += prop->pos.z;
        from.y = ((from.y + prop->pos.y) + prop->centre.y) + 0.2f;
        puffAdd(1, prop->roomNum, &from, &dir, 1.0f, 0.4f, 0.7f);
    }
    for (i = 0; i < g_numPlayers + dword_7A2958; i++) {
        Chr *chr = dword_7A3580[i];

        if (chr && S32(chr, 0xBF0)) {
            if (DISTSQ(&chr->prop->pos, &prop->pos) < 2.7f) {
                Damage hit;

                sub_B91F0(&hit);
                hit.target = chr->prop;
                hit.amount = 0.01f;
                hit.unk14 = 21;
                hit.type = 21;
                hit.position = &prop->pos;
                hit.direction = &dir;
                sub_BB6C0(&hit);
            }
        }
    }
}

void sub_1DF8E0(Prop *prop)
{
    Mover *data = prop->mover;
    float dt;

    switch (data->state) {
    case 0:
        sub_A5CE0(prop, 3, 0);
        break;
    case 2:
        dt = 1.0f / dword_4E8CEC;
        dt *= dword_4E7944;
        data->pos += dt * (1.0f / 7.0f);
        if (data->pos >= 1.0f) {
            data->pos = 1.0f;
            data->state = 1;
        }
        dword_75BC04->unk7C0 = data->pos;
    case 1:
        prop->flags018 |= 2;
        break;
    }
}

void sub_1DF970(Prop *prop)
{
    Mover *data = prop->mover;

    sub_153240(prop->obj->mtx);
    switch (data->state) {
    case 1:
        sub_153440(prop->obj->mtx + 16, -0.4f);
        sub_153440(prop->obj->mtx + 32, 0.4f);
        break;
    case 2:
        sub_153440(prop->obj->mtx + 16, data->pos * -0.4f);
        sub_153440(prop->obj->mtx + 32, data->pos * 0.4f);
        break;
    default:
        sub_153240(prop->obj->mtx + 16);
        sub_153240(prop->obj->mtx + 32);
        break;
    }
    prop->flags |= 0x200000;
}

void sub_1E0990(void)
{
    emitterDefInit(&unk_75B558, 0, 0, 1, 1.5f, 809, 0, 1.0f);
    sub_111680(0x2A2A2700, 255, 0, 0.9f, 0.0f, 0.0f, 0.1f);
    sub_1117D0(0x24221D00, 0.3f);
    sub_1117F0(1.0f, 0.0f, 3.0f, 0.0f, 1.0f, 0.5f);
    sub_111860(180.0f, 360.0f, 0.0f, 2.0f);
    sub_111920(0.4f, 0.0f, 1.0f, 0.0f);
    sub_111960(20.0f);
    particleDefInit(&unk_75BAF8, (int)&unk_75B558, 0, 1, 0.0f, 0.0f, 0.06f);
    sub_111510(5.0f, 0.5f, 50.0f, 0.0f);
}

/* smoke of both engines */
static void sub_1E0A70(Prop *prop)
{
    Mover *data = prop->mover;

    if (data) {
        Vec3 way, left, right;
        Vec3 *a, *b;

        way.x = 0.0f;
        way.y = 0.0f;
        way.z = -1.0f;
        a = modelPoint(prop->obj->model, 0, 18);
        b = modelPoint(prop->obj->model, 0, 16);
        if (prop->name != 'CSPX') {
            matRotateVec(prop->obj->mtx, &way);
            left.x = a->x;
            left.y = a->y;
            left.z = a->z;
            matRotateVec(prop->obj->mtx, &left);
            left.x += prop->pos.x;
            left.y += prop->pos.y;
            left.z += prop->pos.z;
            right.x = b->x;
            right.y = b->y;
            right.z = b->z;
            matRotateVec(prop->obj->mtx, &right);
            right.x += prop->pos.x;
            right.y += prop->pos.y;
            right.z += prop->pos.z;
        } else {
            matRotateVec(prop->matrix, &way);
            left.x = a->x;
            left.y = a->y;
            left.z = a->z;
            matRotateVec(prop->matrix, &left);
            left.x += prop->pos.x;
            left.y += prop->pos.y;
            left.z += prop->pos.z;
            right.x = b->x;
            right.y = b->y;
            right.z = b->z;
            matRotateVec(prop->matrix, &right);
            right.x += prop->pos.x;
            right.y += prop->pos.y;
            right.z += prop->pos.z;
        }
        fxSetPos(FIELD(void *, data, 0x100), &left);
        fxSetConeAngle(FIELD(void *, data, 0x100), 30.0f);
        fxSetPos(FIELD(void *, data, 0x104), &right);
        fxSetConeAngle(FIELD(void *, data, 0x104), 30.0f);
    }
}

/* height of a surface above its middle */
float sub_1E0CB0(Prop *prop, float a, float b)
{
    float height;
    Mover *data = prop->mover;

    if (S32(data, 0x10) == 1)
        height = ((sineOf(dword_7DE318 * 0.22f) * 0.5f) + 0.5f) * 0.1f + F32(data, 0x34) + 0.02f;
    else {
        height = a * b;
        height = height * height + F32(data, 0x34);
    }
    return height;
}

void sub_1E0D40(Prop *prop, float angle)
{
    Vec3 axis;
    Vec3 *point = PART_POINTS(prop->obj->model, 0) + 2;

    axis.x = 0.0f;
    axis.y = 0.0f;
    axis.z = 1.0f;
    sub_153550(prop->obj->mtx, 0.0f, angle, 0.0f);
    sub_1536E0(prop->obj->mtx + 16, angle, &axis, point);
    matMul(prop->obj->mtx + 16, prop->obj->mtx + 16, prop->obj->mtx);
    sub_1536E0(prop->obj->mtx + 32, 0.0f - angle, &axis, partPoints(prop->obj->model, 0));
    matMul(prop->obj->mtx + 32, prop->obj->mtx + 32, prop->obj->mtx);
    prop->flags |= 0x200000;
}

void sub_1E17A0(Prop *prop)
{
    Unit *unit;
    KeyedProp *data = prop->keyed;
    int id = propGetTarget(prop);

    data->callback = sub_1E1740;
    if (id >= 0) {
        unit = propDataByName(id);
        if (unit && !unit->unkD8) {
            float dt = 1.0f / dword_4E8CEC;
            float angle = prop->unk0CC;
            dt *= dword_4E794C;
            prop->heading = mathWrapLerp(prop->heading, angle, dt, -180.0f, 180.0f);
            unit->unk1C = mathWrapLerp(unit->unk1C, unit->unk7C, dt, -180.0f, 180.0f);
            unit->unk24 = mathWrapLerp(unit->unk24, unit->unk80, dt, -180.0f, 180.0f);
        }
    }
}

void sub_1E1E00(Prop *prop)
{
    Mover *data = prop->mover;
    float pitch = (float)sqrt(F32(data, 0x18) * F32(data, 0x18) + F32(data, 0x1C) * F32(data, 0x1C) + F32(data, 0x20) * F32(data, 0x20)) + 1.0f;
    Prop *other = propFindByName('DRIV');

    if (other) {
        S32(other->obj, 0xDC) = S32(prop->obj, 0xDC);
        S32(other->obj, 0x108) = S32(prop->obj, 0x108);
    }
    other = propFindByName('PASS');
    if (other) {
        S32(other->obj, 0xDC) = S32(prop->obj, 0xDC);
        S32(other->obj, 0x108) = S32(prop->obj, 0x108);
    }
    sub_468A0(&prop->sound22C, (Vec3 *)data, 416, 2.0f, 75.0f, 1.0f, 0);
    if (prop->sound22C >= 0)
        sub_454B0(prop->sound22C, pitch);
}

void sub_1E1EE0(Prop *prop)
{
    Vec3 pos;
    float pitch = prop->velocity.y * (1.0f / 3.0f) + 1.0f;
    int sound = prop->modelNum == 251 ? 5673 : dword_75BC04->unk678;

    pos.x = prop->pos.x;
    pos.y = prop->pos.y;
    pos.z = prop->pos.z;
    pos.y -= 10.0f;
    sub_468A0(&prop->sound22C, &pos, sound, dword_75BC04->unk680 * 1.5f, dword_75BC04->unk67C, pitch, 1);
    if ((g_gameFlags & 0x40) && sub_59DD0(prop->obj)) {
        if (prop->handler[1]) {
            prop->handler[1](prop, 0);
            sub_A5CE0(prop, 1, 0);
        }
        propFree(prop);
    }
}

/* destroy the prop an action names */
void sub_1E2020(Action *action)
{
    Damage hit;
    Vec3 up;
    Prop *prop = propFindByName(action->def->name);

    if (prop) {
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        sub_B91F0(&hit);
        hit.target = prop;
        hit.amount = 1000.0f;
        hit.unk14 = 4;
        hit.type = 4;
        hit.position = &prop->pos;
        hit.direction = &up;
        sub_BB6C0(&hit);
    }
}

void sub_1E20B0(Prop *prop)
{
    prop->timer += (float)dword_4E7944;
    if (prop->pos.z > -72.0f && ((prop->pos.z < -2.0f && prop->timer > 2.0f) ||
                                 (prop->pos.z < -15.0f && prop->pos.z > -50.0f && prop->timer > 1.0f))) {
        Vec3 pos, rot;

        vecSet(&rot, 0.0f, 0.8f, 0.5f);
        vecCopy(&pos, &prop->pos);
        pos.y = -49.61f;
        pos.x += 1.5f;
        sub_111AE0(0, &dword_7AC660, 0, &pos, &rot);
        pos.x -= 3.0f;
        sub_111AE0(0, &dword_7AC660, 0, &pos, &rot);
        prop->timer = 0.0f;
    }
}

void sub_1E4ED0(Prop *prop)
{
    float m[16];
    Mover *data = prop->mover;
    Vec3 *point;

    sub_153240(prop->obj->mtx);
    matFromAxisAngle(prop->obj->mtx + 16, &data->axis.x, data->pos * 0.017453292f);
    matFromAxisAngle(prop->obj->mtx + 48, &data->axis.x, -1.1170107f);
    point = partPoints(prop->obj->model, 0);
    sub_153550(prop->obj->mtx + 32, 0.0f - point->x, 0.0f - point->y, 0.0f - point->z);
    sub_1533E0(m, DEG(F32(data, 0x14) * -10.0f));
    matMul(prop->obj->mtx + 32, prop->obj->mtx + 32, m);
    sub_153550(m, point->x, point->y, point->z);
    matMul(prop->obj->mtx + 32, prop->obj->mtx + 32, m);
    sub_1533E0(m, data->pos * 0.017453292f);
    matMul(prop->obj->mtx + 32, prop->obj->mtx + 32, m);
    prop->flags |= 0x200000;
}

/* the hatch of the submarine (guess): opens and shuts; the way through it is only there while it is open */
void sub_1E5030(Prop *prop)
{
    Mover *data = prop->mover;
    float move = 0.0f;
    int i;

    switch (data->state) {
    case 0:
        data->pos = 0.0f;
        prop->obj->shownParts |= 1;
        prop->flags &= ~0x4000000;
        pathDisableLink(sub_9D7C0(2187, 2242));
        break;
    case 1:
        for (i = 0; i < dword_4E7944; i++)
            move += 0.3f;
        data->pos += move;
        prop->obj->shownParts |= 1;
        if (data->pos >= 0.0f)
            data->state = 0;
        prop->flags018 |= 2;
        pathDisableLink(sub_9D7C0(2187, 2242));
        break;
    case 2:
        for (i = 0; i < dword_4E7944; i++)
            move -= (data->pos + 40.0f) * 0.0055555557f + 0.2f;
        data->pos += move;
        prop->obj->shownParts |= 1;
        if (data->pos <= -63.0f && prop->sound228 < 0) {
            SoundRequest sound;

            sub_45390(&sound);
            sound.id = 484;
            prop->sound228 = sub_45820(&sound);
        }
        if (data->pos <= -64.0f)
            data->state = 3;
        prop->flags018 |= 2;
        pathDisableLink(sub_9D7C0(2187, 2242));
        break;
    case 3:
        data->pos = -64.0f;
        prop->obj->shownParts &= ~1;
        if (prop->sound22C >= 0) {
            sub_45460(prop->sound22C);
            prop->sound22C = -1;
        }
        if (!sub_45540(prop->sound228))
            prop->sound228 = -1;
        pathEnableLink(sub_9D7C0(2187, 2242));
        prop->flags &= ~0x4000000;
        break;
    }
    data->unk14 += move;
    if (data->unkC8) {
        prop->flags018 |= 2;
        data->unkC8 = 0;
    }
}

/* the camera of the crane (guess): follows the sticks of the player and shows what the crane looks at */
void sub_1E5300(void *camera, Player *player)
{
    Prop *crane = propFindByName('CCRA');

    if (crane) {
        void *data = crane->data;
        float dt = tickSeconds();
        float up, zoom;
        int k;

        up = sub_42AE0(player->num, 1, 2, 1);
        zoom = sub_42AE0(player->num, 2, 4, 8);
        S32(data, 0x2C) = sub_42760(player->num) & S32(dword_7B0C7C, 0x20);
        if (S32(dword_7B0C7C, 0x24) & sub_42760(player->num)) {
            Chr *chr = player->prop->chr;

            sub_CBCF0(player->view, 0, player->prop);
            playerSetState(player, 2);
            sub_1B6650(chr);
        }
        F32(data, 0x24) += up * dt * 0.03f;
        F32(data, 0x28) += up * dt * 0.03f;
        for (k = 0; k < 2; k++) {
            if ((&F32(data, 0x24))[k] > 1.0f)
                (&F32(data, 0x24))[k] = 1.0f;
            if ((&F32(data, 0x24))[k] < -1.0f)
                (&F32(data, 0x24))[k] = -1.0f;
        }
        if (S32(data, 0) != 2) {
            F32(data, 4) += up * dt * 0.3f;
            if (F32(data, 4) < 0.0f)
                F32(data, 4) = 0.0f;
            if (F32(data, 4) > 0.81f)
                F32(data, 4) = 0.81f;
            F32(data, 0xC) += zoom * dt * 0.5f;
            if (F32(data, 0xC) < 0.25f)
                F32(data, 0xC) = 0.25f;
            if (F32(data, 0xC) > 0.95f)
                F32(data, 0xC) = 0.95f;
        }
        crane->flags |= 0x4000000;
        FIELD(Vec3, camera, 8).x = F32(data, 0x10) + dword_4FE6E8.x;
        FIELD(Vec3, camera, 8).y = F32(data, 0x14) + dword_4FE6E8.y;
        FIELD(Vec3, camera, 8).z = F32(data, 0x18) + dword_4FE6E8.z;
        {
            Vec3 *look = &FIELD(Vec3, camera, 0x38);

            look->x = F32(data, 0x24) * 0.3f + dword_4FE6F4[0];
            look->y = F32(data, 0x28) * 0.1f + dword_4FE6F4[1];
            look->z = dword_4FE6F4[2];
            normalize(look);
        }
    }
}

/* the matrices of the crane: bridge, hook and the three arms of the grab */
void sub_1E55C0(Prop *prop)
{
    void *data = prop->data;
    Vec3 *grab, *wheel, *wheel2, *axle, *axle2, *drum, *arm, *arm2, *arm3;
    float turn, drumTurn, axleTurn, open, along, down, slack;
    float m[16], m2[16];

    grab = modelPoint(prop->obj->model, 4, 0);
    wheel = modelPoint(prop->obj->model, 0, 0);
    wheel2 = modelPoint(prop->obj->model, 0, 2);
    axle = modelPoint(prop->obj->model, 4, 8);
    axle2 = modelPoint(prop->obj->model, 4, 10);
    drum = modelPoint(prop->obj->model, 0, 4);
    arm = modelPoint(prop->obj->model, 4, 4);
    arm2 = modelPoint(prop->obj->model, 4, 2);
    arm3 = modelPoint(prop->obj->model, 4, 6);
    turn = F32(data, 4) * -15.707964f;
    drumTurn = (F32(data, 8) * 15.707964f);
    axleTurn = (1.0f - F32(data, 0xC)) * 15.707964f;
    open = ((1.0f - F32(data, 0x20)) * 1.0995574f);
    along = F32(data, 0xC) * -5.429;
    down = F32(data, 8) * -9.4f;
    slack = 0.0f;
    if (propFindByName('SUBM')) {
        prop->flags |= 0x200000;
        sub_15BA10('TUR1');
        sub_15BA10('TUR2');
        if (down < -5.0f)
            slack = (down + 5.0f);
        sub_153240(prop->obj->mtx);
        sub_153240(prop->obj->mtx + 16);
        matFromEuler(m, 0.0f, 0.0f, turn);
        sub_153550(prop->obj->mtx + 32, wheel->x, wheel->y, wheel->z);
        sub_153650(prop->obj->mtx + 32, m);
        sub_153550(m2, 0.0f - wheel->x, 0.0f - wheel->y, 0.0f - wheel->z);
        sub_153650(prop->obj->mtx + 32, m2);
        sub_153550(prop->obj->mtx + 48, wheel2->x, wheel2->y, wheel2->z);
        sub_153650(prop->obj->mtx + 48, m);
        sub_153550(m2, 0.0f - wheel2->x, 0.0f - wheel2->y, 0.0f - wheel2->z);
        sub_153650(prop->obj->mtx + 48, m2);
        sub_153550(prop->obj->mtx + 64, 0.0f, 0.0f, along);
        matFromEuler(m, axleTurn, 0.0f, 0.0f);
        sub_153550(prop->obj->mtx + 80, axle->x, axle->y, axle->z + along);
        sub_153650(prop->obj->mtx + 80, m);
        sub_153550(m2, 0.0f - axle->x, 0.0f - axle->y, 0.0f - axle->z);
        sub_153650(prop->obj->mtx + 80, m2);
        sub_153550(prop->obj->mtx + 96, axle2->x, axle2->y, axle2->z + along);
        sub_153650(prop->obj->mtx + 96, m);
        sub_153550(m2, 0.0f - axle2->x, 0.0f - axle2->y, 0.0f - axle2->z);
        sub_153650(prop->obj->mtx + 96, m2);
        sub_153550(prop->obj->mtx + 224, drum->x, drum->y, along + drum->z);
        matFromEuler(m2, 0.0f, 0.0f, drumTurn);
        sub_153650(prop->obj->mtx + 224, m2);
        sub_153550(m2, 0.0f - drum->x, 0.0f - drum->y, 0.0f - drum->z);
        sub_153650(prop->obj->mtx + 224, m2);
        sub_153550(prop->obj->mtx + 176, 0.0f, 0.0f, along);
        sub_153550(prop->obj->mtx + 192, 0.0f, slack, along);
        sub_153550(prop->obj->mtx + 208, 0.0f, 0.0f, along);
        sub_153550(prop->obj->mtx + 112, grab->x, down + grab->y, along + grab->z);
        matFromEuler(m2, 0.0f, F32(data, 0x1C), 0.0f);
        sub_153650(prop->obj->mtx + 112, m2);
        sub_153550(m2, 0.0f - grab->x, 0.0f - grab->y, 0.0f - grab->z);
        sub_153650(prop->obj->mtx + 112, m2);
        matFromEuler(m, open, 0.0f, 0.0f);
        sub_1531D0(prop->obj->mtx + 128, prop->obj->mtx + 112);
        sub_153550(m2, arm->x, arm->y, arm->z);
        sub_153650(prop->obj->mtx + 128, m2);
        sub_153650(prop->obj->mtx + 128, m);
        sub_153550(m2, 0.0f - arm->x, 0.0f - arm->y, 0.0f - arm->z);
        sub_153650(prop->obj->mtx + 128, m2);
        sub_1531D0(prop->obj->mtx + 144, prop->obj->mtx + 112);
        sub_153550(m2, arm2->x, arm2->y, arm2->z);
        sub_153650(prop->obj->mtx + 144, m2);
        matFromEuler(m2, 0.0f, 2.0943952f, 0.0f);
        sub_153650(prop->obj->mtx + 144, m2);
        sub_153650(prop->obj->mtx + 144, m);
        matFromEuler(m2, 0.0f, -2.0943952f, 0.0f);
        sub_153650(prop->obj->mtx + 144, m2);
        sub_153550(m2, 0.0f - arm2->x, 0.0f - arm2->y, 0.0f - arm2->z);
        sub_153650(prop->obj->mtx + 144, m2);
        sub_1531D0(prop->obj->mtx + 160, prop->obj->mtx + 112);
        sub_153550(m2, arm3->x, arm3->y, arm3->z);
        sub_153650(prop->obj->mtx + 160, m2);
        matFromEuler(m2, 0.0f, -2.0943952f, 0.0f);
        sub_153650(prop->obj->mtx + 160, m2);
        sub_153650(prop->obj->mtx + 160, m);
        matFromEuler(m2, 0.0f, 2.0943952f, 0.0f);
        sub_153650(prop->obj->mtx + 160, m2);
        sub_153550(m2, 0.0f - arm3->x, 0.0f - arm3->y, 0.0f - arm3->z);
        sub_153650(prop->obj->mtx + 160, m2);
    }
}

/* the crane at the submarine: while a player holds its lever the grab goes down, closes and takes one of the two turrets or the big one, if it hangs right over it; then it comes up again. */
void sub_1E5EB0(Prop *prop)
{
    LevelCrane *crane = prop->data;
    float along = crane->unk0C * -5.429;
    float dt = (1.0f / dword_4E8CEC) * dword_4E794C;
    Vec3 *grab = modelPoint(prop->obj->model, 4, 0);
    float down = crane->unk08 * -9.4f;
    Prop *submarine = propFindByName('SUBM');
    int ready, i, watched;
    Prop *big;
    Mover *bigData;
    Prop *turret[2];

    if (!submarine)
        return;
    ready = submarine->mover->state == 0;
    big = propFindByName('STur');
    bigData = big ? big->mover : 0;
    watched = 0;
    if (!dword_4E7944)
        return;
    turret[0] = sub_15BA10('TUR1');
    turret[1] = sub_15BA10('TUR2');
    for (i = 0; i < g_numPlayers; i++) {
        if (g_players[i].view->cameraDef == unk_4FE4A0)
            watched = 1;
    }
    prop->pos.x = crane->unk04 * (43.7f - 30.0f) + 30.0f;
    if (!crane->unk00)
        prop->flags &= ~0x4000000;
    else
        prop->flags |= 0x4000000;
    prop->flags018 |= 2;
    crane->grab.x = grab->x + prop->pos.x;
    crane->grab.y = grab->y + down + prop->pos.y;
    crane->grab.z = prop->pos.z + grab->z + along;
    for (i = 0; i < 2; i++) {
        crane->over[i] = 0;
        if (turret[i] && crane->unk08 > 0.9f) {
            float dx = turret[i]->pos.x - crane->grab.x;
            float dz = turret[i]->pos.z - crane->grab.z;

            if (absf(dx) < 1.5f && absf(dz) < 1.5f)
                crane->over[i] = 1;
        }
    }
    if (crane->unk00 != 3 && crane->lever) {
        crane->unk08 += (dt * 0.3f);
        crane->unk00 = 1;
        if (crane->unk08 > 1.0f) {
            Prop *held = 0;
            float closed = crane->unk20;

            if (prop->sound22C >= 0) {
                sub_45460(prop->sound22C);
                prop->sound22C = -1;
            }
            crane->unk00 = 2;
            crane->unk08 = 1.0f;
            crane->unk20 += dt;
            if (crane->unk20 >= 1.0f) {
                crane->unk20 = 1.0f;
                if (prop->sound228 >= 0) {
                    sub_45460(prop->sound228);
                    prop->sound228 = -1;
                }
            } else if (prop->sound228 < 0) {
                SoundRequest sound;

                sub_45390(&sound);
                sound.id = 505;
                prop->sound228 = sub_45820(&sound);
            }
            for (i = 0; i < 3 && !held; i++) {
                Prop *target = 0;

                switch (i) {
                case 0:
                    target = turret[0];
                    break;
                case 1:
                    target = turret[1];
                    break;
                case 2:
                    target = big;
                    break;
                }
                if (target && (i != 2 || (bigData->state != 6 && bigData->state != 7 && sub_9E960(prop, big)))) {
                    Vec3 *finger[3][2];
                    int hit[3][2];
                    int hits = 0;
                    float x, z, dx, dz;

                    x = target->centre.x + target->pos.x;
                    z = target->centre.z + target->pos.z;
                    dx = x - crane->grab.x;
                    dz = z - crane->grab.z;
                    finger[0][0] = modelPoint(prop->obj->model, 7, 0);
                    finger[1][0] = modelPoint(prop->obj->model, 7, 2);
                    finger[2][0] = modelPoint(prop->obj->model, 7, 4);
                    finger[0][1] = modelPoint(prop->obj->model, 4, 12);
                    finger[1][1] = modelPoint(prop->obj->model, 4, 14);
                    finger[2][1] = modelPoint(prop->obj->model, 4, 16);
                    if (i == 2) {
                        int k, n;

                        for (k = 0; k < 3; k++) {
                            Vec3 dir;
                            float m[16];

                            dir.x = (crane->back ? 1 : -1) * 0.65f;
                            dir.y = -0.2f;
                            dir.z = 0.65f;
                            sub_153440(m, k * 2.0943952f + crane->turn);
                            matRotateVec(m, &dir);
                            dir.x *= 0.3f;
                            dir.y *= 0.3f;
                            dir.z *= 0.3f;
                            for (n = 0; n < 2; n++) {
                                Vec3 *tip = finger[k][n];
                                Vec3 from, at, normal;

                                from.x = tip->x;
                                from.y = tip->y;
                                from.z = tip->z;
                                if (n)
                                    from.y -= 0.1f;
                                matTransformPoint(prop->obj->mtx + dword_4FE700[k] * 16, &from);
                                from.x += prop->pos.x;
                                from.y += prop->pos.y;
                                from.z += prop->pos.z;
                                hit[k][n] = sub_919D0(target->obj, &from, &dir, 0, &at, &normal, 0);
                                if (hit[k][n])
                                    hits++;
                            }
                        }
                    }
                    if (absf(dx) < 0.6f && absf(dz) < 0.6f) {
                        float goal;

                        goal = (z - grab->z - prop->pos.z) / -5.429;
                        crane->unk04 += ((x - grab->x - 30.0f) / (43.7f - 30.0f) - crane->unk04) * dt * 2.0f;
                        crane->unk0C += (goal - crane->unk0C) * dt * 2.0f;
                        if (crane->unk20 >= 1.0f && ready) {
                            held = target;
                            if (i == 2)
                                bigData->state = 6;
                        }
                    } else if (hits) {
                        crane->unk20 = closed;
                        crane->back = 1 - crane->back;
                    }
                }
            }
            if (held) {
                float turn = crane->turn * 57.295776f;

                crane->held = held;
                crane->heldTurn = held->heading - turn;
                crane->heldHeight = crane->grab.y - held->pos.y;
                crane->unk00 = 3;
            }
        } else if (prop->sound22C < 0) {
            SoundRequest sound;

            sub_45390(&sound);
            sound.id = 504;
            prop->sound22C = sub_45820(&sound);
        }
    } else if (!crane->lever && crane->unk00 == 2) {
        crane->unk00 = 1;
    }
    if (crane->back) {
        crane->turn -= dt * 1.5707964f;
        if (crane->turn < 0.0f)
            crane->turn += 6.2831855f;
    } else {
        crane->turn += dt * 1.5707964f;
        if (crane->turn > 6.2831855f)
            crane->turn -= 6.2831855f;
    }
    if (crane->held) {
        crane->heading = crane->turn * 57.295776f + crane->heldTurn;
        if (crane->held->kind != 8) {
            crane->held->pos.x = crane->grab.x;
            crane->held->pos.y = crane->grab.y - crane->heldHeight;
            crane->held->pos.z = crane->grab.z;
            crane->held->heading = crane->heading;
            crane->held->unk0C4 = crane->heading;
        }
    }
    if (!crane->lever || crane->unk00 == 3) {
        crane->unk08 -= dt * 0.2f;
        if (crane->unk08 < 0.3f) {
            if (prop->sound22C >= 0) {
                sub_45460(prop->sound22C);
                prop->sound22C = -1;
            }
            crane->unk08 = 0.3f;
        } else {
            int volume = watched ? 100 : 50;

            if (prop->sound22C < 0) {
                SoundRequest sound;

                sub_45390(&sound);
                sound.id = 504;
                prop->sound22C = sub_45820(&sound);
            }
            if (prop->sound22C >= 0)
                sub_454E0(prop->sound22C, volume, volume);
        }
        if (crane->unk00 != 3 || (crane->unk08 < 0.8f && !crane->lever)) {
            crane->unk20 -= dt * 2.0f;
            if (crane->unk20 < 0.8f && crane->held) {
                if (crane->held == big) {
                    Vec3 push;

                    push.x = 1.5f;
                    push.y = 0.0f;
                    push.z = 3.0f;
                    sub_2274C0(14, 10.0f);
                    bigData->state = 7;
                    bigData->unkA4 = 0.0f;
                    if (!crane->held->body) {
                        crane->held->body = sub_16C170(crane->held, 1);
                        sub_172760(crane->held->body, crane->held, 2, 8, 0x200980);
                    }
                    sub_167BC0(crane->held->body, &push.x);
                }
                crane->held = 0;
            }
            if (crane->unk20 < 0.0f) {
                crane->unk20 = 0.0f;
                if (prop->sound228 >= 0) {
                    sub_45460(prop->sound228);
                    prop->sound228 = -1;
                }
            } else {
                int volume = watched ? 100 : 50;

                if (prop->sound228 < 0) {
                    SoundRequest sound;

                    sub_45390(&sound);
                    sound.id = 505;
                    prop->sound228 = sub_45820(&sound);
                }
                if (prop->sound228 >= 0)
                    sub_454E0(prop->sound228, volume, volume);
            }
        }
        if (crane->unk08 == 0.3f && crane->unk20 == 0.0f)
            crane->unk00 = 0;
    }
    crane->lever = 0;
    crane->unk24 *= 0.98f;
    crane->unk28 *= 0.98f;
}

/* a player takes over the camera, unless one has already */
void sub_1E69E0(Action *event)
{
    Prop *who = event->unk44;
    int busy = 0;
    int i;

    for (i = 0; i < g_numPlayers; i++)
        if (g_players[i].state == 0x100000 || g_players[i].state == 0x100)
            busy = 1;
    if (who && who->player && !busy) {
        void *data = who->data;
        sub_1E5300(unk_4FE4A0, who->player);
        sub_CB450(who->player->view, unk_4FE4A0, who);
        playerSetState(who->player, 0x100000);
        who->player->unk1574 = 27;
        sub_1B6540(data);
    }
}

void sub_1E6A90(Prop *prop)
{
    float m[16];
    Mover *data = prop->mover;
    Vec3 *point = partPoints(prop->obj->model, 0);
    float angle, dt;

    dt = 1.0f / dword_4E8CEC;
    dt *= dword_4E794C;
    if (data->state == 1) {
        data->pos += dt * 0.5f;
        if (data->pos > 1.0f) {
            data->pos = 1.0f;
            prop->flags &= ~0x4000000;
            prop->obj->shownParts = 0;
        }
    } else {
        data->pos -= dt * 0.5f;
        if (data->pos < 0.0f) {
            data->pos = 0.0f;
            prop->flags &= ~0x4000000;
        }
    }
    angle = cosineOf(data->pos * 3.1415927f);
    angle = (1.0f - (angle + 1.0f) * 0.5f) * -1.5707964f;
    sub_153550(prop->obj->mtx, point->x, point->y, point->z);
    matFromEuler(m, 0.0f, 0.0f, angle);
    sub_153650(prop->obj->mtx, m);
    sub_153550(m, 0.0f - point->x, 0.0f - point->y, 0.0f - point->z);
    sub_153650(prop->obj->mtx, m);
    sub_153240(prop->obj->mtx + 16);
}

/* fire from one of the two barrels in turn */
void sub_1E6C20(Prop *prop, Vec3 *dir)
{
    float spread = ((syncRand() * 2.3283064e-10f) - 0.5f) * 0.2f;
    Mover *data = prop->mover;
    Vec3 *barrel[2];
    Vec3 pos, speed, *point;
    float m[16];
    int which = data->unkA0;

    barrel[0] = modelPoint(prop->obj->model, 0, 4);
    barrel[1] = modelPoint(prop->obj->model, 0, 6);
    (&data->unk50)[which] = 1.0f;
    data->unkA0 = 1 - data->unkA0;
    point = barrel[which];
    pos.x = point->x;
    pos.y = point->y;
    pos.z = point->z;
    if (prop->body) {
        matRotateVec(prop->obj->mtx, &pos);
    } else {
        sub_153440(m, prop->heading * 0.017453292f);
        matRotateVec(m, &pos);
    }
    pos.x += prop->pos.x;
    pos.y += prop->pos.y;
    pos.z += prop->pos.z;
    sub_DFEC0(0, 0, 1.3f, -1, &pos, dir, -1);
    if (prop->body) {
        Vec3 push;
        float force = data->unkA4 > 20.0f ? 24000.0f : 12000.0f;

        push.x = 0.0f - dir->x * force;
        push.y = 0.0f - dir->y * force;
        push.z = 0.0f - dir->z * force;
        sub_16C710(prop->body, &pos, &push);
    }
    pos.x += dir->x * spread;
    pos.y += dir->y * spread;
    pos.z += dir->z * spread;
    {
        SoundRequest sound;

        speed.x = dir->x * 3.0f;
        speed.y = dir->y * 3.0f;
        speed.z = dir->z * 3.0f;
        sub_45390(&sound);
        sound.volume = 1.5f;
        sound.hasPos = 1;
        sound.id = 517;
        sound.pos.x = pos.x;
        sound.pos.y = pos.y;
        sound.pos.z = pos.z;
        sub_45820(&sound);
        sub_EA9C0(4, &pos, &speed, 1.0f, prop, 0, 6, 0, prop->roomNum, 0, 2, 0.0f);
    }
}

/* the gun turret on the lift: looks for the two characters of a team, turns to them and fires */
void sub_1E6F00(Prop *prop)
{
    Mover *data = prop->mover;
    float dt = 1.0f / dword_4E8CEC;
    float turn, rate;
    float m[16];
    Vec3 dir;
    Prop *target;
    int i, soon, who = 0;

    dt *= dword_4E794C;
    turn = data->unk14 - data->pos;
    if (turn < -2.0f)
        turn += 4.0f;
    else if (turn > 2.0f)
        turn -= 4.0f;
    rate = 3.0f;
    if (data->state != 5)
        rate = 1.6f;
    data->pos += (rate * turn) * dt;
    if (data->state != 6 && data->state != 7)
        prop->heading = data->pos * 90.0f;
    for (i = 0; i < dword_4E7944; i++) {
        data->unk50 *= 0.85f;
        F32(data, 0x54) *= 0.85f;
    }
    if (data->state != 7) {
        sub_153240(prop->obj->mtx);
        sub_153550(prop->obj->mtx + 16, (F32(data, 0x54) + data->unk50) * 0.3f, 0.0f, 0.0f);
        sub_153240(prop->obj->mtx + 32);
    }
    switch (data->state) {
    case 1:
        if (prop->pos.y > -30.0f) {
            data->state = 3;
            break;
        }
        if (prop->pos.y > -33.5f) {
            if (syncRand() * 2.3283064e-10f < dword_4E794C * 0.08f) {
                dir.x = -1.0f;
                dir.y = 0.0f;
                dir.z = 0.0f;
                sub_153440(m, prop->heading * 0.017453292f);
                matRotateVec(m, &dir);
                sub_1E6C20(prop, &dir);
            }
        }
        if (turn > -0.1f && turn < 0.1f) {
            data->state = 2;
            data->unkA4 = (syncRand() * 2.3283064e-10f) * 0.4f;
        }
        break;
    case 2:
        data->unkA4 -= dt;
        if (data->unkA4 < 0.0f) {
            data->state = 1;
            data->unk14 = (syncRand() * 2.3283064e-10f) * 4.0f - 2.0f;
        }
        break;
    case 3:
        if (turn > -0.1f && turn < 0.1f) {
            data->state = 4;
            data->unkA4 = (syncRand() * 2.3283064e-10f) * 0.4f;
        }
        break;
    case 4:
        data->unkA4 -= dt;
        if (data->unkA4 < 0.0f) {
            data->state = 3;
            data->unk14 = (syncRand() * 2.3283064e-10f) * 4.0f - 2.0f;
        }
        break;
    case 5:
        target = FIELD(Prop *, data, 0x150);
        data->unk14 = ((float)atan2(target->pos.x - prop->pos.x, target->pos.z - prop->pos.z) + 1.5707964f) * 0.63661975f;
        if (data->unk14 > 2.0f)
            data->unk14 -= 4.0f;
        data->unkA4 += dt;
        if (data->unkA4 > 1.0f || target->health <= 0.0f) {
            data->state = 3;
            data->unk14 = 0.0f;
            FIELD(Prop *, data, 0x150) = 0;
        } else {
            float wait = (float)((dword_4E8CEC == 60) + 3), pause;

            if (sub_1DE7A0(prop, target))
                data->unkA4 = 0.0f;
            pause = data->speed == 0.0f ? 50.0f : wait;
            if ((float)dword_7DE318 - pause > F32(data, 0x38)) {
                Chr *chr;

                target = FIELD(Prop *, data, 0x150);
                chr = target->chr;
                dir.x = target->pos.x - prop->pos.x;
                dir.y = F32(chr, 0xBB8) + 0.1f - prop->pos.y;
                dir.z = target->pos.z - prop->pos.z;
                normalize(&dir);
                if (dir.y < -0.2f)
                    dir.y = -0.2f;
                F32(data, 0x38) = (float)dword_7DE318;
                if (data->speed == 0.0f)
                    data->speed = (float)((syncRand() & 7) + 8);
                else
                    data->speed -= 1.0f;
                sub_1E6C20(prop, &dir);
            }
        }
        break;
    case 6:
        data->unk14 = data->pos;
        if (syncRand() * 2.3283064e-10f < dword_4E794C * 0.05f) {
            dir.x = -1.0f;
            dir.y = 0.0f;
            dir.z = 0.0f;
            sub_153440(m, prop->heading * 0.017453292f);
            matRotateVec(m, &dir);
            sub_1E6C20(prop, &dir);
        }
        break;
    case 7:
        soon = data->unkA4 > 3.0f && (data->unkA4 < 10.0f || prop->pos.y > -25.6f);
        data->unkA4 += dt;
        if ((soon && syncRand() * 2.3283064e-10f < dword_4E794C * 0.15f) ||
            (!soon && data->unkA4 > 20.0f && syncRand() * 2.3283064e-10f < dword_4E794C * 0.01f)) {
            dir.x = -1.0f;
            dir.y = 0.0f;
            dir.z = 0.0f;
            matRotateVec(prop->obj->mtx, &dir);
            sub_1E6C20(prop, &dir);
        }
        if (prop->pos.y < -50.0f) {
            propFree(prop);
            return;
        }
        break;
    }
    if (data->state == 3 || data->state == 4) {
        for (; who < 2; who++) {
            Chr *chr = &g_chrs[who];

            if (chr->team == g_chrs[0].team && chr->prop && chr->prop->health > 0.0f && sub_1DE7A0(prop, chr->prop)) {
                FIELD(Prop *, data, 0x150) = chr->prop;
                data->state = 5;
                data->unkA4 = 0.0f;
            }
        }
    }
}

void sub_1E7700(Damage *hit)
{
    RayHit surface;

    rayHitGet(&surface);
    if (surface.part == 1)
        sub_AD910(hit);
    if (((dword_4DEB28[hit->type].flags & 2) && hit->target->health == 0.0f) || hit->unk14 == 17) {
        if (!hit->target->unk1A4) {
            if (hit->unk14 != 17)
                hit->target->unk1A4 = (int)((syncRand() * 2.3283064e-10f - 0.5f) * dword_4E8CEC + dword_4E8CEC * 4);
            else
                hit->target->unk1A4 = 1;
            sub_A5CE0(hit->target, 4, sub_1DF370);
        }
    }
}

/* close the door 'WLDR' and start sub_1E01F0 when a player is near */
static void sub_1E8130(Prop *prop)
{
    Prop *door = sub_B2350('WLDR');
    int i;

    for (i = 0; i < g_numPlayers; i++) {
        Chr *chr = dword_7A3580[i];
        Vec3 at;

        at.x = prop->centre.x + prop->pos.x;
        at.y = prop->centre.y + prop->pos.y;
        at.z = prop->centre.z + prop->pos.z;
        if (DISTSQ((Vec3 *)&chr->prop->player->unk0A8, &at) < 0.7f) {
            if (sub_B0F60(door))
                sub_B2330(door);
            if (dword_75BC04->unk668)
                sub_1E01F0();
        }
    }
}

/* moves up and down between two heights: state 0 at rest, 1 moving in jerks, 3 sub_1E8130 */
void sub_1E8210(Prop *prop)
{
    Mover *data = prop->mover;
    float dt = 1.0f / dword_4E8CEC;
    Vec3 *end;
    Vec3 from;                  /* only the height is used; the frame of the original has the room of a whole vector */
    int i;

    dt *= dword_4E794C;
    end = sub_877C0(15, 0);
    from.y = prop->unk0A8.y;
    if (data->state == 3) {
        sub_1E8130(prop);
        return;
    }
    switch (data->state) {
    case 0:
    case 3:
        data->speed = 0.0f;
        data->target = 0.0f;
        prop->flags &= ~0x4000000;
        if (prop->sound22C >= 0) {
            sub_45460(prop->sound22C);
            prop->sound22C = -1;
        }
        break;
    case 1: {
        float speed = data->speed;
        float pos = data->pos;
        float part;

        part = (float)fmod(data->pos, 0.01f);
        data->speed = part * 100.0f - 0.1f + 1.0f;
        data->speed *= 0.05f;
        data->pos += data->speed * dt;
        if (speed > data->speed || pos == 0.0f && speed == 0.0f) {
            data->target -= 0.00099999993f;
            for (i = 0; i < g_numPlayers; i++) {
                Chr *chr = dword_7A3580[i];
                Vec3 at;

                vecAdd(&at, &prop->centre, &prop->pos);
                if (DISTSQ((Vec3 *)&chr->prop->player->unk0A8, &at) < 0.7f) {
                    playerSetShake(chr->prop->player, 0.1f, 0.015f, 0.007f);
                    chr->prop->player->unkFBC = 0.45f;
                    chr->prop->player->unkFC0 = 0.35f;
                }
            }
        }
        if (data->target + data->pos > 1.0f) {
            data->pos = 1.0f;
            data->target = 0.0f;
            data->speed = 0.0f;
            if (data->state == 1)
                data->state = 0;
        }
        if (data->target + data->pos < 0.0f)
            data->target = data->pos;
        break;
    }
    }
    prop->flags018 |= 2;
    prop->pos.y = (data->target + data->pos) * (end->y - from.y) + from.y;
}

/* a piece of a plane that breaks up; way is turned round. Arguments: pos eax, model ecx, way edi, the others on the stack */
static void sub_1E84E0(Vec3 *pos, int model, Vec3 *way, Vec3 *speed, int weight, void *matrix)
{
    Vec3 none2 = { 0.0f, 0.0f, 0.0f }, none = { 0.0f, 0.0f, 0.0f };
    Vec3 at, push, dir, off;             /* off: how far beside the middle the push takes hold (guess) */
    Prop *piece;

    at.x = pos->x;
    at.y = pos->y;
    at.z = pos->z;
    at.x += way->x;
    at.y += way->y;
    at.z += way->z;
    dir.x = pos->x;
    dir.y = pos->y;
    dir.z = pos->z;
    dir.x -= dword_7B0C7C->unk0B4.x;
    dir.y -= dword_7B0C7C->unk0B4.y;
    dir.z -= dword_7B0C7C->unk0B4.z;
    normalize(&dir);
    if ((syncRand() * 2.3283064e-10f) < 0.75f)
        piece = sub_A6FD0(model, &at, &none, 0, 0);
    else
        piece = sub_A6EC0(1, model, &at, &none2, 0, 0);
    piece->flags09C |= 2;
    piece->flags = piece->flags & ~0x4000 | 0x8060;
    piece->rooms[0] = 213;
    piece->roomNum = 213;
    piece->state = 0;
    piece->unk1A4 = dword_4E8CEC * 15;
    sub_1531D0(piece->matrix, matrix);
    piece->flags &= ~0x1000;
    push.x = ((syncRand() * 2.3283064e-10f) - 0.5f) * 80000.0f + way->x * 15000.0f - dir.x * 25.0f;
    push.y = ((syncRand() * 2.3283064e-10f) - 0.5f) * 80000.0f + way->y * 15000.0f - dir.y * 25.0f;
    push.z = ((syncRand() * 2.3283064e-10f) - 0.5f) * 80000.0f + way->z * 15000.0f - dir.z * 25.0f;
    piece->body = sub_16C170(piece, 2);
    if (!piece->body) {
        propFree(piece);
        return;
    }
    sub_172760(piece->body, piece, 3, weight, 0x202180);
    way->x = 0.0f - way->x;
    way->y = 0.0f - way->y;
    way->z = 0.0f - way->z;
    sub_167CE0(piece->body, speed);
    vecRandom(&off);
    off.x *= 0.2f;
    off.y *= 0.2f;
    off.z *= 0.2f;
    at.x += off.x;
    at.y += off.y;
    at.z += off.z;
    push.x *= 3.0f;
    push.y *= 3.0f;
    push.z *= 3.0f;
    sub_16C710(piece->body, &at, &push);
    sub_A5CE0(piece, 4, sub_1E07B0);
    if (piece->data)
        emitterHandleInit(&FIELD(Emitter *, piece->data, 0x128));
}

void sub_1E8920(int bits)
{
    Prop *prop = propFindByName('WNLF');
    Mover *data = prop->mover;
    Vec3 *pos = sub_877C0(15, 0);

    dword_75BC04->unk668 = (char)(bits & 0x80) != 0;
    data->state = bits & 0x7F;
    switch (data->state) {
    case 4:
        prop->unk0C8 = -10.0f;
        prop->unk032 = 2;
        prop->pos.y = pos->y - 0.02f;
        prop->pos.x = prop->unk0A8.x;
        prop->pos.z = prop->unk0A8.z;
        sub_A5CE0(prop, 3, sub_1E4640);
        break;
    case 0:
    case 1:
        prop->unk032 = 1;
        data->pos = 1.0f;
        data->target = 0.0f;
        data->state = 0;
        vecCopy(&prop->pos, pos);
        sub_A5CE0(prop, 3, sub_1E4640);
        break;
    case 2:
    case 3:
        prop->unk032 = 1;
        data->pos = 0.0f;
        data->target = 0.0f;
        data->state = 3;
        sub_A5CE0(prop, 3, sub_1E8210);
        break;
    }
}

void sub_1E8A50(int bits)
{
    Prop *prop = propFindByName('CYEV');
    Mover *data = prop->mover;
    Prop *other = propFindByName('TLDR');
    Mover *otherData = other->mover;
    Vec3 *start = sub_877C0(97, 0);
    Vec3 *end = sub_877C0(95, 0);

    data->state = bits & 0x7F;
    otherData->state = bits >> 8;
    switch (data->state) {
    case 0:
    case 1:
        data->pos = 1.0f;
        data->target = 1.0f;
        data->state = 0;
        prop->pos.x = start->x;
        prop->pos.y = start->y;
        prop->pos.z = start->z;
        sub_A5CE0(prop, 3, sub_1E77E0);
        break;
    case 2:
    case 3:
        data->target = 0.0f;
        data->pos = 0.0f;
        data->state = 3;
        prop->pos.x = end->x;
        prop->pos.y = end->y;
        prop->pos.z = end->z;
        sub_A5CE0(prop, 3, 0);
        break;
    }
    switch (otherData->state) {
    case 0:
        otherData->pos = 0.0f;
        sub_A5CE0(other, 3, 0);
        break;
    case 1:
        otherData->pos = 1.0f;
        sub_A5CE0(other, 3, sub_1DF8E0);
        sub_1E1470();
        dword_75BC04->unk7C0 = otherData->pos;
        break;
    case 2:
        otherData->pos = 0.0f;
        sub_A5CE0(other, 3, sub_1DF8E0);
        sub_1E1470();
        break;
    }
}

/* what sub_1E8920 and sub_1E8A50 put back */
static __inline int hatchBits(void)
{
    Prop *prop = propFindByName('WNLF');
    Mover *data = prop->mover;

    return (dword_75BC04->unk668 ? 0x80 : 0) | data->state;
}

static __inline int doorBits(void)
{
    Prop *a = propFindByName('CYEV');
    Mover *first = a->mover;
    Prop *b = propFindByName('TLDR');
    Mover *second = b->mover;

    return (second->state << 8) | first->state;
}

/* events of an objective: at a checkpoint the pieces that are left are written down, afterwards they are put back */
void sub_1E8BD0(void *objective, int event)
{
    switch (event) {
    case 2:
        dword_75B628.hatches = hatchBits();
        dword_75B628.doors = doorBits();
        sub_1E4740();
        sub_1E4660();
        break;
    case 1:
        sub_1E8920(dword_75B628.hatches);
        sub_1E8A50(dword_75B628.doors);
        sub_1E4790(0);
        sub_1E46D0();
        break;
    }
}

/* the record of the crane (guess), kept in the level's own */
static void sub_1E8C80(Prop *prop)
{
    LevelCrane *crane = &dword_75BC04->crane;

    prop->data = crane;
    memset(crane, 0, sizeof(LevelCrane));
    crane->unk04 = 0.1f;
    crane->unk08 = 0.3f;
    crane->unk0C = 0.61f;
    crane->unk00 = 0;
    crane->unk20 = 0.0f;
    sub_966E0(prop->obj, 1, 0.0f);
    sub_A5CE0(prop, 3, sub_1E5EB0);
    sub_A5CE0(prop, 2, sub_1E55C0);
}

/* a plane is hit; when nothing is left of it, it breaks into five pieces */
void sub_1E8D00(Damage *hit)
{
    Prop *prop = hit->target;

    if (prop && (prop->name == 'SPEN' || (prop->name == 'CSPX' && hit->amount < 1000.0f)))
        return;
    if (!hit->attacker || (hit->attacker->modelNum != 624 && hit->attacker->modelNum != 623 && hit->attacker->modelNum != 625))
        prop->health -= hit->amount;
    if (prop->health <= 0.0f) {
        Vec3 dir, at, speed, pos, way, point[5];
        float m[16];
        int i, model = prop->modelNum;

        at.x = 0.0f;
        at.y = 0.0f;
        at.z = 2.0f;
        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 1.0f;
        prop->health = 0.0f;
        pos.x = prop->pos.x;
        pos.y = prop->pos.y;
        pos.z = prop->pos.z;
        if (prop->name != 'CSPX')
            matRotateVec(prop->obj->mtx, &dir);
        else
            dir.z = -1.0f;
        speed.x = dir.x * 30.0f;
        speed.y = dir.y * 30.0f;
        speed.z = dir.z * 30.0f;
        way.x = dir.x * 3.0f;
        way.y = dir.y * 3.0f;
        way.z = dir.z * 3.0f;
        at.x = prop->pos.x + way.x;
        at.y = prop->pos.y + way.y;
        at.z = prop->pos.z + way.z;
        sub_EFBD0(16, 0, &at, &dir, 0, 0, 0.0f, 1);
        if (prop->name != 'CSPX')
            sub_1531D0(m, prop->obj->mtx);
        else
            sub_1531D0(m, prop->matrix);
        for (i = 0; i < 5; i++) {
            Vec3 *from;

            if (model == 624)
                from = modelNumPoint(prop->obj->model, i + 3);
            else
                from = modelNumPoint(prop->obj->model, i + 7);
            point[i].x = from->x;
            point[i].y = from->y;
            point[i].z = from->z;
            matRotateVec(m, &point[i]);
        }
        propFree(prop);
        for (i = 0; i < 5; i++) {
            if (model == 624)
                sub_1E84E0(&pos, dword_4FE848[i].model, &point[i], &speed, dword_4FE848[i].weight, m);
            else if (model != 251)
                sub_1E84E0(&pos, dword_4FE870[i].model, &point[i], &speed, dword_4FE870[i].weight, m);
        }
        if (g_gameFlags & 0x40)
            sub_22BDF0(model, hit->position);
    }
}

/* set up the props of the level as they are made */
void sub_1E8FF0(Prop *prop, PropSetup *setup)
{
    Mover *data;

    switch (prop->modelNum) {
    case 596:
        data = prop->mover;
        data->state = 3;
        data->pos = 0.0f;
        data->speed = 0.0f;
        prop->sound22C = -1;
        sub_966E0(prop->obj, 1, 0.0f);
        sub_A5CE0(prop, 3, sub_1DE9C0);
        break;
    case 595:
        sub_1E8C80(prop);
        break;
    case 597:
        prop->obj->shownParts = 0;
        break;
    case 602:
    case 629:
        prop->flags |= 0x40000000;
        prop->roomNum = 213;
        break;
    case 599:
        data = prop->mover;
        data->state = 3;
        prop->sound22C = -1;
        data->pos = 0.0f;
        data->unk14 = 0.0f;
        data->unkC8 = 1;
        data->axis.x = -1.0f;
        data->axis.y = 0.0f;
        data->axis.z = 0.0f;
        prop->unk032 = 2;
        sub_966E0(prop->obj, 1, 0.0f);
        sub_A5CE0(prop, 3, sub_1E5030);
        sub_A5CE0(prop, 11, sub_1DE580);
        sub_A5CE0(prop, 2, sub_1E4ED0);
        break;
    case 598:
        data = prop->mover;
        sub_966E0(prop->obj, 1, 0.0f);
        sub_A5CE0(prop, 4, sub_1E6F00);
        data->state = 0;
        data->unk150 = 0;
        data->pos = 0.0f;
        data->unk14 = 0.0f;
        break;
    case 605:
        prop->obj->shownParts = 1;
        return;
    case 624: {
        BreakData *data = prop->data;

        prop->roomNum = 213;
        prop->flags |= 0x40000010;
        prop->unk1A4 = 0;
        if (data) {
            data->fx[0] = sub_101660(&data->fx[0], 8, 0, &prop->pos, 0xFFFF);
            fxSetConeAngle(data->fx[0], 30.0f);
            data->fx[1] = sub_101660(&data->fx[1], 8, 0, &prop->pos, 0xFFFF);
            fxSetConeAngle(data->fx[1], 30.0f);
        }
        sub_9E720(prop, sub_1E8D00);
        if (setup && setup->unk00 == 'CSPX') {
            Vec3 way;

            way.x = 0.0f;
            way.y = 0.5f;
            way.z = 0.8f;
            sub_A5CE0(prop, 3, sub_1E1960);
            prop->unk0BC = -50.0f;
            prop->unk0B8 = -34.285713f;
            emitterHandleInit(&dword_78F22C);
            sub_111AE0(&dword_78F22C, &dword_75BC04->unk474, 0, &way, &way);
            emitterDisable(dword_78F22C);
            sub_10EB10(dword_78F22C, 6.0f, 2.0f);
            sub_111AE0(&dword_75BC04->unk650, &dword_75BC04->unk5CC, 0, &setup->pos, &way);
            if (data) {
                fxSetConeAngle(data->fx[0], 120.0f);
                fxSetConeAngle(data->fx[1], 120.0f);
            }
        }
        sub_A5CE0(prop, 4, sub_1E21E0);
        prop->health = 0.5f;
        break;
    }
    case 251:
    case 623:
    case 625: {
        BreakData *data = prop->data;

        prop->roomNum = 213;
        prop->flags |= 0x40000010;
        prop->unk1A4 = 0;
        if (data) {
            data->fx[0] = sub_101660(&data->fx[0], 8, 0, &prop->pos, 0xFFFF);
            fxSetConeAngle(data->fx[0], 30.0f);
            data->fx[1] = sub_101660(&data->fx[1], 8, 0, &prop->pos, 0xFFFF);
            fxSetConeAngle(data->fx[1], 30.0f);
        }
        sub_9E720(prop, sub_1E8D00);
        sub_A5CE0(prop, 4, sub_1E21E0);
        break;
    }
    case 627:
        sub_A5CE0(prop, 1, sub_234B50);
        break;
    case 614:
        prop->obj->shownParts = 1;
        break;
    case 628:
        prop->roomNum = 213;
        prop->flags |= 0x40000010;
        break;
    case 631:
    case 632:
    case 633:
    case 634:
        prop->obj->shownParts |= 1;
        break;
    case 683:
        prop->maxHealth = 4.0f;
        prop->health = 4.0f;
        prop->flags |= 0x10;
        prop->flags09C |= 0x80002;
        prop->obj->shownParts = 1;
        if (!prop->body && !setup) {
            prop->body = sub_16C170(prop, 1);
            if (prop->body)
                sub_172760(prop->body, prop, 9, -1, 0x2200F00);
        }
        break;
    case 673:
        data = prop->mover;
        prop->flags |= 0x10;
        sub_9E720(prop, sub_1DF0C0);
        prop->obj->shownParts |= 2;
        prop->maxHealth = 1.0f;
        prop->health = 1.0f;
        data->pos = 0.05f;
        data->speed = 0.0f;
        data->state = 5;
        data->unkC8 = sub_1838B0(prop, 4, 2, 36, 100);
        break;
    case 674:
        prop->flags |= 0x10;
        prop->flags09C |= 0xC;
        sub_9E720(prop, sub_1DF2F0);
        prop->obj->shownParts = 2;
        prop->maxHealth = 0.1f;
        prop->health = 0.1f;
        break;
    case 675:
        data = prop->mover;
        prop->obj->shownParts = 1;
        if (prop->unk0C0 == 0.0f) {
            prop->flags |= 0x10;
            sub_9E720(prop, sub_1E7700);
            prop->maxHealth = 1.0f;
            prop->health = 1.0f;
            data->pos = 0.6f;
            data->speed = 0.0f;
            data->state = 10;
            data->unkC8 = sub_1838B0(prop, 6, 0, 48, 10);
        } else {
            prop->flags &= ~1;
        }
        break;
    case 692:
        prop->flags |= 0x10;
        prop->obj->shownParts = 1;
        prop->maxHealth = 2.0f;
        prop->health = 2.0f;
        prop->unk1DC = 9.0f;
        prop->state = setup->unk04 == 'CHAN';
        sub_9E720(prop, sub_AE830);
        if (setup->unk04 == 'SCRT' && sub_25EE80(0) >= 6) {
            prop->pos.y -= 2.0f;
            prop->flags &= ~1;
        }
        break;
    case 658:
        data = prop->mover;
        prop->sound22C = -1;
        data->pos = 0.0f;
        data->speed = ((syncRand() * 2.3283064e-10f) - 0.5f) + 1.0f;
        ownerRandomiseEmitters(prop);
        prop->unk0A8.x = prop->pos.x;
        prop->unk0A8.y = prop->pos.y;
        prop->unk0A8.z = prop->pos.z;
        prop->unk032 = 2;
        sub_966E0(prop->obj, 1, 0.0f);
        sub_A5CE0(prop, 4, sub_1E0E20);
        prop->state = setup->unk04 == 'NOBQ';
        switch (setup->unk00) {
        case 'CANN':
            prop->heading = prop->unk0C4 = ((syncRand() * 2.3283064e-10f) - 0.5f) * 22.0f;
            break;
        case 'CANL':
            prop->heading = prop->unk0C4 = ((syncRand() * 2.3283064e-10f) - 0.5f) * 22.0f - 60.0f;
            break;
        case 'CANR':
            prop->heading = prop->unk0C4 = ((syncRand() * 2.3283064e-10f) - 0.5f) * 5.5f + 55.0f;
            break;
        case 'CNR2':
            prop->heading = prop->unk0C4 = ((syncRand() * 2.3283064e-10f) - 0.5f) * 22.0f - 20.0f;
            break;
        case 'CNL2':
            prop->heading = prop->unk0C4 = ((syncRand() * 2.3283064e-10f) - 0.5f) * 22.0f + 20.0f;
            break;
        }
        break;
    case 639:
        data = prop->mover;
        prop->flags018 |= 2;
        data->pos = 1.0f;
        data->state = 0;
        data->speed = 0.0f;
        sub_966E0(prop->obj, 1, 0.0f);
        sub_A5CE0(prop, 2, sub_1E77E0);
        prop->roomNum = 213;
        prop->flags |= 0x44000000;
        break;
    case 640:
        data = prop->mover;
        prop->flags018 |= 2;
        data->state = 3;
        dword_75BC04->unk668 = 0;
        data->pos = 0.0f;
        data->target = 0.0f;
        data->speed = 0.0f;
        sub_966E0(prop->obj, 1, 0.0f);
        sub_A5CE0(prop, 3, sub_1E8210);
        sub_A5CE0(prop, 2, sub_1E02A0);
        prop->flags &= ~0x4000000;
        break;
    case 636:
        data = prop->mover;
        data->state = 0;
        prop->obj->shownParts |= 1;
        data->pos = 0.0f;
        sub_966E0(prop->obj, 1, 0.0f);
        sub_A5CE0(prop, 3, sub_1E6A90);
        dword_75BC04->unk658 = prop;
        break;
    case 667:
        prop->obj->shownParts = 1;
        break;
    case 678:
        data = prop->mover;
        data->state = 0;
        data->pos = 0.0f;
        sub_966E0(prop->obj, 1, 0.0f);
        sub_A5CE0(prop, 3, 0);
        break;
    case 659:
        prop->mover->move = sub_1E0CB0;
        break;
    case 687: {
        Vec3 at, axis;
        Mtx m;
        int joint;

        axis.x = 0.0f;
        axis.y = 1.0f;
        axis.z = 0.0f;
        sub_A14B0(&m, prop, 1, 0);
        at.x = modelPoint(prop->obj->model, 0, 2)->x;
        at.y = modelPoint(prop->obj->model, 0, 2)->y;
        at.z = modelPoint(prop->obj->model, 0, 2)->z;
        matTransformPoint(&m, &at);
        prop->flags |= 0x10;
        prop->maxHealth = 0.0f;
        prop->health = 0.0f;
        prop->body = sub_16C170(prop, 1);
        sub_172760(prop->body, prop, 2, -1, 0x200000);
        joint = sub_16B380(prop->body, 0, &at.x, &axis.x);
        sub_16B870(joint, -0.09f, 0.09f);
        sub_16B7E0(joint, 0.05f);
        sub_16B830(joint, 0.4f);
        sub_16B850(joint, setup->unk00);
        sub_165D50(prop->body, 0, sub_1E18F0);
        sub_9E720(prop, sub_1E1890);
        break;
    }
    case 662:
        sub_A5CE0(prop, 4, sub_1E17A0);
        prop->unk0CC = prop->heading;
        break;
    }
}

void sub_1E9CC0(void)
{
    sub_128440(1, 589, 0, &unk_4FEA40, &unk_75BC14);
    bgSetRoomFlags(91, 8);
    bgSetRoomFlags(90, 8);
    memset(dword_75BC04, 0, sizeof(LevelProps));
    dword_75BC04->unk680 = 1.0f;
    dword_75BC04->unk7B4 = -1;
    dword_75BC04->unk7BC = -1;
    dword_75BC04->unk7B8 = -1;
    if (g_gameFlags & 0x40) {
        dword_75BC04->unk768 = 30.0f;
        sub_1E3710();
        dword_75BC04->unk678 = 0x1628;
        dword_75BC04->unk67C = 200.0f;
    } else {
        dword_75BC04->unk678 = 411;
        dword_75BC04->unk67C = 100.0f;
        dword_75BC04->timer = sub_341850(1, flt_4FE460, 0.0f, 2, -1.0f);
        sub_616D0(0, unk_4FE568, 8);
        sub_616D0(1, unk_4FE628, 8);
        sub_61720(unk_4FE568, unk_4FE628);
        g_pathNodes[sub_9CC40(2520)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(2521)].flags |= 0x10000;
        g_pathNodes[sub_9CC40(2517)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(2516)].flags |= 0x10000;
        g_pathNodes[sub_9CC40(2534)].flags |= 0x10000;
        g_pathNodes[sub_9CC40(2533)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(2543)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(2544)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(2547)].flags |= 0x10000;
        g_pathNodes[sub_9CC40(2568)].flags |= 0x10000;
        g_pathNodes[sub_9CC40(2569)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(2570)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(2575)].flags |= 0x10000;
        g_pathNodes[sub_9CC40(2576)].flags |= 0x10000;
        g_pathNodes[sub_9CC40(2578)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(2622)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(2623)].flags |= 0x10000;
        g_pathNodes[sub_9CC40(2559)].flags |= 0x10000;
        g_pathNodes[sub_9CC40(2624)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(2508)].flags |= 0x10000;
        g_pathNodes[sub_9CC40(2512)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(2617)].flags |= 0x10000;
        g_pathNodes[sub_9CC40(2634)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(2667)].flags |= 0x10000;
        g_pathNodes[sub_9CC40(2689)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(2690)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(2691)].flags |= 0x10000;
        g_pathNodes[sub_9CC40(2693)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(2694)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(2695)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(2714)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(2715)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(2496)].flags |= 0x10000;
        g_pathNodes[sub_9CC40(2723)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(2724)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(2726)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(2730)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(2732)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(2750)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(2853)].flags |= 0x20000;
        sub_227850(1, 3907, 0, 0, 0);
        sub_2278E0(1152);
        sub_227620(dword_78CED0);
        sub_227850(10, 3909, 0, 0, 0);
        sub_227620(dword_78CED0);
        sub_227850(2, 3908, 0, 0, 0);
        sub_227620(dword_78CED0);
        sub_227850(3, 3910, 0, 0, 0);
        sub_2278E0(2398);
        sub_227620(dword_78CED0);
        sub_227850(4, 3911, 0, 0, 0);
        sub_2278E0(2449);
        sub_227620(dword_78CED0);
        sub_227850(5, 3912, 0, 0, 0);
        sub_227880(641);
        sub_227A50((int)sub_2532D0);
        sub_227620(dword_78CED0);
        if (byte_7DE455 != 10 || g_numPlayers <= 1) {
            sub_227850(6, 3913, 0, 0, 0);
            sub_2278E0(1973);
        }
        if (byte_7DE455 != 10 || g_numPlayers <= 1) {
            sub_227850(7, 3914, 1, 1, 1);
            sub_227880(667);
            sub_227880(673);
            sub_227880(674);
            sub_227A50((int)sub_1E4AD0);
            sub_227620(dword_78CED0);
        }
        sub_227850(8, 0, 2, 2, 2);
        sub_227850(9, 0, 2, 2, 2);
        sub_2278E0(2823);
        sub_227850(18, 0, 2, 2, 2);
        sub_227850(19, 0, 2, 2, 2);
        sub_227850(11, 0, 2, 2, 2);
        sub_227850(12, 0, 2, 2, 2);
        sub_227850(13, 0, 2, 2, 2);
        sub_227850(14, 0, 2, 2, 2);
        sub_227850(15, 0, 2, 2, 2);
        sub_2278E0(1436);
        sub_227850(0, 0, 2, 2, 2);
        sub_227880(596);
        sub_227880(595);
        sub_227880(636);
        sub_227880(598);
        sub_227A50((int)sub_1E4A10);
        sub_227620(dword_78CED0);
        sub_227850(20, 0, 2, 2, 2);
        sub_227850(17, 0, 2, 2, 2);
        sub_227880(640);
        sub_227880(599);
        sub_227880(630);
        sub_227880(659);
        sub_227A50((int)sub_1E8BD0);
        sub_227620(dword_78CED0);
        sub_227BE0(&dword_75B628, sizeof(dword_75B628));
        sub_227C00();
        dword_75B628.hatches = 3;
        dword_75BC04->unk668 = 0;
        sub_227850(21, 0, 2, 2, 2);
        sub_227850(22, 0, 2, 2, 2);
        sub_227850(23, 0, 2, 2, 2);
        sub_1E0490();
        dword_75BC04->unk768 = 30.0f;
        sub_1E3710();
    }
}
