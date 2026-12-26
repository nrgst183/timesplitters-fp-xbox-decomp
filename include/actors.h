#ifndef ACTORS_H
#define ACTORS_H
/* World objects (Prop), what hangs off them (characters, units, pick-ups, mounted guns), players and their views.
   Sizes come from the allocations and array strides in the original. */
#include "types.h"
#include "model.h"
#include "pool.h"
#include "draw.h"

/* a walk from node to node, 0x340 bytes: Chr has one at 0x678, a vehicle at 0x5B0; sub_1596F0 works with it */
typedef struct NodeWalk {
    int   node;                 /* 0x000 index of the last one, Chr.node */
    int   unk004;
    int   next;                 /* 0x008 index of the one it goes to, sub_178100 */
    int   target;               /* 0x00C index, Chr.unk684 */
    short links[100];           /* 0x010 PathLinks to the next area, the nearest one last: numLinks is unk330 */
    short areas[300];           /* 0x0D8 PathLinks from area to area: unk334 of them */
    int   unk330, unk334;       /* 0x330 Chr.unk9A8, unk9AC */
    int   unk338[2];
} NodeWalk;
ASSERT_SIZE(NodeWalk, 0x340);

/* World object; 744 bytes, array at dword_72F5E8. id >> 22 is the array index.
   Earlier names: Object, Entity, Obj, GunModel (gun->model), Actor (a/game1.c). */
typedef struct Prop {
    struct Prop *next;          /* 0x000 active list, head dword_7B4CC0 */
    ObjInst *obj;               /* 0x004 */
    int   unk008;               /* 0x008 flags018 of the previous tick */
    int   unk00C;               /* 0x00C bits by view: drawn in it, sub_8F6B0. 1: h/ragdoll.c */
    int   room;                 /* 0x010 */
    unsigned short unk014;      /* 0x014 like unk00C, sub_8F6B0 */
    char  pad016[2];
    int   flags018;             /* 0x018 */
    int   unk01C;               /* 0x01C number of panes */
    int   kind;                 /* 0x020 single bit, see propKindSetHandler */
    struct ModelInfo *def;      /* 0x024 its entry in dword_791D4C */
    int   flags;                /* 0x028 0x200000 = matrices changed */
    unsigned int id;            /* 0x02C */
    char  numRooms;             /* 0x030 */
    char  unk031;               /* 0x031 */
    char  unk032;               /* 0x032 */
    char  pad033[0x1];
    int   roomNum;              /* 0x034 also compared with 41 and set to 213 by level scripts: meaning uncertain */
    int   rooms[10];            /* 0x038 rooms the prop touches */
    int   name;                 /* 0x060 four character id */
    Vec3  pos;                  /* 0x064 */
    float heading;              /* 0x070 degrees */
    ObjInst *unk074;            /* 0x074 */
    ObjInst *parent;            /* 0x078 model of the prop that carries it; parent->prop is that prop (sub_A2CD0, sub_A2B50) */
    union {                     /* 0x07C depends on kind */
        void *data;
        struct Chr *chr;        /* characters */
        struct Unit *unit;      /* kind 0x200: turrets and other weapon-like props */
        struct Pickup *pickup;  /* kind 0x40, also the bases and flags of the team modes */
        struct Door *door;      /* kind 4 */
        struct Lift *lift;
        struct KeyedProp *keyed; /* switches, levers and seats, level.h */
        struct Mover *mover;    /* lifts and machines in the level scripts */
        struct MountedGun *mount; /* kind 0x10000000 */
        struct ScreenState *screen; /* terminals and other screens, h/widget.h */
    };
    int   body;                 /* 0x080 handle of the physics body, 0 = none */
    int   unk084;               /* 0x084 */
    int   unk088;               /* 0x088 tick stagger */
    struct PropNodes *nodes;    /* 0x08C */
    int   handlerTime;          /* 0x090 tick (dword_7DE318) at which a handler was last set, sub_A5CE0; read by sub_B0770 */
    unsigned short modelNum;    /* 0x094 */
    unsigned short modelInfo;   /* 0x096 index into dword_791D4C, sub_A6880 */
    int   prevFlags;            /* 0x098 flags of the previous tick, sub_A7360 */
    int   flags09C;             /* 0x09C */
    union { short low; int all; } u0A0; /* 0x0A0 one bit per view */
    ObjInst *unk0A4;            /* 0x0A4 a second model like unk074, in use while flag 0x1000000 is set: sub_9F5E0, sub_A2C00 */
    union {                     /* 0x0A8 a position, sub_1E8920 */
        Vec3 unk0A8;
        struct { float pad0A8; float unk0AC; float pad0B0; };
    };
    float unk0B4, unk0B8, unk0BC; /* 0x0B4 a speed per tick in c/breakable.c and d/impact.c; angles for sub_1518F0 in sub_1EB880; 0x0B8 a falling speed in sub_1DF1D0 */
    float unk0C0, unk0C4, unk0C8; /* 0x0C0 angles */
    float unk0CC, unk0D0;       /* 0x0CC */
    Vec3  unk0D4;               /* 0x0D4 a push, sub_1EBDC0 */
    union {                     /* 0x0E0 */
        struct { float unk0E0, unk0E4, unk0E8; };       /* loop volume of a gun, or the view angle at its last tick; angles or speeds in sub_1F8690 */
        Vec3 hitPos;            /* position of a contact, sub_1EBDC0 */
    };
    Vec3  prevPos;              /* 0x0EC position at the last tick, sub_A7360 */
    Vec3  velocity;             /* 0x0F8 per second */
    float prevAngles[3];        /* 0x104 unk0C0, heading and unk0C8 at the last tick */
    int   unk110, unk114;       /* 0x110 -1 and 0, sub_A6880; 0x114 Door.unk54 in c/door.c */
    float unk118[4];            /* 0x118 the part of the screen it is drawn in */
    int   unk128;               /* 0x128 cleared with unk134 by sub_A0010 */
    int   node;                 /* 0x12C */
    int   unk130;               /* 0x130 -1, sub_A6880 */
    float unk134[6];            /* 0x134 */
    float unk14C;               /* 0x14C seconds until the flame in the preview starts again, m/preview.c */
    struct Player *player;      /* 0x150 player driving it, 0 for the rest */
    union {                     /* 0x154 callbacks, set by sub_A5CE0 */
        PropHandler handler[18];
        struct {
            char  pad154[0x20];
            PropHandler unk174;
            char  pad178[4];
            PropHandler think;  /* 0x17C */
            char  pad180[0x1C];
        };
    };
    void (*onHit)(struct Damage *hit);  /* 0x19C called when it is hit, in place of sub_BA230: sub_BB490; set by sub_9E720 */
    int   state;                /* 0x1A0 free for the scripts of each prop */
    union { int unk1A4; float timer; }; /* 0x1A4 free for the scripts of each prop */
    Vec3  centre;               /* 0x1A8 position the physics uses; also the muzzle of a gun */
    Vec3  unk1B4;               /* 0x1B4 copy of centre made with the prop, sub_A6880 */
    Vec3  unk1C0;               /* 0x1C0 */
    float health;               /* 0x1CC */
    float armour;               /* 0x1D0 copied to Chr.armour, sub_654E0 */
    int   unk1D4;               /* 0x1D4 time */
    float maxHealth;            /* 0x1D8 also the limit of armour */
    float unk1DC;               /* 0x1DC */
    int   numUnk1F0, unk1E4;    /* 0x1E0 how many of unk1F0 and unk1F4 */
    int   numEmitters, unk1EC;  /* 0x1E8 how many of emitters and unk200 */
    struct Wall **unk1F0;       /* 0x1F0 arrays of pointers to copies of the model's pieces, sub_9EF60 (rooms.h) */
    struct Piece **unk1F4;
    struct Pane **panes;        /* 0x1F8 rooms.h */
    struct Emitter **emitters;  /* 0x1FC */
    struct PropLamp **unk200;   /* 0x200 rooms.h */
    struct Flag *flag;          /* 0x204 cloth, src/d/misc12.c */
    struct Prop *unk208;        /* 0x208 drawn with it, sub_8F950 */
    struct Prop *unk20C;        /* 0x20C left in its place when it breaks, sub_B9DC0 */
    struct Prop *unk210;        /* 0x210 who set it off: Damage.weapon, sub_AE790 */
    unsigned int unk214;        /* 0x214 id of who hit it last, c/damage.c */
    float unk218;               /* 0x218 */
    struct Wall *unk21C;        /* 0x21C what it stands on (rooms.h), passed on from the carrier; Chr.unkC00 for a character: sub_9FD60, sub_D9130 */
    float unk220, unk224;       /* 0x220 height above unk0AC, and a speed that grows: c/breakable.c */
    int   sound228, sound22C;   /* 0x228 handles of running sounds */
    unsigned int netId;         /* 0x230 same on every machine, 0 if not shared */
    short closestLight[9];      /* 0x234 numbers of lamps, -1 none, in three groups of three: c/proplight.c. Name: TS2 demo (A) */
    char  pad246[2];
    Vec3  unk248;               /* 0x248 a position, sub_A2B50 */
    struct PropLight *light;    /* 0x254 sub_8D930, sub_21DB50 */
    int   life;                 /* 0x258 sent as 16 bits; older damage is ignored */
    float useDistanceSq;        /* 0x25C how near a user has to be, squared (sub_A0D90): 2.5 for kind 4, 2.35 for the rest, sub_A6880 */
    float useCosine;            /* 0x260 how straight he has to look at it, 0.2: sub_A0D90 */
    char  pad264[4];
    struct Message *unk268;     /* 0x268 its health on the HUD: first argument of sub_13A2C0, sub_A7870 */
    int   unk26C, unk270;       /* 0x26C 0 and -1, sub_A6880 */
    union {                     /* 0x274 */
        float matrix[16];       /* sub_209AC0 */
        struct { float pad274[4]; Vec3 unk284; }; /* 0x284 a direction, sub_1F90D0 */
    };
    int   unk2B4;               /* 0x2B4 two bits per view, 0x40000000 ... */
    float unk2B8[8];            /* 0x2B8 planes of the mirrors by number, sub_A14B0 (how many is a guess) */
    struct PropSetup *setup;    /* 0x2D8 level record it was made from (sub_6C740) */
    float pull;                 /* 0x2DC 0 to 1, how strongly a player pulls it without touching it: raised and held in these bounds by sub_3508B0, falls by itself; h/pull.c */
    int   unk2E0;
    unsigned int puller;        /* 0x2E4 id of who does, sub_3508B0 */
} Prop;
ASSERT_SIZE(Prop, 744);
ASSERT_OFFSET(Prop, id, 0x2C);
ASSERT_OFFSET(Prop, data, 0x7C);
ASSERT_OFFSET(Prop, modelNum, 0x94);
ASSERT_OFFSET(Prop, prevPos, 0xEC);
ASSERT_OFFSET(Prop, node, 0x12C);
ASSERT_OFFSET(Prop, unk134, 0x134);
ASSERT_OFFSET(Prop, unk248, 0x248);
ASSERT_OFFSET(Prop, unk284, 0x284);
ASSERT_OFFSET(Prop, player, 0x150);
ASSERT_OFFSET(Prop, think, 0x17C);
ASSERT_OFFSET(Prop, health, 0x1CC);
ASSERT_OFFSET(Prop, armour, 0x1D0);
ASSERT_OFFSET(Prop, emitters, 0x1FC);
ASSERT_OFFSET(Prop, sound228, 0x228);
ASSERT_OFFSET(Prop, setup, 0x2D8);
ASSERT_OFFSET(Prop, unk214, 0x214);
ASSERT_OFFSET(Prop, unk268, 0x268);

