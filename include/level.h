#ifndef LEVEL_H
#define LEVEL_H
/* What a level is built from: its layout record, path nodes, objectives, actions and the lists of named props. */
#include "types.h"
#include "actors.h"

/* 68 bytes, 13 at word_4D1AC0 */
typedef struct LevelInfo {
    short unk00;
    short nameId;               /* 0x02 text */
    short unk04;
    short id;                   /* 0x06 level number */
    int   groups;               /* 0x08 of pictures that the level needs, sub_80F40 */
    unsigned short unk0C[2];    /* 0x0C sub_64DD0 */
    int   nameText;             /* 0x10 text */
    int   unk14;
    int   texture;              /* 0x18 picture (dword_4D1AD8 in l/attract.c) */
    char  pad1C[4];
    int   introScene, endScene; /* 0x20 cut-scene before and after the level, -1 = none: sub_65940 */
    char  pad28[0xC];
    float turn0[2], turn1[2];   /* 0x34 two angles of the camera at the start, and the two it turns to: sub_234800 */
} LevelInfo;
ASSERT_SIZE(LevelInfo, 68);

/* condition for unlocking something, 20 bytes */
typedef struct Cond {
    int   type;                 /* 0x00 0 = never, 1 = always, 2..8 see condMet */
    int   index;                /* 0x04 level, challenge or count */
    int   difficulty;           /* 0x08 */
    int  *list;                 /* 0x0C challenge numbers, -1 ends (type 7) */
    int   mode;                 /* 0x10 row of Profile.levels */
} Cond;
ASSERT_SIZE(Cond, 20);

/* arcade stage, 60 bytes, array at 0x4D2388 */
typedef struct ArcadeStage {
    int   name;                 /* 0x00 text */
    int   unk04;
    int   id;                   /* 0x08 number of the level, for NetSettings.stage: sub_196DE0 */
    int   unk0C[2];
    int   unk14[4];             /* 0x14 */
    Cond  cond;                 /* 0x24 */
    int   unk38;
} ArcadeStage;
ASSERT_SIZE(ArcadeStage, 60);
ASSERT_OFFSET(ArcadeStage, cond, 0x24);

/* unlockable feature (cheat), 28 bytes, 13 at 0x4FCC80 */
typedef struct Cheat {
    short nameId;               /* 0x00 text */
    short unk02;
    int   flags;                /* 0x04 1, 2 and 4: where it may be switched on */
    Cond  cond;                 /* 0x08 */
} Cheat;
ASSERT_SIZE(Cheat, 28);

/* 128 bytes, array at 0x515FF8 */
typedef struct Stage {
    int   unk00;
    short valid;                /* 0x04 0 ends the table */
    short unk06;
    int   id;                   /* 0x08 level number */
    int   unk0C;
    int   setA;                 /* 0x10 index into off_5149A8 */
    int   setB;                 /* 0x14 index into off_515778 */
    int   unk18[3];
    struct LevelSetup *story;   /* 0x24 layout for story mode, sub_6A810 */
    struct LevelSetup *versus;  /* 0x28 for the other modes, sub_6A7B0; 0x24 in some cases */
    Vec3  sunDir, sunColour;    /* 0x2C sub_94FE0 */
    Vec3  skyDir, skyColour;    /* 0x44 */
    Vec3  plain;                /* 0x5C plain light */
    int   unk68[2];
    int   flagStyle[4];         /* 0x70 of the flags of kinds 1 to 4: index into unk_515EC0, 0 = none */
} Stage;
ASSERT_SIZE(Stage, 128);
ASSERT_OFFSET(Stage, story, 0x24);

/* 52 bytes, 0x5149A8 by Stage.setA */
typedef struct StageSetA {
    char *name;
    int   unk04;                /* 0x04 model of the sky, below 0 none */
    int   flags;                /* 0x08 1 and 3: the sky goes with the player */
    int   unk0C;
    int   colours[2];           /* 0x10 of the clouds */
    float size, height, base;   /* 0x18 of the clouds */
    Vec3  pos;                  /* 0x24 of the sky model */
    float angle;                /* 0x30 */
} StageSetA;
ASSERT_SIZE(StageSetA, 52);

/* 60 bytes, 0x515778 by Stage.setB: fog and planes */
typedef struct StageSetB {
    char *name;
    int   colour;               /* 0x04 of the fog, bytes 5 to 7 */
    int   unk08[3];
    float fogNear, fogFar, fogLeast;    /* 0x14 */
    int   unk20[2];
    int   fogMost;              /* 0x28 */
    int   unk2C;
    float nearPlane, farPlane;  /* 0x30 */
    float unk38;                /* 0x38 a height */
} StageSetB;
ASSERT_SIZE(StageSetB, 60);

/* path node, 32 bytes, array at dword_715F2C. pathGetNode(number) finds one. */
typedef struct PathNode {
    int   id;                   /* 0x00 -1 free, -2 temporary, 1001-9000 plain, 9001+ pickup */
    int   flags;                /* 0x04 1 used, 0x800 pickup, 0x400000 temporary */
    short index;                /* 0x08 */
    short room;                 /* 0x0A */
    Vec3  pos;                  /* 0x0C */
    float heading;              /* 0x18 degrees */
    int   type;                 /* 0x1C */
} PathNode;
ASSERT_SIZE(PathNode, 32);
ASSERT_OFFSET(PathNode, type, 0x1C);

/* pick-ups near a path node, 44 bytes, array by node at dword_715F3C; the name is a guess */
typedef struct NodeItems {
    Prop *unk00;                /* 0x00 a health(?) pick-up, kind 8: sub_2B14C0 */
    Prop *unk04;                /* 0x04 kind 0x10 */
    struct NodeWeapon { int node; Prop *prop; } *weapon;   /* 0x08 sub_2B7750, sub_2B2330; its size is unknown */
    float distance[3];          /* 0x0C to each */
    int   unk18[2];
    Prop *weapons[3];           /* 0x20 near it, best first(?) */
} NodeItems;
ASSERT_SIZE(NodeItems, 44);

typedef struct PathLink {       /* 20 bytes */
    int   flags;                /* 0x00 0x10000 usable: the searches sub_9B2F0 and sub_9B900 skip links without it */
    int   nodeA, nodeB;
    float unk0C;                /* 0x0C factor of the length, sub_9B270 */
    float unk10;                /* 0x10 a length counted beside it */
} PathLink;

/* the characters of a level, 164 bytes, at dword_53D2D0 by LevelSetup.chrSet. sub_1B5300 copies the types to GameSetup.chr,
   sub_350DC0 compares them with Chr.type48 */
