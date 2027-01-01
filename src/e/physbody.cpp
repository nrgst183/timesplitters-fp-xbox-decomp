/* Physics: rigid bodies, joints, contacts, and the timers next to them (0x1654A0-0x172C0F). One file in the original: its functions
   share static variables and lie in address order. C++: 0x16A2F0 matches only when it is compiled as C++, and 0x165B90 needs the
   inline float versions of sin and cos from the C++ <math.h>. */
#include <float.h>
#include <math.h>
#include <string.h>
extern "C" {
#include "cpu.h"
#include "system.h"
#include "physics.h"
#include "actors.h"
#include "maths.h"
#include "sound.h"
#include "weapons.h"
#include "rooms.h"
#include "game.h"
#include "surface.h"
#include "capsule.h"
#include "effects.h"
#include "random.h"
#include "scenes.h"
#include "vecCross.h"
}

#define MIN(a, b) ((a) < (b) ? (a) : (b))

extern "C" {

static Body *dword_74C458;
static Joint *dword_74C464;
static Prop **dword_74C46C;                 /* prop of each body */
static unsigned int *dword_74C480;          /* handles */
static unsigned int *dword_74C494;          /* tick a body was handed out */
static unsigned short *dword_74C488;        /* free slots */
static unsigned short *dword_74C498;        /* joints with an active body */
static char *dword_74C48C;                  /* 32 bytes for each body */
static unsigned short word_74C454;          /* number in dword_74C498 */
static unsigned short word_74C470;          /* joints in use */
static unsigned short dword_74C49C[2];      /* [0]: bodies besides the 96 fixed slots */
static int dword_74C410;                    /* timers in use */
static int dword_74C450;
static Contact *dword_74C468, *dword_74C478;
static Prop **dword_74C484;                 /* props and records of 16 bytes, dword_74C490 of at most dword_74C47C */
static BodyPush *dword_74C474;
static int dword_74C47C, dword_74C490;
static short word_74C45C[3];                /* next free slot of each kind */

extern int dword_7DE318, dword_4E8CEC;
static int dword_4E826C = -1;               /* free contact records */
extern struct { int count; Shape *shape; } dword_51C088[26];

/* something that runs after a delay (kind 0) or again and again (1); 2 = finished */
typedef struct Timer {
    int   kind;
    int   left;
    int   last;
    float period;
    int   arg;
    void (*func)(int);
} Timer;
extern Timer dword_7A20E0[75];

void sub_2572A0(Prop *prop, int);
void sub_1747D0(Prop *prop, Damage *hit);
int  netIsActive(void);
void sub_BC670(Prop *prop);
void memFree(void *p);
int sub_165700(void);
int jointAlloc(void);
int  sub_2561D0(int model, int kind, int *first, int *last, float *volume);
int  sub_257040(int model, int *first, int *last, float *volume);
void sub_257560(int model);

/* square root by halving the exponent; approximate */
static __inline float fastSqrt(float x)
{
    int bits = *(int *)&x;
    bits = (bits >> 1) + 0x1FC00000;
    return *(float *)&bits;
}

static __inline void vecAdd(Vec3 *out, Vec3 *a, Vec3 *b)
{
    out->x = a->x + b->x;
    out->y = a->y + b->y;
    out->z = a->z + b->z;
}

static __inline void vecSub(Vec3 *out, Vec3 *a, Vec3 *b)
{
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
}

/* a point moved along a direction */
static __inline void vecAddScaled(Vec3 *out, Vec3 *a, Vec3 *b, float scale)
{
    out->x = a->x + (b->x * scale);
    out->y = a->y + (b->y * scale);
    out->z = a->z + (b->z * scale);
}

static __inline float vecDot(Vec3 *a, Vec3 *b)
{
    return (a->x * b->x) + (a->y * b->y) + (a->z * b->z);
}

/* make a vector unit length, in place (a macro here: through a pointer the code differs) */
#define NORMALIZE(x, y, z) { \
    float len2 = ((x) * (x)) + ((y) * (y)) + ((z) * (z)); \
    if (len2 > 0.0000001f) { \
        float inv = divSqrt(1.0f, len2); \
        (x) *= inv; \
        (y) *= inv; \
        (z) *= inv; \
    } \
}

static __inline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

/* 1 with the sign of x */
static __inline float signOf(float x)
{
    int bits = (*(int *)&x & 0x80000000) | 0x3F800000;
    return *(float *)&bits;
}

static __inline float inverse(float x)
{
    return x == 0.0f ? 0.0f : 1.0f / x;
}

void *sub_3D6E0(int n);

int sub_4A670(Vec3 *a, float radiusA, Vec3 *b, float radiusB, Vec3 *pos, Vec3 *normal, float *depth);
int sub_50630(Vec3 *a, Vec3 *halfA, float *matrixA, Vec3 *b, Vec3 *halfB, float *matrixB, Vec3 *point, Vec3 *normal, float *depth, int max, int);
int sub_52DE0(Vec3 *a, Vec3 *sizeA, float *matrixA, Vec3 *b, Vec3 *halfB, float *matrixB, Vec3 *point, Vec3 *normal, float *depth, int max, int);
int sub_89A60(int room, int *rooms, int max);
int propHasHandler(int kind, int event);
void sub_D6A90(int);
int sub_D6B00(Prop *prop, Contact *contact);
void sub_25B3E0(Prop *prop, Prop *other, float speed, float along, Vec3 *normal, Contact *contact, float depth);
void sub_27EA10(Prop *prop, Prop *other, float speed, float along, Vec3 *normal, Contact *contact, float depth);
void sub_128580(Prop *prop, Vec3 *pos, Vec3 *dir, float force);
float min3(float a, float b, float c);
int sub_A2EE0(int room, float *box, void **list, int first, int max, int skipKinds);
int sub_92360(ObjInst *obj, Vec3 *from, Vec3 *move, float radius, int, Prop *prop, ContactQuery *query, int, int);
int sub_929C0(ObjInst *obj, Vec3 *pos, float radius, int shape, Prop *prop, ContactQuery *query, int, int);
int sub_92F30(ObjInst *obj, Vec3 *pos, Vec3 *half, float *matrix, int shape, Prop *prop, ContactQuery *query, int, int);
int sub_93BB0(ObjInst *obj, Vec3 *pos, Vec3 *size, float *matrix, int shape, Prop *prop, ContactQuery *query, int, int);
int sub_A5070(Prop *other, Vec3 *pos, float radius, int shape, Prop *prop, ContactQuery *query);
int sub_A5290(Prop *other, Vec3 *pos, Vec3 *half, float *matrix, int shape, Prop *prop, ContactQuery *query);
int sub_A54E0(Prop *other, Vec3 *pos, Vec3 *size, float *matrix, int shape, Prop *prop, ContactQuery *query);
int sub_175510(Prop *prop, ContactQuery *query);
int  sub_2495B0(Prop *prop, ContactQuery *query, float dt);
struct Seat *sub_17A120(Chr *chr);
int sub_177950(Prop *obj);
int sub_176910(Prop *obj, Prop *other);
void sub_17E5C0(Prop *obj, Prop *other, int enter);
extern int dword_7A20D0;                    /* 1 while the physics runs */
static float dword_74C414[15];
void quatNormalise(float *q);
void sub_1753A0(Prop *prop, float dt);
void sub_152120(float *m, Vec4 *v, Vec4 *out);
void sub_1512B0(Vec4 *a, Vec4 *b, Vec4 *axis, int);     /* two directions across an axis */
float mathAngleDiffRad(float a, float b);
void sub_1584B0(float *matrix, float *x, float *b, float *lo, float *hi, int count, int size, float small);

void sub_26A500(Body *b);
int  boxInLevel(float *box);
void sub_9FBE0(Prop *p);
void sub_9EB60(Prop *p, Vec3 *half, Vec3 *centre);
void sub_172170(Damage *hit);

/* the hardest contact of a body in this tick, 32 bytes, dword_74C48C */
typedef struct BodyImpact {
    float speed;                /* 0x00 */
    Vec3  pos;                  /* 0x04 */
    Vec3  normal;               /* 0x10 */
    Prop *other;                /* 0x1C */
} BodyImpact;

/* a part of a model by its number */
static __inline RoomMesh *modelPart(ObjModel *model, int i)
{
    return &((RoomMesh *)model)[i - model->numParts];
}

/* has a body come to rest: nothing has touched its prop for ten seconds, or neither it nor a corner of its box has moved */
static __forceinline int bodyIsStill(Body *b)
{
    float x, y, z;
    Vec3 v;
    if ((unsigned int)(dword_7DE318 - b->unk1BC) > (unsigned int)(dword_4E8CEC * 10) && !(b->flags & 0x10000000))
        return 1;
    if (b->flags & 0x4000)
        return 0;
    x = (b->unk134[1] * b->unk17C[2]) - (b->unk134[2] * b->unk17C[1]);
    y = (b->unk17C[0] * b->unk134[2]) - (b->unk17C[2] * b->unk134[0]);
    z = (b->unk17C[1] * b->unk134[0]) - (b->unk17C[0] * b->unk134[1]);
    if ((b->velocity[2] * b->velocity[2]) + (b->velocity[1] * b->velocity[1]) + (b->velocity[0] * b->velocity[0]) > 0.01f)
        return 0;
    if ((z * z) + (y * y) + (x * x) > 0.02f)
        return 0;
    v.x = b->unk17C[0];
    v.y = b->unk17C[1];
    v.z = b->unk17C[2];
    matRotateVec(b->unk000, &v);
    v.x = b->pos[0] + v.x;
    v.y = b->pos[1] + v.y;
    v.z = b->pos[2] + v.z;
    x = v.x - b->unk1AC[0];
    y = v.y - b->unk1AC[1];
    z = v.z - b->unk1AC[2];
    b->unk1AC[0] = v.x;
    b->unk1AC[1] = v.y;
    b->unk1AC[2] = v.z;
    if ((z * z) + (y * y) + (x * x) >= 0.0001f)
        return 0;
    return 1;
}

/* is the tick of its last touch set: a guess, asked at all three places of the file (0x1656D0 asks nothing else, 0x168040 and its copy below).
   With the comparison written out, or with one return, three sums and two products of 0x1719E0 are turned */
static __inline int hasTick(Body *b)
{
    if (b->unk1D0 > 0)
        return 1;
    return 0;
}

/* sub_168040 */
static __forceinline float restSeconds(int body)
{
    Body *p = BODY(body);
    if (hasTick(p))
        return (dword_7DE318 - p->unk1D0) * (1.0f / dword_4E8CEC);
    return 3.4028235e38f;
}

/* all bits of the parts of a model */
static __inline int partMask(ObjInst *obj)
{
    unsigned int i;
    int mask = 0;
    for (i = 0; i < (unsigned int)obj->model->numParts; i++)
        mask |= modelPart(obj->model, i)->parts;
    return mask;
}

/* mass, inertia and centre of mass, 84 bytes */
typedef struct MassInfo {
    float matrix[16];           /* 0x00 */
    float mass;                 /* 0x40 at least 1 for each shape */
    float realMass;             /* 0x44 at least 0.5 for each shape */
    float centre[3];            /* 0x48 */
} MassInfo;

/* how a contact counts for one of its bodies: along its normal, and around it */
typedef struct ContactRow {
    Vec3  linear;
    float unk0C;
    Vec3  angular;
    float unk1C;
} ContactRow;

static __inline float rowDot(ContactRow *a, ContactRow *b)
{
    return (a->linear.x * b->linear.x) + (a->linear.y * b->linear.y) + (a->linear.z * b->linear.z)
        + (a->angular.x * b->angular.x) + (a->angular.y * b->angular.y) + (a->angular.z * b->angular.z);
}

#define MAX(a, b) ((a) > (b) ? (a) : (b))

static __inline void massClear(MassInfo *m)
{
    memset(m, 0, sizeof(MassInfo));
    m->matrix[15] = 1.0f;
}

/* the least values */
static __inline void massLimit(MassInfo *m, float mass)
{
    m->realMass = MAX(mass, 0.5f);
    m->mass = MAX(m->realMass, 1.0f);
}

static __inline void massSphere(MassInfo *m, float density, float r)
{
    massClear(m);
    r = MAX(r, 0.15f);
    massLimit(m, (((density * r) * r) * r) * 4.1887903f);
    m->matrix[0] = m->matrix[5] = m->matrix[10] = m->mass * r * r * 0.4f;
}

static __inline void massBox(MassInfo *m, float density, float a, float b, float c)
{
    massClear(m);
    a = MAX(a, 0.15f);
    b = MAX(b, 0.15f);
    c = MAX(c, 0.15f);
    massLimit(m, ((a * b) * c) * density);
    m->matrix[0] = (((c * c) + (b * b)) * m->mass) * 0.083333336f;
    m->matrix[5] = (((a * a) + (c * c)) * m->mass) * 0.083333336f;
    m->matrix[10] = (((a * a) + (b * b)) * m->mass) * 0.083333336f;
}

static __inline void massCapsule(MassInfo *m, float density, float r, float length)
{
    float round;
    massClear(m);
    r = MAX(r, 0.15f);
    length = MAX(length, 0.15f);
    massLimit(m, (((((length - r * 2.0f) * r) * r) * 3.1415927f) + (((r * r) * r) * 4.1887903f)) * density);
    round = (m->mass * r) * r;
    m->matrix[0] = (((m->mass * length) * length) * 0.083333336f) + (round * 0.25f);
    m->matrix[5] = round * 0.5f;
    m->matrix[10] = m->matrix[0];
}

/* the same mass about another point */
static __inline void massMove(MassInfo *m, float x, float y, float z)
{
    m->matrix[0] += ((z * z) + (y * y)) * m->mass;
    m->matrix[1] -= (x * y) * m->mass;
    m->matrix[2] -= (x * z) * m->mass;
    m->matrix[4] -= (x * y) * m->mass;
    m->matrix[5] += ((x * x) + (z * z)) * m->mass;
    m->matrix[6] -= (y * z) * m->mass;
    m->matrix[8] -= (x * z) * m->mass;
    m->matrix[9] -= (y * z) * m->mass;
    m->matrix[10] += ((x * x) + (y * y)) * m->mass;
    m->centre[0] += x;
    m->centre[1] += y;
    m->centre[2] += z;
}

static __inline void massAdd(MassInfo *a, MassInfo *b)
{
    float mass = b->mass + a->mass;
    int i, j;
    for (i = 0; i < 3; i++)
        a->centre[i] = ((b->centre[i] * b->mass) + (a->centre[i] * a->mass)) * (1.0f / mass);
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            a->matrix[i * 4 + j] += b->matrix[i * 4 + j];
    a->mass = mass;
    a->realMass += b->realMass;
}

void sub_165490(void)
{
    dword_74C410 = 0;
}

/* start a timer: kind 0 runs once, 1 again and again. Its number, or -1 */
int sub_1654A0(int kind, float seconds, int arg, void (*func)(int))
{
    if (dword_74C410 >= 75)
        return -1;
    dword_7A20E0[dword_74C410].kind = kind;
    dword_7A20E0[dword_74C410].arg = arg;
    dword_7A20E0[dword_74C410].last = dword_7DE318;
    dword_7A20E0[dword_74C410].func = func;
    switch (kind) {
    case 0:
        dword_7A20E0[dword_74C410].left = (int)(dword_4E8CEC * seconds);
        break;
    case 1:
        dword_7A20E0[dword_74C410].left = 0;
        dword_7A20E0[dword_74C410].period = dword_4E8CEC * seconds;
        break;
    }
    dword_74C410++;
    return dword_74C410 - 1;
}

/* run the timers that are due and drop the finished ones */
void sub_165540(void)
{
    int i;
    for (i = 0; i < dword_74C410; i++) {
        int ticks = dword_7DE318 - dword_7A20E0[i].last;
        dword_7A20E0[i].last = dword_7DE318;
        switch (dword_7A20E0[i].kind) {
        case 0:
            dword_7A20E0[i].left -= ticks;
            if (dword_7A20E0[i].left <= 0.0f) {
                dword_7A20E0[i].func(dword_7A20E0[i].arg);
                dword_7A20E0[i].kind = 2;
            }
            break;
        case 1:
            dword_7A20E0[i].left += ticks;
            if (dword_7A20E0[i].left >= dword_7A20E0[i].period) {
                dword_7A20E0[i].func(dword_7A20E0[i].arg);
                dword_7A20E0[i].left = (int)(dword_7A20E0[i].left - dword_7A20E0[i].period);
            }
            break;
        }
    }
    for (i = dword_74C410 - 1; i > -1; i--) {
        if (dword_7A20E0[i].kind == 2) {
            if (i != dword_74C410 - 1)
                dword_7A20E0[i] = dword_7A20E0[dword_74C410 - 1];
            dword_74C410--;
        }
    }
}

/* the mean of the last 15 tick lengths */
float sub_165650(void)
{
    float sum = 0.0f;
    float *p = &dword_74C414[15];
    while (p != dword_74C414)
        sum += *--p;
    return sum * (1.0f / 15.0f);
}

Body *bodyGet(int body)
{
    return BODY(body);
}

Prop *sub_1656B0(int body)
{
    return dword_74C46C[body & 0xFFFF];
}

int sub_1656D0(int body)
{
    return hasTick(BODY(body));
}

/* body waiting the longest */
int sub_165700(void)
{
    unsigned int best = 0xFFFFFFFF;
    int found = 0;
    Body *b;
    for (b = dword_7A20CC; b; b = b->next) {
        if (b->unk1CD == 2) {
            unsigned int t = dword_74C494[b->unk1E4 & 0xFFFF];
            if (t < best) {
                found = b->unk1E4;
                best = t;
            }
        }
    }
    return found;
}

/* clear the bodies, joints and contacts */
void sub_165760(void)
{
    int i;
    word_74C45C[0] = 88;
    word_74C45C[1] = 88;
    word_74C45C[2] = dword_74C49C[0] + 96;
    for (i = 0; i < dword_74C49C[0] + 96; i++) {
        dword_74C488[i] = i;
        dword_74C480[i] = i | 0x10000;
        dword_74C46C[i] = 0;
        dword_74C494[i] = 0;
    }
    for (i = 0; i < 93; i++) {
        dword_74C464[i].used = 0;
        dword_74C464[i].owner = 0;
        dword_74C464[i].unk7C = 0;
        dword_74C464[i].bodyA = 0;
        dword_74C464[i].bodyB = 0;
    }
    dword_74C484 = 0;
    dword_74C474 = 0;
    dword_74C47C = 0;
    dword_74C490 = 0;
    word_74C470 = 0;
    dword_74C450 = -1;
    dword_74C468 = dword_74C478;
    dword_4E826C = -1;
}

void sub_165840(void)
{
    float *p;
    sub_165760();
    dword_7A20CC = 0;
    dword_7A20C8 = 0;
    p = &dword_74C414[15];
    while (p != dword_74C414)
        *--p = 1.0f;
    dword_74C450 = 0;
}

/* half size of the box of a body from the parts of its prop that are shown, made larger by the distance of its centre of mass */
static void sub_165880(int body)
{
    Prop *prop = dword_74C46C[body & 0xFFFF];
    Body *b = BODY(body);
    RoomMesh *part;
    float r, box[6];
    int i;
    box[0] = FLT_MAX;
    box[1] = FLT_MAX;
    box[2] = FLT_MAX;
    box[3] = -FLT_MAX;
    box[4] = -FLT_MAX;
    box[5] = -FLT_MAX;
    part = (RoomMesh *)prop->obj->model - prop->obj->model->numParts;
    for (i = 0; i < prop->obj->model->numParts; i++, part++) {
        if (part->centre.x != FLT_MAX && (!part->parts || (prop->obj->shownParts & part->parts))) {
            float x0 = part->centre.x - part->half.x;
            float y0 = part->centre.y - part->half.y;
            float z0 = part->centre.z - part->half.z;
            float x1 = part->half.x + part->centre.x;
            float y1 = part->half.y + part->centre.y;
            float z1 = part->half.z + part->centre.z;
            box[0] = x0 > box[0] ? box[0] : x0;
            box[1] = y0 > box[1] ? box[1] : y0;
            box[2] = z0 > box[2] ? box[2] : z0;
            box[3] = box[3] > x1 ? box[3] : x1;
            box[4] = box[4] > y1 ? box[4] : y1;
            box[5] = box[5] > z1 ? box[5] : z1;
        }
    }
    r = sqrtf(b->massCentre[0] * b->massCentre[0] + b->massCentre[1] * b->massCentre[1] + b->massCentre[2] * b->massCentre[2]);
    b->unk17C[0] = (box[3] - box[0]) * 0.5f + r;
    b->unk17C[1] = (box[4] - box[1]) * 0.5f + r;
    b->unk17C[2] = (box[5] - box[2]) * 0.5f + r;
}