/* light of its own that a prop can have, 84 bytes; sub_8D930 works it out: three directions with a colour, and a plain colour. Its earlier name was PropTable */
typedef struct PropLight {
    Vec3  ambient;              /* 0x00 x < 0: not used, also for the next three */
    Vec3  colour[3];            /* 0x0C */
    float yaw[3];               /* 0x30 radians, direction of each */
    float pitch[3];             /* 0x3C */
    float strength[3];          /* 0x48 the direction is multiplied by it in sub_8D430 */
} PropLight;
ASSERT_SIZE(PropLight, 84);

/* how the camera looks at something, 192 bytes: arrays at dword_4DCB10, dword_733100 (with a key), unk_51AE50; a guess from
   sub_CB450, which takes one, and sub_C6100. Was Rec192 and MountPose. */
typedef struct CameraKey { Vec3 pos, dir; float fov; } CameraKey;      /* 28 bytes, a place of a moving camera: sub_C8540, sub_C86F0 */
typedef struct CameraPath { CameraKey *keys; int numKeys; int unk08[2]; int flags; } CameraPath;       /* unk08: unk28 and unk2C of the CameraSetup; flags 1: starts again */

typedef struct CameraDef {
    int   type;                 /* 0x00 13-15, 19, 28 are treated apart in sub_CB450 */
    int   flags;                /* 0x04 0x800 */
    Vec3  pos;                  /* 0x08 */
    char  pad14[0xC];
    Vec3  startPos;             /* 0x20 pos and rot as they are when a player begins to use a screen, sub_36E7F0 */
    char  pad2C[0xC];
    Vec3  rot;                  /* 0x38 */
    char  pad44[0xC];
    Vec3  startRot;             /* 0x50 */
    char  pad5C[0x4C];
    union { int unkA8; CameraPath *path; };     /* 0xA8 sub_673B0, sub_C8540 */
    int   unkAC;
    char  padB0[0xC];
    int   key;                  /* 0xBC four character id */
} CameraDef;
ASSERT_SIZE(CameraDef, 192);
ASSERT_OFFSET(CameraDef, key, 0xBC);

typedef void (*PropFn)(Prop *, void *);                     /* handler of a kind of prop: events 0 made, 1 and 2 updates, 3 freed; the argument depends on the event */

/* what handler 7 gets: who pushes the prop, and the way, sub_168500 */
typedef struct BodyPush { Prop *prop; float x, z; Vec3 *pos; } BodyPush;    /* pos: place of the contact, sub_B72E0 */

typedef struct PropNodes { int unk0[3]; int node[19]; } PropNodes;

typedef struct ChrHit {         /* linked from ChrHits.first */
    int   kind, index;          /* 0x00 */
    int   unk08;
    int  *info;                 /* 0x0C */
    Prop *prop;                 /* 0x10 */
    struct ChrHit *prev;        /* 0x14 */
    struct ChrHit *next;        /* 0x18 */
} ChrHit;
ASSERT_SIZE(ChrHit, 28);

typedef struct ChrHits {
    ChrHit hit[20];             /* 0x000 */
    ChrHit *first;              /* 0x230 */
    ChrHit *free;               /* 0x234 */
    int   count;                /* 0x238 at most 20 */
    float timer;                /* 0x23C */
} ChrHits;
ASSERT_SIZE(ChrHits, 576);

typedef struct Recoil {     /* a point that wanders from one random place to the next: at the end of a HeldGun, and four at 0x75F468 */
    Vec3  from, to;
    float part;                 /* 0x18 of the way */
} Recoil;

/* Weapon held by a character or built into a unit; 304 bytes (pool unk_732D1C, two in each Chr). Was Owner and Counts. */
typedef struct HeldGun {
    Vec3  muzzle;               /* 0x00 sub_1B7260: a guess. Three points as in a Gun */
    int   unk0C;
    Vec3  unk10;                /* 0x10 sub_F7070 throws from here towards the next */
    int   unk1C;
    Vec3  unk20;                /* 0x20 */
    int   unk2C;
    int   weapon;               /* 0x30 index into off_4F9BAC */
    int   mode;                 /* 0x34 copy of Gun.mode, sub_357320 */
    short ammo[44];             /* 0x38 rounds in the clip per ammo type */
    short unk90[44];            /* 0x90 per ammo type: most that a reload may add, sub_1B6EC0; kept at a checkpoint */
    Prop *prop;                 /* 0xE8 third-person gun */
    struct Chr *chr;            /* 0xEC who holds it */
    int   unkF0, unkF4;         /* 0xF0 frame numbers or counts of frames */
    int   unkF8;                /* 0xF8 */
    float soundTime;            /* 0xFC of the running sound, sub_1B6FF0 */
    int   sound;                /* 0x100 looping sound handle */
    float heat;                 /* 0x104 */
    float charge;               /* 0x108 */
    int   unk10C;               /* 0x10C shots fired, sub_1B66E0 */
    int   unk110;               /* 0x110 ticks, from WeaponDef.unk298: src/f/gun.c */
    Recoil recoil;              /* 0x114 sub_1B7A30 */
} HeldGun;
ASSERT_SIZE(HeldGun, 304);
ASSERT_OFFSET(HeldGun, prop, 0xE8);
ASSERT_OFFSET(HeldGun, charge, 0x108);

/* visual effect state (fades, burning, shields, cloaking) of a character, 500 bytes at 0xC68 of Chr */
typedef struct ChrFx {
    struct Chr *chr;
    unsigned int flags;     /* 004 */
    int   unk008[2];          /* 008: 1 while the jet of sub_11D570 blows; its kind */
    float unk010, unk014;     /* 010 seconds, and how many */
    struct Fx *fx18;        /* 018 */
    int   unk01C;
    int   fadeState;        /* 020: 0 in, 1 out, 2 fading out */
    float fadeTime;         /* 024 */
    float unk028;
    float fadeLength;       /* 02C */
    float unk030;
    float unk034, unk038, unk03C;   /* 034 seconds of the flicker, sub_11F7E0 */
    int   unk040;           /* 040 state, sub_11F670 */
    float unk044, unk048;   /* 044 seconds in and out */
    float unk04C, unk050;   /* 04C time and limit */
    int   unk054;
    int   unk058;
    float unk05C;
    struct Fx *fx60;        /* 060 */
    Prop *props[4];         /* 064 */
    int   unk074;
    float unk078;           /* 078 seconds */
    int   unk07C;
    float unk080;
    float unk084;
    int   glowMode;         /* 088 */
    int   glowMask;         /* 08C */
    float glowTime;         /* 090 */
    float glowLength;       /* 094 */
    float glow;             /* 098 */
    float unk09C;
    float unk0A0;
    float unk0A4;
    float unk0A8;
    float unk0AC;
    float unk0B0;
    float unk0B4;
    Prop *unk0B8;           /* 0B8 who set him on fire */
    struct Emitter *emitters[4];   /* 0BC */
    float unk0CC;
    int   unk0D0[9];        /* 0D0 six Emitter *, six bytes (parts) at 0E8 and float seconds at 0F0: sub_11EE50; or int part and float at 0D4: sub_11E920 */
    float unk0F4[5][6];     /* 0F4 sub_121BF0 */
    int   unk16C;
    int   unk170;           /* 170 direction */
    float unk174, unk178;
    int   unk17C;
    float unk180;
    float unk184;
    float unk188;
    float unk18C, unk190;
    float unk194;
    int   unk198;           /* 198 index of a character */
    float unk19C;
    PropLight light;        /* 1A0 the light of his prop while it runs over the body: sub_121BF0, sub_121F50 */
} ChrFx;
ASSERT_SIZE(ChrFx, 500);
ASSERT_OFFSET(ChrFx, emitters, 0xBC);

/* set of up to eight props with bodies and joints that stand for a character or another thing, 72 bytes; "ragdoll" is a guess */
typedef struct Ragdoll {
    int   unk00;
    int   type;                 /* 0x04 index into unk_53FA58 */
    Prop *parts[8];             /* 0x08 */
    int   joints[7];            /* 0x28 one less than parts */
    unsigned int propId;        /* 0x44 sub_351F60 */
} Ragdoll;
ASSERT_SIZE(Ragdoll, 72);

