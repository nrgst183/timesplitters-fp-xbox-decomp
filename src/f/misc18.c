#include <string.h>
#include <math.h>
/* game object; only the fields used here */
#include "weapons.h"
#include "actors.h"
#include "sound.h"
#include "effects.h"
#include "model.h"
#include "rooms.h"
#include "game.h"
#include "spawn.h"
#include "system.h"
#include "hits.h"
#include "chrcalls.h"

typedef struct ObjData {
    char  pad00[0x34];
    int   mode;             /* 0x34 */
    char  pad38[0x40];
    Emitter *unk78, *unk7C, *unk80;
    char  pad84[0x90];
    int   triggered;        /* 0x114 */
} ObjData;


extern int   dword_74CF68;
extern char **dword_74CF6C;

/* what comes out of a hole that a shot made: steam, water and the like (guess), 40 bytes */
typedef struct Jet {
    int   kind;                 /* 0x00 0 to 3; 0 and 1 are heard and hurt */
    int   sound;                /* 0x04 handle, -1 = none */
    Vec3  pos;                  /* 0x08 */
    Vec3  dir;                  /* 0x14 */
    Emitter *emitters[2];       /* 0x20 */
} Jet;
typedef struct Jets {           /* 404 bytes, cleared by sub_188870 */
    Jet   jets[10];
    int   next;                 /* 0x190 the one used next, the oldest */
} Jets;
extern Jets *dword_7A156C;
#define MIN(a, b) ((a) > (b) ? (b) : (a))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

extern float flt_74C738[96];

void  sub_22040(int *count, char ***words);
void  sub_3C330(void);
void sub_3C2D0(void);

/* noise: a number between -1 and 1 that belongs to an integer, smoothed with its neighbours */
static __inline float noiseAt(int n)
{
    float value;
    n = (n << 13) ^ n;
    value = (1 - ((n * (n * n * 15731 + 789221) + 1376312589) & 0x7FFFFFFF)) * (1.0f / 1073741824.0f);
    return value;
}

static float sub_187AA0(int n)
{
    return noiseAt(n) * 0.5f + (noiseAt(n - 1) + noiseAt(n + 1)) * 0.25f;
}

/* the same between the integers, by a cubic curve */
float sub_187B70(float x)
{
    int n = (int)x;
    float a, b, c, p, q;

    x -= n;
    a = sub_187AA0(n - 1);
    b = sub_187AA0(n);
    c = sub_187AA0(n + 1);
    q = a - b;
    p = sub_187AA0(n + 2) - c - q;
    return p * (float)pow(x, 3.0) + (q - p) * (float)pow(x, 2.0) + (c - a) * x + b;
}

/* several octaves of it, 0 to 2; the strength of each is `fall` times that of the one before */
float sub_187C30(float x, float fall, int octaves)
{
    float total = 0.0f, sum = 0.0f;
    int i;

    for (i = 0; i < octaves; i++) {
        float strength = (float)pow(fall, i);
        total += (sub_187B70((float)pow(2.0, i) * x) + 1.0f) * strength;
        sum += strength;
    }
    return (1.0f / sum) * total;
}

void sub_187CE0(void)
{
    int i;
    float x = 0.0f;

    for (i = 95; i >= 0; i--) {
        flt_74C738[i] = sub_187C30(x * 48.0f, 0.5f, 1);
        x += 1.0f / 95.0f;
    }
}

void sub_187D40(void) { sub_187CE0(); }

/* the curve made above at a point between 0 and 1 */
float sub_187D50(float x)
{
    int lo, hi;

    x = MAX(0.0f, MIN(x, 1.0f)) * 95.0f;
    hi = ceil(x);
    lo = floor(x);
    x -= lo;
    return (1.0f - x) * flt_74C738[lo] + x * flt_74C738[hi];
}

int sub_187DF0(int type)
{
    switch (type) {
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 32:
    case 33:
    case 40:
        return 1;
    }
    return 0;
}

extern EmitterDef unk_74C9C0, unk_74CA90, unk_74CB60, unk_74CC2C;
extern ParticleDef unk_74C8B8[2], unk_74CCF8, unk_74CD80;

