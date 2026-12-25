/* Projectiles (grenades, rockets, mines and similar): one array of 85 entries split into ranges. */
#ifndef PROJECTILE_H
#define PROJECTILE_H
#include "actors.h"
#include "weapons.h"
#include "rooms.h"


typedef struct Projectile { /* 0x22C bytes */
    int   type;             /* -1 when unused */
    int   blast;            /* 004 index into 0x4DB490 */
    int   gun;              /* 008 for sub_B9920 */
    int   flags;            /* 00C */
    int   next, prev;       /* 010 index, -1 none */
    short drawn;            /* 018 1: drawn */
    Vec3  unk01C;
    Vec3  muzzle;           /* 028 */
    Vec3  pos;              /* 034 */
    Vec3  unk040, unk04C, unk058;   /* 040 sub_1B7680 */
    Vec3  way;              /* 064 for one second or tick */
    Vec3  unk070, unk07C;   /* 070 */
    float unk088;
    float unk08C;           /* 08C how fast it turns, the other way after a bounce */
    char  unk090[8];
    float time;             /* 098 when it was fired */
    float unk09C;
    Prop *unk0A0;           /* 0A0 that was hit or carries it (guess), sub_EDD40 */
    float unk0A4;
    Prop *prop;             /* 0A8 */
    struct Fx *fx[15];      /* 0AC */
    struct Emitter *unk0E8[2];  /* 0E8 each is let go by emitterRelease, sub_DC2F0 */
    int   room;             /* 0F0 */
    float unk0F4, unk0F8;
    char  unk0FC[4];
    int   unk100;
    Chr  *target;           /* 104 the character it was given in sub_EA9C0, who also decides 0x10C */
    Prop *unk108;           /* 108 */
    Prop *unk10C;           /* 10C the shooter */
    Vec3  wallPos, wallNormal;  /* 110 */
    Prop *wall;             /* 128 */
    RayHit wallHit;         /* 12C */
    int   first;            /* 14C */
    int   unk150;           /* 150 1 when steered, sub_1B7680 */
    void (*atEnd)(struct Projectile *);     /* 154 sub_DC2F0 */
    Prop *owner;            /* 158 */
    int   part;             /* 15C matrix of the owner's model it is tied to, -1 none: sub_EAD10 takes it from RoomMesh.matrix */
    Vec3  place;            /* 160 where it sticks, seen from its owner; the direction is in unk16C */
    Vec3  unk16C;           /* 16C */
    int   state;            /* 178 */
    float unk17C;           /* 17C a time limit */
    Vec3  surface;          /* 180 direction of the surface that was hit (guess) */
    Prop *unk18C, *unk190;  /* 18C moved with it, sub_DCEF0 */
    char  unk194[4];
    int   bounces;          /* 198 */
    Prop *goal;             /* 19C what it flies to, sub_1F3400 */
    Vec3  unk1A0;           /* 1A0 */
    int   unk1AC;
    int   sound;            /* 1B0 */
    int   unk1B4;           /* 1B4 a counter, types 17 and 18 */
    float tint;             /* 1B8 1 at first, falls to 0 */
    int   unk1BC;           /* 1BC */
    int   from;             /* 1C0 the type it came from */
    Vec3  side, up;         /* 1C4 */
    float unk1DC;           /* 1DC */
    char  unk1E0[4];
    float unk1E4;           /* 1E4 a phase */
    float unk1E8, unk1EC;   /* 1E8 two lengths */
    int   unk1F0;           /* 1F0 alpha, random at first */
    float unk1F4, unk1F8;   /* 1F4 two angles that turn against each other */
    float unk1FC;
    float unk200;           /* 200 brightness */
    int  *holder;           /* 204 where it is kept, cleared with it: sub_DC2F0 */
    union {                 /* 208 */
        char *trail;
        struct {            /* for the type that winds its way round a line: sub_E2F90, sub_F1A90 */
            float turns;    /* 208 a second, either way */
            float turnsMore;            /* 20C their change */
            float radius, laterRadius;  /* 210 of its way, at first and later */
            float startAngle;           /* 218 */
            Vec3  line;     /* 21C the direction it goes on the whole */
            float lineSpeed;            /* 228 */
        } wind;
    };
} Projectile;
ASSERT_SIZE(Projectile, 556);
ASSERT_OFFSET(Projectile, target, 0x104);
ASSERT_OFFSET(Projectile, wall, 0x128);
ASSERT_OFFSET(Projectile, unk150, 0x150);
ASSERT_OFFSET(Projectile, sound, 0x1B0);
ASSERT_OFFSET(Projectile, unk1FC, 0x1FC);
ASSERT_OFFSET(Projectile, tint, 0x1B8);
ASSERT_OFFSET(Projectile, bounces, 0x198);

typedef struct BlastType {  /* 24 bytes, at 0x4DB490 by Projectile.blast */
    int   fx[2];            /* 00 for sub_FF8A0, -1 none */
    float unk08;            /* 08 for Damage.unk58: how strong it is (guess) */
    float radius;           /* 0C sub_186480 takes its square */
    float shake;            /* 10 how far off the players feel it */
    int   flags;            /* 14 1: removed at once, nobody hears it */
} BlastType;
ASSERT_SIZE(BlastType, 24);

extern BlastType unk_4DB490[49];

#endif