/* prop->chr of a character; 3744 bytes, array at dword_7356D8, active list dword_7A3580 */
typedef struct Chr {
    Prop *prop;                 /* 0x000 0 = free */
    Prop *target;               /* 0x004 */
    int   index;                /* 0x008 below g_numPlayers for players */
    int   unk00C;
    union {                     /* 0x010 */
        __int64 flags10;        /* used in story mode */
        struct { int unk010, unk014; };
    };
    __int64 flags18;            /* 0x018 the same in other modes */
    int   state;                /* 0x020 */
    int   flags24;              /* 0x024 */
    int   flags28;              /* 0x028 */
    int   flags2C;              /* 0x02C */
    Vec3  unk030;               /* 0x030 its position at some time, k/chrscript2B.c */
    float unk03C, unk040;       /* 0x03C speed along x and z, sub_168500 */
    int   unk044;               /* 0x044 1: sub_2836D0 animates it */
    short type48;               /* 0x048 */
    short unk04A;               /* 0x04A */
    Ragdoll *ragdoll;           /* 0x04C */
    char  nameText[30];         /* 0x050 */
    char  pad06E[2];
    int   name;                 /* 0x070 */
    int (*handler)();           /* 0x074 event handler, called with four arguments, the first its prop: sub_15C310 */
    float armour;               /* 0x078 taken off before the health, sub_BA230 */
    float maxArmour;            /* 0x07C the 100% of the armour bar, sub_12C830; kept at a checkpoint */
    Prop *unk080;               /* 0x080 */
    int   team;                 /* 0x084 */
    int   unk088;               /* 0x088 tick, c/damage.c */
    int   unk08C;               /* 0x08C 0 or 1, set with it */
    unsigned int unk090;        /* 0x090 id of a prop */
    int   unk094, unk098, unk09C; /* 0x094 */
    int   unk0A0;               /* 0x0A0 kept at a checkpoint */
    HeldGun gun[2];             /* 0x0A4, 0x1D4 */
    ChrHits hits;               /* 0x304 */
    float shield;               /* 0x544 0-1, sub_1BDD20; kept at a checkpoint */
    float shieldDelay;          /* 0x548 seconds until it recovers, sub_1BDE40 */
    char  unk54C[70];           /* 0x54C */
    char  unk592[70], unk5D8[70]; /* 0x592 by item like unk54C, sub_D7BC0 */
    short ammo[44];             /* 0x61E rounds not in a clip, per ammo type */
    char  pad676[2];
    int   node;                 /* 0x678 path node */
    struct PathNode *unk67C;    /* 0x67C sub_2B1A90 */
    int   nextNode;             /* 0x680 sub_1594E0 */
    int   unk684;               /* 0x684 path node */
    char  pad688[0x320];
    int   unk9A8, unk9AC;       /* 0x9A8 */
    float unk9B0;               /* 0x9B0 distance to the node, squared: sub_2B1240 */
    char  pad9B4[4];
    int   goal;                 /* 0x9B8 path node to go to, from ChrDef.unk50, 0 none */
    float unk9BC;               /* 0x9BC an angle for sub_161730 */
    struct PathNode *unk9C0;    /* 0x9C0 place to take cover, sub_2A1DA0 */
    struct PathNode *unk9C4;    /* 0x9C4 sub_27B8B0 */
    int   unk9C8;               /* 0x9C8 attempts to get back to a node, sub_27BEC0 */
    float unk9CC;               /* 0x9CC seconds in the state like stateTime, sub_2998E0 */
    int   nextState;            /* 0x9D0 */
    int   prevState;            /* 0x9D4 */
    float stateTime;            /* 0x9D8 seconds in state */
    union { int unk9DC; float unk9DCf; };       /* 0x9DC free for the scripts: seconds or an angle in src/k; tick at which it stood on a KeyedProp, sub_B8C60; a script step in j/patrol26.c */
    union { float unk9E0; int unk9E0i; };       /* 0x9E0 free for the scripts: seconds in sub_B8C60, a number in sub_2682A0 and sub_2A1F30 */
    char  pad9E4[4];
    float unk9E8;               /* 0x9E8 */
    int   setup;                /* 0x9EC index into LevelSetup.chrs */
    Vec3  aim;                  /* 0x9F0 point or direction it aims at (guess), sub_179130 */
    float unk9FC;               /* 0x9FC an angle */
    float aimed;                /* 0xA00 0 to 1, how long it has had its target in sight: sub_179130 */
    char  padA04[4];
    __int64 flagsA08;           /* 0xA08 to request at the next tick, 0x15EFDD */
    short kills[32];            /* 0xA10 by victim */
    short unkA50;               /* 0xA50 */
    short unkA52;               /* 0xA52 own deaths? */
    int   unkA54;               /* 0xA54 */
    int   colour;               /* 0xA58 */
    int   unkA5C;               /* 0xA5C */
    short score;                /* 0xA60 */
    char  padA62[2];
    int   unkA64;               /* 0xA64 */
    int   rank;                 /* 0xA68 */
    int   time;                 /* 0xA6C ticks, or -1000 */
    int   lives;                /* 0xA70 */
    Vec3  campPos;              /* 0xA74 how long it has stayed within 6 of one place: that place (sub_27C8C0; the names are guesses after the TS2 demo (A)) */
    float campTime;             /* 0xA80 seconds */
    int   campTick;             /* 0xA84 tick */
    float unkA88;               /* 0xA88 0-1, c/damage.c */
    Prop *unkA8C;               /* 0xA8C target at the last tick, sub_37B720 */
    float unkA90;               /* 0xA90 */
    float unkA94;               /* 0xA94 seconds */
    Prop *unkA98;               /* 0xA98 a key compared between characters of a team, sub_2756A0 */
    char  padA9C[4];
    union {                     /* 0xAA0 */
        int   step;             /* script step */
        float unkAA0;           /* unkB30 at which it shoots again, sub_2A1A90 */
        struct Flyer *flyer;    /* of a character that flies along a path, h/flyer.c */
    };
    char  padAA4[4];
    __int64 flagsAA8;           /* 0xAA8 */
    __int64 flagsAB0;           /* 0xAB0 */
    __int64 flagsAB8;           /* 0xAB8 */
    __int64 flagsAC0;           /* 0xAC0 handed on by sub_262720 */
    int   unkAC8;               /* 0xAC8 path node */
    struct PathNode *unkACC;    /* 0xACC whose heading it takes when it stands, 0 = unk67C: 0x273D79 */
    float unkAD0;               /* 0xAD0 copied from unkB14 */
    float unkAD4;               /* 0xAD4 > 0: takes no damage, c/damage.c */
    float unkAD8;               /* 0xAD8 seconds, 0x15EE3C */
    int   unkADC;               /* 0xADC */
    float unkAE0;               /* 0xAE0 an angle, sub_2603F0 */
    float unkAE4;               /* 0xAE4 */
    Prop *unkAE8;               /* 0xAE8 a prop it uses, sub_2603F0 */
    struct Projectile *unkAEC;  /* 0xAEC it flees from, 0x26C958 */
    Prop *unkAF0;               /* 0xAF0 */
    float unkAF4;               /* 0xAF4 */
    Vec3  shotPos;              /* 0xAF8 where its shots come from while its gun has no matrices, sub_1BE870 */
    int   unkB04;               /* 0xB04 */
    float size, fullSize;       /* 0xB08 now and as made: a guess, sub_58C70, sub_58D30 */
    char  padB10[4];
    float unkB14;               /* 0xB14 */
    float turnLimit;            /* 0xB18 a guess, sub_1594E0 */
    float unkB1C;               /* 0xB1C */
    float unkB20;               /* 0xB20 how deep it stands in one of the pools of 0x50D408, sub_225C70 */
    float unkB24;               /* 0xB24 step of turnSpeed */
    float turnSpeed;            /* 0xB28 a guess */
    float unkB2C;               /* 0xB2C follows a value for each state, sub_2998E0 */
    float unkB30;               /* 0xB30 */
    float unkB34;               /* 0xB34 */
    float unkB38;               /* 0xB38 seconds */
    float unkB3C;               /* 0xB3C seconds */
    float unkB40;               /* 0xB40 seconds until it may use a teleporter again, sub_C0540 */
    float unkB44, unkB48;       /* 0xB44 0 and the amount of the last hit, c/damage.c */
    float unkB4C;               /* 0xB4C seconds, sub_266620 */
    int   shots;                /* 0xB50 fired, sub_1B7680 */
    Vec3  hitDirection;         /* 0xB54 of the hit that killed it, sub_15DB20 */
    int   noiseTick;            /* 0xB60 it heard a noise (guess), sub_170690 */
    int   unkB64;               /* 0xB64 -1 with it */
    int   unkB68;               /* 0xB68 -999 at the start */
    short unkB6C, unkB6E;       /* 0xB6C */
    float unkB70;               /* 0xB70 */
    float unkB74, unkB78;       /* 0xB74 both 0.002 times 0xB04 at the start */
    Vec3  unkB7C;               /* 0xB7C added to the end of its shots, src/f/gun.c */
    Vec3  unkB88;               /* 0xB88 a point it aims at (guess), sub_2A14B0 */
    float unkB94;               /* 0xB94 -999 when the arms(?) begin to fade, sub_58A40 */
    float unkB98;               /* 0xB98 follows unkB88.y */
    int   unkB9C;               /* 0xB9C 1 at the same time */
    Vec3  progressPos;          /* 0xBA0 its place when it was last looked at whether it moves, sub_27EFB0 */
    int   unkBAC;               /* 0xBAC from the table at 0x4ECA7C, sub_1BF000 */
    int   unkBB0;               /* 0xBB0 shots since its firing animation began, sub_2B8F90 */
    Vec3  neckPos;              /* 0xBB4 sub_D19F0. Name: TS2 demo (A) */
    float neckHeight;           /* 0xBC0 neckPos.y; in story mode it follows slowly, sub_15B0D0 */
    Prop *hat;                  /* 0xBC4 something worn on the head that comes off (guess): Limb.part 5, sub_C2E70. Name: TS2 demo (A) */
    int   limbModels[6];        /* 0xBC8 by Limb.part, -1 none: sub_C3570 */
    int   unkBE0;               /* 0xBE0 path node of the last attempt */
    char  padBE4[4];
    int   limbsOff;             /* 0xBE8 one bit for each part that came off, 64 << part once it flies: sub_C30A0, sub_5A6B0 */
    int   unkBEC;               /* 0xBEC mask of alarms, for sub_160E80 and sub_160EC0 */
    struct ChrDef *def;         /* 0xBF0 */
    struct ChrGroup *group;     /* 0xBF4 of the characters that one ChrDef makes */
    int   moveStopped;          /* 0xBF8 it was stopped, sub_C4560, sub_C53F0 */
    float floorHeight;          /* 0xBFC sub_C53F0. Name: TS2 demo (A) */
    struct Wall *unkC00;        /* 0xC00 what it stands on (rooms.h): sub_D9230 reads its points, sub_15C840 the flags at 0x08 */
    Prop *unkC04;               /* 0xC04 the prop he stands on: sub_C3B10 finds it, sub_D4DB0 moves him with it */
    unsigned int unkC08;        /* 0xC08 id of a prop, sub_15BE70 */
    unsigned char unkC0C;       /* 0xC0C */
    char  unkC0D;               /* 0xC0D for sub_BA700, sub_BA7D0; PlayerResult.unk66 */
    char  padC0E[2];
    int   unkC10;               /* 0xC10 */
    Prop *unkC14;               /* 0xC14 */
    Prop *unkC18;               /* 0xC18 */
    int   moveHitChr, lastChrHit;   /* 0xC1C ran into a character, and which: sub_C4560, sub_C53F0. Names: TS2 demo (A) */
    float unkC24[16];           /* 0xC24 a matrix, its position at 0xC54 */
    int   scriptAnim;           /* 0xC64 animation */
    ChrFx fx;                   /* 0xC68 */
    int   unkE5C;               /* 0xE5C */
    Vec3  unkE60;               /* 0xE60 where the hand was at the last tick, sub_160F80 */
    char  padE6C[0xC];
    unsigned int unkE78[3];     /* 0xE78 ids of props, sub_161FD0 */
    char  padE84[4];
    struct Projectile *unkE88;  /* 0xE88 the projectile it steers, sub_1B7680 */
    int   unkE8C;               /* 0xE8C handle of a running sound, sub_213730 */
    struct LipSync *lipSync;    /* 0xE90 */
    struct ChrSound *sound;     /* 0xE94 */
    float unkE98;               /* 0xE98 for the sounds in water(?), sub_D8C80 */
    int   unkE9C;
} Chr;
ASSERT_SIZE(Chr, 3744);
ASSERT_OFFSET(Chr, flags28, 0x28);
ASSERT_OFFSET(Chr, unk094, 0x94);
ASSERT_OFFSET(Chr, hits, 0x304);
ASSERT_OFFSET(Chr, ammo, 0x61E);
ASSERT_OFFSET(Chr, nextNode, 0x680);
ASSERT_OFFSET(Chr, turnSpeed, 0xB28);
ASSERT_OFFSET(Chr, unkC08, 0xC08);
ASSERT_OFFSET(Chr, neckPos, 0xBB4);
ASSERT_OFFSET(Chr, node, 0x678);
ASSERT_OFFSET(Chr, setup, 0x9EC);
ASSERT_OFFSET(Chr, armour, 0x78);
ASSERT_OFFSET(Chr, kills, 0xA10);
ASSERT_OFFSET(Chr, lives, 0xA70);
ASSERT_OFFSET(Chr, flagsAB8, 0xAB8);
ASSERT_OFFSET(Chr, unkB30, 0xB30);
ASSERT_OFFSET(Chr, def, 0xBF0);
ASSERT_OFFSET(Chr, fx, 0xC68);
ASSERT_OFFSET(Chr, unkE78, 0xE78);
ASSERT_OFFSET(Chr, sound, 0xE94);
ASSERT_OFFSET(Chr, stateTime, 0x9D8);
ASSERT_OFFSET(Chr, unkA90, 0xA90);
ASSERT_OFFSET(Chr, unkAF0, 0xAF0);
ASSERT_OFFSET(Chr, unkB48, 0xB48);
ASSERT_OFFSET(Chr, unkBAC, 0xBAC);
ASSERT_OFFSET(Chr, unkE88, 0xE88);
ASSERT_OFFSET(Chr, unkBEC, 0xBEC);
ASSERT_OFFSET(Chr, scriptAnim, 0xC64);

/* the characters that one ChrDef of the level makes, 24 bytes; sub_164010 */
typedef struct ChrGroup {
    int   made;
    int   alive;
    int   unk08;                /* 0x08 so many are gone: sub_15BE70 */
    float delay;                /* 0x0C seconds until the next one */
    int   state;                /* 0x10 2: waits until its node is out of sight (guess) */
    int   unk14;
} ChrGroup;

