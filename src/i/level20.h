#ifndef LEVEL20_H
#define LEVEL20_H
/* What the level of the scripts 0x20D7D0 - 0x20FFF0 keeps between ticks. */
#include "actors.h"
#include "effects.h"
#include "../d/particle.h"

typedef struct Spots20 {        /* points of light on a prop, sub_20E2E0 */
    int   count;                /* 0x00 0: not drawn */
    int   made;                 /* 0x04 the points are set, sub_20DFA0 */
    Vec3  lo, hi;               /* 0x08 the box they move in */
    struct {
        Vec3  pos;
        Vec3  speed;            /* per second */
        unsigned char colour[4];
    } spots[20];                /* 0x20 */
} Spots20;
ASSERT_SIZE(Spots20, 592);

/* the big gun that a player turns with the camera at sub_20EE40, 72 bytes; Prop.data of the machine, sub_20FF20 */
typedef struct Machine20 {
    int   state;                /* 0x00 0 at rest, 1 firing, 2 winding down: sub_20F2B0 */
    float height;               /* 0x04 0.61 at the start, -0.74 to 1.12 */
    float recoil;               /* 0x08 -0.1 to 0 */
    int   unk0C[6];
    float aimX, aimY;           /* 0x24 -1 to 1 (guess) */
    int   fire;                 /* 0x2C the button is held */
    int   turning;              /* 0x30 0 when the ring has reached its angle, sub_20F6B0 */
    int   unk34[3];
    float angle;                /* 0x40 the ring turns to this one, radians */
    float unk44;                /* 0x44 */
} Machine20;
ASSERT_SIZE(Machine20, 72);

typedef struct LevelState20 {
    ParticleDef particles[3];   /* 0x000 */
    union {
        EmitterDef emitters[3]; /* 0x18C */
        struct {
            char  pad18C[0x20];
            unsigned int lampColour;    /* 0x1AC changes with the lamp of room 12, sub_20FBD0 */
            char  pad1B0[8];
            unsigned int lampColour2;   /* 0x1B8 the same */
        };
    };
    Emitter *emitter;           /* 0x3F0 */
    Machine20 machine;          /* 0x3F4 */
    unsigned int props[4];      /* 0x43C ids */
    float hum;                  /* 0x44C volume of the sounds, on its way to humGoal */
    float humGoal;              /* 0x450 */
    int   humSounds[3];         /* 0x454 */
    int   hallSound;            /* 0x460 */
    int   alarmSounds[2];       /* 0x464 (guess) */
    int   sound;                /* 0x46C */
    float climb;                /* 0x470 speed of the machine up or down */
    Spots20 spots;              /* 0x474 */
    int   texture;              /* 0x6C4 */
    int   drawn;                /* 0x6C8 tick at which sub_20E860 last drew */
} LevelState20;
ASSERT_OFFSET(LevelState20, emitter, 0x3F0);
ASSERT_OFFSET(LevelState20, sound, 0x46C);
ASSERT_OFFSET(LevelState20, texture, 0x6C4);
ASSERT_SIZE(LevelState20, 1740);
#endif
