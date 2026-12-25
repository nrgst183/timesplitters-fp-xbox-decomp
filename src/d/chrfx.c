#include <string.h>
#include "chrfx.h"
#include "actors.h"
#include "effects.h"
#include "game.h"
#include "level.h"
#include "maths.h"
#include "model.h"
#include "random.h"
#include "randomSigned.h"
#include "rooms.h"
#include "screen.h"
#include "sound.h"
#include "sqrt.h"
#include "system.h"
#include "weapons.h"
#include "cpu.h"
#include "draw.h"
#include "texture.h"
#include "scenes.h"
#include "curves.h"
#include "icons.h"
#include "uicalls.h"
#include "chrcalls.h"
#include "drawcalls.h"
#include "hits.h"
#include "nearby.h"
#include "animcalls.h"
#include "propcalls.h"
#include "soundcalls.h"
#include "matchvars.h"
#include "drawstate.h"
#include "worldcalls.h"
#include "vertexPut.h"
#include "frontvars.h"

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) > (b) ? (b) : (a))

static __forceinline float clamp(float x, float lo, float hi)
{
    return MAX(lo, MIN(x, hi));
}

extern unsigned char byte_73ED0C;
extern int dword_73ED08;
int   sub_35C4E0(int slot, float amount, Prop *entity);
int   sub_35C5F0(int slot);
int   weatherType(void);
int   objModelCountTex(struct ObjModel *m);
void  emitterHandleRelease(Emitter **handle);
void  sub_347D70(int kind, float amount, Prop *prop);
void  sub_F8870(int owner);
Prop *sub_B3970(Prop *p);
struct Puff *sub_F8710(int type, Prop **owner, Vec3 *pos, Vec3 *vel, float scale, float a6, float a7);
int   fxFinished(struct Fx *fx);
struct Fx *sub_FFF70(struct Fx **handle, int subType, int flags, Vec3 *pos);
struct Fx *sub_104BD0(struct Fx **handle, int subType, int flags, Vec3 *pos, Vec3 *dir);
struct Fx *sub_104870(struct Fx **handle, int subType, int flags, Vec3 *pos, Vec3 *rot, Vec3 *size, float a, float b, int playerMask);
void  chrFadeOut(ChrFx *f, float length);
void  debugNull();
static void sub_121F50(ChrFx *f, int which);
int   sub_2BE750(void);
int   sub_D6870(Chr *chr);
int   sub_21B20(int sound, int delay, float range, float unk14, float volume, Vec3 *pos);
static void sub_11D570(ChrFx *f);
static void sub_125B00(ChrFx *f);
static void sub_11FEC0(ChrFx *f);
void sub_11E920(ChrFx *f);
void  sub_11EE50(ChrFx *f);
static void sub_11F7E0(ChrFx *f);
void  sub_120C50(ChrFx *f);
static void sub_124F60(ChrFx *f);


extern EmitterDef unk_73E9D8, unk_73EAA8, unk_73EC00;
extern ParticleDef unk_73E8C8, unk_73E950, unk_73EB78;

static Prop *dword_73ECCC[15];      /* the props of a character, sub_11D400 */

/* what a character has on it: 1 himself and his other model, 2 what he holds, 4 what the player sees of him. How many */
static int sub_11D400(ChrFx *f, int which)
{
    Prop *prop = f->chr->prop;
    int n = 0;

    if (which & 1) {
        dword_73ECCC[0] = prop;
        n = 1;
        if (f->chr->hat) {
            dword_73ECCC[1] = f->chr->hat;
            n = 2;
        }
    }
    if (which & 2) {
        if (f->chr->gun[0].prop)
            dword_73ECCC[n++] = f->chr->gun[0].prop;
        if (f->chr->gun[1].prop)
            dword_73ECCC[n++] = f->chr->gun[1].prop;
        if (f->chr->unk080)
            dword_73ECCC[n++] = f->chr->unk080;
    }
    if (which & 4) {
        if (prop->player) {
            if (FIELD(Prop *, prop->player, 0x1D8))
                dword_73ECCC[n++] = FIELD(Prop *, prop->player, 0x1D8);
            if (FIELD(Prop *, prop->player, 0x5B0))
                dword_73ECCC[n++] = FIELD(Prop *, prop->player, 0x5B0);
            if (prop->player->unkE84)
                dword_73ECCC[n++] = prop->player->unkE84;
        }
    }
    return n;
}

void sub_11D4D0(ChrFx *f, int which, int bits)
{
    int n = sub_11D400(f, which);
    int i;

    for (i = 0; i < n; i++)
        sub_942B0(dword_73ECCC[i]->obj, bits);
}

void sub_11D510(ChrFx *f, int which, int a, int b, unsigned char c)
{
    int n = sub_11D400(f, which);
    int i;

    for (i = 0; i < n; i++)
        objSetTint(dword_73ECCC[i]->obj, a, -1, b, c);
}

static int dword_4E642C[] = { 51, 52, 0 };      /* the effect for each kind of unk00C */

/* a jet at his back, in bursts: unk008[0] 1 while it blows, unk008[2] and [3] the time and how long */
static void sub_11D570(ChrFx *f)
{
    if ((f->flags & 0x40) || (f->fx18 && S32(f->fx18, 4) == dword_4E642C[f->unk008[1]])) {
        Prop *prop = f->chr->prop;
        float dt = (1.0f / dword_4E8CEC) * dword_4E794C;
        Vec3 at, dir, speed;
        Mtx m, back;

        at.x = 0.0f;
        at.y = 0.05f;
        at.z = 0.2f;
        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 1.0f;
        sub_1534E0(&m, prop->pos.x, prop->pos.y, prop->pos.z, prop->heading * 0.017453292f);
        speed.x = F32(prop, 0xF8) * dword_4E8CEC;
        speed.y = F32(prop, 0xFC) * dword_4E8CEC;
        speed.z = F32(prop, 0x100) * dword_4E8CEC;
        if (f->unk008[1] == 1) {
            speed.x *= 0.7f;
            speed.y *= 0.7f;
            speed.z *= 0.7f;
        }
        matRotateVec(&m, &at);
        matMul(&back, prop->obj->mtx + prop->obj->bones->head * 16, &m);
        dir.x = back.m[1][0];
        dir.y = 0.0f;
        dir.z = back.m[1][2];
        at.x += back.m[3][0];
        at.y += back.m[3][1];
        at.z += back.m[3][2];
        f->unk010 += dt;
        if (f->flags & 0x40) {
            if (!f->fx18 && !f->unk008[0] && f->unk010 > f->unk014) {
                f->fx18 = sub_1006D0(&f->fx18, dword_4E642C[f->unk008[1]], 0x80000, &at, 0, 0, &dir, 0.0f);
                f->unk010 = 0.0f;
                f->unk008[0] = 1;
                f->unk014 = 1.0f;
            }
            if (f->fx18 && S32(f->fx18, 4) == dword_4E642C[f->unk008[1]]) {
                if (f->unk008[0] && f->unk010 > f->unk014) {
                    fxSetConeAngle(f->fx18, 0.0f);
                    f->unk010 = 0.0f;
                    f->unk008[0] = 0;
                    f->unk014 = sub_153BD0() * 2.0f + 3.0f;
                } else if (f->unk008[0]) {
                    fxSetConeAngle(f->fx18, (1.0f - f->unk010) * 15.0f);
                }
            }
        } else {
            if (f->fx18 && S32(f->fx18, 4) == dword_4E642C[f->unk008[1]]) {
                fxSetConeAngle(f->fx18, 0.0f);
                f->unk010 = 0.0f;
                f->unk008[0] = 1;
            }
            if (!f->fx18)
                f->unk008[0] = 0;
        }
        if (f->fx18 && S32(f->fx18, 4) == dword_4E642C[f->unk008[1]]) {
            fxSetColour(f->fx18, &speed);
            fxSetPos(f->fx18, &at);
        }
    }
}

static void sub_11D8A0(ChrFx *f)
{
    int i;

    for (i = 0; i < 4; i++) {
        emitterDisable(f->emitters[i]);
        emitterSetOwnerNoFollow(f->emitters[i], 0);
        emitterSetFlags(f->emitters[i], 1, 0x100000);
        emitterHandleRelease(&f->emitters[i]);
    }
}

/* it burns no longer */
void sub_11D8F0(ChrFx *f)
{
    f->flags &= ~4;
    f->unk0B4 = 0.0f;
    f->chr->unk08C = 0;
    sub_11D8A0(f);
}

void sub_11D920(ChrFx *f)
{
    if (dword_79094C != 101) {
        if (byte_7DE455 == 5) {
            if (!byte_73ED0C)
                return;
        } else if (!(f->flags & 4) || !sub_35C5F0(f->chr->index)) {
            return;
        }
    }
    sub_11D8F0(f);
}

#define SINE(a) dword_7A38A0[(int)((a) * 325.94931f + 0.5f) & 0x7FF]
#define COSINE(a) dword_7A38A0[((int)((a) * 325.94931f + 0.5f) + 0x200) & 0x7FF]
#define ASPECT (((float)dword_4E8CF4 / (float)dword_4C045C) / ((float)dword_4E8CF0 / (float)dword_4C0458))
#define SWAP_COLOUR(c) (((((c) << 16) | ((c) & 0xFF00)) << 8) | ((((c) >> 16) | ((c) & 0xFF0000)) >> 8))

static __forceinline void putFloat3(float a, float b, float c)
{
    *g_vtxOut = a;
    g_vtxOut++;
    *g_vtxOut = b;
    g_vtxOut++;
    *g_vtxOut = c;
    g_vtxOut++;
}

static __forceinline void putFloat2(float a, float b)
{
    *g_vtxOut = a;
    g_vtxOut++;
    *g_vtxOut = b;
    g_vtxOut++;
}

#define PUT_INT(c) (*(unsigned int *)g_vtxOut = (c), g_vtxOut++)

static __forceinline void normalise(Vec3 *v)
{
    float square = v->z * v->z + v->y * v->y + v->x * v->x;

    if (square > 0.0000001f) {
        float inv = divSqrt(1.0f, square);

        v->x = inv * v->x;
        v->y = inv * v->y;
        v->z = inv * v->z;
    }
}

static __forceinline void cross(Vec3 *out, Vec3 *a, Vec3 *b)
{
    out->x = a->y * b->z - a->z * b->y;
    out->y = a->z * b->x - a->x * b->z;
    out->z = a->x * b->y - a->y * b->x;
}

static __forceinline void addScaled(Vec3 *out, Vec3 *v, Vec3 *d, float scale)
{
    out->x = v->x + d->x * scale;
    out->y = v->y + d->y * scale;
    out->z = v->z + d->z * scale;
}

/* the same with the steps worked out first */
static __forceinline void addScaled2(Vec3 *out, Vec3 *v, Vec3 *d, float scale)
{
    float x = d->x * scale;
    float y = d->y * scale;
    float z = d->z * scale;

    out->x = v->x + x;
    out->y = v->y + y;
    out->z = v->z + z;
}

/* where a part of the model is */
static __forceinline void partPlace(Prop *prop, int part, Vec3 *out)
{
    out->x = ((Mtx *)prop->obj->mtx)[part].m[3][0];
    out->y = ((Mtx *)prop->obj->mtx)[part].m[3][1];
    out->z = ((Mtx *)prop->obj->mtx)[part].m[3][2];
}

/* a light that runs along both arms, from the shoulder to the hand (guess), with a spark at its end */
static void sub_11DA00(ChrFx *f)
{
    if ((f->flags & 0x80000) && f->unk0D0[0] != 3 && f->unk0D0[0] != 0) {
        Prop *prop = f->chr->prop;

        if (prop && (prop->room & 0xFFFF)) {
            float time = sub_153890() * (1.0f / dword_4E8CEC) * 4.0f;       /* later: the place a tick further */
            int step = (int)(unsigned int)time;
            float part = time - step;
            Mtx m;
            int first, i, k, n;

            first = step % 2;
            if (prop->sound22C < 0)
                sub_45610(prop->sound22C, &prop->pos);
            sub_1534E0(&m, prop->pos.x, prop->pos.y, prop->pos.z, prop->heading * 0.017453292f);
            for (i = 0; i < 2; i++) {
                int parts[3];
                Vec3 points[3];
                Vec3 along, up, side, from, at, axis;
                float size = 0.115f;        /* half the width of the light */

                if (i == 0) {
                    parts[0] = prop->obj->bones->part[7];
                    parts[1] = prop->obj->bones->part[11];
                    parts[2] = prop->obj->bones->part[9];
                } else {
                    parts[0] = prop->obj->bones->part[6];
                    parts[1] = prop->obj->bones->part[10];
                    parts[2] = prop->obj->bones->part[8];
                }
                for (k = 0; k < 3; k++) {
                    partPlace(prop, parts[k], &points[k]);
                    matTransformPoint(&m, &points[k]);
                }
                sub_154030(&from, part, &points[MAX(first - 1, 0)], &points[first], &points[MIN(2, first + 1)], &points[2]);
                time = 1.0f / dword_4E8CEC + part;
                n = time > 1.0f ? first + 1 : first;
                if (time > 1.0f)
                    time -= 1.0f;
                sub_154030(&at, time, &points[MAX(n - 1, 0)], &points[n], &points[MIN(2, n + 1)], &points[2]);
                along.x = at.x - from.x;
                along.y = at.y - from.y;
                along.z = at.z - from.z;
                normalise(&along);
                axis.x = 0.0f;
                axis.y = 1.0f;
                axis.z = 0.0f;
                side.x = along.y * axis.z - along.z * axis.y;
                side.y = along.z * axis.x - along.x * axis.z;
                side.z = along.x * axis.y - along.y * axis.x;
                normalise(&side);
                cross(&up, &along, &side);
                sub_19D70(2);
                sub_1CD60(0);
                sub_19650(2);
                sub_1CD90(2, 146, 0, 4, texGetId(285));
                addScaled(&at, &from, &side, -size);
                addScaled2(&at, &at, &up, -size);
                putVec(&at);
                PUT_INT(0x3F7F6450);
                putFloat2(0.0f, 0.0f);
                addScaled2(&at, &at, &up, size * 2.0f);
                putVec(&at);
                PUT_INT(0x3F7F6450);
                putFloat2(1.0f, 0.0f);
                addScaled(&at, &from, &side, size);
                addScaled2(&at, &at, &up, -size);
                putVec(&at);
                PUT_INT(0x3F7F6450);
                putFloat2(0.0f, 1.0f);
                addScaled2(&at, &at, &up, size * 2.0f);
                putVec(&at);
                PUT_INT(0x3F7F6450);
                putFloat2(1.0f, 1.0f);
                sub_1D380();
                points[2].x -= dword_7B0CC0->unk334.x * 0.05f;
                points[2].y -= dword_7B0CC0->unk334.y * 0.05f;
                points[2].z -= dword_7B0CC0->unk334.z * 0.05f;
                sub_1CD90(2, 146, 0, 4, texGetId(656));
                at.x = dword_7B0CC0->unk364.x * 0.5f + points[2].x;
                at.y = dword_7B0CC0->unk364.y * 0.5f + points[2].y;
                at.z = dword_7B0CC0->unk364.z * 0.5f + points[2].z;
                at.x -= dword_7B0CC0->unk370.x * 0.5f;
                at.y -= dword_7B0CC0->unk370.y * 0.5f;
                at.z -= dword_7B0CC0->unk370.z * 0.5f;
                putVec(&at);
                PUT_INT(0x3F7F6450);
                putFloat2(0.0f, 0.0f);
                at.x += dword_7B0CC0->unk370.x;
                at.y += dword_7B0CC0->unk370.y;
                at.z += dword_7B0CC0->unk370.z;
                putVec(&at);
                PUT_INT(0x3F7F6450);
                putFloat2(1.0f, 0.0f);
                at.x = points[2].x - dword_7B0CC0->unk364.x * 0.5f;
                at.y = points[2].y - dword_7B0CC0->unk364.y * 0.5f;
                at.z = points[2].z - dword_7B0CC0->unk364.z * 0.5f;
                at.x -= dword_7B0CC0->unk370.x * 0.5f;
                at.y -= dword_7B0CC0->unk370.y * 0.5f;
                at.z -= dword_7B0CC0->unk370.z * 0.5f;
                putVec(&at);
                PUT_INT(0x3F7F6450);
                putFloat2(0.0f, 1.0f);
                at.x += dword_7B0CC0->unk370.x;
                at.y += dword_7B0CC0->unk370.y;
                at.z += dword_7B0CC0->unk370.z;
                putVec(&at);
                PUT_INT(0x3F7F6450);
                putFloat2(1.0f, 1.0f);
                sub_1D380();
            }
        }
    }
}