/* what a character was made from, and an objective; 152 bytes, lists in LevelSetup.bots and objectives. Was ChrLink, Rec and ObjectiveDef. */
typedef struct ChrDef {
    union { __int64 unk00; struct { int flagsLow, flagsHigh; }; };   /* 0x00 flags: 0x20000 low cover, 0x40000 high cover, 0x800000 take the nearest node: sub_2A29B0 */
    int   team;                 /* 0x08 a team, or a four character id: sub_163730 is asked for 'PTCZ' */
    int   unk0C;
    int   node;                 /* 0x10 path node, sub_160B80 */
    short unk14;                /* 0x14 something it wears, -1 none: sub_C1950 */
    unsigned short unk16;       /* 0x16 index for sub_6BC50 */
    short unk18;                /* 0x18 index for sub_6BD30, -1 none: sub_2B9990 */
    short unk1A;                /* 0x1A row for sub_6B6E0 */
    short unk1C[3][2];          /* 0x1C rounds of its gun by difficulty, -1 the usual ones: sub_C2090; the number of difficulties is a guess */
    int   type;                 /* 0x28 compared with target, sub_163BD0 */
    int   unk2C;                /* 0x2C second argument of sub_6C890 */
    int   unk30;                /* 0x30 kind for sub_25F370 */
    int   unk34;                /* 0x34 a team, sub_25F520 */
    union {
        int unk38;              /* 0x38 id for sub_25FA10 */
        int arg[4];             /* 0x38 of an objective, src/e/objective.c */
    };
    short anim48;               /* 0x48 animations */
    short anim4A;               /* 0x4A a second idle animation, -1 none */
    short anim4C;               /* 0x4C -1 = none */
    unsigned short unk4E;       /* 0x4E index of a health value, sub_B9A30 */
    union { int unk50, cancel; };       /* 0x50 id of a path node to go to, 0 = none; an objective is given up there */
    int   flags;                /* 0x54 0x8000: delay is copied to the state, sub_1620C0 */
    int   flags58;              /* 0x58 */
    int   maxAlive;             /* 0x5C at most so many alive */
    int   maxMade;              /* 0x60 so many in all */
    union { float delay; int unk64; };  /* 0x64 seconds between them */
    int   patrolRoute;          /* 0x68 index into LevelSetup.patrolRoutes, -2: go to node */
    union { void *unk6C; void (*handler)(int); };       /* 0x6C compared with sub_163830; a number in the file */
    int   alarms;               /* 0x70 one bit per Alarm */
    int   target;               /* 0x74 a type or team to attack, -1 none */
    Prop *(*findTarget)(Prop *prop);    /* 0x78 chooses the target, sub_26B7A0 */
    void *unk7C;                /* 0x7C the same kind of table entry as findTarget, sub_69200 */
    int   unk80;                /* 0x80 below 0 = 0, third argument of sub_352200 */
    float unk84;                /* 0x84 progress of the dying animation at which the ragdoll takes over */
    int   unk88;                /* 0x88 for sub_A7070, -1 none */
    int   sound;                /* 0x8C when it appears, -1 none */
    float soundDelay;           /* 0x90 seconds until then */
    short anim94;               /* 0x94 -1 = none */
    signed char unk96;          /* 0x96 last argument of sub_15DF20 */
    char  pad97;
} ChrDef;
ASSERT_SIZE(ChrDef, 152);
ASSERT_OFFSET(ChrDef, type, 0x28);
ASSERT_OFFSET(ChrDef, target, 0x74);
ASSERT_OFFSET(ChrDef, patrolRoute, 0x68);
ASSERT_OFFSET(ChrDef, anim94, 0x94);

/* kind of character, 48 bytes, by Chr.type48; 177 at 0x53A3C8, up to the next table. The code uses each field through its own
   address, so the start was taken for 0x53A3C0, 0x53A3CC or 0x53A3D0 before; name and sounds of entry 0 are at 0x53A3C8 */
typedef struct ChrType {
    short name;                 /* 0x00 text, sub_2BE300 */
    short unk02;
    void *sounds;               /* 0x04 lists of sound numbers, sub_D7780; 0 for type 36, which has two */
    int   model;                /* 0x08 */
    int   model2;               /* 0x0C preloaded with it unless -1, sub_D7780 */
    unsigned short model3;      /* 0x10 for sub_A6EC0 in sub_1B5BB0 */
    unsigned char unk12, unk13;
    int   unk14;                /* 0x14 sub_1B5630, sub_350DC0 */
    int   unk18;
    float unk1C;                /* 0x1C a height. How much higher a path node may be to count as reached, sub_160C60 */
    float unk20;
    float unk24;                /* 0x24 the same across, squared */
    float unk28;                /* 0x28 */
    int   unk2C;
} ChrType;

ASSERT_SIZE(ChrType, 48);
ASSERT_OFFSET(ChrType, model, 0x08);
ASSERT_OFFSET(ChrType, unk24, 0x24);
/* what an animation is heard with: a sound (or, below -1, something else) at a frame */
typedef struct AnimCue { int sound; float frame; } AnimCue;
typedef struct ChrSound { AnimCue *cues; int count; int unk08; int handle; } ChrSound;         /* cues: the next one, sub_DC110 */

/* a team, 20 bytes, 16 at 0x4D1E38; teams are numbered from 1, so team t is entry t - 1 */
typedef struct TeamDef {
    int   name;                 /* 0x00 text */
    unsigned int colour;        /* 0x04 copied to Chr.colour */
    int   unk08;                /* 0x08 232, or -1 from the fifth team on */
    int   unk0C, unk10;
} TeamDef;
ASSERT_SIZE(TeamDef, 20);

/* part of the records sub_BE860 finds, for one inside every AmmoDef at 0x8C; the size is unknown and the name a guess */
typedef struct Callback {
    int   unk00;
    int   arg;                  /* 0x04 a model, unless fn gives another one: sub_DB2C0 */
    char  pad08[0x40];
    int (*fn)(int arg);         /* 0x48 */
} Callback;

/* one for each pair of characters, 12 bytes, at dword_74C368; pair (a, b) with a > b is number a * (a - 1) / 2 + b */
typedef struct Relation {
    char  hostile;              /* 0x00 */
    int   checked;              /* 0x04 tick */
    int   changed;              /* 0x08 tick */
} Relation;
ASSERT_SIZE(Relation, 12);

/* The 25 kinds of units with flag 0x40 (seats and mounted weapons), 180 bytes each at 0x4D98B8.
   Another layout than UnitDef (0x519758), which belongs to the other units. */
typedef struct TypePart {
    int   weight;               /* 0x00 parts with the same number >= 0 share one value, sub_B6430 */
    int   part;                 /* 0x04 for sub_B3CF0 */
    int   unk08;
} TypePart;

typedef struct TypeDef {
    int   weapon;               /* 0x00 unless its UnitSetup names one, sub_B74C0 */
    float unk04;                /* 0x04 sub_B4680 */
    float unk08;                /* 0x08 how fast Unit+0x198 falls, per tick */
    float unk0C;                /* 0x0C state 13 brings Unit+0x194 to this value, state 14 to 0 */
    float unk10;                /* 0x10 how fast, per second */
    int   unk14;
    int   unk18;                /* 0x18 attachment point (part << 16 | point), sub_B4470 */
    int   unk1C;
    int   unk20;                /* 0x20 part, < 0 none: sub_B3CF0 */
    int   unk24[3];
    int   unk30;                /* 0x30 attachment point, sub_243700 */
    float unk34;                /* 0x34 distance, -FLT_MAX none */
    int   unk38;                /* 0x38 animation of the character that takes it, < 0 none: sub_B4B60 */
    int   unk3C[4];
    int   numParts;             /* 0x4C */
    TypePart parts[6];          /* 0x50 the number of entries is a guess */
    float unk98;                /* 0x98 sub_B4680 */
    float unk9C;                /* 0x9C how fast HeldGun.charge falls, per second */
    float unkA0;                /* 0xA0 sub_B4680 */
    int   turningPart;          /* 0xA4 part that turns with Unit+0x1C8, < 0 none */
    float turns;                /* 0xA8 turns per second */
    int   unkAC;
    int (*fn)(struct Prop *p, int part, int point, Vec3 *out); /* 0xB0 sub_B3CF0 */
} TypeDef;
ASSERT_SIZE(TypeDef, 180);

/* Turret or other weapon-like prop; 476 bytes, 32 at dword_732D3C. Was Capture (h) and Chr (j/kind1b*.c). */
typedef struct Unit {
    Prop *prop;                 /* 0x000 */
    int   unk04;
    int   flags;                /* 0x008 */
    int   type;                 /* 0x00C index into UnitDef, 0-29 */
    int   state;                /* 0x010 */
    int   unk14;                /* 0x014 UnitSetup.unk54 */
    int   team;                 /* 0x018 */
    float unk1C;                /* 0x01C an angle that turns towards unk7C, sub_1E17A0 */
    float unk20;                /* 0x020 unk1C that state 4 goes back to, sub_245CE0 */
    float unk24;                /* 0x024 an angle, sub_1E1740 */
    float unk28;                /* 0x028 the same of unk24 */
    float unk2C;                /* 0x02C a third angle, sub_B6430 */
    float unk30;                /* 0x030 the same of unk2C */
    float unk34, unk38;         /* 0x034 limits of unk1C */
    float unk3C, unk40;         /* 0x03C limits of unk24 */
    float unk44;                /* 0x044 lower limit of unk2C */
    float unk48;                /* 0x048 an angle like unk24, sub_264770 */
    float unk4C, unk50, unk54;  /* 0x04C added to unk1C, unk24 and unk2C each tick */
    float unk58;
    float unk5C;                /* 0x05C how easily a push turns it, sub_B72E0 */
    float unk60;                /* 0x60 0x246000 */
    float reach;                /* 0x064 it shoots at nothing farther away, 0 = no limit: sub_179130 */
    Prop *holder;               /* 0x068 */
    HeldGun *gun;               /* 0x06C from the pool unk_732D1C */
    int   barrel;               /* 0x070 index in UnitDef.barrels, sub_2435F0 */
    float unk74, unk78;         /* 0x074 the angles of the player who gets in */
    float unk7C;                /* 0x07C */
    float unk80;                /* 0x080 an angle, target of unk24 */
    float unk84;                /* 0x084 copies as made, with the two before: unk2C, */
    float unk88, unk8C, unk90;  /* 0x088 unk58, unk5C, unk60, */
    float unk94, unk98, unk9C;  /* 0x094 unk34, unk3C, unk44, */
    float unkA0, unkA4, unkA8;  /* 0x0A0 unk38, unk40, unk48: sub_244720 */
    float unkAC;                /* 0x0AC seconds since somebody took it, sub_242F60 */
    int   room;                 /* 0x0B0 sub_2B18E0 */
    int   unkB4;
    float unkB8;                /* 0x0B8 sub_B6430 */
    int   unkBC;                /* 0x0BC index of dword_78B2E0, -1 none */
    float unkC0;                /* 0x0C0 */
    float nearest;              /* 0x0C4 nor at anything nearer, sub_179130 */
    float unkC8;                /* 0x0C8 half the angle that it sees, sub_349970 */
    float unkCC;                /* 0x0CC the same for the pitch */
    int   unkD0;                /* 0x0D0 ticks the target has been seen */
    struct Projectile *unkD4;   /* 0x0D4 the projectile it steers, sub_1B7680 */
    Prop *unkD8;                /* 0x0D8 compared with the holder's prop in sub_B7830, its health read in sub_B86A0 */
    float unkDC;                /* 0x0DC */
    char  pad0E0[4];
    int   rounds[44];           /* 0x0E4 by ammo type */
    float unk194;               /* 0x194 */
    float unk198[6];            /* 0x198 one per part of the definition(?) */
    float unk1B0;               /* 0x1B0 rumble(?) */
    Prop *(*unk1B4)(Prop *);    /* 0x1B4 finds a target */
    float low, high;            /* 0x1B8 of its floor, for the radar; the same = by its height: sub_349970 */
    int   nodeId;               /* 0x1C0 id of a path node, -1 none: sub_2B0320 */
    float unk1C4;               /* 0x1C4 */
    float unk1C8;               /* 0x1C8 turns, 0-1 */
    float unk1CC, unk1D0, unk1D4;       /* 0x1CC counters of rounds(?) */
    struct UnitSetup *setup;    /* 0x1D8 */
} Unit;
ASSERT_SIZE(Unit, 476);
ASSERT_OFFSET(Unit, gun, 0x6C);
ASSERT_OFFSET(Unit, unk80, 0x80);
ASSERT_OFFSET(Unit, unkD8, 0xD8);
ASSERT_OFFSET(Unit, unk1C4, 0x1C4);