/* copy the box and the position of the body to its prop */
void sub_165A40(int body)
{
    Body *b = BODY(body);
    Prop *p = dword_74C46C[body & 0xFFFF];
    Vec3 size, centre;
    size.x = b->unk17C[0];
    size.y = b->unk17C[1];
    size.z = b->unk17C[2];
    centre.x = b->centre[0];
    centre.y = b->centre[1];
    centre.z = b->centre[2];
    sub_9E840(b->unk000, &size, &centre);
    p->unk1C0.x = size.x;
    p->unk1C0.y = size.y;
    p->unk1C0.z = size.z;
    p->centre.x = centre.x;
    p->centre.y = centre.y;
    p->centre.z = centre.z;
    if (b->flags & 0x8000) {
        p->pos.x = b->pos[0];
        p->pos.y = b->pos[1];
        p->pos.z = b->pos[2];
    } else {
        p->pos.x = b->pos[0] - p->centre.x;
        p->pos.y = b->pos[1] - p->centre.y;
        p->pos.z = b->pos[2] - p->centre.z;
    }
}

/* corners of the body on the ground (guess): its box turned about x and z, then the four corners of that turned by the heading */
void sub_165B90(int body)
{
    Body *b = BODY(body);
    Prop *p = dword_74C46C[body & 0xFFFF];
    float pitch, yaw, roll;
    float m[16];
    Vec3 size, centre;
    float s, c, x, z, xs, zs, xc, zc;
    sub_1528A0(b->unk000, &pitch, &yaw, &roll);
    matFromEuler(m, pitch, 0.0f, roll);
    size.x = b->unk17C[0];
    size.y = b->unk17C[1];
    size.z = b->unk17C[2];
    centre.x = b->centre[0];
    centre.y = b->centre[1];
    centre.z = b->centre[2];
    sub_9E840(m, &size, &centre);
    x = p->centre.x + p->pos.x;
    z = p->centre.z + p->pos.z;
    s = sinf(yaw);
    c = cosf(yaw);
    xc = c * size.x;
    zc = c * size.z;
    xs = s * size.x;
    zs = s * size.z;
    b->unk188[0] = ((0.0f - xc) + zs) + x;
    b->unk188[1] = (xs + zc) + z;
    b->unk188[2] = (zs + xc) + x;
    b->unk188[3] = (zc - xs) + z;
    b->unk188[4] = (xc - zs) + x;
    b->unk188[5] = ((0.0f - zc) - xs) + z;
    b->unk188[6] = ((0.0f - xc) - zs) + x;
    b->unk188[7] = ((0.0f - zc) + xs) + z;
}

void sub_165D50(int body, BodyCallback a, ContactCallback b)
{
    Body *p = BODY(body);
    p->unk1E8 = a;
    p->unk1EC = b;
}

/* place a body: the matrix of the prop and one it is relative to, either may be missing; the axes of the second are made unit length */
void sub_165D80(int body, float *matrix, float *parent)
{
    Body *b = BODY(body);
    float t[16], a[16];
    if (matrix) {
        if (parent) {
            sub_1531D0(t, parent);
            NORMALIZE(t[0], t[1], t[2]);
            NORMALIZE(t[4], t[5], t[6]);
            NORMALIZE(t[8], t[9], t[10]);
            t[12] = 0.0f;
            t[13] = 0.0f;
            t[14] = 0.0f;
            matMul(b->unk000, t, matrix);
        } else {
            sub_1531D0(b->unk000, matrix);
        }
    } else {
        sub_153240(b->unk000);
    }
    quatFromMatrix(b->rotation, b->unk000);
    sub_1530E0(a, b->unk000);
    matMul(t, b->matrix, b->unk000);
    matMul(&b->unk000[16], a, t);
}

/* turn the prop as the body is turned */
void sub_165FE0(int body, Prop *prop)
{
    float a, b, c;
    sub_1528A0(BODY(body)->unk000, &a, &b, &c);
    prop->unk0C0 = a * 57.295776f;
    prop->heading = b * 57.295776f;
    prop->unk0C8 = c * 57.295776f;
    prop->flags |= 0x1000;
    prop->unk032 = 2;
}

/* velocity of a point of the body */
void sub_166060(int body, Vec3 *pos, Vec3 *out)
{
    Body *b = BODY(body);
    float x = pos->x - b->pos[0];
    float y = pos->y - b->pos[1];
    float z = pos->z - b->pos[2];
    out->x = (z * b->unk134[1]) - (y * b->unk134[2]);
    out->y = (x * b->unk134[2]) - (z * b->unk134[0]);
    out->z = (y * b->unk134[0]) - (x * b->unk134[1]);
    out->x = b->velocity[0] + out->x;
    out->y = b->velocity[1] + out->y;
    out->z = b->velocity[2] + out->z;
}

/* the same for the point of the axis through `pos` that is nearest to the body, as seen from there (guess) */
void sub_166140(int body, Vec3 *pos, Vec3 *axis, Vec3 *out)
{
    Body *b = BODY(body);
    Vec3 d, p;
    float t;
    vecSub(&d, (Vec3 *)b->pos, pos);
    t = vecDot(&d, axis);
    p.x = axis->x * t + pos->x;
    p.y = axis->y * t + pos->y;
    p.z = axis->z * t + pos->z;
    vecSub(&d, (Vec3 *)b->pos, &p);
    vecCross(out, (Vec3 *)b->velocity, &d);
}

/* impulse along n at r that changes the speed there by num; `mass` counts as an inverse here */
float sub_166260(int body, Vec3 *r, Vec3 *n, float num)
{
    Vec3 a, c;
    Body *b = BODY(body);
    a.x = (r->y * n->z) - (r->z * n->y);
    a.y = (r->z * n->x) - (r->x * n->z);
    a.z = (r->x * n->y) - (r->y * n->x);
    matRotateVec(&b->unk000[16], &a);
    c.x = (a.y * r->z) - (a.z * r->y);
    c.y = (a.z * r->x) - (a.x * r->z);
    c.z = (a.x * r->y) - (a.y * r->x);
    return num / (b->invMass + ((c.x * n->x) + (c.y * n->y) + (c.z * n->z)));
}

/* the same for two bodies that push each other: r1 and r2 are the places relative to them */
float sub_166380(int body1, int body2, Vec3 *r1, Vec3 *r2, Vec3 *n, float num)
{
    Vec3 a, c;
    Body *b1 = BODY(body1);
    Body *b2 = BODY(body2);
    float sum;
    a.x = (r1->y * n->z) - (r1->z * n->y);
    a.y = (r1->z * n->x) - (r1->x * n->z);
    a.z = (r1->x * n->y) - (r1->y * n->x);
    matRotateVec(&b1->unk000[16], &a);
    c.x = (a.y * r1->z) - (a.z * r1->y);
    c.y = (a.z * r1->x) - (a.x * r1->z);
    c.z = (a.x * r1->y) - (a.y * r1->x);
    sum = b1->invMass + ((c.x * n->x) + (c.y * n->y) + (c.z * n->z));
    a.x = (r2->y * n->z) - (r2->z * n->y);
    a.y = (r2->z * n->x) - (r2->x * n->z);
    a.z = (r2->x * n->y) - (r2->y * n->x);
    matRotateVec(&b2->unk000[16], &a);
    c.x = (a.y * r2->z) - (a.z * r2->y);
    c.y = (a.z * r2->x) - (a.x * r2->z);
    c.z = (a.x * r2->y) - (a.y * r2->x);
    return num / (sum + (b2->invMass + ((c.x * n->x) + (c.y * n->y) + (c.z * n->z))));
}

Contact *contactAlloc(void)
{
    if (dword_4E826C > 0) {
        dword_4E826C--;
        return &dword_74C468[dword_4E826C];
    }
    return 0;
}

void contactResetPool(void)
{
    dword_4E826C = 500;
    dword_74C468 = dword_74C478;
}

void contactPush(Contact **list, Contact *c)
{
    c->next = *list;
    *list = c;
}

/* Fill a contact record; `part` is a part of the model of `a`, or -1 */
void sub_1665F0(Contact *c, Vec3 *pos, Vec3 *normal, float depth, float unk18, int flags, Prop *a, Prop *b, int part)
{
    char *p = 0;
    c->depth = depth;
    c->unk18 = unk18;
    c->pos.x = pos->x;
    c->pos.y = pos->y;
    c->pos.z = pos->z;
    c->flags = flags;
    c->part = part;
    if (part >= 0)
        p = PTR(PTR(PTR(a, 4), 4), 0x14) + part * 48;
    if (b && b->kind == 8) {
        float len2;
        c->normal.x = (-normal->x);
        c->normal.y = 0.0f;
        c->normal.z = (-normal->z);
        c->a = a;
        c->b = b;
        c->kind = 3;
        len2 = (c->normal.x * c->normal.x) + (c->normal.z * c->normal.z);
        if (len2 > 0.0000001f) {
            float inv = divSqrt(1.0f, len2);
            c->normal.x *= inv;
            c->normal.y *= inv;
            c->normal.z *= inv;
        }
    } else {
        c->normal.x = normal->x;
        c->normal.y = normal->y;
        c->normal.z = normal->z;
        c->a = b;
        c->b = a;
        if (p && (p[0x18] == 2 || p[0x18] == 1))
            c->kind = 5;
        else if (flags & 0x800)
            c->kind = 4;
        else
            c->kind = a->body != 0;
    }
}

/* insert sorted by depth */
void contactInsertSorted(Contact **list, Contact *c)
{
    Contact *p = *list;
    if (!p || p->depth > c->depth) {
        *list = c;
        c->next = p;
        return;
    }
    for (; p; p = p->next) {
        if (!p->next || p->next->depth > c->depth) {
            c->next = p->next;
            p->next = c;
            return;
        }
    }
}

/* speed of the two sides of a contact towards each other along its normal; `out` gets the whole difference, or 0 */
static float sub_1667C0(Vec3 *out, Contact *c)
{
    Body *b = BODY(c->a->body);
    Vec3 r, v;
    float speed;
    r.x = c->pos.x - b->pos[0];
    r.y = c->pos.y - b->pos[1];
    r.z = c->pos.z - b->pos[2];
    vecCross(&v, (Vec3 *)b->unk134, &r);
    v.x = b->velocity[0] + v.x;
    v.y = b->velocity[1] + v.y;
    v.z = b->velocity[2] + v.z;
    switch (c->kind) {
    case 1:
        if (!(c->b->body & 0x80000000)) {
            Vec3 other;
            sub_166060(c->b->body, &c->pos, &other);
            v.x -= other.x;
            v.y -= other.y;
            v.z -= other.z;
        }
        break;
    case 3: {
        Prop *prop = c->b;
        Chr *chr = prop->chr;
        if (dword_4E7944) {
            Vec3 move;
            float scale;
            move.x = chr->unk03C;
            move.y = prop->velocity.y;
            move.z = chr->unk040;
            scale = dword_4E8CEC / dword_4E794C;
            move.x *= scale;
            move.y *= scale;
            move.z *= scale;
            v.x -= move.x;
            v.y -= move.y;
            v.z -= move.z;
        }
        break;
    }
    }
    speed = (v.x * c->normal.x) + (v.y * c->normal.y) + (v.z * c->normal.z);
    if (out) {
        out->x = v.x;
        out->y = v.y;
        out->z = v.z;
    }
    return speed;
}

/* preload the collision sounds of a model; `kind` as in Prop.kind */
void sub_166950(int model, int kind)
{
    int first, last, i;
    if (sub_2561D0(model, kind, &first, &last, 0))
        for (i = first; i <= last; i++)
            sub_45590(i);
    if (sub_257040(model, &first, &last, 0))
        for (i = first; i <= last; i++)
            sub_45590(i);
    sub_257150(model, kind);
    sub_257560(model);
}

/* sound of a prop that hit something, louder and heard further away the harder it was; less when it follows another one within half a second */
void sub_1669E0(Prop *prop, float volume, float max)
{
    Body *b = prop->body ? BODY(prop->body) : 0;
    int first, last;
    float scale, range;
    if (volume <= 0.0f)
        return;
    if (b && volume > 0.0f) {
        float time = (dword_7DE318 - b->soundTick) * (1.0f / dword_4E8CEC);
        b->soundTick = dword_7DE318;
        if (time < 0.05f)
            return;
        if (time > 0.5f)
            b->unk1D8 = 1.0f;
        else
            volume *= b->unk1D8;
        approachValue(&b->unk1D8, 0.0f, 0.1f);
        if (volume <= 0.0f)
            return;
    }
    if (sub_2561D0(prop->modelNum, prop->kind, &first, &last, &scale)) {
        Vec3 *pos = &prop->pos;
        volume = scale * volume;
        range = volume * 20.0f + 10.0f;
        if (sub_45310(pos, range)) {
            float v = volume > max ? max : volume;
            sub_46AB0(last - (int)((last - first + 1) * v), range, v, pos);
        }
    }
}

int sub_166B60(int mask, int body)
{
    if (body && mask)
        return BODY(body)->unk1C9 & mask;
    return 1;
}

/* contacts of a ball with the shapes of a body; which shapes were hit, 0 = none */
int sub_166B90(int body, Vec3 *pos, float radius, int unused, Prop *other, Contact **list)
{
    Body *b = BODY(body);
    Prop *prop = dword_74C46C[body & 0xFFFF];
    ObjModel *model = prop->obj->model;
    int result = 0;
    float depth = 0.0f;
    Vec3 at, offset, point, normal;
    Vec4 centre;
    int i, j;
    centre.x = b->massCentre[0];
    centre.y = b->massCentre[1];
    centre.z = b->massCentre[2];
    matRotateVec(b->unk000, (Vec3 *)&centre);
    offset.x = b->pos[0] - centre.x;
    offset.y = b->pos[1] - centre.y;
    offset.z = b->pos[2] - centre.z;
    for (i = 0; i < model->numParts; i++) {
        RoomMesh *part = modelPart(model, i);
        if (part->parts && !(part->parts & prop->obj->shownParts))
            continue;
        for (j = 0; j < part->numShapes; j++) {
            Shape *shape = &part->shapes[j];
            int hit = 0;
            at.x = shape->pos.x;
            at.y = shape->pos.y;
            at.z = shape->pos.z;
            matRotateVec(b->unk000, &at);
            at.x += offset.x;
            at.y += offset.y;
            at.z += offset.z;
            switch (shape->type) {
            case 2:
                hit = sub_52550(pos, radius, &at, &shape->size, b->unk000, &point, &normal, &depth);
                break;
            case 1:
                hit = sub_4FE00(pos, radius, &at, &shape->size, b->unk000, &point, &normal, &depth);
                break;
            case 0:
                hit = sub_4A670(pos, radius, &at, shape->size.x, &point, &normal, &depth);
                break;
            }
            if (hit) {
                Contact *c = contactAlloc();
                if (c) {
                    sub_1665F0(c, &point, &normal, 0.0f, depth, j, prop, other, -1);
                    contactPush(list, c);
                    result |= hit;
                }
            }
        }
    }
    return result;
}

/* the same for a box: half its size and its matrix */
int sub_166E70(int body, Vec3 *pos, Vec3 *half, float *matrix, int unused, Prop *other, Contact **list)
{
    Body *b = BODY(body);
    Prop *prop = dword_74C46C[body & 0xFFFF];
    ObjModel *model = prop->obj->model;
    int result = 0;
    Vec3 at, normal, offset;
    Vec4 centre;
    float depth[8];
    Vec3 point[8];
    int i, j, k;
    centre.x = b->massCentre[0];
    centre.y = b->massCentre[1];
    centre.z = b->massCentre[2];
    matRotateVec(b->unk000, (Vec3 *)&centre);
    offset.x = b->pos[0] - centre.x;
    offset.y = b->pos[1] - centre.y;
    offset.z = b->pos[2] - centre.z;
    for (i = 0; i < model->numParts; i++) {
        RoomMesh *part = modelPart(model, i);
        if (part->parts && !(part->parts & prop->obj->shownParts))
            continue;
        for (j = 0; j < part->numShapes; j++) {
            Shape *shape = &part->shapes[j];
            int count = 0;
            at.x = shape->pos.x;
            at.y = shape->pos.y;
            at.z = shape->pos.z;
            matRotateVec(b->unk000, &at);
            at.x += offset.x;
            at.y += offset.y;
            at.z += offset.z;
            switch (shape->type) {
            case 2:
                count = sub_52DE0(&at, &shape->size, b->unk000, pos, half, matrix, point, &normal, depth, 8, 3);
                break;
            case 1:
                count = sub_50630(&at, &shape->size, b->unk000, pos, half, matrix, point, &normal, depth, 8, 3);
                break;
            case 0:
                count = sub_4FE00(&at, shape->size.x, pos, half, matrix, point, &normal, depth);
                normal.x = 0.0f - normal.x;
                normal.y = 0.0f - normal.y;
                normal.z = 0.0f - normal.z;
                break;
            }
            for (k = 0; k < count; k++) {
                Contact *c = contactAlloc();
                if (c) {
                    sub_1665F0(c, &point[k], &normal, 0.0f, depth[k], j, prop, other, -1);
                    contactPush(list, c);
                    result |= count;
                }
            }
        }
    }
    return result;
}

/* the same for a capsule: radius and length, and its matrix */
int sub_1671E0(int body, Vec3 *pos, Vec3 *size, float *matrix, int unused, Prop *other, Contact **list)
{
    Body *b = BODY(body);
    Prop *prop = dword_74C46C[body & 0xFFFF];
    ObjModel *model = prop->obj->model;
    int result = 0;
    Vec3 at, normal, offset;
    Vec4 centre;
    float depth[4];
    Vec3 point[4];
    int i, j, k;
    centre.x = b->massCentre[0];
    centre.y = b->massCentre[1];
    centre.z = b->massCentre[2];
    matRotateVec(b->unk000, (Vec3 *)&centre);
    offset.x = b->pos[0] - centre.x;
    offset.y = b->pos[1] - centre.y;
    offset.z = b->pos[2] - centre.z;
    for (i = 0; i < model->numParts; i++) {
        RoomMesh *part = modelPart(model, i);
        if (part->parts && !(part->parts & prop->obj->shownParts))
            continue;
        for (j = 0; j < part->numShapes; j++) {
            Shape *shape = &part->shapes[j];
            int count = 0;
            at.x = shape->pos.x;
            at.y = shape->pos.y;
            at.z = shape->pos.z;
            matRotateVec(b->unk000, &at);
            at.x += offset.x;
            at.y += offset.y;
            at.z += offset.z;
            switch (shape->type) {
            case 2:
                count = sub_52740(&at, &shape->size, b->unk000, pos, size, matrix, point, &normal, depth);
                break;
            case 1:
                count = sub_52DE0(&at, &shape->size, b->unk000, pos, size, matrix, point, &normal, depth, 4, 3);
                break;
            case 0:
                count = sub_52550(&at, shape->size.x, pos, size, matrix, point, &normal, depth);
                normal.x = 0.0f - normal.x;
                normal.y = 0.0f - normal.y;
                normal.z = 0.0f - normal.z;
                break;
            }
            for (k = 0; k < count; k++) {
                Contact *c = contactAlloc();
                if (c) {
                    sub_1665F0(c, &point[k], &normal, 0.0f, depth[k], j, prop, other, -1);
                    contactPush(list, c);
                    result |= count;
                }
            }
        }
    }
    return result;
}

/* tidy the list of contacts: characters are only pushed from the side they stand on, wheels do not touch pickups (0x400000 against 0x40
   and 0x20), and contacts closer than 5 cm become one. A dropped contact is only taken out at the head of the list (as in the original).
   A guess: that the two questions set a flag and stand here, not in a helper (other spellings of the flag give the same code). That the way
   is a Vec3 rests on the comparison of two texts */
Contact *sub_167540(Contact *list)
{
    Contact *prev = 0;
    Contact *c = list;
    while (c) {
        int bad = 0;

        if (c->kind == 3) {
            Vec3 d;

            d.x = c->pos.x - c->b->pos.x;
            d.y = c->pos.y - c->b->pos.y;
            d.z = c->pos.z - c->b->pos.z;
            if ((c->normal.x * d.x) + (c->normal.y * d.y) + (c->normal.z * d.z) < 0.0f)
                bad = 1;
        } else if ((c->a->kind == 0x400000 && (c->b->kind == 0x40 || c->b->kind == 0x20))
                   || (c->b->kind == 0x400000 && (c->a->kind == 0x40 || c->a->kind == 0x20))) {
            bad = 1;
        }
        if (!bad) {
            Contact *last = c;
            Contact *p;
            for (p = c->next; p && p->a == c->a; last = p, p = p->next) {
                float x = c->pos.x - p->pos.x;
                float y = c->pos.y - p->pos.y;
                float z = c->pos.z - p->pos.z;
                if ((x * x) + (y * y) + (z * z) < 0.05f * 0.05f) {
                    float dot = (p->normal.x * c->normal.x) + (p->normal.y * c->normal.y) + (p->normal.z * c->normal.z);
                    if (dot > 0.0f && dot < 0.9999f) {
                        c->normal.x += p->normal.x;
                        c->normal.y += p->normal.y;
                        c->normal.z += p->normal.z;
                        NORMALIZE(c->normal.x, c->normal.y, c->normal.z);
                    }
                    last->next = p->next;
                }
            }
            prev = c;
            c = c->next;
        } else {
            if (prev) {
                prev = c;
                c = c->next;
                prev->next = c;
            } else {
                c = c->next;
                list = c;
            }
        }
    }
    return list;
}

