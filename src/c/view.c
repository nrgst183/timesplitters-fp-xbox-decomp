#include <math.h>
#include <string.h>
#include "actors.h"
#include "cpu.h"
#include "draw.h"
#include "game.h"
#include "level.h"
#include "maths.h"
#include "modes.h"
#include "physics.h"
#include "random.h"
#include "rooms.h"
#include "sound.h"
#include "system.h"
#include "texture.h"
#include "weapons.h"
#include "screen.h"
#include "scenes.h"
#include "curves.h"
#include "chrcalls.h"
#include "panels.h"
#include "menu.h"
#include "net.h"
#include "nearby.h"
#include "propcalls.h"
#include "rules.h"
#include "matchvars.h"
#include "animcalls.h"
#include "drawcalls.h"
#include "gamecalls.h"
#include "menucalls.h"
#include "worldcalls.h"
#include "floorway.h"
#include "viewplace.h"

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define DEG 0.017453292f

#define V_OLD(v)    FIELD(CameraDef *, v, 0x270)    /* the camera before this one */

/* how the camera moves, by kind: what sub_CB060 copies */
typedef struct ViewMove { float unk00, unk04, unk08, unk0C, unk10, unk14, unk18, unk1C; } ViewMove;
extern ViewMove dword_4DD420[5];

static Vec3 dword_7330A0;
extern Vec3 dword_7B0CD0;
static float dword_7330AC, dword_7330B0, dword_7330B4, dword_7330BC, dword_7330B8, dword_7330C8, dword_7330CC;
extern float dword_7330D0, dword_7B0CDC;            /* 7B0CDC lies among the variables that are not static */
static Prop *dword_7330C0;
extern int dword_7B0CEC;
extern CameraDef dword_4DCB10[];

Prop *sub_A2C60(Prop *p, int kind);
int sub_23EF10(void);
void sub_CA040(void);
void sub_11D2C0(PlayerView *v);

extern int dword_7330C4;
static int dword_733090;                            /* 1: the extra view shows noise */
extern int dword_6B988C;                            /* set: characters start anywhere (guess) */
extern int dword_7DE4A0;

/* three angles, in degrees, that turn while a view shakes; floats of their own and no vector: with a Vec3 the first two change registers in sub_C79C0 */
static float dword_4DD350 = 75.0f, dword_4DD354 = 18.0f, dword_4DD358 = 170.0f;

#define ANGLE_INDEX(a) ((int)((a) * 325.9493f + 0.5f))
#define SIN_TABLE(i) dword_7A38A0[(i) & 2047]
#define COS_TABLE(i) dword_7A38A0[((i) + 512) & 2047]

/* the functions of an angle with floats, word for word what sinf, cosf, asinf and atan2f are in the C++ math.h of this XDK, which C does not get. A guess that rests on the order of the code: the casts of the arguments leave no
   instruction, but with the plain (float)sin(x) 28 instructions more of sub_CA040 stand in another order (0xCA3F0 to 0xCA4AD).
   The eight matching functions of this file with an angle function or a root match with such macros, too */
#define SINF(x) ((float)sin((double)(x)))
#define COSF(x) ((float)cos((double)(x)))
#define ASINF(x) ((float)asin((double)(x)))
#define ATAN2F(y, x) ((float)atan2((double)(y), (double)(x)))

void chrGlowSetAll(ChrFx *fx, float amount);

/* the aspect ratio of the picture on this screen */
#define ASPECT (((float)dword_4E8CF4 / (float)dword_4C045C) / ((float)dword_4E8CF0 / (float)dword_4C0458))

#define TO_FLOAT(x) ((float)(x))
#define SQRTF(x) ((float)sqrt((double)(x)))
#define WRAP360(x) ((x) - TO_FLOAT(floor((x) * 0.0027777778f)) * 360.0f)

extern int dword_7E71E0, dword_7E71CC, dword_7E71D4, dword_7E71E8;

/* the field of view of a lens, in degrees */
static __forceinline float fovOf(float size)
{
    float angle = (float)atan(size);
    return (angle + angle) * 57.295776f;
}
#define FOV_OF_LENS(lens) fovOf(((0.15000001f / ((lens) * 0.0295f)) * 0.612f) / 0.3f)

#define NORMALIZE(x, y, z) { \
    float len2 = ((x) * (x)) + ((y) * (y)) + ((z) * (z)); \
    if (len2 > 1e-7f) { \
        float inv = divSqrt(1.0f, len2); \
        (x) *= inv; \
        (y) *= inv; \
        (z) *= inv; \
    } \
}

/* what a camera with flag 0x2000 looks at: its rot is a way from the prop. That this is a function is a guess; that it gets the camera and not the address of rot is read (0xCDF75) */
static __inline void cameraTarget(Vec3 *out, CameraDef *camera, Prop *prop)
{
    out->x = camera->rot.x + prop->pos.x;
    out->y = camera->rot.y + prop->pos.y;
    out->z = camera->rot.z + prop->pos.z;
}

static __forceinline double vecLength(Vec3 *v)
{
    return sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
}

static __forceinline float vecDistance(Vec3 *a, Vec3 *b)
{
    float x = a->x - b->x, y = a->y - b->y, z = a->z - b->z;
    return SQRTF(x * x + y * y + z * z);        /* SQRTF is a guess: the original does not show it, (float)sqrt gives other operand orders in 0xCCAB0 */
}

static __forceinline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

static __forceinline float signOf(float x)
{
    int bits = (*(int *)&x & 0x80000000) | 0x3F800000;
    return *(float *)&bits;
}

#define CAMERA_VEC(c, i) ((Vec3 *)&(c)->pos)[i]     /* the vectors of a CameraDef: 0 to 3 places, 4 to 7 directions, 8 to 11 corners */
#define CURVE(v) ((Vec3 *)((v)->unk26C + 2))        /* four points in a CameraDef */

static __forceinline float sqrtGuess(float x)
{
    int bits = (*(int *)&x >> 1) + 0x1FC00000;
    return *(float *)&bits;
}

/* approximate */
static __forceinline float fastSqrt(float x)
{
    float r = sqrtGuess(x);
    return (r * r + x) / (r * 2.0f);
}

static __forceinline float vecPitch(Vec3 *v)
{
    return ((float)atan2(v->y, (float)sqrt(v->x * v->x + v->z * v->z)));
}

extern CameraDef dword_4DD360;
extern int dword_7330D8;
extern int dword_73308C;
extern float dword_7330D4;

void sub_18730(int width, int height, PlayerView *view, int *out);
void sub_247AC0(Prop *p, Vec3 *out);

/* the prop with that id; an id that is no longer valid is cleared */
static __forceinline Prop *resolve(unsigned int *id)
{
    if (*id) {
        Prop *p = &g_props[*id >> 22];
        if (p->id == *id)
            return p;
        *id = 0;
    }
    return 0;
}

/* the first contact that stops a movement */
static __forceinline Contact *contactAgainst(Contact *c, Vec3 *d)
{
    while (c) {
        if (c->unk18 >= 0.0f && c->depth > 0.0f
            && c->normal.x * d->x + c->normal.y * d->y + c->normal.z * d->z < 0.0f)
            return c;
        c = c->next;
    }
    return 0;
}

void  debugNull();
void  sub_A0860(Prop *p);
void  sub_345BB0(Prop *p, int part, Vec3 *pos, Vec3 *dir);      /* the prototypes of these three are guesses */
int   sub_345C60(Vec3 *pos, Vec3 *dir, int room, float, int);
int   viewFolded35DE60(int on);                     /* folded with sub_35DE60, returns 1 */
int   sub_6A670(void);
void  sub_E09C0(Prop *p);
void  sub_1CEBC0(void);
void  sub_1CE9A0(void);
int   sub_6C600(Chr *c);
int   sub_25EC30(int i);
void  sub_1C1D90(Chr *chr, int item);
void  sub_1C1A90(Chr *chr, int item, short *ammo);

#define CHR_PROP(c, offset) FIELD(Prop *, c, offset)

/* the props that a view leaves out: 0 the one it looks from, 1 the one it looks at */
static __forceinline Prop *viewOwnProp(PlayerView *v, int i)
{
    switch (i) {
    case 0:
        if (v->unk2A8 && !(v->flags & 0x100))
            return v->unk2A8;
        break;
    case 1:
        if (v->unk2AC && (v->flags & 0x200))
            return v->unk2AC;
        break;
    }
    return 0;
}

/* 0xC2E30 - 0xCEF29, player view (camera) code */

/* 0xC2E30: props of kind 0x800, the parts that come off a body; 40 records of 132 bytes for part 5, the others come from the heap */
typedef struct Limb {
    Mtx   mtx;                  /* 0x00 as it was on the body */
    int   state;                /* 0x40 */
    int   part;                 /* 0x44 0 the head, 1 and 2 the arms, 5 the hat (sub_C30A0) */
    int   unk48;
    float time;                 /* 0x4C seconds that are left */
    Vec3  unk50, unk5C;
    Prop *owner;                /* 0x68 */
    Vec3  push;                 /* 0x6C */
    Vec3  pos;                  /* 0x78 where it was hit */
} Limb;
ASSERT_SIZE(Limb, 132);
extern int   dword_732E74;
extern Limb *dword_732E70;
extern int   dword_4DCACC[6], dword_4DCAE4[6];      /* by part: point of PartPoints, -1 none; for sub_172760 */
void sub_C2E30(void)
{
    dword_732E74 = 0;
    memset(dword_732E70, 0, 0x14A0);
}

/* the record of a part of a body went: so does the part */
void sub_C2E50(Prop *p)
{
    if (p)
        sub_A7090(p);
}

void sub_C2E70(Prop *p)
{
    Limb *d;
    if (!p)
        return;
    d = p->data;
    if (d && d->part == 5) {
        Chr *c = d->owner->data;
        if (c)
            c->hat = 0;
        d->part = 0;
    } else
        heapFree(d);
}

/* blood round the place where a part of a body came off */
static void sub_C2EB0(Vec3 *pos, Prop *p)
{
    Limb *limb = p->data;
    Prop *owner = limb->owner;
    Vec3 v, dir, at, up, from;
    int i;
    at.x = 0.0f;
    at.y = 0.0f;
    at.z = 0.0f;
    dir.x = 0.0f;
    dir.y = 1.0f;
    dir.z = 0.0f;
    sub_345BB0(owner, p->node, &at, &dir);
    v.x = 0.0f;
    v.y = 4.5f;
    v.z = 0.0f;
    matRotateVec(limb, &v);
    sub_345C60(&p->pos, &v, p->roomNum, 1.0f, 2);
    for (i = 0; i < 3; i++) {
        v.x = randomFloat() * 2.0f - 1.0f;
        v.y = (randomFloat() * 2.0f - 1.0f) * 2.0f;
        v.z = randomFloat() * 2.0f - 1.0f;
        v.x *= 4.5f;
        v.y *= 4.5f;
        v.z *= 4.5f;
        sub_345C60(pos, &v, p->roomNum, 1.0f, 2);
    }
    from.x = pos->x;
    from.y = pos->y;
    from.z = pos->z;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    sub_345B60(1, owner, 0, &from, &up);
}

static int sub_C3070(Prop *p)
{
    if (p && !(p->flags & 0x80000000) && (p->flags & 0x200000) && p->obj && p->obj->mtx)
        return 1;
    return 0;
}

/* a part of a body that came off: 0 made, 1 begins to fly, 5 flies and lies, 4 goes */
void sub_C30A0(Prop *p, void *unused)
{
    Limb *limb = p->data;
    Prop *owner = limb->owner;
    switch (limb->state) {
    case 0:
        if (sub_C3070(owner)) {
            int part = -1;
            switch (limb->part) {
            case 0:
                part = owner->obj->bones->neck;
                break;
            case 1:
                part = owner->obj->bones->unk34[0];
                break;
            case 2:
                part = owner->obj->bones->unk34[1];
                break;
            case 5:
                part = owner->obj->bones->head;
                break;
            }
            sub_A2C00(p, owner->obj, part, -1, 0);
            limb->state = 1;
        } else
            limb->state = 4;
        break;
    case 1:
        if (sub_C3070(owner)) {
            if (p->parent && !(p->parent->prop->flags & 0x80000000)) {
                sub_A2B50(p);
                sub_A0860(p);
                p->flags |= 8;
            }
            sub_1531D0(limb, p->obj->mtx);
            owner->chr->limbsOff |= 64 << limb->part;
            p->flags018 |= 1;
            p->flags |= 0x1071;
            p->body = sub_16C170(p, 2);
            if (p->body) {
                Vec3 v, turn, push;
                float *at;
                float x, y, z, mass;
                int point;
                sub_172760(p->body, p, 17, dword_4DCAE4[limb->part], 0x880);
                mass = bodyMass(p->body);
                push.x = limb->push.x * 0.03f;
                push.y = limb->push.y * 0.03f;
                push.z = limb->push.z * 0.03f;
                v.x = (1.0f / mass) * push.x;
                v.y = (1.0f / mass) * push.y;
                v.z = (1.0f / mass) * push.z;
                if (owner->obj->partPoints) {
                    point = dword_4DCACC[limb->part];
                    if (point >= 0) {
                        Mtx m;
                        Vec3 d;
                        float *mtx = owner->obj->mtx + p->node * 16;
                        sub_A14B0(&m, owner, 0, 0);
                        d.x = mtx[12] - owner->obj->partPoints->pos[point].x;
                        d.y = mtx[13] - owner->obj->partPoints->pos[point].y;
                        d.z = mtx[14] - owner->obj->partPoints->pos[point].z;
                        matRotateVec(&m, &d);
                        v.x += d.x;
                        v.y += d.y;
                        v.z += d.z;
                    }
                }
                sub_167CE0(p->body, &v);
                at = sub_1679D0(p->body);
                x = limb->pos.x - at[0];
                y = limb->pos.y - at[1];
                z = limb->pos.z - at[2];
                turn.x = (y * v.z) - (z * v.y);
                turn.y = (z * v.x) - (x * v.z);
                turn.z = (x * v.y) - (y * v.x);
                sub_167C00(p->body, &turn.x);
                limb->state = 5;
                sub_C2EB0((Vec3 *)at, p);
            } else
                limb->state = 4;
        } else
            limb->state = 4;
        break;
    case 5:
        if ((bodyGetFlags(p->body) & 0x4000) || (bodyGetFlags(p->body) & 0x4000000)) {
            limb->time = 8.0f;
        } else {
            limb->time -= dword_4E794C / dword_4E8CEC;
            if (limb->time < 0.0f) {
                p->flags &= ~1;
                limb->state = 4;
            } else if (limb->time < 1.0f && limb->state != 1) {
                int alpha = (int)(limb->time * 127.0f);
                objSetTint(p->obj, 15, -1, -1, alpha < 0 ? 0 : alpha);
            }
        }
        break;
    case 4:
        propFree(p);
        break;
    }
}

void sub_C30A0(Prop *, void *);
void sub_C3510(void)
{
    propSetHandler(0x800, 1, sub_C2E70);
    propSetHandler(0x800, 4, sub_C30A0);
}

void sub_C3540(void)
{
    dword_732E70 = memAlloc(0x14A0, 1);
    dword_732E74 = 0;
    memset(dword_732E70, 0, 0x14A0);
}

/* a free record in the pool, or -1 */
static __forceinline int limbFind(void)
{
    int i;
    for (i = 0; i < 40; i++)
        if (!dword_732E70[i].part)
            return i;
    return -1;
}

/* a part of a body comes off: 0 the head (guess), 5 taken from the pool */
Prop *sub_C3570(Prop *prop, Vec3 *dir, Vec3 *pos, float force, int part)
{
    Chr *chr = prop->chr;
    Vec3 rot;
    Prop *p;
    Limb *limb;
    Vec3 v;
    rot.x = 0.0f;
    rot.y = 0.0f;
    rot.z = 0.0f;
    if (dir) {
        v.x = dir->x;
        v.y = dir->y;
        v.z = dir->z;
    } else {
        v.x = randomFloat() * 2.0f - 1.0f;
        v.y = randomFloat() * 2.0f - 1.0f;
        v.z = randomFloat() * 2.0f - 1.0f;
    }
    if (part == 5) {
        if ((chr->limbsOff & 0x20) || chr->limbModels[5] == -1)
            return 0;
    } else {
        if (!(prop->room & 0xFFFF) || (chr->limbsOff & (1 << part)) || chr->limbModels[part] == -1)
            return 0;
    }
    if (part == 5) {
        int i;
        if (dword_732E74 >= 40) {
            i = limbFind();
            if (i == -1)
                return 0;
        } else
            i = dword_732E74++;
        p = propCreate(chr->limbModels[5], &prop->pos, &rot, 0, 0);
        p->data = &dword_732E70[i];
    } else {
        p = propCreate(chr->limbModels[part], &prop->pos, &rot, 0, 0);
        p->data = heapAlloc(sizeof(Limb), 1, p, sub_C2E50);
    }
    chr->limbsOff |= 1 << part;
    limb = p->data;
    limb->state = 0;
    limb->unk48 = 0;
    limb->part = part;
    limb->time = 8.0f;
    limb->owner = prop;
    limb->push.x = v.x * force;
    limb->push.y = v.y * force;
    limb->push.z = v.z * force;
    if (pos) {
        limb->pos.x = pos->x;
        limb->pos.y = pos->y;
        limb->pos.z = pos->z;
    } else {
        limb->pos.x = p->centre.x + p->pos.x;
        limb->pos.y = p->centre.y + p->pos.y;
        limb->pos.z = p->centre.z + p->pos.z;
    }
    limb->unk5C.x = 0.0f;
    limb->unk5C.y = 0.0f;
    limb->unk5C.z = 0.0f;
    limb->unk50.x = 0.0f;
    limb->unk50.y = 0.0f;
    limb->unk50.z = 0.0f;
    p->flags = (p->flags & ~1) | 0x40000000;
    if (!part) {
        SoundRequest request;
        sub_45390(&request);
        request.id = 3415;
        request.delay = 5;
        sub_45820(&request);
    }
    if (dword_79094C == 101)
        p->roomNum = 213;
    else
        p->roomNum = limb->owner->roomNum;
    return p;
}

void sub_C5B90(Vec3 *v)
{
    dword_7330A0.x += v->x;
    dword_7330A0.y += v->y;
    dword_7330A0.z += v->z;
}

void sub_C5BE0(Vec3 *v)
{
    dword_733094.x += v->x;
    dword_733094.y += v->y;
    dword_733094.z += v->z;
}

/* whether a list of up to 15 keys, -1 after the last, has a key */
static __forceinline int keySeen(int *seen, int key)
{
    int i;
    for (i = 0; i < 15; i++) {
        if (seen[i] == -1)
            return 0;
        if (seen[i] == key)
            return 1;
    }
    return 0;
}

