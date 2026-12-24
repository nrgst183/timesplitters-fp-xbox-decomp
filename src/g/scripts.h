#ifndef SCRIPTS_H
#define SCRIPTS_H
#include "actors.h"
#include "level.h"
#include "weapons.h"
#include "effects.h"
#include "sound.h"
#include "maths.h"

/* data of a moving object; doors, lifts and level-specific machines */
typedef struct Mover {
    int   mode;                 /* 0x00 */
    char  pad04[0xC];
    float pos;                  /* 0x10 */
    float unk14;
    float target;               /* 0x18 */
    float unk1C;
    Vec3  prevOffset;           /* 0x20 sub_205620 */
    Vec3  offset;               /* 0x2C */
    char  pad38[8];
    float angle;                /* 0x40 */
    char  pad44[0xC];
    float unk50;                /* 0x50 */
    char  pad54[0x38];
    float (*move)(Prop *prop, float, float);    /* 0x8C sub_1E0CB0 */
    char  pad90[0x10];
    int   unkA0;                /* 0xA0 step of a route, sub_2056F0 */
    float unkA4;                /* 0xA4 */
    float speed;                /* 0xA8 */
    int   state;                /* 0xAC */
    Vec3  axis;                 /* 0xB0 it turns round */
    char  padBC[0xC];
    int   unkC8;                /* 0xC8 */
    char  padCC[0x18];
    float unkE4;                /* 0xE4 */
    char  padE8[0x14];
    int   unkFC;                /* 0xFC */
    char  pad100[0x50];
    int   unk150;               /* 0x150 */
} Mover;

/* a row of blasts that walks through the sky (guess), 44 bytes: sub_1E2B80 */
typedef struct BlastRow {
    Vec3  pos;                  /* 0x00 */
    Vec3  target;               /* 0x0C they fly towards */
    Vec3  step;                 /* 0x18 from one to the next */
    int   count;                /* 0x24 still to come */
    int   wait;                 /* 0x28 ticks */
} BlastRow;
ASSERT_SIZE(BlastRow, 44);

/* data of the prop 595, a crane (guess), 72 bytes: sub_1E8C80, sub_1E5EB0 */
typedef struct LevelCrane {
    int   unk00;
    float unk04, unk08, unk0C;  /* 0x04 0.1, 0.3 and 0.61 at first */
    Vec3  grab;                 /* 0x10 where the grab hangs, sub_1E5EB0 */
    float turn;                 /* 0x1C of the grab, radians */
    float unk20;                /* 0x20 1: the grab is closed */
    float unk24, unk28;         /* 0x24 */
    int   lever;                /* 0x2C a player holds it in this tick (guess) */
    int   back;                 /* 0x30 the grab turns the other way round */
    char  over[2];              /* 0x34 over the first and second turret */
    Prop *held;                 /* 0x38 what hangs on it */
    float heldTurn;             /* 0x3C heading of that against the grab, degrees */
    float heading;              /* 0x40 */
    float heldHeight;           /* 0x44 how far under the grab it hangs */
} LevelCrane;
ASSERT_SIZE(LevelCrane, 72);

/* objects the current level keeps at hand */
typedef struct LevelProps {
    EmitterDef unk000;
    ParticleDef unk0CC;         /* 0x0CC sub_1DE5F0 */
    EmitterDef unk150;          /* 0x150 this one and the next: sub_1E3710 */
    EmitterDef unk21C;
    ParticleDef unk2E8, unk36C, unk3F0, unk474;
    Emitter *unk4F8;            /* 0x4F8 */
    TextOverlay *timer;         /* 0x4FC */
    EmitterDef unk500;          /* 0x500 */
    ParticleDef unk5CC;         /* 0x5CC */
    Emitter *unk650;            /* 0x650 sub_1E8FF0 */
    int   unk654;
    Prop *unk658;
    int   unk65C, unk660;
    int   unk664;
    int   unk668;               /* 0x668 */
    int   spoken;               /* 0x66C the captain has spoken */
    int   unk670;               /* 0x670 1 to 4, counts after a node was reached */
    int   unk674;               /* 0x674 where the player is, 0-4: sub_1E2AD0 */
    int   unk678;               /* 0x678 sound */
    float unk67C, unk680;       /* 0x67C range and volume of it */
    BlastRow rows[5];           /* 0x684 */
    int   nextRow;              /* 0x760 */
    float unk764, unk768;       /* 0x764 seconds until the next flame, and left: sub_1E04F0 */
    LevelCrane crane;           /* 0x76C */
    int   unk7B4, unk7B8, unk7BC;   /* 0x7B4 -1 at first */
    float unk7C0;               /* 0x7C0 */
} LevelProps;