typedef struct ChrSet {
    int   count;
    struct { short type; unsigned char value[6]; } entry[20];   /* value by difficulty, sub_350DC0; its length is not known */
} ChrSet;
ASSERT_SIZE(ChrSet, 164);

/* placement of a prop, 96 bytes (stride in sub_6D230) */
typedef struct PropSetup {
    int   unk00, unk04;         /* 0x00 name, group */
    int   flags;                /* 0x08 */
    int   model;                /* 0x0C */
    Vec3  pos;                  /* 0x10 */
    Vec3  rot;                  /* 0x1C */
    int   node;                 /* 0x28 path node, or an id for sub_25FA10 */
    char  pad2C[0xC];
    short anim;                 /* 0x38 -1 = none */
    short unk3A;
    float animSpeed;            /* 0x3C */
    int   unk40;                /* 0x40 difficulty mask */
    float health;               /* 0x44 sub_6B060 */
    int   flags09C;             /* 0x48 for Prop.flags09C */
    int   shownParts;           /* 0x4C for ObjInst.shownParts, 0 = as made */
    int   bodyKind;             /* 0x50 -1 = none */
    int   unk54, unk58;         /* 0x54 */
    int   unk5C;
} PropSetup;
ASSERT_SIZE(PropSetup, 96);
ASSERT_OFFSET(PropSetup, node, 0x28);
ASSERT_OFFSET(PropSetup, bodyKind, 0x50);

/* character placed in a level, 72 bytes; type 12 ends the list */
typedef struct ChrSetup {
    __int64 chrFlags;           /* 0x00 for sub_17570 (type 28) */
    int   type;                 /* 0x08 */
    int   unk0C;
    int   aim;                  /* 0x10 index into dword_520648: whom it aims at */
    union {
        int name;               /* 0x14 */
        int nodes[4];           /* 0x14 lists of nodes (type 0); the last also for propGroupCount */
        struct { float distance; int unk18, unk1C; float wait; };   /* 0x14 type 20; 0x20 seconds, type 45: sub_2784D0 */
    };
    float seconds;              /* 0x24 */
    int   unk28;                /* 0x28 objective, node or distance, by the flags */
    int   alarms;               /* 0x2C mask */
    int   id;                   /* 0x30 */
    int   flags;                /* 0x34 */
    int   next;                 /* 0x38 step */
    short anim;                 /* 0x3C */
    short unk3E;                /* 0x3E */
    int   unk40, unk44;
} ChrSetup;
ASSERT_SIZE(ChrSetup, 72);
ASSERT_OFFSET(ChrSetup, unk3E, 0x3E);

/* 24 bytes, array at dword_7A2820, one for each ChrDef in objectives */
typedef struct ObjectiveState {
    int   unk00[3];
    int   unk0C;                /* 0x0C */
    int   done;                 /* 0x10 */
    int   unk14;
} ObjectiveState;
ASSERT_SIZE(ObjectiveState, 24);

/* the characters who are told of an alarm, not the alarm itself (AlarmState): e/chrnodes.c adds and removes them. 96 bytes, 20 at 0x7A2D80 */
typedef struct Alarm {
    int   count;                /* 0x00 of props */
    int   active;               /* 0x04 */
    int   triggered;            /* 0x08 */
    float time;                 /* 0x0C */
    Prop *props[20];            /* 0x10 characters that react to it */
} Alarm;
ASSERT_SIZE(Alarm, 96);

typedef struct PropSpawnSetup { /* 52 bytes: a prop that is made when something happens. Was LevelItem; name: TS2 demo (A), sub_A06C0 */
    int   unk00[9];             /* 0x00 name, filter, model (loaded early: b/stage.c), then unknown */
    int   kind;                 /* 0x24 what sets it off: 0 a player on a path node, 1 an alarm, 2 a prop, 3 an objective, 4 a player in a room (sub_A06C0; 1: sub_A0640) */
    int   id;                   /* 0x28 of that */
    int   unk2C[2];
} PropSpawnSetup;
ASSERT_SIZE(PropSpawnSetup, 52);

/* a place that a group of characters guards or attacks (guess), with its path nodes */
typedef struct StageRec { int id; short kind; short unk06; int unk08; short node[10]; } StageRec;
ASSERT_SIZE(StageRec, 32);

/* another list of props in a level; the names and models are known from sub_6B3D0 */
/* where a level puts a unit, 140 bytes: also the table at 0x4E8300 (sub_1807A0). Was Setup140 and Def8C */
typedef struct UnitSetup {
    int   name;                 /* 0x00 */
    int   unk04[2];
    int   model;                /* 0x0C */
    int   flags;                /* 0x10 0x40: it has sounds of its own, sub_B3B20 */
    int   weapon;               /* 0x14 -1 none */
    union {                     /* 0x18 */
        int   unk18[29];
        struct {
            int   unk18a;
            int   kind;         /* 0x1C index of the table at 0x4D98B8, sub_B74C0 */
            int   unk20;        /* 0x20 Unit.unkBC */
            int   nodeId;       /* 0x24 */
            float nearest, reach;       /* 0x28 */
            float minYaw, maxYaw, minPitch, maxPitch;   /* 0x30 limits (the names are guesses) */
            float yaw, pitch;   /* 0x40 at the start */
            float unk48;
            float unk4C, unk50; /* 0x4C Unit.unkCC, unkC8 */
            int   unk54;
            int   unk58;        /* 0x58 Unit.unk1B4 */
            float low, high;    /* 0x5C */
            int   unk64;
            int   team;         /* 0x68 */
            float unk6C;
            int   unk70[5];
            short rounds;       /* 0x84 */
            short unk86;
            float health;       /* 0x88 below 0: by difficulty */
        };
    };
} UnitSetup;
typedef struct Setup64 { int name; int unk04; int model; Vec3 pos, rot; int unk24[7]; } Setup64;
ASSERT_SIZE(UnitSetup, 140);
ASSERT_SIZE(Setup64, 64);