/* take the emitter of an object as a particle definition of its own, without place and speed (guess) */
static void sub_187E50(int index, ParticleDef *particle, Prop *prop, EmitterDef *look)
{
    Emitter *emitter = index < prop->numEmitters ? prop->emitters[index] : dword_7AD288;

    *particle = *emitter->def;
    *look = *(EmitterDef *)particle->id;
    particle->pos.x = 0.0f;
    particle->pos.y = 0.0f;
    particle->pos.z = 0.0f;
    particle->rot.x = 0.0f;
    particle->rot.y = 0.0f;
    particle->rot.z = 0.0f;
    particle->id = (int)look;
    look->unk10 = prop->obj->model->partTex[materialGetTexAt(look->unk10, prop->obj->model->materials, prop->obj->model->partTex)].a;
    particle->unk3C = 20.0f;
    particle->unk40 = 0.0f;
    particle->duration = 0.0f;
    particle->unk38 = 0.0f;
    particle->unk48 = 0.0f;
}

/* what an explosion throws up; level 9 takes two of its room's emitters */
void sub_187F10(void)
{
    if (dword_79094C == 9) {
        Prop *prop = bgGetRoomObj(3);

        sub_187E50(6, &unk_74C8B8[0], prop, &unk_74CB60);
        sub_187E50(7, &unk_74C8B8[1], prop, &unk_74CC2C);
    } else {
        emitterDefInit(&unk_74CB60, 0, 1, 1, 0.75f, 0x329, 0, 1.0f);
        sub_111680(0x70707F00, 0x7F7F7F00, 0xF0F0000, 1.0f, 0.0f, 0.0f, 0.5f);
        sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
        sub_111920(0.001f, 0.75f, -4.0f, 0.0f);
        sub_1117F0(0.0f, 0.0f, 2.0f, 0.1f, 1.0f, 3.0f);
        sub_111960(20.0f);
        particleDefInit(&unk_74C8B8[0], (int)&unk_74CB60, 0, 0x200000, 5.0f, 0.0f, 0.01f);
        sub_111510(20.0f, 0.0f, 30.0f, 0.0f);
    }

    emitterDefInit(&unk_74CA90, 0, 0, 3, 0.47f, 0x352, 0, 1.0f);
    sub_111680(0xF0F0F4F, 0xF0F0F0F, 0, 0.3f, 0.0f, 0.0f, 0.4f);
    sub_111860(0.0f, 6.2831855f, 0.0f, 0.0f);
    sub_111920(0.2f, 0.5f, 6.0f, 0.0f);
    sub_1117F0(0.0875f, 0.0f, 0.525f, 0.0f, 1.0f, 0.525f);
    particleDefInit(&unk_74CCF8, (int)&unk_74CA90, 0, 1, 0.75f, 0.625f, 0.7f);
    sub_111510(20.0f, 0.0f, 30.0f, 0.0f);
    sub_1114D0(0.0f, 0.0f);

    emitterDefInit(&unk_74C9C0, 0, 1, 1, 0.7f, 0x331, 0, 1.0f);
    sub_111680(0x5F4A3F00, 0x5F4A3F00, 0x1E0F0A00, 0.9f, 0.0f, 0.1f, 0.1f);
    sub_1117F0(0.02f, 0.0f, 0.0f, 0.0f, 1.0f, 0.5f);
    sub_111860(180.0f, 360.0f, 0.0f, 2.0f);
    sub_111920(0.4f, 0.0f, 1.0f, 0.0f);
    sub_111960(2.0f);
    particleDefInit(&unk_74CD80, (int)&unk_74C9C0, 0, 1, 2.0f, 0.3f, 0.1f);
    sub_111510(20.0f, 0.0f, 30.0f, 0.6f);
    sub_1114F0(0.0f, 0.0f);
}

static __inline void vecSet(Vec3 *v, float x, float y, float z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}

#define DOT(a, b) (((a).x * (b).x) + ((a).y * (b).y) + ((a).z * (b).z))

static __inline void vecCopy(Vec3 *out, Vec3 *v)
{
    out->x = v->x;
    out->y = v->y;
    out->z = v->z;
}