/* the cameras of a level: one CameraDef for each key, with its ways and their places */
void sub_C5C40(void)
{
    LevelSetup *level = sub_6A850(dword_79094C);
    CameraSetup *setups = level->cameras;
    int numSetups = level->numCameras;
    CameraPoint *points = level->cameraPoints;
    int numPoints = level->numCameraPoints;
    int seen[15];
    int i, j, k, count = 0;
    memset(seen, -1, sizeof(seen));
    for (i = 0; i < numSetups; i++) {
        if (sub_6B100(setups[i].filter)) {
            if (setups[i].key == -1)
                setups[i].key = setups[i].name;
            if (!keySeen(seen, setups[i].key))
                seen[count++] = setups[i].key;
        }
    }
    dword_733100 = memAlloc(count * sizeof(CameraDef), 1);
    dword_733104 = count;
    memset(seen, -1, sizeof(seen));
    count = 0;
    for (i = 0; i < numSetups; i++) {
        CameraSetup *setup = &setups[i];
        if (sub_6B100(setups[i].filter) && !keySeen(seen, setups[i].key)) {
            CameraSetup *parts[7];
            CameraPath *path;
            int n = 0;
            parts[n++] = &setups[i];
            seen[count] = setup->key;
            for (j = 0; j < numSetups; j++) {
                if (setups[j].key == -1)
                    setups[j].key = setups[j].name;
                if (j != i && setups[j].key == setups[i].key)
                    parts[n++] = &setups[j];
            }
            path = memAlloc(n * sizeof(CameraPath), 1);
            dword_733100[count].path = path;
            dword_733100[count].key = setups[i].key;
            dword_733100[count].type = setups[i].type;
            dword_733100[count].flags = setups[i].flags;
            dword_733100[count].unkAC = n;
            for (j = 0; j < n; j++) {
                CameraSetup *s = parts[j];
                CameraPoint *found[15];
                int m = 0, name = s->name;
                path[j].unk08[0] = s->unk28;
                path[j].unk08[1] = s->unk2C;
                path[j].flags = 0;
                if (name != -1) {
                    for (k = 0; k < numPoints; k++)
                        if (points[k].name == s->name)
                            found[m++] = &points[k];
                    path[j].numKeys = m;
                    if ((s->type == 3 || s->type == 4) && m == 1) {
                        CameraPoint *p = found[0];
                        if (p->dir.x == 0.0f && p->dir.y == 0.0f && p->dir.z == 0.0f) {
                            dword_733100[count].rot.x = p->target.x - p->pos.x;
                            dword_733100[count].rot.y = p->target.y - p->pos.y;
                            dword_733100[count].rot.z = p->target.z - p->pos.z;
                        } else {
                            dword_733100[count].rot.x = p->dir.x;
                            dword_733100[count].rot.y = p->dir.y;
                            dword_733100[count].rot.z = p->dir.z;
                        }
                        dword_733100[count].pos.x = p->pos.x;
                        dword_733100[count].pos.y = p->pos.y;
                        dword_733100[count].pos.z = p->pos.z;
                        dword_733100[count].unkAC = 0;
                    } else {
                        CameraKey *keys = memAlloc(m * sizeof(CameraKey), 1);
                        for (k = 0; k < m; k++) {
                            keys[k].pos.x = found[k]->pos.x;
                            keys[k].pos.y = found[k]->pos.y;
                            keys[k].pos.z = found[k]->pos.z;
                            keys[k].dir.x = found[k]->dir.x;
                            keys[k].dir.y = found[k]->dir.y;
                            keys[k].dir.z = found[k]->dir.z;
                            keys[k].fov = found[k]->fov;
                        }
                        path[j].keys = keys;
                    }
                }
            }
            count++;
        }
    }
}

CameraDef *sub_C6100(int key)
{
    int i;
    for (i = 0; i < dword_733104; i++)
        if (key == dword_733100[i].key)
            return &dword_733100[i];
    return 0;
}

void sub_C6150(void)
{
    dword_7B0CE8 = 0;
    g_numViews = 0;
    dword_733108 = 0;
    dword_7B0CC0 = g_views;
    dword_7330AC = (float)(dword_4E8CF0 - 184);
    dword_7330B0 = 20.0f;
    dword_4DD350 = 75.0f;
    dword_4DD354 = 18.0f;
    dword_4DD358 = 170.0f;
    dword_7330D8 = 0;
}

void sub_C61D0(void)
{
    int i;
    g_views = memAlloc((6 * sizeof(PlayerView) + 15) & ~15, 1);
    memset(g_views, 0, (6 * sizeof(PlayerView) + 15) & ~15);
    for (i = 0; i < 6; i++) {
        PlayerView *v = &g_views[i];
        v->num = i;
        v->flags = 0;
        v->room = 0;
        v->room2 = 0;
    }
    dword_7B0CE8 = 0;
    g_numViews = 0;
    dword_733108 = 0;
    dword_7B0CC0 = g_views;
    dword_7330AC = (float)(dword_4E8CF0 - 184);
    dword_7330B0 = 20.0f;
    dword_4DD350 = 75.0f;
    dword_4DD354 = 18.0f;
    dword_4DD358 = 170.0f;
    dword_7330D0 = 2.0f;
    dword_7330C8 = 0.0f;
    dword_7330CC = 0.0f;
    dword_7330D8 = 0;
    dword_7B0CDC = 1.0f;
}

void sub_C6390(int a)
{
    int i;
    dword_7B0CE8 = a;
    if (a)
        for (i = 0; i < g_numViews; i++)
            g_views[i].unk26C = 0;
}

int sub_C63E0(PlayerView *v) { return v->unk218; }

void sub_C63F0(PlayerView *v, int a)
{
    v->unk218 = a;
    v->flags |= 1;
    if (!dword_7B0CE8 && !a)
        v->flags |= 4;
    else
        v->flags &= ~4;
}

/* the place of a character: the eyes of a player, the centre of the others */
static void sub_C6440(Prop *p, Vec3 *out)
{
    Player *player = p->player;
    if (player) {
        out->x = player->unk1010.x;
        out->y = player->unk1010.y;
        out->z = player->unk1010.z;
    } else {
        out->x = p->centre.x + p->pos.x;
        out->y = p->centre.y + p->pos.y;
        out->z = p->centre.z + p->pos.z;
    }
}

/* the crossing of two lines seen from above; s: how far along the first, b; t: along the second, a. 0: parallel */
static int sub_C64A0(Vec3 *b0, Vec3 *b1, Vec3 *out, float *s, Vec3 *a0, Vec3 *a1, float *t)
{
    Vec3 a, b, d;
    Vec3 p, q;                  /* the same point, reached along either line */
    float aa, bb, ab, det, ad, bd, u, w;
    b.x = b1->x - b0->x;
    b.y = b1->y - b0->y;
    b.z = b1->z - b0->z;
    a.x = a1->x - a0->x;
    a.y = a1->y - a0->y;
    a.z = a1->z - a0->z;
    d.x = b0->x - a0->x;
    d.y = b0->y - a0->y;
    d.z = b0->z - a0->z;
    bb = b.x * b.x + b.z * b.z;
    ab = 0.0f - a.x * b.x - a.z * b.z;
    aa = a.x * a.x + a.z * a.z;
    det = absf(aa * bb - ab * ab);
    if (!(det > 0.01f))
        return 0;
    bd = d.x * b.x + d.z * b.z;
    ad = 0.0f - d.x * a.x - d.z * a.z;
    det = 1.0f / det;
    u = (ad * ab - bd * aa) * det;
    w = (bd * ab - ad * bb) * det;
    p.x = u * b.x + b0->x;
    p.z = u * b.z + b0->z;
    q.x = w * a.x + a0->x;
    q.z = w * a.z + a0->z;
    if (absf(p.x - q.x) > 0.01f || absf(p.z - q.z) > 0.01f)
        return 0;
    if (out) {
        out->x = p.x;
        out->y = (w * a.y + u * b.y + b0->y + a0->y) * 0.5f;
        out->z = p.z;
    }
    if (s)
        *s = u;
    if (t)
        *t = w;
    return 1;
}

#define LERP(a, b, t) (((b) - (a)) * (t) + (a))
#define LERP_VEC(out, a, b, t) \
    (out)->x = LERP((a)->x, (b)->x, t); \
    (out)->y = LERP((a)->y, (b)->y, t); \
    (out)->z = LERP((a)->z, (b)->z, t)

/* a place between two others, each with its weight */
#define MIX_VEC(out, a, wa, b, wb) \
    (out)->x = (a)->x * (wa) + (b)->x * (wb); \
    (out)->y = (a)->y * (wa) + (b)->y * (wb); \
    (out)->z = (a)->z * (wa) + (b)->z * (wb)

/* the four places seen from the four sides into one: the nearer side counts more */
static __inline void blendSides(Vec3 *out, Vec3 *p, float *dist)
{
    float w0, w1, w2, w3, m0, m1, k0, k1;

    w2 = 1.0f / (dist[2] + dist[0]) * dist[2];
    w0 = 1.0f / (dist[2] + dist[0]) * dist[0];
    m0 = MIN(dist[0], dist[2]);
    MIX_VEC(&p[0], &p[2], w0, &p[0], w2);
    w3 = 1.0f / (dist[3] + dist[1]) * dist[3];
    w1 = 1.0f / (dist[3] + dist[1]) * dist[1];
    m1 = MIN(dist[1], dist[3]);
    MIX_VEC(&p[1], &p[3], w1, &p[1], w3);
    k1 = 1.0f / (m1 + m0) * m1;
    k0 = 1.0f / (m1 + m0) * m0;
    MIX_VEC(out, &p[1], k0, &p[0], k1);
}

/* which side of the line from a to b the way from q to p leads to, seen from above */
#define TURN(a, b, p, q) ((((a).x - (b).x) * ((p).z - (q).z)) + (((b).z - (a).z) * ((p).x - (q).x)))

/* where a camera that keeps to a line (14) or to an area with four corners (15) stands and looks, for a character at a place */
/* NONMATCHING: 233 instructions differ, 19 of them by more than registers and stack places; 3,028 bytes for 3,036. One sum of two terms is added the other way round (0xC6D8B, the original has dist[0] first; only which of two NaNs stays could differ). Left: the frame is 4 bytes
   short (the original has a word nobody touches behind the smaller distance), so most stack places are moved; `at` lies in eax there and in edx here, in both loops; the original has the 0
   of best0 and best1 in a register from the head of the loop on.
   Guesses: that the step at the end is one inline function used for `pos` and for `target` (the original works the smaller distances out again for `target` and only fetches
   the weights back), its name, MIX_VEC, SQRTF, TURN and FloorWay, and that the ways are scaled in place. That `foot` is set anew for the place on this side is shown by its z (0xC6A51, 0xC6BCE: one word).
   The brackets round the products are one spelling for all seven sums seen from above, as in TURN; that they are the original's is a guess: without them 0xC6ACF is turned.
   The length of the line is rounded before it is compared with the height, as in the original; with the 24 bits of the game the root is a rounded float already, so it matters only with 53.
   Differential test: INCOMPLETE with seeds 1, 77 and 5303 (360 runs the same each, none different, only 4% executed). On made-up records with 24 bits 400 runs the same, 674 of 677
   instructions executed, the area with four corners among them; 21 of 21 planted mistakes seen (evidence, not a verdict) */
void sub_C66F0(CameraDef *c, Vec3 *at, Vec3 *pos, Vec3 *target)
{
    int i, j, other;
    if (c->type == 28)
        return;
    if (c->type == 15) {
        for (i = 0; i < 4; i++) {
            int next = (i + 1) & 3;

            if (TURN(CAMERA_VEC(c, 8 + i), CAMERA_VEC(c, 8 + next), *at, CAMERA_VEC(c, 8 + i)) < 0.0f) {
                FloorWay way, d;
                float inv, t;

                way.x = CAMERA_VEC(c, 8 + next).x - CAMERA_VEC(c, 8 + i).x;
                way.z = CAMERA_VEC(c, 8 + next).z - CAMERA_VEC(c, 8 + i).z;
                inv = 1.0f / SQRTF((way.x * way.x) + (way.z * way.z));
                way.x *= inv;
                way.z *= inv;
                d.x = at->x - CAMERA_VEC(c, 8 + i).x;
                d.z = at->z - CAMERA_VEC(c, 8 + i).z;
                t = (d.x * way.x) + (d.z * way.z);
                t *= inv;
                t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
                LERP_VEC(pos, &CAMERA_VEC(c, i), &CAMERA_VEC(c, next), t);
                if (target && !(c->flags & 0x80)) {
                    LERP_VEC(target, &CAMERA_VEC(c, 4 + i), &CAMERA_VEC(c, 4 + next), t);
                }
                break;
            }
        }
        if (i == 4) {                               /* inside: from all four sides */
            float dist[4];
            Vec3 p[4], q[4], foot, from, far;
            for (i = 0; i < 4; i++) {
                int next, best0, best1;
                FloorWay way, d;
                float inv, t, nearest, along, s, u, scale;
                next = (i + 1) & 3;
                best0 = 0;
                best1 = 0;
                nearest = 3.4028235e38f;
                along = 3.4028235e38f;
                way.x = CAMERA_VEC(c, 8 + next).x - CAMERA_VEC(c, 8 + i).x;
                way.z = CAMERA_VEC(c, 8 + next).z - CAMERA_VEC(c, 8 + i).z;
                inv = 1.0f / SQRTF((way.x * way.x) + (way.z * way.z));
                way.x *= inv;
                way.z *= inv;
                d.x = at->x - CAMERA_VEC(c, 8 + i).x;
                d.z = at->z - CAMERA_VEC(c, 8 + i).z;
                t = (d.x * way.x) + (d.z * way.z);
                d.x -= t * way.x;
                d.z -= t * way.z;
                dist[i] = SQRTF((d.x * d.x) + (d.z * d.z));
                t *= inv;
                LERP_VEC(&foot, &CAMERA_VEC(c, 8 + i), &CAMERA_VEC(c, 8 + next), t);
                from.x = at->x;
                from.y = at->y;
                from.z = at->z;
                for (j = 0; j < 4; j++) {
                    if (j == i)
                        continue;
                    other = (j + 1) & 3;
                    if (TURN(CAMERA_VEC(c, 8 + j), CAMERA_VEC(c, 8 + other), foot, from) >= 0.0f
                        && sub_C64A0(&foot, &from, 0, &s, &CAMERA_VEC(c, 8 + j), &CAMERA_VEC(c, 8 + other), &u)
                        && s >= 1.0f && nearest > s) {
                        nearest = s;
                        along = u;
                        best0 = j;
                        best1 = other;
                    }
                }
                scale = 1.0f / nearest;
                LERP_VEC(&foot, &CAMERA_VEC(c, i), &CAMERA_VEC(c, next), t);
                LERP_VEC(&far, &CAMERA_VEC(c, best0), &CAMERA_VEC(c, best1), along);
                LERP_VEC(&p[i], &foot, &far, scale);
                if (target && !(c->flags & 0x80)) {
                    LERP_VEC(&foot, &CAMERA_VEC(c, 4 + i), &CAMERA_VEC(c, 4 + next), t);
                    LERP_VEC(&far, &CAMERA_VEC(c, 4 + best0), &CAMERA_VEC(c, 4 + best1), along);
                    LERP_VEC(&q[i], &foot, &far, scale);
                }
            }
            blendSides(pos, p, dist);
            if (target && !(c->flags & 0x80)) {
                blendSides(target, q, dist);
            }
        }
    } else if (c->type == 14) {
        float up, length, height, t;
        FloorWay way;

        way.x = CAMERA_VEC(c, 1).x - CAMERA_VEC(c, 0).x;
        up = CAMERA_VEC(c, 1).y - CAMERA_VEC(c, 0).y;
        way.z = CAMERA_VEC(c, 1).z - CAMERA_VEC(c, 0).z;
        length = SQRTF((way.x * way.x) + (way.z * way.z));
        height = absf(up);
        if (height > length) {                      /* a line that goes up: by the height */
            float low;
            int down;
            if (CAMERA_VEC(c, 1).y > CAMERA_VEC(c, 0).y) {
                low = CAMERA_VEC(c, 0).y;
                down = 0;
            } else {
                low = CAMERA_VEC(c, 1).y;
                down = 1;
            }
            t = (at->y - low) * (1.0f / height);
            if (down == 1)
                t = 1.0f - t;
        } else {
            FloorWay d;
            float inv = 1.0f / length;

            way.x *= inv;
            way.z *= inv;
            d.x = at->x - CAMERA_VEC(c, 0).x;
            d.z = at->z - CAMERA_VEC(c, 0).z;
            t = (d.x * way.x) + (d.z * way.z);
            t *= inv;
        }
        t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
        LERP_VEC(pos, &CAMERA_VEC(c, 2), &CAMERA_VEC(c, 3), t);
        if (target && !(c->flags & 0x80)) {
            LERP_VEC(target, &CAMERA_VEC(c, 4), &CAMERA_VEC(c, 5), t);
        }
    } else {
        pos->x = CAMERA_VEC(c, 0).x;
        pos->y = CAMERA_VEC(c, 0).y;
        pos->z = CAMERA_VEC(c, 0).z;
        if (target && !(c->flags & 0x80)) {
            target->x = CAMERA_VEC(c, 4).x;
            target->y = CAMERA_VEC(c, 4).y;
            target->z = CAMERA_VEC(c, 4).z;
        }
    }
}

/* the place of a view that keeps to a line or an area, for where the character is now */
static void sub_C72D0(PlayerView *v, Vec3 *pos, Vec3 *target)
{
    Vec3 at;
    sub_C6440(v->unk2AC, &at);
    sub_C66F0((CameraDef *)v->unk26C, &at, pos, target);
}

/* 1: the view jumps from one camera to the other, 0: it glides */
static int sub_C7360(PlayerView *v)
{
    CameraDef *old = V_OLD(v);
    CameraDef *now = (CameraDef *)v->unk26C;
    if (old && old->type != 19 && now->type != 19 && (!v->unk2A8 || old->type)
        && !(old->flags & 0x400) && !(now->flags & 0x400) && (!(old->flags & 1) || !(now->flags & 1)))
        return 0;
    return 1;
}