/* a lift of a level, 172 bytes, c/lift.c */
typedef struct LiftSetup {
    int   model;                /* 0x00 */
    int   key;                  /* 0x04 four character id */
    int   filter;               /* 0x08 0x10000000: not made; for sub_6B2B0 and sub_6B5A0 */
    int   other;                /* 0x0C Lift.other */
    int   flags;                /* 0x10 Lift.flags; 2 it is started at once */
    int   state;                /* 0x14 0 or 3 */
    float maxSpeed, accel;      /* 0x18 */
    Vec3  endPos, startPos;     /* 0x20 */
    Vec3  rot;                  /* 0x38 */
    int   shown[6];             /* 0x44 Lift.unk048 to unk05C */
    Vec3  otherPos;             /* 0x5C */
    int   repeats;              /* 0x68 */
    int   ids[2][4];            /* 0x6C */
    int   parts[4];             /* 0x8C Lift.parts */
    int   nodeList;             /* 0x9C for sub_9C550, -1 none */
    int   sound, sound2;        /* 0xA0 */
    void (*callback)(struct Prop *prop, struct Lift *lift);     /* 0xA8 */
} LiftSetup;
ASSERT_SIZE(LiftSetup, 172);

/* a step of the patrol route of a character: 12 bytes, Chr.step is an index. Names are guesses (route: TS2 demo (A); sub_26D6D0 picks the nearest step). Was Step and ScriptStep. */
typedef struct RouteStep {
    int   kind;                 /* 0x00 */
    int   node;                 /* 0x04 id of a path node; for kind 13 how many steps to go back */
    int   arg;                  /* 0x08 an animation, or for kind 1 the id of a path node */
} RouteStep;
ASSERT_SIZE(RouteStep, 12);
typedef struct PatrolRoute { RouteStep *steps; int count; } PatrolRoute;
ASSERT_SIZE(PatrolRoute, 8);

/* lists of a level known from sub_69F30, sub_6BB90, sub_6C1E0, sub_6C620 and sub_6C920 (b/stage.c) */
typedef struct PickupSetup {    /* 88 bytes */
    int   filter;               /* 0x00 for sub_6B100 */
    int   kind;                 /* 0x04 */
    int   unk08[2];
    short type, set;            /* 0x10 */
    int   nodeId;               /* 0x14 */
    int   node;                 /* 0x18 */
    int   unk1C[10];
    float seconds;              /* 0x44 until it comes back (guess) */
    int   unk48[4];
} PickupSetup;
/* a place to start, 32 bytes; flags 0x80 and 0x100: of the first and of the second team, sub_33C300 */
typedef struct StartSetup { int filter, nodeId, flags, node; int unk10[3]; unsigned char section; } StartSetup;
/* a section of a mission (guess): the nodes to start from for both teams, 96 bytes, sub_33C370 */
typedef struct SectionSetup {
    int   unk00;
    int   unk04;                /* 0x04 number of an Objective */
    int   unk08, unk0C, unk10;
    int   unk14;                /* 0x14 3: both teams can start in it, sub_33FD90 */
    int   unk18;                /* 0x18 argument of sub_227880 */
    int   unk1C;                /* 0x1C the area to reach */
    short nodesA[16], nodesB[16];       /* 0x20, 0x40 */
} SectionSetup;
ASSERT_SIZE(SectionSetup, 96);
typedef struct Setup24 { int filter, model; int unk08[4]; } Setup24;
typedef struct Setup76 {        /* 76 bytes */
    int   unk00[2];
    int   model;                /* 0x08 */
    Vec3  pos, rot;             /* 0x0C */
    int   unk24, unk28;         /* 0x24 kind and flags (guess) */
    void (*unk2C)();            /* 0x2C a number in the file, sub_69F30 */
    float unk30;                /* 0x30 */
    int   node;                 /* 0x34 path node */
    int   unk38;
    float unk3C, unk40;         /* 0x3C */
    void (*unk44)();            /* 0x44 the same */
    int   unk48;
} Setup76;
ASSERT_SIZE(PickupSetup, 88);
ASSERT_SIZE(StartSetup, 32);
ASSERT_SIZE(Setup24, 24);
ASSERT_SIZE(Setup76, 76);

/* paths of the characters that fly, h/flyer.c */
typedef struct FlyPoint { Vec3 pos, rot; } FlyPoint;            /* 24 bytes */
typedef struct FlyPathSetup {
    int   name;                 /* 0x00 ChrDef.type */
    unsigned short count;       /* 0x04 of points */
    unsigned short closed;      /* 0x06 the last point is followed by the first */
} FlyPathSetup;
ASSERT_SIZE(FlyPathSetup, 8);

/* what a level sets its objectives up with, 56 bytes, at 0xD4 of LevelSetup */
typedef struct ObjectiveSetup {
    int   objective;            /* 0x00 */
    int   unk04;
    int   filter;               /* 0x08 for sub_6B100 */
    int   text;                 /* 0x0C */
    int   type[3];              /* 0x10 by difficulty, -1: not there */
    int   handler;              /* 0x1C a function */
    int   list[5];              /* 0x20 for sub_2278E0, ends with -1 */
    int   active;               /* 0x34 0: it waits */
} ObjectiveSetup;
ASSERT_SIZE(ObjectiveSetup, 56);

/* the cameras of a level: 52 bytes for each way of a camera, and the places along them, 44 bytes; sub_C5C40 */
typedef struct CameraSetup {
    int   name;                 /* 0x00 of its places, -1 none */
    int   key;                  /* 0x04 CameraDef.key; -1: the same as name */
    int   filter;               /* 0x08 for sub_6B100 */
    int   unk0C[6];
    int   type, unk28, unk2C, flags;        /* 0x24 */
} CameraSetup;
ASSERT_SIZE(CameraSetup, 52);
typedef struct CameraPoint { int name; Vec3 pos, dir, target; float fov; } CameraPoint;     /* no direction: looks at target */
ASSERT_SIZE(CameraPoint, 44);

/* what one of the four players or teams of a mission has to reach, 24 bytes, sub_33CA90 */
typedef struct MissionGoal {
    int   reached;              /* 0x00 */
    int   used;                 /* 0x04 */
    int   texts0, texts1;       /* 0x08 all objectives of the kinds 0 and 1 have to be done: EditorGroup.unk7C */
    int   all;                  /* 0x10 all of its conditions, or one of them */
    int   unk14;
} MissionGoal;

/* Layout of a level in the current mode: sub_6A850(level), kept in dword_74C36C. 340 bytes: sub_240590 clears 0x55 words.
   Earlier names: Level, StageDef, Stage, LevelDef, Setup lists. */