/* a tick of the jets: they get weaker, are heard, and hurt the characters in front of them */
void sub_1881E0(void)
{
    Jet *jets = dword_7A156C->jets;
    int i, k, n;

    for (i = 0; i < 10; i++) {
        for (k = 0; k < 2; k++) {
            float done, left;
            if (!emitterValid(jets[i].emitters[k]))
                continue;
            done = emitterProgress(jets[i].emitters[k]);
            done = done > 0.99f ? 0.99f : done < 0.0f ? 0.0f : done > 0.99f ? 0.99f : done;
            left = 1.0f - done;
            sub_10EB10(jets[i].emitters[k], left, left);
            if (left <= 0.01f) {
                emitterRelease(jets[i].emitters[k]);
                if (jets[i].sound >= 0) {
                    sub_45460(jets[i].sound);
                    jets[i].sound = -1;
                }
            } else if ((jets[i].kind == 0 || jets[i].kind == 1) && k <= 0) {
                sub_468A0(&jets[i].sound, &jets[i].pos, jets[i].kind ? 81 : 3067, left, 20.0f, 1.0f, 0);
                if (dword_79094C != 52) {
                    for (n = 0; n < dword_74C37C; n++) {
                        Chr *chr = dword_7A3580[n];
                        Prop *prop = chr->prop;
                        Vec3 way;
                        float height, along, up, lift;
                        vecCopy(&way, &prop->pos);
                        way.x -= jets[i].pos.x;
                        way.y -= jets[i].pos.y;
                        way.z -= jets[i].pos.z;
                        height = chr->neckHeight - prop->pos.y;
                        along = DOT(jets[i].dir, way);
                        up = along * jets[i].dir.y + jets[i].pos.y - prop->pos.y;
                        lift = MIN(up, height) < 0.0f ? 0.0f : MIN(up, height);
                        way.y = lift + way.y;
                        along = DOT(jets[i].dir, way);
                        if (along > 0.0f && along < left * 4.0f && along / (float)sqrt(way.x * way.x + way.y * way.y + way.z * way.z) > 0.8f) {
                            if (jets[i].kind) {
                                if (!sub_D6DD0(chr->type48)) {
                                    Damage hit;
                                    Vec3 back;
                                    back.x = 0.0f - jets[i].dir.x;
                                    back.y = 0.0f - jets[i].dir.y;
                                    back.z = 0.0f - jets[i].dir.z;
                                    sub_B91F0(&hit);
                                    hit.amount = 0.05f;
                                    hit.target = chr->prop;
                                    hit.attacker = 0;
                                    hit.type = hit.unk14 = left > 0.9f ? 23 : 22;
                                    hit.position = &jets[i].pos;
                                    hit.direction = &jets[i].dir;
                                    hit.unk2C = &back;
                                    sub_BB6C0(&hit);
                                }
                            } else
                                sub_126260(&chr->fx, 0);
                        }
                    }
                }
            }
        }
    }
}

/* a new jet, in place of the oldest */
void sub_188560(int kind, Vec3 *pos, Vec3 *dir)
{
    Jets *jets = dword_7A156C;
    int i;

    jets->jets[jets->next].kind = kind;
    jets->jets[jets->next].pos.x = pos->x;
    jets->jets[jets->next].pos.y = pos->y;
    jets->jets[jets->next].pos.z = pos->z;
    jets->jets[jets->next].dir.x = dir->x;
    jets->jets[jets->next].dir.y = dir->y;
    jets->jets[jets->next].dir.z = dir->z;
    if (jets->jets[jets->next].sound >= 0) {
        sub_45460(jets->jets[jets->next].sound);
        jets->jets[jets->next].sound = -1;
    }
    for (i = 0; i < 2; i++)
        if (emitterValid(jets->jets[jets->next].emitters[i]))
            emitterRelease(jets->jets[jets->next].emitters[i]);
    switch (kind) {
    case 0: {
        SoundRequest request;
        sub_45390(&request);
        request.range = 30.0f;
        request.hasPos = 1;
        request.id = 1606;
        vecSet(&request.pos, pos->x, pos->y, pos->z);
        sub_45820(&request);
        sub_378530((int *)&jets->jets[jets->next].emitters[0], 32, pos, dir, 0, 1, 0, 1.0f, 1.0f, 1.0f, 0);
        emitterSetLength(jets->jets[jets->next].emitters[0], 5.0f);
        break;
    }
    case 1:
        for (i = 0; i < (dword_79094C == 9) + 1; i++) {
            sub_111AE0(&jets->jets[jets->next].emitters[i], &unk_74C8B8[i], 0x1000, pos, dir);
            sub_10EB50(jets->jets[jets->next].emitters[i], 4.0f);
        }
        break;
    case 2:
        sub_111AE0(&jets->jets[jets->next].emitters[0], &unk_74CD80, 0x1000, pos, dir);
        break;
    case 3:
        sub_111AE0(&jets->jets[jets->next].emitters[0], &unk_74CCF8, 0x1000, pos, dir);
        break;
    }
    jets->next = (jets->next + 1) % 10;
}

void sub_1887F0(Damage *hit)
{
    Vec3 *a;
    Vec3 *b;

    if (dword_7A156C) {
        a = hit->position;
        if (a) {
            b = hit->unk2C;
            if (b && sub_187DF0(hit->unk24))
                sub_188560(hit->target->state, a, b);
        }
    }
}

void sub_188840(int owner, Prop *prop)
{
    prop->flags |= 0x10;
    sub_9E720(prop, sub_1887F0);
    prop->state = owner;
}