void sub_167780(Prop *prop)
{
    float *mtx = prop->obj->mtx;
    if (mtx) {
        sub_153190(mtx, BODY(prop->body)->unk000, S32(PTR(prop->obj, 4), 4));
        prop->unk0C0 = 0.0f;
        prop->heading = 0.0f;
        prop->unk0C8 = 0.0f;
    }
    prop->flags |= 0x200000;
}

/* stop simulating a body */
void sub_1677E0(int body)
{
    Body *b = BODY(body);
    if (b->unk1C8 >= 0) {
        b->flags &= ~0x1000000;
        b->unk1C8 = -1;
        if (b->prevActive)
            b->prevActive->nextActive = b->nextActive;
        else
            dword_7A20C8 = b->nextActive;
        if (b->nextActive)
            b->nextActive->prevActive = b->prevActive;
        b->prevActive = 0;
        b->nextActive = 0;
        sub_2572A0(dword_74C46C[body & 0xFFFF], 0);
    }
}

/* start simulating a body */
void sub_167880(int body)
{
    Body *b = BODY(body);
    if (b->unk1C8 == -1) {
        float v[3];
        b->prevActive = 0;
        b->nextActive = dword_7A20C8;
        if (dword_7A20C8)
            dword_7A20C8->prevActive = b;
        dword_7A20C8 = b;
        b->unk1C8 = dword_4E8CEC / 6;
        *(float *)&dword_74C48C[(body & 0xFFFF) * 32] = 0.0f;
        b->unk1D0 = 0;
        b->unk1BC = dword_7DE318;
        v[0] = b->unk17C[0];
        v[1] = b->unk17C[1];
        v[2] = b->unk17C[2];
        matRotateVec(b->unk000, (Vec3 *)v);
        b->unk1AC[0] = b->pos[0] + v[0];
        b->unk1AC[1] = b->pos[1] + v[1];
        b->unk1AC[2] = b->pos[2] + v[2];
    }
}

int sub_1679A0(int body)
{
    return BODY(body)->unk1C8 <= 0;
}

float *sub_1679D0(int body)
{
    return BODY(body)->pos;
}

float *sub_1679F0(int body)
{
    return BODY(body)->velocity;
}

float *sub_167A10(int body)
{
    return BODY(body)->unk134;
}

float bodyMass(int body)
{
    Body *p = BODY(body);
    if (p->invMass == 0.0f)
        return 0.0f;
    return 1.0f / p->invMass;
}

float *sub_167A70(int body)
{
    return BODY(body)->unk17C;
}

float *sub_167A90(int body)
{
    return BODY(body)->unk188;
}

void sub_167AB0(int body, float *out)
{
    sub_1531D0(out, BODY(body)->matrix);
}

void sub_167AE0(int body, float *out)
{
    float t[16], a[16];
    Body *b = BODY(body);
    sub_1530E0(t, b->unk000);
    matMul(a, b->unk0C0, b->unk000);
    matMul(out, t, a);
}

void sub_167B40(int body, float *m)
{
    float t[16], a[16];
    Body *b = BODY(body);
    sub_1531D0(b->matrix, m);
    matInvertAffine(b->unk0C0, m);
    sub_1530E0(t, b->unk000);
    matMul(a, b->matrix, b->unk000);
    matMul(&b->unk000[16], t, a);
}

void sub_167BC0(int body, float *v)
{
    Body *p = BODY(body);
    p->unk128[0] = v[0];
    p->unk128[1] = v[1];
    p->unk128[2] = v[2];
    sub_167880(body);
}

void sub_167C00(int body, float *v)
{
    float m[16];
    float p[3];
    Body *b = BODY(body);
    sub_167AE0(body, m);
    p[0] = v[0];
    p[1] = v[1];
    p[2] = v[2];
    matTransformPoint(m, (Vec3 *)p);
    b->unk128[0] = p[0];
    b->unk128[1] = p[1];
    b->unk128[2] = p[2];
    sub_167880(body);
}

void sub_167CA0(int body, float *v)
{
    Body *p = BODY(body);
    p->pos[0] = v[0];
    p->pos[1] = v[1];
    p->pos[2] = v[2];
}

void sub_167CE0(int body, Vec3 *speed)
{
    Body *p = BODY(body);
    p->velocity[0] = speed->x;
    p->velocity[1] = speed->y;
    p->velocity[2] = speed->z;
    sub_167880(body);
}

/* does the first part of the model have the given shape; -1: does any part have one. Parts of 200 bytes lie before the model record */
int sub_167D20(int *model, int shape)
{
    int i;
    if (shape == -1) {
        for (i = 0; i < *model; i++) {
            RoomMesh *part = (RoomMesh *)model + (i - *model);
            if (part->numShapes && part->shapes)
                return 1;
        }
        return 0;
    }
    {
        RoomMesh *part = (RoomMesh *)model - *model;
        return part->shapes == dword_51C088[shape].shape && part->numShapes == dword_51C088[shape].count;
    }
}

/* give the first part of the model a shape; 26 is a box made from the size of the prop */
void sub_167D90(int body, int shape)
{
    Prop *p = dword_74C46C[body & 0xFFFF];
    if (shape >= 0 && shape < 27) {
        int *model = (int *)PTR(p->obj, 4);
        RoomMesh *part = (RoomMesh *)model - *model;
        if (shape == 26) {
            int **s = (int **)memAllocAligned(32, 4, 1);
            s[1] = (int *)memAllocAligned(32, 28, 1);
            s[1][0] = 1;
            ((float *)s[1])[1] = p->centre.x;
            ((float *)s[1])[2] = p->centre.y;
            ((float *)s[1])[3] = p->centre.z;
            ((float *)s[1])[4] = p->unk1C0.x;
            ((float *)s[1])[5] = p->unk1C0.y;
            ((float *)s[1])[6] = p->unk1C0.z;
            part->numShapes = 1;
            part->shapes = (Shape *)s[1];
        } else {
            part->numShapes = dword_51C088[shape].count;
            part->shapes = dword_51C088[shape].shape;
        }
    }
}

/* Wake the bodies whose prop touches the box, with a margin of 0.2 */
void sub_167E70(float *box)
{
    int i;
    for (i = 0; i < dword_74C49C[0] + 96; i++) {
        Prop *p = dword_74C46C[i];
        if (p) {
            Vec3 at, lo, hi;

            at.x = p->centre.x + p->pos.x;
            at.y = p->centre.y + p->pos.y;
            at.z = p->centre.z + p->pos.z;
            lo.x = at.x - p->unk1C0.x;
            lo.y = at.y - p->unk1C0.y;
            lo.z = at.z - p->unk1C0.z;
            lo.x -= 0.2f;
            lo.y -= 0.2f;
            lo.z -= 0.2f;
            hi.x = p->unk1C0.x + at.x;
            hi.y = p->unk1C0.y + at.y;
            hi.z = p->unk1C0.z + at.z;
            hi.x += 0.2f;
            hi.y += 0.2f;
            hi.z += 0.2f;
            if (!(lo.x > box[3] || box[0] > hi.x || lo.y > box[4] || box[1] > hi.y || lo.z > box[5] || box[2] > hi.z))
                sub_167880(p->body);
        }
    }
}

/* wake the bodies around the prop */
void sub_167F90(Prop *p)
{
    float box[6];
    float x = p->centre.x + p->pos.x;
    float y = p->centre.y + p->pos.y;
    float z = p->centre.z + p->pos.z;
    box[0] = x - p->unk1C0.x;
    box[1] = y - p->unk1C0.y;
    box[2] = z - p->unk1C0.z;
    box[3] = p->unk1C0.x + x;
    box[4] = p->unk1C0.y + y;
    box[5] = p->unk1C0.z + z;
    sub_167E70(box);
}

/* seconds since the body was last touched */
float sub_168040(int body)
{
    Body *p = BODY(body);
    if (hasTick(p))
        return (dword_7DE318 - p->unk1D0) * (1.0f / dword_4E8CEC);
    return 3.4028235e38f;
}

int sub_168090(int body)
{
    return BODY(body)->unk1D0;
}

int bodyGetFlags(int body)
{
    return BODY(body)->flags;
}

int bodySetFlags(int body, int flags)
{
    Body *p = BODY(body);
    int old = p->flags;
    p->flags = flags;
    return old;
}

int bodyAddFlags(int body, int flags)
{
    Body *p = BODY(body);
    int old = p->flags;
    p->flags = old | flags;
    return old;
}

int bodyClearFlags(int body, int flags)
{
    Body *p = BODY(body);
    int old = p->flags;
    p->flags = old & ~flags;
    return old;
}

void sub_168160(int body, int value)
{
    BODY(body)->unk1C4 = value;
}

/* a body has hit something hard enough: damage to its prop and to the other one, and the sound */
static void sub_168180(int body)
{
    Body *b = BODY(body);
    Prop *prop = dword_74C46C[body & 0xFFFF];
    BodyImpact *impact = (BodyImpact *)&dword_74C48C[(b->unk1E4 & 0xFFFF) * 32];
    int flags = b->flags;
    if (!(flags & 0x4000) && impact->speed < -6.0f && (!(flags & 0x8000000) || (flags & 0x1000000))) {
        Damage hit;
        Vec3 normal;
        Prop *other;
        sub_B91F0(&hit);
        hit.unk24 = 0;
        hit.position = &impact->pos;
        normal.x = impact->normal.x;
        normal.y = impact->normal.y;
        normal.z = impact->normal.z;
        hit.unk2C = &normal;
        if ((prop->flags & 0x10) && (b->flags & 0x400)) {
            if ((b->flags & 0x1000000) && (b->flags & 0x2000000))
                hit.amount = prop->health;
            else
                hit.amount = absf(impact->speed) * 0.1f;
            if (impact->other && impact->other->kind == 8) {
                hit.weapon = impact->other;
                hit.attacker = impact->other;
            }
            hit.target = prop;
            sub_BB6C0(&hit);
        }
        other = impact->other;
        if (other && (other->flags & 0x10) && other->kind != 8
            && ((!other->body && (b->flags & 0x800)) || (other->body && (BODY(other->body)->flags & 0x400)))) {
            normal.x = 0.0f - impact->normal.x;
            normal.y = 0.0f - impact->normal.y;
            normal.z = 0.0f - impact->normal.z;

            hit.amount = absf(impact->speed) * 0.1f;
            hit.target = other;
            hit.weapon = prop;
            hit.attacker = prop;
            sub_BB6C0(&hit);
        }
    }
    sub_1669E0(prop, (absf(impact->speed) - 0.3f) * 0.11f, 0.99f);
}

/* how hard a hit pushes the prop: more for lighter bodies, by size for type 23; 0 for a body that cannot be pushed (guess) */
float sub_1683C0(Damage *hit)
{
    Prop *prop = hit->target;
    Body *b = BODY(prop->body);
    Surface *material = sub_2561B0(b->material);
    float push = 0.0f;
    if (BODY(prop->body)->flags & 0x40000000)
        return push;
    if (hit->type == 23) {
        push = ((b->unk17C[2] * b->unk17C[0]) + (b->unk17C[1] * b->unk17C[2]) + (b->unk17C[1] * b->unk17C[0])) * 0.33333334f;
        push = fastSqrt(push);
        return (push * 5000.0f) * hit->amount;
    }
    push = 1000.0f;
    if (b->invMass > 0.0f)
        push = fastSqrt(1.0f / b->invMass) * 1000.0f;
    return material->push * hit->amount * push;
}

/* handler 7 of a prop: a character that walks into it pushes it
   NONMATCHING: 32 instructions, 22 besides registers: the original keeps f.z on the stack (168602) and works out the right products of t.y and t.z first; speed *= 160 a few lines earlier; all sums
   are the same. Differential test: SAME with seed 1, INCOMPLETE with 77 and 5303 (14 and 35% of the code run), none different; on 1,000 made-up valid records the same, 100% of the code run */
void sub_168500(Prop *prop, BodyPush *push)
{
    Prop *other = push->prop;
    int body = prop->body;
    Body *b = BODY(body);
    if (other->kind == 8 && (b->flags & 0x200000) && (b->flags & 0x100)) {
        Chr *chr = other->chr;
        Vec3 p, r, f, t, v;
        float speed, radius, dx, dz;
        p.x = other->pos.x;
        p.z = other->pos.z;
        dx = push->x;
        dz = push->z;
        radius = 0.0f - dword_53A3C8[chr->type48].unk24;
        p.x += radius * dx;
        p.z += radius * dz;
        speed = (chr->unk040 * dz) + (chr->unk03C * dx);
        if (speed < 0.0f) {
            float m;
            p.y = prop->centre.y + prop->pos.y;
            speed *= 160.0f;
            r.x = p.x - b->pos[0];
            r.y = p.y - b->pos[1];
            r.z = p.z - b->pos[2];
            f.x = speed * dx;
            f.y = speed * 0.0f;
            f.z = speed * dz;
            vecCross(&t, &r, &f);
            b->unk128[0] += t.x;
            b->unk128[1] += t.y;
            b->unk128[2] += t.z;
            m = b->invMass;
            b->velocity[0] += m * f.x;
            b->velocity[1] += m * f.y;
            b->velocity[2] += m * f.z;
            v.x = b->unk128[0];
            v.y = b->unk128[1];
            v.z = b->unk128[2];
            matRotateVec(&b->unk000[16], &v);
            b->unk134[0] = v.x;
            b->unk134[1] = v.y;
            b->unk134[2] = v.z;
            sub_167880(body);
        }
    }
}

/* The row of the solver for a contact: how the speed along its normal depends on the movement of the two bodies, the speed it should have,
   and the limits of the impulse */
static int sub_168720(ContactRow *ra, ContactRow *rb, Contact *c, float *speed, float *lo, float *hi)
{
    Body *a = BODY(c->a->body);
    int other = c->b->body;
    float rate = dword_4E8CEC * 0.2f;
    float depth, v;
    Vec3 r;
    if ((a->flags & 0x10) || c->kind == 3) {
        depth = 0.0f;
    } else {
        float x = 0.0f - c->unk18;
        depth = MAX(0.0f, MIN(0.1f, x));
    }
    r.x = c->pos.x - a->pos[0];
    r.y = c->pos.y - a->pos[1];
    r.z = c->pos.z - a->pos[2];
    ra->linear.x = c->normal.x;
    ra->linear.y = c->normal.y;
    ra->linear.z = c->normal.z;
    ra->angular.x = (ra->linear.z * r.y) - (ra->linear.y * r.z);
    ra->angular.y = (ra->linear.x * r.z) - (ra->linear.z * r.x);
    ra->angular.z = (ra->linear.y * r.x) - (ra->linear.x * r.y);
    v = ((a->unk134[0] * ra->angular.x) + (a->unk134[1] * ra->angular.y) + (a->unk134[2] * ra->angular.z)) + ((a->velocity[0] * ra->linear.x) + (a->velocity[1] * ra->linear.y) + (a->velocity[2] * ra->linear.z));
    if (c->kind == 1) {
        Body *b = BODY(other);
        r.x = c->pos.x - b->pos[0];
        r.y = c->pos.y - b->pos[1];
        r.z = c->pos.z - b->pos[2];
        rb->linear.x = 0.0f - c->normal.x;
        rb->linear.y = 0.0f - c->normal.y;
        rb->linear.z = 0.0f - c->normal.z;
    rb->angular.x = (rb->linear.z * r.y) - (rb->linear.y * r.z);
    rb->angular.y = (rb->linear.x * r.z) - (rb->linear.z * r.x);
    rb->angular.z = (rb->linear.y * r.x) - (rb->linear.x * r.y);
        v = (((b->unk134[0] * rb->angular.x) + (b->unk134[1] * rb->angular.y) + (b->unk134[2] * rb->angular.z)) + ((b->velocity[0] * rb->linear.x) + (b->velocity[1] * rb->linear.y) + b->velocity[2] * rb->linear.z)) + v;
    }
    *speed = depth * rate;
    if (0.0f - v > 0.01f) {
        v = c->bounce * v;
        if (0.0f - v > *speed)
            *speed = 0.0f - v;
    }
    *lo = 0.0f;
    *hi = FLT_MAX;
    return 1;
}

/* sum of two rows, component by component (a macro: the original has it written out in each loop) */
static __forceinline float rowSum(ContactRow *a, ContactRow *b)
{
    return a->linear.x * b->linear.x + a->linear.y * b->linear.y + a->linear.z * b->linear.z + a->angular.x * b->angular.x + a->angular.y * b->angular.y + a->angular.z * b->angular.z;
}
#define ROW_DOT(a, b) rowSum(&(a), &(b))

/* upper half of the matrix of a joint: rows times rows weighed with mass and inertia */
static void sub_1689F0(ContactRow *weighed, float (*matrix)[8], ContactRow *row, int count)
{
    int i, j;
    for (i = 0; i < count; i++)
        for (j = i; j < count; j++)
            matrix[i][j] = ROW_DOT(row[j], weighed[i]);
}

/* the same for the second body, added */
static void sub_168C50(ContactRow *weighed, float (*matrix)[8], ContactRow *row, int count)
{
    int i, j;
    for (i = 0; i < count; i++)
        for (j = i; j < count; j++)
            matrix[i][j] += ROW_DOT(row[j], weighed[i]);
}

/* how fast a body moves along each row. The rows are read as numbers one after the other: with rowSum() the compiler adds in another order, and the last bit follows it */
static void sub_168EE0(float *out, ContactRow *move, ContactRow *row, int count)
{
    int i;
    for (i = 0; i < count; i++) {
        float *a = &move->linear.x, *b = &row[i].linear.x;
        out[i] = a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[4] * b[4] + a[5] * b[5] + a[6] * b[6];
    }
}

/* the same for the second body, added */
static void sub_1690E0(float *out, ContactRow *move, ContactRow *row, int count)
{
    int i;
    for (i = 0; i < count; i++) {
        float *a = &row[i].linear.x, *b = &move->linear.x;
        out[i] += a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[4] * b[4] + a[5] * b[5] + a[6] * b[6];
    }
}

static __forceinline void rowApply(Body *b, ContactRow *r, float p)
{
    b->force[0] += r->linear.x * p;
    b->force[1] += r->linear.y * p;
    b->force[2] += r->linear.z * p;
    b->torque[0] += r->angular.x * p;
    b->torque[1] += r->angular.y * p;
    b->torque[2] += r->angular.z * p;
}

static __forceinline void rowWeigh(Body *b, ContactRow *out, ContactRow *row)
{
    out->linear.x = row->linear.x * b->invMass;
    out->linear.y = row->linear.y * b->invMass;
    out->linear.z = row->linear.z * b->invMass;
    out->angular.x = row->angular.x;
    out->angular.y = row->angular.y;
    out->angular.z = row->angular.z;
    matRotateVec(&b->unk000[16], &out->angular);
}

/* solve the rows of a joint between body a and b (or the world) together: `target` the speeds wanted, lo and hi the limits of the impulses,
   `soft` makes it give a little. The forces of the two bodies get what is needed.
   A bracket pair more or less anywhere in here can exchange base and index of an address (the compiler counts them) */