typedef struct LevelSetup {
    int   unk00;
    int   botSet;               /* 0x04 */
    int   chrSet;               /* 0x08 index into dword_53D2D0, -1 none; an edited map has MapHeader.weaponSet here, sub_240C50 */
    PropSetup *props;           /* 0x0C */
    int   numProps;             /* 0x10 */
    PickupSetup *pickups;       /* 0x14 */
    int   numPickups;
    struct DoorSetup *doors;    /* 0x1C 108 bytes each */
    int   numDoors;
    StartSetup *starts;         /* 0x24 */
    int   numStarts;
    ChrDef *bots;               /* 0x2C sub_25F830 */
    int   numBots;              /* 0x30 */
    PatrolRoute *patrolRoutes;  /* 0x34 by ChrDef.patrolRoute, sub_26D6D0 */
    int   numPatrolRoutes;      /* 0x38 */
    ChrSetup *chrs;             /* 0x3C */
    int   numChrs;              /* 0x40 */
    CameraSetup *cameras;       /* 0x44 */
    int   numCameras;
    CameraPoint *cameraPoints;  /* 0x4C */
    int   numCameraPoints;
    FlyPathSetup *flyPaths;     /* 0x54 sub_379730 */
    int   numFlyPaths;
    FlyPoint *flyPoints;        /* 0x5C of all paths, one after the other */
    int   numFlyPoints;
    struct AreaGroup *areas;    /* 0x64 88 bytes each, levelparts.h */
    int   numAreas;             /* 0x68 */
    void (**updates)(void);     /* 0x6C functions of the level, one is called in each update: sub_15E840 */
    int   numUpdates;           /* 0x70 */
    ChrDef *objectives;         /* 0x74 sub_164010 */
    int   numObjectives;        /* 0x78 */
    Setup24 *unk7C;             /* 0x7C */
    int   numUnk7C;
    UnitSetup *units;           /* 0x84 */
    int   numUnits;
    char  pad8C[8];
    void *weather;              /* 0x94 WeatherDef (weather.h), the first number is MapHeader.weather. Name: TS2 demo (A), sub_119960. With its type here sub_85920 has other code */
    int   numWeather;           /* 0x98 */
    char  pad9C[8];             /* 0x9C the alarms: a pointer to AlarmSetup (24 bytes, levelparts.h) and their number, sub_6D7A0. One member more here and sub_85920 has other code */
    LiftSetup *lifts;           /* 0xA4 */
    int   numLifts;
    Setup76 *unkAC;             /* 0xAC */
    int   numUnkAC;
    char  padB4[8];
    PropSpawnSetup *items;           /* 0xBC */
    int   numItems;             /* 0xC0 */
    char  padC4[8];
    struct Setup200 *unkCC;            /* 0xCC */
    int   numUnkCC;
    ObjectiveSetup *objectiveSetups;            /* 0xD4 */
    int   numObjectiveSetups;   /* 0xD8 */
    Setup64 *unkDC;             /* 0xDC */
    int   numUnkDC;
    SectionSetup *sections;     /* 0xE4 */
    int   numSections;
    struct Rec300Def *unkEC;           /* 0xEC sub_274210 */
    int   numUnkEC;             /* 0xF0 */
    StageRec *recs;             /* 0xF4 */
    int   numRecs;              /* 0xF8 */
    void *unkFC;                /* 0xFC 64 bytes each */
    int   numUnkFC;
    void (*unk104)();
    void (*unk108)(void);       /* 0x108 for the objectives, sub_227B50 */
    void (*unk10C)(void);
    void (*tick)(void);         /* 0x110 called every tick by the objectives, 0x2288B7 */
    char  pad114[4];
    struct ScreenSet *screens;  /* 0x118 h/widget.h, sub_36CD30 */
    char *listFile;             /* 0x11C name of the file with the lists */
    int   song;                 /* 0x120 of the stage */
    int   numGroups;            /* 0x124 mission of an edited map: sub_33AA20, sub_338C40, sub_3392B0 */
    struct EditorGroup *groups; /* 0x128 */
    int   numActions;           /* 0x12C */
    struct EditorAction *actions; /* 0x130 */
    int   numEdObjectives;      /* 0x134 */
    struct EditorObjective *edObjectives; /* 0x138 */
    int   numUnk144;            /* 0x13C */
    int   unk140;
    MissionGoal **goals;        /* 0x144 a list for each kind of game, sub_33AA80 */
    int   unk148;
    int  *unk14C;               /* 0x14C sub_33C9E0 changes the fourth */
    union { int unk150; struct MapInfo *info; };    /* 0x150 text and weapons of an edited map, 400 bytes */
} LevelSetup;
extern LevelSetup dword_78CC00;                             /* that of an edited map */
ASSERT_OFFSET(LevelSetup, bots, 0x2C);
ASSERT_OFFSET(LevelSetup, chrs, 0x3C);
ASSERT_OFFSET(LevelSetup, areas, 0x64);
ASSERT_OFFSET(LevelSetup, objectiveSetups, 0xD4);
ASSERT_OFFSET(LevelSetup, screens, 0x118);
ASSERT_OFFSET(LevelSetup, unkEC, 0xEC);
ASSERT_OFFSET(LevelSetup, objectives, 0x74);
ASSERT_OFFSET(LevelSetup, items, 0xBC);
ASSERT_OFFSET(LevelSetup, recs, 0xF4);
ASSERT_OFFSET(LevelSetup, groups, 0x128);

/* 32 bytes, 18 at dword_78B2E0; sub_25FA10(id) gives the index */
typedef struct AlarmState {     /* an alarm of the level: sub_25FA50 switches it on, sub_2664D0 ends it. Was LevelSlot; name: TS2 demo (A) */
    int   id;                   /* 0x00 */
    int   alarms;               /* 0x04 the ones it passes on, whose characters are told: sub_267FF0 */
    int   setOffBy;             /* 0x08 bit mask of the alarms that set it off: sub_25FAF0 */
    float seconds;              /* 0x0C it stays switched on, -1 for good: sub_2664D0 */
    Prop *prop;                 /* 0x10 */
    int   state;                /* 0x14 0, 1, 2 */
    float time;                 /* 0x18 since it was switched on, sub_2664D0 */
    unsigned int flags;         /* 0x1C unsigned: sub_25FA50 */
} AlarmState;
ASSERT_SIZE(AlarmState, 32);