/* forget the ten entries of the level (guess) */
void sub_188870(void)
{
    int i;

    memset(dword_7A156C, 0, sizeof(*dword_7A156C));
    for (i = 0; i < 10; i++)
        dword_7A156C->jets[i].sound = -1;
    sub_187F10();
}

void sub_188900(void)
{
    dword_7A156C = memAllocAligned(32, sizeof(*dword_7A156C), 1);
    sub_188870();
}

int sub_188920(Prop *obj)
{
    if (obj) {
        int mode = ((ObjData *)obj->data)->mode;
        if (mode == 2 || mode == 5 || mode == 7 || mode == 3)
            return 1;
    }
    return 0;
}

void sub_188950(Prop *obj)
{
    ObjData *data = obj->data;

    data->mode = 4;
    emitterRelease(data->unk78);
    emitterRelease(data->unk7C);
    emitterRelease(data->unk80);
}

/* event 9: a player aims at it */
void sub_188990(AimTarget *aim)
{
    sub_CF5A0(aim, sub_A5A60(aim->prop), 300.0f, 300.0f, 1);
}

void sub_18A950(void)
{
    sub_45590(1220);
    sub_45590(1224);
    sub_45590(1222);
    sub_45590(1223);
    sub_45590(1221);
    sub_45590(3323);
}

extern EmitterDef unk_74CE08;
extern ParticleDef unk_74CED8;

/* the fire of a vehicle; level 14 has a larger one */
void sub_18A990(void)
{
    if (dword_79094C == 14) {
        emitterDefInit(&unk_74CE08, 0, 1, 1, 0.3f, 0x329, 0, 1.0f);
        sub_111680(0xFFFFFFFF, 0x202020FF, 0, 1.0f, 0.0f, 0.0f, 0.3f);
        sub_1117D0(0x37256000, 0.2f);
        sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
        sub_111920(1.4f, 0.75f, -0.4f, 0.0f);
        sub_1117F0(0.25f, 0.05f, 0.5f, 0.1f, 1.0f, 3.0f);
        sub_111960(10.0f);
        particleDefInit(&unk_74CED8, (int)&unk_74CE08, 0, 0, 3.0f, 0.0f, 0.1f);
        sub_111510(5.0f, 0.0f, 50.0f, 0.0f);
    } else {
        emitterDefInit(&unk_74CE08, 0, 1, 1, 0.1f, 0x329, 0, 1.0f);
        sub_111680(0xFFFFFFFF, 0x202020FF, 0, 1.0f, 0.0f, 0.0f, 0.3f);
        sub_1117D0(0x37256000, 0.2f);
        sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
        sub_111920(0.0f, 0.75f, -0.4f, 0.0f);
        sub_1117F0(0.25f, 0.05f, 0.3f, 0.1f, 1.0f, 0.4f);
        sub_111960(10.0f);
        particleDefInit(&unk_74CED8, (int)&unk_74CE08, 0, 0, 6.0f, 0.0f, 0.1f);
        sub_111510(5.0f, 0.0f, 375.0f, 0.0f);
    }
    sub_1114F0(5.0f, 0.0f);
}

/* the fire of a burning vehicle */
void sub_18AB60(void)
{
    emitterDefInit(&unk_74CE08, 0, 0, 1, 0.5f, 0x329, 0, 1.0f);
    sub_111680(0xFFA01000, 0x202020FF, 0x101010FF, 1.0f, 0.0f, 0.0f, 0.4f);
    sub_1117D0(127, 0.3f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(1.4f, 0.75f, -0.4f, 0.0f);
    sub_1117F0(0.25f, 0.05f, 0.9f, 0.1f, 1.0f, 3.0f);
    sub_111960(100.0f);
    particleDefInit(&unk_74CED8, (int)&unk_74CE08, 0, 0, 6.0f, 0.0f, 0.1f);
    sub_111510(5.0f, 0.0f, 150.0f, 0.0f);
    sub_1114F0(5.0f, 0.0f);
}

void sub_18AC60(int id)
{
    Prop *obj = propFindByName(id);
    if (obj)
        ((ObjData *)obj->data)->triggered = 1;
}

void sub_18AC80(int id)
{
    Prop *objs[4];
    int i;
    int n = propGroupList(id, objs, 4);

    for (i = 0; i < n; i++) {
        ObjData *data = objs[i]->data;
        data->triggered = 1;
        data->mode = 2;
    }
}

__declspec(noreturn) void main(int argc, char **argv)
{
    sub_22040(&argc, &argv);
    dword_74CF68 = argc;
    dword_74CF6C = argv;
    sub_3C330();
    sub_3C2D0();
}