/* move the view to a place, at a limited speed; the ticks it will take */
static int sub_C73C0(Vec3 *pos, PlayerView *v)
{
    float limit = 15.0f, length, max;
    Vec3 d, speed;
    int ticks;
    float rate;
    if (!dword_4E7944)
        return 0;
    rate = 1.0f / dword_4E794C * dword_4E8CEC;
    d.x = pos->x - v->unk27C.x;
    speed.x = (pos->x - v->unk304.x) * rate;
    d.y = pos->y - v->unk27C.y;
    speed.y = (pos->y - v->unk304.y) * rate;
    d.z = pos->z - v->unk27C.z;
    speed.z = (pos->z - v->unk304.z) * rate;
    length = (float)sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
    if (v->flags & 0x1800)
        limit = 30.0f;
    max = (limit / dword_4E8CEC) * dword_4E794C;
    if (length > max) {
        max /= length;
        d.x *= max;
        d.y *= max;
        d.z *= max;
    }
    v->unk2E8.x = (dword_4E8CEC * d.x) / dword_4E794C;
    v->unk2E8.y = (dword_4E8CEC * d.y) / dword_4E794C;
    v->unk2E8.z = (dword_4E8CEC * d.z) / dword_4E794C;
    if (limit != 0.0f)
        ticks = (int)(dword_4E8CEC / limit * length);
    else
        ticks = 0;
    v->room2 = v->room;
    v->room = sub_888A0(&v->unk27C, v->room, &d, 0);
    v->unk27C.x += d.x;
    v->unk27C.y += d.y;
    v->unk27C.z += d.z;
    v->unk304.x = pos->x;
    v->unk304.y = pos->y;
    v->unk304.z = pos->z;
    v->unk31C.x = speed.x;
    v->unk31C.y = speed.y;
    v->unk31C.z = speed.z;
    return ticks;
}

/* turn the view to a direction within some ticks */
static void sub_C7610(Vec3 *dir, int ticks)
{
    if (!dword_4E7944)
        return;
    if (ticks > 0) {
        float step = 1.0f / ticks;
        float yaw = (float)atan2(dword_7B0CC0->unk334.x, dword_7B0CC0->unk334.z);
        float pitch = vecPitch(&dword_7B0CC0->unk334);
        float dp = vecPitch(dir);
        float dy = (float)atan2(dir->x, dir->z) - yaw;
        float c;
        while (dy <= -3.1415927f)
            dy += 6.2831855f;
        while (dy > 3.1415927f)
            dy -= 6.2831855f;
        dp -= pitch;
        while (dp <= -3.1415927f)
            dp += 6.2831855f;
        while (dp > 3.1415927f)
            dp -= 6.2831855f;
        yaw += dy * step;
        pitch += dp * step;
        c = (float)cos(pitch);
        dword_7B0CC0->unk334.x = (float)sin(yaw) * c;
        dword_7B0CC0->unk334.y = (float)sin(pitch);
        dword_7B0CC0->unk334.z = (float)cos(yaw) * c;
    } else {
        dword_7B0CC0->unk334.x = dir->x;
        dword_7B0CC0->unk334.y = dir->y;
        dword_7B0CC0->unk334.z = dir->z;
    }
}

void sub_C77C0(float zNear, float zFar, float aspect, float fov)
{
    aspect = dword_7E71C8->width * aspect / dword_7E71C8->height;
    if ((g_gameFlags & 0x40000000) && aspect > 5.0f)
        aspect = 5.0f;
    matPerspective(dword_7B0CC0->mtx204, aspect, fov * DEG, zNear, zFar);
    dword_7B0CC0->halfHeight = (float)tan((fov * 0.5f) * DEG);
    dword_7B0CC0->halfWidth = dword_7B0CC0->halfHeight * aspect;
}

void viewSetShake(PlayerView *v, float time, float amount, float type)
{
    if (v) {
        v->shakeTime = time;
        v->shakeAmount = amount;
        v->shakeType = type;
    }
}

void viewAddShake(PlayerView *v, float time, float amount, float type)
{
    if (v && time > 0.0f && (v->shakeTime <= 0.0f || amount > v->shakeAmount)) {
        v->shakeTime = time;
        v->shakeAmount = amount;
        v->shakeType = type;
    }
}

void sub_C7910(PlayerView *v, float a, float b, float c, float d)
{
    v->recoilMove = a;
    v->recoilMoveKeep = b;
    v->recoilTurn = c;
    v->recoilTurnKeep = d;
}

void sub_C7950(void)
{
    int i;
    dword_7330A0.x = 0.0f;
    dword_7330A0.y = 0.0f;
    dword_7330A0.z = 0.0f;
    dword_733094.x = 0.0f;
    dword_733094.y = 0.0f;
    dword_733094.z = 0.0f;
    for (i = 0; i < g_numViews; i++)
        F32(&g_views[i], 0x3B8) = 1.0f;
}

/* the shaking of the view, and the pushes from sub_C5B90 and sub_C5BE0 */
/* `half` and `place` as vectors are a guess that rests on the order of the code (0xC7FB7 to 0xC800D): with floats the half step is not fetched before the differences, and the three places share one register */
static void sub_C79C0(Vec3 *dir)
{
    float x, y, z, yaw;
    Vec3 d, push;
    Mtx m;
    int i;
    if (dword_7B0CC0->flags & 0x80) {
        F32(dword_7B0CC0, 0x3B8) = 0.0f;
        dword_7B0CC0->recoilTurnKeep = 0.0f;
        dword_7B0CC0->recoilTurn = 0.0f;
        dword_7B0CC0->recoilMoveKeep = 0.0f;
        dword_7B0CC0->recoilMove = 0.0f;
        dword_7B0CC0->shakeType = 0.0f;
        dword_7B0CC0->shakeAmount = 0.0f;
        dword_7B0CC0->shakeTime = 0.0f;
        return;
    }
    if (dword_7B0CC0->shakeTime > 0.0f) {
        dword_7B0CC0->shakeTime -= dword_4E794C / dword_4E8CEC;
        dword_4DD350 += dword_4E794C * 2280.0f / dword_4E8CEC;
        dword_4DD354 += dword_4E794C * 1800.0f / dword_4E8CEC;
        dword_4DD358 += dword_4E794C * 1940.0f / dword_4E8CEC;
        if (dword_7B0CC0->shakeTime < 0.0f)
            dword_7B0CC0->shakeTime = 0.0f;
    }
    x = SIN_TABLE(ANGLE_INDEX(dword_4DD350 * DEG)) * dword_7B0CC0->shakeTime;
    y = SIN_TABLE(ANGLE_INDEX(dword_4DD354 * DEG)) * dword_7B0CC0->shakeTime;
    z = SIN_TABLE(ANGLE_INDEX(dword_4DD358 * DEG)) * dword_7B0CC0->shakeTime;
    d.x = dword_7B0CC0->shakeAmount * x;
    d.y = dword_7B0CC0->shakeAmount * y * 2.0f;
    d.z = dword_7B0CC0->shakeAmount * z;
    dword_7B0CC0->unk364.x += dword_7B0CC0->shakeType * x;
    dword_7B0CC0->unk364.y += dword_7B0CC0->shakeType * y;
    dword_7B0CC0->unk364.z += dword_7B0CC0->shakeType * z;
    d.x -= dword_7B0CC0->unk334.x * dword_7B0CC0->recoilMove;
    d.y -= dword_7B0CC0->unk334.y * dword_7B0CC0->recoilMove;
    d.z -= dword_7B0CC0->unk334.z * dword_7B0CC0->recoilMove;
    push.x = F32(dword_7B0CC0, 0x3B8) * dword_7330A0.x;
    push.y = F32(dword_7B0CC0, 0x3B8) * dword_7330A0.y;
    push.z = F32(dword_7B0CC0, 0x3B8) * dword_7330A0.z;
    d.x += push.x;
    d.y += push.y;
    d.z += push.z;
    yaw = ATAN2F(dir->x, dir->z);
    sub_153440(&m, -yaw);
    matTransformPoint(&m, dir);
    sub_1533E0(&m, 0.0f - (dword_7B0CC0->recoilTurn * DEG));
    matTransformPoint(&m, dir);
    sub_153440(&m, yaw);
    matTransformPoint(&m, dir);
    for (i = 0; i < dword_4E7944; i++) {
        dword_7B0CC0->recoilMove *= dword_7B0CC0->recoilMoveKeep;
        dword_7B0CC0->recoilTurn *= dword_7B0CC0->recoilTurnKeep;
        if (dword_7B0CC0->recoilMove < 0.01f)
            dword_7B0CC0->recoilMove = 0.0f;
        if (dword_7B0CC0->recoilTurn < 0.01f)
            dword_7B0CC0->recoilTurn = 0.0f;
    }
    dword_7B0CC0->room2 = dword_7B0CC0->room;
    if (d.x != 0.0f || d.y != 0.0f || d.z != 0.0f) {
        Vec3 hit, normal, to, back;
        float nx = d.x, ny = d.y, nz = d.z;
        NORMALIZE(nx, ny, nz);
        to.x = (nx * 0.5f) + d.x;
        to.y = (ny * 0.5f) + d.y;
        to.z = (nz * 0.5f) + d.z;
        if (dword_7B0CC0->room2 <= 200
            && sub_88C60(dword_7B0CC0->room2, &dword_7B0CC0->unk27C, &to, 0, &hit, &normal, 0, -7, 0, 0)) {
            float dx = hit.x - dword_7B0CC0->unk27C.x, dy = hit.y - dword_7B0CC0->unk27C.y, dz = hit.z - dword_7B0CC0->unk27C.z;
            Vec3 half, place;

            if (TO_FLOAT(sqrt(dx * dx + dy * dy + dz * dz)) > 0.55f) {
                half.x = nx * 0.5f;
                half.y = ny * 0.5f;
                half.z = nz * 0.5f;
                place.x = hit.x - half.x;
                place.y = hit.y - half.y;
                place.z = hit.z - half.z;
                back.x = place.x - dword_7B0CC0->unk27C.x;
                back.y = place.y - dword_7B0CC0->unk27C.y;
                back.z = place.z - dword_7B0CC0->unk27C.z;
                dword_7B0CC0->room = sub_88430(&dword_7B0CC0->unk27C, &back, dword_7B0CC0->room2, 0, 0, 0, 0);
                dword_7B0CC0->unk27C.x += back.x;
                dword_7B0CC0->unk27C.y += back.y;
                dword_7B0CC0->unk27C.z += back.z;
            }
        } else {
            dword_7B0CC0->room = sub_88430(&dword_7B0CC0->unk27C, &d, dword_7B0CC0->room2, 0, 0, 0, 0);
            dword_7B0CC0->unk27C.x += d.x;
            dword_7B0CC0->unk27C.y += d.y;
            dword_7B0CC0->unk27C.z += d.z;
        }
    }
}

#define HIDE(p)   if (p) (p)->unk2B4 |= 0x40000000
#define UNHIDE(p) if (p) (p)->unk2B4 &= ~0x40000000

/* draw what the current view shows; a player does not see the own character */
void sub_C8120(void)
{
    int i, old;
    if (sub_64D10() && dword_7497B0 < 7)
        return;
    if (!dword_7B0CC0 || !(dword_7B0CC0->flags & 1))
        return;
    old = 0;
    if (!(dword_7B0CC0->flags & 2))
        old = viewFolded35DE60(0);
    if ((dword_7B0CC0->flags & 8) && !(dword_7B0CC0->flags & 0x400000))
        sub_1EDE0(dword_7B0CC0->unk220, -1);
    else
        sub_1EDE0(-1, -1);
    for (i = 0; i < 2; i++) {
        Prop *p = viewOwnProp(dword_7B0CC0, i);
        if (p) {
            p->unk2B4 |= 0x40000000;
            HIDE(p->unk20C);
            sub_E09C0(p);
            if (p->kind == 8) {
                Chr *c = p->data;
                HIDE(CHR_PROP(c, 0x80));
                HIDE(CHR_PROP(c, 0x18C));
                HIDE(CHR_PROP(c, 0x2BC));
            }
        }
    }
    sub_55D80(&dword_7B0CC0->camera);
    sub_56080();
    sub_19650(1);
    sub_1A010(dword_7B0CC0->camera.x0, dword_7B0CC0->camera.y0, dword_7B0CC0->camera.x1, dword_7B0CC0->camera.y1);
    if (sub_6A670() & 0xFFFFFF00) {
        int y1 = dword_7B0CC0->camera.y1, x1 = dword_7B0CC0->camera.x1, y0 = dword_7B0CC0->camera.y0, x0 = dword_7B0CC0->camera.x0;
        sub_1A210(x0, y0, x1, y1, sub_6A670());
    }
    sub_19650(4);
    sub_1C5D0((Mtx *)dword_7B0CC0->mtx204);
    sub_1CEBC0();
    for (i = 0; i < 2; i++) {
        Prop *p = viewOwnProp(dword_7B0CC0, i);
        if (p) {
            p->unk2B4 &= ~0x40000000;
            UNHIDE(p->unk20C);
            sub_E09C0(0);
            if (p->kind == 8) {
                Chr *c = p->data;
                UNHIDE(CHR_PROP(c, 0x80));
                UNHIDE(CHR_PROP(c, 0x18C));
                UNHIDE(CHR_PROP(c, 0x2BC));
            }
        }
    }
    if (dword_7B0CC0->flags & 8) {
        if (dword_7B0CC0->unkFF8)
            dword_7B0CC0->unkFF8();
        sub_19650(1);
        if (dword_7B0CC0->flags & 0x400000) {
            sub_18950(dword_7B0CC0->unk220);
            sub_1A0D0(31, 0, 0, g_texTable->info[dword_7B0CC0->unk220].width, g_texTable->info[dword_7B0CC0->unk220].height, 0);
        } else
            sub_1A260(0, 0, g_texTable->info[dword_7B0CC0->unk220].width + 1, g_texTable->info[dword_7B0CC0->unk220].height + 1);
        sub_1ED60(1);
    }
    if (!(dword_7B0CC0->flags & 2))
        viewFolded35DE60(old);
}

void sub_C84A0(void)
{
    if (dword_7B0CC0 && (dword_7B0CC0->flags & 1) && !(dword_7B0CC0->flags & 8)) {
        sub_55D80(&dword_7B0CC0->camera);
        sub_56080();
        sub_1A010(dword_7B0CC0->camera.x0, dword_7B0CC0->camera.y0, dword_7B0CC0->camera.x1, dword_7B0CC0->camera.y1);
        sub_1CE9A0();
    }
}


void sub_C8500(void)
{
    if (dword_7B0CC0) {
        if ((dword_7B0CC0->flags & 2) && sub_64CE0()) {
            sub_2F38E0();
            sub_2E5750();
        }
        if (dword_7B0CC0)
            debugNull();
    }
}

/* begin a part of the way */
static void sub_C8540(PlayerView *v)
{
    CameraPath *path = ((CameraDef *)v->unk26C)->path;
    if (g_gameFlags & 0x40000000)
        v->unkFCC = g_players->view->num;
    else
        v->unkFCC = dword_7B0CC0->num;
    v->unkFBC = path[v->unkFB8].keys;
    v->unkFC0 = path[v->unkFB8].numKeys;
    v->unkFC4 = 1;
    v->unkFC8 = 0.0f;
    v->unk27C.x = v->unkFBC->pos.x;
    v->unk27C.y = v->unkFBC->pos.y;
    v->unk27C.z = v->unkFBC->pos.z;
    v->unk288.x = v->unk27C.x;
    v->unk288.y = v->unk27C.y;
    v->unk288.z = v->unk27C.z;
    if (dword_79094C != 101) {
        int room = sub_C3C50(&v->unk27C, 1.0f, 0.5f);
        if (room)
            v->room = v->room2 = room;
    }
    v->unk334.x = v->unkFBC->dir.x;
    v->unk334.y = v->unkFBC->dir.y;
    v->unk334.z = v->unkFBC->dir.z;
}

/* the next part of the way, or its end */
static void sub_C8640(PlayerView *v)
{
    CameraPath *path = ((CameraDef *)v->unk26C)->path;
    int i;
    v->unkFB8++;
    if (v->unkFB8 < ((CameraDef *)v->unk26C)->unkAC)
        sub_C8540(v);
    else if (!(path->flags & 1)) {
        v->unkFC4 = 1;
        v->unkFC8 = 0.0f;
        if (g_gameFlags & 0x40000000)
            sub_65D20();
        else
            for (i = 0; i < sub_1CDAE0(); i++)
                if (g_players[i].view && g_players[i].view == dword_7B0CC0)
                    sub_D4BE0(&g_players[i]);
    }
}

/* the place of one of the keys of this view */
#define KEY_POS(n) (&dword_7B0CC0->unkFBC[n].pos)

/* place and direction on the way */
static void sub_C86F0(Vec3 *pos, Vec3 *dir)
{
    CameraDef *def = (CameraDef *)dword_7B0CC0->unk26C;
    CameraPath *path = def->path;
    if ((g_gameFlags & 0x40000000) && dword_7B0CC0->unkFC4 >= dword_7B0CC0->unkFC0 - 2
        && dword_7B0CC0->unkFB8 == def->unkAC - 1) {
        CameraKey *last = &dword_7B0CC0->unkFBC[dword_7B0CC0->unkFC0 - 1];
        float ahead, level, up;

        last->pos.x = dword_7B0C7C->unk0B4.x;
        last->pos.y = dword_7B0C7C->unk0B4.y;
        last->pos.z = dword_7B0C7C->unk0B4.z;
        ahead = (float)cos((dword_7B0C7C->unk140 + dword_7B0C7C->yaw) * DEG);
        level = (float)cos((dword_7B0C7C->unk144 + dword_7B0C7C->pitch) * DEG);
        up = (float)sin((dword_7B0C7C->unk144 + dword_7B0C7C->pitch) * DEG);
        last->dir.x = (float)sin((dword_7B0C7C->unk140 + dword_7B0C7C->yaw) * DEG) * level;
        last->dir.y = up;
        last->dir.z = level * ahead;
    }
    if (!(path->flags & 1) || dword_7B0CC0->unkFB8 < ((CameraDef *)dword_7B0CC0->unk26C)->unkAC
        || dword_7B0CC0->unkFC4 < dword_7B0CC0->unkFC0) {
        Vec3 *b = KEY_POS(dword_7B0CC0->unkFC4 - 1);
        Vec3 *c = KEY_POS(dword_7B0CC0->unkFC4);
        Vec3 *a = dword_7B0CC0->unkFC4 == 1 ? KEY_POS(dword_7B0CC0->unkFC4 - 1) : KEY_POS(dword_7B0CC0->unkFC4 - 2);
        Vec3 *d = KEY_POS(dword_7B0CC0->unkFC4 != dword_7B0CC0->unkFC0 - 1 ? dword_7B0CC0->unkFC4 + 1 : dword_7B0CC0->unkFC4);
        float speed;

        sub_154030(pos, dword_7B0CC0->unkFC8, a, b, c, d);
        a++;
        b++;
        c++;
        d++;                                                    /* from the places to the directions */
        sub_154030(dir, dword_7B0CC0->unkFC8, a, b, c, d);
        speed = sub_154300(dword_7B0CC0->unkFC8, a[1].x, b[1].x, c[1].x, d[1].x);
        dword_7B0CC0->unkFC8 += dword_4E794C * speed;
        if (dword_7B0CC0->unkFC8 > 1.0f) {
            dword_7B0CC0->unkFC8 -= 1.0f;
            dword_7B0CC0->unkFC4++;
            if (dword_7B0CC0->unkFC4 > dword_7B0CC0->unkFC0 - 1)
                sub_C8640(dword_7B0CC0);
        }
    }
}