static void sub_169310(Body *a, Body *b, ContactRow *ja, ContactRow *jb, float *target, float *lo, float *hi, int count, float dt, float soft)
{
    float rate = 1.0f / dt;
    ContactRow fa, fb;
    float sum[8], push[8];
    float matrix[8][8];
    ContactRow mb[6], ma[6];
    int i;
    soft = rate * soft;
    for (i = 0; i < count; i++) {
        ContactRow *row = &ja[i];

        rowWeigh(a, &ma[i], row);
    }
    sub_1689F0(ma, matrix, ja, count);
    if (b) {
        for (i = 0; i < count; i++) {
            ContactRow *row = &jb[i];

            rowWeigh(b, &mb[i], row);
        }
        sub_168C50(mb, matrix, jb, count);
    }
    matrix[1][0] = matrix[0][1];
    matrix[2][0] = matrix[0][2];
    matrix[2][1] = matrix[1][2];
    matrix[3][0] = matrix[0][3];
    matrix[3][1] = matrix[1][3];
    matrix[3][2] = matrix[2][3];
    matrix[4][0] = matrix[0][4];
    matrix[4][1] = matrix[1][4];
    matrix[4][2] = matrix[2][4];
    matrix[4][3] = matrix[3][4];
    matrix[5][0] = matrix[0][5];
    matrix[5][1] = matrix[1][5];
    matrix[5][2] = matrix[2][5];
    matrix[5][3] = matrix[3][5];
    matrix[5][4] = matrix[4][5];
    fa.linear.x = a->velocity[0] * rate + a->force[0] * a->invMass;
    fa.linear.y = a->velocity[1] * rate + a->force[1] * a->invMass;
    fa.linear.z = a->velocity[2] * rate + a->force[2] * a->invMass;
    fa.angular.x = a->torque[0];
    fa.angular.y = a->torque[1];
    fa.angular.z = a->torque[2];
    matRotateVec(&a->unk000[16], &fa.angular);
    fa.angular.x += a->unk134[0] * rate;
    fa.angular.y += a->unk134[1] * rate;
    fa.angular.z += a->unk134[2] * rate;
    sub_168EE0(sum, &fa, ja, count);
    if (b) {
        fb.linear.x = b->velocity[0] * rate + b->force[0] * b->invMass;
        fb.linear.y = b->velocity[1] * rate + b->force[1] * b->invMass;
        fb.linear.z = b->velocity[2] * rate + b->force[2] * b->invMass;
        fb.angular.x = b->torque[0];
        fb.angular.y = b->torque[1];
        fb.angular.z = b->torque[2];
        matRotateVec(&b->unk000[16], &fb.angular);
        fb.angular.x += b->unk134[0] * rate;
        fb.angular.y += b->unk134[1] * rate;
        fb.angular.z += b->unk134[2] * rate;
        sub_1690E0(sum, &fb, jb, count);
    }
    for (i = 0; i < count; i++) {
        matrix[i][i] = matrix[i][i] + soft;
        sum[i] = 0.0f - (target[i] * rate - sum[i]);
    }
    sub_1584B0(matrix[0], push, sum, lo, hi, count, count * 4, 0.0000001f);
    for (i = 0; i < count; i++) {
        float p = push[i];
        rowApply(a, &ja[i], p);
        if (b)
            rowApply(b, &jb[i], p);
    }
}

/* friction of a joint: slows the turning of a body around the axis through pos, and the movement that comes with it.
   FORM UNCERTAIN: the original finishes the three sums of the force before the first store (0x16A247). The local for the force and the first projection written out
   are guesses, found while looking for the registers; the torque through a local too, or vecDot for the projection, does not match */
static void sub_16A0D0(int body, Vec3 *pos, Vec3 *axis, float amount)
{
    Body *b = BODY(body);
    float rate = dword_4E8CEC * amount;
    Vec3 v;
    float along, k;
    sub_166140(body, pos, axis, &v);
    along = (axis->x * v.x) + (axis->y * v.y) + (axis->z * v.z);
    if (absf(along) > FLT_EPSILON) {
        Vec3 r, t;
        float len2;
        vecSub(&r, pos, (Vec3 *)b->pos);
        vecCross(&t, &v, &r);
        len2 = (t.x * t.x) + (t.y * t.y) + (t.z * t.z);
        if (len2 > FLT_EPSILON) {
            float s = (divSqrt(1.0f, len2) * along) * rate;
            Vec3 force;
            force.x = b->force[0] + s * t.x;
            force.y = b->force[1] + s * t.y;
            force.z = b->force[2] + s * t.z;
            b->force[0] = force.x;
            b->force[1] = force.y;
            b->force[2] = force.z;
        }
    }
    k = 0.0f - ((b->unk134[0] * axis->x) + (b->unk134[1] * axis->y) + (b->unk134[2] * axis->z)) * rate;
    b->torque[0] += axis->x * k;
    b->torque[1] += axis->y * k;
    b->torque[2] += axis->z * k;
}

/* rotation of body a around the axis relative to b (or to the world), from the rest position; radians, -pi to pi */
static float sub_16A2F0(Body *a, Body *b, float *axis, float *rotation)
{
    float p[4], r[4], q[4];
    float angle;

    if (b) {
        quatConjugate(p, a->rotation);
        quatMul(r, p, b->rotation);
        quatConjugate(p, rotation);
        quatMul(q, r, p);
    } else {
        quatConjugate(p, a->rotation);
        quatConjugate(r, rotation);
        quatMul(q, p, r);
    }
    if ((q[0] * axis[0]) + (q[1] * axis[1]) + (q[2] * axis[2]) >= 0.0f)
        angle = (float)atan2(sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2]), q[3]);
    else
        angle = (float)atan2(sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2]), -q[3]);
    angle *= 2.0f;
    if (angle > 3.1415927f)
        angle -= 6.2831855f;
    if (angle < -3.1415927f)
        angle += 6.2831855f;
    return -angle;
}

static __inline void skewRows(ContactRow *row, Vec3 *r)
{
    vecCross(&row[0].angular, r, &row[0].linear);
    vecCross(&row[1].angular, r, &row[1].linear);
    vecCross(&row[2].angular, r, &row[2].linear);
}

/* an angle brought into -pi to pi */
static __forceinline float wrapPi(float x)
{
    while (x <= -3.1415927f)
        x += 6.2831855f;
    while (x > 3.1415927f)
        x -= 6.2831855f;
    return x;
}

/* solve a hinge: a joint that also keeps the axes of its two sides together, with limits, a motor (Joint.unk64) and friction that grows
   towards the limits */
static void sub_16A410(int joint, float dt)
{
    Joint *j = &dword_74C464[joint];
    Body *a = BODY(j->bodyA);
    Body *b = j->bodyB ? BODY(j->bodyB) : 0;
    Vec4 axisA, axisB, ra, rb, u, w;
    Vec3 c, p;
    float target[8], lo[8], hi[8];
    ContactRow jb[6], ja[6];
    float k, friction;
    int count, side;
    ja[0].linear.x = 1.0f;
    ja[0].linear.y = 0.0f;
    ja[0].linear.z = 0.0f;
    ja[1].linear.x = 0.0f;
    ja[1].linear.y = 1.0f;
    ja[1].linear.z = 0.0f;
    ja[2].linear.x = 0.0f;
    ja[2].linear.y = 0.0f;
    ja[2].linear.z = 1.0f;
    sub_152120(a->unk000, (Vec4 *)j->anchor[0], &ra);
    skewRows(ja, (Vec3 *)&ra);
    if (b) {
        jb[0].linear.x = -1.0f;
        jb[0].linear.y = 0.0f;
        jb[0].linear.z = 0.0f;
        jb[1].linear.x = 0.0f;
        jb[1].linear.y = -1.0f;
        jb[1].linear.z = 0.0f;
        jb[2].linear.x = 0.0f;
        jb[2].linear.y = 0.0f;
        jb[2].linear.z = -1.0f;
        sub_152120(b->unk000, (Vec4 *)j->anchor[1], &rb);
        skewRows(jb, (Vec3 *)&rb);
    }
    k = dword_4E8CEC * j->unk5C;
    if (b) {
        target[0] = (((b->pos[0] + rb.x) - ra.x) - a->pos[0]) * k;
        lo[0] = -FLT_MAX;
        hi[0] = FLT_MAX;
        target[1] = (((b->pos[1] + rb.y) - ra.y) - a->pos[1]) * k;
        lo[1] = -FLT_MAX;
        hi[1] = FLT_MAX;
        target[2] = (((b->pos[2] + rb.z) - ra.z) - a->pos[2]) * k;
        lo[2] = -FLT_MAX;
        hi[2] = FLT_MAX;
    } else {
        target[0] = ((j->anchor[1][0] - ra.x) - a->pos[0]) * k;
        lo[0] = -FLT_MAX;
        hi[0] = FLT_MAX;
        target[1] = ((j->anchor[1][1] - ra.y) - a->pos[1]) * k;
        lo[1] = -FLT_MAX;
        hi[1] = FLT_MAX;
        target[2] = ((j->anchor[1][2] - ra.z) - a->pos[2]) * k;
        lo[2] = -FLT_MAX;
        hi[2] = FLT_MAX;
    }
    sub_152120(a->unk000, (Vec4 *)j->axis[0], &axisA);
    sub_1512B0(&u, &w, &axisA, 1);
    ja[3].linear.x = 0.0f;
    ja[3].linear.y = 0.0f;
    ja[3].linear.z = 0.0f;
    ja[3].angular.x = u.x;
    ja[3].angular.y = u.y;
    ja[3].angular.z = u.z;
    ja[4].linear.x = 0.0f;
    ja[4].linear.y = 0.0f;
    ja[4].linear.z = 0.0f;
    ja[4].angular.x = w.x;
    ja[4].angular.y = w.y;
    ja[4].angular.z = w.z;
    if (b) {
        jb[3].linear.x = 0.0f;
        jb[3].linear.y = 0.0f;
        jb[3].linear.z = 0.0f;
        jb[3].angular.x = 0.0f - u.x;
        jb[3].angular.y = 0.0f - u.y;
        jb[3].angular.z = 0.0f - u.z;
        jb[4].linear.x = 0.0f;
        jb[4].linear.y = 0.0f;
        jb[4].linear.z = 0.0f;
        jb[4].angular.x = 0.0f - w.x;
        jb[4].angular.y = 0.0f - w.y;
        jb[4].angular.z = 0.0f - w.z;
        sub_152120(b->unk000, (Vec4 *)j->axis[1], &axisB);
    } else {
        axisB.x = j->axis[1][0];
        axisB.y = j->axis[1][1];
        axisB.z = j->axis[1][2];
    }
    vecCross(&c, (Vec3 *)&axisA, (Vec3 *)&axisB);
    target[3] = ((c.x * u.x) + (c.y * u.y) + (c.z * u.z)) * k;
    lo[3] = -FLT_MAX;
    hi[3] = FLT_MAX;
    target[4] = ((c.x * w.x) + (c.y * w.y) + (c.z * w.z)) * k;
    lo[4] = -FLT_MAX;
    hi[4] = FLT_MAX;
    friction = j->unk68;
    count = 5;
    side = 0;
    if (j->unk40 > -FLT_MAX && j->unk44 < FLT_MAX && j->unk44 > j->unk40) {
        float angle = sub_16A2F0(a, b, j->axis[0], j->rotation);
        float over = 0.0f;
        if (j->unk40 > angle) {
            side = 1;
            over = angle - j->unk40;
        } else if (angle > j->unk44) {
            over = angle - j->unk44;
            side = 2;
        }
        if ((j->unk64 == 0.0f || signOf(j->unk64) == signOf(over)) && side) {
            ja[5].linear.x = 0.0f;
            ja[5].linear.y = 0.0f;
            ja[5].linear.z = 0.0f;
            ja[5].angular.x = axisA.x;
            ja[5].angular.y = axisA.y;
            ja[5].angular.z = axisA.z;
            if (b) {
                jb[5].linear.x = 0.0f;
                jb[5].linear.y = 0.0f;
                jb[5].linear.z = 0.0f;
                jb[5].angular.x = 0.0f - axisA.x;
                jb[5].angular.y = 0.0f - axisA.y;
                jb[5].angular.z = 0.0f - axisA.z;
            }
            target[5] = 0.0f - over * k;
            if (j->unk40 == j->unk44) {
                lo[5] = -FLT_MAX;
                hi[5] = FLT_MAX;
            } else if (side == 1) {
                lo[5] = 0.0f;
                hi[5] = FLT_MAX;
            } else {
                lo[5] = -FLT_MAX;
                hi[5] = 0.0f;
            }
            if (j->unk7C)
                j->unk7C(joint, j->bodyA, j->bodyB);
            count = 6;
            friction = 0.0f;
        } else {
            if (j->unk64 != 0.0f) {
                ja[5].linear.x = 0.0f;
                ja[5].linear.y = 0.0f;
                ja[5].linear.z = 0.0f;
                ja[5].angular.x = axisA.x;
                ja[5].angular.y = axisA.y;
                ja[5].angular.z = axisA.z;
                if (b) {
                    jb[5].linear.x = 0.0f;
                    jb[5].linear.y = 0.0f;
                    jb[5].linear.z = 0.0f;
                    jb[5].angular.x = 0.0f - axisA.x;
                    jb[5].angular.y = 0.0f - axisA.y;
                    jb[5].angular.z = 0.0f - axisA.z;
                }
                target[5] = dword_4E8CEC * j->unk64;
                lo[5] = -FLT_MAX;
                hi[5] = FLT_MAX;
                count = 6;
            }
            if (j->unk6C > j->unk68) {
                float toLow = absf(wrapPi(j->unk40 - angle));
                float toHigh = absf(wrapPi(j->unk44 - angle));
                float left, half, t;

                if (toHigh > toLow)
                    left = absf(mathAngleDiffRad(angle, j->unk40));
                else
                    left = absf(mathAngleDiffRad(angle, j->unk44));
                half = absf(wrapPi(j->unk44 - j->unk40)) * 0.5f;
                t = (half - left) / half;
                friction = ((t * t) * (j->unk6C - j->unk68)) + j->unk68;
            }
        }
    }
    if (friction > 0.0f) {
        if (j->bodyB) {
            p.x = b->pos[0] + rb.x;
            p.y = b->pos[1] + rb.y;
            p.z = b->pos[2] + rb.z;
            sub_16A0D0(j->bodyB, &p, (Vec3 *)&axisB, friction);
        }
        p.x = a->pos[0] + ra.x;
        p.y = a->pos[1] + ra.y;
        p.z = a->pos[2] + ra.z;
        sub_16A0D0(j->bodyA, &p, (Vec3 *)&axisA, friction);
    }
    sub_169310(a, b, ja, jb, target, lo, hi, count, dt, j->unk60);
}

/* start of a tick: keep the forces, add gravity */
void sub_16B050(void)
{
    Body *b;
    for (b = dword_7A20C8; b; b = b->nextActive) {
        int i = b->unk1E4 & 0xFFFF;
        b->unk1B8 = (float *)dbAlloc(24);
        if (b->unk1B8) {
            b->unk1B8[0] = b->force[0];
            b->unk1B8[1] = b->force[1];
            b->unk1B8[2] = b->force[2];
            b->unk1B8[3] = b->torque[0];
            b->unk1B8[4] = b->torque[1];
            b->unk1B8[5] = b->torque[2];
        }
        if (!(b->flags & 0x40000))
            b->force[1] -= 9.8100004f / b->invMass;
        *(float *)&dword_74C48C[i * 32] = 0.0f;
    }
}

/* allocate a joint, -1 when full */
int jointAlloc(void)
{
    int i;
    int found = -1;
    Joint *j = dword_74C464;
    for (i = 0; i < 93; i++, j++) {
        if (!j->used) {
            word_74C470++;
            j->used = 1;
            j->owner = 0;
            found = i;
            break;
        }
    }
    return found;
}

int sub_16B170(int joint)
{
    return dword_74C464[joint].used != 0;
}

void jointFree(int joint)
{
    Joint *j = &dword_74C464[joint];
    word_74C470--;
    j->used = 0;
    j->owner = 0;
    j->unk7C = 0;
}

/* join two bodies, or one body and the world, at a point; -1 when there is no joint left */
int sub_16B1C0(int bodyA, int bodyB, float *pos)
{
    int joint = jointAlloc();
    if (joint != -1) {
        Joint *j = &dword_74C464[joint];
        Body *a = BODY(bodyA);
        Body *b = bodyB ? BODY(bodyB) : 0;
        j->unk5C = 0.2f;
        j->unk60 = 0.00001f;
        j->used = 2;
        j->bodyA = bodyA;
        j->bodyB = bodyB;
        j->unk64 = 0.0f;
        j->unk68 = j->unk6C = 0.0f;
        j->unk7C = 0;
        j->anchor[0][0] = pos[0] - a->pos[0];
        j->anchor[0][1] = pos[1] - a->pos[1];
        j->anchor[0][2] = pos[2] - a->pos[2];
        matInvRotateVec(a->unk000, j->anchor[0]);
        if (b) {
            j->anchor[1][0] = pos[0] - b->pos[0];
            j->anchor[1][1] = pos[1] - b->pos[1];
            j->anchor[1][2] = pos[2] - b->pos[2];
            matInvRotateVec(b->unk000, j->anchor[1]);
        } else {
            j->anchor[1][0] = pos[0];
            j->anchor[1][1] = pos[1];
            j->anchor[1][2] = pos[2];
        }
    }
    return joint;
}

void sub_16B300(int joint, int side, float *v)
{
    Joint *j = &dword_74C464[joint];
    j->anchor[side][0] = v[0];
    j->anchor[side][1] = v[1];
    j->anchor[side][2] = v[2];
}

/* take the present rotation of the two bodies as the rest position */
static void sub_16B330(Joint *j, Body *a, Body *b)
{
    float q[4];
    if (b) {
        quatConjugate(q, a->rotation);
        quatMul(j->rotation, q, b->rotation);
    } else {
        quatConjugate(j->rotation, a->rotation);
    }
}

/* join two bodies, or one body and the world, at a point and around an axis; -1 when there is no joint left */
int sub_16B380(int bodyA, int bodyB, float *pos, float *axis)
{
    int joint = jointAlloc();
    Joint *j;
    Body *a, *b;

    if (joint != -1) {
        j = &dword_74C464[joint];
        a = BODY(bodyA);
        b = bodyB ? BODY(bodyB) : 0;
        j->unk40 = -FLT_MAX;
        j->unk44 = FLT_MAX;
        j->unk5C = 0.2f;
        j->unk60 = 0.00001f;
        j->unk7C = 0;
        j->used = 3;
        j->bodyA = bodyA;
        j->bodyB = bodyB;
        j->unk64 = 0.0f;
        j->unk68 = j->unk6C = 0.0f;
        j->anchor[0][0] = pos[0] - a->pos[0];
        j->anchor[0][1] = pos[1] - a->pos[1];
        j->anchor[0][2] = pos[2] - a->pos[2];
        matInvRotateVec(a->unk000, j->anchor[0]);
        j->axis[0][0] = axis[0];
        j->axis[0][1] = axis[1];
        j->axis[0][2] = axis[2];
        matInvRotateVec(a->unk000, j->axis[0]);
        if (b) {
            j->anchor[1][0] = pos[0] - b->pos[0];
            j->anchor[1][1] = pos[1] - b->pos[1];
            j->anchor[1][2] = pos[2] - b->pos[2];
            matInvRotateVec(b->unk000, j->anchor[1]);
            j->axis[1][0] = axis[0];
            j->axis[1][1] = axis[1];
            j->axis[1][2] = axis[2];
            matInvRotateVec(b->unk000, j->axis[1]);
        } else {
            j->anchor[1][0] = pos[0];
            j->anchor[1][1] = pos[1];
            j->anchor[1][2] = pos[2];
            j->axis[1][0] = axis[0];
            j->axis[1][1] = axis[1];
            j->axis[1][2] = axis[2];
        }
        sub_16B330(j, a, b);
        sub_16A2F0(a, b, j->axis[0], j->rotation);
    }
    return joint;
}

void sub_16B550(int joint, float *q)
{
    float *p = dword_74C464[joint].rotation;
    float x = q[0], y = q[1], z = q[2], w = q[3];
    p[0] = x;
    p[1] = y;
    p[2] = z;
    p[3] = w;
}

void sub_16B590(int joint, int side, float *v)
{
    Joint *j = &dword_74C464[joint];
    j->axis[side][0] = v[0];
    j->axis[side][1] = v[1];
    j->axis[side][2] = v[2];
}

void sub_16B5D0(int joint, int side, float *out)
{
    Joint *j = &dword_74C464[joint];
    Body *body[2];
    body[0] = BODY(j->bodyA);
    body[1] = j->bodyB ? BODY(j->bodyB) : 0;
    if (body[side]) {
        out[0] = j->anchor[side][0];
        out[1] = j->anchor[side][1];
        out[2] = j->anchor[side][2];
        matRotateVec(body[side]->unk000, (Vec3 *)out);
        out[0] += body[side]->pos[0];
        out[1] += body[side]->pos[1];
        out[2] += body[side]->pos[2];
    } else {
        out[0] = j->anchor[1][0];
        out[1] = j->anchor[1][1];
        out[2] = j->anchor[1][2];
    }
}

void sub_16B6B0(void)
{
    int i;
    word_74C454 = 0;
    for (i = 0; word_74C454 < word_74C470 && i < 93; i++) {
        Joint *j = &dword_74C464[i];
        if (j->used && ((j->bodyA && BODY(j->bodyA)->unk1C8 > 0) || (j->bodyB && BODY(j->bodyB)->unk1C8 > 0))) {
            sub_167880(j->bodyA);
            if (j->bodyB)
                sub_167880(j->bodyB);
            dword_74C498[word_74C454++] = i;
        }
    }
}