/* 180 bytes, 30 at 0x519758 */
typedef struct UnitDef {
    int   weapon;               /* 0x00 */
    int   unk04;
    float unk08;                /* 0x08 how fast Unit.unk198 falls */
    float unk0C;                /* 0x0C lowest unk1C when broken */
    int   unk10;
    int   shownParts;           /* 0x14 */
    int   unk18;                /* 0x18 attachment point, -1 none */
    int   unk1C;                /* 0x1C an attachment point (part << 16 | point), the muzzle(?): sub_242CE0 */
    int   unk20, unk24;         /* 0x20 part numbers */
    int   unk28;                /* 0x28 an attachment point, sub_2445C0 */
    float fov;                  /* 0x2C field of view, <= 0: the player's own, sub_B76B0 */
    int   numBarrels;           /* 0x30 */
    struct { int part, point, end; } barrels[5];    /* 0x34 a part and two attachment points; the number is what fits. sub_243510, sub_2435F0 */
    char  pad70[0xC];
    int   unk7C, unk80, unk84, unk88, unk8C;    /* 0x7C bit masks of parts, sub_243370 */
    int   unk90;                /* 0x90 bit mask of parts */
    float health[3];            /* 0x94 by difficulty */
    float unkA0;
    float burst, pause;         /* 0xA4 time of a burst, pause: sub_246000 */
    int   shots;                /* 0xAC in a burst */
    void (*onBreak)(Prop *);    /* 0xB0 */
} UnitDef;
ASSERT_SIZE(UnitDef, 180);
ASSERT_OFFSET(UnitDef, unk90, 0x90);

/* Pick-up; 216 bytes, 120 at g_pickups (0x732E60) and 30 dropped ones at 0x7B0D20. */
typedef struct Pickup {
    Prop *prop;                 /* 0x00 0 = free */
    Prop *holder;               /* 0x04 the character that has it, sub_65590 */
    int   unk08;
    int   kind;                 /* 0x0C 1, 8, 16, 32, 64, 128, 512, 1024, 2048 */
    int   unk10;
    int   type;                 /* 0x14 weapon of a gun */
    struct PickupRule *rule;    /* 0x18 one of dword_4DB9A8, sub_C1360 */
    int   team;                 /* 0x1C */
    Vec3  home, homeRot;        /* 0x20 place and angles it goes back to, sub_BFFE0 */
    int   node;                 /* 0x38 path node */
    int   unk3C;                /* 0x3C path node or its id */
    int   unk40, unk44, unk48, unk4C; /* 0x40 sent by sub_35D010 as byte, short, byte, short */
    short taken[32];            /* 0x50 per player: ticks, sub_C1850 */
    Vec3  target;               /* 0x90 place it is thrown to, sub_BFDF0 */
    int   unk9C;                /* 0x9C sent as a short; a path node */
    int   flags;                /* 0xA0 a state: 2 on its way */
    int   thrower;              /* 0xA4 index of the character that threw it */
    int   flightTime;           /* 0xA8 ticks until it is there */
    Vec3  spin;                 /* 0xAC turning per tick */
    float bob;                  /* 0xB8 phase of moving up and down, 0-1 */
    struct Projectile *mine;    /* 0xBC */
    int   unkC0;                /* 0xC0 3 when made, works from 2 on */
    int   unkC4;
    struct Fx *fx;              /* 0xC8 */
    float unkCC, unkD0;         /* 0xCC seconds until another one, seconds: sub_C1950 */
    Prop *unkD4;                /* 0xD4 */
} Pickup;
ASSERT_SIZE(Pickup, 216);
ASSERT_OFFSET(Pickup, node, 0x38);
ASSERT_OFFSET(Pickup, flags, 0xA0);

/* how a pick-up behaves, 36 bytes, two at dword_4DB9A8 */
typedef struct PickupRule {
    int   flags;                /* 0x00 1, 4 its door must be open, 0x10 not for players, 0x20, 0x40 */
    float reach;                /* 0x04 squared, sub_C15B0 */
    float above, below;         /* 0x08 a guess */
    float seconds;              /* 0x10 until it comes back, 0 never */
    int   unk14[3];
    int   door;                 /* 0x20 key */
} PickupRule;
ASSERT_SIZE(PickupRule, 36);

/* A vehicle that a player can take over (the name is wrong), src/j/turret3.c; 92 bytes, array at dword_78B720 */
typedef struct MountedGun {
    int   unk00;
    int   state;                /* 0x04 0 = free */
    int   prevState;            /* 0x08 */
    Prop *prop;                 /* 0x0C */
    Prop *owner;                /* 0x10 the player's prop */
    float speed;                /* 0x14 */
    float unk18;                /* 0x18 tilt */
    float unk1C;
    int   jumping;              /* 0x20 */
    int   flags;                /* 0x24 */
    int   slot;                 /* 0x28 */
    char  pad2C[4];
    float fallen;               /* 0x30 seconds on its side */
    float fade;                 /* 0x34 */
    int   airTime;              /* 0x38 ticks */
    float height, distance;     /* 0x3C of the jump */
    Vec3  start;                /* 0x44 of the jump */
    int   message;              /* 0x50 */
    float volume;               /* 0x54 */
    int   lastTick;             /* 0x58 of the last update */
} MountedGun;
ASSERT_SIZE(MountedGun, 92);

/* a door, 152 bytes, 65 at dword_732A04, dword_732A08 in use; prop->data of kind 4. Was Rec152 and ChrData. */
typedef struct Door {
    unsigned int propId;        /* 0x00 */
    int   key;                  /* 0x04 four character id */
    int   type;                 /* 0x08 how it moves, 0-18, sub_B1650 */
    int   flags;                /* 0x0C 1 starts open, 2 locked, 0x400 opens by itself, 0x1000000 destroyed, 0x40000000 asked to move */
    int   state;                /* 0x10 0 closed, 1 opening, 2 open, 3 closing; sent over the network as a byte */
    struct DoorSetup *setup;    /* 0x14 */
    float heading;              /* 0x18 degrees, direction of type 4 */
    float holdTime;             /* 0x1C seconds it stays open */
    int   openTime;             /* 0x20 ticks it has been open */
    float open;                 /* 0x24 0 to 1 */
    float swing;                /* 0x28 added to open */
    float travel;               /* 0x2C distance or degrees */
    float maxSpeed;             /* 0x30 */
    float minSpeed;             /* 0x34 */
    float speed;                /* 0x38 */
    float accel;                /* 0x3C */
    float decel;                /* 0x40 */
    int   link;                 /* 0x44 index of a PathLink, -1 none */
    int   node;                 /* 0x48 path node */
    float range;                /* 0x4C at which it opens by itself; its sign is used in sub_B0A30 */
    unsigned int openerId;      /* 0x50 player who asked last, sub_B13C0: nobody else is stored */
    int   unk54;                /* 0x54 */
    int   portal;               /* 0x58 for sub_879A0, sub_879C0, sub_879E0; -1 none */
    float unk5C;                /* 0x5C */
    int   openSound, openSound2, closeSound, closeSound2;       /* 0x60 */
    float soundRange;           /* 0x70 */
    float target;               /* 0x74 value of open it moves to */
    int   item;                 /* 0x78 key it needs, > 0 */
    int   anim;                 /* 0x7C */
    char  pad80[4];
    int   sound;                /* 0x84 running sound, -1 none */
    int   unk88;                /* 0x88 */
    float (*getSpeed)(struct Prop *prop, float open, float maxSpeed);       /* 0x8C */
    int   movedTime;            /* 0x90 the tick when a request was carried out in it, otherwise 0: sub_B26C0 */
    int   refusedTime;          /* 0x94 tick */
} Door;
ASSERT_SIZE(Door, 152);
ASSERT_OFFSET(Door, sound, 0x84);

/* what a door is made from, 108 bytes (sub_B05E0, sub_B23C0) */
typedef struct DoorSetup {
    int   key;                  /* 0x00 */
    int   unk04;
    int   model;                /* 0x08 */
    int   type;                 /* 0x0C */
    int   unk10;
    int   node;                 /* 0x14 path node number, -5: no link */
    float travel;               /* 0x18 */
    int   portal;               /* 0x1C */
    int   flags;                /* 0x20 */
    float speed;                /* 0x24 */
    float holdTime;             /* 0x28 */
    int   openSound, openSound2, closeSound, closeSound2;       /* 0x2C */
    float soundRange;           /* 0x3C */
    float range;                /* 0x40 */
    int   unk44;                /* 0x44 */
    Vec3  pos;                  /* 0x48 */
    float heading;              /* 0x54 */
    float accel, decel;         /* 0x58 */
    float minSpeed;             /* 0x60 */
    short anim, item;           /* 0x64 */
    int   unk68;
} DoorSetup;
ASSERT_SIZE(DoorSetup, 108);
ASSERT_OFFSET(DoorSetup, heading, 0x54);

/* node of the list dword_7A20C0, which also numbers props in packets; the real size is unknown */
typedef struct PlacedProp {
    struct PlacedProp *next;    /* 0x00 */
    char  pad04[0x44];
    int   body;                 /* 0x48 handle for sub_1679D0 */
    Prop *prop;                 /* 0x4C */
    char  pad50[0x20];
    struct { unsigned int prop; char pad04[48]; } parts[4];     /* 0x70 ids of props */
} PlacedProp;
ASSERT_OFFSET(PlacedProp, prop, 0x4C);

/* lift, train or other prop that moves along a line and takes path nodes with it, 780 bytes, 10 at 0x7B2E40 (g_rec780). Was Rec780 and TimerData (c/prop.c).
   The names are guesses. */
typedef struct LiftNode { int node; Vec3 pos; } LiftNode;       /* 16 bytes: a path node and its place relative to the lift, or at the start */
typedef struct Lift {
    int   key;                  /* 0x000 four character id */
    int   flags;                /* 0x004 1 full speed at once, 4 shows other parts near the end, 0x10 waits for doors, 0x20 waiting, 0x80 shakes who stands on it */
    int   state;                /* 0x008 0 at endPos, 1 moving from startPos to endPos, 2 back from endPos to startPos, 3 at startPos: sub_AFF10, sub_AF670 */
    float dist;                 /* 0x00C */
    float prevDist;             /* 0x010 */
    float speed;                /* 0x014 */
    float length;               /* 0x018 */
    Vec3  dir;                  /* 0x01C */
    float maxSpeed;             /* 0x028 */
    float accel;                /* 0x02C */
    Vec3  endPos;               /* 0x030 where state 2 starts */
    Vec3  startPos;             /* 0x03C */
    int   unk048, unk04C, unk050, unk054, unk058, unk05C; /* 0x048 values for ObjInst.shownParts: of the lift, then of the other prop */
    int   other;                /* 0x060 key of a KeyedProp that moves with it, -1 none */
    Vec3  otherPos;             /* 0x064 */
    int   repeats;              /* 0x070 */
    int   started;              /* 0x074 */
    int   ids[2][4];            /* 0x078 names of props to show and hide; [n][0] also a door */
    int   parts[4];             /* 0x098 */
    float unk0A8;               /* 0x0A8 seconds */
    float time;                 /* 0x0AC */
    int   nodeList;             /* 0x0B0 */
    LiftNode nodes[36];         /* 0x0B4 */
    int   numNodes;             /* 0x2F4 */
    int   unk2F8;               /* 0x2F8 its nodes were moved */
    int   sound, sound2;        /* 0x2FC */
    void (*callback)(struct Prop *prop, struct Lift *lift);     /* 0x304 */
    int   unk308;               /* 0x308 */
} Lift;
ASSERT_SIZE(Lift, 780);