/* definition of a level action, 180 bytes. Was also PropDef; Command.args in the level scripts. */
typedef struct ActionDef {
    int   unk00;
    int   index;                /* 0x04 */
    int   kind;                 /* 0x08 */
    union { int unk0C; float float0C; };    /* 0x0C parameters, by kind */
    union { int unk10; float float10; };    /* 0x10 */
    union { int target; float float14; };   /* 0x14 name of the prop acted on */
    union { int unk18; float float18; short anim; };    /* 0x18 */
    union { int unk1C; float float1C; };    /* 0x1C */
    Vec3  pos;                  /* 0x20 */
    Vec3  dir;                  /* 0x2C */
    void (*call)();             /* 0x38 gets the Action, for the kinds 4 and 5 the Prop */
    void (*unk3C)();            /* 0x3C gets the prop that the action makes, as its handler 3 */
    int   cond1Kind;            /* 0x40 two conditions, 36 bytes each */
    int   cond1Target;          /* 0x44 */
    int   cond1Param;           /* 0x48 */
    int   unk4C[3];
    int   after;                /* 0x58 name of the action it follows */
    int   afterKind;            /* 0x5C 0 none, 1 when that one is done, 2 at once with it, 3 while it is not done */
    int   hasCond2;             /* 0x60 */
    int   cond2Kind;            /* 0x64 */
    int   cond2Target;          /* 0x68 */
    int   cond2Param;           /* 0x6C */
    int   unk70[3];
    int   tests[2][5];          /* 0x7C a kind and four parameters, sub_2359A0 */
    float unkA4;                /* 0xA4 copied to Action.unk38 */
    float repeat;               /* 0xA8 how often it happens again (a chance per second): sub_237920 */
    int   name;                 /* 0xAC four character id */
    int   flags;                /* 0xB0 1, 2, 4 = difficulty; 0x800000 */
} ActionDef;
ASSERT_SIZE(ActionDef, 180);
ASSERT_OFFSET(ActionDef, cond1Kind, 0x40);
ASSERT_OFFSET(ActionDef, hasCond2, 0x60);
ASSERT_OFFSET(ActionDef, name, 0xAC);

typedef struct Setup200 {       /* 200 bytes, an action as the level has it */
    union {
        ActionDef def;
        struct {
            int   unk00[2];
            int   unk08;        /* 0x08 72: unk0C is the id of a character */
            int   unk0C;
            int   chr;          /* 0x10 its index in LevelSetup.chrs */
            int   unk14[9];
            void (*unk38)();    /* 0x38 a number in the file */
            void (*unk3C)();    /* 0x3C the same */
        };
    };
    int   filter;               /* 0xB4 for sub_6B2B0 */
    int   groups;               /* 0xB8 Action.groups */
    int   save;                 /* 0xBC index into dword_513DC4 */
    int   unkC0[2];
} Setup200;
ASSERT_SIZE(Setup200, 200);

/* running level action, 72 bytes, array at dword_78CD90; the argument of its script function. Was also Trigger (i) and Command (g). */
typedef struct Action {
    ActionDef *def;             /* 0x00 */
    struct Action *waits1;      /* 0x04 the one that the first condition waits for */
    short met1;                 /* 0x08 the first condition is met */
    int   objective1;           /* 0x0C -1 none */
    struct Action *waits2;      /* 0x10 the same of the second */
    short met2;                 /* 0x14 the second one */
    int   objective2;           /* 0x18 */
    int   waiting;              /* 0x1C 1: is started when its model is there */
    int   sound;                /* 0x20 */
    unsigned int prop;          /* 0x24 id */
    struct Action *after;       /* 0x28 the one it follows, ActionDef.after */
    int   triggered;            /* 0x2C */
    int   unk30;                /* 0x30 2 = queued */
    int   done;                 /* 0x34 */
    float unk38;                /* 0x38 */
    int   groups;               /* 0x3C bit mask */
    int   unk40;                /* 0x40 key of a KeyedProp in sub_1FD530 */
    Prop *unk44;                /* 0x44 who caused it, sub_1E80E0; user of a KeyedProp in sub_B8EE0 */
} Action;
ASSERT_SIZE(Action, 72);
ASSERT_OFFSET(Action, groups, 0x3C);

/* A switch, lever or plate, or the seat of a unit: 84 bytes, 20 at 0x7B2780, found by key with sub_B7600. Made by sub_B8FA0.
   Was Rec84, Spawn, ChrRef and Order. The names are guesses from 0xB7600-0xB8FA0. */
typedef struct KeyedProp {
    int   key;                  /* 0x00 four character id, 0 = free */
    int   node;                 /* 0x04 path node, -1 none */
    Prop *prop;                 /* 0x08 */
    int   mode;                 /* 0x0C 0-4, sub_B88D0 */
    int   flags;                /* 0x10 1: sub_1E4D80, sub_1FBD60; 4 it turns, 0x10 a plate that sinks (sub_B8A50) */
    void (*callback)(struct KeyedProp *keyed, Prop *user);      /* 0x14 */
    int   on;                   /* 0x18 0 or 1 */
    Prop *user;                 /* 0x1C */
    float delay;                /* 0x20 seconds */
    union {                     /* 0x24 */
        int target;             /* name of what it works on when > 0; otherwise see list */
        int usedTime;           /* tick, sub_B8C60 */
    };
    float holdOn, holdOff;      /* 0x28 seconds to hold it: while off, and while on (sub_B8C60) */
    union {                     /* 0x30 */
        int  *list;             /* names, -1 at the end */
        Vec3 *dir;              /* way a plate moves, sub_B8A50 */
    };
    int   current;              /* 0x34 index in list, -1 none */
    float time;                 /* 0x38 */
    int   state;                /* 0x3C 0 at rest; 0-3 of a plate */
    float unk40;                /* 0x40 how far a plate sinks */
    float length;               /* 0x44 start value of time */
    float unk48;                /* 0x48 SwitchSetup.range */
    int   weapon;               /* 0x4C Chr.unk094 of the user while he sits in a unit, sub_B76B0 */
    int   unk50;                /* 0x50 from the level record */
} KeyedProp;
ASSERT_SIZE(KeyedProp, 84);
ASSERT_OFFSET(KeyedProp, unk40, 0x40);
ASSERT_OFFSET(KeyedProp, list, 0x30);

/* what sub_B8FA0 makes a KeyedProp from; at least 0x4C bytes, the size is unknown */
typedef struct SwitchSetup {
    int   key;                  /* 0x00 four character id */
    int   filter;               /* 0x04 */
    int   model;                /* 0x08 */
    Vec3  pos, rot;             /* 0x0C */
    int   mode;                 /* 0x24 */
    int   flags;                /* 0x28 0x8000: it starts on */
    void (*callback)(KeyedProp *keyed, Prop *user);     /* 0x2C */
    float range;                /* 0x30 squared, Prop.useDistanceSq */
    int   nodeId;               /* 0x34 0 none */
    int   target;               /* 0x38 */
    float holdOn, holdOff;      /* 0x3C */
    int  *list;                 /* 0x44 */
    int   unk48;
} SwitchSetup;