void sub_16B790(int body, int a, int b)
{
    Body *p = BODY(body);
    p->unk1C9 = a;
    p->unk1CA = b;
}

void sub_16B7C0(int joint, JointCallback value)
{
    dword_74C464[joint].unk7C = value;
}

void sub_16B7E0(int joint, float value)
{
    Joint *j = &dword_74C464[joint];
    j->unk68 = j->unk6C = value;
}

void sub_16B800(int joint, float a, float b)
{
    Joint *j = &dword_74C464[joint];
    j->unk68 = a;
    j->unk6C = b;
}

void sub_16B830(int joint, float value)
{
    dword_74C464[joint].unk5C = value;
}

void sub_16B850(int joint, int value)
{
    dword_74C464[joint].owner = value;
}

void sub_16B870(int joint, float a, float b)
{
    Joint *j = &dword_74C464[joint];
    j->unk40 = a;
    j->unk44 = b;
}

void sub_16B8A0(int joint, float value)
{
    dword_74C464[joint].unk64 = value;
}

/* first joint of an owner, -1 if none */
int sub_16B8C0(int owner)
{
    int i;
    Joint *j = dword_74C464;
    for (i = 0; i < 93; i++, j++) {
        if (!word_74C470)
            break;
        if (j->used && j->owner == owner)
            return i;
    }
    return -1;
}

void sub_16B900(int joint, int *bodyA, int *bodyB)
{
    Joint *j = &dword_74C464[joint];
    if (bodyA)
        *bodyA = j->bodyA;
    if (bodyB)
        *bodyB = j->bodyB;
}

float sub_16B930(int joint)
{
    Joint *j = &dword_74C464[joint];
    Body *b = 0;
    Body *a = BODY(j->bodyA);
    if (j->bodyB)
        b = BODY(j->bodyB);
    return sub_16A2F0(a, b, j->axis[0], j->rotation);
}

/* add the masses of the shapes of a prop, with the origin moved by (x, y, z); shown: only parts that are shown count
   (the fields of MassInfo and the formulas fit a sphere, a box and a capsule with a least size and a least mass)
   The common centre is written with the inverse of the mass and both products in brackets, a guess: only the order of its sums shows it (16BE25, 16BE40) */
static void sub_16B990(MassInfo *out, Prop *prop, Surface *material, float x, float y, float z, int shown)
{
    ObjModel *model = prop->obj->model;
    MassInfo m;
    int i, j;
    massClear(out);
    for (i = 0; i < model->numParts; i++) {
        RoomMesh *part = modelPart(model, i);
        if (!shown || !part->parts || (part->parts & prop->obj->shownParts)) {
            for (j = 0; j < part->numShapes; j++) {
                Shape *shape = &part->shapes[j];
                switch (shape->type) {
                case 2:
                    massCapsule(&m, material->density, shape->size.x, shape->size.y);
                    break;
                case 1:
                    massBox(&m, material->density, shape->size.x * 2.0f, shape->size.y * 2.0f, shape->size.z * 2.0f);
                    break;
                case 0:
                    massSphere(&m, material->density, shape->size.x);
                    break;
                }
                massMove(&m, shape->pos.x + x, shape->pos.y + y, shape->pos.z + z);
                massAdd(out, &m);
            }
        }
    }
}

/* mass of a prop made of a material, about its centre of mass; parts that are not shown count only when none is */
static void sub_16BF20(unsigned char kind, MassInfo *out, Prop *prop, int shown)
{
    Surface *material = sub_2561B0(kind);
    Vec3 centre;
    if (shown) {
        int mask = partMask(prop->obj);
        if (mask && !(prop->obj->shownParts & mask))
            shown = 0;
    }
    sub_16B990(out, prop, material, 0.0f, 0.0f, 0.0f, shown);
    centre.x = out->centre[0];
    centre.y = out->centre[1];
    centre.z = out->centre[2];
    sub_16B990(out, prop, material, 0.0f - out->centre[0], 0.0f - out->centre[1], 0.0f - out->centre[2], shown);
    out->centre[0] = centre.x;
    out->centre[1] = centre.y;
    out->centre[2] = centre.z;
}

int sub_16C020(unsigned char kind)
{
    switch (kind) {
    case 0:
        return word_74C45C[0] > 0;
    case 1:
        return word_74C45C[1] < dword_74C49C[0] + 88;
    case 2:
        return word_74C45C[2] > word_74C45C[1];
    }
    return 0;
}

/* remember a push for the handler of a prop; it is told at the end of the tick, sub_16C0D0 */
static void sub_16C070(Prop *prop, BodyPush *push)
{
    if (dword_74C484 && dword_74C474 && dword_74C47C && dword_74C490 < dword_74C47C) {
        dword_74C484[dword_74C490] = prop;
        dword_74C474[dword_74C490] = *push;
        dword_74C490++;
    }
}

/* hand the collected events to the props and free the lists */
void sub_16C0D0(void)
{
    if (dword_74C484 && dword_74C474) {
        while (dword_74C490 && dword_74C490--) {
            Prop *p = dword_74C484[dword_74C490];
            if (p && dword_74C474[dword_74C490].prop && p->handler[7])
                p->handler[7](p, (int)&dword_74C474[dword_74C490]);
        }
        memFree(dword_74C484);
        memFree(dword_74C474);
        dword_74C484 = 0;
        dword_74C474 = 0;
        dword_74C47C = 0;
        dword_74C490 = 0;
    }
}

/* Body for a prop from one of three groups (kind 0, 1, 2); the oldest of kind 2 is removed when there is no room. 0: none. */
int sub_16C170(Prop *prop, unsigned char kind)
{
    int i, handle, old;
    Body *b;
    switch (kind) {
    case 0:
        if (word_74C45C[kind] == 0)
            return 0;
        word_74C45C[kind]--;
        i = dword_74C488[word_74C45C[kind]];
        break;
    case 1:
        if (word_74C45C[kind] >= dword_74C49C[0] + 88)
            return 0;
        if (word_74C45C[kind] == word_74C45C[2]) {
            old = sub_165700();
            if (!old)
                return 0;
            propFree(dword_74C46C[old & 0xFFFF]);
        }
        i = dword_74C488[word_74C45C[kind]++];
        break;
    case 2:
        if (word_74C45C[kind] == word_74C45C[1]) {
            old = sub_165700();
            if (!old)
                return 0;
            propFree(dword_74C46C[old & 0xFFFF]);
        }
        word_74C45C[kind]--;
        i = dword_74C488[word_74C45C[kind]];
        break;
    default:
        return 0;
    }
    handle = dword_74C480[i];
    b = BODY(handle);
    b->unk1CD = kind;
    b->unk1E4 = handle;
    dword_74C46C[i] = prop;
    dword_74C494[i] = dword_7DE318;
    memset(&dword_74C48C[i * 32], 0, 32);
    b->unk1C8 = -1;
    b->nextActive = 0;
    b->prevActive = 0;
    b->next = dword_7A20CC;
    b->unk1F0 = 0;
    if (dword_7A20CC)
        dword_7A20CC->unk1F0 = (int)b;
    dword_7A20CC = b;
    return handle;
}

/* free a body and its joints */
void sub_16C300(int body)
{
    int i, slot;
    int index = body & 0xFFFF;
    Body *b;
    sub_1677E0(body);
    b = &dword_74C458[index];
    for (i = 0; i < 93; i++) {
        if ((dword_74C464[i].bodyA == body || dword_74C464[i].bodyB == body) && dword_74C464[i].used) {
            word_74C470--;
            dword_74C464[i].used = 0;
            dword_74C464[i].owner = 0;
            dword_74C464[i].unk7C = 0;
        }
    }
    if (!b->unk1F0)
        dword_7A20CC = b->next;
    else
        ((Body *)b->unk1F0)->next = b->next;
    if (b->next)
        b->next->unk1F0 = b->unk1F0;
    b->next = 0;
    b->unk1F0 = 0;
    dword_74C46C[index] = 0;
    dword_74C480[index] |= 0x10000;
    slot = word_74C45C[0];
    switch ((unsigned char)b->unk1CD) {
    case 2:
        slot = word_74C45C[2];
    case 0:
        dword_74C488[slot] = index;
        word_74C45C[(unsigned char)b->unk1CD]++;
        break;
    case 1:
        word_74C45C[1]--;
        dword_74C488[word_74C45C[(unsigned char)b->unk1CD]] = index;
        break;
    }
}

/* number of bodies besides the fixed ones for this level, and the memory of the module */
void sub_16C430(void)
{
    if (dword_79094C > 100) {
        dword_74C49C[0] = 40;
    } else if (byte_7DE455 == 10 || (g_gameFlags & 0x40)) {
        switch (dword_79094C) {
        case 2:
        case 81:
            dword_74C49C[0] = 40;
            break;
        case 18:
            dword_74C49C[0] = 200;
            break;
        case 1:
            dword_74C49C[0] = 90;
            break;
        case 5:
            dword_74C49C[0] = 180;
            break;
        case 14:
            dword_74C49C[0] = 70;
            break;
        case 4:
        case 9:
        case 11:
        case 17:
        case 22:
        case 68:
            dword_74C49C[0] = 120;
            break;
        case 6:
            dword_74C49C[0] = 100;
            break;
        case 26:
            dword_74C49C[0] = 50;
            break;
        default:
            dword_74C49C[0] = 100;
            break;
        }
    } else {
        dword_74C49C[0] = 50;
    }
    dword_74C458 = (Body *)memAllocAligned(64, (dword_74C49C[0] + 96) * sizeof(Body), 1);
    dword_74C480 = (unsigned int *)memAllocAligned(64, (dword_74C49C[0] + 96) * 4, 1);
    dword_74C46C = (Prop **)memAllocAligned(64, (dword_74C49C[0] + 96) * 4, 1);
    dword_74C48C = (char *)memAllocAligned(64, (dword_74C49C[0] + 96) * 32, 1);
    dword_74C494 = (unsigned int *)memAllocAligned(64, (dword_74C49C[0] + 96) * 4, 1);
    dword_74C488 = (unsigned short *)memAllocAligned(64, (dword_74C49C[0] + 96) * 2, 1);
    dword_74C464 = (Joint *)memAlloc(93 * sizeof(Joint), 1);
    dword_74C498 = (unsigned short *)memAlloc(93 * 2, 1);
    dword_74C478 = (Contact *)memAlloc(500 * sizeof(Contact), 1);
    sub_165840();
}

/* add a force */
void sub_16C630(int body, float *v)
{
    Body *b = BODY(body);
    b->force[0] += v[0];
    b->force[1] += v[1];
    b->force[2] += v[2];
    sub_167880(body);
}

/* add a torque */
void sub_16C6A0(int body, float *v)
{
    Body *b = BODY(body);
    b->torque[0] += v[0];
    b->torque[1] += v[1];
    b->torque[2] += v[2];
    sub_167880(body);
}

void sub_16C710(int body, Vec3 *pos, Vec3 *force)
{
    Body *b = BODY(body);
    Vec3 r, t;
    b->force[0] += force->x;
    b->force[1] += force->y;
    b->force[2] += force->z;
    r.x = pos->x - b->pos[0];
    r.y = pos->y - b->pos[1];
    r.z = pos->z - b->pos[2];
    vecCross(&t, &r, force);
    b->torque[0] += t.x;
    b->torque[1] += t.y;
    b->torque[2] += t.z;
    sub_167880(body);
}

void sub_16C820(int body, Vec3 *pos, Vec3 *force)
{
    Body *b = BODY(body);
    Vec3 r, t;
    r.x = pos->x - b->pos[0];
    r.y = pos->y - b->pos[1];
    r.z = pos->z - b->pos[2];
    vecCross(&t, &r, force);
    b->torque[0] += t.x;
    b->torque[1] += t.y;
    b->torque[2] += t.z;
    sub_167880(body);
}

/* add the force that gives a body the acceleration v */
void sub_16C8F0(int body, Vec3 *v)
{
    Body *b = BODY(body);
    if (b->invMass > 0.0f) {
        float m = 1.0f / b->invMass;
        b->force[0] += v->x * m;
        b->force[1] += v->y * m;
        b->force[2] += v->z * m;
    }
    sub_167880(body);
}

/* sub_16C710 with the force that gives the acceleration v */
void sub_16C980(int body, Vec3 *pos, Vec3 *v)
{
    Body *b = BODY(body);
    if (b->invMass > 0.0f) {
        Vec3 force;
        float m = 1.0f / b->invMass;
        force.x = v->x * m;
        force.y = v->y * m;
        force.z = v->z * m;
        sub_16C710(body, pos, &force);
    }
}


typedef struct Box { Vec3 lo, hi; } Box;

/* move an active body on by dt seconds */
void sub_16CA00(Body *b, float dt)
{
    Prop *prop = dword_74C46C[b->unk1E4 & 0xFFFF];
    float a[16], t[16];
    float w[4], q[4];
    float m, half;
    float *rot = b->rotation;
    Vec3 v, acc;
    m = b->invMass * dt;
    half = dt * 0.5f;
    b->pos[0] += b->velocity[0] * dt;
    b->pos[1] += b->velocity[1] * dt;
    b->pos[2] += b->velocity[2] * dt;
    acc.x = b->force[0] - b->velocity[0] * 0.001f;
    acc.y = b->force[1] - b->velocity[1] * 0.001f;
    acc.z = b->force[2] - b->velocity[2] * 0.001f;
    b->velocity[0] += acc.x * m;
    b->velocity[1] += acc.y * m;
    b->velocity[2] += acc.z * m;
    w[0] = b->unk134[0] * half;
    w[1] = b->unk134[1] * half;
    w[2] = b->unk134[2] * half;
    w[3] = 0.0f;
    quatMul(q, w, rot);
    rot[0] += q[0];
    rot[1] += q[1];
    rot[2] += q[2];
    rot[3] += q[3];
    quatNormalise(rot);
    quatToMatrix(b->unk000, rot);
    sub_1530E0(a, b->unk000);
    matMul(t, b->matrix, b->unk000);
    matMul(&b->unk000[16], a, t);
    b->unk128[0] += b->torque[0] * dt;
    b->unk128[1] += b->torque[1] * dt;
    b->unk128[2] += b->torque[2] * dt;
    v.x = b->unk128[0];
    v.y = b->unk128[1];
    v.z = b->unk128[2];
    matRotateVec(&b->unk000[16], &v);
    b->unk134[0] = v.x;
    b->unk134[1] = v.y;
    b->unk134[2] = v.z;
    if (prop && prop->kind == 0x400000)
        sub_1753A0(prop, dt);
}

/* contacts of the characters in use with the bodies around them: two spheres' worth of a capsule against each shape. Vehicles are left out for
   those that sit in one, and take hold of a player that may drive them (guess, sub_17E5C0) */
void sub_16CCD0(ContactQuery *query)
{
    float box[6];
    int i, j;
    for (i = 0; i < dword_74C37C; i++) {
        Chr *chr = dword_7A3580[i];
        Prop *prop = chr->prop;
        if (!sub_3520B0(&chr->ragdoll) && (prop->flags & 0x60) && !(chr->flags24 & 8)
            && !((byte_7DE455 == 10 ? chr->flags10 : chr->flags18) & 1) && !(chr->flagsAA8 & 1)) {
            Prop *list[20];
            Vec3 pos;
            float radius, half, speed;
            int count;
            pos.x = prop->centre.x + prop->pos.x;
            pos.y = prop->centre.y + prop->pos.y;
            pos.z = prop->centre.z + prop->pos.z;
            radius = dword_53A3C8[chr->type48].unk24 * 1.4142135f;
            half = dword_53A3C8[chr->type48].unk1C * 0.5f;
            box[0] = pos.x - radius;
            box[1] = pos.y - half;
            box[2] = pos.z - radius;
            box[3] = radius + pos.x;
            box[4] = half + pos.y;
            box[5] = radius + pos.z;
            if (prop->player)
                speed = chr->turnSpeed;
            else
                speed = (prop->velocity.x * prop->velocity.x) + (prop->velocity.z * prop->velocity.z);
            count = 0;
            for (j = 0; j < prop->numRooms; j++)
                if (prop->rooms[j] > 0 && prop->rooms[j] <= 200)
                    count = sub_A2EE0(prop->rooms[j], box, (void **)list, count, 20, 122);
            for (j = 0; j < count; j++) {
                Prop *other = list[j];
                Body *b;
                int still, otherFlags;
                if (!other->body)
                    continue;
                b = BODY(other->body);
                still = 0;
                if (other->kind == 0x400000) {
                    if ((chr->prop && chr->index >= g_numPlayers && ((chr->prop->flags & 0x100) || !(chr->prop->room & 0xFFFF)))
                        || sub_17A120(chr))
                        continue;
                    if ((sub_177950(other) & 0x10000) && sub_176910(other, prop)) {
                        sub_17E5C0(other, prop, 1);
                        continue;
                    }
                } else {
                    int flags = b->flags;
                    if (!(flags & 0x1000100))
                        still = 1;
                    if ((other->body & 0x80000000) && !(0.01f > absf(speed)))
                        still = 1;
                    if ((flags & 0x200000) && !(flags & 0x1000000) && !(0.01f > absf(speed)))
                        continue;
                }
                if (!still) {
                    float matrix[16];
                    Vec3 at;
                    float size[2];

                    sub_153240(matrix);
                    otherFlags = other->flags;
                    at.x = pos.x;
                    at.y = pos.y;
                    at.z = pos.z;
                    size[0] = radius;
                    size[1] = (dword_53A3C8[chr->type48].unk1C * 0.5f) + radius;
                    if (otherFlags & 0x8000)
                        sub_1671E0(other->body, &at, (Vec3 *)size, matrix, 0, prop, &query->first);
                    else
                        sub_93BB0(other->obj, &at, (Vec3 *)size, matrix, 0, prop, query, 0, 0x24000);
                }
            }
        }
    }
}

/* what a body does not touch: another body with a lower number that is awake finds the pair itself; bodies of other groups; flag 0x40: things
   without a body */
static __inline int bodyIgnores(Body *b, int self, Prop *other)
{
    if ((other->body & 0xFFFF) > self && (!other->body || BODY(other->body)->unk1C8 > 0))
        return 1;
    if (!sub_166B60((unsigned char)b->unk1CA, other->body))
        return 1;
    if (!other->body && (b->flags & 0x40))
        return 1;
    return 0;
}

/* contacts of an active body with the props around it that its path of this tick may touch */
static void sub_16D0C0(ContactQuery *query, Body *b, Prop *prop, float dt)
{
    float radius = (b->unk17C[0] + b->unk17C[1] + b->unk17C[2]) * 0.33333334f;
    int self = b->unk1E4 & 0xFFFF;
    int skip = 56;
    int count, i;
    Vec3 centre, move, from, to;
    float box[6];
    Prop *list[20];
    if (b->flags & 0x20000)
        skip = 58;
    move.x = b->velocity[0] * dt;
    move.y = b->velocity[1] * dt;
    move.z = b->velocity[2] * dt;
    centre.x = b->massCentre[0];
    centre.y = b->massCentre[1];
    centre.z = b->massCentre[2];
    matRotateVec(b->unk000, &centre);
    from.x = b->pos[0] - centre.x;
    from.y = b->pos[1] - centre.y;
    from.z = b->pos[2] - centre.z;
    to.x = from.x + move.x;
    to.y = from.y + move.y;
    to.z = from.z + move.z;
    box[0] = (to.x > from.x ? from.x : to.x) - radius;
    box[1] = (to.y > from.y ? from.y : to.y) - radius;
    box[2] = (to.z > from.z ? from.z : to.z) - radius;
    box[3] = (from.x > to.x ? from.x : to.x) + radius;
    box[4] = (from.y > to.y ? from.y : to.y) + radius;
    box[5] = (from.z > to.z ? from.z : to.z) + radius;
    count = 0;
    for (i = 0; i < prop->numRooms; i++)
        if (prop->rooms[i] > 0 && prop->rooms[i] <= 200)
            count = sub_A2EE0(prop->rooms[i], box, (void **)list, count, 20, skip);
    for (i = 0; i < count; i++) {
        Prop *other = list[i];
        if (!bodyIgnores(b, self, other))
            sub_92360(other->obj, &from, &move, radius, 0, prop, query, 1, 0x24000);
    }
}