/* the view moves on its way */
void sub_C8920(void)
{
    CameraDef *def = (CameraDef *)dword_7B0CC0->unk26C;
    CameraPath *path = def->path;
    int room, last, first, i, n;
    int rooms[10];
    Vec3 d, delta, pos, back, box[2];
    if (dword_7B0CC0->unkFC0 == 1) {
        dword_7B0CC0->unk27C.x = dword_7B0CC0->unkFBC->pos.x;
        dword_7B0CC0->unk27C.y = dword_7B0CC0->unkFBC->pos.y;
        dword_7B0CC0->unk27C.z = dword_7B0CC0->unkFBC->pos.z;
        dword_7B0CC0->unk334.x = dword_7B0CC0->unkFBC->dir.x;
        dword_7B0CC0->unk334.y = dword_7B0CC0->unkFBC->dir.y;
        dword_7B0CC0->unk334.z = dword_7B0CC0->unkFBC->dir.z;
        dword_7B0CC0->unk2A8 = 0;
        dword_7B0CC0->unkFC8 += (1.0f / dword_4E8CEC) * dword_4E794C;
        if (dword_7B0CC0->unkFC8 >= F32(&path[dword_7B0CC0->unkFB8], 8) && F32(&path[dword_7B0CC0->unkFB8], 8) >= 0.0f)
            sub_C8640(dword_7B0CC0);
    } else {
        if ((g_gameFlags & 0x40000000) && dword_7B0CC0->unkFC4 == dword_7B0CC0->unkFC0 - 1
            && dword_7B0CC0->unkFB8 == def->unkAC - 1) {
            if (dword_7B0CC0->unkFC8 > 0.7f && dword_7B0C7C->num == 0)
                chrGlowSetAll(&dword_7B0C7C->prop->chr->fx, (dword_7B0CC0->unkFC8 - 0.7f) / 0.3f);
        } else
            dword_7B0CC0->unk2A8 = 0;
        sub_C86F0(&dword_7B0CC0->unk27C, &dword_7B0CC0->unk334);
    }
    if (g_numPlayers == 2 && (g_gameFlags & 0x40000000)) {
        if (dword_7B0CC0->num == dword_7B0CC0->unkFCC)
            sub_55D90(&dword_7B0CC0->camera, dword_7E71E0, dword_7E71CC, dword_7E71D4, dword_7E71E8);
        else {
            dword_7B0CC0->flags &= ~1;
            sub_55D90(&dword_7B0CC0->camera, dword_7E71E0, dword_7E71E8, dword_7E71D4, dword_7E71E8);
        }
    }
    room = dword_7B0CC0->room;
    last = 0;
    if (!room)
        room = 1;
    first = room;
    n = 0;
    delta.x = d.x = dword_7B0CC0->unk27C.x - dword_7B0CC0->unk288.x;
    delta.y = d.y = dword_7B0CC0->unk27C.y - dword_7B0CC0->unk288.y;
    delta.z = d.z = dword_7B0CC0->unk27C.z - dword_7B0CC0->unk288.z;
    pos.x = dword_7B0CC0->unk288.x;
    pos.y = dword_7B0CC0->unk288.y;
    pos.z = dword_7B0CC0->unk288.z;
    if (dword_79094C != 101) {
        while (room != last) {
            n = sub_88430(&pos, &delta, room, last, 0, &pos, &delta);
            last = room;
            room = n;
        }
    }
    if (n != first)
        dword_7B0CC0->room = n;
    else {
        box[0].x = MIN(dword_7B0CC0->unk288.x, dword_7B0CC0->unk27C.x);
        box[0].y = MIN(dword_7B0CC0->unk288.y, dword_7B0CC0->unk27C.y);
        box[0].z = MIN(dword_7B0CC0->unk288.z, dword_7B0CC0->unk27C.z);
        box[1].x = MAX(dword_7B0CC0->unk288.x, dword_7B0CC0->unk27C.x);
        box[1].y = MAX(dword_7B0CC0->unk288.y, dword_7B0CC0->unk27C.y);
        box[1].z = MAX(dword_7B0CC0->unk288.z, dword_7B0CC0->unk27C.z);
        n = bgFindRooms(0, box, rooms, 10);
        back.x = 0.0f - d.x;
        back.y = 0.0f - d.y;
        back.z = 0.0f - d.z;
        for (i = 0; i < n; i++)
            if (sub_88C60(rooms[i], &dword_7B0CC0->unk27C, &back, 0, 0, 0, 0, -3, 0, 0))
                dword_7B0CC0->room = rooms[i];
    }
    dword_7B0CC0->room2 = dword_7B0CC0->room;
}

void sub_C8DD0(void)
{
    int i;
    dword_7B0CEC = 0;
    dword_7330C8 = 0.0f;
    dword_7330CC = 0.0f;
    dword_7B0CDC = 0.0f;
    dword_7330B8 = 0.0f;
    dword_7B0CE8 = 6;
    for (i = 0; i < g_numViews; i++)
        g_views[i].unk26C = 0;
    dword_7330C0 = sub_A2C60(0, 1);
    dword_7330C0 = sub_A2C60(dword_7330C0, 1);
    dword_7330C0 = sub_A2C60(dword_7330C0, 1);
    dword_7330C0 = sub_A2C60(dword_7330C0, 1);
    dword_7330C0 = sub_A2C60(dword_7330C0, 1);
    if (dword_7330C0)
        dword_7330D0 = 2.0f * (float)sqrt(dword_7330C0->unk1C0.x * dword_7330C0->unk1C0.x
            + dword_7330C0->unk1C0.y * dword_7330C0->unk1C0.y + dword_7330C0->unk1C0.z * dword_7330C0->unk1C0.z);
}

/* the middle of a prop, raised by dword_7B0CDC */
static __inline void middleOf(Prop *p, Vec3 *at)
{
    at->x = p->pos.x + p->centre.x;
    at->y = (p->centre.y + dword_7B0CDC) + p->pos.y;
    at->z = p->centre.z;
    at->z += p->pos.z;
}

/* what stands between a character and the view, and where; x, y, z: the way there. The character itself does not count */
static __forceinline Prop *viewBlocked(Prop *p, float x, float y, float z, Vec3 *hit, Vec3 *normal)
{
    Vec3 from, way;
    Prop *found;

    way.x = x;
    way.y = y;
    way.z = z;
    middleOf(p, &from);
    p->flags &= ~0x60;
    found = sub_88C60(p->roomNum, &from, &way, 0, hit, normal, (int)&p->roomNum, -3, 0, 0);
    p->flags |= 0x60;
    return found;
}

/* the view goes round a character, moved with the first pad (guess: for testing) */
void sub_C8EC0(void)
{
    Prop *p = dword_7330C0;
    Player *player = g_players;
    Vec3 dir, at, hit, normal;
    int i, j;
    float c;
    Prop *found;
    if (!p)
        return;
    if (dword_7DE318 > dword_7330C4) {
        if (padGetButtons(0) & 0x20) {
            p = dword_7330C0 = sub_A2C60(dword_7330C0, 1);
            if (!p)
                return;
            dword_7B0CDC = 0.0f;
            dword_7330D0 = 2.0f * (float)sqrt(p->unk1C0.x * p->unk1C0.x + p->unk1C0.y * p->unk1C0.y + p->unk1C0.z * p->unk1C0.z);
        }
        if (sub_42760(0) & 0x80) {
            float length = TO_FLOAT(sqrt(p->unk1C0.x * p->unk1C0.x + p->unk1C0.y * p->unk1C0.y + p->unk1C0.z * p->unk1C0.z));
            dword_7B0CDC += sub_42970(0, 2) * 0.05f;
            dword_7330D0 -= sub_42970(0, 4) * 0.05f;
            if (length > dword_7330D0)
                dword_7330D0 = length;
        } else {
            dword_7330C8 += sub_42970(0, 1) * 180.0f / dword_4E8CEC;
            while (dword_7330C8 > 360.0f)
                dword_7330C8 -= 360.0f;
            while (dword_7330C8 < 360.0f)
                dword_7330C8 += 360.0f;
            dword_7330CC += sub_42970(0, 2) * 180.0f / dword_4E8CEC;
            while (dword_7330CC > 360.0f)
                dword_7330CC -= 360.0f;
            while (dword_7330CC < 360.0f)
                dword_7330CC += 360.0f;
        }
        dword_7330C4 = dword_7DE318;
    }
    i = ANGLE_INDEX(dword_7330CC * DEG);
    c = COS_TABLE(i);
    j = ANGLE_INDEX(dword_7330C8 * DEG);
    dir.x = SIN_TABLE(j) * c;
    dir.y = SIN_TABLE(i);
    dir.z = COS_TABLE(j) * c;
    middleOf(p, &at);
    dword_7B0CC0->unk27C.x = dword_7330D0 * dir.x + at.x;
    dword_7B0CC0->unk27C.y = dword_7330D0 * dir.y + at.y;
    dword_7B0CC0->unk27C.z = dword_7330D0 * dir.z + at.z;
    dword_7B0CC0->room = sub_C3C50(&dword_7B0CC0->unk27C, 1.0f, player->unk0A0);
    if (!dword_7B0CC0->room)
        dword_7B0CC0->room = p->roomNum;
    found = viewBlocked(p, dword_7330D0 * dir.x, dword_7330D0 * dir.y, dword_7330D0 * dir.z,
        &hit, &normal);
    if (found) {
        dword_7B0CC0->unk27C.x = normal.x * 0.5f + hit.x;
        dword_7B0CC0->unk27C.y = normal.y * 0.5f + hit.y;
        dword_7B0CC0->unk27C.z = normal.z * 0.5f + hit.z;
    }
    dword_7B0CC0->unk334.x = at.x - dword_7B0CC0->unk27C.x;
    dword_7B0CC0->unk334.y = at.y - dword_7B0CC0->unk27C.y;
    dword_7B0CC0->unk334.z = at.z - dword_7B0CC0->unk27C.z;
    player->unk0B4.x = dword_7B0CC0->unk27C.x;
    player->unk0B4.y = dword_7B0CC0->unk27C.y;
    player->unk0B4.z = dword_7B0CC0->unk27C.z;
}

void sub_C9440(Vec3 *v)
{
    dword_7B0CD0.x = v->x;
    dword_7B0CD0.y = v->y;
    dword_7B0CD0.z = v->z;
}

/* the view stands at a fixed place and looks at the player */
void sub_C9470(void)
{
    Player *p = dword_7B0C7C;
    Prop *prop = p->prop;
    ObjInst *obj = prop->obj;
    Vec3 d;
    int room;
    dword_7B0CC0->room2 = dword_7B0CC0->room;
    dword_7B0CC0->unk2A8 = 0;
    {
        Vec3 at;
        at.x = dword_7B0CD0.x;
        at.y = dword_7B0CD0.y;
        at.z = dword_7B0CD0.z;
        dword_7B0CC0->unk27C.x = at.x;
        dword_7B0CC0->unk27C.y = at.y;
        dword_7B0CC0->unk27C.z = at.z;
    }
    dword_7B0CC0->unk334.x = obj->mtx[12] + prop->pos.x - dword_7B0CC0->unk27C.x;
    dword_7B0CC0->unk334.y = obj->mtx[13] + (dword_79094C == 11 ? -5.6f : prop->pos.y) - dword_7B0CC0->unk27C.y;
    dword_7B0CC0->unk334.z = obj->mtx[14] + prop->pos.z - dword_7B0CC0->unk27C.z;
    d.x = dword_7B0CC0->unk27C.x - p->unk0B4.x;
    d.y = dword_7B0CC0->unk27C.y - p->unk0B4.y;
    d.z = dword_7B0CC0->unk27C.z - p->unk0B4.z;
    room = sub_888A0(&p->unk0B4, p->unkF54, &d, 0);
    if (room > 0)
        dword_7B0CC0->room = room;
}

/* the camera of a cut-scene */
void sub_C95E0(void)
{
    void *scene = sub_70330(1);
    int frame;
    if (!dword_6D780C || !scene)
        return;
    frame = (int)(F32(scene, 8) * dword_4D1994);
    if (frame >= 0) {
        Mtx m;
        Quat q0, q1, q;
        Vec3 p0, p1;
        float f0, f1, t, fov;
        if (frame > S32(scene, 0) - 5 && frame > 0)
            frame = S32(scene, 0) - 5;
        t = (F32(scene, 8) - frame / dword_4D1994) * dword_4D1994;
        t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
        sub_60740(frame, &q0, &p0, (int *)&f0);
        sub_60740(frame + 1, &q1, &p1, (int *)&f1);
        if (sub_60920(scene))
            t = t < 0.5f ? 0.0f : 1.0f;
        sub_150960(&q0.x, &q1.x, t, &q.x);
        quatToMatrix(m.m[0], &q.x);
        m.m[3][0] = (p1.x - p0.x) * t + p0.x;
        m.m[3][1] = (p1.y - p0.y) * t + p0.y;
        m.m[3][2] = (p1.z - p0.z) * t + p0.z;
        m.m[3][3] = (f1 - f0) * t + f0;
        dword_7B0CC0->mtx208[0] = m.m[0][0];
        dword_7B0CC0->mtx208[1] = m.m[0][1];
        dword_7B0CC0->mtx208[2] = m.m[0][2];
        dword_7B0CC0->mtx208[3] = m.m[0][3];
        dword_7B0CC0->mtx208[4] = m.m[1][0];
        dword_7B0CC0->mtx208[5] = m.m[1][1];
        dword_7B0CC0->mtx208[6] = m.m[1][2];
        dword_7B0CC0->mtx208[7] = m.m[1][3];
        dword_7B0CC0->mtx208[8] = m.m[2][0];
        dword_7B0CC0->mtx208[9] = m.m[2][1];
        dword_7B0CC0->mtx208[10] = m.m[2][2];
        dword_7B0CC0->mtx208[11] = m.m[2][3];
        dword_7B0CC0->mtx208[12] = m.m[3][0] * -0.01f;
        dword_7B0CC0->mtx208[13] = m.m[3][1] * -0.01f;
        dword_7B0CC0->mtx208[14] = m.m[3][2] * -0.01f;
        dword_7B0CC0->mtx208[15] = 1.0f;
        fov = FOV_OF_LENS(m.m[3][3]);
        if (sub_3C420())
            fov *= 0.79f;
        sub_C77C0(dword_4DCB08, dword_4DCB0C, ASPECT, fov);
        dword_7B0CC0->fov = fov;
        dword_7B0CC0->unk27C.x = m.m[3][0] * 0.01f;
        dword_7B0CC0->unk27C.y = m.m[3][1] * 0.01f;
        dword_7B0CC0->unk27C.z = m.m[3][2] * 0.01f;
        dword_7B0CC0->unk334.x = m.m[0][0];
        dword_7B0CC0->unk334.y = m.m[0][1];
        dword_7B0CC0->unk334.z = m.m[0][2];
        dword_7B0CC0->unk364.x = m.m[1][0];
        dword_7B0CC0->unk364.y = m.m[1][1];
        dword_7B0CC0->unk364.z = m.m[1][2];
        dword_7B0CC0->room = sub_C3C50(&dword_7B0CC0->unk27C, 1.0f, 0.5f);
        if (!dword_7B0CC0->room) {
            if (!dword_7B0CC0->room2)
                dword_7B0CC0->room = 1;
            else
                dword_7B0CC0->room = dword_7B0CC0->room2;
        }
        dword_7B0CC0->room2 = dword_7B0CC0->room;
        dword_7B0CC0->unk288.x = dword_7B0CC0->unk27C.x;
        dword_7B0CC0->unk288.y = dword_7B0CC0->unk27C.y;
        dword_7B0CC0->unk288.z = dword_7B0CC0->unk27C.z;
        dword_7B0CC0->unk340.x = dword_7B0CC0->unk334.x;
        dword_7B0CC0->unk340.y = dword_7B0CC0->unk334.y;
        dword_7B0CC0->unk340.z = dword_7B0CC0->unk334.z;
    }
}

void sub_C9B60(int tex)
{
    PlayerView *v = dword_733108;
    if (v) {
        v->unk220 = tex;
        sub_55D90(&v->camera, 0, 0, g_texTable->info[tex].width - 1, g_texTable->info[tex].height - 1);
    }
}

int sub_C9BC0(void) { return dword_733108 && dword_7330BC <= 0.0f; }

void sub_C9BE0(int clear, int set)
{
    PlayerView *v = dword_733108;
    v->flags = (v->flags & ~clear) | set;
}

void sub_C9C00(void (*callback)()) { dword_733108->unkFF8 = callback; }

void sub_C9C20(void)
{
    dword_733090 = 0;
    if (dword_733108) {
        dword_7330BC -= (1.0f / dword_4E8CEC) * dword_4E794C;
        if (dword_7330BC < 0.0f) {
            dword_7330BC = 0.0f;
            if (dword_7330B4 > 0.0f)
                dword_733108->flags &= ~1;
        }
    }
}

void sub_C9C90(void)
{
    PlayerView *v = dword_733108;
    int f = v->flags & ~1;
    dword_7330BC = -1.0f;
    v->unkFF8 = 0;
    v->flags = f;
}

void sub_C9CC0(float a) { dword_733108->fov = a; }

/* noise in the picture of the extra view while it is off */
void sub_C9CE0(void)
{
    if (dword_733108 && !(dword_733108->flags & 1) && dword_733090 == 1) {
        int old = sub_1ED60(2);
        int tex = texGetId(822);
        unsigned int width = g_texTable->info[tex].width * 32, height = g_texTable->info[tex].height * 32;
        unsigned int u = localRand() % width, v = localRand() % height;
        sub_1A010(0, 0, 255, 255);
        sub_1ED50(tex);
        sub_19D70(0);
        sub_1EFB0(0, 0, 256, 256, 0);
        sub_1F090(0, 0, 256, 256, u, v, u + width, v + height, 0x5A5A5A7F);
        sub_1ED60(old);
        sub_18950(dword_73308C);
    }
}

