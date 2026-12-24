#ifndef VEHICLE_H
#define VEHICLE_H
/* vehicles: what their props carry in Prop.data. Private to src/e */
#include "physics.h"

/* a seat of a vehicle, 52 bytes */
typedef struct Seat {
    unsigned int rider;         /* 0x00 id of a prop, 0 = free */
    int   point;                /* 0x04 place to get out: a point of a part, part in the high half */
    int   anim[2];              /* 0x08 of the rider, sub_17A000: getting in and out (sub_17E680) */
    int   idle;                 /* 0x10 animation of sitting; for the driver one that steers, sub_17C4C0 */
    int   unk14;                /* 0x14 animation */
    int   unk18, unk1C;         /* 0x18 animations of a rider that is hit(?), sub_17C640 */
    Vec3  pos;                  /* 0x20 relative to the vehicle */
    int   gun;                  /* 0x2C index into the guns, -1 = none */
    int   kind;                 /* 0x30 0 the driver, 2, 3, 4 */
} Seat;
ASSERT_SIZE(Seat, 52);

typedef struct VehicleGun {     /* 16 bytes */
    Unit *target;               /* 0x00 the gun itself, sub_180920 */
    unsigned short point;       /* 0x04 of the first part of the model, where it stands */
    unsigned short seat;        /* 0x06 of the one who fires it */
    float unk08;
    int   part;                 /* 0x0C of the model that takes the matrix of the body, -1 = none: sub_173790 */
} VehicleGun;

typedef struct WheelDef { float radius; float unk04[6]; } WheelDef;     /* 28 bytes, 0x4E8270 by Setup64.unk24[1] and [2]: sub_17F830 */

/* 100 bytes, one for each wheel or the like: a guess from sub_174D60 */
typedef struct VehicleWheel {
    float *unk00;               /* 0x00 what it is made from, a WheelDef: 1, 2 limits, 3, 4, 6 grips (sub_175910) */
    Emitter *smoke;             /* 0x04 the dust it raises */
    int   flags;                /* 0x08 1 driven, 2 steered */
    unsigned int tick;          /* 0x0C when it last touched the ground */
    int   part;                 /* 0x10 of the model */
    Vec3 *point;                /* 0x14 its middle */
    float unk18;                /* 0x18 how far it has turned */
    float angle;                /* 0x1C it is turned to, with flags & 2 (sub_175910) */
    float unk20;                /* 0x20 a radius */
    float radius;               /* 0x24 (sub_174860, sub_175910) */
    Vec3  place;                /* 0x28 *point as it was at the start: x > 0 on one side, z > 0 in front */
    Vec3  turned;               /* 0x34 place turned with the vehicle, sub_173790 */
    Vec3  pos;                  /* 0x40 in the world */
    float unk4C, unk50;         /* 0x4C, 0x50 the force along */
    float unk54, unk58;         /* 0x54 its turning */
    float drive;                /* 0x5C */
    float brake;                /* 0x60 */
} VehicleWheel;
ASSERT_SIZE(VehicleWheel, 100);

/* 24 bytes, one for each corner */
typedef struct Spring {
    float x, y, z;              /* 0x00 relative to the vehicle; y moves */
    float speed;                /* 0x0C */
    float stiff;                /* 0x10 squared: the force for each unit of y */
    float damping;              /* 0x14 */
} Spring;
ASSERT_SIZE(Spring, 24);