/* contacts of an active body with the props around it; its flag 0x20000: also (guess) those of kind 2 */
static void sub_16D380(Prop *prop, ContactQuery *query, Body *b)
{
    ObjModel *model = prop->obj->model;
    int self = prop->body & 0xFFFF;
    int first = 1;
    int skip = 56;
    int count, i, j, k;
    Vec3 offset, centre;
    Box box;
    Prop *list[20];
    if (b->flags & 0x20000)
        skip = 58;
    centre.x = b->massCentre[0];
    centre.y = b->massCentre[1];
    centre.z = b->massCentre[2];
    matRotateVec(b->unk000, &centre);
    offset.x = b->pos[0] - centre.x;
    offset.y = b->pos[1] - centre.y;
    offset.z = b->pos[2] - centre.z;
    for (i = 0; i < model->numParts; i++) {
        RoomMesh *part = modelPart(model, i);
        if (part->parts && !(part->parts & prop->obj->shownParts))
            continue;
        for (j = 0; j < part->numShapes; j++) {
            Shape *shape = &part->shapes[j];
            Vec3 half, at;
            Box now;
            switch (shape->type) {
            case 2:
                half.x = shape->size.x;
                half.y = shape->size.y;
                half.z = shape->size.x;
                break;
            case 1:
                half.x = shape->size.x;
                half.y = shape->size.y;
                half.z = shape->size.z;
                break;
            case 0:
                half.x = shape->size.x;
                half.y = shape->size.x;
                half.z = shape->size.x;
                break;
            }
            at.x = shape->pos.x;
            at.y = shape->pos.y;
            at.z = shape->pos.z;
            sub_9E840(b->unk000, &half, &at);
            at.x += offset.x;
            at.y += offset.y;
            at.z += offset.z;
            now.lo.x = at.x - half.x;
            now.lo.y = at.y - half.y;
            now.lo.z = at.z - half.z;
            now.hi.x = at.x + half.x;
            now.hi.y = at.y + half.y;
            now.hi.z = at.z + half.z;
            if (first) {
                first = 0;
                box = now;
            } else {
                box.lo.x = now.lo.x > box.lo.x ? box.lo.x : now.lo.x;
                box.lo.y = now.lo.y > box.lo.y ? box.lo.y : now.lo.y;
                box.lo.z = now.lo.z > box.lo.z ? box.lo.z : now.lo.z;
                box.hi.x = box.hi.x > now.hi.x ? box.hi.x : now.hi.x;
                box.hi.y = box.hi.y > now.hi.y ? box.hi.y : now.hi.y;
                box.hi.z = box.hi.z > now.hi.z ? box.hi.z : now.hi.z;
            }
        }
    }
    count = 0;
    for (i = 0; i < prop->numRooms; i++)
        if (prop->rooms[i] > 0 && prop->rooms[i] <= 200)
            count = sub_A2EE0(prop->rooms[i], &box.lo.x, (void **)list, count, 20, skip);
    for (k = 0; k < count; k++) {
        Prop *other = list[k];
        int how;
        if (bodyIgnores(b, self, other))
            continue;
        if (other->body && ((prop->flags & 0x8000) || (other->flags & 0x8000)))
            how = 1;
        else if ((other->def->flags & 0x1000000) || (other->flags & 0x4000))
            how = 0;
        else
            how = 2;
        for (i = 0; i < model->numParts; i++) {
            RoomMesh *part = modelPart(model, i);
            if (part->parts && !(part->parts & prop->obj->shownParts))
                continue;
            for (j = 0; j < part->numShapes; j++) {
                Shape *shape = &part->shapes[j];
                Vec3 at;
                at.x = shape->pos.x;
                at.y = shape->pos.y;
                at.z = shape->pos.z;
                matRotateVec(b->unk000, &at);
                at.x += offset.x;
                at.y += offset.y;
                at.z += offset.z;
                if (shape->type == 0) {
                    switch (how) {
                    default:
                        sub_929C0(list[k]->obj, &at, shape->size.x, j, prop, query, 1, 0x24000);
                        break;
                    case 1:
                        sub_166B90(list[k]->body, &at, shape->size.x, j, prop, &query->first);
                        break;
                    case 0:
                        sub_A5070(list[k], &at, shape->size.x, j, prop, query);
                        break;
                    }
                } else if (shape->type == 1) {
                    Vec3 *size = &shape->size;
                    switch (how) {
                    default:
                        sub_92F30(list[k]->obj, &at, size, b->unk000, j, prop, query, 1, 0x24000);
                        break;
                    case 1:
                        sub_166E70(list[k]->body, &at, size, b->unk000, j, prop, &query->first);
                        break;
                    case 0:
                        sub_A5290(list[k], &at, size, b->unk000, j, prop, query);
                        break;
                    }
                } else if (shape->type == 2) {
                    Vec3 *size = &shape->size;
                    switch (how) {
                    default:
                        sub_93BB0(list[k]->obj, &at, size, b->unk000, j, prop, query, 1, 0x24000);
                        break;
                    case 1:
                        sub_1671E0(list[k]->body, &at, size, b->unk000, j, prop, &query->first);
                        break;
                    case 0:
                        sub_A54E0(list[k], &at, size, b->unk000, j, prop, query);
                        break;
                    }
                }
            }
        }
    }
}

/* vecCross written in place: sub_16DA90 and sub_16DF60 (through the function the products come in another order there) */
#define CROSS(out, a, b) { \
    (out)->x = ((a)->y * (b)->z) - ((a)->z * (b)->y); \
    (out)->y = ((a)->z * (b)->x) - ((a)->x * (b)->z); \
    (out)->z = ((a)->x * (b)->y) - ((a)->y * (b)->x); \
}

/* friction of a body against something fixed: `speed` along the normal, `v` the whole speed, `impulse` the one along the normal
   NONMATCHING: 6 instructions at the end: which factor is loaded first in the z of k and in d.y; the order of all sums is the original's (the brackets of k state it, z first).
   The brackets round `0.0f - speed` are not explained: without them 64 instructions differ. Differential test: INCOMPLETE with seeds 1, 77 and 5303 (34, 47 and 42 conclusive runs, none different);
   on 600 made-up valid records the same, 100% of the code run */
static int sub_16DA90(int body, Contact *c, float friction, float roll, float speed, Vec3 *v, float impulse)
{
    Body *b = BODY(body);
    int skip = 0;
    if (b->unk1E8)
        skip = b->unk1E8(body, c, friction, speed, v, impulse);
    if (friction > 0.0f && impulse > 0.0f && !(b->flags & 1) && !skip) {
        Vec3 t, r, n, p, w, d;
        float limit, along, slow, push, mass;
        limit = (0.0f - friction) * impulse;
        vecAddScaled(&t, v, &c->normal, (0.0f - speed));
        r.x = c->pos.x - b->pos[0];
        r.y = c->pos.y - b->pos[1];
        r.z = c->pos.z - b->pos[2];
        n.x = t.x;
        n.y = t.y;
        n.z = t.z;
        NORMALIZE(n.x, n.y, n.z);
        along = vecDot(&n, &t);
        push = sub_166260(body, &r, &n, 0.0f - along);
        push = MAX(push, limit);
        slow = absf(along);
        if (slow < 0.1f)
            push = (slow * 10.0f) * push;
        p.x = push * n.x;
        p.y = push * n.y;
        p.z = push * n.z;
        CROSS(&t, &r, &p);
        b->unk128[0] += t.x;
        b->unk128[1] += t.y;
        b->unk128[2] += t.z;
        mass = b->invMass;
        d.x = mass * p.x;
        d.y = mass * p.y;
        d.z = mass * p.z;
        b->velocity[0] += d.x;
        b->velocity[1] += d.y;
        b->velocity[2] += d.z;
        w.x = b->unk128[0];
        w.y = b->unk128[1];
        w.z = b->unk128[2];
        matRotateVec(&b->unk000[16], &w);
        b->unk134[0] = w.x;
        b->unk134[1] = w.y;
        b->unk134[2] = w.z;
        if (b->flags & 0x80) {
            float f = bodyMass(body) * roll * 9.8100004f;
            float k;
            CROSS(&w, (Vec3 *)b->unk134, &r);
            w.x = f * w.x;
            w.y = f * w.y;
            w.z = f * w.z;
            CROSS(&t, &w, &r);
            b->torque[0] += t.x;
            b->torque[1] += t.y;
            b->torque[2] += t.z;
            k = 0.0f - (((c->normal.z * b->unk134[2]) + (c->normal.y * b->unk134[1])) + (c->normal.x * b->unk134[0])) * f;
            d.x = k * c->normal.x;
            d.y = k * c->normal.y;
            d.z = k * c->normal.z;
            b->torque[0] += d.x;
            b->torque[1] += d.y;
            b->torque[2] += d.z;
        }
    }
    return 1;
}

/* the same for two bodies
   NONMATCHING: as sub_16DA90; 39 of 442 instructions, 20 besides registers, 8 bytes short: the torque of body 1 (0x16E3BF to 0x16E496). The pointer to the normal is a guess, by the habit of other functions; the step written out
   and the sum by vecDot are as in the matching functions of the file; the brackets of k state the order, which differs between the two bodies. The original loads the inverse mass three times here, once in sub_16DA90. Differential test: INCOMPLETE (made-up pointers, none different);
   on 600 made-up valid records the same, 100% of the code run */
static int sub_16DF60(int body1, int body2, Contact *c, float friction, float roll, float speed, Vec3 *v, float impulse)
{
    Body *b1 = BODY(body1);
    Body *b2 = BODY(body2);
    int skip1 = 0, skip2 = 0;
    if (b1->unk1E8)
        skip1 = b1->unk1E8(body1, c, friction, speed, v, impulse);
    if (b2->unk1E8)
        skip2 = b2->unk1E8(body2, c, friction, speed, v, impulse);
    if (friction > 0.0f && impulse > 0.0f) {
        Vec3 t, r1, r2, n, p, w, d;
        float limit, along, push;
        Vec3 *normal = &c->normal;
        limit = (0.0f - friction) * impulse;
        r1.x = c->pos.x - b1->pos[0];
        r1.y = c->pos.y - b1->pos[1];
        r1.z = c->pos.z - b1->pos[2];
        r2.x = c->pos.x - b2->pos[0];
        r2.y = c->pos.y - b2->pos[1];
        r2.z = c->pos.z - b2->pos[2];
        t.x = (0.0f - speed) * normal->x + v->x;
        t.y = (0.0f - speed) * normal->y + v->y;
        t.z = (0.0f - speed) * normal->z + v->z;
        n.x = t.x;
        n.y = t.y;
        n.z = t.z;
        NORMALIZE(n.x, n.y, n.z);
        along = vecDot(&n, &t);
        push = sub_166380(body1, body2, &r1, &r2, &n, 0.0f - along);
        push = MAX(push, limit);
        p.x = push * n.x;
        p.y = push * n.y;
        p.z = push * n.z;
        if (!skip1 && !(b1->flags & 2)) {
            CROSS(&t, &r1, &p);
            b1->unk128[0] += t.x;
            b1->unk128[1] += t.y;
            b1->unk128[2] += t.z;
            d.x = b1->invMass * p.x;
            d.y = b1->invMass * p.y;
            d.z = b1->invMass * p.z;
            b1->velocity[0] += d.x;
            b1->velocity[1] += d.y;
            b1->velocity[2] += d.z;
            w.x = b1->unk128[0];
            w.y = b1->unk128[1];
            w.z = b1->unk128[2];
            matRotateVec(&b1->unk000[16], &w);
            b1->unk134[0] = w.x;
            b1->unk134[1] = w.y;
            b1->unk134[2] = w.z;
            if (b1->flags & 0x80) {
                float f = bodyMass(body1) * roll * 9.8100004f;
                float k;
                CROSS(&w, (Vec3 *)b1->unk134, &r1);
                w.x = f * w.x;
                w.y = f * w.y;
                w.z = f * w.z;
                CROSS(&t, &w, &r1);
                b1->torque[0] += t.x;
                b1->torque[1] += t.y;
                b1->torque[2] += t.z;
                k = 0.0f - (((normal->x * b1->unk134[0]) + (normal->y * b1->unk134[1])) + (normal->z * b1->unk134[2])) * f;
                d.x = k * normal->x;
                d.y = k * normal->y;
                d.z = k * normal->z;
                b1->torque[0] += d.x;
                b1->torque[1] += d.y;
                b1->torque[2] += d.z;
            }
        }
        if (!skip2 && !(b2->flags & 2)) {
            CROSS(&t, &r2, &p);
            b2->unk128[0] -= t.x;
            b2->unk128[1] -= t.y;
            b2->unk128[2] -= t.z;
            d.x = b2->invMass * p.x;
            d.y = b2->invMass * p.y;
            d.z = b2->invMass * p.z;
            b2->velocity[0] -= d.x;
            b2->velocity[1] -= d.y;
            b2->velocity[2] -= d.z;
            w.x = b2->unk128[0];
            w.y = b2->unk128[1];
            w.z = b2->unk128[2];
            matRotateVec(&b2->unk000[16], &w);
            b2->unk134[0] = w.x;
            b2->unk134[1] = w.y;
            b2->unk134[2] = w.z;
            if (b2->flags & 0x80) {
                float f = bodyMass(body2) * roll * 9.8100004f;
                float k;
                CROSS(&w, (Vec3 *)b2->unk134, &r2);
                w.x = f * w.x;
                w.y = f * w.y;
                w.z = f * w.z;
                CROSS(&t, &w, &r2);
                b2->torque[0] += t.x;
                b2->torque[1] += t.y;
                b2->torque[2] += t.z;
                k = 0.0f - (((normal->x * b2->unk134[0]) + (normal->z * b2->unk134[2])) + (normal->y * b2->unk134[1])) * f;
                d.x = k * normal->x;
                d.y = k * normal->y;
                d.z = k * normal->z;
                b2->torque[0] += d.x;
                b2->torque[1] += d.y;
                b2->torque[2] += d.z;
            }
        }
    }
    return 1;
}

/* friction at a contact, by the materials of the two sides */
void sub_16E780(Contact *c, float speed, Vec3 *v, float impulse)
{
    Prop *prop = c->a;
    int body = prop->body;
    Body *b = BODY(body);
    Surface *material = sub_2561B0(b->material);

    switch (c->kind) {
    case 0:
    case 2:
    case 3:
    case 4:
        sub_16DA90(body, c, material->friction, material->rolling, speed, v, impulse);
        break;
    case 1: {
        Prop *prop2 = c->b;
        int body2 = prop2->body;
        Body *b2 = BODY(body2);
        Surface *material2 = sub_2561B0(b2->material);

        sub_16DF60(body, body2, c, (material2->friction + material->friction) * 0.5f, (material2->rolling + material->rolling) * 0.5f,
                   speed, v, impulse);
        break;
    }
    }
}

/* make a body of another material: its mass changes with the density */
void sub_16E880(int body, unsigned char kind)
{
    Body *b = BODY(body);
    float m[16];
    Surface *old = sub_2561B0(b->material);
    float scale = old->density / sub_2561B0(kind)->density;
    float mass = bodyMass(body);
    int i, j;
    b->material = kind;
    sub_1531D0(m, b->matrix);
    mass *= scale;
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++) {
            float x = m[i * 4 + j];
            m[i * 4 + j] = x * scale;
        }
    sub_167B40(body, m);
    if (mass > 0.0f)
        b->invMass = 1.0f / mass;
}

/* give a body another mass */
void sub_16E9B0(int body, float mass)
{
    Body *b = BODY(body);
    float m[16];
    float scale;
    int i, j;
    scale = bodyMass(body);
    scale = mass == 0.0f ? 0.0f : scale / mass;
    sub_1531D0(m, b->matrix);
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            m[i * 4 + j] *= scale;
    sub_167B40(body, m);
    b->invMass = inverse(mass);
}

/* square root by halving the exponent, with one step of Newton's method */
static __forceinline float betterSqrt(float x)
{
    float r = fastSqrt(x);
    return ((r * r) + x) / (r * 2.0f);
}

/* a push with a random strength at a random point of the prop */
static __forceinline void throwPiece(Prop *piece, int body, Vec3 *dir, float force)
{
    Vec3 at;
    float speed = (randomFloat() * force * 0.666f) + (force * 0.333f);

    dir->x *= speed;
    dir->y *= speed;
    dir->z *= speed;
    at.x = (randomFloat() - 0.5f) * 2.0f;
    at.y = (randomFloat() - 0.5f) * 2.0f;
    at.z = (randomFloat() - 0.5f) * 2.0f;
    at.x = piece->unk1C0.x * at.x * 0.5f;
    at.y = piece->unk1C0.y * at.y * 0.5f;
    at.z = piece->unk1C0.z * at.z * 0.5f;
    at.x = piece->pos.x + at.x;
    at.y = piece->pos.y + at.y;
    at.z = piece->pos.z + at.z;
    at.x = piece->centre.x + at.x;
    at.y = piece->centre.y + at.y;
    at.z = piece->centre.z + at.z;
    sub_16C710(body, &at, dir);
}

/* make a prop with a body of its own out of each part of `prop` that is in the mask `parts`, and throw it away from `pos`, in the
   direction `dir`, or both; returns the last one
   The search is a do..while inside its guard: the test in front of it (16EB2F) leaves past the test behind the loop (16EB5F), so both stand in one `if`, and the foot of the loop (16EB5D) falls into
   that test although it has just answered it. As a plain for loop 189 of
   587 instructions differ, or 2 with a local for the number (this jump, and j stored once more); `if (j >= ..) continue;` in place of the guard matches as well. The number of parts is loaded once for the three tests (16EB25, kept in a word of the frame), so the loads do not say
   how often the source names it; that it is written out follows from 16EB5D: with a local for it, or for the model, the compiler leads the foot past the test or stores j once more */
Prop *sub_16EAB0(Prop *prop, unsigned int parts, char kind, int flags, Vec3 *pos, Vec3 *dir, float force, int a8, int a9, void (*done)(Prop *))
{
    Vec3 rot = { 0.0f, 0.0f, 0.0f };
    Prop *piece = 0;
    int i;

    if (netIsActive())
        return 0;
    flags |= 0x400000;
    for (i = 0; parts; i++, parts >>= 1) {
        if (parts & 1) {
            RoomMesh *part;
            unsigned int j = 0;

            if (j < prop->obj->model->numParts) {
                do {
                    part = modelPart(prop->obj->model, j);
                    if (part->parts == 1 << i)
                        break;
                    j++;
                } while (j < prop->obj->model->numParts);
                if (j < prop->obj->model->numParts) {
                    float m[16];
                    Vec3 at;
                    int body;
                    Body *b;

                    piece = sub_A6880(prop->modelNum, &prop->pos, &rot);
                    piece->obj->shownParts = 1 << i;
                    piece->kind = 1;
                    piece->flags |= 0x10;
                    piece->maxHealth = 0.0f;
                    piece->health = 0.0f;
                    if (a8)
                        body = sub_16C170(piece, 2);
                    else
                        body = sub_16C170(piece, 1);
                    if (!body) {
                        propFree(piece);
                        break;
                    }
                    if (prop->body)
                        sub_1531D0(m, BODY(prop->body)->unk000);
                    else {
                        Mtx world;
                        sub_A14B0(&world, prop, 0, 0);
                        if ((prop->flags & 0x200000) && (prop->flags & 8))
                            matMul(m, prop->obj->mtx + part->matrix * 16, &world);
                        else
                            sub_1531D0(m, &world);
                    }
                    at.x = part->centre.x;
                    at.y = part->centre.y;
                    at.z = part->centre.z;
                    matTransformPoint(m, &at);
                    at.x = at.x + prop->pos.x;
                    at.y = at.y + prop->pos.y;
                    at.z = at.z + prop->pos.z;
                    piece->body = body;
                    sub_172760(body, piece, kind, -1, flags);
                    {
                        Body *b = BODY(body);
                        float t[16], r[16];

                        sub_1531D0(b->unk000, m);
                        quatFromMatrix(b->rotation, b->unk000);
                        sub_1530E0(t, b->unk000);
                        matMul(r, b->matrix, b->unk000);
                        matMul(b->unk000 + 16, t, r);
                    }
                    sub_167CA0(body, &at.x);
                    sub_16B790(body, 8, 0xF1);
                    sub_167880(body);
                    b = BODY(body);
                    if (a9)
                        sub_AE240(piece, 5.0f, a9);
                    if (pos) {
                        Vec3 v;
                        float len2, x, y, z;

                        x = b->pos[0] - pos->x;
                        y = b->pos[1] - pos->y;
                        z = b->pos[2] - pos->z;
                        len2 = (x * x) + (y * y) + (z * z);
                        if (len2 > 0.0f) {
                            float inv = 1.0f / betterSqrt(len2);
                            v.x = inv * x;
                            v.y = inv * y;
                            v.z = inv * z;
                            if (dir) {
                                Vec3 sum;
                                sum.x = v.x + dir->x;
                                sum.y = v.y + dir->y;
                                sum.z = v.z + dir->z;
                                sum.x += (randomFloat() - 0.5f) * 0.5f;
                                sum.y += (randomFloat() - 0.5f) * 0.5f;
                                sum.z += (randomFloat() - 0.5f) * 0.5f;
                                len2 = (sum.x * sum.x) + (sum.y * sum.y) + (sum.z * sum.z);
                                if (len2 > 0.0f) {
                                    inv = 1.0f / betterSqrt(len2);
                                    v.x = sum.x * inv;
                                    v.y = sum.y * inv;
                                    v.z = sum.z * inv;
                                }
                            }
                            throwPiece(piece, body, &v, force);
                        }
                    } else if (dir) {
                        Vec3 v;

                        v.x = (float)((double)((randomFloat() - 0.5f) * 0.5f) + dir->x);
                        v.y = (float)((double)((randomFloat() - 0.5f) * 0.5f) + dir->y);
                        v.z = (float)((double)((randomFloat() - 0.5f) * 0.5f) + dir->z);
                        NORMALIZE(v.x, v.y, v.z);
                        throwPiece(piece, body, &v, force);
                    }
                    if (done)
                        done(piece);
                }
            }
        }
    }
    return piece;
}