/* the picture of the extra view in the corner of the screen; it fades in and closes in half a second */
void sub_C9DE0(void)
{
    if (dword_733108 && dword_7330BC > 0.0f && dword_733108->cameraDef && !(dword_733108->cameraDef->flags & 0x200)) {
        int height = dword_74CF64 ? 186 : 164;
        unsigned int alpha = 127;
        int x0, y0, x1, y1;
        if (dword_7330BC < 0.5f)
            alpha = (unsigned int)((dword_7330BC + dword_7330BC) * 127.0f);
        else if (dword_7330BC > dword_7330B4 - 0.5f)
            height = (int)((1.0f - (dword_7330BC - (dword_7330B4 - 0.5f)) * 2.0f) * height);
        sub_1A010(0, 0, dword_4E8CF0 - 1, dword_4E8CF4 - 1);
        sub_19650(0);
        sub_1ED50(dword_73308C);
        x0 = (int)dword_7330AC;
        y0 = (int)dword_7330B0;
        x1 = x0 + 164;
        y1 = y0 + height;
        sub_19D70(1);
        sub_1EFB0(x0 - 2, y0 - 2, x1 + 2, y1 + 2, alpha & 0xFF);
        sub_19D40(alpha);
        sub_19D70(15);
        sub_1F090(x0, y0, x1, y1, 0, 0, g_texTable->info[dword_73308C].width * 16, g_texTable->info[dword_73308C].height * 16, 0x7F7F7F7F);
    }
}

void sub_C9F60(float a, float b)
{
    dword_7330AC = a;
    dword_7330B0 = b;
}

/* length, yaw and pitch of the way from b to a */
static void sub_C9F80(Vec3 *out, Vec3 *b, Vec3 *a)
{
    Vec3 v;
    float d, length;
    v.x = a->x - b->x;
    v.y = a->y - b->y;
    v.z = a->z - b->z;
    d = v.x * v.x + v.y * v.y + v.z * v.z;
    if (absf(d) < 1.1920929e-7f) {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = 0.0f;
    } else {
        length = (float)sqrt(d);
        out->x = length;
        out->y = (float)atan2(-v.z, -v.x);
        out->z = (float)acos(-(v.y / length)) - 1.5707964f;
    }
}

float sub_165650(void);

#define SQ(x) ((x) * (x))

/* the view hangs behind a character or a prop on a spring, and does not go through walls */
/* NONMATCHING: 33 instructions of 838: the operands of products in the loops over the contacts and in the last normalisation. SQ at the distance is a guess,
   too: written out, the products behind it have their operands the other way round.
   Differential test, seeds 1, 77 and 5303: INCOMPLETE (no run ends); 400 own runs on made-up valid records are the same,
   838 of 839 instructions executed */
void sub_CA040(void)
{
    Prop *prop, *seat;
    Chr *chr;
    Vec3 at, facing, d, to, place, speed, polar;
    ContactQuery query;
    Contact *c;
    int mask, room, seatFlags, flags, n;
    float turn, distance, damping, dt, ring, step, dot, out;
    if (!dword_4E7944)
        return;
    turn = dword_7B0CC0->unk2F4 + dword_7B0CC0->unk2E8.y;
    damping = (float)sqrt(dword_7B0CC0->unkFF4) * -2.0f;
    chr = 0;
    seat = 0;
    distance = fastSqrt(SQ(dword_7B0CC0->unkFEC) + SQ(dword_7B0CC0->unkFF0));
    seatFlags = 0;
    mask = 120;
    dt = sub_165650() * (1.0f / dword_4E8CEC);
    sub_C7950();
    if (dword_7B0CC0->unk218 == 32) {
        prop = dword_7B0CC0->unk2AC;
        sub_247AC0(prop, &at);
        sub_247B30(prop, &facing);
        room = prop->roomNum;
        mask = 0x400078;
    } else {
        prop = dword_7B0C7C->prop;
        chr = prop->chr;
        at.x = dword_7B0C7C->unk0B4.x;
        at.y = dword_7B0C7C->unk0B4.y;
        at.z = dword_7B0C7C->unk0B4.z;
        facing.x = dword_7B0C7C->unk0C0;
        facing.y = dword_7B0C7C->unk0C4;
        facing.z = dword_7B0C7C->unk0C8;
        room = dword_7B0C7C->unkF54;
    }
    flags = prop->flags & 0x60;
    prop->flags &= ~0x60;
    if (chr) {
        if (chr->unkC08) {
            Prop *slot = &g_props[chr->unkC08 >> 22];
            if (slot->id != chr->unkC08)
                chr->unkC08 = 0;
            else
                seat = slot;
        }
        if (!seat)
            seat = chr->unkC14;
        if (seat) {
            seatFlags = seat->flags & 0x60;
            seat->flags &= ~seatFlags;
        }
    }
    d.x = dword_7B0CC0->unk27C.x - at.x;
    d.y = dword_7B0CC0->unk27C.y - at.y;
    d.z = dword_7B0CC0->unk27C.z - at.z;
    NORMALIZE(d.x, d.y, d.z);
    to.x = d.x * distance + at.x;
    to.y = d.y * distance + at.y;
    to.z = d.z * distance + at.z;
    dword_7B0CC0->unkFE4 = mathWrapLerp(dword_7B0CC0->unkFE4, dword_7B0CC0->unkFDC, dt * turn * 0.111f, 0.0f, 360.0f);
    dword_7B0CC0->unkFE8 = mathWrapLerp(dword_7B0CC0->unkFE8, dword_7B0CC0->unkFE0, dt * turn * 0.333f, 0.0f, 360.0f);
    sub_C9F80(&polar, &to, &at);
    polar.y = ATAN2F(-facing.z, -facing.x) + dword_7B0CC0->unkFE8 * DEG;
    polar.z = ASINF((-1.0f / distance) * dword_7B0CC0->unkFF0) + 1.5707964f;
    ring = SINF(polar.z);
    to.x = COSF(polar.y) * polar.x * ring;
    to.y = COSF(polar.z) * polar.x;
    to.z = SINF(polar.y) * polar.x * ring;
    speed.x = dword_7B0CC0->unk294.x;
    speed.y = dword_7B0CC0->unk294.y;
    speed.z = dword_7B0CC0->unk294.z;
    place.x = dword_7B0CC0->unk27C.x;
    place.y = dword_7B0CC0->unk27C.y;
    place.z = dword_7B0CC0->unk27C.z;
    n = dword_4E7944 * 5;
    step = dt / n;
    to.x += at.x;
    to.y += at.y;
    to.z += at.z;
    while (n--) {
        Vec3 pull, push;
        pull.x = to.x - place.x;
        pull.y = to.y - place.y;
        pull.z = to.z - place.z;
        pull.x *= dword_7B0CC0->unkFF4;
        pull.y *= dword_7B0CC0->unkFF4;
        pull.z *= dword_7B0CC0->unkFF4;
        push.x = speed.x * damping;
        push.y = speed.y * damping;
        push.z = speed.z * damping;
        push.x += pull.x;
        push.y += pull.y;
        push.z += pull.z;
        place.x += step * speed.x;
        place.y += step * speed.y;
        place.z += step * speed.z;
        speed.x += push.x * step;
        speed.y += push.y * step;
        speed.z += push.z * step;
    }
    d.x = place.x - dword_7B0CC0->unk27C.x;
    d.y = place.y - dword_7B0CC0->unk27C.y;
    d.z = place.z - dword_7B0CC0->unk27C.z;
    query.first = 0;
    query.unk04 = 1;
    query.unk05 = 0;
    contactResetPool();
    if (sub_88CA0(room, &at, &d, 0.25f, 0, &query, mask, 0x44000)) {
        for (n = 5; n; n--)
            for (c = query.first; c; c = c->next) {
                dot = ((c->normal.x * d.x) + (c->normal.y * d.y)) + (c->normal.z * d.z);
                if (dot < 0.0f) {
                    Vec3 moved;
                    float s = 0.0f - (dot * 0.5f);

                    moved.x = c->normal.x * s;
                    moved.y = c->normal.y * s;
                    moved.z = c->normal.z * s;
                    moved.x += d.x;
                    moved.y += d.y;
                    moved.z += d.z;
                    d.x = moved.x;
                    d.y = moved.y;
                    d.z = moved.z;
                }
            }
    }
    dword_7B0CC0->unk27C.x += d.x;
    dword_7B0CC0->unk27C.y += d.y;
    dword_7B0CC0->unk27C.z += d.z;
    dword_7B0CC0->unk294.x = speed.x;
    dword_7B0CC0->unk294.y = speed.y;
    dword_7B0CC0->unk294.z = speed.z;
    query.first = 0;
    query.unk04 = 1;
    query.unk05 = 0;
    contactResetPool();
    if (dword_7B0CC0->unk218 != 32) {
        d.x = dword_7B0CC0->unk27C.x - at.x;
        d.y = dword_7B0CC0->unk27C.y - at.y;
        d.z = dword_7B0CC0->unk27C.z - at.z;
        if (sub_88CA0(room, &at, &d, 0.2f, 0, &query, mask, 0x44000)) {
            for (c = query.first; c; c = c->next)
                if (c->unk18 >= 0.0f && c->depth > 0.0f
                    && (c->normal.x * d.x + c->normal.y * d.y + c->normal.z * d.z < 0.0f || c->kind == 2)) {
                    Vec3 hit;
                    hit.x = c->normal.x * 0.201f;
                    hit.y = c->normal.y * 0.201f;
                    hit.z = c->normal.z * 0.201f;
                    hit.x += c->pos.x;
                    hit.y += c->pos.y;
                    hit.z += c->pos.z;
                    d.x = hit.x - at.x;
                    d.y = hit.y - at.y;
                    d.z = hit.z - at.z;
                    break;
                }
        }
        dword_7B0CC0->unk27C.x = d.x + at.x;
        dword_7B0CC0->unk27C.y = d.y + at.y;
        dword_7B0CC0->unk27C.z = d.z + at.z;
    } else {
        d.x = dword_7B0CC0->unk27C.x - dword_7B0CC0->unk288.x;
        d.y = dword_7B0CC0->unk27C.y - dword_7B0CC0->unk288.y;
        d.z = dword_7B0CC0->unk27C.z - dword_7B0CC0->unk288.z;
        if (sub_88CA0(dword_7B0CC0->room, &dword_7B0CC0->unk288, &d, 0.2f, 0, &query, mask, 0x44000)) {
            Vec3 away;

            away.x = dword_7B0CC0->unk27C.x - at.x;
            away.y = dword_7B0CC0->unk27C.y - at.y;
            away.z = dword_7B0CC0->unk27C.z - at.z;
            for (n = 5; n; n--)
                for (c = query.first; c; c = c->next) {
                    dot = ((c->normal.y * d.y) + (c->normal.z * d.z)) + (c->normal.x * d.x);
                    out = (c->normal.x * away.x) + (c->normal.y * away.y) + (c->normal.z * away.z);
                    if (c->unk18 >= 0.0f && c->depth > 0.0f && (dot < 0.0f || c->kind == 2)
                        && out < 0.0f) {
                        Vec3 moved;
                        float s = 0.0f - (dot * 0.5f);

                        moved.x = c->normal.x * s;
                        moved.y = c->normal.y * s;
                        moved.z = c->normal.z * s;
                        moved.x += d.x;
                        moved.y += d.y;
                        moved.z += d.z;
                        d.x = moved.x;
                        d.y = moved.y;
                        d.z = moved.z;
                    }
                }
        }
        dword_7B0CC0->unk27C.x = dword_7B0CC0->unk288.x + d.x;
        dword_7B0CC0->unk27C.y = dword_7B0CC0->unk288.y + d.y;
        dword_7B0CC0->unk27C.z = dword_7B0CC0->unk288.z + d.z;
    }
    if (dword_79094C == 100 && !(sub_83970(dword_7B0CC0->room - 1) & 0x2000000)) {      /* not through the ceiling */
        Vec3 up;
        up.x = 0.0f;
        up.y = g_rooms[dword_7B0CC0->room].half.y;
        up.z = 0.0f;
        if (dword_7B0CC0->room == sub_88430(&dword_7B0CC0->unk288, &up, dword_7B0CC0->room, 0, 0, 0, 0)) {
            dword_7B0CC0->unk27C.y = MIN(dword_7B0CC0->unk27C.y, g_rooms[dword_7B0CC0->room].most.y - 0.5f);
        }
    }
    dword_7B0CC0->unk334.x = at.x - dword_7B0CC0->unk27C.x;
    dword_7B0CC0->unk334.y = at.y - dword_7B0CC0->unk27C.y;
    dword_7B0CC0->unk334.z = at.z - dword_7B0CC0->unk27C.z;
    {
        float len2 = (dword_7B0CC0->unk334.x * dword_7B0CC0->unk334.x + dword_7B0CC0->unk334.z * dword_7B0CC0->unk334.z) + dword_7B0CC0->unk334.y * dword_7B0CC0->unk334.y;    /* the original adds y last here */

        if (len2 > 1e-7f) {
            float inv = divSqrt(1.0f, len2);

            dword_7B0CC0->unk334.x = inv * dword_7B0CC0->unk334.x;
            dword_7B0CC0->unk334.y = inv * dword_7B0CC0->unk334.y;
            dword_7B0CC0->unk334.z = inv * dword_7B0CC0->unk334.z;
        }
    }
    d.x = dword_7B0CC0->unk27C.x - dword_7B0CC0->unk288.x;
    d.y = dword_7B0CC0->unk27C.y - dword_7B0CC0->unk288.y;
    d.z = dword_7B0CC0->unk27C.z - dword_7B0CC0->unk288.z;
    n = sub_888A0(&dword_7B0CC0->unk288, dword_7B0CC0->room, &d, 0);
    if (n > 0 && n <= 200)
        dword_7B0CC0->room = n;
    prop->flags |= flags;
    if (seat)
        seat->flags |= seatFlags;
    if (absf(dword_7B0CC0->unkFE4) > 0.001f) {  /* look up or down */
        Mtx axes, m;
        Vec3 side, up, dir;
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        dir.x = dword_7B0CC0->unk334.x;
        dir.y = dword_7B0CC0->unk334.y;
        dir.z = dword_7B0CC0->unk334.z;
        side.x = dir.y * up.z - dir.z * up.y;
        side.y = dir.z * up.x - dir.x * up.z;
        side.z = dir.x * up.y - dir.y * up.x;
        NORMALIZE(side.x, side.y, side.z);
        up.x = side.z * dir.y - side.y * dir.z;
        up.y = side.x * dir.z - side.z * dir.x;
        up.z = side.y * dir.x - side.x * dir.y;
        matFromAxes(axes.m[0], &side, &up, &dir);
        matInvRotateVec(axes.m[0], &dir.x);
        sub_1533E0(&m, (0.0f - dword_7B0CC0->unkFE4) * DEG);
        matRotateVec(&m, &dir);
        matRotateVec(&axes, &dir);
        dword_7B0CC0->unk334.x = dir.x;
        dword_7B0CC0->unk334.y = dir.y;
        dword_7B0CC0->unk334.z = dir.z;
    }
}

void sub_CAFB0(PlayerView *view, float a, float b, float c, float d, float e, float f, float g, float h, float i, float j, float k, float l)
{
    view->unk2E8.x = c;
    view->unk2E8.y = d;
    view->unk2E8.z = f;
    view->unk2F4 = e;
    view->unk2F8 = j;
    view->unk2FC = i;
    view->unk300 = k;
    view->unkFEC = a;
    view->unkFF0 = b;
    view->unkFE0 = g;
    view->unkFDC = h;
    view->unkFF4 = l;
}

void sub_CB060(PlayerView *v, int kind, float yaw, float pitch, float a, float b)
{
    ViewMove *m = &dword_4DD420[kind];
    v->unk2E8.x = m->unk08;
    v->unk2E8.y = m->unk0C;
    v->unk2E8.z = m->unk14;
    v->unk2F4 = m->unk10;
    v->unk2F8 = b;
    v->unk2FC = a;
    v->unk300 = m->unk18;
    v->unkFEC = m->unk00;
    v->unkFF0 = m->unk04;
    v->unkFF4 = m->unk1C;
    v->unkFE0 = yaw;
    v->unkFDC = pitch;
}

/* everybody leaves the vehicle, and one player's view takes the whole screen */
void sub_CB110(Player *p)
{
    int i;
    for (i = 0; i < g_numPlayers; i++) {
        Prop *prop = g_players[i].prop;
        Prop *seat = resolve(&prop->chr->unkC08);
        if (seat)
            sub_17C740(seat, prop, 0, 0);
    }
    if (byte_7DE455 == 10 && g_numPlayers > 1) {
        if (p->num == 0) {
            sub_55D90(&p->view->camera, 0, 0, dword_4E8CF0 - 1, dword_4E8CF4 - 1);
            if (g_players[1].view) {
                g_players[1].view->flags &= ~1;
                g_players[1].flags |= 2;
            }
        } else {
            sub_55D90(&p->view->camera, 0, 0, dword_4E8CF0 - 1, dword_4E8CF4 - 1);
            if (g_players[0].view) {
                g_players[0].view->flags &= ~1;
                g_players[0].flags |= 1;
            }
        }
        dword_7330D8 = 1 << p->num;
    }
}

/* and back to one view for each player */
void sub_CB240(void)
{
    if (byte_7DE455 == 10 && g_numPlayers > 1) {
        g_players[0].view->flags |= 1;
        sub_25A570(0, &g_players[0].view->camera);
        if (g_players[1].view) {
            g_players[1].view->flags |= 1;
            sub_25A570(1, &g_players[1].view->camera);
        }
        g_players[0].flags &= ~1;
        g_players[1].flags &= ~2;
        dword_7330D8 = 0;
    }
}

/* put the view at a place, room 0: look for it */
void sub_CB2E0(PlayerView *v, Vec3 *pos, int room)
{
    v->unk27C.x = v->unk288.x = v->unk304.x = pos->x;
    v->unk27C.y = v->unk288.y = v->unk304.y = pos->y;
    v->unk27C.z = v->unk288.z = v->unk304.z = pos->z;
    v->unk2E8.x = 0.0f;
    v->unk2E8.y = 0.0f;
    v->unk2E8.z = 0.0f;
    v->unkFD4 = 0.0f;
    v->unkFD8 = 0.0f;
    if (!room)
        v->room = v->room2 = sub_C3C50(pos, 0.1f, 0.1f);
    else
        v->room = v->room2 = room;
}

/* field of view depends on whether the screen is split */
float viewGetFov(PlayerView *v)
{
    if (v->camera.smallX == 0 && v->camera.smallY == 1)
        return 45.0f;
    return 55.0f;
}