/* button masks of a controller layout, filled by sub_2588B0 from the number in PlayerSettings; 88 bytes */
typedef struct ControlMap {
    int   button[22];           /* tested against the pad: [5] in sub_D2330, [3] in sub_211000. 14-17 are copied to 18-21
                                   and reordered by sub_258870 */
} ControlMap;
ASSERT_SIZE(ControlMap, 88);

/* controller settings of a profile, 124 bytes; at offset 4 of a PlayerSlot, and sent whole over the network */
typedef struct PlayerSettings {
    unsigned short layout;      /* 0x00 for sub_2588B0 */
    union {
        unsigned char flags;    /* 0x02 */
        short unk02;            /* the same as a whole */
    };
    ControlMap custom;          /* 0x04 the player's own layout, sub_2E7AD0 */
    union {
        int unk5C[3];           /* old name of the three, in src/l/setupMenu.c */
        struct { int team, character, variant; };   /* 0x5C for multiplayer */
    };
    int   unk68;                /* 0x68 */
    union {
        int unk6C[2];           /* old name, in src/l/setupMenu.c */
        struct { int handicap, unk70; };    /* 0x6C line of a list of seven (guess) */
    };
    int   unk74;                /* 0x74 */
    float unk78;                /* 0x78 0-1 */
} PlayerSettings;
ASSERT_SIZE(PlayerSettings, 124);

/* state of a gun in a player's hands, 984 bytes: three in Player, [0] and [1] beside Chr.gun[0] and [1] (sub_357320, sub_1B6600) */
typedef struct Gun {
    Vec3  unk00;                /* 0x00 attachment points of the first-person gun, sub_1C0110 */
    int   unk0C;
    Vec3  unk10;                /* 0x10 WeaponDef.unk1EC */
    int   unk1C;
    Vec3  unk20;                /* 0x20 WeaponDef.unk1F0 */
    int   unk2C;
    int   weapon;               /* 0x30 */
    int   flags;                /* 0x34 4, 8: sub_1B6310, sub_1B62D0 */
    int   mode;                 /* 0x38 firing mode or part state */
    int   hand;                 /* 0x3C which of Player.gun it is, 0 to 2 (2 is no hand): set once, sub_1B7AA0 */
    int   unk40;                /* 0x40 */
    int   state;                /* 0x44 */
    float stateTime;            /* 0x48 */
    char  pad4C[4];
    float unk50;                /* 0x50 */
    Prop *model;                /* 0x54 first-person gun */
    Prop *unk58;                /* 0x58 freed with model, sub_1B7AF0 */
    int   fireMode;             /* 0x5C index into WeaponDef.mode */
    int   unk60;                /* 0x60 sub_1B7680 */
    int   charging;             /* 0x64 */
    int   unk68;                /* 0x68 */
    float unk6C;                /* 0x6C */
    char  pad70[4];
    float unk74, unk78, unk7C;  /* 0x74 */
    float unk80;                /* 0x80 */
    float unk84, unk88, unk8C;  /* 0x84 */
    float unk90, unk94, unk98;  /* 0x90 */
    float unk9C, unkA0;         /* 0x9C */
    int   unkA4;                /* 0xA4 */
    int   unkA8;
    int   unkAC;
    int   unkB0, unkB4, unkB8;  /* 0xB0 */
    float unkBC;                /* 0xBC */
    int   shotsHeld;            /* 0xC0 */
    float shake;                /* 0xC4 */
    int   unkC8;                /* 0xC8 -1 = none */
    char  padCC[0xC];
    float unkD8;                /* 0xD8 */
    union {                     /* 0xDC each weapon uses this part its own way */
        float spin;
        int   started;          /* only 0 and 1, in the weapon of sounds 3220 and 3251 */
    };
    float spinTarget;           /* 0xE0 */
    char  padE4[4];
    int   anim;                 /* 0xE8 animation step being played */
    float animTime;             /* 0xEC */
    float unkF0;                /* 0xF0 */
    float unkF4;                /* 0xF4 sub_1B9DC0 */
    int   nextAnim;             /* 0xF8 */
    char  padFC[0x2D0];
    HeldGun *owner;             /* 0x3CC */
    float unk3D0;               /* 0x3D0 */
    int   unk3D4;
} Gun;
ASSERT_OFFSET(Gun, model, 0x54);
ASSERT_OFFSET(Gun, animTime, 0xEC);
ASSERT_OFFSET(Gun, nextAnim, 0xF8);
ASSERT_OFFSET(Gun, unk3D0, 0x3D0);
ASSERT_SIZE(Gun, 984);

/* a point of the path that the player follows into a level (guess) */
typedef struct EntryView { float time; Vec3 pos, dir; int state; int room; } EntryView;        /* 36 bytes */

typedef struct AimPoint { Vec3 screen; float width, height; int kind; Vec3 pos; } AimPoint;     /* 36 bytes, a mark on something he aims at, sub_CF5A0; kind 0-3 */
/* how well he aims at a character or prop, sub_CF510 */
typedef struct AimMark {
    int   flags;                /* 0x00 1: for the marks on the screen, 2: may be the target (guess) */
    int   unk04;
    float score;                /* 0x08 cosine of the angle between his view and the way there */
    float distance;             /* 0x0C */
} AimMark;

/* something near the point he aims at (guess), 204 bytes */
typedef struct AimTarget {
    Prop *prop;                 /* 0x00 */
    float score;                /* 0x04 -1: it is no longer among the best */
    float shown;                /* 0x08 0 to 1, how far the mark has come in (guess) */
    int   unk0C;                /* 0x0C it counts, sub_CFEC0 */
    float held;                 /* 0x10 0 to 1, how long it counts already (guess) */
    int   count;                /* 0x14 of item */
    AimPoint item[5];           /* 0x18 */
} AimTarget;
ASSERT_SIZE(AimTarget, 204);

/* 5508 bytes, array at dword_7B0C48 with dword_790950 entries; current one dword_7B0C7C */
typedef struct Player {
    int   num;                  /* 0x000 */
    int   controller;           /* 0x004 local index 0-3, -1: none; see sub_D0CE0 */
    struct PlayerView *view;    /* 0x008 */
    unsigned int flags;         /* 0x00C */
    char  pad010[4];
    Prop *prop;                 /* 0x014 */
    ControlMap controls;        /* 0x018 */
    float unk070;               /* 0x070 */
    float unk074;               /* 0x074 16 at the start, like 0x07C: sub_D2FD0 */
    float unk078, unk07C;       /* 0x078 */
    float height, crouchHeight; /* 0x080 from Chr.size, sub_58C70: 1.8 times, the same; the second name is a guess. Names of 0x080 to 0x09C: TS2 demo (A) */
    float unk088;               /* 0x088 */
    float eyeDist, eyeHeight;   /* 0x08C from the top of the head to the eyes, 0.2 times; and height - eyeDist (sub_D2FD0), at least 1.05: b/anim.c */
    float wantedEyeHeight;      /* 0x094 eyeHeight goes there: sub_D5EB0 */
    float eyeOffset;            /* 0x098 added to the height of the eyes, falls to 0 */
    float eyeOffsetSteps;       /* 0x09C a guess */
    float unk0A0;               /* 0x0A0 */
    float unk0A4;               /* 0x0A4 from the type of character (0x53A3D0) */
    union { Vec3 place; struct { float unk0A8, unk0AC, unk0B0; }; };         /* 0x0A8 where he stands */
    Vec3  unk0B4;               /* 0x0B4 */
    float unk0C0, unk0C4, unk0C8; /* 0x0C0 */
    char  pad0CC[0xC];
    float unk0D8;               /* 0x0D8 1 at the start */
    Vec3  unk0DC, unk0E8;       /* 0x0DC directions up and to the side (guess), for the spread of a shot */
    Vec3  unk0F4;               /* 0x0F4 direction of a hit, scaled: c/damage.c */
    float yaw;                  /* 0x100 degrees, 0 to 360: sub_25D520 */
    float pitch;                /* 0x104 degrees, within dword_7B0C80 */
    int   pitchReturn;          /* 0x108 0 to 2: how the pitch goes back to the middle, sub_25D520 */
    int   ticks;                /* 0x10C ticks (dword_4E7944) of the present step: sub_D5EB0 */
    int   prevState;            /* 0x110 */
    unsigned int state;         /* 0x114 (unsigned: switch in sub_25B350) bit value; 0x10 and 0x40000 are treated alike */
    int   stateTime;            /* 0x118 */
    int   unk11C;               /* 0x11C 0 or 1, index of the speeds at 0x070 and 0x078 */
    float unk120, unk124;       /* 0x120 sub_D2B80 */
    float unk128, unk12C, unk130; /* 0x128 */
    float unk134;               /* 0x134 size of the sway while flag 0x80 is set, sub_259E50 */
    float unk138, unk13C;       /* 0x138 its two angles, degrees */
    float unk140, unk144;       /* 0x140 angles, sub_CCAB0 */
    int   lastTicks;            /* 0x148 those of the step before, in which the way at 0x16C was gone */
    Vec3  unk14C;               /* 0x14C place at the last tick, sub_C0540 */
    Vec3  unk158;               /* 0x158 0x0B4 at the last tick */
    float unk164, unk168;       /* 0x164 yaw and pitch at the last tick */
    float unk16C;               /* 0x16C how far he moved in this tick */
    float movedFlat;            /* 0x170 the same without the height; the gun sways by it, sub_1C4400 */
    float unk174;               /* 0x174 how far the gun is in its sway */
    Vec3  unk178;               /* 0x178 the gun moved by it */
    Gun   gun[3];               /* 0x184, 0x55C, 0x934 */
    HeldGun unkD0C;             /* 0xD0C */
    char  itemOfGroup[72];      /* 0xE3C ItemInfo by group, sub_1B9D30 */
    Prop *unkE84;               /* 0xE84 */
    ObjBlend blend;             /* 0xE88 of his arms */
    char  padEA0[4];
    AnimSlot slot[2];           /* 0xEA4 the two animations of his arms */
    int   unkF54, unkF58;       /* 0xF54 */
    int   unkF5C;               /* 0xF5C */
    int   unkF60;               /* 0xF60 room of the last shot */
    float unkF64, unkF68;       /* 0xF64 */
    float unkF6C, unkF70;       /* 0xF6C where on the screen he aims, sub_3501E0 */
    AimMark *marks;             /* 0xF74 62: 32 characters, then props, sub_CF320 */
    Prop *unkF78, *unkF7C;      /* 0xF78 */
    float unkF80;               /* 0xF80 0 to 1, sub_D2470 */
    Prop *unkF84;               /* 0xF84 */
    Vec3  unkF88;               /* 0xF88 */
    float unkF94, unkF98, unkF9C; /* 0xF94 0, 1 and 0 at the start */
    float unkFA0, unkFA4, unkFA8; /* 0xFA0 */
    float unkFAC;               /* 0xFAC 1000 at the start */
    float unkFB0;               /* 0xFB0 */
    float unkFB4;               /* 0xFB4 */
    float unkFB8;               /* 0xFB8 */
    float unkFBC, unkFC0;       /* 0xFBC */
    float unkFC4, unkFC8;       /* 0xFC4 */
    char  padFCC[0x10];
    float stickHeld[2];         /* 0xFDC how long each axis has been held to the end, -1 to 1: sub_25D520 */
    int   unkFE4;               /* 0xFE4 ticks, sub_CBFA0 */
    float unkFE8;               /* 0xFE8 */
    float unkFEC, unkFF0;       /* 0xFEC angles of the view behind the player, sub_CBFA0 */
    Prop *target;               /* 0xFF4 */
    int   unkFF8;               /* 0xFF8 */
    Vec3  shotPos;              /* 0xFFC place of the last shot, sub_1B7680 */
    float unk1008;              /* 0x1008 grows by 20 with each shot */
    char  pad100C[4];
    Vec3  unk1010;              /* 0x1010 place the camera looks at, sub_C6440 */
    char  pad101C[8];
    int   unk1024;              /* 0x1024 bit 0: the marks stay as they are, sub_CF8D0; set in sub_25C120 */
    int   unk1028;              /* 0x1028 */
    float unk102C;              /* 0x102C limit of the score of a mark while unk1028 > 0, j/level25.c */
    AimTarget side[6];          /* 0x1030 */
    int   unk14F8;              /* 0x14F8 */
    float unk14FC;              /* 0x14FC how strongly the mark is drawn, from sub_1B69A0: Hud.shown */
    PlayerSettings *settings;   /* 0x1500 a pointer: sub_D2FD0 stores sub_69E60() + 0xB0 or sub_69620() here */
    int   unk1504;              /* 0x1504 0x7FFFFFFF: not chosen */
    short unk1508, unk150A;     /* 0x1508 */
    short unk150C, unk150E;     /* 0x150C 0x2000; -8, counted up with the ticks: sub_D2FD0 */
    short unk1510, unk1512;     /* 0x1510 1 and 1 at the start */
    char  pad1514[8];
    EntryView entry;            /* 0x151C sub_CCAB0 */
    float unk1540, unk1544;     /* 0x1540 speeds of unk138 and unk13C */
    int   unk1548;              /* 0x1548 compared with 20, sub_1F5F10 */
    float pullDistance;         /* 0x154C of the prop he pulls, 50 at first: h/pull.c */
    unsigned int pulled;        /* 0x1550 its id */
    int   pulledPart;           /* 0x1554 -1 none */
    struct Flare *pullFlare;    /* 0x1558 */
    int   unk155C[3];           /* 0x155C last path nodes */
    int   unk1568;              /* 0x1568 */
    float unk156C;              /* 0x156C 0.2 after a hit, c/damage.c */
    char  pad1570[4];
    int   unk1574, unk1578;     /* 0x1574 */
    void (*unk157C)();          /* 0x157C sub_D4B00 */
    void (*unk1580)(void);      /* 0x1580 */
} Player;
ASSERT_SIZE(Player, 5508);
ASSERT_OFFSET(Player, unk070, 0x70);
ASSERT_OFFSET(Player, state, 0x114);
ASSERT_OFFSET(Player, gun, 0x184);
ASSERT_OFFSET(Player, unkE84, 0xE84);
ASSERT_OFFSET(Player, unkF54, 0xF54);
ASSERT_OFFSET(Player, unkFBC, 0xFBC);
ASSERT_OFFSET(Player, target, 0xFF4);
ASSERT_OFFSET(Player, unk14F8, 0x14F8);
ASSERT_OFFSET(Player, shotPos, 0xFFC);
ASSERT_OFFSET(Player, settings, 0x1500);
ASSERT_OFFSET(Player, unk155C, 0x155C);
ASSERT_OFFSET(Player, unk1580, 0x1580);