Prop *sub_16F470(Prop *prop, int b, char c, int d, Vec3 *pos, Vec3 *dir, float g)
{
    return sub_16EAB0(prop, b, c, d, pos, dir, g, 1, 4, 0);
}

/* break pieces off the prop of a body, with a sound */
Prop *sub_16F4B0(int body, Vec3 *pos, Vec3 *dir, float force)
{
    Body *b = BODY(body);
    Prop *prop = dword_74C46C[body & 0xFFFF];
    int first, last;
    float volume;
    if (sub_257040(prop->modelNum, &first, &last, &volume)) {
        SoundRequest sound;
        int id = last - first + 1;
        id = syncRand() % (unsigned int)id + last;
        sub_45390(&sound);
        sound.range = force * 20.0f + 10.0f;
        sound.volume = 1.0f;
        sound.hasPos = 1;
        sound.id = id;
        sound.pos.x = prop->pos.x;
        sound.pos.y = prop->pos.y;
        sound.pos.z = prop->pos.z;
        sub_45820(&sound);
    }
    return sub_16EAB0(prop, b->unk1C4, b->material, b->flags & 0xFF5DD0BF, pos, dir, force, 1, 4, 0);
}

/* solve a joint that holds a point of a body to a point of another one or of the world */
static void sub_16F5D0(int joint, float dt)
{
    Joint *j = &dword_74C464[joint];
    Body *a = BODY(j->bodyA);
    Body *b = j->bodyB ? BODY(j->bodyB) : 0;
    Vec4 ra, rb;
    float target[8], lo[8], hi[8];
    ContactRow jb[6], ja[6];
    float k;
    ja[0].linear.x = 1.0f;
    ja[0].linear.y = 0.0f;
    ja[0].linear.z = 0.0f;
    ja[1].linear.x = 0.0f;
    ja[1].linear.y = 1.0f;
    ja[1].linear.z = 0.0f;
    ja[2].linear.x = 0.0f;
    ja[2].linear.y = 0.0f;
    ja[2].linear.z = 1.0f;
    sub_152120(a->unk000, (Vec4 *)j->anchor[0], &ra);
    skewRows(ja, (Vec3 *)&ra);
    if (b) {
        jb[0].linear.x = -1.0f;
        jb[0].linear.y = 0.0f;
        jb[0].linear.z = 0.0f;
        jb[1].linear.x = 0.0f;
        jb[1].linear.y = -1.0f;
        jb[1].linear.z = 0.0f;
        jb[2].linear.x = 0.0f;
        jb[2].linear.y = 0.0f;
        jb[2].linear.z = -1.0f;
        sub_152120(b->unk000, (Vec4 *)j->anchor[1], &rb);
        skewRows(jb, (Vec3 *)&rb);
    }
    k = dword_4E8CEC * j->unk5C;
    if (b) {
        target[0] = ((b->pos[0] + rb.x - ra.x - a->pos[0]) * k);
        lo[0] = -FLT_MAX;
        hi[0] = FLT_MAX;
        target[1] = ((b->pos[1] + rb.y - ra.y - a->pos[1]) * k);
        lo[1] = -FLT_MAX;
        hi[1] = FLT_MAX;
        target[2] = (b->pos[2] + rb.z - ra.z - a->pos[2]) * k;
        lo[2] = -FLT_MAX;
        hi[2] = FLT_MAX;
    } else {
        target[0] = (j->anchor[1][0] - ra.x - a->pos[0]) * k;
        lo[0] = -FLT_MAX;
        hi[0] = FLT_MAX;
        target[1] = ((j->anchor[1][1] - ra.y) - a->pos[1]) * k;
        lo[1] = -FLT_MAX;
        hi[1] = FLT_MAX;
        target[2] = ((j->anchor[1][2] - ra.z) - a->pos[2]) * k;
        lo[2] = -FLT_MAX;
        hi[2] = FLT_MAX;
    }
    if (j->unk68 > 0.0f) {
        Vec3 axis, p;
        float len2;
        if (j->bodyB) {
            p.x = b->pos[0] + rb.x;
            p.y = b->pos[1] + rb.y;
            p.z = b->pos[2] + rb.z;
            len2 = ((b->unk134[0] * b->unk134[0]) + (b->unk134[1] * b->unk134[1]) + (b->unk134[2] * b->unk134[2]));
            if (len2 > FLT_EPSILON) {
                float inv = divSqrt(1.0f, len2);
                axis.x = b->unk134[0] * inv;
                axis.y = (inv * b->unk134[1]);
                axis.z = b->unk134[2] * inv;
                sub_16A0D0(j->bodyB, &p, &axis, j->unk68);
            }
        }
        p.x = a->pos[0] + ra.x;
        p.y = a->pos[1] + ra.y;
        p.z = a->pos[2] + ra.z;
        len2 = (a->unk134[1] * a->unk134[1]) + (a->unk134[0] * a->unk134[0]) + (a->unk134[2] * a->unk134[2]);
        if (len2 > FLT_EPSILON) {
            float inv = divSqrt(1.0f, len2);
            axis.x = a->unk134[0] * inv;
            axis.y = inv * a->unk134[1];
            axis.z = a->unk134[2] * inv;
            sub_16A0D0(j->bodyA, &p, &axis, j->unk68);
        }
    }
    sub_169310(a, b, ja, jb, target, lo, hi, 3, dt, j->unk60);
}

/* solve one contact: the impulse along its normal that gives the speed it should have, with the forces of this step, and the friction */
static void sub_16FC00(Contact *c, float dt, float speed, Vec3 *v)
{
    int body = c->a->body & 0xFFFF;
    Body *a = &dword_74C458[body];
    int other = c->b->body;
    float rate = 1.0f / dt;
    Body *b = 0;
    ContactRow ra, rb, ma, mb, fa, fb;
    float target, lo, hi, mass, sum, push;
    sub_168720(&ra, &rb, c, &target, &lo, &hi);
    ma.linear.x = ra.linear.x * a->invMass;
    ma.linear.y = ra.linear.y * a->invMass;
    ma.linear.z = ra.linear.z * a->invMass;
    ma.angular.x = ra.angular.x;
    ma.angular.y = ra.angular.y;
    ma.angular.z = ra.angular.z;
    matRotateVec(&a->unk000[16], &ma.angular);
    if (c->kind == 1) {
        b = BODY(other);
        mb.linear.x = rb.linear.x * b->invMass;
        mb.linear.y = rb.linear.y * b->invMass;
        mb.linear.z = rb.linear.z * b->invMass;
        mb.angular.x = rb.angular.x;
        mb.angular.y = rb.angular.y;
        mb.angular.z = rb.angular.z;
        matRotateVec(&b->unk000[16], &mb.angular);
    }
    mass = rowDot(&ma, &ra);
    if (c->kind == 1)
        mass += rowDot(&mb, &rb);
    fa.linear.x = (a->velocity[0] * rate) + (a->force[0] * a->invMass);
    fa.linear.y = (a->velocity[1] * rate) + (a->force[1] * a->invMass);
    fa.linear.z = (a->velocity[2] * rate) + (a->force[2] * a->invMass);
    fa.angular.x = a->torque[0];
    fa.angular.y = a->torque[1];
    fa.angular.z = a->torque[2];
    matRotateVec(&a->unk000[16], &fa.angular);
    fa.angular.x += a->unk134[0] * rate;
    fa.angular.y += a->unk134[1] * rate;
    fa.angular.z += a->unk134[2] * rate;
    sum = rowDot(&fa, &ra);
    if (c->kind == 1) {
        fb.linear.x = (b->velocity[0] * rate) + (b->force[0] * b->invMass);
        fb.linear.y = (b->velocity[1] * rate) + (b->force[1] * b->invMass);
        fb.linear.z = (b->velocity[2] * rate) + (b->force[2] * b->invMass);
        fb.angular.x = b->torque[0];
        fb.angular.y = b->torque[1];
        fb.angular.z = b->torque[2];
        matRotateVec(&b->unk000[16], &fb.angular);
        fb.angular.x += b->unk134[0] * rate;
        fb.angular.y += b->unk134[1] * rate;
        fb.angular.z += b->unk134[2] * rate;
        sum += rowDot(&fb, &rb);
    } else if (c->kind == 3) {
        Prop *prop = c->b;
        Chr *chr = prop->chr;
        if (absf(dword_4E794C) < FLT_EPSILON) {
            fb.linear.x = 0.0f;
            fb.linear.y = 0.0f;
            fb.linear.z = 0.0f;
        } else {
            float scale;
            fb.linear.x = chr->unk03C;
            fb.linear.y = prop->velocity.y;
            fb.linear.z = chr->unk040;
            scale = (dword_4E8CEC * rate) / dword_4E794C;
            fb.linear.x *= scale;
            fb.linear.y *= scale;
            fb.linear.z *= scale;
        }
        sum -= vecDot(&fb.linear, &ra.linear);
    }
    push = ((target * rate) - sum) / mass;
    push = MAX(lo, MIN(hi, push));
    if (absf(push) > 0.0000001f) {
        BodyImpact *impact;
        a->force[0] += push * ra.linear.x;
        a->force[1] += push * ra.linear.y;
        a->force[2] += push * ra.linear.z;
        a->torque[0] += push * ra.angular.x;
        a->torque[1] += push * ra.angular.y;
        a->torque[2] += push * ra.angular.z;
        if (c->kind == 1) {
            b->force[0] += push * rb.linear.x;
            b->force[1] += push * rb.linear.y;
            b->force[2] += push * rb.linear.z;
            b->torque[0] += push * rb.angular.x;
            b->torque[1] += push * rb.angular.y;
            b->torque[2] += push * rb.angular.z;
        }
        sub_16E780(c, speed, v, push * dt);
        impact = (BodyImpact *)&dword_74C48C[body * 32];
        a->unk1D0 = dword_7DE318;
        if (impact->speed > speed) {
            impact->speed = speed;
            impact->pos.x = c->pos.x;
            impact->pos.y = c->pos.y;
            impact->pos.z = c->pos.z;
            impact->other = c->b;
            impact->normal.x = c->normal.x * -1.0f;
            impact->normal.y = c->normal.y * -1.0f;
            impact->normal.z = c->normal.z * -1.0f;
        }
        if (c->kind == 1) {
            impact = (BodyImpact *)&dword_74C48C[(other & 0xFFFF) * 32];
            b->unk1D0 = dword_7DE318;
            if (impact->speed > 0.0f - speed) {
                impact->speed = 0.0f - speed;
                impact->pos.x = c->pos.x;
                impact->pos.y = c->pos.y;
                impact->pos.z = c->pos.z;
                impact->other = c->b;
                impact->normal.x = c->normal.x;
                impact->normal.y = c->normal.y;
                impact->normal.z = c->normal.z;
            }
        }
    }
}

/* find the contacts of the active bodies */
static void sub_170500(ContactQuery *query, float dt)
{
    Body *b, *next;
    query->first = 0;
    contactResetPool();
    for (b = dword_7A20C8; b; b = next) {
        next = b->nextActive;
        if (b->unk1C8 > 0) {
            Prop *prop = dword_74C46C[b->unk1E4 & 0xFFFF];
            if (prop->roomNum > 0 && prop->roomNum <= 200) {
                int flags = prop->flags;
                query->unk04 = (b->flags & 0x1000) != 0;
                query->unk05 = (b->flags & 8) != 0;
                prop->flags &= ~0x60;
                sub_16D380(prop, query, b);
                if (prop->kind == 0x400000)
                    sub_175510(prop, query);
                else if (prop->kind == 0x10000000)
                    sub_2495B0(prop, query, dt);
                if (!(b->flags & 0x20000000)) {
                    float x = dt * b->velocity[0];
                    float y = dt * b->velocity[1];
                    float z = dt * b->velocity[2];
                    float len2 = x * x + y * y + z * z;
                    if (len2 > (min3(b->unk17C[0], b->unk17C[1], b->unk17C[2])) * (min3(b->unk17C[0], b->unk17C[1], b->unk17C[2])))
                        sub_16D0C0(query, b, prop, dt);
                }
                prop->flags = flags;
            }
        }
    }
}

/* prepare the contacts of a tick: how much they bounce, who hears or feels them. Their number, at most `max`; the contacts go to `out`
   NONMATCHING: the factors of two products of `along` are read in the other order; the products are added in the same order. Differential test: INCOMPLETE with seeds 1, 77 and 5303 (17 to 20% of the code run), none differs */
static int sub_170690(Contact **list, Contact **out, int max)
{
    Contact *c;
    int count = 0;
    *list = sub_167540(*list);
    for (c = *list; c && count < max; c = c->next) {
        Body *b;
        Surface *material;
        float speed;

        b = BODY(c->a->body);
        material = sub_2561B0(b->material);
        speed = sub_1667C0(0, c);
        if (absf(speed) > 1.0f && byte_7DE455 == 10 && ((b->flags & 0x1000000) || c->b->player)) {
            int rooms[10];
            int i, k, numRooms;
            float range = (speed * speed) * bodyMass(b->unk1E4);
            range = MAX(0.0f, MIN(400.0f, range));
            numRooms = sub_89A60(c->a->roomNum, rooms, 10);
            for (i = g_numPlayers; i < dword_74C37C; i++) {
                Chr *chr = dword_7A3580[i];
                if (!((byte_7DE455 == 10 ? chr->flags10 : chr->flags18) & 0x9180200))
                    continue;
                if (!chr->gun[1].prop && !chr->gun[0].prop && (!(b->flags & 0x1000000) || !(absf(speed) > 5.0f)))
                    continue;
                if (!(b->unk1C9 & 8)) {
                    int room = chr->prop->roomNum;
                    int near = room == c->a->roomNum;
                    Vec3 d;
                    d.x = chr->prop->pos.x - c->pos.x;
                    d.y = chr->prop->pos.y - c->pos.y;
                    d.z = chr->prop->pos.z - c->pos.z;
                    d.y += 1.8f;
                    for (k = 0; k < numRooms && !near; k++)
                        if (rooms[k] == room)
                            near = 1;
                    if (near && range > (d.x * d.x) + (d.y * d.y) + (d.z * d.z)) {
                        chr->noiseTick = dword_7DE318;
                        chr->unkB64 = -1;
                        chr->flags28 &= ~0x8000000;
                    }
                }
            }
        }
        switch (c->kind) {
        case 0:
            c->bounce = material->bounce;
            if (!c->b->body && (c->b->handler[7] || propHasHandler(c->b->kind, 7))) {
                BodyPush push;
                push.prop = c->a;
                push.x = 0.0f - c->normal.x;
                push.z = 0.0f - c->normal.z;
                push.pos = &c->pos;
                sub_16C070(c->b, &push);
            }
            break;
        case 1: {
            Body *other = BODY(c->b->body);
            Surface *material2 = sub_2561B0(other->material);
            int ticks = other->unk1C8;
            sub_167880(c->b->body);
            if (ticks < 1)
                ticks = 1;
            other->unk1C8 = ticks;
            c->bounce = MIN(material->bounce, material2->bounce);
            if (other->unk1EC)
                other->unk1EC(dword_74C46C[other->unk1E4 & 0xFFFF], c, speed);
            break;
        }
        case 3: {
            float limit;
            c->bounce = 0.25f;
            if (b->flags & 0x2000) {
                limit = -0.01f;
            } else {
                limit = -6.0f;
                sub_167880(c->a->body);
            }
            if (!c->a->body && (c->a->handler[7] || propHasHandler(c->a->kind, 7))) {
                BodyPush push;
                push.prop = c->b;
                push.x = 0.0f - c->normal.x;
                push.z = 0.0f - c->normal.z;
                push.pos = &c->pos;
                sub_16C070(c->a, &push);
            }
            if (!(b->flags & 0x4000) && limit > speed) {
                Vec3 n, v;
                float along;
                sub_D6A90(sub_D6B00(c->b, c));
                n.x = c->normal.x * -1.0f;
                n.y = c->normal.y * -1.0f;
                n.z = c->normal.z * -1.0f;
                sub_166060(c->a->body, &c->pos, &v);
                along = -((v.x * c->normal.x) + (v.y * c->normal.y) + (v.z * c->normal.z));
                if (c->b->player)
                    sub_25B3E0(c->b, c->a, speed, along, &n, c, c->unk18);
                else
                    sub_27EA10(c->b, c->a, speed, along, &n, c, c->unk18);
            }
            break;
        }
        case 5:
            c->bounce = 0.0f;
            if (dword_7DE318 > b->unk1DC) {
                float x = (1.0f - absf(b->unk000[0] * c->normal.x + (b->unk000[1] * c->normal.y) + b->unk000[2] * c->normal.z)) * b->unk17C[0];
                float y = (1.0f - absf(b->unk000[4] * c->normal.x + (b->unk000[5] * c->normal.y) + b->unk000[6] * c->normal.z)) * b->unk17C[1];
                float z = (1.0f - absf(b->unk000[8] * c->normal.x + (b->unk000[9] * c->normal.y) + b->unk000[10] * c->normal.z)) * b->unk17C[2];
                sub_128580(c->b, &c->pos, (Vec3 *)b->velocity, fastSqrt((x * x) + (y * y) + (z * z)));
                b->unk1DC = (int)((float)(dword_4E8CEC * 2) + dword_7DE318);
            }
            break;
        default:
            c->bounce = material->bounce;
            break;
        }
        if (b->unk1EC)
            b->unk1EC(dword_74C46C[b->unk1E4 & 0xFFFF], c, speed);
        out[count] = c;
        count++;
    }
    return count;
}

/* the joints with an active body, in a random order */
void sub_170E20(float dt)
{
    unsigned short *order;
    int i;
    if (!word_74C454)
        return;
    order = (unsigned short *)sub_3D6E0(1);
    order[0] = 0;
    for (i = 1; i < word_74C454; i++) {
        int k = syncRand() % (unsigned int)i;
        order[i] = order[k];
        order[k] = i;
    }
    for (i = 0; i < word_74C454; i++) {
        int joint = dword_74C498[order[i]];
        switch (dword_74C464[joint].used) {
        case 2:
            sub_16F5D0(joint, dt);
            break;
        case 3:
            sub_16A410(joint, dt);
            break;
        }
    }
    sub_3D6B0(order);
}

/* take the body from a prop */
void sub_170ED0(Prop *prop)
{
    if (prop->body) {
        int flags = BODY(prop->body)->flags;
        if (!(prop->flags & 0x80000000) && prop->obj) {
            sub_165FE0(prop->body, prop);
            if (prop->obj->mtx && (prop->flags & 0x200000))
                sub_153200((float *)prop->obj->mtx, prop->obj->model->numMatrices);
        }
        sub_16C300(prop->body);
        prop->flags &= ~0x8000;
        prop->body = 0;
        if (!(flags & 0x10000)) {
            sub_A5CE0(prop, 2, 0);
            sub_A5CE0(prop, 7, 0);
            sub_9E720(prop, 0);
        }
    }
}

/* work out mass and size again after the prop has lost or changed parts */
void sub_170F90(int body)
{
    Body *b = BODY(body);
    Prop *prop = dword_74C46C[body & 0xFFFF];
    Vec3 half, centre, offset;
    MassInfo mass;
    int flag = prop->flags & 8;
    offset.x = 0.0f;
    offset.y = 0.0f;
    offset.z = 0.0f;
    prop->flags &= ~flag;
    sub_9EB60(prop, &half, &centre);
    sub_16BF20(b->material, &mass, prop, 1);
    sub_1531D0(b->unk0C0, mass.matrix);
    matInvertAffine(b->matrix, mass.matrix);
    b->invMass = 1.0f / mass.mass;
    if (mass.mass != mass.realMass)
        sub_16E9B0(body, mass.realMass);
    if (!(b->flags & 0x100000)) {
        offset.x = mass.centre[0];
        offset.y = mass.centre[1];
        offset.z = mass.centre[2];
    }
    b->centre[0] = centre.x + offset.x;
    b->centre[1] = centre.y + offset.y;
    b->centre[2] = centre.z + offset.z;
    b->massCentre[0] = offset.x;
    b->massCentre[1] = offset.y;
    b->massCentre[2] = offset.z;
    prop->flags |= flag;
}