/* the view follows an animation */
void sub_CB3E0(PlayerView *v, int anim, int flags)
{
    sub_C63F0(v, 27);
    sub_665A0();
    sub_CB110(g_players);
    v->unkFD0 = anim;
    v->unkFD4 = 0.0f;
    v->flags = (v->flags & 0xFE4FFFFF) | flags;
}

#define LEAVE(prop) if ((prop) && (prop)->player) (prop)->player->flags &= ~0x80

/* change the camera of a view */
void sub_CB450(PlayerView *v, CameraDef *camera, Prop *prop)
{
    CameraDef *old = (CameraDef *)v->unk26C;
    Vec3 at[2];
    int jump;
    if (!camera || (old == camera && !(camera->flags & 0x800)))
        return;
    V_OLD(v) = old;
    v->unk26C = (int *)camera;
    v->flags &= ~0x300;
    sub_C63F0(v, camera->type);
    v->flags &= ~0x1800;
    if (old) {
        if (camera->type == 13 || camera->type == 14 || camera->type == 15 || camera->type == 28) {
            if (old->type == 19)
                v->flags |= 0x1000;
        } else if (camera->type == 19)
            v->flags |= 0x800;
    }
    switch (camera->type) {
    case 0: {
        Player *player = prop->player;
        v->unk2A8 = prop;
        v->unk2AC = 0;
        sub_CB2E0(v, &player->unk0B4, player->unkF54);
        player->flags |= 0x80;
        dword_7330D4 = 0.0f;
        dword_7330C8 = 0.0f;
        break;
    }
    case 1:
        v->unk2A8 = 0;
        v->unk2AC = 0;
        v->flags &= ~0x184;
        LEAVE(prop);
        F32(v, 0xFE4) = 0.0f;
        v->unkFE8 = 0.0f;
        v->unk294.x = 0.0f;
        v->unk294.y = 0.0f;
        v->unk294.z = 0.0f;
        if (prop && prop->player) {
            FIELD(Vec3, v, 0x310).x = prop->player->unk0B4.x;
            FIELD(Vec3, v, 0x310).y = prop->player->unk0B4.y;
            FIELD(Vec3, v, 0x310).z = prop->player->unk0B4.z;
            at[1].x = v->unk27C.x - FIELD(Vec3, v, 0x310).x;
            at[1].y = v->unk27C.y - FIELD(Vec3, v, 0x310).y;
            at[1].z = v->unk27C.z - FIELD(Vec3, v, 0x310).z;
            sub_153CD0(&at[1], 0, &F32(prop->player, 0xFEC));
        }
        sub_CB060(v, 4, F32(prop->player, 0xFEC), 0.0f, 0.0f, 0.0f);
        break;
    case 30:
        v->unk2AC = 0;
        v->unk2A8 = prop;
        break;
    case 2: {
        Unit *unit = prop->unit;
        v->unk2A8 = 0;
        v->unk2AC = prop;
        at[0].x = prop->pos.x;
        at[0].y = prop->pos.y;
        at[0].z = prop->pos.z;
        sub_CB2E0(v, &at[0], unit->room);
        break;
    }
    case 31:
        v->unk2A8 = 0;
        v->unk2AC = prop;
        sub_37A6F0(prop, &at[1]);
        sub_CB2E0(v, &at[1], prop->roomNum);
        break;
    case 3:
        jump = sub_C7360(v);
        v->unk2A8 = 0;
        v->unk2AC = 0;
        LEAVE(prop);
        if (jump)
            sub_CB2E0(v, &camera->pos, 0);
        break;
    case 4:
        jump = sub_C7360(v);
        v->unk2A8 = 0;
        v->unk2AC = prop;
        if (prop->player)
            prop->player->flags &= ~0x80;
        if (jump)
            sub_CB2E0(v, &camera->pos, 0);
        break;
    case 13:
    case 14:
    case 15:
    case 28:
        jump = sub_C7360(v);
        v->unk2A8 = 0;
        v->unk2AC = prop;
        if (prop->player)
            prop->player->flags &= ~0x80;
        if (jump) {
            sub_C72D0(v, &at[0], 0);
            sub_CB2E0(v, &at[0], 0);
        }
        v->unk2B0.x = v->unk27C.x;
        v->unk2B0.y = v->unk27C.y;
        v->unk2B0.z = v->unk27C.z;
        v->unk2BC = v->room;
        break;
    case 16:
        v->unk2A8 = 0;
        v->unk2AC = 0;
        break;
    case 17:
        v->unkFB8 = 0;
        v->unk2A8 = 0;
        v->unk2AC = 0;
        LEAVE(prop);
        sub_C8540(v);
        break;
    case 24:
        v->unk2A8 = 0;
        v->unk2AC = 0;
        v->flags &= ~0x184;
        LEAVE(prop);
        F32(v, 0xFE4) = 0.0f;
        v->unkFE8 = 0.0f;
        v->unk294.x = 0.0f;
        v->unk294.y = 0.0f;
        v->unk294.z = 0.0f;
        if (prop && prop->player) {
            FIELD(Vec3, v, 0x310).x = prop->player->unk0B4.x;
            FIELD(Vec3, v, 0x310).y = prop->player->unk0B4.y;
            FIELD(Vec3, v, 0x310).z = prop->player->unk0B4.z;
        }
        break;
    case 32:
        v->unk2A8 = 0;
        v->unk2AC = prop;
        v->flags &= ~0x184;
        F32(v, 0xFE4) = 0.0f;
        v->unkFE8 = 0.0f;
        v->unk294.x = 0.0f;
        v->unk294.y = 0.0f;
        v->unk294.z = 0.0f;
        sub_CB2E0(v, &camera->pos, prop->roomNum);
        sub_247AC0(prop, &FIELD(Vec3, v, 0x310));
        sub_CB060(v, 3, 0.0f, -10.0f, 0.0f, 0.0f);
        if (v->flags & 0x10000)
            v->flags &= ~0x10000;
        break;
    case 25:                                        /* a curve of four points, from the eyes to behind the player */
        CURVE(v)[0].x = 0.0f;
        CURVE(v)[0].y = 0.4f;
        CURVE(v)[0].z = 1.0f;
        CURVE(v)[1].x = 0.0f;
        CURVE(v)[1].y = 0.0f;
        CURVE(v)[1].z = -0.666f;
        CURVE(v)[2].x = 0.0f;
        CURVE(v)[2].y = v->unkFF0;
        CURVE(v)[2].z = 0.0f - v->unkFEC;
        CURVE(v)[3].x = CURVE(v)[2].x;
        CURVE(v)[3].y = CURVE(v)[2].y + 0.5f;
        CURVE(v)[3].z = CURVE(v)[2].z + 0.4f;
        sub_CB2E0(v, &prop->player->unk0B4, 0);
        v->room = prop->player->unkF54;
        v->unk2A8 = 0;
        v->unk2AC = 0;
        F32(v, 0xFE4) = 0.0f;
        v->unkFE8 = 0.0f;
        v->unkFC8 = 0.0f;
        v->flags &= ~0x184;
        prop->player->flags &= ~0x80;
        break;
    case 26: {                                      /* and back */
        float x = v->unk27C.x - prop->player->unk0B4.x;
        float y = v->unk27C.y - prop->player->unk0B4.y;
        float z = v->unk27C.z - prop->player->unk0B4.z;
        CURVE(v)[3].x = 0.0f;
        CURVE(v)[3].y = 0.4f;
        CURVE(v)[3].z = 1.0f;
        CURVE(v)[2].x = 0.0f;
        CURVE(v)[2].y = 0.0f;
        CURVE(v)[2].z = -0.8f;
        CURVE(v)[1].x = 0.0f;
        CURVE(v)[1].y = y;
        CURVE(v)[1].z = 0.0f - fastSqrt(x * x + z * z);
        CURVE(v)[0].x = CURVE(v)[1].x;
        CURVE(v)[0].y = CURVE(v)[1].y + 1.0f;
        CURVE(v)[0].z = CURVE(v)[1].z + 0.4f;
        v->unkFC8 = 0.0f;
        v->unk2A8 = 0;
        v->unk2AC = 0;
        v->flags &= ~0x184;
        prop->player->flags &= ~0x80;
        break;
    }
    }
}

void sub_CBCF0(PlayerView *view, int mode, Prop *prop)
{
    sub_CB450(view, &dword_4DCB10[mode], prop);
}

/* glide back to the player's eyes in some seconds */
void sub_CBD10(PlayerView *v, Vec3 *pos, float seconds, Vec3 *dir, float fov)
{
    Vec3 to;
    int node = sub_23EF10();
    if (node != -1) {
        if (byte_7DE455 == 10 && g_numPlayers > 1)
            sub_25C440(dword_7B0C7C->num, sub_9CC40(node), 1, 0, 1);
        else
            sub_DA280(dword_7B0C7C->prop->chr, sub_9CC40(node), 1);
        pos->x = dword_7B0C7C->unk0A8;
        pos->y = dword_7B0C7C->unk0AC;
        pos->z = dword_7B0C7C->unk0B0;
        sub_153C60(&to, dword_7B0C7C->pitch, dword_7B0C7C->yaw);
    } else {
        to.x = dir->x;
        to.y = dir->y;
        to.z = dir->z;
    }
    sub_C63F0(dword_7B0CC0, 30);
    v->unk2C4.x = pos->x - v->unk27C.x;
    v->unk2C4.y = pos->y - v->unk27C.y;
    v->unk2C4.z = pos->z - v->unk27C.z;
    if (seconds > 0.0f) {
        float s = 1.0f / (dword_4E8CEC * seconds);
        v->unk2C4.x *= s;
        v->unk2C4.y *= s;
        v->unk2C4.z *= s;
    }
    v->unk2D8.x = to.x;
    v->unk2D8.y = to.y;
    v->unk2D8.z = to.z;
    v->unk2D0 = seconds;
    v->unk2D4 = 0.0f;
    v->unk2E4 = fov;
    v->wantedFov = viewGetFov(v);
    dword_7B0CC0->unk334.x = to.x;
    dword_7B0CC0->unk334.y = to.y;
    dword_7B0CC0->unk334.z = to.z;
    dword_7B0C7C->unk0C0 = to.x;
    dword_7B0C7C->unk0C4 = to.y;
    dword_7B0C7C->unk0C8 = to.z;
}

/* behind the player, turning slowly after a while */
void sub_CBFA0(void)
{
    Player *p = dword_7B0C7C;
    if (S32(p, 0xFE4) > (byte_7DE455 != 10 ? 60 : 40)) {
        float x = dword_7B0CC0->unk27C.x - p->unk0B4.x;
        float y = dword_7B0CC0->unk27C.y - p->unk0B4.y;
        float z = dword_7B0CC0->unk27C.z - p->unk0B4.z;
        float s = x * x + y * y + z * z;
        float side, yaw;
        if (!(absf(s) < 1.1920929e-7f))
            s = divSqrt(2.5f, s);
        side = dword_7B0CC0->unk294.z * x - dword_7B0CC0->unk294.x * z;
        yaw = MIN(s, 1.0f) * dword_4E794C * signOf(side) * 0.75f + F32(p, 0xFEC);
        F32(p, 0xFEC) = yaw;
        F32(p, 0xFEC) = yaw - (float)floor((yaw - -180.0f) * 0.0027777778f) * 360.0f;
    }
    if (F32(p, 0xFF0) < 18.0f)
        F32(p, 0xFF0) += dword_4E794C * 0.3f;
    sub_CB060(dword_7B0CC0, 4, F32(p, 0xFEC), F32(p, 0xFF0), 0.0f, 0.0f);
    sub_CA040();
}

void sub_CC170(CameraDef *camera, float seconds, Prop *prop)
{
    PlayerView *v;
    sub_CB450(dword_733108, camera, prop);
    v = dword_733108;
    v->flags |= 1;
    dword_7330B4 = seconds;
    dword_7330BC = seconds;
    v->unkFF8 = 0;
}

/* from the eyes to behind the player, or back: a curve, but not through walls */
void sub_CC1C0(Vec3 *dir, Vec3 *target)
{
    Prop *prop = dword_7B0C7C->prop, *seat;
    Chr *chr = prop->chr;
    int seatFlags = 0, flags, i, room;
    float dt, turn, yaw;
    ContactQuery query;
    Contact *c;
    Vec3 d, p[4];
    Mtx m;
    seat = 0;
    if (chr->unkC08) {
        Prop *slot = &g_props[chr->unkC08 >> 22];
        if (slot->id != chr->unkC08)
            chr->unkC08 = 0;
        else
            seat = slot;
    }
    if (!seat)
        seat = chr->unkC14;
    if (seat) {
        seatFlags = seat->flags & 0x60;
        seat->flags &= ~seatFlags;
    }
    dt = (1.0f / dword_4E8CEC) * dword_4E794C;
    if (dword_7B0CC0->unkFC8 < 1.0f)
        dword_7B0CC0->unkFC8 += (0.5f - absf(0.5f - dword_7B0CC0->unkFC8) + 0.2f) * dt * 1.8f;
    if (dword_7B0CC0->unkFC8 > 1.0f)
        dword_7B0CC0->unkFC8 = 1.0f;
    sub_153CD0((Vec3 *)&dword_7B0C7C->unk0C0, 0, &yaw);
    turn = dword_7B0CC0->unkFE8;
    turn = mathWrapDiff(turn, dword_7B0CC0->unkFE0, 0.0f, 360.0f) * dt + turn;
    dword_7B0CC0->unkFE8 = WRAP360(turn);
    turn = yaw + dword_7B0CC0->unkFE8;
    sub_153440(&m, WRAP360(turn) * DEG);
    for (i = 0; i < 4; i++) {
        p[i].x = CURVE(dword_7B0CC0)[i].x;
        p[i].y = CURVE(dword_7B0CC0)[i].y;
        p[i].z = CURVE(dword_7B0CC0)[i].z;
        matRotateVec(&m, &p[i]);
    }
    sub_154030(&d, dword_7B0CC0->unkFC8, &p[0], &p[1], &p[2], &p[3]);
    flags = prop->flags & 0x60;
    prop->flags &= ~0x60;
    query.first = 0;
    query.unk04 = 1;
    query.unk05 = 0;
    contactResetPool();
    if (sub_88CA0(dword_7B0C7C->unkF54, &dword_7B0C7C->unk0B4, &d, 0.1f, 0, &query, 120, 0x44000)) {
        c = contactAgainst(query.first, &d);
        if (c) {
            Vec3 at;
            at.x = c->normal.x * 0.101f;
            at.y = c->normal.y * 0.101f;
            at.z = c->normal.z * 0.101f;
            at.x += c->pos.x;
            at.y += c->pos.y;
            at.z += c->pos.z;
            d.x = at.x - dword_7B0C7C->unk0B4.x;
            d.y = at.y - dword_7B0C7C->unk0B4.y;
            d.z = at.z - dword_7B0C7C->unk0B4.z;
        }
    }
    prop->flags |= flags;
    if (seat)
        seat->flags |= seatFlags;
    dword_7B0CC0->unk27C.x = dword_7B0C7C->unk0B4.x + d.x;
    dword_7B0CC0->unk27C.y = dword_7B0C7C->unk0B4.y + d.y;
    dword_7B0CC0->unk27C.z = dword_7B0C7C->unk0B4.z + d.z;
    dir->x = 0.0f - d.x;
    dir->y = 0.0f - d.y;
    dir->z = 0.0f - d.z;
    dword_7B0CC0->unk334.x = dir->x;
    dword_7B0CC0->unk334.y = dir->y;
    dword_7B0CC0->unk334.z = dir->z;
    target->x = dword_7B0C7C->unk0B4.x;
    target->y = dword_7B0C7C->unk0B4.y;
    target->z = dword_7B0C7C->unk0B4.z;
    d.x = dword_7B0CC0->unk27C.x - dword_7B0CC0->unk288.x;
    d.y = dword_7B0CC0->unk27C.y - dword_7B0CC0->unk288.y;
    d.z = dword_7B0CC0->unk27C.z - dword_7B0CC0->unk288.z;
    room = sub_89BF0(dword_7B0CC0->room, &dword_7B0CC0->unk288, &d);
    if (room)
        dword_7B0CC0->room = room;
    if (dword_7B0CC0->unkFC8 >= 1.0f && dword_7B0C7C->state != 0x400) {
        if (dword_7B0CC0->unk218 == 25)
            sub_CB450(dword_7B0CC0, &dword_4DCB10[4], dword_7B0C7C->prop);
        else {
            sub_CB450(dword_7B0CC0, dword_4DCB10, dword_7B0C7C->prop);
            dword_7B0CC0->flags |= 4;
        }
    }
}

/* a view at rest; own: with the angle of its part of the screen */
void sub_CC720(PlayerView *v, int own)
{
    v->unk364.x = 0.0f;
    v->unk364.y = 1.0f;
    v->unk364.z = 0.0f;
    v->unk370.x = 1.0f;
    v->unk370.y = 0.0f;
    v->unk370.z = 0.0f;
    v->halfHeight = 1.0f;
    v->halfWidth = 1.0f;
    if (!own) {
        v->fov = 55.0f;
        v->wantedFov = 55.0f;
        v->zoomFov = 55.0f;
        v->widestFov = 55.0f;
        v->narrowestFov = 55.0f;
    } else {
        v->fov = viewGetFov(v);
        v->wantedFov = viewGetFov(v);
        v->zoomFov = viewGetFov(v);
        v->widestFov = viewGetFov(v);
        v->narrowestFov = viewGetFov(v);
    }
    v->unk2A8 = 0;
    v->unk2AC = 0;
    v->unk2E8.x = 0.0f;
    v->unk2E8.y = 0.0f;
    v->unk2E8.z = 0.0f;
    v->unk328.x = 0.0f;
    v->unk328.y = 0.0f;
    v->unk328.z = 1.0f;
    v->unk334.x = 0.0f;
    v->unk334.y = 0.0f;
    v->unk334.z = 1.0f;
    v->unk34C = 0.0f;
    v->unk350 = 0.0f;
    F32(v, 0x354) = 0.0f;
    v->unk340.x = 0.0f;
    v->unk340.y = 0.0f;
    v->unk340.z = 1.0f;
    v->shakeTime = 0.0f;
    v->shakeAmount = 0.0f;
    v->shakeType = 0.0f;
    v->recoilMove = 0.0f;
    v->recoilMoveKeep = 0.0f;
    v->recoilTurn = 0.0f;
    v->recoilTurnKeep = 0.0f;
    F32(v, 0x3B8) = 0.0f;
    v->unk3B4 = 0.0f;
    v->unkFF8 = 0;
    S32(v, 0x2C0) = 255;
}

