/* Fx: 100 pooled light-and-model effects (beams, flashes, rings), 0xD0 bytes each. */
#ifndef FX_H
#define FX_H
#include "types.h"
#include "effects.h"



typedef struct {            /* 0x90 bytes. The names of the fields from 0x44 on are guesses */
    int   picture;          /* 00 for texGetId */
    int   kind;             /* 04 1: the first of the two types of Fx, else the second */
    int   duration;         /* 08 */
    unsigned int colour;    /* 0C */
    float life;             /* 10 seconds, 0: for ever (sub_15A70) */
    float fadeIn;           /* 14 seconds */
    float fadeOut;          /* 18 seconds: how long it fades at the end of its life (sub_15350, sub_15A70, sub_109330), but the time at which
                               the fading begins in sub_13450, sub_13A50 and sub_100E70 */
    float unk1C;
    float width, height;    /* 20 half the size of a sprite */
    float maxSize;          /* 28 of a sprite, on the screen */
    int   unk2C[2];
    float unk34;
    float growth;           /* 38 of the width, each second (sub_15350, sub_109330); in sub_1078A0 x and z of the size are multiplied by growth * ticks + 1 at each step */
    float growthY;          /* 3C of the height, the same */
    float spin;             /* 40 degrees */
    float gravity;          /* 44 */
    Vec3  speed;            /* 48 */
    Vec3  spread;           /* 54 */
    Vec3  dir;              /* 60 used when the caller gives none */
    Vec3  sway;             /* 6C with the angle, sub_105B90 */
    float friction;         /* 78 what is left of the speed after touching the ground */
    float bounce;           /* 7C */
    int   unk80[4];
} FxType;
ASSERT_SIZE(FxType, 0x90);

typedef struct {            /* one for each type */
    int   expires;          /* goes when its time is over (sub_10A760) */
    int   max;              /* -1: no limit */
    int   dataSize;
    int   unk0C;
} FxLimit;


/* data of type 32, a lightning: a bundle of strands from one place to another. The first strand is the straight line */
typedef struct {
    int   unk00[3];
    Vec3  pos;              /* 0C */
    int   alpha;            /* 18 */
} BoltJoint;

typedef struct {
    int   count;
    BoltJoint joints[16];
    float angle;            /* 1C4 radians */
    float cosine, sine;     /* 1C8 */
    float speed;            /* 1D0 */
    float start;            /* 1D4 */
    float unk1D8, unk1DC;
} BoltStrand;
ASSERT_SIZE(BoltStrand, 480);

typedef struct {
    int   count;
    BoltStrand strands[5];
    Vec3  end;              /* 964 */
    float length;           /* 970 */
    Vec3  side, up;         /* 974 */
    unsigned int colour[2]; /* 98C alpha on top */
} Bolt;

/* data of type 34 */
typedef struct {
    Mtx   m;
    Vec3  p[16];            /* 40 */
    Vec3  rot;              /* 100 degrees */
    Vec3  size;             /* 10C */
    Vec3  pos;              /* 118 where the box was worked out last (guess) */
    float unk124;
    float unk128;           /* change of unk124 in a second */
    float unk12C;
} FxRing;

/* the data of types 25 and 26; of 25 only the first two are used */
typedef struct FxFlash {
    int   kind;                 /* 0x00 index into unk_4E0FA0 */
    unsigned int colour;        /* 0x04 */
    float size;                 /* 0x08 */
    Vec3  p[14];
    float start[14];            /* 0xB4 when each of its parts begins */
    float unkEC[14];
    Vec3  v[14];
    float angle[14];
} FxFlash;

/* data of types 13 and 14: a trail */
typedef struct {
    Vec3  dir;
    float head;             /* 0C the next point, with a fraction */
    Vec3  p[17];            /* 10 */
    float time[17];         /* DC */
    Vec3  side, up;         /* 120 */
    float rate;             /* 138 */
} FxTrail;

typedef struct {            /* data of types 28, 29, 35, 36 and 39: a trail with its own two directions at each point */
    float head;             /* the next point, with a fraction */
    Vec3  p[17];
    float time[17];         /* D0 */
    Vec3  side[17];         /* 114 */
    Vec3  up[17];           /* 1E0 */
    float rate;             /* 2AC */
    int   kind;             /* 2B0 colours, 0 to 2; types 28 and 29: a colour, 0: that of the type */
} FxRibbon;

/* data of types 4 and 5: lines that fly */
typedef struct { struct { Vec3 a; float unk0C; Vec3 b; float unk1C; } p[46]; Vec3 speed[1]; } Streaks;

/* data of types 6 and 7: the same, given off one after the other */
typedef struct {
    float head;             /* the next one, with a fraction */
    struct { Vec3 a; float unk0C; Vec3 b; float unk1C; } p[100];
    Vec3  speed[100];       /* C84 */
    float time[1];          /* 1134 */
} FxStreakSpray;

/* data of types 17 and 18: squares given off one after the other */
typedef struct {
    struct { Vec3 pos; float unk0C; } p[100];
    struct { Vec3 speed; float unk0C; } v[100];     /* 640 */
    float head;             /* C80 */
    float time[100];        /* C84 */
    float spin[100];        /* E14 */
    unsigned int colour;    /* FA4 */
} FxSpray;


extern Fx *g_fxFree;
extern Fx *g_fxLists[];             /* first entry of each type */
extern int g_fxCounts[];
extern int dword_4E60E0;
extern FxType g_fxTypes[131];                               /* the count rests on one sign: 131 end exactly at the next object. 129 is the highest that is used, the last one is all 0 */
extern FxLimit g_fxLimits[];


/* data of type 23: squares of different colours in one place, also the ring where a pick-up comes back (src/c/pickup.c). The arrays may be
   longer or shorter: only their distance is known */
typedef struct FxGroup {
    Mtx   place;                /* 0x000 */
    Vec3  pos[100];             /* 0x040 */
    unsigned int colour[100];   /* 0x4F0 */
    float spin[100];            /* 0x680 */
    float angle;                /* 0x810 */
} FxGroup;
ASSERT_OFFSET(FxGroup, angle, 0x810);
#endif