typedef struct {            /* where lightning runs over a body */
    int part[23];           /* 0: points of each flash; then pairs of parts, left and right */
} BodyPath;

extern BodyPath dword_4E6438[];

#define RANDOM() (syncRand() * 2.3283064e-10f)
#define RANDOM_UP_TO(most) (int)(unsigned int)(RANDOM() * ((float)most) + (0.5f))      /* 0 to most, rounded */

/* a point of the surface near the front of the lightning that runs over him. 0: there is none */
int sub_11E5C0(ChrFx *f, Vec3 *out)
{
    if (f->flags & 0x80000) {
        Prop *prop = f->chr->prop;

        if (prop && prop->obj && (prop->room & 0xFFFF)) {
            int *data = prop->chr->fx.unk0D0;
            int number = 0;
            RoomMesh *part;
            ModelSurface *face;
            Vec4 at;
            Mtx m;
            int next, body;

            sub_1534E0(&m, prop->pos.x, prop->pos.y, prop->pos.z, prop->heading * 0.017453292f);
            at.x = 0.0f;
            at.y = 0.0f;
            at.z = 0.0f;
            body = data[0];
            next = RANDOM_UP_TO(((int)(dword_4E6438[body].part[0] * F32(data, 4)) - 1)) + 1;
            part = (RoomMesh *)prop->obj->model + (dword_4E6438[body].part[next] - prop->obj->model->numParts);
            for (face = part->unk60[0]; face && face->last >= 0; face++)
                number++;
            if (number) {
                face = &part->unk60[0][RANDOM_UP_TO(number)];
                if (face && face->count > 0) {
                    ObjInst *obj = prop->obj;

                    vtxReadPos4(&at.x, obj->model, part, face, syncRand() % face->count);
                    matTransformPoint(&((Mtx *)obj->mtx)[part->matrix], (Vec3 *)&at);
                    matTransformPoint(&m, (Vec3 *)&at);
                    out->x = at.x;
                    out->y = at.y;
                    out->z = at.z;
                    return 1;
                }
            }
        }
    }
    return 0;
}

/* he is electrified (guess) for some seconds: lightning from the part nearest to a place, or from the middle */
void sub_11E7B0(Prop *prop, float seconds, Vec3 *pos)
{
    Chr *chr = prop->chr;

    if (!(chr->fx.flags & 0x400000) || !(F32(chr->fx.unk0D0, 4) > seconds)) {
        chr->fx.flags |= 0x400000;
        F32(chr->fx.unk0D0, 4) = seconds;
        if (pos) {
            float nearest = 3.4028235e38f;
            Vec3 at;
            Mtx m;
            int i;

            sub_A14B0(&m, prop, 0, 0);
            at.x = pos->x - prop->pos.x;
            at.y = pos->y - prop->pos.y;
            at.z = pos->z - prop->pos.z;
            sub_1530E0(&m, &m);
            matRotateVec(&m, &at);
            for (i = 0; i < prop->obj->model->numMatrices; i++) {
                float z = at.z - ((Mtx *)prop->obj->mtx)[i].m[3][2];
                float y = at.y - ((Mtx *)prop->obj->mtx)[i].m[3][1];
                float x = at.x - ((Mtx *)prop->obj->mtx)[i].m[3][0];
                float square = x * x + y * y + z * z;

                if (square < nearest) {
                    nearest = square;
                    chr->fx.unk0D0[0] = i;
                }
            }
        } else {
            chr->fx.unk0D0[0] = prop->obj->bones->part[2];
        }
    }
}

#define SPARK_MODEL 1522
/* lightning from one part of the body to all the others */
void sub_11E920(ChrFx *f)
{
    if (f->flags & 0x400000) {
        Prop *prop = f->chr->prop;
        float *data = (float *)prop->chr->fx.unk0D0;
        Vec3 from, d;
        Mtx m;
        int i;

        data[1] -= (1.0f / dword_4E8CEC) * dword_4E794C;
        if (data[1] < 0.0f)
            f->flags &= ~0x400000;
        if (prop->obj && (prop->room & 0xFFFF)) {
            sub_A14B0(&m, prop, 1, 0);
            if (f->unk0D0[0] != -1) {
                ObjInst *obj = prop->obj;
                int part = f->unk0D0[0];

                from.x = ((Mtx *)obj->mtx)[part].m[3][0];
                from.y = ((Mtx *)obj->mtx)[part].m[3][1];
                from.z = ((Mtx *)obj->mtx)[part].m[3][2];
            } else {
                from.x = 0.0f;
                from.y = 0.0f;
                from.z = 0.0f;
            }
            matTransformPoint(&m, &from);
            if (prop->modelNum == SPARK_MODEL) {
                d.x = randomSigned();
                d.y = randomSigned();
                d.z = randomSigned();
                from.x = d.x * 0.7f + from.x;
                from.y = d.y * 0.7f + from.y;
                from.z = d.z * 0.7f + from.z;
                from.y = (syncRand() * 2.3283064e-10f) + from.y;
            }
            for (i = 0; i < prop->obj->model->numMatrices; i++) {
                if (f->unk0D0[0] != i) {
                    Vec3 to;

                    if (prop->modelNum == SPARK_MODEL && i == f->chr->prop->obj->bones->head) {
                        to.x = 0.0f;
                        to.y = ((syncRand() * 2.3283064e-10f) - 0.5f) * 8.0f;
                        to.z = 0.0f;
                        matTransformPoint(&((Mtx *)prop->obj->mtx)[i], &to);
                    } else {
                        to.x = ((Mtx *)prop->obj->mtx)[i].m[3][0];
                        to.y = ((Mtx *)prop->obj->mtx)[i].m[3][1];
                        to.z = ((Mtx *)prop->obj->mtx)[i].m[3][2];
                    }
                    matTransformPoint(&m, &to);
                    if (prop->modelNum == SPARK_MODEL) {
                        d.x = randomSigned();
                        d.y = randomSigned();
                        d.z = randomSigned();
                        to.x = d.x * 0.7f + to.x;
                        to.y = d.y * 0.7f + to.y;
                        to.z = d.z * 0.7f + to.z;
                        sub_12B840(&from, &to, 0.05f);
                        casingSetScale(3.0f);
                    } else {
                        sub_12B840(&from, &to, 0.05f);
                        casingSetScale(0.6f);
                    }
                }
            }
        }
    }
}

/* six emitters on parts chosen at random, for sub_11EE50 */
void sub_11ECE0(Prop *prop, float seconds, Vec3 *unused)
{
    Chr *chr = prop->chr;
    unsigned char part;
    Vec3 dir, at;
    Mtx m;
    int i, k;

    chr->fx.flags |= 0x4000000;
    F32(chr->fx.unk0D0, 0x20) = seconds;
    sub_A14B0(&m, prop, 1, 0);
    for (i = 0; i < 6; i++) {
        part = syncRand() % prop->obj->model->numMatrices;
        for (k = 0; k < i; k++) {
            if (part == ((unsigned char *)&chr->fx.unk0D0[6])[k]) {
                part = syncRand() % prop->obj->model->numMatrices;
                break;
            }
        }
        at.x = ((Mtx *)prop->obj->mtx)[part].m[3][0];
        at.y = ((Mtx *)prop->obj->mtx)[part].m[3][1];
        at.z = ((Mtx *)prop->obj->mtx)[part].m[3][2];
        dir.x = ((Mtx *)prop->obj->mtx)[part].m[2][0];
        dir.y = ((Mtx *)prop->obj->mtx)[part].m[2][1];
        dir.z = ((Mtx *)prop->obj->mtx)[part].m[2][2];
        matTransformPoint(&m, &at);
        matRotateVec(&m, &dir);
        sub_111AE0((Emitter **)&chr->fx.unk0D0[i], &unk_73E950, 1, &at, &dir);
        emitterSetLength((Emitter *)chr->fx.unk0D0[i], seconds);
        ((unsigned char *)&chr->fx.unk0D0[6])[i] = part;
    }
}

/* ChrFx.unk0D0: six emitters, from 0x18 the part of the body each comes from, at 0x20 the seconds left.
   What comes out of six parts of the body: goes along with them and gets weaker in the last two seconds */
void sub_11EE50(ChrFx *f)
{
    if (f->flags & 0x4000000) {
        Prop *prop = f->chr->prop;
        Emitter **emitter = (Emitter **)prop->chr->fx.unk0D0;
        unsigned char *part;
        float a;
        int i;

        F32(emitter, 0x20) -= (1.0f / dword_4E8CEC) * dword_4E794C;
        if (F32(emitter, 0x20) < 0.0f) {
            f->flags &= ~0x4000000;
            for (i = 0; i < 6; i++, emitter++)
                emitterRelease(*emitter);
        } else {
            Mtx m;

            a = clamp(F32(emitter, 0x20) * 0.5f, 0.0f, 1.0f);
            sub_A14B0(&m, prop, 1, 0);
            part = (unsigned char *)(emitter + 6);
            for (i = 0; i < 6; i++, part++, emitter++) {
                ObjInst *obj = prop->obj;
                Vec3 pos, dir;

                pos.x = ((Mtx *)obj->mtx)[*part].m[3][0];
                pos.y = ((Mtx *)obj->mtx)[*part].m[3][1];
                pos.z = ((Mtx *)obj->mtx)[*part].m[3][2];
                dir.x = ((Mtx *)obj->mtx)[*part].m[2][0];
                dir.y = ((Mtx *)obj->mtx)[*part].m[2][1];
                dir.z = ((Mtx *)obj->mtx)[*part].m[2][2];
                matTransformPoint(&m, &pos);
                matRotateVec(&m, &dir);
                emitterSetPos(*emitter, &pos);
                emitterSetRot(*emitter, &dir);
                sub_10EB10(*emitter, a, a);
            }
        }
    }
}