/* what a kind of vehicle is made from; the parts used here, the size is unknown */
typedef struct VehicleDef {
    int   unk00;                /* 0x00 handed on for the texts, sub_17CF30 */
    float power;                /* 0x04 times ratio: the throttle, sub_172EE0 */
    float brake;                /* 0x08 */
    float unk0C;                /* 0x0C factor */
    float maxAngle;             /* 0x10 of the steered wheels */
    int   lowestGear;           /* 0x14 the greatest gear when driving backwards, sub_177AE0 */
    float maxTurn;              /* 0x18 limits of Vehicle.unk528, sub_1753A0 */
    float minTurn;              /* 0x1C */
    union {
        float up[6];            /* 0x20 by Vehicle.unk5C: above this speed the next gear, sub_177AE0 */
        struct { float unk20[5]; float maxSpeed; };     /* 0x34 the steering gets weaker towards it, sub_172EE0 */
    };
    float down[7];              /* 0x38 the same: below it the gear before; the number is what fits */
    float ratio[5];             /* 0x54 by Vehicle.unk5C, from 1; the number is what fits */
    struct { float min, max, stiff, damping, give; } spring[2];    /* 0x68 stiff and damping for a quarter of the mass, sub_17F7B0 */
    int   unk90[2];
    float gravity;              /* 0x98 factor */
    int   numWheels;            /* 0x9C */
    unsigned char unkA0;        /* 0xA0 handed to sub_172760 */
    int   unkA4;                /* 0xA4 the same, -1 = none */
    int   unkA8;                /* 0xA8 for Vehicle.flags at the start */
    int   camera;               /* 0xAC for sub_CB060 */
    void (*made)(Prop *prop, struct Setup64 *setup);    /* 0xB0 fills in the wheels and the seats: sub_17F830 */
    int   startSound;           /* 0xB4 */
    int   sounds[4];            /* 0xB8 */
    int   skidSound;            /* 0xC8 */
    int   unkCC;                /* 0xCC a sound */
    float range;                /* 0xD0 of the sounds */
    float pitch;                /* 0xD4 */
} VehicleDef;
ASSERT_OFFSET(VehicleDef, spring, 0x68);
ASSERT_OFFSET(VehicleDef, camera, 0xAC);
ASSERT_OFFSET(VehicleDef, pitch, 0xD4);

/* the gear of a vehicle, Vehicle.unk5C and .gear */
typedef struct GearState {
    int   unk00;
    int   gear;
} GearState;

/* where it is on a path; the size is unknown, 0x3E0 or more. Handed as a whole to an inlined function in sub_17BFB0 and sub_17E5C0 */
typedef struct PathState {
    int   unk00[10];
    int   from;                 /* 0x28 id of a path node: the nearest, sub_177F20 */
    int   unk2C[2];
    int   current;              /* 0x34 the same at first */
    int   next;                 /* 0x38 id of nextNode */
    int   unk3C[3];
    NodeWalk walk;              /* 0x48 */
    int   step;                 /* 0x388 place in the way, -1 before the first */
    int   lastStep;             /* 0x38C the same when it left the way */
    int   flags;                /* 0x390 1 backwards(?), 2 the second of the two ways, at 0x24 */
    float speedFactor;          /* 0x394 8 at the start: sub_2A0500 */
    float unk398;               /* 0x398 seconds since a node was reached, counted down from 5 */
    char  pad39C[4];
    Contact contact;            /* 0x3A0 the hardest of the tick, sub_17BDC0 */
    int   contactTime;          /* 0x3D8 tick */
    float contactSpeed;         /* 0x3DC */
} PathState;
ASSERT_OFFSET(PathState, contactTime, 0x3D8);
ASSERT_OFFSET(PathState, unk398, 0x398);
PathState *sub_177920(Prop *obj);