/* a room as a view sees it: the part of the screen, 12 bytes; distance in portals, < 0: not seen */
struct RoomSeen { int distance; short x0, y0, x1, y1; };

/* 4092 bytes, array at g_views with g_numViews entries; current one dword_7B0CC0 */
typedef struct PlayerView {
    char  pad000[0x200];
    int   unk200;               /* 0x200 which of the two sets of matrices */
    float *mtx204;              /* 0x204 [10] is used in sub_1D3E0 */
    float *mtx208;              /* 0x208 */
    float *mtx20C;              /* 0x20C */
    float *mtx210;              /* 0x210 sub_1BB2F0 */
    int   num;                  /* 0x214 */
    int   unk218;               /* 0x218 */
    int   flags;                /* 0x21C 1, 2, 4 */
    int   unk220;               /* 0x220 texture index */
    union {                     /* 0x224 camera, passed as a whole to sub_55D80 and others */
        Camera camera;
        struct {
            char  pad224[0x30];
            int   unk254, unk258;       /* camera.smallX, smallY */
        };
    };
    float unk268;               /* 0x268 */
    union { int *unk26C; CameraDef *cameraDef; };       /* 0x26C the first field is a kind of camera, sub_176FB0 */
    CameraDef *unk270;          /* 0x270 the one before, sub_CB450 */
    char  pad274[8];
    Vec3  unk27C;               /* 0x27C */
    Vec3  unk288;               /* 0x288 unk27C at the last tick, sub_11A930 */
    Vec3  unk294;               /* 0x294 sub_CCAB0 */
    int   room, room2;          /* 0x2A0 */
    Prop *unk2A8;               /* 0x2A8 the player's prop, sub_65D20 */
    Prop *unk2AC;               /* 0x2AC looked at; this and what follows: sub_CCAB0, sub_CB060 */
    Vec3  unk2B0;               /* 0x2B0 */
    int   unk2BC;               /* 0x2BC room of unk2B0 */
    int   unk2C0;
    Vec3  unk2C4;               /* 0x2C4 */
    float unk2D0, unk2D4;
    Vec3  unk2D8;               /* 0x2D8 */
    float unk2E4;
    Vec3  unk2E8;               /* 0x2E8 */
    float unk2F4, unk2F8, unk2FC, unk300;
    Vec3  unk304;               /* 0x304 */
    Vec3  unk310;               /* 0x310 */
    Vec3  unk31C;               /* 0x31C */
    Vec3  unk328;               /* 0x328 */
    Vec3  unk334;               /* 0x334 a direction, sub_10EE10 */
    Vec3  unk340;               /* 0x340 unk334 at the last tick (guess), sub_117D60 */
    float unk34C, unk350;       /* 0x34C */
    float unk354;
    Vec3  unk358;               /* 0x358 */
    Vec3  unk364;               /* 0x364 up */
    Vec3  unk370;               /* 0x370 to the side: sub_1167A0 */
    float halfHeight, halfWidth;    /* 0x37C tangent of half the angle, and that times the aspect: sub_C77C0 */
    float fov;                  /* 0x384 field of view in degrees, sub_112EA0. Names of 0x37C to 0x38C and 0x3A4 to 0x3B0: TS2 demo (A) */
    float wantedFov, zoomFov;   /* 0x388 fov goes there; with the scope it is zoomFov: sub_25E650 */
    float widestFov, narrowestFov;  /* 0x390 limits of wantedFov: sub_25E650, j/level25.c */
    float shakeTime;            /* 0x398 */
    float shakeAmount;          /* 0x39C */
    float shakeType;            /* 0x3A0 */
    float recoilMove, recoilMoveKeep, recoilTurn, recoilTurnKeep;   /* 0x3A4 how far a shot moves the eye back and turns it, and what is left of each after a tick: sub_C79C0 (recoil: a guess) */
    float unk3B4;               /* 0x3B4 0-1, sub_119F30 */
    float unk3B8;
    struct RoomSeen roomInfo[201]; /* 0x3BC by room, sub_9FF10. The length is what fits */
    int   maxDistance;          /* 0xD28 the greatest of roomInfo, sub_87F80 */
    unsigned char roomVisible[0xD8]; /* 0xD2C by room; the real length is not confirmed */
    Prop  *sky;                 /* 0xE04 the model of the sky */
    short numRooms2;            /* 0xE08 counts the start of rooms, sub_160A50 */
    short numRooms;             /* 0xE0A */
    short rooms[214];           /* 0xE0C what fits, size not confirmed */
    int   unkFB8;               /* 0xFB8 part of the way of a moving camera, sub_C8540 */
    struct CameraKey *unkFBC;   /* 0xFBC */
    int   unkFC0;               /* 0xFC0 their number */
    int   unkFC4;
    float unkFC8;               /* 0xFC8 sub_17E680 */
    int   unkFCC;
    int   unkFD0;               /* 0xFD0 an animation, sub_CB060 */
    float unkFD4, unkFD8, unkFDC;
    float unkFE0;               /* 0xFE0 */
    float unkFE4;
    float unkFE8;               /* 0xFE8 */
    float unkFEC;               /* 0xFEC passed to sub_CAFB0 by sub_B4050 */
    float unkFF0;
    float unkFF4;               /* 0xFF4 the same */
    void (*unkFF8)();            /* 0xFF8 */
} PlayerView;
ASSERT_SIZE(PlayerView, 4092);
ASSERT_OFFSET(PlayerView, flags, 0x21C);
ASSERT_OFFSET(PlayerView, room, 0x2A0);
ASSERT_OFFSET(PlayerView, fov, 0x384);
ASSERT_OFFSET(PlayerView, roomInfo, 0x3BC);
ASSERT_OFFSET(PlayerView, roomVisible, 0xD2C);
ASSERT_OFFSET(PlayerView, numRooms, 0xE0A);
ASSERT_OFFSET(PlayerView, unkFF8, 0xFF8);

void sub_9E720(Prop *prop, void *onHit);                    /* set Prop.onHit */
void sub_A5CE0(Prop *prop, int event, void *handler);
void propSetHandler(int kind, int event, void *fn);         /* a PropFn; the functions given have different second parameters */
extern PropFn g_propHandlers[32][6];                        /* by the bit number of Prop.kind, then event */
extern PickupRule dword_4DB9A8[4];
void sub_A5E40(int model);                                  /* preload */
Vec3 *sub_A5A60(Prop *prop);
Prop *propCreate(int model, Vec3 *pos, Vec3 *rot, int arg, void *setup);  /* both are handed to the callbacks of the new prop; the second is a PropSetup * or another record */
void propFree(Prop *prop);
int sub_5F460(Prop *prop, int anim, float blend, float speed);
void sub_827B0(int);
void sub_D0CE0(Player *player, char *file, int line);
void sub_D6F60(Chr *chr, int node, int, float heading);       /* put it on a path node */
char *sub_12D350(int player, int kind, char *text, float seconds);/* message on the HUD */
void sub_12D6B0(int player, char *text, int, float, int);
void sub_12C730(void);
int propGroupList(int name, Prop **list, int max);
Prop *propFindByName(int name);
void sub_242F30(Prop *prop);                                /* handler; takes one argument although two are passed */
void sub_246C90(Prop *prop);                                /* the same: its tail calls prove it */
int sub_3520B0(Ragdoll **ragdoll);                          /* 1 while it is whole; otherwise frees it */
void sub_351F60(Ragdoll **ragdoll);                         /* free it and its props, and clear the pointer */
void sub_E8D00(void);
int sub_1CDAE0(void);

extern Pool dword_78B720;                                   /* mounted guns, 92 bytes each */
void sub_B3AD0(Unit *unit);
void sub_1B6600(Chr *chr);                                  /* put the held gun away: unk094 to unk09C */
void sub_1B6650(Chr *chr);                                  /* and back */
void chrSetTeam(Chr *chr, int team);                        /* with the colour */
void sub_D7570(Chr *chr);                                   /* the team that fits the game mode */
Prop *sub_36CF00(Player *player);                           /* the screen (terminal) the player is using, or 0 */
void sub_36CF10(Prop *screen);                              /* leave it */
void sub_17570(Chr *chr, __int64 flags);                    /* request in flagsAA8 */
Unit *propDataByName(int name);
void sub_25C440(int player, int node, int flags, int, int);
void sub_172180(int body, Prop *prop, Vec3 *v, char, int, int flags);
void sub_168500(Prop *prop, BodyPush *push);
void sub_172760(int body, Prop *prop, char, int, int flags);     /* the same with a zero vector */
void sub_267FF0(int kind, void *source, int);               /* sets off alarms; source: 0 the Prop of a character, 1 an AlarmState,
                                                               2 a record with the alarm mask at 0x0C and a node at 0x10 */