/* a view as it is before a game: it belongs to its own number, in two lists */
static void sub_CC920(PlayerView *v)
{
    int num = v - g_views, i;
    S32(v, 0x200) = 0;
    v->mtx204 = 0;
    v->mtx208 = 0;
    v->mtx20C = 0;
    v->mtx210 = 0;
    sub_11D2C0(v);
    v->numRooms2 = 0;
    v->numRooms = 0;
    v->unk26C = 0;
    V_OLD(v) = 0;
    S32(v, 0x274) = 0;
    S32(v, 0x278) = 0;
    for (i = 0; i < 4; i++)
        U8(v, 0xDF6 + i) = num == i;
    for (i = 0; i < 6; i++)
        U8(v, 0xDFB + i) = num == i;
    U8(v, 0xDFA) = 0;
    U8(v, 0xE01) = 1;
    sub_CC720(v, 0);
}

/* a free view, or a new one */
PlayerView *sub_CCA10(int player)
{
    PlayerView *v = 0;
    int i;
    for (i = 0; i < g_numViews; i++)
        if (!(g_views[i].flags & 0x80000000))
            v = &g_views[i];
    if (!v && g_numViews < 6)
        v = &g_views[g_numViews++];
    if (!v)
        return 0;
    sub_CC920(v);
    v->flags = 0x80000011;
    if (player)
        v->flags = 0x80004013;
    return v;
}

void sub_CCA90(CameraDef *a, Prop *b) { sub_CB450(dword_733108, a, b); }

void sub_23EFE0(void);
void sub_11CE00(PlayerView *v);
void sub_2445C0(Prop *p, Vec3 *out);
extern int dword_6D613C;

/* the view of the player: where it stands, where it looks, and its matrices. Once from tick for each view */
/* NONMATCHING: 55 lines, 33 without registers and stack places, 20 bytes short. That the local vectors are float[3] is a lead from the symbols of TimeSplitters 2, another game of the same engine; the original's frame does not tell it from Vec3.
   0xCE5D9 to 0xCEB32: all five NORMALIZE load the field (or dir) first, ours the root; 0xCD9F3: the order of
   two loads. Guesses: that place and way are locals of EACH case, and the block of the keys in case 27; MAX for the divisor and 1.0f / dword_4E8CEC written out at both places were
   found by counting the locals in front of 0xCE56F: with one of them alone the squared length there takes its squares in another order.
   The arc cosine is stored late (0xCECD2: TO_FLOAT), sine and cosine are not.
   Differential test INCOMPLETE (seeds 1, 77, 5303: 358, 353 and 353 runs the same, none different, about half of the code executed); 100 made-up valid records the same, 1,608 of 1,750
   instructions, 8 of 8 planted mistakes seen. Earlier 1,000 records of its own were the same; 40 of the mistakes planted in it (60 records) were not seen */
void sub_CCAB0(void)
{
    Player *player = dword_7B0C7C;
    float up[3] = { 0.0f, 1.0f, 0.0f };
    float target[3] = { 0.0f, 0.0f, 0.0f };
    float at[3], dir[3];
    Mtx turn, back;
    int flip;
    float x, z;
    flip = 0;
    if (!dword_7B0CC0)
        return;
    dword_7B0CC0->mtx204 = (float *)((char *)dword_7B0CC0 + (dword_7B0CC0->unk200 << 6));
    dword_7B0CC0->mtx208 = (float *)((char *)dword_7B0CC0 + ((dword_7B0CC0->unk200 + 2) << 6));
    dword_7B0CC0->mtx20C = (float *)((char *)dword_7B0CC0 + ((dword_7B0CC0->unk200 + 4) << 6));
    dword_7B0CC0->mtx210 = (float *)((char *)dword_7B0CC0 + ((dword_7B0CC0->unk200 + 6) << 6));
    dword_7B0CC0->unk200 = 1 - dword_7B0CC0->unk200;
    dword_7B0CC0->flags &= ~0x8000;
    if (dword_7B0CE8 != 9)
        sub_C77C0(dword_4DCB08, dword_4DCB0C, ASPECT, dword_7B0CC0->fov);
    dword_7B0CC0->unk288.x = dword_7B0CC0->unk27C.x;
    dword_7B0CC0->unk288.y = dword_7B0CC0->unk27C.y;
    dword_7B0CC0->unk288.z = dword_7B0CC0->unk27C.z;
    dword_7B0CC0->unk340.x = dword_7B0CC0->unk334.x;
    dword_7B0CC0->unk340.y = dword_7B0CC0->unk334.y;
    dword_7B0CC0->unk340.z = dword_7B0CC0->unk334.z;
    if ((dword_7B0CC0->unk218 == 4 || dword_7B0CC0->unk218 == 19) && dword_7B0CC0->unk2AC->player)
        debugNull(dword_7B0CC0->unk2AC->player);
    switch (dword_7B0CE8) {
    case 9:
        sub_C95E0();
        break;
    case 4:
        dword_7B0CC0->unk27C.x = player->unk0B4.x;
        dword_7B0CC0->unk27C.y = player->unk0B4.y;
        dword_7B0CC0->unk27C.z = player->unk0B4.z;
        dword_7B0CC0->room2 = dword_7B0CC0->room;
        dword_7B0CC0->room = player->unkF54;
        break;
    case 5:
        sub_C8DD0();
        break;
    case 6:
        sub_C8EC0();
        break;
    case 7:
        if (dword_7B0CC0->unk2A8) {
            dword_7B0CC0->unk27C.x = dword_7B0CC0->unk2A8->pos.x - dword_7B0CC0->unk334.x * 2.5f;
            dword_7B0CC0->unk27C.y = dword_7B0CC0->unk2A8->pos.y - dword_7B0CC0->unk334.y * 2.5f;
            dword_7B0CC0->unk27C.z = dword_7B0CC0->unk2A8->pos.z - dword_7B0CC0->unk334.z * 2.5f;
            if (dword_7B0CC0->room)
                dword_7B0CC0->room2 = dword_7B0CC0->room;
            if (dword_7B0CC0->unk2A8->kind == 8) {
                dword_7B0CC0->unk27C.y += player->eyeHeight * 0.7f;
                dword_7B0CC0->unk334.x = dword_7B0CC0->unk2A8->pos.x - dword_7B0CC0->unk27C.x;
                dword_7B0CC0->unk334.y = player->eyeHeight * 0.5f + dword_7B0CC0->unk2A8->pos.y - dword_7B0CC0->unk27C.y;
                dword_7B0CC0->unk334.z = dword_7B0CC0->unk2A8->pos.z - dword_7B0CC0->unk27C.z;
            } else {
                dword_7B0CC0->unk334.x = dword_7B0CC0->unk2A8->pos.x - dword_7B0CC0->unk27C.x;
                dword_7B0CC0->unk334.y = dword_7B0CC0->unk2A8->pos.y - dword_7B0CC0->unk27C.y;
                dword_7B0CC0->unk334.z = dword_7B0CC0->unk2A8->pos.z - dword_7B0CC0->unk27C.z;
            }
            dword_7B0CC0->room = sub_C3C50(&dword_7B0CC0->unk27C, 1.0f, player->unk0A0);
        }
        break;
    case 8:
        dword_7B0CC0->room2 = dword_7B0CC0->room;
        dword_7B0CC0->room = player->unkF54;
        dword_7B0CC0->unk27C.x = dword_7B0D00.pos.x;
        dword_7B0CC0->unk27C.y = dword_7B0D00.pos.y;
        dword_7B0CC0->unk27C.z = dword_7B0D00.pos.z;
        dword_7B0CC0->unk334.x = dword_7B0D00.at.x - dword_7B0D00.pos.x;
        dword_7B0CC0->unk334.y = dword_7B0D00.at.y - dword_7B0D00.pos.y;
        dword_7B0CC0->unk334.z = dword_7B0D00.at.z - dword_7B0D00.pos.z;
        dword_7B0CC0->mtx204[12] = dword_7B0D00.unk18;
        dword_7B0CC0->mtx204[13] = dword_7B0D00.unk1C;
        break;
    default:
        switch (dword_7B0CC0->unk218) {
        case 0:
            dword_7B0CC0->room2 = dword_7B0CC0->room;
            dword_7B0CC0->unk27C.x = player->unk0B4.x;
            dword_7B0CC0->unk27C.y = player->unk0B4.y;
            dword_7B0CC0->unk27C.z = player->unk0B4.z;
            dword_7B0CC0->room = player->unkF54;
            dword_7B0CC0->unk334.x = player->unk0C0;
            dword_7B0CC0->unk334.y = player->unk0C4;
            dword_7B0CC0->unk334.z = player->unk0C8;
            dword_7B0CC0->unk2A8 = player->prop;
            break;
        case 30: {
            float t;
            dword_7B0CC0->room2 = dword_7B0CC0->room;
            dword_7B0CC0->unk2D4 += (1.0f / dword_4E8CEC) * dword_4E794C;
            if (dword_7B0CC0->unk2D0 == 0.0f || (t = dword_7B0CC0->unk2D4 / dword_7B0CC0->unk2D0) >= 1.0f)
                t = 1.0f;
            dword_7B0CC0->unk334.x += (dword_7B0CC0->unk2D8.x - dword_7B0CC0->unk334.x) * t;
            dword_7B0CC0->unk334.y += (dword_7B0CC0->unk2D8.y - dword_7B0CC0->unk334.y) * t;
            dword_7B0CC0->unk334.z += (dword_7B0CC0->unk2D8.z - dword_7B0CC0->unk334.z) * t;
            player->unk0C0 = dword_7B0CC0->unk334.x;
            player->unk0C4 = dword_7B0CC0->unk334.y;
            player->unk0C8 = dword_7B0CC0->unk334.z;
            sub_153CD0((Vec3 *)&player->unk0C0, &player->pitch, &player->yaw);
            dword_7B0CC0->fov = (viewGetFov(dword_7B0CC0) - dword_7B0CC0->unk2E4) * t + dword_7B0CC0->unk2E4;
            dword_7B0CC0->unk27C.x += dword_7B0CC0->unk2C4.x;
            dword_7B0CC0->unk27C.y += dword_7B0CC0->unk2C4.y;
            dword_7B0CC0->unk27C.z += dword_7B0CC0->unk2C4.z;
            dword_7B0CC0->room = player->unkF54;
            if (t >= 1.0f)
                sub_23EFE0();
            break;
        }
        case 20: {
            EntryView *entry = &dword_7B0C7C->entry;
            if (entry->state == 1) {
                dword_7B0CC0->room2 = dword_7B0CC0->room;
                dword_7B0CC0->room = entry->room;
                dword_7B0CC0->unk2A8 = 0;
                dword_7B0CC0->unk27C.x = entry->pos.x;
                dword_7B0CC0->unk27C.y = entry->pos.y;
                dword_7B0CC0->unk27C.z = entry->pos.z;
                dword_7B0CC0->unk334.x = entry->dir.x;
                dword_7B0CC0->unk334.y = entry->dir.y;
                dword_7B0CC0->unk334.z = entry->dir.z;
                if (entry->time > 10.0f) {
                    entry->state = 2;
                    sub_C63F0(dword_7B0CC0, 0);
                }
            } else if (entry->state == 2) {
                dword_7B0CC0->room2 = dword_7B0CC0->room;
                dword_7B0CC0->unk27C.x = player->unk0B4.x;
                dword_7B0CC0->unk27C.y = player->unk0B4.y;
                dword_7B0CC0->unk27C.z = player->unk0B4.z;
                dword_7B0CC0->room = player->unkF54;
                dword_7B0CC0->unk334.x = player->unk0C0;
                dword_7B0CC0->unk334.y = player->unk0C4;
                dword_7B0CC0->unk334.z = player->unk0C8;
                dword_7B0CC0->unk2A8 = player->prop;
            }
            entry->time += (1.0f / dword_4E8CEC) * dword_4E794C;
            break;
        }
        case 1:
            sub_CBFA0();
            break;
        case 29:
            sub_C9470();
            break;
        case 2: {
            float pos[3], way[3];
            Mtx m;
            sub_2445C0(dword_7B0CC0->unk2AC, (Vec3 *)pos);
            way[0] = pos[0] - dword_7B0CC0->unk27C.x;
            way[1] = pos[1] - dword_7B0CC0->unk27C.y;
            way[2] = pos[2] - dword_7B0CC0->unk27C.z;
            dword_7B0CC0->room2 = dword_7B0CC0->room;
            dword_7B0CC0->room = sub_888A0(&dword_7B0CC0->unk27C, dword_7B0CC0->room, (Vec3 *)way, 0);
            dword_7B0CC0->unk27C.x = pos[0];
            dword_7B0CC0->unk27C.y = pos[1];
            dword_7B0CC0->unk27C.z = pos[2];
            {
                Unit *unit = dword_7B0CC0->unk2AC->data;

                matFromEuler(&m, (dword_7B0CC0->unk2AC->unk0C0 + unit->unk1C) * DEG,
                    (unit->unk24 + dword_7B0CC0->unk2AC->heading) * DEG,
                    (dword_7B0CC0->unk2AC->unk0C8 + unit->unk2C) * DEG);
            }
            dword_7B0CC0->unk334.x = m.m[2][0];
            dword_7B0CC0->unk334.y = m.m[2][1];
            dword_7B0CC0->unk334.z = m.m[2][2];
            break;
        }
        case 31: {
            float pos[3], way[3];
            Prop *prop = dword_7B0CC0->unk2AC;
            if (!prop || (prop->flags & 0x80000000) || prop->kind != 8 || !prop->obj)
                return;
            sub_37A6F0(prop, (Vec3 *)pos);
            way[0] = pos[0] - dword_7B0CC0->unk27C.x;
            way[1] = pos[1] - dword_7B0CC0->unk27C.y;
            way[2] = pos[2] - dword_7B0CC0->unk27C.z;
            dword_7B0CC0->room2 = dword_7B0CC0->room;
            dword_7B0CC0->room = sub_888A0(&dword_7B0CC0->unk27C, dword_7B0CC0->room, (Vec3 *)way, 0);
            dword_7B0CC0->unk27C.x = pos[0];
            dword_7B0CC0->unk27C.y = pos[1];
            dword_7B0CC0->unk27C.z = pos[2];
            sub_3797B0(dword_7B0CC0->unk2AC, &dword_7B0CC0->unk334);
            break;
        }
        case 27: {                                  /* the camera of an animation */
            AnimHeader *anim = g_animHeaders[g_animIndex[dword_7B0CC0->unkFD0]];
            int last = anim->numKeys - 1;
            int room = dword_7B0CC0->room;
            float before = dword_7B0CC0->unkFD4;
            float end = last * (1.0f / dword_4E8CEC);
            if ((U8(anim, 8) & 2) && dword_70E164)
                dword_7B0CC0->unkFD4 = dword_70E164->unk08;
            else
                dword_7B0CC0->unkFD4 += (1.0f / dword_4E8CEC) * dword_4E794C;
            if (dword_4E7944 && before != dword_7B0CC0->unkFD4) {
                float frame, s, t, fov;
                float pos[3];
                TrackKey from, to;
                Quat rot;
                Mtx m;
                int i, j;
                if (g_animFlags[g_animIndex[dword_7B0CC0->unkFD0]] & 1) {
                    if (padGetButtons(dword_7B0C7C->num) & dword_7B0C7C->controls.button[2]) {
                        if (!(dword_7B0CC0->flags & 0x100000)) {
                            dword_7B0CC0->unkFD4 = end;
                            if (!(U8(anim, 8) & 2) || !dword_70E164) {
                                if (dword_7B0CC0->flags & 0x800000)
                                    sub_CBD10(dword_7B0C7C->view, &dword_7B0C7C->unk0B4, 0.0f, &dword_7B0CC0->unk334, viewGetFov(dword_7B0CC0));
                                else
                                    sub_CBD10(dword_7B0C7C->view, &dword_7B0C7C->unk0B4, 0.5f, &dword_7B0CC0->unk334, viewGetFov(dword_7B0CC0));
                            }
                        }
                        dword_7B0CC0->flags |= 0x200000;
                        break;
                    }
                    if (dword_7B0CC0->unkFD4 > end)
                        dword_7B0CC0->unkFD4 = 0.0f;
                } else if (dword_7B0CC0->unkFD4 > end) {
                    dword_7B0CC0->unkFD4 = end;
                    if (!(U8(anim, 8) & 2) || !dword_70E164) {
                        if (dword_7B0CC0->flags & 0x800000)
                            sub_CBD10(dword_7B0C7C->view, &dword_7B0C7C->unk0B4, 0.0f, &dword_7B0CC0->unk334, viewGetFov(dword_7B0CC0));
                        else
                            sub_CBD10(dword_7B0C7C->view, &dword_7B0C7C->unk0B4, 0.5f, &dword_7B0CC0->unk334, viewGetFov(dword_7B0CC0));
                        dword_7B0CC0->flags |= 0x200000;
                        break;
                    }
                }
                frame = dword_7B0CC0->unkFD4 * dword_4D1994;
                i = (int)frame;
                j = i + dword_4E7944;
                t = (frame - i) / MAX(dword_4E794C, 1.0f);
                s = 1.0f - t;
                if (i >= last)
                    i = last;
                if (j >= last)
                    j = last;
                sub_59110(anim, 0, i, &from, 1.0f);
                sub_59110(anim, 0, j, &to, 1.0f);
                if (vecDistance(&from.pos, &to.pos) > 0.1f) {
                    if (t < 0.5f) {
                        t = 0.0f;
                        s = 1.0f;
                    } else {
                        t = 1.0f;
                        s = 0.0f;
                    }
                }
                pos[0] = from.pos.x * s + to.pos.x * t;
                pos[1] = from.pos.y * s + to.pos.y * t;
                pos[2] = from.pos.z * s + to.pos.z * t;
                fov = F32(&from, 0x1C) * s + F32(&to, 0x1C) * t;
                sub_150960(&from.rot.x, &to.rot.x, t, &rot.x);
                quatToMatrix(m.m[0], &rot.x);
                dword_7B0CC0->room = sub_C3C50((Vec3 *)pos, 0.1f, 0.1f);
                if (!dword_7B0CC0->room)
                    dword_7B0CC0->room = dword_7B0CC0->room2;
                if (dword_79094C == 17 && dword_7B0CC0->room == 80)
                    dword_7B0CC0->room = 81;
                dword_7B0CC0->room2 = room;
                dword_7B0CC0->unk27C.x = pos[0];
                dword_7B0CC0->unk27C.y = pos[1];
                dword_7B0CC0->unk27C.z = pos[2];
                dword_7B0CC0->unk364.x = m.m[1][0];
                dword_7B0CC0->unk364.y = m.m[1][1];
                dword_7B0CC0->unk364.z = m.m[1][2];
                dword_7B0CC0->unk334.x = m.m[0][0];
                dword_7B0CC0->unk334.y = m.m[0][1];
                dword_7B0CC0->unk334.z = m.m[0][2];
                up[0] = dword_7B0CC0->unk364.x;
                up[1] = dword_7B0CC0->unk364.y;
                up[2] = dword_7B0CC0->unk364.z;
                if (dword_7B0CC0->flags & 0x1000000) {
                    dword_7B0CC0->fov = viewGetFov(dword_7B0CC0);
                    dword_7B0CC0->wantedFov = dword_7B0CC0->fov;
                } else {
                    float angle = FOV_OF_LENS(fov);
                    if (sub_3C420())
                        angle *= 0.79f;
                    dword_7B0CC0->fov = angle;
                    dword_7B0CC0->wantedFov = angle;
                }
            } else {
                up[0] = dword_7B0CC0->unk364.x;
                up[1] = dword_7B0CC0->unk364.y;
                up[2] = dword_7B0CC0->unk364.z;
            }
            sub_C77C0(dword_4DCB08, dword_4DCB0C, ASPECT, dword_7B0CC0->fov);
            break;
        }
        case 3: {
            CameraDef *c = (CameraDef *)dword_7B0CC0->unk26C;
            if (dword_7B0C7C && dword_7B0C7C->state == 0x2000) {    /* the player can move it from little with the right stick */
                Player *p = dword_7B0C7C;
                float right, forward, yaw, pitch, x, z;
                float to[3];
                c = (CameraDef *)p->view->unk26C;
                right = sub_42970(p->num, 3);
                forward = sub_42970(p->num, 4);
                if (forward < 0.0f)
                    forward = 0.0f;
                sub_153CD0(&CAMERA_VEC(c, 4), &pitch, &yaw);
                x = (float)sin((yaw - 90.0f) * DEG);
                z = (float)cos((yaw - 90.0f) * DEG);
                yaw -= right * 10.0f;
                pitch += forward * 0.5f;
                sub_153C60(&CAMERA_VEC(c, 5), pitch, yaw);
                CAMERA_VEC(c, 6).x += (CAMERA_VEC(c, 5).x - CAMERA_VEC(c, 6).x) * 0.07f;
                CAMERA_VEC(c, 6).y += (CAMERA_VEC(c, 5).y - CAMERA_VEC(c, 6).y) * 0.07f;
                CAMERA_VEC(c, 6).z += (CAMERA_VEC(c, 5).z - CAMERA_VEC(c, 6).z) * 0.07f;
                to[0] = x * right * 0.4f + CAMERA_VEC(c, 0).x;
                to[1] = forward * 0.3f + CAMERA_VEC(c, 0).y;
                to[2] = z * right * 0.4f + CAMERA_VEC(c, 0).z;
                CAMERA_VEC(c, 1).x = to[0];
                CAMERA_VEC(c, 1).y = to[1];
                CAMERA_VEC(c, 1).z = to[2];
                CAMERA_VEC(c, 2).x += (CAMERA_VEC(c, 1).x - CAMERA_VEC(c, 2).x) * 0.07f;
                CAMERA_VEC(c, 2).y += (CAMERA_VEC(c, 1).y - CAMERA_VEC(c, 2).y) * 0.07f;
                CAMERA_VEC(c, 2).z += (CAMERA_VEC(c, 1).z - CAMERA_VEC(c, 2).z) * 0.07f;
                sub_C73C0(&CAMERA_VEC(c, 2), dword_7B0CC0);
                dword_7B0CC0->unk334.x = CAMERA_VEC(c, 6).x;
                dword_7B0CC0->unk334.y = CAMERA_VEC(c, 6).y;
                dword_7B0CC0->unk334.z = CAMERA_VEC(c, 6).z;
            } else {
                sub_C73C0(&CAMERA_VEC(c, 0), dword_7B0CC0);
                dword_7B0CC0->unk334.x = CAMERA_VEC(c, 4).x;
                dword_7B0CC0->unk334.y = CAMERA_VEC(c, 4).y;
                dword_7B0CC0->unk334.z = CAMERA_VEC(c, 4).z;
            }
            break;
        }
        case 4: {
            float pos[3];
            CameraDef *c = (CameraDef *)dword_7B0CC0->unk26C;
            if (dword_7B0CC0->cameraDef->flags & 0x2000)
                cameraTarget((Vec3 *)pos, dword_7B0CC0->cameraDef, dword_7B0CC0->unk2AC);
            else
                sub_C6440(dword_7B0CC0->unk2AC, (Vec3 *)pos);
            sub_C73C0(&CAMERA_VEC(c, 0), dword_7B0CC0);
            dword_7B0CC0->unk334.x = pos[0] - dword_7B0CC0->unk27C.x;
            dword_7B0CC0->unk334.y = pos[1] - dword_7B0CC0->unk27C.y;
            dword_7B0CC0->unk334.z = pos[2] - dword_7B0CC0->unk27C.z;
            break;
        }
        case 13:
        case 14:
        case 15:
        case 28: {
            int ticks;
            float way[3];
            dword_7B0CC0->unk27C.x = dword_7B0CC0->unk2B0.x;
            dword_7B0CC0->unk27C.y = dword_7B0CC0->unk2B0.y;
            dword_7B0CC0->unk27C.z = dword_7B0CC0->unk2B0.z;
            dword_7B0CC0->room = dword_7B0CC0->unk2BC;
            sub_C72D0(dword_7B0CC0, (Vec3 *)target, (Vec3 *)at);
            ticks = sub_C73C0((Vec3 *)target, dword_7B0CC0);
            if (!ticks)
                dword_7B0CC0->flags &= ~0x1000;
            if (((CameraDef *)dword_7B0CC0->unk26C)->flags & 0x80) {
                PlayerView *v = dword_7B0CC0;
                sub_C6440(v->unk2AC, (Vec3 *)at);
                way[0] = at[0] - v->unk27C.x;
                way[1] = at[1] - v->unk27C.y;
                way[2] = at[2] - v->unk27C.z;
            } else {
                way[0] = at[0] - target[0];
                way[1] = at[1] - target[1];
                way[2] = at[2] - target[2];
            }
            sub_C7610((Vec3 *)way, ticks);
            dword_7B0CC0->unk2B0.x = dword_7B0CC0->unk27C.x;
            dword_7B0CC0->unk2B0.y = dword_7B0CC0->unk27C.y;
            dword_7B0CC0->unk2B0.z = dword_7B0CC0->unk27C.z;
            dword_7B0CC0->unk2BC = dword_7B0CC0->room;
            break;
        }
        case 17:
            sub_C8920();
            break;
        case 24:
        case 32:
            sub_CA040();
            break;
        case 25:
        case 26:
            sub_CC1C0((Vec3 *)dir, (Vec3 *)at);
            break;
        }
        break;
    }
    dir[0] = dword_7B0CC0->unk334.x;
    dir[1] = dword_7B0CC0->unk334.y;
    dir[2] = dword_7B0CC0->unk334.z;
    x = dir[0];
    z = dir[2];
    if (absf(dword_7B0CC0->unk34C) > 0.001f || absf(dword_7B0CC0->unk350) > 0.001f) {   /* the player looks aside */
        sub_153440(&back, -(float)atan2(dir[0], dir[2]));
        matTransformPoint(&back, (Vec3 *)dir);
        sub_1533E0(&turn, (dword_7B0CC0->unk350 * -45.0f) * DEG);
        matTransformPoint(&turn, (Vec3 *)dir);
        sub_153440(&turn, (dword_7B0CC0->unk34C * -45.0f) * DEG);
        matTransformPoint(&turn, (Vec3 *)dir);
        sub_1530E0(&turn, &back);
        matTransformPoint(&turn, (Vec3 *)dir);
        if ((absf(x) >= absf(z) && ((x >= 0.0f && dir[0] <= 0.0f) || (x <= 0.0f && dir[0] >= 0.0f)))
            || (absf(x) < absf(z) && ((z >= 0.0f && dir[2] <= 0.0f) || (z <= 0.0f && dir[2] >= 0.0f)))) {
            if (dir[0] == 0.0f && dir[2] == 0.0f) {
                dir[0] = x >= 0.0f ? 1.1920929e-7f : -1.1920929e-7f;
                dir[2] = z >= 0.0f ? 1.1920929e-7f : -1.1920929e-7f;
            } else
                flip = 1;
        }
    }
    dword_7B0CC0->unk358.x = dir[0];
    dword_7B0CC0->unk358.y = dir[1];
    dword_7B0CC0->unk358.z = dir[2];
    dword_7B0CC0->unk328.x = dword_7B0CC0->unk334.x + dword_7B0CC0->unk27C.x;
    dword_7B0CC0->unk328.y = dword_7B0CC0->unk334.y + dword_7B0CC0->unk27C.y;
    dword_7B0CC0->unk328.z = dword_7B0CC0->unk334.z + dword_7B0CC0->unk27C.z;
    if (dword_7B0CE8 == 9) {
        if (dword_6D613C) {
            dword_7B0CC0->unk364.x = up[0];
            dword_7B0CC0->unk364.y = up[1];
            dword_7B0CC0->unk364.z = up[2];
        }
        dword_7B0CC0->unk370.x = dword_7B0CC0->unk364.y * dir[2] - dword_7B0CC0->unk364.z * dir[1];
        dword_7B0CC0->unk370.y = dword_7B0CC0->unk364.z * dir[0] - dword_7B0CC0->unk364.x * dir[2];
        dword_7B0CC0->unk370.z = dword_7B0CC0->unk364.x * dir[1] - dword_7B0CC0->unk364.y * dir[0];
        NORMALIZE(dword_7B0CC0->unk370.x, dword_7B0CC0->unk370.y, dword_7B0CC0->unk370.z);
    } else {
        if (dword_7B0CC0->flags & 0x10000) {
            dir[0] = dword_7B0CC0->unk334.x;
            dir[1] = dword_7B0CC0->unk334.y;
            dir[2] = dword_7B0CC0->unk334.z;
        } else {
            NORMALIZE(dir[0], dir[1], dir[2]);
            if (absf(dir[0] * up[0] + dir[1] * up[1] + dir[2] * up[2]) >= 1.0f) {
                up[0] = dir[1] * dword_7B0CC0->unk370.z - dir[2] * dword_7B0CC0->unk370.y;
                up[1] = dir[2] * dword_7B0CC0->unk370.x - dir[0] * dword_7B0CC0->unk370.z;
                up[2] = dir[0] * dword_7B0CC0->unk370.y - dir[1] * dword_7B0CC0->unk370.x;
            }
            dword_7B0CC0->unk370.x = up[1] * dir[2] - up[2] * dir[1];
            dword_7B0CC0->unk370.y = up[2] * dir[0] - up[0] * dir[2];
            dword_7B0CC0->unk370.z = up[0] * dir[1] - up[1] * dir[0];
            NORMALIZE(dword_7B0CC0->unk370.x, dword_7B0CC0->unk370.y, dword_7B0CC0->unk370.z);
            dword_7B0CC0->unk364.x = dir[1] * dword_7B0CC0->unk370.z - dir[2] * dword_7B0CC0->unk370.y;
            dword_7B0CC0->unk364.y = dir[2] * dword_7B0CC0->unk370.x - dir[0] * dword_7B0CC0->unk370.z;
            dword_7B0CC0->unk364.z = dir[0] * dword_7B0CC0->unk370.y - dir[1] * dword_7B0CC0->unk370.x;
            NORMALIZE(dword_7B0CC0->unk364.x, dword_7B0CC0->unk364.y, dword_7B0CC0->unk364.z);
        }
        if (flip) {
            dword_7B0CC0->unk364.x = 0.0f - dword_7B0CC0->unk364.x;
            dword_7B0CC0->unk364.y = 0.0f - dword_7B0CC0->unk364.y;
            dword_7B0CC0->unk364.z = 0.0f - dword_7B0CC0->unk364.z;
            dword_7B0CC0->unk370.x = 0.0f - dword_7B0CC0->unk370.x;
            dword_7B0CC0->unk370.y = 0.0f - dword_7B0CC0->unk370.y;
            dword_7B0CC0->unk370.z = 0.0f - dword_7B0CC0->unk370.z;
        }
        if (dword_4E7944 > 0)
            sub_C79C0((Vec3 *)dir);
    }
    NORMALIZE(dword_7B0CC0->unk334.x, dword_7B0CC0->unk334.y, dword_7B0CC0->unk334.z);
    matLookAlong(dword_7B0CC0->mtx208, dword_7B0CC0->unk27C.x, dword_7B0CC0->unk27C.y, dword_7B0CC0->unk27C.z,
        dir[0], dir[1], dir[2], dword_7B0CC0->unk364.x, dword_7B0CC0->unk364.y, dword_7B0CC0->unk364.z);
    matMul(dword_7B0CC0->mtx20C, dword_7B0CC0->mtx208, dword_7B0CC0->mtx204);
    matInvertAffine(dword_7B0CC0->mtx210, dword_7B0CC0->mtx208);
    dword_7B0CC0->unk268 = (float)dword_7E71C8->height / (float)dword_4E8CF4;
    if (dword_7B0CC0->flags & 0x400) {              /* how fast the picture changes, 0 to 1 */
        float way[3];
        float moved, dot, turned;

        way[0] = dword_7B0CC0->unk27C.x - dword_7B0CC0->unk288.x;
        way[1] = dword_7B0CC0->unk27C.y - dword_7B0CC0->unk288.y;
        way[2] = dword_7B0CC0->unk27C.z - dword_7B0CC0->unk288.z;
        moved = way[0] * way[0] + way[1] * way[1] + way[2] * way[2];
        dot = dword_7B0CC0->unk340.x * dword_7B0CC0->unk334.x + dword_7B0CC0->unk340.y * dword_7B0CC0->unk334.y
            + dword_7B0CC0->unk340.z * dword_7B0CC0->unk334.z;
        if (absf(dot) < 0.999999f)
            turned = absf(TO_FLOAT(acos(dot)));
        else
            turned = 0.0f;
        dword_7B0CC0->unk3B4 = turned * 23.0f + moved * 100.0f;
        if (dword_7B0CC0->unk3B4 > 1.0f)
            dword_7B0CC0->unk3B4 = 1.0f;
    }
    sub_11CE00(dword_7B0CC0);
    dword_7B0CC0->flags |= 0x420;
}