extern int   dword_4E8CEC;      /* frames per second */
extern int   dword_4E7944;      /* frames since the last update */
extern int   dword_79094C;      /* level */

typedef struct TimedProp {      /* 12 bytes; what they are is not known, sub_1EDE40 */
    float time;
    Vec3 *pos;
    unsigned int prop;          /* 0x08 id */
} TimedProp;
extern TimedProp unk_75BF38[12];

typedef struct SelfTest { int (*run)(int); int unk04; int done; int unk0C; } SelfTest;
extern SelfTest off_4FFB68[3];


void  sub_227740(int objective);

/* set-up of objectives (src/i/objective.c): these work on the one that was begun last */
void  sub_227620(int objective);
void  sub_227850(int a, int b, int c, int d, int e);
void  sub_2278E0(int a);
void  sub_227A50(int a);

extern PathNode *g_pathNodes;

/* the state of one level, cleared as a whole by sub_1F5FC0; the names are guesses */
typedef struct LevelRecord78E {
    int   unk00[4];
    int   state;                /* 0x10 */
    int   unk14[3];
    float pos, target;          /* 0x20 */
    int   unk28[2];
    Vec3  turn;                 /* 0x30 Prop.unk0C0 to unk0C8 */
    Vec3  place;                /* 0x3C */
    int   placed;               /* 0x48 */
    int   unk4C;
} LevelRecord78E;
ASSERT_SIZE(LevelRecord78E, 80);
extern LevelRecord78E dword_78ECE0;

extern float dword_7A38A0[2048];    /* sine table */

#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif
#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#define DEG(x) (0.017453292f * (x))

/* set-up of effects: these work on the definition that was begun last */
void  sub_1114D0(float a, float b);
void  sub_1114F0(float a, float b);
void  sub_111550(int field);                    /* a FieldDef */
void  sub_111710(float *times, float *values, int count);
void  sub_111840(float a, float b);
void  sub_111A10(float a, int b, int c);
void  fieldDefInit(FieldDef *def, Vec3 *pos, float a3, int a4, int a5, int a6, float a7, float a8, float a9, float a10);
void  emitterHandleInit(Emitter **handle);
void  particleDefSetScale(Vec3 *scale);

/* points of a part of a model, 24 bytes each; the parts, 200 bytes each, lie just before the model record */
#define PART_POINTS(model, part) FIELD(Vec3 *, (char *)(model) + ((part) - S32(model, 0)) * 200, 120)

static __inline Vec3 *partPoints(struct ObjModel *model, int part)
{
    return PART_POINTS(model, part);
}

static __inline float randf(void)
{
    float r = syncRand() * (1.0f / 4294967296.0f);
    return r;
}

static __inline void vecSet(Vec3 *v, float x, float y, float z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}

static __inline void vecCopy(Vec3 *dst, Vec3 *src)
{
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
}

static __inline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

static __inline float sineOf(float x)
{
    x *= 325.94931f;
    return dword_7A38A0[(int)(x + 0.5f) & 0x7FF];
}

static __inline float cosineOf(float x)
{
    x *= 325.94931f;
    return dword_7A38A0[((int)(x + 0.5f) + 512) & 0x7FF];
}

static __inline int soundPlayAt(int id, Vec3 *pos)
{
    SoundRequest sound;

    sub_45390(&sound);
    sound.hasPos = 1;
    sound.id = id;
    sound.pos.x = pos->x;
    sound.pos.y = pos->y;
    sound.pos.z = pos->z;
    return sub_45820(&sound);
}
#endif