/* what comes off a character that burns or is hit */
void sub_11F030(void)
{
    Vec3 scale = { 0.5f, 0.0f, 0.5f };

    emitterDefInit(&unk_73EC00, 0, 0, 1, 3.0f, 0x329, 0, 1.0f);
    sub_111680(0x1E1D0B00, 0x1F1D0B00, 0xA090300, 1.0f, 0.0f, 0.0f, 0.3f);
    sub_111860(180.0f, 360.0f, 0.2f, 0.1f);
    sub_111920(1.4f, 2.273f, 0.1f, 0.2f);
    sub_1117F0(0.3f, 0.04958f, 0.5f, 0.1f, 1.0f, 0.5f);
    sub_111960(5.0f);
    particleDefInit(&unk_73E8C8, (int)&unk_73EC00, 1, 0x201, 0.0f, 0.5f, 1.0f);
    sub_111510(3.0f, 0.0f, 20.0f, 0.0f);
    particleDefSetScale(&scale);

    emitterDefInit(&unk_73E9D8, 0, 0, 1, 3.0f, 0x329, 0, 1.0f);
    sub_111680(0x3C434500, 0x3C434500, 0x14161700, 1.0f, 0.0f, 0.0f, 0.3f);
    sub_111860(180.0f, 360.0f, 0.2f, 0.1f);
    sub_111920(1.4f, 2.273f, 0.1f, 0.2f);
    sub_1117F0(0.3f, 0.04958f, 0.5f, 0.1f, 1.0f, 0.5f);
    sub_111960(5.0f);
    particleDefInit(&unk_73EB78, (int)&unk_73E9D8, 1, 0x201, 0.0f, 0.5f, 1.0f);
    sub_111510(3.0f, 0.0f, 20.0f, 0.0f);
    particleDefSetScale(&scale);

    emitterDefInit(&unk_73EAA8, 0, 1, 1, 0.3f, 0x329, 0, 1.0f);
    sub_111680(0x70707F00, 0x7F7F7F00, 0xF0F0000, 1.0f, 0.0f, 0.0f, 0.5f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(0.001f, 0.75f, -4.0f, 0.0f);
    sub_1117F0(0.0f, 0.0f, 0.8f, 0.1f, 1.0f, 1.1f);
    sub_111960(40.0f);
    particleDefInit(&unk_73E950, (int)&unk_73EAA8, 0, 0, 5.0f, 0.0f, 0.1f);
    sub_111510(1.0f, 0.0f, 30.0f, 0.0f);
}

/* burning hurts, and goes out in the rain or after a while */
static void sub_11F300(ChrFx *f)
{
    if (f->flags & 4) {
        Prop *prop = f->chr->prop;
        float dt = (1.0f / dword_4E8CEC) * dword_4E794C;
        Vec3 at;

        sub_153BD0();
        sub_153BD0();
        sub_153BD0();
        sub_153BD0();
        sub_153BD0();
        sub_153BD0();
        sub_153BD0();
        if (prop->health > 0.0f) {
            Chr *chr = prop->chr;
            Damage damage;

            sub_B91F0(&damage);
            damage.weapon = f->unk0B8;
            damage.attacker = f->unk0B8;
            damage.target = prop;
            damage.amount = 0.0f;
            damage.unk14 = 21;
            damage.type = 21;
            damage.position = &prop->pos;
            if (chr->unk044 == 1)
                damage.amount = dt * 0.2f;
            else if (byte_7DE455 == 10)
                damage.amount = dt * 0.36f;
            else
                damage.amount = dt * 0.26f;
            if (damage.amount > 0.0f)
                sub_BB6C0(&damage);
        }
        at.x = prop->pos.x;
        at.y = prop->pos.y + 1.5f;
        at.z = prop->pos.z;
        if (byte_7DE455 != 10 && !(g_gameFlags & 0x40) && weatherType() == 1 && sub_119B50(&at, prop->numRooms, prop->rooms, prop->player)) {
            f->unk0B4 -= dt;
            if (f->unk0B4 <= 0.0f)
                sub_11D920(f);
        } else if (f->chr->index < g_numPlayers || sub_278040(f->chr)) {
            if (byte_7DE455 == 10)
                f->unk0B4 -= dt;
            else
                f->unk0B4 -= dt * 0.3f;
            if (f->unk0B4 <= 0.0f)
                sub_11D920(f);
        }
    }
}

/* fades in within half a second and stays so until sub_11F710 */
void sub_11F670(ChrFx *f, float a, float b)
{
    if (!(f->flags & 0x1000000)) {
        f->unk044 = a;
        f->unk048 = b;
        f->unk040 = 0;
        f->flags |= 0x1000000;
        chrFadeIn(f, 0.5f, 1.0f);
    }
}

/* fading in and out: by itself again and again (sub_11F670), and flickering while he is out of sight */
static void sub_11F7E0(ChrFx *f)
{
    float dt = (1.0f / dword_4E8CEC) * dword_4E794C;

    if (f->flags & 0x1000000) {
        switch (f->unk040) {
        case 0:
            chrFadeIn(f, 0.5f, 0.7f);
            f->unk04C = 0.0f;
            f->unk050 = (syncRand() * 2.3283064e-10f - 0.5f + 1.0f) * f->unk044;
            f->unk040 = 1;
            break;
        case 1:
            f->unk04C += dt;
            if (f->unk04C > f->unk050) {
                chrFadeOut(f, 0.5f);
                f->unk04C = 0.0f;
                f->unk050 = (syncRand() * 2.3283064e-10f - 0.5f + 1.0f) * f->unk048;
                f->unk040 = 2;
            }
            break;
        case 2:
            f->unk04C += dt;
            if (f->unk04C > f->unk050)
                f->unk040 = 0;
            break;
        }
    }
    if (f->flags & 0x10) {
        f->fadeTime += dt;
        switch (f->fadeState) {
        case 0:
            if (f->fadeTime >= f->fadeLength) {
                f->fadeState = 1;
                f->unk034 = 0.0f;
                f->fadeTime = 0.0f;
            }
            break;
        case 1:
            if (f->unk034 > 0.0f) {
                f->unk034 -= dt;
                if (f->unk038 > 0.0f) {
                    f->unk038 -= dt;
                } else {
                    f->unk03C -= dt;
                    if (f->unk03C < 0.0f) {
                        f->unk038 = sub_153BD0() * 0.2f;
                        f->unk03C = sub_153BD0() * 0.1f;
                    }
                }
            } else if (sub_153BD0() < dword_4E7944 * f->unk030 * 0.01f) {
                f->unk038 = sub_153BD0() * 0.2f;
                f->unk03C = sub_153BD0() * 0.1f;
                f->unk034 = (sub_153BD0() + 1.0f) * 0.5f;
            }
            if (f->unk028 > 0.0f && f->fadeTime >= f->unk028) {
                f->fadeTime = 0.0f;
                f->fadeState = 2;
                f->fadeLength = 2.0f;
            }
            break;
        case 2:
            if (f->fadeTime >= f->fadeLength) {
                f->flags &= ~0x10;
                f->fadeTime = 0.0f;
            }
            break;
        }
        if (f->flags & 0x10) {
            int a = (int)(unsigned int)(chrFadeAlpha(f) * 127.0f);

            if (a == 0) {
                sub_11D510(f, 2, 19, 4, 16);
                sub_11D510(f, 4, 16, 4, 32);
            } else if (f->fadeState != 1 && dword_4E7944 > 0) {
                if ((a >= 5 && a <= 6) || (a >= 15 && a <= 16) || (a >= 20 && a <= 21) || (a >= 37 && a <= 38)) {
                    int strength = syncRand() % 107 + 20;

                    sub_11D510(f, 3, 19, 4, strength);
                }
            } else {
                sub_11D510(f, 3, 15, 4, a);
            }
        }
    }
}

/* it grows or shrinks: half the size for the time in unk0A8, over a second or two at both ends */
void sub_11FB00(ChrFx *f)
{
    f->unk0A8 -= (1.0f / dword_4E8CEC) * dword_4E794C;
    if (f->unk0A8 <= 0.0f) {
        f->flags &= ~0x400;
        f->unk0A8 = 0.0f;
        sub_58D30(f->chr);
        return;
    }
    if (f->unk0A8 > 28.0f)
        sub_58C70(f->chr, ((((f->unk0A8 - 28.0f) * 0.5f) * 0.5f) + 0.5f) * f->chr->fullSize);
    else if (f->unk0A8 < 2.0f)
        sub_58C70(f->chr, ((((2.0f - f->unk0A8) * 0.5f) * 0.5f) + 0.5f) * f->chr->fullSize);
}

/* a character runs faster for a while */
void sub_11FBE0(ChrFx *f)
{
    Chr *chr = f->chr;

    f->unk0AC -= (1.0f / dword_4E8CEC) * dword_4E794C;
    if (f->unk0AC <= 0.0f) {
        f->flags &= ~0x1000;
        chr->unkAD0 = chr->unkB14 = sub_350CF0(chr->type48);
        chr->unkB2C = chr->unkB14 * 360.0f / (dword_4E8CEC * 4.712389f);
        f->unk0AC = 0.0f;
        if (chr->index < g_numPlayers)
            sub_CF370(&g_players[chr->index], chr->unkB14);
        return;
    }
    chr->unkAD0 = chr->unkB14 = sub_350CF0(chr->type48) * 1.5f;
    if (chr->index < g_numPlayers)
        sub_CF370(&g_players[chr->index], sub_350CF0(chr->type48) * 2.0f);
    chr->unkB2C = chr->unkB14 * 360.0f / (dword_4E8CEC * 4.712389f);
}

/* the glow of the body: up, or down */
static void sub_11FD20(ChrFx *f)
{
    if ((f->flags & 2) && f->glowMode) {
        f->glowTime += (1.0f / dword_4E8CEC) * dword_4E794C;
        if (f->glowTime >= f->glowLength) {
            f->glowTime = f->glowLength;
            f->flags &= ~0x20002;
        }
        f->glow = f->glowLength > 0.0f ? f->glowTime / f->glowLength : 0.0f;
        if (f->glowMode == 2)
            f->glow = 1.0f - f->glow;
    }
}

static __forceinline float ABSF(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

/* a jet from the back (guess): stronger the faster he turns, gone after ten seconds */
static void sub_11FEC0(ChrFx *f)
{
    if (f->flags & 0x100) {
        Prop *prop = f->chr->prop;
        Vec3 at;
        Mtx m;

        f->unk010 += (1.0f / dword_4E8CEC) * dword_4E794C;
        at.x = at.z = 0.0f;
        at.y = -0.3f;
        matFromEuler(&m, prop->unk0C0 * 0.017453292f, prop->heading * 0.017453292f, prop->unk0C8 * 0.017453292f);
        matTransformPoint(&m, &at);
        at.x = prop->centre.x + prop->pos.x + at.x;
        at.y = prop->centre.y + prop->pos.y + at.y;
        at.z = prop->centre.z + prop->pos.z + at.z;
        if (prop->room & 0x80000000) {
            if (!f->fx18 || fxFinished(f->fx18)) {
                if (f->fx18)
                    S32(f->fx18, 0x14) = 0;
                f->fx18 = sub_FFF70(&f->fx18, 64, 0, &at);
                f->unk010 = 0.0f;
            }
        }
        if (f->fx18) {
            float angle = 0.0f;

            if (f->unk010 < 10.0f) {
                angle = (ABSF(F32(prop, 0xF8)) + ABSF(F32(prop, 0xFC)) + ABSF(F32(prop, 0x100))) * 400.0f + 2.0f;
                if (angle > 30.0f)
                    angle = 30.0f;
            }
            fxSetConeAngle(f->fx18, angle);
            if (angle > 0.0f) {
                fxSetPos(f->fx18, &at);
            } else {
                S32(f->fx18, 0x14) = 0;
                f->fx18 = 0;
            }
        }
    }
}

/* smoke round the body */
static void sub_120110(ChrFx *f)
{
    if (dword_4E7944 > 0) {
        Prop *prop = f->chr->prop;
        float height = f->chr->neckPos.y - prop->pos.y;
        float x = f->chr->neckPos.x - prop->pos.x;
        float z = f->chr->neckPos.z - prop->pos.z;
        float wide = (float)sqrt(z * z + x * x) * 1.5f + 0.1f;
        Vec3 at, speed;

        at.x = (sub_153BD0() * 2.0f - 1.0f) * wide + prop->pos.x;
        at.y = sub_153BD0() * height + prop->pos.y;
        at.z = (sub_153BD0() * 2.0f - 1.0f) * wide + prop->pos.z;
        speed.x = (sub_153BD0() - 0.5f) * 1.2f;
        speed.y = (sub_153BD0() - 0.25f) * 3.6f;
        speed.z = (sub_153BD0() - 0.5f) * 1.2f;
        sub_F8710(13, &f->chr->prop, &at, &speed, 1.0f, 0.0f, 0.5f);
        objSetTint(prop->obj, 19, -1, 4, 77);
    }
}

/* the colour over a player's screen fades away */
static void sub_120270(ChrFx *f)
{
    if (f->flags & 0x200) {
        f->unk09C += (1.0f / dword_4E8CEC) * dword_4E794C;
        if (f->unk09C >= f->unk0A4) {
            f->unk09C = f->unk0A4;
            f->flags &= ~0x200;
        }
        if (f->chr->index < g_numPlayers && f->unk0A4 > 0.0f) {
            float a = (1.0f - f->unk09C / f->unk0A4) * f->unk0A0;
            Player *player = f->chr->prop->player;

            if (player->view) {
                overlayGet(S32(player->view, 0x214))->unk010 = (int)MAX(overlayGet(S32(player->view, 0x214))->unk010, a * 127.0f);
            }
        }
    }
}

/* two rings of light that go up and down through the body, and sparks (types 92 to 94) */
void sub_120380(ChrFx *f)
{
    Prop *prop = f->chr->prop;
    Vec3 speed, at, turn, size;
    Fx *fx;

    speed.x = 0.0f;
    speed.y = 0.7f;
    speed.z = 0.0f;
    turn.x = 0.0f;
    turn.y = 0.0f;
    turn.z = 180.0f;
    at.x = prop->pos.x;
    at.y = prop->pos.y + 0.5f;
    at.z = prop->pos.z;
    size.x = 0.9f;
    size.y = 0.7f;
    size.z = 0.9f;
    fx = sub_104870(0, 92, 0x80000, &at, &turn, &size, 0.5f, 0.0f, 0xFFFF);
    fxSetColour(fx, &speed);
    speed.x = 0.0f;
    speed.y = -0.7f;
    speed.z = 0.0f;
    turn.x = 0.0f;
    turn.y = 0.0f;
    turn.z = 0.0f;
    at.x = prop->pos.x;
    at.y = prop->pos.y + 2.1f;
    at.z = prop->pos.z;
    size.x = 0.9f;
    size.y = 0.7f;
    size.z = 0.9f;
    fx = sub_104870(0, 92, 0x80000, &at, &turn, &size, -0.5f, 0.0f, 0xFFFF);
    fxSetColour(fx, &speed);
    turn.x = 0.0f;
    turn.y = 0.0f;
    turn.z = 0.0f;
    at.x = prop->pos.x;
    at.y = prop->pos.y + 1.2f;
    at.z = prop->pos.z;
    size.x = 0.6f;
    size.y = 0.4f;
    size.z = 0.6f;
    sub_104870(0, 93, 0x80000, &at, &turn, &size, 2.5f, 1.0f, 0xFFFF);
    speed.x = 0.0f;
    speed.y = 0.7f;
    speed.z = 0.0f;
    fx = sub_104BD0(0, 94, 0x880000, &at, 0);
    fxSetColour(fx, &speed);
    speed.x = 0.0f;
    speed.y = -0.7f;
    speed.z = 0.0f;
    fx = sub_104BD0(0, 94, 0x880000, &at, 0);
    fxSetColour(fx, &speed);
}

/* he turns into light and is gone, or the other way round (unk07C 1) */
static void sub_120660(ChrFx *f)
{
    Prop *prop = f->chr->prop;

    f->unk080 += (1.0f / dword_4E8CEC) * dword_4E794C;
    if (f->unk080 >= f->unk084) {
        f->unk080 = 0.0f;
        f->flags &= ~0x8001;
        if (prop->unk208)
            propFree(prop->unk208);
        return;
    }
    if (prop->player && prop->player->controller >= 0) {
        unsigned int a = (unsigned int)(f->unk080 / f->unk084 * 127.0f);

        if (a < 32)
            a <<= 1;
        else
            a = 64 - (unsigned int)((a - 32) * 0.66f);
        overlayCurrent()->addBlue += a;
        overlayCurrent()->alpha += a >> 1;
        overlayCurrent()->colourAlpha += a;
        overlayCurrent()->unk010 += a;
    } else {
        unsigned int a;

        prop->flags |= 1;
        if (!prop->unk208)
            prop->unk208 = sub_B3970(prop);
        if (f->unk07C == 1)
            a = (unsigned int)((f->unk080 / f->unk084) * 127.0f);
        else
            a = (unsigned int)((1.0f - (f->unk080 / f->unk084)) * 127.0f);
        if (prop->unk208)
            objSetTint(prop->unk208->obj, 19, -1, 2, (unsigned char)((a > 63 ? 127 - a : a) * 2));
        objSetTint(prop->obj, 15, -1, 2, a > 63 ? a * 2 - 127 : 0);
    }
}

/* a matrix for each part of the copy that a flash (type 5) draws, larger by scale */
static void sub_120820(ChrFx *f, Prop *copy, float scale)
{
    Prop *prop = f->chr->prop;
    Mtx m;
    int i;

    sub_153600(&m, 1.0f, scale, scale);
    if (!(copy->flags & 0x100))
        for (i = 0; i < copy->obj->model->numMatrices; i++)
            matMul(copy->obj->mtx + i * 16, &m, prop->obj->mtx + i * 16);
}

typedef struct {            /* Fx.data of subtype 16 */
    Mtx   m;
    Vec3  pos[100];         /* 40 */
    int   colour[100];      /* 4F0 */
    float time[100];        /* 680 */
    float unk810;
} Column;

/* begins the column that sub_120AB0 turns: four models round him and a cloud of points */
static void sub_1208A0(ChrFx *f)
{
    Prop *prop = f->chr->prop;
    Vec3 zero = { 0.0f, 0.0f, 0.0f };
    Vec3 at, rot;

    at.x = prop->pos.x;
    at.y = prop->pos.y + 1.0f;
    at.z = prop->pos.z;
    rot.x = 0.0f;
    rot.y = 0.0f;
    rot.z = 0.0f;
    f->props[0] = sub_AB590(53, &at, &rot, 0, (int)&f->props[0], 0, 0);
    rot.x = 90.0f;
    rot.y = 90.0f;
    f->props[1] = sub_AB590(53, &at, &rot, 0, (int)&f->props[1], 0, 0);
    rot.x = 180.0f;
    rot.y = 180.0f;
    f->props[2] = sub_AB590(53, &at, &rot, 0, (int)&f->props[2], 0, 0);
    rot.x = 270.0f;
    rot.y = 270.0f;
    f->props[3] = sub_AB590(53, &at, &rot, 0, (int)&f->props[3], 0, 0);
    f->fx60 = sub_1001D0(&f->fx60, 16, 0, &zero);
    if (f->fx60) {
        Column *data = FIELD(Column *, f->fx60, 0x18);
        int i;

        data->unk810 = -0.7853982f;
        for (i = 0; i < S32(f->fx60, 0x1C); i++) {
            data->pos[i].x = (sub_153BD0() - 0.5f) * 1.7f;
            data->pos[i].y = sub_153BD0() * 2.0f;
            data->pos[i].z = (sub_153BD0() - 0.5f) * 1.7f;
            data->time[i] = 0.0f;
            data->colour[i] = 0x7F7F4F2F;
        }
        sub_153240(&data->m);
        data->m.m[3][0] = at.x;
        data->m.m[3][1] = at.y - 0.1f;
        data->m.m[3][2] = at.z;
        data->m.m[0][0] = 0.1f;
        data->m.m[1][1] = 0.1f;
        data->m.m[2][2] = 0.1f;
    }
}

/* a column that turns and grows, gone after four seconds */
static void sub_120AB0(ChrFx *f)
{
    float dt = (1.0f / dword_4E8CEC) * dword_4E794C;
    int i;

    for (i = 0; i < 4; i++) {
        if (f->props[i]) {
            float *data = (float *)f->props[i]->data;

            if (f->unk05C < 0.0f)
                data[4] = 0.0f;
            else
                data[4] = dword_7A38A0[(int)((f->unk05C * 1.8479956f) * 325.94931f + 0.5f) & 0x7FF];
            if (f->unk05C > 1.7f) {
                propFree(f->props[i]);
                f->props[i] = 0;
            }
        }
    }
    if (f->fx60) {
        Mtx *mtx = FIELD(Mtx *, f->fx60, 0x18);
        Mtx turn, scale;
        float wide;

        sub_153440(&turn, (dt * 300.0f) * 0.017453292f);
        wide = dt * 1.6f + 1.0f;
        sub_153600(&scale, wide, dt * 1.4f + 1.0f, wide);
        sub_153650(mtx, &scale);
        sub_153650(mtx, &turn);
    }
    if (f->unk05C > 4.0f) {
        if (f->fx60) {
            fxFree(f->fx60);
            f->fx60 = 0;
        }
        f->flags &= ~1;
    }
}

static void sub_120C10(ChrFx *f)
{
    if (sub_59DB0(f->chr->prop, 513) || !modelIsPlaying(f->chr->prop, 513))
        f->flags &= ~1;
}

/* the copy of the model that is the shield, and the colour over the screen of a player who has one */
void sub_120C50(ChrFx *f)
{
    Prop *prop = f->chr->prop;
    Prop *held = 0;

    f->unk0CC += (1.0f / dword_4E8CEC) * dword_4E794C;
    if (!prop->unk208)
        prop->unk208 = sub_B3970(prop);
    if (prop->player) {
        held = prop->player->unkE84;
        if (held && held->obj && !held->unk208)
            held->unk208 = sub_B3970(held);
    }
    if (prop->player && prop->player->controller >= 0) {
        int addRed = 106, addGreen = 80, red = 0, green = 0, blue = 0, alpha = 0, more = 0;

        if (dword_79094C == 53) {
            addRed = 20;
            addGreen = 20;
            red = 100;
            green = 60;
            blue = 30;
            alpha = 64;
            more = 30;
        }
        if (f->flags & 0x4000) {
            float a = 1.0f - f->unk0CC * 2.0f;
            float b = 1.0f - a;

            overlayCurrent()->addRed = (int)(overlayCurrent()->addRed * b + addRed * a);
            overlayCurrent()->addGreen = (int)(overlayCurrent()->addGreen * b + addGreen * a);
            overlayCurrent()->addBlue = (int)(overlayCurrent()->addBlue * b + a * 0.0f);
            overlayCurrent()->red = red;
            overlayCurrent()->green = green;
            overlayCurrent()->blue = blue;
            overlayCurrent()->colourAlpha = (int)(overlayCurrent()->colourAlpha * b + alpha * a);
        } else {
            float a = f->unk0CC;

            if (a > 1.0f)
                a = 1.0f;
            a = 1.0f - a;
            overlayCurrent()->addRed = (int)(a * 80.0f + addRed);
            overlayCurrent()->addGreen = (int)(a * 40.0f + addGreen);
            overlayCurrent()->addBlue = (int)(a * 0.0f);
            overlayCurrent()->red = red;
            overlayCurrent()->green = green;
            overlayCurrent()->blue = blue;
            overlayCurrent()->colourAlpha = (int)(more * a + alpha);
        }
    }
    if ((f->flags & 0x4000) && f->unk0CC >= 0.5f) {
        f->flags &= ~0x6000;
        if (prop->unk208) {
            propFree(prop->unk208);
            prop->unk208 = 0;
        }
        if (held && held->unk208) {
            propFree(held->unk208);
            held->unk208 = 0;
        }
    }
}

/* the shield: a copy of the model round the body begins anew */
void sub_120F70(ChrFx *f)
{
    if (!(f->flags & 0x2000) || (f->flags & 0x4000)) {
        Prop *prop = f->chr->prop;

        f->flags &= ~0x4000;
        f->flags |= 0x2000;
        f->unk0CC = 0.0f;
        if (prop->unk208) {
            propFree(prop->unk208);
            prop->unk208 = 0;
        }
        if (prop->player) {
            Prop *held = prop->player->unkE84;

            if (held && held->unk208) {
                propFree(held->unk208);
                held->unk208 = 0;
            }
        }
    }
}

static __forceinline void copyDraw(Prop *prop, Prop *copy, float grow)
{
    Mtx m, tall, product;
    int i;

    sub_153600(&m, 1.0f, 1.4f, 1.4f);
    if (grow != 1.0f)
        sub_153600(&tall, 1.0f, grow, 1.0f);
    if (!(copy->flags & 0x100)) {
        for (i = 0; i < copy->obj->model->numMatrices; i++) {
            matMul(copy->obj->mtx + i * 16, &m, prop->obj->mtx + i * 16);
            if (grow != 1.0f) {
                matMul(&product, copy->obj->mtx + i * 16, &tall);
                sub_1531D0(copy->obj->mtx + i * 16, &product);
            }
        }
    }
}

static void sub_121010(ChrFx *f, Prop *copy, Prop *prop)
{
    float grow = 1.0f;
    float alpha;

    if (f->flags & 0x4000) {
        float t = f->unk0CC * 2.0f;

        grow = t * 5.0f + 1.0f;
        alpha = (1.0f - t) * (1.0f - t);
    } else {
        alpha = f->unk0CC;
        if (alpha > 1.0f)
            alpha = 1.0f;
    }
    objSetFade(prop->obj, alpha, 127, 70, 30);
    objSetTint(copy->obj, 16, -1, 2, (int)(alpha * 127.0f));
    copy->unk031 = prop->unk031;
    copyDraw(prop, copy, grow);
}

static void sub_1211B0(ChrFx *f, Prop *copy)
{
    Prop *prop = f->chr->prop;
    float grow = 1.0f;
    float alpha;

    if (f->flags & 0x4000) {
        float t = f->unk0CC * 2.0f;

        grow = t * 5.0f + 1.0f;
        alpha = (1.0f - t) * (1.0f - t);
    } else {
        alpha = f->unk0CC;
        if (alpha > 1.0f)
            alpha = 1.0f;
    }
    objSetFade(prop->obj, alpha, 127, 70, 30);
    objSetTint(copy->obj, 16, -1, 2, (int)(alpha * 127.0f));
    copyDraw(prop, copy, grow);
    if (prop->player && prop->player->unkE84 && prop->player->unkE84->unk208)
        sub_121010(f, prop->player->unkE84->unk208, prop->player->unkE84);
}

/* 1: the copy of the model is drawn */
int sub_121380(ChrFx *f, Prop *copy)
{
    if (f->flags & 0x2000) {
        sub_1211B0(f, copy);
        return 1;
    }
    if ((f->flags & 1) && f->unk054 == 5) {
        sub_120820(f, copy, 1.3f);
        return 1;
    }
    return 0;
}

void sub_1213D0(ChrFx *f)
{
    if (dword_4E7944 > 0)
        sub_11F300(f);
}

/* type 6 of unk054: a bar of light that sinks over him, and a spark that runs round him with a tail of forty */
static void sub_121430(ChrFx *f)
{
    Prop *prop = f->chr->prop;
    int x0, y0, x1, y1;

    if (sub_A4D70(prop, &x0, &y0, &x1, &y1, 0, 0)) {
        float depth = 0.01f;
        int third = (y1 - y0) / 3;
        unsigned int colour = 0x7F7F7F00 | ((unsigned int)((1.0f - f->unk05C) * 127.0f) & 0xFF);
        int y = (int)((y0 - y1) * f->unk05C + y1);
        float angle;
        Vec3 middle, at;
        int i;

        middle.x = f->chr->neckPos.x - dword_7B0C7C->unk0C0 * 0.15f;
        middle.y = f->chr->neckPos.y - dword_7B0C7C->unk0C4 * 0.15f;
        middle.z = f->chr->neckPos.z - dword_7B0C7C->unk0C8 * 0.15f;
        worldToScreenI(&middle.x, 0, 0, &depth, 1);
        sub_565D0();
        sub_19650(2);
        sub_19D70(2);
        sub_1CD90(2, 146, 0, 4, texGetId(653));
        putFloat3((float)x0, (float)(y - third), depth);
        PUT_INT(SWAP_COLOUR(colour));
        putFloat2(0.0f, 0.0f);
        putFloat3((float)x1, (float)(y - third), depth);
        PUT_INT(SWAP_COLOUR(colour));
        putFloat2(1.0f, 0.0f);
        putFloat3((float)x0, (float)(y + third), depth);
        PUT_INT(SWAP_COLOUR(colour));
        putFloat2(0.0f, 1.0f);
        putFloat3((float)x1, (float)(y + third), depth);
        PUT_INT(SWAP_COLOUR(colour));
        putFloat2(1.0f, 1.0f);
        sub_1D380();
        sub_56630();
        angle = f->unk05C * 25.132742f;
        at.y = (prop->unk1C0.y * 0.006666667f) * 20.0f + ((prop->unk1C0.y * f->unk05C) * 1.75f + prop->pos.y);
        at.x = COSINE(angle) * prop->unk1C0.x * 0.7f + prop->pos.x;
        at.z = SINE(angle) * prop->unk1C0.z * 0.7f + prop->pos.z;
        sub_1D3E0(1, texGetId(656), ASPECT, dword_7B0CC0->unk268 * 0.1953125f, 1.0f, 10.0f, 0, 1);
        sub_1D5F0(at.x, at.y, at.z, 0x656565 | ((colour & 0x7F) << 24), dword_7B0CC0->unk268 * 0.4f, 0.0f, 0.0f);
        sub_1D380();
        sub_1D3E0(40, texGetId(773), ASPECT, dword_7B0CC0->unk268 * 0.1953125f, 1.0f, 10.0f, 0, 1);
        for (i = 0; i < 40; i++) {
            int step = (int)(angle * 325.94931f + 0.5f);

            angle -= 0.15707964f;
            at.x = dword_7A38A0[(step + 0x200) & 0x7FF] * prop->unk1C0.x * 0.7f + prop->pos.x;
            at.y -= prop->unk1C0.y * 0.006666667f;
            at.z = dword_7A38A0[step & 0x7FF] * prop->unk1C0.z * 0.7f + prop->pos.z;
            sub_1D5F0(at.x, at.y, at.z, SWAP_COLOUR(colour), (1.0f - i * 0.025f) * dword_7B0CC0->unk268 * 0.2f, 0.0f, 0.0f);
        }
        sub_1D380();
    }
}

void sub_120380(ChrFx *);

void sub_11F510(ChrFx *f)
{
    f->flags |= 0x400;
    f->unk0A8 = 30.0f;
}

void sub_11F540(ChrFx *f)
{
    f->flags |= 0x1000;
    f->unk0AC = 20.0f;
}

void sub_11F570(ChrFx *f)
{
    f->flags |= 0x800;
    f->unk0B0 = 30.0f;
}

void chrFadeIn(ChrFx *f, float length, float a)
{
    f->unk028 = 0.0f;
    if (f->flags & 0x10) {
        if (f->fadeState == 2) {
            f->fadeTime = (1.0f - f->fadeTime / f->fadeLength) * length;
            f->fadeState = 0;
        }
    } else {
        f->fadeState = 0;
        f->flags |= 0x10;
        f->fadeTime = 0.0f;
    }
    f->unk030 = a;
    f->fadeLength = length;
}

void sub_125EE0(ChrFx *f)
{
    chrFadeIn(f, 1.0f, 0.1f);
    f->unk028 = 30.0f;
}

void chrFadeOut(ChrFx *f, float length)
{
    if (f->flags & 0x10) {
        if (f->fadeState == 0)
            f->fadeTime = (1.0f - f->fadeTime / f->fadeLength) * length;
        else if (f->fadeState == 1)
            f->fadeTime = 0.0f;
    } else
        f->fadeTime = 0.0f;
    f->fadeState = 2;
    f->fadeLength = length;
}

void sub_11F710(ChrFx *f)
{
    f->flags &= ~0x1000000;
    chrFadeOut(f, 0.5f);
}

float chrFadeAlpha(ChrFx *f)
{
    float a = 1.0f;
    if (f->flags & 0x10) {
        switch (f->fadeState) {
        case 0:
            a = 1.0f - f->fadeTime / f->fadeLength;
            break;
        case 1:
            a = 0.0f;
            break;
        case 2:
            a = f->fadeTime / f->fadeLength;
            break;
        }
    }
    return a;
}

void chrGlowStop(ChrFx *f, float length)
{
    f->flags |= 2;
    f->glowTime = 0.0f;
    f->glowMode = 2;
    f->glowLength = length;
    f->glowMask = 63;
}

void chrGlowStart(ChrFx *f, float length)
{
    f->flags |= 2;
    f->glowLength = length;
    f->glowMode = 1;
    f->glowTime = 0.0f;
    f->glowMask = 63;
}

void sub_120220(ChrFx *f, float a, float b)
{
    if (!(f->flags & 0x200) || !(f->unk0A0 > a)) {
        f->unk0A0 = a;
        f->flags |= 0x200;
        f->unk0A4 = b;
        f->unk09C = 0.0f;
    }
}

void sub_120600(ChrFx *f, int a, float b)
{
    sub_120380(f);
    f->unk084 = b;
    f->unk07C = a;
    f->unk080 = 0.0f;
    if (f->chr->prop->player)
        f->flags |= 0x8000;
    if (f->chr->prop->player && (f->flags & 1))
        f->flags &= ~1;
}

void sub_120FF0(ChrFx *f)
{
    if (f->flags & 0x2000) {
        f->flags |= 0x4000;
        f->unk0CC = 0.0f;
    }
}

void chrFxMoveEmitters(ChrFx *f)
{
    Prop *obj = f->chr->prop;
    int i;
    for (i = 0; i < 4; i++)
        if (emitterValid(f->emitters[i]))
            emitterSetPos(f->emitters[i], &obj->pos);
}

void chrFxInit(ChrFx *f, Chr *chr)
{
    memset(f, 0, sizeof(*f));
    f->chr = chr;
    f->unk054 = -1;
    f->unk074 = -1;
}

void sub_121AC0(ChrFx *f)
{
    int i;
    if (f->fx18) {
        fxFree(f->fx18);
        f->fx18 = 0;
    }
    if (f->fx60) {
        fxFree(f->fx60);
        f->fx60 = 0;
    }
    for (i = 0; i < 4; i++)
        if (f->props[i]) {
            propFree(f->props[i]);
            f->props[i] = 0;
        }
}

int sub_121BA0(ChrFx *f)
{
    if (f->chr->index >= g_numPlayers && (f->flags & 1)) {
        if (f->unk054 != 5) {
            if (f->unk05C < 0.8f)
                return 0;
        } else {
            if (f->unk084 > f->unk05C)
                return 0;
        }
    }
    return 1;
}

int sub_124C70(char *a)
{
    return (*(unsigned int *)(a + 0xC6C) >> 21) & 1;
}

void sub_124C90(ChrFx *f)
{
    if (f->flags & 0x200000) {
        f->unk188 = 45.0f;
        if (f->unk17C == 2)
            f->unk17C = 1;
    } else {
        f->flags |= 0x200000;
        f->unk180 = 0.0f;
        f->unk184 = 0.0f;
        f->unk17C = 0;
        f->unk188 = 45.0f;
    }
}

int sub_124F30(ChrFx *f)
{
    if ((f->flags & 0x8000000) && f->unk194 >= 0.5f)
        return 1;
    return 0;
}

/* a new life: nothing of the old one is left, and he fades in */
void sub_121B20(ChrFx *f)
{
    sub_121AC0(f);
    chrFadeOut(f, 0.5f);
    f->flags &= ~0x1000000;
    sub_F8870(f->chr->index);
}

/* begins the light that runs over the body, sub_121D00 */
void sub_121BF0(ChrFx *f)
{
    if (!(f->flags & 0x40000)) {
        PropLight *light = &f->light;
        int i;

        f->flags |= 0x40000;
        for (i = 0; i < 6; i++) {
            f->unk0F4[0][i] = 0.0f;
            f->unk0F4[1][i] = sub_153BD0() + 1.5f;
            f->unk0F4[2][i] = sub_153BD0();
            f->unk0F4[3][i] = sub_153BD0();
            f->unk0F4[4][i] = sub_153BD0();
            f->unk0F4[0][i] = sub_153BD0() * (f->unk0F4[2][i] + f->unk0F4[1][i]);
        }
        memset(light, 0, sizeof(*light));
        light->ambient.x = 0.15f;
        light->ambient.y = 0.15f;
        light->ambient.z = 0.15f;
        light->colour[0].x = 0.5f;
        light->colour[0].y = 0.5f;
        light->colour[0].z = 0.5f;
        light->colour[1].x = 0.0f;
        light->colour[1].y = 0.0f;
        light->colour[1].z = 0.0f;
        light->colour[2].x = 0.0f;
        light->colour[2].y = 0.0f;
        light->colour[2].z = 0.0f;
        light->strength[0] = 1.5f;
        light->yaw[0] = light->pitch[0] = -1.5707964f;
        light->yaw[1] = light->pitch[1] = light->strength[1] = 0.0f;
        light->yaw[2] = light->pitch[2] = light->strength[2] = 0.0f;
    }
}

/* light that runs over the body: six spots, each with times of its own */
static void sub_121D00(ChrFx *f)
{
    float dt = (1.0f / dword_4E8CEC) * dword_4E794C;
    float *time = &f->unk0F4[0][0];
    int i, n;

    for (i = 0; i < 6; i++, time++) {
        time[0] += dt;
        if (time[0] > time[6] + time[12]) {
            time[0] = 0.0f;
            time[6] = sub_153BD0() + 1.5f;
            time[12] = sub_153BD0();
            time[18] = sub_153BD0();
            time[24] = sub_153BD0();
        }
    }
    dword_73ECCC[0] = f->chr->prop;
    n = 1;
    if (f->chr->hat) {
        dword_73ECCC[1] = f->chr->hat;
        n = 2;
    }
    if (f->chr->gun[0].prop)
        dword_73ECCC[n++] = f->chr->gun[0].prop;
    if (f->chr->gun[1].prop)
        dword_73ECCC[n++] = f->chr->gun[1].prop;
    if (f->chr->unk080)
        dword_73ECCC[n++] = f->chr->unk080;
    for (i = 0; i < n; i++)
        sub_942B0(dword_73ECCC[i]->obj, 8);
}

typedef struct {            /* a part of the screen that is copied into a texture */
    int   texture;
    int   unk04;
    int   x0, y0, x1, y1;       /* 08 on the screen */
    float left, top;            /* 18 the same as numbers */
    float width, height;        /* 20 */
    float x0f, y0f, x1f, y1f;   /* 28 */
    int   clipX0, clipY0;       /* 38 the whole picture */
    int   clipX1, clipY1;       /* 40 */
    float scale;                /* 48 */
} ScreenCopy;
ASSERT_SIZE(ScreenCopy, 76);

ScreenCopy unk_7AC700;


/* 0: the screen has no size */
static int sub_121E20(ScreenCopy *copy, int x0, int y0, int x1, int y1)
{
    memset(copy, 0, sizeof(*copy));
    copy->texture = -1;
    copy->unk04 = -1;
    copy->x0 = x0;
    copy->y0 = y0;
    copy->x1 = x1;
    copy->y1 = y1;
    copy->left = (float)x0;
    copy->top = (float)y0;
    copy->width = (float)(x1 - x0);
    copy->height = (float)(y1 - y0);
    copy->scale = 1.0f;
    copy->x0f = (float)x0;
    copy->y0f = (float)y0;
    copy->x1f = (float)x1;
    copy->y1f = (float)y1;
    copy->clipX0 = 0;
    copy->clipY0 = 0;
    copy->clipX1 = dword_4E8CF0;
    copy->clipY1 = dword_4E8CF4;
    if (copy->clipX1 <= 0 || copy->clipY1 <= 0)
        return 0;
    copy->texture = dword_4E0D6C;
    return 1;
}

static void sub_121EE0(ScreenCopy *copy)
{
    sub_1C720(copy->texture);
    sub_1BE80((float)copy->clipX0, (float)copy->clipY0, (float)copy->clipX1, (float)copy->clipY1, copy->clipX0 * 16, copy->clipY0 * 16,
              copy->clipX1 * 16, copy->clipY1 * 16, 0x7F7F7F7F);
}

static __forceinline void pushVertex(float x, float y, float z, unsigned int colour, float u, float v)
{
    *g_vtxOut = x;
    g_vtxOut++;
    *g_vtxOut = y;
    g_vtxOut++;
    *g_vtxOut = z;
    g_vtxOut++;
    PUT_INT(colour);
    *g_vtxOut = u;
    g_vtxOut++;
    *g_vtxOut = v;
    g_vtxOut++;
}

#define TO_FLOAT(x) ((float)(x))
#define SQ(x) ((x) * (x))
#define SUM_SQ(x, y, z) (SQ(x) + SQ(y) + SQ(z))

static __forceinline float lenOf(float x, float y, float z)
{
    return TO_FLOAT(sqrt(SUM_SQ(x, y, z)));
}

#define WAVE(turn, size, amount) ((((turn) * (size)) * (amount) + 1.0f) * 0.5f)

/* the light that runs over the body (sub_121D00), seen on the picture round him: which 1 the copy of the picture with his shape in it,
   2 the copy drawn over the screen with its corners moving, and six waves that run down over it */
static void sub_121F50(ChrFx *f, int which)
{
    Prop *prop = f->chr->prop;
    float time = (1.0f / dword_4E8CEC) * dword_7DE318;
    float fade = 1.0f;
    int x0, y0, x1, y1;
    float depth;

    if (sub_A4D70(prop, &x0, &y0, &x1, &y1, &depth, 1)) {
        Vec3 side, up;
        int atX, atY, sideX, upY;
        float width, height, dist;

        debugNull(1);
        side.x = f->chr->neckPos.x + dword_7B0CC0->unk370.x;
        side.y = f->chr->neckPos.y + dword_7B0CC0->unk370.y;
        side.z = f->chr->neckPos.z + dword_7B0CC0->unk370.z;
        up.x = f->chr->neckPos.x + dword_7B0CC0->unk364.x;
        up.y = f->chr->neckPos.y + dword_7B0CC0->unk364.y;
        up.z = f->chr->neckPos.z + dword_7B0CC0->unk364.z;
        worldToScreenI(&f->chr->neckPos.x, &atX, &atY, 0, 1);
        worldToScreenI(&side.x, &sideX, 0, 0, 1);
        worldToScreenI(&up.x, 0, &upY, 0, 1);
        width = (float)(sideX - atX);
        height = (float)(upY - atY);
        dist = lenOf(f->chr->neckPos.x - dword_7B0CC0->unk27C.x, f->chr->neckPos.y - dword_7B0CC0->unk27C.y,
                     f->chr->neckPos.z - dword_7B0CC0->unk27C.z);
        if (depth < 0.61f || dist < 1.0f)
            return;
        if (dist < 2.0f)
            fade = dist - 1.0f;
        if (sub_121E20(&unk_7AC700, x0, y0, x1, y1)) {
            float left0, top0, right0, top1, left1, bottom0, right1, bottom1;

            sub_19D70(14);
            sub_1A010(unk_7AC700.clipX0, unk_7AC700.clipY0, unk_7AC700.clipX1, unk_7AC700.clipY1);
            sub_1ED60(2);
            sub_19650(0);
            sub_1EDE0(unk_7AC700.texture, -1);
            sub_1A0D0(15, unk_7AC700.clipX0, unk_7AC700.clipY0, unk_7AC700.clipX1, unk_7AC700.clipY1, 0);
            if (which & 1) {
                sub_19650(4);
                prop->light = &f->light;
                sub_8F950(prop->obj, 0, 0);
                prop->light = 0;
            }
            sub_19650(0);
            left0 = (float)x0 - WAVE(SINE(time * 1.8849558f), width, 0.1f);
            top0 = (float)y0 - WAVE(COSINE((time + 0.2f) * 2.1991148f), height, 0.09f);
            right0 = (float)x1 + WAVE(SINE((time + 0.4f) * 1.2566371f), width, 0.1f);
            top1 = (float)y0 - WAVE(COSINE((time + 0.6f) * 2.8274333f), height, 0.11f);
            left1 = (float)x0 - WAVE(SINE((time + 0.7f) * 1.5707964f), width, 0.08f);
            bottom0 = (float)y1 + WAVE(COSINE((time + 0.8f) * 1.8849558f), height, 0.12f);
            right1 = (float)x1 + WAVE(SINE((time + 0.5f) * 2.5132742f), width, 0.09f);
            bottom1 = (float)y1 + WAVE(COSINE((time + 0.3f) * 2.1991148f), height, 0.1f);
            if (x0 <= dword_7E71C8->x0) {
                if (left0 > dword_7E71C8->x0)
                    left0 = (float)dword_7E71C8->x0;
                if (left1 > dword_7E71C8->x0)
                    left1 = (float)dword_7E71C8->x0;
            }
            if (y0 <= dword_7E71C8->y0) {
                if (top0 > dword_7E71C8->y0)
                    top0 = (float)dword_7E71C8->y0;
                if (top1 > dword_7E71C8->y0)
                    top1 = (float)dword_7E71C8->y0;
            }
            if (x1 >= dword_7E71C8->x1 - 1) {
                if (right0 < dword_7E71C8->x1)
                    right0 = (float)dword_7E71C8->x1;
                if (right1 < dword_7E71C8->x1)
                    right1 = (float)dword_7E71C8->x1;
            }
            if (y1 >= dword_7E71C8->y1 - 1) {
                if (bottom0 < dword_7E71C8->y1)
                    bottom0 = (float)dword_7E71C8->y1;
                if (bottom1 < dword_7E71C8->y1)
                    bottom1 = (float)dword_7E71C8->y1;
            }
            if (which & 1) {
                float passes;
                int i;

                sub_121EE0(&unk_7AC700);
                sub_1EDE0(unk_7AC700.texture, -1);
                sub_19D70(24);
                passes = (float)sqrt(unk_7AC700.scale) * 3.0f;
                i = (int)ceil(passes);
                floor(passes);              /* the result is not used in the original either */
                sub_2A2D0(36);
                dword_6652E0[0] = unk_7AC700.texture;
                sub_2A310(0);
                sub_18EA0(6, 13, 53, i * 4);
                while (i) {
                    float u0, v0, u1, v1;
                    unsigned int colour;
                    int down;

                    i--;
                    u0 = unk_7AC700.x0f;
                    u1 = unk_7AC700.x1f;
                    v0 = unk_7AC700.y0f;
                    v1 = unk_7AC700.y1f;
                    colour = ((unsigned int)((1.0f - i * 0.16666667f) * 96.0f) & 0xFF) | 0x8080800;
                    down = i << 2;
                    pushVertex(unk_7AC700.x0f, unk_7AC700.y0f, 0.001f, colour, u0, v0);
                    pushVertex(unk_7AC700.x1f, unk_7AC700.y0f, 0.001f, colour, u1, v0);
                    pushVertex(unk_7AC700.x1f, (float)down + unk_7AC700.y1f, 0.001f, colour, u1, v1);
                    pushVertex(unk_7AC700.x0f, (float)down + unk_7AC700.y1f, 0.001f, colour, u0, v1);
                }
                sub_459D0();
                sub_2A320();
                sub_2A2D0(-1);
                sub_22FF0();
            }
            if (which & 2) {
                float rowV[11], rowY[11];
                float step = (unk_7AC700.y1f - unk_7AC700.y0f - 2.0f) * 0.1f;
                float u0, v0, u1, v1;
                unsigned int colour;
                int i, j;

                sub_1EDE0(-6, -1);
                colour = ((unsigned int)(fade * 96.0f) << 24) | 0x808080;
                sub_19D70(2);
                sub_19650(2);
                sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
                unk_7AC700.scale = 1.0f;
                u0 = sub_560E0(unk_7AC700.texture, (unk_7AC700.x0f + 1.0f) * unk_7AC700.scale);
                u1 = sub_560E0(unk_7AC700.texture, (unk_7AC700.x1f - 1.0f) * unk_7AC700.scale);
                v0 = sub_56120(unk_7AC700.texture, (unk_7AC700.y0f + 1.0f) * unk_7AC700.scale);
                v1 = sub_56120(unk_7AC700.texture, (unk_7AC700.y1f - 1.0f) * unk_7AC700.scale);
                sub_565D0();
                sub_1CD90(2, 146, 3, 4, unk_7AC700.texture);
                pushFloat3(left0, top0, depth);
                PUT_INT(colour);
                vtxWriteUV(u0, v0);
                pushFloat3(right0, top1, depth);
                PUT_INT(colour);
                vtxWriteUV(u1, v0);
                pushFloat3(left1, bottom0, depth);
                PUT_INT(0x808080);
                vtxWriteUV(u0, v1);
                pushFloat3(right1, bottom1, depth);
                PUT_INT(0x808080);
                vtxWriteUV(u1, v1);
                sub_1D380();
                for (i = 0; i < 11; i++) {
                    float y = i * step + unk_7AC700.y0f + 1.0f;

                    rowY[i] = y;
                    rowV[i] = sub_56120(unk_7AC700.texture, y);
                }
                for (i = 0; i < 6; i++) {
                    float at = f->unk0F4[0][i] / f->unk0F4[1][i];

                    if (at < 1.0f) {
                        float stepY = (float)(y1 - y0) * 0.1f;
                        float square = at * at;
                        float strength = 1.0f - at * at;

                        sub_1CD90(2, 146, 3, 22, unk_7AC700.texture);
                        for (j = 0; j < 11; j++) {
                            float down = j * 0.1f;
                            float wave = SINE(((down * 0.25f + square) + f->unk0F4[3][i]) * 6.2831855f) * 0.75f;
                            float ramp = down < 0.5f ? down * 2.0f : 1.0f;
                            float light = ramp + at - 1.0f;
                            float part = MIN(1.0f, MAX(0.0f, light));
                            float shift = (part * wave * width) * 0.5f;
                            float left = TO_FLOAT(x0) + shift;
                            float right = TO_FLOAT(x1) + shift;
                            float y = at * height * f->unk0F4[4][i] * 0.7f + j * stepY + (float)y0;
                            float tint;
                            if (x0 <= dword_7E71C8->x0 && left > dword_7E71C8->x0)
                                left = (float)dword_7E71C8->x0;
                            if (x1 >= dword_7E71C8->x1 - 1 && right < dword_7E71C8->x1)
                                right = (float)dword_7E71C8->x1;
                            if (rowY[j] >= dword_7E71C8->y1 - 1 && y < dword_7E71C8->y1)
                                y = (float)dword_7E71C8->y1;
                            tint = (float)(((unsigned int)((1.0f - down) * part * strength * fade * 96.0f) << 24) | 0x7F7F7F);
                            pushVertex(left, y, depth, (unsigned int)tint, u0, rowV[j]);
                            pushVertex(right, y, depth, (unsigned int)tint, u1, rowV[j]);
                        }
                        sub_1D380();
                    }
                }
                sub_56630();
            }
            sub_1ED60(1);
        }
    }
}

/* he bends the picture behind him: the part round his place on the screen drawn small, and back again */
static void sub_122F10(ChrFx *f)
{
    Prop *prop = f->chr->prop;
    float depth = 0.0f;
    int blend = sub_19640();
    int x0, y0, x1, y1;

    if (prop != dword_7B0C7C->prop && sub_A4D70(prop, &x0, &y0, &x1, &y1, &depth, 1)) {
        float near3 = depth * depth * depth;
        float growX = (1.0f - (near3 * near3) * near3) * 130.0f;
        float growY = (1.0f - (near3 * near3) * near3) * 130.0f;
        int left = (int)(x0 - growX);
        int top = (int)(y0 - growY);
        int right = (int)(x1 + growX);
        int bottom = (int)(y1 + growY);
        int width = right - left;
        int height = bottom - top;

        if (width > 0 && height > 0) {
            float scaleX = 256.0f / width;
            float scaleY = 256.0f / height;
            int target, i;

            sub_19650(2);
            sub_1C6F0((Mtx *)dword_7B0CC0->mtx208);
            debugNull(1);
            sub_942B0(prop->obj, 1);
            objSetTint(prop->obj, -1, -1, 2, 0);
            sub_19D70(1);
            sub_8F950(prop->obj, 0, 0);
            sub_1F790(-6, -1, 1, 0, 0);
            target = dword_4E0D6C;
            sub_1EDE0(target, -1);
            sub_19D70(14);
            sub_19650(0);
            sub_1A010(0, 0, 256, 256);
            sub_1A0D0(15, 0, 0, 256, 256, 0);
            sub_1ED60(1);
            sub_19D70(2);
            sub_19650(2);
            dword_665408 = 1;
            sub_2A2D0(37);
            sub_2A310(0);
            i = 5;
            do {
                float inY = (1.0f - i * 0.2f) * growY;
                float inX = (1.0f - i * 0.2f) * growX;

                sub_1B7B0(((float)left + inX - (float)left) * scaleX, ((float)top + inY - (float)top) * scaleY,
                          ((float)right - inX - (float)left) * scaleX, ((float)bottom - inY - (float)top) * scaleY,
                          x0 << 4, y0 << 4, x1 << 4, y1 << 4, 0x6060607F);
            } while (--i > 0);
            sub_2A320();
            sub_2A2D0(-1);
            sub_1EDE0(-6, -1);
            sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
            sub_19D70(14);
            sub_1A0D0(8, x0, y0, x1, y1, 0);
            sub_19D40(127);
            sub_19D70(16);
            sub_1F790(target, -1, 1, 0, 0);
            sub_1EDE0(-6, -1);
            sub_1F090(left, top, right, bottom, 0, 0, 0xFF0, 0xFF0, 0x8080807F);
            sub_19650(blend);
        }
    }
}

static void sub_1232D0(ChrFx *f)
{
    float dt = (1.0f / dword_4E8CEC) * dword_4E794C;

    if (f->unk170 == 2) {
        float a = f->unk178 * dt + f->unk174;

        if (a > 1.0f)
            a = 1.0f;
        f->unk174 = a;
    } else if (f->unk170 == 1) {
        float a = f->unk174 - f->unk178 * dt;

        if (a < 0.0f)
            a = 0.0f;
        f->unk174 = a;
    }
}

typedef struct {            /* how sub_123350 draws a character over the picture */
    unsigned int colour;
    int filter;
    int unk08;              /* 1: the bits of sub_942B0 are taken back at once */
    int blurred;            /* 0C: first into a picture of 256 by 256 */
    int unk10;
} Shade;

extern Shade dword_4E65B0[];

/* a character as one colour over the picture */
static void sub_123350(int kind, float alpha, Prop *prop)
{
    Shade *shade = &dword_4E65B0[kind];
    float depth = 0.0f;
    int blend = sub_19640();
    int filter = sub_19D50();
    int state = stateSet(6, 0);
    unsigned int colour = colourScaleAlpha(shade->colour, alpha);
    int x0, y0, x1, y1;

    if (sub_A4D70(prop, &x0, &y0, &x1, &y1, &depth, 1)) {
        int width = x1 - x0;
        int height = y1 - y0;

        if (width > 0 && height > 0) {
            sub_1C6F0((Mtx *)dword_7B0CC0->mtx208);
            debugNull(1);
            sub_19650(2);
            sub_942B0(prop->obj, 1);
            sub_19D70(1);
            sub_8F950(prop->obj, 0, 0);
            if (shade->unk08)
                sub_942D0(prop->obj, 1);
            if (shade->blurred) {
                int w = width > 256 ? 256 : width;
                int h = height > 256 ? 256 : height;
                int target = dword_4E0D6C;

                sub_1EDE0(target, -1);
                sub_1F790(-6, -1, 3, 0, 0);
                sub_19D70(14);
                sub_1ED60(2);
                sub_19650(0);
                sub_1A010(0, 0, 255, 255);
                sub_1A0D0(15, 0, 0, 256, 256, 0x7F7F7F);
                sub_1ED60((shade->unk10 != 0) + 2);
                sub_1F790(-6, -1, 3, 0, 0);
                dword_665408 = 3;
                sub_2A2D0(37);
                sub_2A310(0);
                sub_1F090(0, 0, w, h, x0 << 4, y0 << 4, x1 << 4, y1 << 4, 0x8080807F);
                sub_2A320();
                sub_2A2D0(-1);
                sub_1ED60(1);
                sub_1EDE0(-6, -1);
                sub_1A010(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1);
                sub_19D70(shade->filter);
                sub_1F790(target, -1, 1, 0, 0);
                sub_204F0(x0, y0, x1, y1, 0, 0, w << 4, h << 4, 2, 3, colour, 0);
            } else {
                sub_19D70(shade->filter);
                sub_1F790(-6, -1, 1, 0, 0);
                sub_204F0(x0, y0, x1, y1, x0 << 4, y0 << 4, x1 << 4, y1 << 4, 2, 3, colour, 0);
            }
            sub_19D70(14);
            sub_1A0D0(8, x0, y0, x1, y1, 0);
            sub_19650(blend);
            sub_19D70(filter);
            stateSet(6, state);
        }
    }
}

#define PUT_FLOAT(v) (*g_vtxOut = (v), g_vtxOut++)
#define SHIELD_ROWS 21      /* from one end of the shell to the other */
#define SHIELD_POINTS 10    /* half way round it */
/* where a corner p of the shell, d away from the middle, lies in the half size picture; pulled a little to the middle */
#define TO_PICTURE(u, v, p, d) \
    u = (((0.0f - (d).x * in) + (p).x) - dword_7E71C8->x0) * 0.5f; \
    v = (((0.0f - (d).y * in) + (p).y) - dword_7E71C8->y0) * 0.5f;

/* the shield round a character: a shell of light over the picture, the picture behind it bent (copied at half size and drawn again through the
   shell), a bright edge, and a flash across it when it breaks */
void sub_123670(ChrFx *f)
{
    Prop *prop = f->chr->prop;
    Vec3 pos, at;
    float x, y, depth;
    float right, top, back;
    int x0, y0, x1, y1, width, height;
    int left, up, end, bottom;
    float turn, alpha, size, bright, strength;
    float half, tall, innerHalf, innerTall;
    float rx, down, deep, edgeX, edgeY, ratio;
    float fade[SHIELD_ROWS];
    Vec3 grid[SHIELD_ROWS][SHIELD_POINTS];
    float facing[SHIELD_ROWS][SHIELD_POINTS][2];        /* worked out and not used */
    int texture;
    int i, j;

    pos.x = prop->centre.x;
    pos.y = prop->centre.y;
    pos.z = prop->centre.z;
    pos.x += prop->pos.x;
    pos.y += prop->pos.y;
    pos.z += prop->pos.z;
    if (worldToScreenF(&pos.x, &x, &y, &depth, 1) & 2)
        return;
    x0 = dword_7E71C8->x0;
    y0 = dword_7E71C8->y0;
    x1 = dword_7E71C8->x1 + 1;
    y1 = dword_7E71C8->y1 + 1;
    width = (x1 - x0) / 2;
    height = (y1 - y0) / 2;
    turn = sub_153BD0();
    alpha = 1.0f;
    size = 1.0f;
    if (f->unk17C == 0)
        alpha = f->unk180;
    if (f->unk17C == 2) {
        float t = f->unk180 * 2.0f;

        if (t > 1.0f)
            t = 1.0f;
        alpha = 1.0f - t;
        size = t + 1.0f;
    }
    bright = (f->unk184 * 170.0f + 48.0f) * alpha;
    strength = alpha * 127.0f;
    for (i = 0; i < SHIELD_ROWS; i++) {
        float row = i * 0.05f;
        float t = 1.0f - row;

        fade[i] = 1.0f;
        if (t < 0.5f)
            fade[i] = (t - 0.2f) * 3.3333333f;
        if (t > 0.85f)
            fade[i] = (1.0f - t) * fade[i] * 6.6666679f;
        if (fade[i] < 0.0f)
            fade[i] = 0.0f;
    }
    half = dword_53A3C8[f->chr->type48].unk1C * 0.49f;
    tall = dword_53A3C8[f->chr->type48].unk1C * size * 0.7f;
    innerTall = tall * 0.925f;
    innerHalf = half * 0.925f;
    at.x = pos.x;
    at.y = pos.y;
    at.z = pos.z;
    at.x += dword_7B0CC0->unk370.x * (0.0f - half);
    at.y += dword_7B0CC0->unk370.y * (0.0f - half);
    at.z += dword_7B0CC0->unk370.z * (0.0f - half);
    at.x += dword_7B0CC0->unk364.x * tall;
    at.y += dword_7B0CC0->unk364.y * tall;
    at.z += dword_7B0CC0->unk364.z * tall;
    worldToScreenF(&at.x, &right, &top, 0, 1);
    at.x = pos.x;
    at.y = pos.y;
    at.z = pos.z;
    at.x += dword_7B0CC0->unk334.x * (0.0f - half);
    at.y += dword_7B0CC0->unk334.y * (0.0f - half);
    at.z += dword_7B0CC0->unk334.z * (0.0f - half);
    worldToScreenF(&at.x, 0, 0, &back, 1);
    rx = right - x;
    down = top - y;
    deep = back - depth;
    ratio = rx / half;
    at.x = pos.x;
    at.y = pos.y;
    at.z = pos.z;
    at.x += dword_7B0CC0->unk370.x * (0.0f - innerHalf);
    at.y += dword_7B0CC0->unk370.y * (0.0f - innerHalf);
    at.z += dword_7B0CC0->unk370.z * (0.0f - innerHalf);
    at.x += dword_7B0CC0->unk364.x * innerTall;
    at.y += dword_7B0CC0->unk364.y * innerTall;
    at.z += dword_7B0CC0->unk364.z * innerTall;
    worldToScreenF(&at.x, &right, &top, 0, 1);
    edgeX = right - x;
    edgeY = top - y;
    for (i = 0; i < SHIELD_ROWS; i++) {
        float angle = (i * 0.05f) * 3.1415927f;
        float cosine = COSINE(angle);
        float sine = SINE(angle);

        for (j = 0; j < SHIELD_POINTS; j++) {
            float turned = (j * 0.11111111f) * 3.1415927f;
            float along = COSINE(turned);
            float ring = SINE(turned);

            facing[i][j][0] = ring * cosine;
            facing[i][j][1] = along;
            grid[i][j].x = (ring * cosine) * rx + x;
            grid[i][j].y = along * down + y;
            grid[i][j].z = (ring * sine) * deep + depth;
            grid[i][j].z = MAX(grid[i][j].z, 0.0f);
        }
    }
    sub_19650(2);
    sub_19D70(2);
    sub_565D0();
    sub_1A010(x0, y0, x1, y1);
    debugNull(1);
    for (i = 0; i < SHIELD_ROWS - 1; i++) {
        float row = i * 0.05f;
        float next = (i + 1) * 0.05f;

        sub_1CD90(2, 0x91, 5, SHIELD_POINTS * 2, texGetId(822));
        for (j = 0; j < SHIELD_POINTS; j++) {
            float part = j * 0.11111111f;
            float light = (1.0f - part - 0.25f) * 1.3f;
            unsigned int c0, c1;

            if (light < 0.0f)
                light = 0.0f;
            c0 = (int)((fade[i] * light) * bright) | 0x7F7F7F00;
            c1 = (int)((fade[i + 1] * light) * bright) | 0x7F7F7F00;
            putPos(grid[i][j].x, grid[i][j].y, grid[i][j].z);
            putColour(SWAP_COLOUR(c0));
            putUV((row + turn) * 4.0f, (part + turn) * 4.0f);
            putPos(grid[i + 1][j].x, grid[i + 1][j].y, grid[i + 1][j].z);
            putColour(SWAP_COLOUR(c1));
            putUV((next + turn) * 4.0f, (part + turn) * 4.0f);
        }
        sub_1D380();
    }
    texture = dword_4E0D70;
    sub_1ED60(2);
    sub_19D70(14);
    sub_1EDE0(texture, -1);
    sub_1A010(0, 0, width, height);
    sub_1ED50(-6);
    sub_1F090(0, 0, width, height, (int)((float)x0 * 16.0f), (int)((float)y0 * 16.0f), (int)((float)x1 * 16.0f), (int)((float)y1 * 16.0f), 0x8080807F);
    sub_1EDE0(-6, -1);
    sub_1A010(x0, y0, x1, y1);
    debugNull(1);
    sub_19650(2);
    sub_19D70(1);
    sub_1ED60(1);
    sub_1F790(texture, -1, 1, 0, 0);
    for (i = 0; i < SHIELD_ROWS - 1; i++) {
        sub_1CD90(2, 0x91, 5, SHIELD_POINTS * 2, -8);
        for (j = 0; j < SHIELD_POINTS; j++) {
            float in = sub_153BD0() * 0.1f;     /* how far a corner of the picture is pulled to the middle */
            float part = j * 0.11111111f;
            float light = (1.0f - part - 0.25f) * 1.7f;
            float light0, light1;
            unsigned int c0, c1;
            Vec3 d0, d1;
            float px0, py0, px1, py1, u0, v0, u1, v1;

            light = light > 1.0f ? 1.0f : light < 0.0f ? 0.0f : light;
            light0 = fade[i] * light;
            light1 = fade[i + 1] * light;
            if (i == 0)
                light0 = 0.0f;
            else if (i == SHIELD_ROWS - 2)
                light1 = 0.0f;
            c0 = (int)(light0 * strength) | 0x7F7F7F00;
            c1 = (int)(light1 * strength) | 0x7F7F7F00;
            d0.x = grid[i][j].x - x;
            d0.y = grid[i][j].y - y;
            d1.x = grid[i + 1][j].x - x;
            d1.y = grid[i + 1][j].y - y;
            TO_PICTURE(px0, py0, grid[i][j], d0)
            TO_PICTURE(px1, py1, grid[i + 1][j], d1)
            if (px0 < 0.0f)
                px0 = 0.0f;
            if (py0 < 0.0f)
                py0 = 0.0f;
            if (px1 > (float)width - 1.0f)
                px1 = (float)width - 1.0f;
            if (py1 > (float)(height - 1))
                py1 = (float)(height - 1);
            u0 = sub_560E0(texture, px0);
            v0 = sub_56120(texture, py0);
            u1 = sub_560E0(texture, px1);
            v1 = sub_56120(texture, py1);
            putPos(grid[i][j].x, grid[i][j].y, grid[i][j].z);
            putColour(SWAP_COLOUR(c0));
            putUV(u0, v0);
            putPos(grid[i + 1][j].x, grid[i + 1][j].y, grid[i + 1][j].z);
            putColour(SWAP_COLOUR(c1));
            putUV(u1, v1);
        }
        sub_1D380();
    }
    left = dword_7E71C8->x1;
    end = dword_7E71C8->x0;
    up = dword_7E71C8->y1;
    bottom = dword_7E71C8->y0;
    sub_19650(2);
    sub_19D70(2);
    sub_1ED60(3);
    sub_1CD90(2, 0x91, 5, 40, texGetId(1));
    for (i = 0; i < 20; i++) {
        float part = i * 0.052631579f;
        unsigned int colour;
        float angle = part * 3.1415927f - 0.78539819f;
        float cosine = COSINE(angle);
        float sine = SINE(angle);
        float inX, inY, outX, outY;

        colour = ((int)(alpha * SINE(part * 3.1415927f) * 127.0f) & 0xFF) | 0x7F7F7F00;
        inX = cosine * edgeX + x;
        inY = sine * edgeY + y;
        outX = cosine * rx + x;
        outY = sine * down + y;
        if ((float)left > outX)
            left = (int)outX;
        if (outX > (float)end)
            end = (int)outX;
        if ((float)up > outY)
            up = (int)outY;
        if (outY > (float)bottom)
            bottom = (int)outY;
        putPos(inX, inY, depth);
        putColour(SWAP_COLOUR(colour));
        putUV(part, 0.0f);
        putPos(outX, outY, depth);
        putColour(SWAP_COLOUR(colour));
        putUV(part, 1.0f);
    }
    sub_1D380();
    sub_56630();
    left = MAX(left, dword_7E71C8->x0) - dword_7E71C8->x0;
    up = MAX(up, dword_7E71C8->y0) - dword_7E71C8->y0;
    end = (end < dword_7E71C8->x1 ? end : dword_7E71C8->x1) - dword_7E71C8->x0;
    bottom = (bottom < dword_7E71C8->y1 ? bottom : dword_7E71C8->y1) - dword_7E71C8->y0;
    sub_19650(0);
    sub_1ED60(1);
    sub_19D70(8);
    sub_1ED50(texture);
    sub_1F7B0((float)x0, (float)y0, (float)x1, (float)y1, 1.0f, (int)(left * 8.0f), (int)(up * 8.0f), (int)(end * 8.0f), (int)(bottom * 8.0f), 0x7F7F7F7F, 0x7F7F7F7F, 0x7F7F7F7F, 0x7F7F7F7F);
    sub_19D70(14);
    sub_1A0D0(8, dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1 + 1, dword_7E71C8->y1 + 1, 0);
    if (f->unk17C == 2) {
        float flash = (SINE(f->unk180 * 6.2831855f - 1.5707964f) + 1.0f) * 0.5f;
        float flashX0 = x - ratio * 0.5f;
        float flashX1 = ratio * 0.5f + x;
        float flashY0 = y - ((y - dword_7E71C8->y0) * flash) * 1.5f;
        float flashY1 = ((dword_7E71C8->y1 - y) * flash) * 1.5f + y;
        unsigned int colour = ((int)(flash * 127.0f) & 0xFF) | 0x7F7F7F00;

        sub_565D0();
        sub_19650(0);
        sub_19D70(2);
        sub_1CD90(2, 0x91, 0, 6, texGetId(656));
        putPos(flashX0, flashY0, 0.0f);
        putColour(SWAP_COLOUR(colour));
        putUV(0.0f, 0.0f);
        putPos(flashX1, flashY0, 0.0f);
        putColour(SWAP_COLOUR(colour));
        putUV(1.0f, 0.0f);
        putPos(flashX0, y, 0.0f);
        putColour(SWAP_COLOUR(colour));
        putUV(0.0f, 0.5f);
        putPos(flashX1, y, 0.0f);
        putColour(SWAP_COLOUR(colour));
        putUV(1.0f, 0.5f);
        putPos(flashX0, flashY1, 0.0f);
        putColour(SWAP_COLOUR(colour));
        putUV(0.0f, 1.0f);
        putPos(flashX1, flashY1, 0.0f);
        putColour(SWAP_COLOUR(colour));
        putUV(1.0f, 1.0f);
        sub_1D380();
        sub_56630();
    }
}

/* a hit falls on the bubble round him instead; type 26 breaks it at once */
void sub_124D00(ChrFx *f, Damage *hit)
{
    if ((f->flags & 0x200000) && f->unk17C != 2)
        f->unk184 = 1.0f;
    if (f->flags & 0x200000) {
        if (hit->type == 26)
            f->unk188 = 0.0f;
        else
            f->unk188 -= hit->amount;
        hit->amount = 0.0f;
        if (f->unk188 <= 0.0f && (f->flags & 0x200000) && f->unk17C != 2) {
            f->unk17C = 2;
            f->unk180 = 0.0f;
        }
    }
}

static void sub_124D90(ChrFx *f)
{
    float dt = (1.0f / dword_4E8CEC) * dword_4E794C;

    f->unk180 += dt;
    if (f->unk17C == 0 && f->unk180 > 1.0f)
        f->unk17C = 1;
    else if (f->unk17C == 2 && f->unk180 > 1.0f)
        f->flags &= ~0x200000;
    if (f->unk184 - dt * 2.0f < 0.0f)
        f->unk184 = 0.0f;
    else
        f->unk184 = f->unk184 - dt * 2.0f;
}

/* one texture on the whole body */
static void sub_124E20(ChrFx *f)
{
    Prop *prop = f->chr->prop;
    int n = objModelCountTex(prop->obj->model);
    int i;

    f->unk19C += (1.0f / dword_4E8CEC) * dword_4E794C;
    for (i = 0; i < n; i++)
        objSetPartTex(prop->obj, i, texGetId(794));
}

/* darts that go off together: another one adds to the strength */
void sub_124EA0(ChrFx *f, int by)
{
    if (f->flags & 0x8000000) {
        f->unk18C *= 0.8f;
        f->unk194 += 0.6f;
        f->unk198 = by;
    } else {
        f->flags |= 0x8000000;
        f->unk18C = 8.0f;
        f->unk190 = 0.0f;
        f->unk194 = 0.3f;
        f->unk198 = by;
    }
}

/* the darts swell him up until he bursts, or it goes down again when there were too few (unk194 below a half) */
static void sub_124F60(ChrFx *f)
{
    Prop *prop = f->chr->prop;
    int number = prop && prop->player ? prop->player->controller : -1;
    float dt = (1.0f / dword_4E8CEC) * dword_4E794C;
    float size;
    Mtx m;
    int i;

    if (f->unk194 < 0.5f) {
        f->unk194 -= dt * 0.1f;
        if (f->unk190 > f->unk194) {
            f->unk190 = f->unk194;
            if (f->unk194 <= 0.0f) {
                f->unk190 = 0.0f;
                f->flags &= ~0x8000000;
            }
        } else {
            f->unk190 += dt * 0.3f;
            if (f->unk190 > f->unk194)
                f->unk190 = f->unk194;
        }
    } else {
        if (f->unk18C > 0.0f)
            f->unk190 += (1.0f - f->unk190) / f->unk18C * dt;
        f->unk18C -= dt;
    }
    if (number >= 0) {
        float a = f->unk190 * f->unk190;

        a = (sub_153BD0() * a * 0.2f + 0.7f) * a + 0.1f;
        overlayGet(number)->unk1B4 = a;
    }
    size = sub_153BD0() * (f->unk190 * 0.4f) + f->unk190 * 1.8f + 1.0f;
    sub_153600(&m, 1.0f, size, size);
    for (i = 0; i < prop->obj->model->numMatrices; i++)
        sub_153650(prop->obj->mtx + i * 16, &m);
    size = size * 0.33333334f + 0.5f;
    sub_468A0(&prop->sound22C, &prop->pos, 1584, size - 0.25f, 15.0f, size, 1);
    if (f->unk18C <= 0.0f) {
        Damage damage;
        Vec3 at, dir;

        sub_B91F0(&damage);
        at.x = prop->centre.x + prop->pos.x;
        at.y = prop->centre.y + prop->pos.y;
        at.z = prop->centre.z + prop->pos.z;
        dir.x = 0.0f;
        dir.y = 1.0f;
        dir.z = 0.0f;
        sub_45460(prop->sound22C);
        prop->sound22C = -1;
        sub_EFBD0(44, 23, &at, &dir, prop, prop, 0.0f, 1);
        damage.target = prop;
        damage.weapon = 0;
        damage.unk40 = 16;
        if (f->unk198 >= 0)
            damage.weapon = g_chrs[f->unk198].prop;
        sub_BABA0(&damage);
        f->flags &= ~0x8000000;
        if (f->chr->index < g_numPlayers)
            sub_CF4A0(prop);
        else
            prop->flags &= ~1;
    }
}

void sub_1252B0(void) { sub_11F030(); }

/* six flashes that run from the middle of the body over its surface, longer and longer */
static void sub_125B00(ChrFx *f)
{
    if (f->flags & 0x80000) {
        Prop *prop = f->chr->prop;

        if (prop && prop->obj) {
            sub_468A0(&prop->sound22C, &prop->pos, 1374, 1.0f, 20.0f, 1.0f, 0);
            if (prop->room & 0xFFFF) {
                float z = prop->pos.z - dword_7B0CC0->unk27C.z;
                float y = prop->pos.y - dword_7B0CC0->unk27C.y;
                float x = prop->pos.x - dword_7B0CC0->unk27C.x;
                float size = (float)sqrt((float)sqrt((x * x) + (y * y) + (z * z))) * 0.14285715f;
                int *data = prop->chr->fx.unk0D0;
                Vec4 last;
                Vec4 at;
                Mtx m;
                int i, k;

                sub_1534E0(&m, prop->pos.x, prop->pos.y, prop->pos.z, prop->heading * 0.017453292f);
                at.x = 0.0f;
                at.y = 0.0f;
                at.z = 0.0f;
                F32(data, 4) += (1.0f / dword_4E8CEC) * dword_4E7944 * 8.0f;
                if (F32(data, 4) > 1.0f)
                    F32(data, 4) = 1.0f;
                for (k = 0; k < 6; k++) {
                    float started = 0.0f;

                    last.x = ((Mtx *)prop->obj->mtx)[prop->obj->bones->neck].m[3][0];
                    last.y = ((Mtx *)prop->obj->mtx)[prop->obj->bones->neck].m[3][1];
                    last.z = ((Mtx *)prop->obj->mtx)[prop->obj->bones->neck].m[3][2];
                    matTransformPoint(&m, (Vec3 *)&last);
                    last.w = 1.0f;
                    at.x = last.x;
                    at.y = last.y;
                    at.z = last.z;
                    for (i = 0; i < dword_4E6438[data[0]].part[0] * F32(data, 4); i++) {
                        RoomMesh *part;
                        ModelSurface *face;
                        int number = 0;
                        int next = k >= 3 ? i / 2 * 2 + 1 : i / 2 * 2 + 2;

                        part = (RoomMesh *)prop->obj->model + (dword_4E6438[data[0]].part[next] - prop->obj->model->numParts);
                        for (face = part->unk60[0]; face && face->last >= 0; face++)
                            number++;
                        if (number) {
                            face = &part->unk60[0][syncRand() % number];
                            if (face && face->count > 0) {
                                ObjInst *obj = prop->obj;

                                vtxReadPos4(&at.x, obj->model, part, face, syncRand() % face->count);
                                matTransformPoint(&((Mtx *)obj->mtx)[part->matrix], (Vec3 *)&at);
                                matTransformPoint(&m, (Vec3 *)&at);
                            }
                        }
                        if (at.x == at.x && at.y == at.y && at.z == at.z) {
                            if (started != 0.0f) {
                                sub_12B840((Vec3 *)&at, (Vec3 *)&last, (1.0f / dword_4E8CEC) * 3.0f);
                                sub_12B940(0.4f);
                                casingSetScale(size);
                            }
                            last.x = at.x;
                            last.y = at.y;
                            last.z = at.z;
                            started = 1.0f;
                        }
                    }
                }
            }
        }
    }
}

/* sets him on fire: three emitters on the body */
void sub_1252C0(ChrFx *f, float amount, Prop *by)
{
    Vec3 dir = { 0.0f, 1.0f, 0.0f };
    int what = 3;
    float rate = 1.0f;
    Chr *chr = f->chr;
    Prop *prop = chr->prop;

    if ((((U8(prop, 0x9C) & 2) && !sub_350E70(chr, 2)) || byte_7DE456 == 12 || dword_79094C == 101)
        && !(f->flags & 4) && sub_35C4E0(chr->index, amount, by)) {
        f->unk0B4 = 2.0f;
        f->unk0B8 = by;
        f->flags |= 4;
        if (byte_7DE456 == 12) {
            int old = dword_7A2BC8;

            what = 192;
            dword_7A2BC8 |= 1 << chr->index;
            sub_9E720(prop, sub_BC140);
            S32(chr, 0xA58) = dword_4D1E38[1].colour;
            if (chr->index >= g_numPlayers && !sub_174E0(chr, 0x401)) {
                sub_17570(chr, 0x2000);
                sub_5F460(prop, 54, 0.33f, 1.0f);
            }
            dword_7A36C0 = 0.0f;
            if (!dword_7A2BC8)
                dword_7A2BC8 = old;
        }
        sub_11D8A0(f);
        if (prop->player)
            rate = 0.1f;
        if (dword_79094C == 101) {
            sub_378530((int *)&f->emitters[0], 16, &prop->pos, &dir, 0, 0x12000000, dword_73ED08, rate * 3.0f, 0.0f, 0.0f, prop);
            sub_378530((int *)&f->emitters[1], 4, &prop->pos, &dir, 0, 0x10000000, dword_73ED08, rate * 6.0f, 0.0f, 0.0f, prop);
            sub_378530((int *)&f->emitters[2], what, &prop->pos, &dir, 0, 0x10000000, dword_73ED08, rate * 6.0f, 0.0f, 0.0f, prop);
        } else {
            if (byte_7DE456 != 12) {
                sub_378530((int *)&f->emitters[0], 16, &prop->pos, &dir, 0, 0x12020000, dword_73ED08, rate * 3.0f, 0.3f, 0.3f, prop);
                sub_378530((int *)&f->emitters[1], 4, &prop->pos, &dir, 0, 0x10020000, dword_73ED08, rate * 6.0f, 0.25f, 0.25f, prop);
            } else {
                emitterHandleInit(&f->emitters[0]);
                emitterHandleInit(&f->emitters[1]);
            }
            sub_378530((int *)&f->emitters[2], what, &prop->pos, &dir, 0, 0x10020000, dword_73ED08, rate * 6.0f, 0.3f, 0.3f, prop);
        }
    }
}

/* sub_174E0, here inlined */
static __forceinline int hasFlags(Chr *chr, __int64 mask)
{
    __int64 flags = byte_7DE455 == 10 ? chr->flags10 : chr->flags18;

    return (flags & mask) != 0;
}

/* as sub_1252C0 on this computer when another one has set him on fire */
void sub_1255E0(ChrFx *f, Prop *by)
{
    Vec3 dir = { 0.0f, 1.0f, 0.0f };
    int what = 3;
    float rate = 1.0f;
    Chr *chr = f->chr;
    Prop *prop = chr->prop;

    if (((U8(prop, 0x9C) & 2) && !sub_350E70(chr, 2)) || byte_7DE456 == 12) {
        f->unk0B4 = 2.0f;
        f->unk0B8 = by;
        f->flags |= 4;
        if (byte_7DE456 == 12) {
            int old = dword_7A2BC8;

            what = 192;
            dword_7A2BC8 |= 1 << chr->index;
            sub_9E720(prop, sub_BC140);
            S32(chr, 0xA58) = dword_4D1E38[1].colour;
            if (chr->index >= g_numPlayers && !hasFlags(chr, 0x401)) {
                sub_17570(chr, 0x2000);
                sub_5F460(prop, 54, 0.33f, 1.0f);
            }
            dword_7A36C0 = 0.0f;
            if (!dword_7A2BC8)
                dword_7A2BC8 = old;
        }
        if (prop->player)
            rate = 0.1f;
        if (byte_7DE456 != 12) {
            if (!emitterValid(f->emitters[0]) && !emitterValid(f->emitters[1])) {
                sub_378530((int *)&f->emitters[0], 16, &prop->pos, &dir, 0, 0x12020000, dword_73ED08, rate * 3.0f, 0.3f, 0.3f, prop);
                sub_378530((int *)&f->emitters[1], 4, &prop->pos, &dir, 0, 0x10020000, dword_73ED08, rate * 6.0f, 0.25f, 0.25f, prop);
            }
        } else {
            emitterHandleInit(&f->emitters[0]);
            emitterHandleInit(&f->emitters[1]);
        }
        if (!emitterValid(f->emitters[2]) && !emitterValid(f->emitters[3]))
            sub_378530((int *)&f->emitters[2], what, &prop->pos, &dir, 0, 0x10020000, dword_73ED08, rate * 6.0f, 0.3f, 0.3f, prop);
    }
}

/* where the next flame of an emitter begins: a point of the surface of its owner, a little towards the player */
void sub_125890(Emitter *e, Vec3 *out)
{
    Prop *prop = e->owner;

    out->x = 0.0f;
    out->y = 0.0f;
    out->z = 0.0f;
    if (prop) {
        if (S32(prop, 0x20) == 0x1000) {
            float t = (F32(prop->data, 0x10) - F32(prop->data, 0x18)) / F32(prop->data, 0x1C);

            if (t >= 0.0f)
                e->unk74 = 1.0f - t;
        }
        if (prop->obj && !(prop->flags & 0x80000000)) {
            int found = 0, tries = 0;
            RoomMesh *first = (RoomMesh *)prop->obj->model - prop->obj->model->numParts;
            Mtx m;

            sub_A14B0(&m, prop, 1, 0);
            out->x = prop->centre.x + prop->pos.x;
            out->y = prop->centre.y + prop->pos.y;
            out->z = prop->centre.z + prop->pos.z;
            while (!found && tries < 10) {
                int number = 0;
                int half = prop->obj->model->numParts / 2;
                RoomMesh *part = &first[syncRand() % MAX(half, 1)];
                ModelSurface *face;

                if (!part->type) {
                    for (face = part->unk60[0]; face && face->last >= 0; face++)
                        number++;
                    if (number) {
                        Vec4 at;

                        at.w = 0.0f;
                        at.x = 0.0f;
                        at.y = 0.0f;
                        at.z = 0.0f;
                        face = &part->unk60[0][syncRand() % number];
                        if (face && face->count > 0) {
                            ObjInst *obj = prop->obj;

                            vtxReadPos4(&at.x, obj->model, part, face, syncRand() % face->count);
                            matTransformPoint(&((Mtx *)obj->mtx)[part->matrix], (Vec3 *)&at);
                            matTransformPoint(&m, (Vec3 *)&at);
                            found = 1;
                        }
                        out->x = at.x;
                        out->y = at.y;
                        out->z = at.z;
                        out->x += dword_7B0CC0->unk334.x * 0.1f;
                        out->y += dword_7B0CC0->unk334.y * 0.1f;
                        out->z += dword_7B0CC0->unk334.z * 0.1f;
                    }
                }
                tries++;
            }
        }
    }
}

/* the kinds of unk054, one at a time */
static void sub_125FE0(ChrFx *f)
{
    if (!(f->flags & 1))
        return;
    f->unk05C += (1.0f / dword_4E8CEC) * dword_4E794C;
    switch (f->unk054) {
    case 3:
        sub_120AB0(f);
        break;
    case 4:
        break;
    case 5:
        sub_120660(f);
        break;
    case 6:
        f->unk05C += (1.0f / dword_4E8CEC) * dword_4E7944 * 0.5f;
        if (f->unk05C >= 1.0f)
            f->flags &= ~1;
        break;
    case 7:
        sub_120C10(f);
        break;
    case 8:
        if (f->unk05C >= 1.0f) {
            f->flags &= ~1;
        } else {
            sub_11D4D0(f, 3, 8);
            sub_347D70(1, f->unk05C, f->chr->prop);
        }
        break;
    }
}

/* each tick for each character */
void sub_1260C0(ChrFx *f)
{
    if (dword_4E7944 > 0) {
        f->flags &= ~0x40;
        chrFxMoveEmitters(f);
        sub_11D570(f);
        sub_125B00(f);
        sub_11FEC0(f);
        sub_11E920(f);
        sub_11EE50(f);
        if (f->flags & 0x8000)
            sub_120660(f);
    }
    sub_11FD20(f);
    sub_11F7E0(f);
    if (f->flags & 8) {
        f->unk078 += (1.0f / dword_4E8CEC) * dword_4E794C;
        if (!f->unk074)
            sub_120110(f);
    }
    sub_120270(f);
    sub_125FE0(f);
    if (f->flags & 0x100000)
        sub_1232D0(f);
    if (f->flags & 0x200000)
        sub_124D90(f);
    if (f->flags & 0x2000)
        sub_120C50(f);
    if (f->flags & 0x400)
        sub_11FB00(f);
    if (f->flags & 0x800) {
        f->unk0B0 -= (1.0f / dword_4E8CEC) * dword_4E794C;
        if (f->unk0B0 <= 0.0f) {
            f->flags &= ~0x800;
            f->unk0B0 = 0.0f;
        }
    }
    if (f->flags & 0x1000)
        sub_11FBE0(f);
    if (f->flags & 0x40000)
        sub_121D00(f);
    if (f->flags & 0x2000000)
        sub_124E20(f);
    if (f->flags & 0x8000000)
        sub_124F60(f);
}

/* a flame thrower reaches him */
void sub_126280(ChrFx *f, Prop *by)
{
    if (byte_7DE456 == 12) {
        sub_1252C0(f, 1.0f, by);
    } else {
        float dt = (1.0f / dword_4E8CEC) * dword_4E794C;
        Damage damage;

        sub_B91F0(&damage);
        damage.target = f->chr->prop;
        damage.weapon = by;
        damage.attacker = by;
        damage.unk14 = 21;
        damage.type = 21;
        damage.amount = dt * 0.17f;
        sub_BB6C0(&damage);
    }
}

/* while he fades: only his shade, stronger as he goes */
static void sub_126320(ChrFx *f)
{
    int kind = 1;

    if (f->fadeState == 1) {
        float alpha = 1.0f;

        if (f->fadeTime < 0.3f) {
            alpha = 1.0f - (f->fadeTime * 3.3333333f) * 0.9f;
            kind = 2;
        } else if (f->unk034 > 0.0f && f->unk038 > 0.0f) {
            kind = 2;
            alpha = 1.0f;
        }
        sub_123350(kind, alpha, f->chr->prop);
    }
}

/* what a character has on it is drawn over the picture */
static void sub_1263A0(ChrFx *f)
{
    int filter = sub_19D70(1);
    int blend = sub_19650(2);
    Prop *prop = f->chr->prop;

    if ((f->flags & 0x40000)
        && (!sub_64D10() || (dword_7B0C7C && dword_7B0C7C->unk14F8 == 15) || !f->chr->def || !(S32(f->chr->def, 0x58) & 0x40000)
            || sub_59D70(f->chr->prop, 587))) {
        if (!(prop->flags & 0x800000))
            sub_121F50(f, 3);
    } else if (!(f->flags & 0x40000) && dword_7B0C7C && dword_7B0C7C->unk14F8 == 15) {
        if (!(prop->flags & 0x800000))
            sub_122F10(f);
        sub_8E970(prop->obj);
    }
    if ((f->flags & 1) && f->unk054 == 6 && !(prop->flags & 0x800000))
        sub_121430(f);
    if ((f->flags & 0x800) && dword_7B0C7C && f->chr->prop != dword_7B0C7C->prop && !(prop->flags & 0x800000)) {
        if (f->flags & 0x6000) {
            sub_123350(0, 1.0f, f->chr->prop);
        } else {
            if (f->chr->gun[0].prop)
                sub_123350(0, 1.0f, f->chr->gun[0].prop);
            if (f->chr->gun[1].prop)
                sub_123350(0, 1.0f, f->chr->gun[1].prop);
        }
    } else if ((f->flags & 0x2000) && dword_7B0C7C && f->chr->prop != dword_7B0C7C->prop && !(prop->flags & 0x800000)) {
        sub_123350(3, 1.0f, f->chr->prop);
    }
    if (!(prop->flags & 0x800000)) {
        if (f->flags & 0x80000)
            sub_11DA00(f);
        if (f->flags & 0x200000)
            sub_123670(f);
    }
    sub_19D70(filter);
    sub_19650(blend);
}

/* for each character in a room that is drawn */
void sub_126560(void)
{
    int i;

    for (i = 0; i < dword_74C37C; i++) {
        Chr *chr = dword_7A3580[i];

        if (chr && chr->prop && (chr->prop->room & 0xFFFF) && !(chr->prop->flags & 0x80000000) && (chr->prop->flags & 1))
            sub_1263A0(&chr->fx);
    }
}

/* before a character is drawn: the glow on it and what it holds, or its shade. With bit 25 of the room he is left out (guess) */
void sub_1265B0(ChrFx *f, int pass)
{
    Chr *chr = f->chr;
    Prop *prop = chr->prop;

    if (f->flags & 2) {
        Prop *props[4] = { chr->prop, chr->gun[0].prop, chr->gun[1].prop, chr->unk080 };
        int a, c, i;

        if (f->glowMask & (1 << dword_7B0CC0->num)) {
            a = 15;
            c = (int)((1.0f - f->glow) * 127.0f);
        } else {
            a = -1;
            c = 0;
        }
        for (i = 0; i < 4; i++)
            if (props[i])
                objSetTint(props[i]->obj, a, -1, 4, c);
    } else if ((f->flags & 1) && f->unk054 == 6) {
        Prop *prop = f->chr->prop;
        int x0, y0, x1, y1;

        if (sub_A4D70(prop, &x0, &y0, &x1, &y1, 0, 1))
            sub_1A010(x0, (int)((y0 - y1) * f->unk05C) + y1, x1, y1);
    } else if ((f->flags & 0x100000) && !pass) {
        if (prop->room & 0x4000000)
            sub_123350(f->unk16C, f->unk174, prop);
        else
            prop->room |= 0x2000000;
    } else if (!((f->flags & 0x800000) && pass == 1 && !dword_7B0C7C) && (f->flags & 0x10) && !pass) {
        if (prop->room & 0x4000000)
            sub_126320(f);
        else
            prop->room |= 0x2000000;
    }
}

/* he appears (guess): the effects of the old life are gone, a new one by the kind of game and place */
void sub_126740(ChrFx *f)
{
    int kind = 3;
    Chr *chr = f->chr;

    sub_121AC0(f);
    f->flags &= 0x106000;
    f->unk0B4 = 0.0f;
    f->unk0B8 = 0;
    f->unk008[0] = 0;
    f->unk010 = 0.0f;
    f->unk014 = 0.0f;
    f->unk008[1] = -1;
    if (sub_2BE750() && f->chr->def->sound > -1)
        sub_21B20(f->chr->def->sound, (int)(dword_4E8CEC * f->chr->def->soundDelay), byte_7DE455 == 10 || (g_gameFlags & 0x40) ? 50.0f : 20.0f,
                  RANDOM() * 0.1f + 0.95f, 1.5f, &f->chr->prop->pos);
    if (byte_7DE455 == 10)
        kind = sub_D6870(f->chr);
    if (kind == 5) {
        sub_120600(f, 1, 1.3f);
        f->chr->prop->flags &= ~1;
        f->flags |= 1;
        f->unk054 = 5;
        f->unk05C = 0.0f;
    } else if (kind == 6 || kind == 8) {
        f->flags |= 1;
        f->unk054 = kind;
        f->unk05C = 0.0f;
    } else if (kind == 7) {
        Vec3 dir = { 0.0f, 0.0f, 0.0f };
        int surface;

        f->flags |= 1;
        f->unk054 = 7;
        f->chr->prop->flags |= 1;
        sub_5F460(f->chr->prop, 513, 0.0f, 1.0f);
        surface = sub_9C590(g_pathNodes[f->chr->node].index);
        if (surface < 3 || surface == 13 || surface == 14 || surface == 16)
            sub_111AE0(0, &unk_73E8C8, 0, &f->chr->prop->pos, &dir);
        else
            sub_111AE0(0, &unk_73EB78, 0, &f->chr->prop->pos, &dir);
    } else if (kind != -1) {
        f->flags |= 1;
        f->unk054 = kind;
        f->unk05C = 0.0f;
        sub_1208A0(f);
        chrGlowStop(f, 1.0f);
    }
    sub_F8870(f->chr->index);
    if ((sub_1CD040() & dword_790954 & dword_790958 & 0x100) && (dword_79094C != 101 || frontVars.kind == 5))
        chrFadeIn(f, 0.0f, 0.1f);
    if (chr->flags28 & 0x10000000)
        sub_1252C0(f, 1.0f, 0);
}