/* make the extra view of 256 by 256 */
void sub_CEDE0(void)
{
    if (!dword_733108 && !(g_gameFlags & 0x20000000) && dword_79094C != 100) {
        PlayerView *v = sub_CCA10(0);
        dword_733108 = v;
        if (v) {
            sub_C63F0(v, 3);
            sub_CB450(v, &dword_4DD360, 0);
            v = dword_733108;
            v->flags &= ~1;
            sub_55E40(&v->camera, dword_4D1920 + 8355841.0f, 0.0f - (dword_4D1920 + 8355841.0f), 256.0f);
            sub_18730(256, 256, dword_733108, &dword_73308C);
        }
    }
    dword_7330B4 = 0.0f;
    dword_7330BC = 0.0f;
}

void sub_CEED0(CameraDef *camera, float seconds)
{
    PlayerView *v = dword_733108;
    if (v && dword_7330BC <= 0.0f) {
        sub_CB450(v, camera, 0);
        v = dword_733108;
        v->flags |= 1;
        dword_7330B4 = seconds;
        dword_7330BC = seconds;
        v->unkFF8 = 0;
    }
}

/* give a player the gun to begin with */
void sub_CEF30(Player *p)
{
    Chr *chr = p->prop->data;
    int item = 0;
    if ((g_gameFlags & 0x40) || (g_gameFlags & 0x8000000))
        item = gameModeGetCurrentDef()->starts[p->controller].item;
    if (!item && (g_gameFlags & 0x400)) {
        IdSet *set = sub_6BD30();
        if (set->count > 0 && set->item[0] > 0 && !(dword_4FA128[set->item[0]].flags & 0x10))
            item = set->item[0];
        if (set->count > 0 && set->item[0] > 0 && (dword_4FA128[set->item[0]].flags & 0x10)) {
            sub_1C1D90(chr, set->item[0]);
            sub_1BFAA0(chr, set->item[0]);
        }
    }
    if (!item && !(g_gameFlags & 0x2000))
        item = 1;
    if (dword_79094C == 100 && byte_7DE455 == 10 && !p->num)
        item = 56;
    if (item > 0 && item < 70) {
        if (((g_gameFlags & 0x40) || (g_gameFlags & 0x8000000)) && gameModeGetCurrentDef()->starts[p->controller].item)
            sub_1C1A90(chr, item, gameModeGetCurrentDef()->starts[p->controller].ammo);
        else
            sub_1C1D90(chr, item);
        sub_1BFAA0(chr, item);
        sub_1BA130(chr, item);
    }
}

/* the path node a player starts at, or -1 */
int sub_CF060(Player *p)
{
    Chr *chr = p->prop->data;
    int node = -1;
    if ((g_gameFlags & 0x40) || (g_gameFlags & 0x8000000)) {
        int id = gameModeGetCurrentDef()->starts[p->controller].node;
        if (id >= 0)
            node = sub_9CC40(id);
    }
    if (node == -1) {
        if (netIsActive() && p->unk1504 != 0x7FFFFFFF) {
            node = p->unk1504;
            p->unk1504 = 0x7FFFFFFF;
        } else if (dword_6B988C) {
            node = syncRand() % dword_7B6664;
        } else if (byte_7DE456 == 11 && (dword_7B0C7C->flags & 0x1000)) {
            if (dword_7DE4A0 < 0)
                node = chr->node;
            else
                node = g_chrs[dword_7DE4A0].node;
            dword_7B0C7C->flags &= ~0x1000;
        } else if (byte_7DE455 == 10) {
            LevelSetup *setup = sub_6A850(dword_79094C);
            int n = p->num, i;
            if (sub_25EE60(0)) {
                node = sub_25EC30(p->num);
            } else {
                for (i = 0; i < setup->numStarts; i++) {
                    if (sub_6B2B0(setup->starts[i].filter) && n-- == 0) {
                        node = sub_9CC40(setup->starts[i].nodeId);
                        break;
                    }
                }
            }
        } else
            node = sub_6C600(p->prop->data);
    }
    return node;
}

float sub_CF200(Player *player, int axis)
{
    if (S32(&player->controls, axis * 4))
        return sub_42970(player->num, S32(&player->controls, axis * 4));
    return 0.0f;
}

/* the buttons of a player, from the number of a layout or the player's own */
void sub_CF2D0(Player *p)
{
    PlayerSettings *s = p->settings;
    int layout;
    if (s)
        layout = s->layout;
    else
        layout = 2;
    if (layout)
        sub_2588B0(layout, &p->controls);
    else
        p->controls = s->custom;
}