/* 300 bytes; four and four at dword_74C3B4, found by the character in it with sub_271950 */
typedef struct GroupMember { Chr *chr; int unk04; char unk08[12]; } GroupMember;
typedef struct Rec300 {
    int   id;                   /* 0x00 */
    int   unk04;
    StageRec *rec;              /* 0x08 sub_2740F0 */
    short unk0C;
    short count;                /* 0x0E of item */
    short numTargets;           /* 0x10 */
    short pad12;
    GroupMember item[10];   /* 0x14 byte i of unk08 belongs to target i, sub_271BB0 */
    struct { Prop *prop; int time; } target[10];                /* 0xDC time: when it was last seen */
} Rec300;
ASSERT_OFFSET(Rec300, target, 0xDC);
/* what sub_274210 makes them from, 16 bytes */
typedef struct Rec300Def { int id; int rec; short kind; short numNodes; int unk0C; } Rec300Def;
ASSERT_SIZE(Rec300Def, 16);
ASSERT_SIZE(Rec300, 300);

typedef struct Rec300List { Rec300 a[4]; Rec300 b[4]; int numA, numB, total; } Rec300List;      /* 2412 bytes, allocated as 2416 */

/* what a player had at a checkpoint (sub_25EAD0, sub_25EC70); 568 bytes, array at dword_75F5D0 */
typedef struct Rec568 {
    int   checkpoint;           /* 0x00 */
    int   unk04;                /* 0x04 bit mask of checkpoints */
    float armour;               /* 0x08 */
    float maxArmour;            /* 0x0C */
    int   unk10;                /* 0x10 Chr.unk094 */
    int   unk14;                /* 0x14 Chr.unk09C */
    int   unk18;                /* 0x18 Chr.unk098 */
    int   unk1C;                /* 0x1C Chr.unk0A0 */
    short ammo[44];             /* 0x20 */
    char  unk78[70];            /* 0x78 Chr.unk54C */
    float health, maxHealth;    /* 0xC0 */
    float unkC8;                /* 0xC8 Prop.unk1DC */
    short clips[2][44];         /* 0xCC HeldGun.ammo of both guns */
    char  unk17C[2][88];        /* 0x17C HeldGun.unk90 of both guns */
    int   unk22C;               /* 0x22C mask of the cut-scenes seen */
    int   secondGun;            /* 0x230 */
    float shield;               /* 0x234 */
} Rec568;
ASSERT_OFFSET(Rec568, health, 0xC0);
ASSERT_OFFSET(Rec568, unk22C, 0x22C);
ASSERT_SIZE(Rec568, 568);

/* a prop and the name it was placed under, 8 bytes */
typedef struct NamedObj {
    int   name;
    Prop *prop;
} NamedObj;
ASSERT_SIZE(NamedObj, 8);

/* names of props, sorted by name; 16 bytes, 250 at dword_75DAF0 */
typedef struct NamedProp {
    unsigned int prop;          /* 0x00 id */
    int   name;                 /* 0x04 */
    struct NamedProp *next, *prev;
} NamedProp;
ASSERT_SIZE(NamedProp, 16);

/* section of a level in game mode 3, 168 bytes */
typedef struct Section {
    int   objective;            /* 0x00 */
    int   kind;                 /* 0x04 0 things to destroy, 1, 2 switches, 3 conditions of an edited map */
    unsigned short done;        /* 0x08 a bit for each part that is done, 0x8000 all of it, 0x7C00 a random number; packet 55 */
    unsigned short shown;       /* 0x0A the same as last carried out */
    short unk0C, unk0E;         /* 0x0C how many nodes */
    short nodesA[16], nodesB[16];       /* 0x10, 0x30 from SectionSetup */
    int   numPickups;           /* 0x50 */
    int   pickups[8];           /* 0x54 names, shown when the section begins: sub_2332F0 */
    int   numAreas;             /* 0x74 */
    int   areas[8];             /* 0x78 one of the team has to reach one of them; the number is the room up to 0x98 */
    int   unk98;                /* 0x98 the place is marked */
    Vec3  unk9C;                /* 0x9C a place, d/hud.c */
} Section;
ASSERT_SIZE(Section, 168);
typedef struct SectionList {
    int   count;
    Section sections[8];
    void (*handler)(Section *section, int index, Prop *prop);   /* 0x544 sub_232EA0(); index 15: the whole section */
} SectionList;                  /* 1352 bytes, allocated as 1360 */
ASSERT_SIZE(SectionList, 1352);

typedef struct GroupLink { unsigned int prop; struct GroupLink *next; } GroupLink;     /* 250 at dword_75D320 */
typedef struct PropGroup { int name; GroupLink *first; } PropGroup;                    /* 150 at dword_75CE68 */
ASSERT_SIZE(GroupLink, 8);
ASSERT_SIZE(PropGroup, 8);

/* actor of a cutscene, 44 bytes */

typedef struct Clock Cutscene;  /* game.h */

/* something that happens while a cut-scene runs, sub_2581C0 */
typedef struct CutsceneEffect {
    int   kind;                 /* 0x00 0 to 9 */
    int   actors[5];            /* 0x04 numbers of actors; kinds 5 and 6 use all five, -1 none */
    float start;                /* 0x18 frame */
    int   every;                /* 0x1C frames between two of the same, 0 only once */
    float end;                  /* 0x20 frame */
    Vec3  pos;                  /* 0x24 */
    int   unk30[3];
    int   type;                 /* 0x3C type for sub_EA9C0 or sub_EFBD0 */
    int  *frames;               /* 0x40 kind 4: the single frames */
    int   numFrames;            /* 0x44 */
    float seconds;              /* 0x48 */
    int   unk4C;
} CutsceneEffect;
ASSERT_SIZE(CutsceneEffect, 80);

/* the effects of the running cut-scene; cleared as a whole */
typedef struct EffectList {
    int   unk00;
    CutsceneEffect *effects;    /* 0x04 */
    int   numEffects;           /* 0x08 */
    int   unk0C[2];
} EffectList;
ASSERT_SIZE(EffectList, 20);
extern EffectList dword_6F73B8;
extern struct Subtitle *dword_7BB204;                       /* the texts of the running cut-scene, src/b/cutscene.c */
extern int dword_6F73CC;                                    /* how many */

typedef struct ObjTargets {     /* 124 bytes */
    int   none;                 /* 0x00 marks a free slot of model[] */
    int   model[10];            /* 0x04 */
    int   count[10];            /* 0x2C props found per model */
    Prop *prop[10];             /* 0x54 grouped by model */
} ObjTargets;