extern Prop *g_props;                                       /* 744 bytes each, index = id >> 22 */
extern Player *g_players;                                   /* one for each player in the game */
extern Player *dword_7B0C7C;                                /* player being processed */
extern PlayerView *g_views;
extern int g_numViews;
extern PlayerView *dword_7B0CC0;                            /* view being processed */
extern PlayerView *dword_733108;                            /* extra view used by cameras and cut-scenes */
extern Vec3 dword_733094;
extern Chr *g_chrs;                                         /* 32, or 4 in mode 101 */
extern ChrType dword_53A3C8[177];
extern TeamDef dword_4D1E38[16];
extern Relation *dword_74C368;
extern Chr *dword_7A3580[32];                               /* characters in use */
extern int dword_74C37C;                                    /* how many */
extern Prop *dword_716148[];                                /* set of props, dword_7B625C entries; sub_9E650 adds one */
extern int *dword_72F5EC;
extern Door *dword_732A04;                                  /* 65 */
extern Unit *dword_732D3C;
extern UnitDef unk_519758[30];
extern HeldGun *dword_732D40;
extern Prop *dword_75EAF8;
extern Prop *dword_760048;                                  /* model shown in the menus */
extern int (*dword_715FA8[3])(int);     /* called with every prop removed or added; sub_9E2C0 sets them */
void propDataSetFlags(Prop *door, int flags);
void propDataClearFlags(Prop *door, int flags);
void sub_B2270(Prop *door, int);
Prop *sub_163730(int id);                                   /* first live character with that ChrDef.team, not a player */
Prop *sub_274510(int team);

void sub_B2330(Prop *door);
int sub_B0F60(Prop *door);                                  /* opening or open */
int sub_B0F90(Prop *door);                                  /* closed */
Prop *sub_B2350(int key);                                   /* a door */
CameraDef *sub_C6100(int key);
void sub_CBCF0(PlayerView *view, int mode, Prop *prop);     /* sub_CB450 with record `mode` of the table at 0x4DCB10 */
void sub_D4B00(Player *player, CameraDef *camera, void (*unk157C)(), int, int, void (*done)(void));
void sub_CEED0(CameraDef *camera, float seconds);
Prop *sub_15BA10(int id);                                   /* a character */
void sub_1129B0(Prop *prop);
void sub_15BFB0(Prop *prop);
struct Message *messageAlloc(void);
void sub_12C830(struct Message *message, Prop *prop);
Prop *sub_16EAB0(Prop *prop, unsigned int parts, char kind, int flags, Vec3 *pos, Vec3 *dir, float force, int a8, int a9, void (*done)(Prop *));/* break pieces off */
Prop *sub_16F470(Prop *prop, int, char, int, Vec3 *pos, Vec3 *dir, float);
void sub_1B6540(Chr *chr);

int sub_174E0(Chr *chr, __int64 mask);                      /* flags10 in story mode, flags18 in the others */
int sub_6C1E0(Chr *chr, int);
int sub_6CDB0(Prop *prop);
void sub_CB450(PlayerView *view, CameraDef *camera, Prop *prop);

Relation *sub_15BD00(int a, int b);                         /* by Chr.index */
int sub_DB2C0(Callback *item);
void sub_A14B0(Mtx *matrix, Prop *prop, int, int);

int mathRandomExcept(int lo, int hi, int except);
int sub_12E60(Prop *a, int slot, int arg);
Prop *objFromId(unsigned int *id);
int sub_17510(Chr *chr, __int64 mask);
int propCallHandler(Prop *p, int event, void *arg);
void sub_9FBE0(Prop *p);
void propSetPartShown(Prop *p, int part, int shown);
void sub_A5820(Prop *p, int, char, char, char, char, unsigned char, unsigned char, unsigned char, unsigned char);
Prop *sub_A6EC0(int kind, int model, Vec3 *pos, Vec3 *rot, int arg, void *setup);
void sub_A7090(Prop *p);
void sub_A7FA0(Prop *p);
int sub_B06C0(Prop *p, Prop *who);
void sub_B88D0(Prop *, Prop *);
void sub_BEE60(void);
int sub_C3C50(Vec3 *pos, float, float);
float sub_C3E60(Vec3 *pos, float height, float radius, struct Wall **surface, Prop **on, int roomOnly);  /* height of the ground; surface: what it stands on (rooms.h) */
PlayerView *sub_C6140(void);
void sub_C63F0(PlayerView *v, int a);
PlayerView *sub_C9F50(void);
void sub_CB110(Player *p);
void sub_CB240(void);
float viewGetFov(PlayerView *v);
void playerSetShake(Player *p, float time, float amount, float type);
void playerSetState(Player *p, int state);
void sub_D2FD0(void);
void sub_D4BE0(Player *p);
int sub_D6A80(void);
int sub_D6C90(int type);
int sub_D6DD0(int type);
void sub_D82F0(Chr *chr, int);
void sub_DAAE0(Chr *chr);
int damageTypeGetFlags(int type);                           /* DamageType.flags; -1: 0 */

void sub_AC560(Prop *prop);
void sub_C9C00(void (*callback)());                          /* PlayerView.unkFF8 of the extra view */

struct KeyedProp;
float mathClamp(float x, float lo, float hi);
void sub_A0D30(int, Prop *);
int *sub_A59F0(int unused, int key, int size);
void sub_B7670(struct KeyedProp *o);
int sub_C9B50(void);
int sub_C9BB0(void);

int sub_A5AB0(Prop *prop);
void sub_CC170(CameraDef *camera, float, Prop *prop);
void sub_2220E0(Prop *prop, Vec3 *pos);

char *sub_12E90(void *prop, int point);                     /* an attachment point; its first Vec3 is the place */
void sub_BEF00(Prop *p);
ChrHit *chrHitsFind(ChrHits *h, int kind, int index);

extern Prop *dword_7B4CC0;                                  /* the props in use */
extern Prop *dword_7B4CB8;                                  /* the one being processed */
extern int dword_7B4FAC;                                    /* how many */
extern int dword_7B54E0[214];                               /* props in each room */
extern Prop **dword_7B5F00[214];                            /* and which */
extern int dword_7B625C;                                    /* entries of dword_716148 */
extern int dword_732A08;                                    /* doors in use */
extern Prop *dword_7DE320;
extern int dword_7A3500;                                    /* index of a character */
Door *sub_B0EA0(int key);
struct PickupRule *sub_BDA30(int i);
Prop *sub_C1950(int, int, int, int, Vec3 *pos, struct PickupRule *rule, int, int, int, int);
void sub_1F3F20();
int sub_352120(Prop *prop, int id, int part, int node, Vec3 *pos);
extern Prop *dword_7161C8[];
extern int dword_72F5E4;
extern int dword_72F5F0;
extern int dword_732A10;
extern int dword_732D44;
extern int dword_732D48;
extern CameraDef *dword_733100;
extern int dword_733104;
extern int dword_739A90;
extern int dword_74C378;
extern int dword_74C388;
extern int dword_74C394;
extern int *dword_74C3B8;
extern int dword_772F80;
extern int dword_7A2900[];                                  /* lists of 11: the number, then up to 10 props */
extern int dword_7A295C;
extern int dword_7A2B80;
extern int dword_7A2BCC;
extern int dword_7B0CE8;
extern Prop *dword_7B2E20[];
extern int dword_7B4FA8;
extern int dword_7B65B8;
extern Prop *dword_7DE308;
void sub_BF360(Prop *prop);
int sub_C5A50(int player, Vec3 *from, Vec3 *to, float height, float radius, Vec3 *slide, int *hit, int store, int flags);     /* slide: where the way ends */
void sub_C9B60(int texture);
int sub_DC250(int type);
Prop *sub_1727A0(ObjInst *obj, int, int, int, float, float, float, int, int, float);
extern Prop *dword_7A2D00[];
extern int dword_7A36C8;
int sub_640C0(Chr *chr);
Prop *sub_64350(Chr *except);
void sub_CF4D0(int *a, char *name);
int playerIsDead(Player *p);
void sub_243AE0(Unit *u);
extern float dword_4FFE50;
extern int dword_78DB94;
extern int dword_7B666C;
extern Prop *dword_7A3560[5];
int sub_C5B50(int chr, Vec3 *from, Vec3 *to, float, float, int, int, int);
int sub_C63D0(void);
int sub_C9BC0(void);
void sub_C9BE0(int clear, int set);
int sub_D6D00(int type);
int sub_D6EC0(int type);
Prop *sub_DAC30(int type, int look, int index, float, float, float, float, int node, int, int);
void sub_DA280(Chr *chr, int node, int);
void sub_238E00(Chr *who, Chr *chr);
int sub_243040(Prop *p);
void sub_243AB0(Unit *u);
void sub_244440(Prop *p, Vec3 *in, Vec3 *out);
extern CameraDef dword_4DCB10[11];                          /* the count rests on one sign: 11 end exactly at the next object. [8] and [10] are named by nobody */
extern PlacedProp *dword_7A20C0;
void sub_243700(Prop *prop, float heading, Vec3 *pos);
void sub_B4F90(Prop *p);
void sub_D50E0(Player *player, int);
int sub_D9760(Prop *p, Vec3 *from, Vec3 *way, Vec3 *to, int endless, Vec3 *pos, Vec3 *normal, int flags);      /* to: read when endless is 0 */
ChrHit *chrHitsAdd(ChrHits *h, Prop *prop);
void sub_5FEC0(Prop *prop, int move);
void sub_D7780(int type, int look);
void sub_CB060(PlayerView *view, int kind, float yaw, float pitch, float, float);
void sub_B3560(Prop *p, float *delay, float *fade);

void sub_15F0D0(Prop *prop);
void sub_27E980(Prop *prop);
Prop *sub_B3630(Prop *prop);
struct Wall *sub_DAC00(Prop *prop);
void chrGlowStart(ChrFx *fx, float length);

void sub_2446F0(Prop *prop, Vec3 *out);
int  sub_244F30(Prop *prop, HeldGun *gun, int, int, int, Chr *chr);
void sub_242E60(Prop *prop, Vec3 *out);
PlayerView *sub_CCA10(int player);
void sub_CEDE0(void);
void sub_C7950(void);
void sub_B6140(Prop *prop, int part, int mode, Vec3 *pos, Vec3 *dir);
TypeDef *getTypeDef(int type);
struct PlayerView;
struct PathNode;
void sub_BCD80(Prop *prop, Prop *from, float yaw, float yawRange, float pitch, float pitchRange, float lo, float hi, int type);
void sub_AE4F0(Prop *p, int explode);
void sub_167CA0(int body, float *v);
int sub_24D260(Vec3 *pos);
void sub_A1DC0(Prop *p);
void sub_A6530(Prop *p);
void sub_94290(ObjInst *o, short);
Prop *sub_A6880(int model, Vec3 *pos, Vec3 *rot);
void sub_240360(int group, Prop *prop);
void sub_2321C0(Player *player);
struct PathNode *sub_160B80(Chr *chr);
void sub_161D40(Prop *prop, int, int);
void sub_266250(Prop *p, struct PathNode *node, float amount);
void sub_2B02A0(Prop *prop);
void sub_2A29B0(Prop *prop);
void sub_2A4120(Prop *prop);
float sub_1B9AB0(Chr *chr);
float sub_1B9AD0(Chr *chr);
int sub_1CD070(void);
int sub_1CD080(void);
int sub_350D70(int type, int mask);
void lipSyncApply(Chr *chr);
void sub_DB590(Prop *p);
void sub_DB5E0(Prop *p, int anim);
float pathNodeTypeValue(int num);
void sub_A2740(Prop *prop, int);

void sub_BA700(int type, int variant, float pitch, Vec3 *pos);
int sub_DCB60(int a);
#endif
