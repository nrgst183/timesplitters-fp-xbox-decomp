#ifndef BOSS81_H
#define BOSS81_H
/* boss of level 81. Names of fields are guesses unless unkXX. */
#include "types.h"
#include "actors.h"
#include "effects.h"

typedef struct Glow {           /* 96 bytes */
    Vec3  unk00, unk0C, unk18;  /* 0x00 */
    Vec3  pos;                  /* 0x24 */
    float time;                 /* 0x30 */
    float length;               /* 0x34 */
    int   ended;                /* 0x38 1: leaves an effect behind */
    int   unk3C;
    float unk40[8];             /* 0x40 for sub_2AE400 */
} Glow;
ASSERT_SIZE(Glow, 96);

typedef struct ArmGun {         /* 40 bytes */
    float rate;                 /* 0x00 added to Arm.yaw for each tick */
    float onTime, offTime;      /* 0x04 for type 2 of unk20: seconds it fires and rests, a guess */
    float time;                 /* 0x0C since the last change of phase */
    int   phase;                /* 0x10 0 waits until it points at the target, 1 fires, 2 rests */
    int   shots;                /* 0x14 left */
    int   maxShots;             /* 0x18 shots after loading */
    int   unk1C, unk20;         /* 0x1C equal, or both 0: it flashes */
    int   type;                 /* 0x24 index into DamageType */
} ArmGun;
ASSERT_SIZE(ArmGun, 40);

typedef struct Arm {            /* 300 bytes */
    Vec3  unk00;                /* 0x00 a point near pos: sub_297D60 */
    Vec3  pos;                  /* 0x0C */
    float angle;                /* 0x18 follows its target by a degree at a time */
    float maxAngle, minAngle;   /* 0x1C */
    float yaw, pitch;           /* 0x24 degrees; sub_297D60 fires when 0x24 is above 1 and clears it */
    char  pad2C[8];
    Vec3  unk34;                /* 0x34 a point 1.5 behind the glow */
    float unk40;                /* 0x40 moves with the speed unk48 while it is loaded */
    float unk44;
    float unk48;                /* 0x48 */
    int   unk4C;                /* 0x4C not 0: does not fire; the steps of loading, 1 to 6 */
    int   current;              /* 0x50 index into gun */
    Glow  glow;                 /* 0x54 */
    ArmGun gun[3];              /* 0xB4 */
} Arm;
ASSERT_SIZE(Arm, 300);

typedef struct Pod {            /* 416 bytes */
    Vec3  offset;               /* 0x00 from unk09C of the boss, in state 3 */
    Vec3  pos;                  /* 0x0C */
    Vec3  unk18;                /* 0x18 its position before */
    float unk24, unk28;         /* 0x24 angles around the boss, the same as yaw and pitch of Arm: set to 120 and 20 times its number, less 20 */
    int   state;                /* 0x2C */
    int   unk30;                /* 0x30 1: it circles the other way round */
    float unk34;                /* 0x34 seconds in state */
    float unk38;                /* 0x38 0-1 */
    float unk3C, unk40;         /* 0x3C */
    int   unk44;                /* 0x44 */
    Glow  *glow;                /* 0x48 */
    struct Emitter *emitter;    /* 0x4C */
    union {                     /* 0x50 */
        struct {
            EmitterDef emitterDef;
            ParticleDef particleDef;    /* 0x11C */
        };
        struct {
            char  pad50[0x20];
            int   colours[5];   /* 0x70 of emitterDef; the third is not touched */
        };
    };
} Pod;
ASSERT_SIZE(Pod, 416);

typedef struct Boss81 {         /* 0x64DC bytes */
    struct { int lo, hi; } range[11];   /* 0x000 degrees: 30 and 42 wide in turn from 40 on; one that crosses 360 is split, sub_296BD0 */
    int   wide[10];             /* 0x058 1 for those of 42 */
    int   unk080;
    Vec3  unk084;               /* 0x084 */
    int   stage;                /* 0x090 index into range */
    int   unk094;               /* 0x094 1: within 15 of the middle of its range */
    char  mode;                 /* 0x098 */
    char  pad099[3];
    Vec3  unk09C;               /* 0x09C */
    Vec3  dir;                  /* 0x0A8 */
    Vec3  pos;                  /* 0x0B4 */
    Vec3  unk0C0;               /* 0x0C0 */
    Vec3  unk0CC;               /* 0x0CC what the arms aim at */
    Vec3  unk0D8;               /* 0x0D8 */
    float unk0E4;               /* 0x0E4 an angle, degrees */
    float unk0E8;               /* 0x0E8 angles, degrees: unk0EC - unk0F4 */
    float unk0EC, unk0F0, unk0F4; /* 0x0EC from unk09C and from unk0C0 to unk084 */
    float unk0F8, unk0FC, unk100; /* 0x0F8 */
    float unk104;               /* 0x104 squares of distances */
    float unk108, unk10C;       /* 0x108 the same two, without the height */
    Arm   arm[3];               /* 0x110 */
    Glow  glow[2];              /* 0x494 */
    float unk554[8];            /* 0x554 */
    Vec3  unk574;               /* 0x574 */
    float unk580;               /* 0x580 */
    float unk584;               /* 0x584 */
    int   unk588;               /* 0x588 */
    int   state;                /* 0x58C */
    int   unk590, unk594;       /* 0x590 */
    char  pad598[4];
    int   unk59C;               /* 0x59C 1: an arm has its target in reach */
    float unk5A0;               /* 0x5A0 */
    float unk5A4, unk5A8;       /* 0x5A4 factors: of the reach of the arms, of the rate of fire */
    Prop *unk5AC;               /* 0x5AC two attackers, and 0.2 for each of their hits: sub_298BA0 */
    float unk5B0;
    Prop *unk5B4;               /* 0x5B4 */
    float unk5B8;
    Prop *prop;                 /* 0x5BC */
    float unk5C0;               /* 0x5C0 height of something */
    char  sphere[0x96C];        /* 0x5C4 built by sub_2BD480; its real size is unknown */
    Pod   pods[3];              /* 0xF30 */
    Vec3  hitPos;               /* 0x1410 last hit on the shield */
    Vec3  hitOffset;            /* 0x141C the same from unk09C */
    Vec3  unk1428;              /* 0x1428 a point of the plane with the normal mtx.m[0] */
    float charge;               /* 0x1434 of the shield: a guess */
    float hitFade;              /* 0x1438 */
    Vec3  grid[32][32];         /* 0x143C a round shield (a guess): made by sub_295220 */
    float unk443C[32][32];
    int   colours[32][32];      /* 0x543C of the points of grid */
    int   hitState;             /* 0x643C 2: hit */
    PropLight light;            /* 0x6440 for Prop.light */
    float unk6494;              /* 0x6494 */
    float unk6498;              /* 0x6498 by difficulty: 0.6, 0.9, 1.1 */
    Mtx   mtx;                  /* 0x649C */
} Boss81;
ASSERT_SIZE(Boss81, 0x64DC);
ASSERT_OFFSET(Boss81, grid, 0x143C);
ASSERT_OFFSET(Boss81, unk0D8, 0xD8);
ASSERT_OFFSET(Boss81, arm, 0x110);
ASSERT_OFFSET(Boss81, prop, 0x5BC);
ASSERT_OFFSET(Boss81, light, 0x6440);
ASSERT_OFFSET(Pod, emitter, 0x4C);
ASSERT_OFFSET(Boss81, mtx, 0x649C);

extern Boss81 *dword_78B1E8;
#endif