typedef struct Objective {      /* 76 bytes */
    unsigned short number;      /* 0x00 */
    unsigned short text[3];     /* 0x02 */
    unsigned char type;         /* 0x08 2 = not announced */
    unsigned char flags;        /* 0x09 1 = has progress, 2 */
    unsigned char unk0A;        /* 0x0A saved at a checkpoint */
    unsigned char state;        /* 0x0B */
    ObjTargets *targets;        /* 0x0C */
    int   list10[5];            /* 0x10 ends with -1 */
    short unk24, unk26;         /* 0x24 */
    unsigned short unk28;       /* 0x28 0xFFFF at first */
    short unk2A;                /* 0x2A */
    int   progress, goal;       /* 0x2C */
    int   unk34;                /* 0x34 tick */
    void (*unk38)(void);        /* 0x38 when it is reached */
    void (*unk3C)(struct Objective *objective, int event);      /* 0x3C */
    int (*getProgress)(void);   /* 0x40 */
    int (*getGoal)(void);       /* 0x44 */
    unsigned char unk48;        /* 0x48 */
    char  pad49[3];
} Objective;
ASSERT_SIZE(Objective, 76);

/* frame of the camera track, 64 bytes */
typedef struct CsCamera {
    Quat  rot;                  /* 0x00 */
    Vec3  pos;                  /* 0x10 */
    int   unk1C;
    float unk20, unk24;         /* 0x20 */
    int   unk28, unk2C, unk30;  /* 0x28 */
    int   unk34;
    int   flags[2];             /* 0x38 bits, asked for by number: sub_6F3E0 */
} CsCamera;
ASSERT_SIZE(CsCamera, 64);

/* files of a cut-scene, 36 bytes */
typedef struct CutsceneFiles {
    int   stage;                /* 0x00 level number (b/game.c) */
    char *stream;               /* 0x04 folder of the streams */
    int   unk08[3];
    char *name;                 /* 0x14 */
    int   unk18;
    int   unk1C[2];
} CutsceneFiles;
ASSERT_SIZE(CutsceneFiles, 36);
extern CutsceneFiles dword_51FC30[20];

extern int dword_78CEC8;                                    /* number of objectives */
extern Objective *dword_78CECC;                             /* by number */
void sub_B3B20(UnitSetup *setup);

LevelSetup *sub_6A850(int level);                           /* the layout for the current mode */
LevelSetup *sub_6A7B0(int level);                           /* the layout for all modes but story */
Rec300 *sub_271950(Chr *chr);                               /* the one the character belongs to */
Rec300 *sub_271A40(int id);
StageRec *sub_2719F0(int id);
LevelInfo *sub_64D90(int level);                            /* 0 when the level is not in the table */
int sub_2273C0(int objective);
void sub_2274C0(int objective, float delay);
int sub_234270(Action *action);
int sub_234290(int name);
int sub_25FA10(int id);
void sub_25FA50(int slot, int event, Prop *prop);
void sub_25FAF0(int mask);
int sub_9CC40(int node);
KeyedProp *sub_B7600(int key);
void sub_163830(int objective);
void sub_27E940(Prop *prop, int name);
void sub_27E960(Prop *prop, int name);
void sub_282FF0(Prop *prop, int what, float seconds);

extern LevelInfo word_4D1AC0[13];
extern NamedObj dword_7A2960[55];
extern NamedObj dword_7A2C60[20];                           /* pick-ups */
extern SectionList *dword_74C3B0;
extern Rec300List *dword_74C3B4;                            /* only when byte_7DE402 > 0 */
extern ChrSet dword_53D2D0[39];
Prop *sub_6C740(PropSetup *setup, int index, int keep);     /* make it */
int sub_6BF10(int kind, int n);
extern int *dword_74C510, *dword_74C514;                    /* 360 bytes each, sub_17F780 copies the second to the first */
extern PathNode *g_pathNodes;
extern NodeItems *dword_715F3C;                             /* by path node */
extern PathLink *g_pathLinks;
extern int g_numPathLinks;
extern int (*dword_7161C0)(PropSpawnSetup *);
extern AlarmState dword_78B2E0[18];
extern Rec568 *dword_75F5D0;
extern ArcadeStage dword_4D2388[17];
extern Cheat dword_4FCC80[13];
int sub_9BCF0(Vec3 *pos, float radius);                     /* index of the nearest path node at least radius away, -1 none */
void sub_257DC0(Cutscene *scene, CutsceneEffect *effect, int actor, int part, Vec3 *pos, Vec3 *dir);

void sub_228C50(Vec3 *pos);                                 /* 50 points */
extern LevelSetup *dword_74C36C;                            /* the level's, in the current mode */
void sub_6B060(Prop *prop, PropSetup *setup);
Vec3 *sub_877C0(int, int);
Stage *stageGetCurrent(void);

void sub_6B4E0(unsigned int groups);
RouteStep *sub_26D690(Prop *prop, RouteStep *steps);      /* the step after the current one */
void sub_26D6D0(Prop *prop, RouteStep *steps);             /* choose the step whose path node is nearest */

int sub_6A590(void);
int *sub_6BB90(int checkpoint, int player);
void sub_6D0B0(void);
int sub_9A4C0(int anim);
int pathGetNodeNum(PathNode *n);
void pathEnableLink(int link);
int sub_9C590(int);
PathNode *sub_9CCA0(int index);
int sub_9D4A0(PathNode *n);
void loadStageSet(int stage);
void sub_158DB0(Prop *prop, int);
void sub_1594E0(Prop *prop);
Prop *sub_15A540(Prop *prop, Prop *target, int);
void sub_15B1B0(Prop *prop, int state);
void sub_15BCC0(Prop *obj);
int sub_15C310(Prop *prop, int event, int c, int d);
void sub_15CD00(Prop *prop);
void sub_15DDA0(Prop *prop);
int sub_15E120(Chr *chr, int);
void sub_15E4F0(void);
int sub_15FE00(Prop *prop, int);
int sub_160E80(int mask);
int sub_161730(Prop *prop, Vec3 *pos, float);
void sub_1622C0(int i);
float sub_1EB980(void);
void sub_20BC60(Prop *);
int sub_227400(int objective);
void sub_227650(int objective, float delay);
Action *actionFind(int name);
void actionStartByName(int name);
void propSetName(int name, Prop *p);
void sub_242CE0(Prop *p, Vec3 *out);
int sub_244B20(Prop *p, Prop *target, int, int);
void sub_247F90(Prop *p);
void sub_25A570(int, Camera *);
int sub_25EE60(int i);
void sub_25EEC0(void);
int sub_25F370(int kind, int *need);
int sub_275620(void);
int sub_2776F0(ChrDef *);
Chr *sub_277FE0(void);
int sub_278040(Chr *c);
Prop *sub_27BA40(Prop *prop, int);
void sub_2A62C0(void);
void sub_2A8300(int small);
void sub_34C0D0(int *target, int);
void sub_34DD20(int state);
void sub_36CD30(void);
void sub_3708F0(Prop *, int);