/* the record behind the prop of a vehicle; the parts used here. Parts of vehicle.c still use offsets */
typedef struct Vehicle {
    struct Vehicle *next, *prev; /* 0x000 the list dword_7A20C0 */
    float matrix[16];           /* 0x008 */
    int   body;                 /* 0x048 */
    Prop *prop;                 /* 0x04C */
    VehicleDef *def;            /* 0x050 */
    int   state;                /* 0x054 1 to 4: nobody can get in */
    int   flags;                /* 0x058 */
    union {
        struct {
            int unk5C;          /* 0x05C 5 - unk5C goes into the pitch of the engine */
            int gear;           /* 0x060 0 none, 2 backwards */
        };
        GearState gears;        /* 0x05C the two together, as they are handed to an inlined function in sub_177960 */
    };
    void (*steering)(Prop *prop, struct VehicleInput *input);       /* 0x064 sub_177960 */
    void (*update)(Prop *prop); /* 0x068 */
    char *(*gearText)(Prop *prop, char *text);      /* 0x06C sub_177C20 */
    Seat  seat[4];              /* 0x070 the number is what fits */
    int   numSeats;             /* 0x140 */
    VehicleGun gun[2];          /* 0x144 the number is what fits */
    int   numGuns;              /* 0x164 */
    int   unk168;               /* 0x168 like parts, bits of ObjInst.shownParts */
    int   parts[2];             /* 0x16C bits of ObjInst.shownParts */
    VehicleWheel wheel[8];             /* 0x174 the number is what fits */
    Spring spring[4];           /* 0x494 */
    int   unk4F4;               /* 0x4F4 the part that stands on the springs, sub_173790 */
    int   springPoint;          /* 0x4F8 a point of a part: its height counts */
    void (*entered)(Prop *prop, Chr *chr);      /* 0x4FC */
    void (*leaving)(Prop *prop, Chr *chr);      /* 0x500 */
    void (*driving)(Prop *prop, float *amount);     /* 0x504 */
    void (*braking)(Prop *prop, int);               /* 0x508 */
    void (*reversing)(Prop *prop, float *amount);   /* 0x50C */
    void (*gearChanged)(Prop *prop, int *old);  /* 0x510 */
    void (*skidding)(Prop *prop, Contact *contact);  /* 0x514 a wheel slides sideways: sub_175910 */
    void (*springEnd)(Prop *prop, int);         /* 0x518 */
    void (*crashed)(Prop *prop, Contact *contact);  /* 0x51C hard, and 0x520 less hard: sub_17BDC0 */
    void (*bumped)(Prop *prop, Contact *contact);
    void (*hit)(Prop *prop, struct Damage *hit); /* 0x524 */
    float unk528;               /* 0x528 a speed */
    float speed;                /* 0x52C along its own axis */
    float throttle;             /* 0x530 */
    float brake;                /* 0x534 */
    float steer;                /* 0x538 */
    Vec3  lastVelocity;         /* 0x53C */
    float trackPos[2];          /* 0x548 of the tracks of model 11 */
    float trackSpeed[2];        /* 0x550 */
    float ground;               /* 0x558 height of the ground */
    int   driverTime;           /* 0x55C ticks with somebody in it */
    float skid;                 /* 0x560 */
    float engine;               /* 0x564 */
    PathState path;             /* 0x568 node: 0x5B0 */
    Vec3  unk948;
    char  pad954[0x14];
    int   sound;                /* 0x968 handle of a third sound, sub_179C30 */
    float soundVolume;          /* 0x96C */
} Vehicle;
ASSERT_OFFSET(Vehicle, numSeats, 0x140);
ASSERT_OFFSET(Vehicle, numGuns, 0x164);
ASSERT_OFFSET(Vehicle, spring, 0x494);
ASSERT_OFFSET(Vehicle, entered, 0x4FC);
ASSERT_OFFSET(Vehicle, hit, 0x524);
ASSERT_OFFSET(Vehicle, ground, 0x558);
ASSERT_OFFSET(Vehicle, path, 0x568);
ASSERT_OFFSET(Vehicle, unk948, 0x948);
ASSERT_OFFSET(Vehicle, sound, 0x968);

/* what a driver wants, 32 bytes or more: a guess from sub_177960 */
typedef struct VehicleInput {
    float steer;                /* 0x00 the four are used as an array by sub_1730E0 */
    float drive;                /* 0x04 */
    float unk08;
    float unk0C;
    float backwards, forwards;  /* 0x10 */
    int   flags;                /* 0x18 1, 2 all forwards or backwards, 0x40 get out, 0x80 fire, 0x100 horn(?), 0x200 change the seat: sub_17DA00 */
    unsigned int driver;        /* 0x1C id of a prop */
} VehicleInput;

/* where a vehicle was at the last checkpoint (guess), 36 bytes, 10 of them */
typedef struct VehiclePlace {
    struct PropSetup *setup;    /* 0x00 which vehicle */
    Vec3  pos;                  /* 0x04 */
    Vec3  angle;                /* 0x10 */
    float health;               /* 0x1C */
    int   unk20;                /* 0x20 from 0x558 of the vehicle */
} VehiclePlace;
ASSERT_SIZE(VehiclePlace, 36);

void sub_17AEE0(Prop *obj, Seat *seat);
Seat *sub_172C80(Prop *obj, int *next);
#endif