/* add a force at a place, both as the body sees them */
void sub_171100(int body, Vec3 *pos, Vec3 *force)
{
    Vec3 p, f;
    Body *b = BODY(body);
    f.x = force->x;
    f.y = force->y;
    f.z = force->z;
    matRotateVec(b->unk000, &f);
    p.x = pos->x;
    p.y = pos->y;
    p.z = pos->z;
    matRotateVec(b->unk000, &p);
    p.x = b->pos[0] + p.x;
    p.y = b->pos[1] + p.y;
    p.z = b->pos[2] + p.z;
    sub_16C710(body, &p, &f);
}

/* solve the contacts and joints `time` seconds ahead in steps of dt, the contacts in a random order each time */
static void sub_171560(Contact **list, int count, float time, float dt)
{
    float now = 0.0f;
    while (time > now) {
        Body *b;
        int i;
        for (i = 1; i < count; i++) {
            int k = syncRand() % (unsigned int)i;
            Contact *c = list[i];
            list[i] = list[k];
            list[k] = c;
        }
        sub_170E20(dt);
        for (i = 0; i < count; i++) {
            Contact *c = list[i];
            if (c->kind != 5 && (c->kind != 3 || !(BODY(c->a->body)->flags & 0x2000))) {
                Vec3 v;
                float speed = sub_1667C0(&v, c);
                sub_16FC00(c, dt, speed, &v);
            }
        }
        now += dt;
        for (b = dword_7A20C8; b; b = b->nextActive) {
            Surface *material;
            sub_16CA00(b, dt);
            material = sub_2561B0(b->material);
            b->unk134[0] -= ((((b->unk134[0] * b->unk134[0]) * dword_4E8CEC) * F32(material, 8)) * signOf(b->unk134[0])) * dt;
            b->unk134[1] -= ((((b->unk134[1] * b->unk134[1]) * dword_4E8CEC) * F32(material, 8)) * signOf(b->unk134[1])) * dt;
            b->unk134[2] -= ((((b->unk134[2] * b->unk134[2]) * dword_4E8CEC) * F32(material, 8)) * signOf(b->unk134[2])) * dt;
            if (!(b->flags & 0x20)) {
                float len2 = (b->unk134[0] * b->unk134[0]) + (b->unk134[1] * b->unk134[1]) + (b->unk134[2] * b->unk134[2]);
                if (len2 > 900.0f) {
                    float scale = divSqrt(30.0f, len2);
                    b->unk134[0] *= scale;
                    b->unk134[1] *= scale;
                    b->unk134[2] *= scale;
                }
            }
            sub_167C00(b->unk1E4, b->unk134);
            if (b->unk1B8) {
                b->force[0] = b->unk1B8[0];
                b->force[1] = b->unk1B8[1];
                b->force[2] = b->unk1B8[2];
                b->torque[0] = b->unk1B8[3];
                b->torque[1] = b->unk1B8[4];
                b->torque[2] = b->unk1B8[5];
            } else {
                b->force[0] = 0.0f;
                b->force[1] = 0.0f;
                b->force[2] = 0.0f;
                b->torque[0] = 0.0f;
                b->torque[1] = 0.0f;
                b->torque[2] = 0.0f;
            }
            if (!(b->flags & 0x40000) && time > now)
                b->force[1] -= 9.8100004f / b->invMass;
        }
    }
}

/* end of a tick for every active body: impacts, the room of its prop, props that have left the level, and bodies that have come to rest */
void sub_1719E0(void)
{
    Body *b, *next;
    for (b = dword_7A20C8; b; b = next) {
        next = b->nextActive;
        b->force[0] = 0.0f;
        b->force[1] = 0.0f;
        b->force[2] = 0.0f;
        b->torque[0] = 0.0f;
        b->torque[1] = 0.0f;
        b->torque[2] = 0.0f;
        if (sub_1656B0(b->unk1E4)) {
            Prop *prop;
            sub_26A500(b);
            sub_168180(b->unk1E4);
            prop = sub_1656B0(b->unk1E4);
            if (prop) {
                prop->flags018 |= 0x40;
                if ((prop->unk00C | prop->room) & 0xFFFF)
                    b->unk1BC = dword_7DE318;
                sub_2572A0(prop, 1);
                if (!(b->flags & 0x10000)) {
                    Vec3 d;
                    float box[6];
                    int lost;
                    prop->unk0B4 = b->velocity[0];
                    prop->unk0B8 = b->velocity[1];
                    prop->unk0BC = b->velocity[2];
                    d.x = b->pos[0] - b->lastPos[0];
                    d.y = b->pos[1] - b->lastPos[1];
                    d.z = b->pos[2] - b->lastPos[2];
                    if (!prop->roomNum || prop->roomNum > 200) {
                        prop->roomNum = 0;
                        sub_9FBE0(prop);
                    }
                    if (!prop->numRooms) {
                        prop->roomNum = prop->rooms[0] = 213;
                        prop->numRooms = 1;
                    } else if (!(prop->flags & 0x40000000) && prop->roomNum > 0 && prop->roomNum <= 200) {
                        prop->roomNum = sub_888A0((Vec3 *)&b->lastPos[0], prop->roomNum, &d, 0);
                    }
                    b->lastPos[0] = b->pos[0];
                    b->lastPos[1] = b->pos[1];
                    b->lastPos[2] = b->pos[2];
                    prop->unk0C0 = 0.0f;
                    prop->heading = 0.0f;
                    prop->unk0C8 = 0.0f;
                    if (prop->unk008 & 2) {
                        sub_170F90(b->unk1E4);
                        sub_165880(b->unk1E4);
                    }
                    sub_165A40(b->unk1E4);
                    if (b->flags & 0x200000)
                        sub_165B90(b->unk1E4);
                    if (!(prop->flags & 0x40000000) && prop->roomNum != 213 && (prop->roomNum <= 0 || prop->roomNum > 200))
                        lost = 1;
                    else
                        lost = 0;
                    if (lost || restSeconds(b->unk1E4) > 10.0f) {
                        Vec3 p;
                        p.x = prop->centre.x + prop->pos.x;
                        p.y = prop->centre.y + prop->pos.y;
                        p.z = prop->centre.z + prop->pos.z;
                        box[3] = p.x + prop->unk1C0.x;
                        box[4] = p.y + prop->unk1C0.y;
                        box[5] = p.z + prop->unk1C0.z;
                        box[0] = p.x - prop->unk1C0.x;
                        box[1] = p.y - prop->unk1C0.y;
                        box[2] = p.z - prop->unk1C0.z;
                        if (boxInLevel(box) || prop->modelNum == 901 || prop->modelNum == 2200) {
                            if (lost) {
                                prop->numRooms = bgFindRooms(0, (Vec3 *)box, prop->rooms, 10);
                                if (prop->numRooms)
                                    prop->roomNum = prop->rooms[0];
                            }
                        } else if (prop->kind == 0x20000000) {
                            sub_351F60((Ragdoll **)&prop->data);
                        } else {
                            propFree(prop);
                        }
                    }
                }
                if (!(b->flags & 4)) {
                    if (!bodyIsStill(b)) {
                        b->unk1C8 = dword_4E8CEC / 6;
                    } else {
                        if (--b->unk1C8 == 0)
                            sub_1677E0(b->unk1E4);
                    }
                }
            }
        }
    }
}

/* a tick of the physics, in one step for each tick of the clock that has passed */
void sub_171FB0(void)
{
    ContactQuery query;
    Contact **contacts;
    float step, dt;
    int i;
    if (!dword_4E7944)
        return;
    dword_74C474 = (BodyPush *)memAlloc(16 * sizeof(BodyPush), 0);
    memset(dword_74C474, 0, 16 * sizeof(BodyPush));
    dword_74C484 = (Prop **)memAlloc(16 * 4, 0);
    memset(dword_74C484, 0, 16 * 4);
    dword_74C47C = 16;
    dword_74C490 = 0;
    dword_7A20D0 = 1;
    contacts = (Contact **)sub_3D6E0(3);
    dword_74C414[dword_74C450] = dword_4E794C;
    dword_74C450 = (dword_74C450 + 1) % 15u;
    step = ((1.0f / dword_4E8CEC) * (sub_165650())) / dword_4E7944;
    dt = step * 0.125f;
    for (i = 0; i < dword_4E7944; i++) {
        int count;
        sub_170500(&query, step);
        sub_16CCD0(&query);
        count = sub_170690(&query.first, contacts, 219);
        sub_16B6B0();
        sub_16B050();
        if (!query.first && !word_74C454)
            dt = step;
        sub_171560(contacts, count, step, dt);
    }
    sub_3D6B0(contacts);
    contactResetPool();
    dword_7A20D0 = 0;
    sub_16C0D0();
    sub_1719E0();
}

/* damage to a prop with a body: some kinds start or stop its timer, a hit with a direction pushes it, and `hurt` takes off health and breaks it */
void sub_1711D0(Damage *hit, int hurt)
{
    Prop *prop = hit->target;
    Vec3 pos, dir, force;
    float push;
    int directed = 0;

    if (hit->type != 23 && hit->attacker == prop)
        return;
    if ((prop->flags09C & 0x100000) && !(damageTypeGetFlags(hit->type) & 0x800) && hit->type != 23)
        return;
    if (prop->health > 0.0f && prop->maxHealth > 0.0f) {
        if ((prop->flags09C & 2) && (damageTypeGetFlags(hit->type) & 0x800)) {
            if (!prop->handler[5]) {
                if (prop->sound228)
                    sub_45460(prop->sound228);
                prop->sound228 = 0;
                sub_A5CE0(prop, 5, (void *)sub_A7FA0);
                sub_1129B0(prop);
            }
        } else if (hit->type == 22 && prop->handler[5])
            sub_A5CE0(prop, 5, 0);
    }
    {
        float x, y, z;
        if (hit->position) {
            x = hit->position->x;
            y = hit->position->y;
            z = hit->position->z;
        } else {
            x = prop->pos.x;
            y = prop->pos.y;
            z = prop->pos.z;
        }
        pos.x = x;
        pos.y = y;
        pos.z = z;
    }
    if (hit->unk2C) {
        directed = 1;
        dir.x = 0.0f - hit->unk2C->x;
        dir.y = 0.0f - hit->unk2C->y;
        dir.z = 0.0f - hit->unk2C->z;
    } else if (hit->direction) {
        directed = 1;
        dir.x = hit->direction->x;
        dir.y = hit->direction->y;
        dir.z = hit->direction->z;
    } else {
        float dx = prop->pos.x - pos.x, dy = prop->pos.y - pos.y, dz = prop->pos.z - pos.z;
        float len2 = (dx * dx) + (dy * dy) + (dz * dz);
        dir.x = dx;
        dir.y = dy;
        dir.z = dz;
        if (len2 > 0.0000001f) {
            float inv = divSqrt(1.0f, len2);
            dir.x = inv * dx;
            dir.y = inv * dy;
            dir.z = inv * dz;
        }
    }
    push = sub_1683C0(hit);
    if (push > 0.0f && directed && hit->unk24 && hit->unk24 != 23 && hit->type != 21 && hit->type != 22) {
        force.x = push * dir.x;
        force.y = push * dir.y;
        force.z = push * dir.z;
        sub_16C710(prop->body, &pos, &force);
    }
    if (hurt && (prop->flags & 0x10) && prop->maxHealth > 0.0f) {
        prop->health -= hit->amount;
        if (prop->health <= 0.0f) {
            prop->health = 0.0f;
            sub_9E720(prop, 0);
            sub_A5CE0(prop, 5, 0);
            sub_BC670(prop);
            sub_167F90(prop);
            if (prop->flags & 0x10000)
                sub_E0520(prop);
            if (BODY(prop->body)->flags & 0x200)
                sub_16F4B0(prop->body, &pos, &dir, push);
            if (prop->kind == 0x400000)
                sub_1747D0(prop, hit);
            sub_12E60(prop, 1, 0);
            propFree(prop);
        }
    }
}

void sub_172170(Damage *hit)
{
    sub_1711D0(hit, 1);
}

/* set up the body of a prop: `offset` is its centre of mass, taken from the shapes unless flag 0x100000 is set; `shape` as for sub_167D90,
   `kind` is its material (guess) */
void sub_172180(int body, Prop *prop, Vec3 *offset, char kind, int shape, int flags)
{
    Body *b = BODY(body);
    float *parent = 0;
    Vec3 half, centre, v;
    MassInfo mass;
    Mtx m;
    float r;
    prop->flags = (prop->flags & ~0x4000) | 0x8000;
    prop->body = body;
    if ((prop->flags & 0x200000) && (prop->flags & 8)) {
        parent = prop->obj->mtx;
        prop->flags &= ~8;
    }
    if (!(flags & 0x10000)) {
        prop->flags &= 0xBFFDFFFF;
        sub_A5CE0(prop, 2, sub_167780);
        sub_966E0(prop->obj, 1, 0);
        if ((prop->flags & 0x40) && (flags & 0x200000))
            sub_A5CE0(prop, 7, sub_168500);
        if (prop->health < 0.0f || prop->maxHealth < 0.0f)
            prop->health = prop->maxHealth = 0.0f;
        if (!prop->onHit && (prop->flags & 0x10)) {
            prop->flags |= 0x10;
            sub_9E720(prop, sub_172170);
        }
    }
    b->soundTick = -666;
    b->unk1D8 = 1.0f;
    b->unk1DC = 0;
    b->flags = flags;
    b->unk1D0 = 0;
    b->unk1BC = 0;
    b->unk1E8 = 0;
    b->unk1EC = 0;
    b->unk1C4 = 0;
    if (flags & 0x200) {
        int i, mask = 0;
        for (i = 0; i < prop->obj->model->numParts; i++)
            mask |= modelPart(prop->obj->model, i)->parts;
        b->unk1C4 = mask & ~prop->obj->shownParts;
    }
    sub_16B790(body, 1, -1);
    if (shape >= 0)
        sub_167D90(body, shape);
    b->force[0] = 0.0f;
    b->force[1] = 0.0f;
    b->force[2] = 0.0f;
    b->torque[0] = 0.0f;
    b->torque[1] = 0.0f;
    b->torque[2] = 0.0f;
    b->unk128[0] = 0.0f;
    b->unk128[1] = 0.0f;
    b->unk128[2] = 0.0f;
    b->unk134[0] = 0.0f;
    b->unk134[1] = 0.0f;
    b->unk134[2] = 0.0f;
    sub_9EB60(prop, &half, &centre);
    sub_16BF20(kind, &mass, prop, 1);
    sub_1531D0(b->unk0C0, mass.matrix);
    matInvertAffine(b->matrix, mass.matrix);
    b->invMass = 1.0f / mass.mass;
    if (mass.mass != mass.realMass)
        sub_16E9B0(body, mass.realMass);
    b->material = kind;
    if (!(b->flags & 0x100000)) {
        offset->x = mass.centre[0];
        offset->y = mass.centre[1];
        offset->z = mass.centre[2];
    }
    sub_A14B0(&m, prop, 0, 0);
    sub_165D80(body, m.m[0], parent);
    b->centre[0] = offset->x + centre.x;
    b->centre[1] = offset->y + centre.y;
    b->centre[2] = offset->z + centre.z;
    b->massCentre[0] = offset->x;
    b->massCentre[1] = offset->y;
    b->massCentre[2] = offset->z;
    if (flags & 0x8000) {
        b->pos[0] = prop->pos.x;
        b->pos[1] = prop->pos.y;
        b->pos[2] = prop->pos.z;
    } else {
        v.x = b->centre[0];
        v.y = b->centre[1];
        v.z = b->centre[2];
        matRotateVec(b->unk000, &v);
        b->pos[0] = prop->pos.x + v.x;
        b->pos[1] = prop->pos.y + v.y;
        b->pos[2] = prop->pos.z + v.z;
        if (parent) {
            v.x = parent[12];
            v.y = parent[13];
            v.z = parent[14];
            matRotateVec(&m, &v);
            b->pos[0] += v.x;
            b->pos[1] += v.y;
            b->pos[2] += v.z;
        }
    }
    r = sqrtf((offset->x * offset->x) + (offset->y * offset->y) + (offset->z * offset->z));
    b->lastPos[0] = b->pos[0];
    b->lastPos[1] = b->pos[1];
    b->lastPos[2] = b->pos[2];
    b->velocity[0] = 0.0f;
    b->velocity[1] = 0.0f;
    b->velocity[2] = 0.0f;
    b->unk17C[0] = half.x + r;
    b->unk17C[1] = half.y + r;
    b->unk17C[2] = half.z + r;
    prop->unk0C0 = 0.0f;
    prop->unk0C4 = 0.0f;
    prop->heading = 0.0f;
    prop->unk0C8 = 0.0f;
    sub_153240(prop->matrix);
    if (prop->obj->mtx) {
        sub_153190(prop->obj->mtx, BODY(prop->body)->unk000, prop->obj->model->numMatrices);
        prop->unk0C0 = 0.0f;
        prop->heading = 0.0f;
        prop->unk0C8 = 0.0f;
    }
    prop->flags |= 0x200000;
    sub_165880(body);
    sub_165A40(body);
    sub_165B90(body);
}

void sub_172760(int body, Prop *prop, char c, int d, int flags)
{
    Vec3 zero;
    zero.x = 0.0f;
    zero.y = 0.0f;
    zero.z = 0.0f;
    sub_172180(body, prop, &zero, c, d, flags);
}

static __inline float wrapDegrees(float x)
{
    float turns = (float)floor((x - -180.0f) * (1.0f / 360.0f));
    return (x - (turns * 360.0f));
}

/* a new prop with a body where a part of a model is: `point` of the new one is put there (-1: its origin), it is turned by the three angles,
   and it moves on as the part did in the last tick, times `speed`. 0 when there is no body left */
Prop *sub_1727A0(ObjInst *obj, int part, int model, int point, float pitch, float yaw, float roll, int kind, int flags, float speed)
{
    float *matrix;
    Mtx world;
    Vec3 pos, rot, at;
    float a, b, c;
    Prop *prop;
    int body;

    if (obj->model->numMatrices > 0 && (obj->prop->flags & 0x200000) && (obj->prop->flags & 8))
        matrix = obj->mtx + obj->bones->parts[part] * 16;
    else
        matrix = obj->prop->matrix;
    sub_1528A0(matrix, &a, &b, &c);
    pos.x = matrix[12];
    pos.y = matrix[13];
    pos.z = matrix[14];
    sub_A14B0(&world, obj->prop, 1, 0);
    matTransformPoint(&world, &pos);
    rot.x = wrapDegrees((c - 3.1415927f) * 57.295776f + obj->prop->unk0C0 + pitch);
    rot.y = wrapDegrees((b - 1.5707964f) * 57.295776f + obj->prop->heading + yaw);
    rot.z = wrapDegrees((-a) * 57.295776f + obj->prop->unk0C8 + roll);
    prop = propCreate(model, &pos, &rot, 0, 0);
    body = sub_16C170(prop, 1);
    if (!body) {
        propFree(prop);
        return 0;
    }
    sub_172760(body, prop, kind, -1, flags);
    if (point >= 0) {
        Vec3 *p = &modelPart(prop->obj->model, point >> 16)->points[point & 0xFFFF].pos;

        at.x = 0.0f - p->x;
        at.y = 0.0f - p->y;
        at.z = 0.0f - p->z;
        matRotateVec(BODY(body)->unk000, &at);
        vecAdd(&at, (Vec3 *)BODY(body)->pos, &at);
        BODY(body)->pos[0] = at.x;
        BODY(body)->pos[1] = at.y;
        BODY(body)->pos[2] = at.z;
    } else {
        at.x = pos.x;
        at.y = pos.y;
        at.z = pos.z;
    }
    sub_165A40(body);
    sub_167880(body);
    if (dword_4E7944 > 0 && obj->partPoints && speed != 0.0f) {
        float scale;
        Vec3 v, spin, arm;

        v.x = matrix[12] - obj->partPoints->pos[part].x;
        v.y = matrix[13] - obj->partPoints->pos[part].y;
        v.z = matrix[14] - obj->partPoints->pos[part].z;
        scale = (float)dword_4E8CEC / dword_4E794C * speed;
        v.x = scale * v.x;
        v.y = scale * v.y;
        v.z = scale * v.z;
        matRotateVec(&world, &v);
        sub_167CE0(body, &v);
        vecSub(&arm, &at, &pos);
        vecCross(&spin, &arm, &v);
        sub_167C00(body, &spin.x);
    }
    return prop;
}

}
