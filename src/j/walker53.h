#ifndef WALKER53_H
#define WALKER53_H
/* the walking machine of level 53 (parts named TCV1 to TCV7). Names of fields are guesses unless unkXX. */
#include "types.h"
#include "actors.h"

typedef struct WalkerGun {      /* 76 bytes, 5 at 0x51B9C8 */
    float yaw;                  /* 0x00 degrees */
    float most, least;          /* 0x04 limits of yaw, sub_252150 */
    float pitch;                /* 0x0C degrees */
    Vec3  target;               /* 0x10 */
    int   timer;                /* 0x1C ticks on target */
    int   kind;                 /* 0x20 0, 1: how long it has to be on target */
    int   part, part2;          /* 0x24 */
    int   point, point2, muzzle; /* 0x2C part << 16 | index of a point of that part */
    void (*aim)(struct WalkerGun *);                            /* 0x38 sets target */
    void (*fire)(Prop *, Vec3 *pos, Vec3 *dir, int gun);        /* 0x3C */
    void (*turn)(Prop *, struct WalkerGun *, float yaw, float pitch, int left); /* 0x40 */
    int  (*ready)(float yaw, struct WalkerGun *);               /* 0x44 */
    int   unk48;
} WalkerGun;
ASSERT_SIZE(WalkerGun, 76);

typedef struct WalkerJet {      /* 24 bytes, 2 at 0x51B998 */
    int   emitterA, emitterB;   /* 0x00 index into WalkerState.emitters */
    int   part;                 /* 0x08 */
    float angle;                /* 0x0C */
    int   mode;                 /* 0x10 0, 1, 2 */
    float speed;                /* 0x14 */
} WalkerJet;
ASSERT_SIZE(WalkerJet, 24);

typedef struct WalkerEmitter {  /* 12 bytes, 10 at 0x51B920 */
    int   index;                /* 0x00 index into Prop.emitters */
    float target, level;        /* 0x04 */
} WalkerEmitter;

typedef struct WalkerState {    /* 100 bytes at 0x78B560 */
    WalkerGun *guns;            /* 0x00 */
    WalkerJet *jets;            /* 0x04 */
    WalkerEmitter *emitters;    /* 0x08 */
    int  *names;                /* 0x0C five props */
    int   swayTime;             /* 0x10 */
    float unk14, unk18, unk1C;
    Vec3  home;                 /* 0x20 */
    int   started;              /* 0x2C */
    int   moving;               /* 0x30 */
    int   state;                /* 0x34 */
    int   prevState;            /* 0x38 */
    int   stateTime;            /* 0x3C */
    int   delay;                /* 0x40 */
    int   unk44;
    float unk48;
    int   unk4C;
    Prop *target;               /* 0x50 */
    float targetAngle;          /* 0x54 */
    Prop *wreck;                /* 0x58 */
    int   unk5C, unk60;
} WalkerState;
ASSERT_SIZE(WalkerState, 100);

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

extern WalkerState dword_78B560;
#endif