void *cutsceneGetInfo(void);
int sub_9D830(int node, int *list, int *links, int max, int, int);
int sub_9D9E0(int node, int *list, int max, int, int);
extern StageSetA off_5149A8[68];
StageSetA *stageGetSetA(void);
StageSetB *stageGetSetB(void);
CsCamera *sub_606E0(int frame);
Section *sub_232150(void);                                  /* the section being played, only in mode 3 */
void sub_258870(ControlMap *map);
void sub_2588B0(int layout, ControlMap *map);

PathLink *sub_9D740(PathNode *a, PathNode *b);             /* the usable link between them */
PathLink *sub_9D780(PathNode *a, PathNode *b);             /* any link between them */
int sub_1596F0(Prop *prop, int *node, int);                 /* node: the start of the part of Chr from 0x678 on */
int sub_161FD0(Prop *prop);
Prop *sub_227980(int objective, int model, int n);
int sub_243060(void);
int sub_378400(void (*)(void), int);

void sub_B8590(KeyedProp *keyed, Prop *user);
void sub_B86A0(KeyedProp *keyed, Prop *user);
void sub_2022E0(Prop *prop);
void sub_207590(Prop **prop);
void sub_20D7A0(Prop *prop);
void sub_20E5B0(Prop *prop);
void sub_20E7F0(Prop *prop);

int sub_9C550(int i, int **list);
void sub_164A30(int number);
void sub_2345D0(Prop *);
int sub_2743A0(Prop *p);

extern ObjectiveState *dword_7A2820;                        /* by objective */
extern Alarm dword_7A2D80[20];
extern NamedObj dword_7A2BE0[6];
extern PropGroup dword_75CE68[150];
int sub_6AA50(int);
int sub_6B380(int model);
void sub_164310(int, int, int);
void sub_2276E0(int objective, float delay);
void sub_227710(int objective, float delay);
extern Stage g_stages[88];                                  /* the last has valid 0 and ends the loops, sub_6A590 */
extern PathNode *g_pathTempNodes;
extern int dword_75CE60;                                    /* groups and links in use */
extern int dword_75CE64;
extern NamedProp *dword_75D318;                             /* sorted by name */
extern GroupLink dword_75D320[250];
extern NamedProp dword_75DAF0[250];
extern int dword_75EA90;
extern int dword_75F5D4;
extern int dword_75F5D8;
extern int dword_78B520;
extern int dword_78CED0;
extern KeyedProp g_rec84[20];
extern int dword_7B6664;                                    /* number of path nodes */
PathNode *pathFindPickupNode(int index);
extern PathNode *g_pathPickupNodes;
void sub_15BCA0(Prop *prop);
int sub_161630(Prop *prop, Vec3 *pos, float minDot);
void sub_2345B0(KeyedProp *keyed, Prop *user);
extern int dword_6D6128;
extern int dword_75C028;
extern int dword_75C02C;
extern int dword_75EAE0;
extern int dword_75EAE4;
extern int dword_75EAEC;
extern int dword_75EAF0;
extern float dword_78B204;
extern int dword_78B210;
extern int dword_78B234;
extern int *dword_78B240;                                   /* 400 bytes */
extern int dword_78B250;
extern int dword_78B2CC;
extern int dword_78B600;
extern int dword_78B850;
extern float dword_78DF44;
int sub_15C3D0(Prop *prop);
void sub_2378C0(unsigned int groups);
void sub_2382A0(void);
int sub_6BC00(void);
int sub_15D500(Prop *prop, int node);
void sub_160F00(int mask);
int sub_1CEBA0(void);
int sub_2B4870(Prop *prop);
void sub_36CFB0(void);
extern float dword_715F44;
extern float dword_715F48;
extern int dword_75F5E0;
extern char *dword_75F5E8;                                  /* the boss of level 14, 0x2E04 bytes */
extern int dword_78B220;
void sub_6BC50(int n, int *type, int *look);
void pathDisableLink(int link);
int sub_9C0E0(Vec3 *pos, int room, float);
int sub_9D7C0(int a, int b);
void sub_15C560(void);
void sub_2338D0(void);
extern int dword_50025C;
extern int unk_75BCE8;

/* the prop of model 886 and what goes with it, 112 bytes; the character of j/chrscript26.c hangs below it. Cleared as a whole by sub_1F4E00 */
typedef struct Hanger {
    Prop *prop;                 /* 0x00 */
    Vec3  pos;                  /* 0x04 */
    Vec3  speed;                /* 0x10 */
    char  pad1C[0x24];
    Vec3  thrust;               /* 0x40 */
    int   unk4C;
    int   unk50;
    struct Emitter *emitter;    /* 0x54 */
    int   nextPod;              /* 0x58 which of the two fires next */
    float reload;               /* 0x5C seconds until the next shot */
    float speedX, speedZ;       /* 0x60 of the swing (guess) */
    float angleX, angleZ;       /* 0x68 radians */
} Hanger;
ASSERT_SIZE(Hanger, 112);
extern Hanger unk_78F000;
int sub_6B100(int filter);
extern int dword_5202B8[39][4];                               /* animations of patrols: not small, small */
int sub_26CC80(Prop *prop);
int sub_26CD50(Prop *prop);
void sub_26D8B0(Prop *prop, Prop *target);
int sub_26E100(Prop *prop, RouteStep *steps);
void sub_26EFC0(Prop *prop);
int sub_159300(Prop *prop, float heading, int);
void sub_15BE70(Prop *prop);
float sub_2661F0(Vec3 *from, Vec3 *to, float heading);
float sub_59D50(void *p);
int sub_59D90(void *p, int a);
int sub_613D0(int anim, unsigned short flags, int n);
void sub_5BA40(Prop *prop, float, int, float, float, float);
int sub_2743D0(int team);
int sub_2735A0(Prop *prop, StageRec *rec);
StageRec *sub_272430(Chr *chr);
Prop *sub_271BB0(Prop *prop, int);
extern Prop *dword_7DE324;
extern Prop *dword_7A2C0C;                                  /* dword_7A2BE0[5].prop once more, used by nobody: without this line sub_15E4F0 and sub_1A2470 have other code */
int sub_275BB0(Chr *chr);
void sub_2275F0(int objective);
#endif
