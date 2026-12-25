#ifndef EDITOR_H
#define EDITOR_H
/* Map maker. A map is a list of tiles on a 40 x 40 x 6 grid, each with a list of placed items; missions are objects,
   objectives, actions and groups. Merged from m/map.h, m/editor.h and l/mapmaker.h. */
#include "types.h"
#include "profile.h"
#include "menu.h"

#define EDITOR_LEVEL 102
#define MAP_W 40
#define MAP_D 40
#define MAP_H 6
#define MAP_CELLS (MAP_W * MAP_D * MAP_H)
#define MAP_MAX_TILES 1024
#define MAP_MAX_ITEMS 530

/* a side by which a tile joins another one, 6 bytes; sub_3162E0, sub_3163D0 */
typedef struct TileLink {
    unsigned char kind;         /* 0x00 5 up, 6 down: a guess */
    unsigned char unk01, unk02;
    unsigned char level;        /* 0x03 */
    unsigned char side;         /* 0x04 */
    unsigned char unk05;
} TileLink;
ASSERT_SIZE(TileLink, 6);

struct MapTile;
/* one of the 45 tile shapes, 320 bytes; the game builds the three other rotations */
typedef struct TileShape {
    int   type;                 /* 0x00 index in the tile table */
    int   unk04;
    int   unk08;
    int (*unk0C)(struct MapTile *tile, int tileSet);     /* 0x0C sub_3006C0 */
    unsigned char unk10, unk11; /* 0x10 */
    unsigned char flags;        /* 0x12 */
    unsigned char unk13;
    int   width;                /* 0x14 in cells */
    int   depth;                /* 0x18 */
    int   height;               /* 0x1C */
    int  *cells[4];             /* 0x20 one layer of cells per level */
    int   cost[5];              /* 0x30 0 to 2: what it adds to the three limits of a map, sub_2FA720; 4: the memory it needs, sub_2FA060 (guesses). One array: with a member more
                                   sub_1A2470 has other code */
    int   numLinks;             /* 0x44 */
    TileLink links[32];         /* 0x48 */
    int   numParts;             /* 0x108 */
    struct TilePart { int unk00, kind; } part[6];       /* 0x10C */
    struct TileShape *rotated;  /* 0x13C the shape turned by 90 degrees */
} TileShape;

ASSERT_SIZE(TileShape, 320);
ASSERT_OFFSET(TileShape, rotated, 0x13C);
ASSERT_OFFSET(TileShape, numParts, 0x108);

typedef struct ItemPos { short x, y, z; } ItemPos;

/* 60 bytes */
typedef struct MapItem {
    int   type;                 /* 0x00 -1 = unused */
    int   variant;              /* 0x04 */
    int   unk08;
    ItemPos pos;                /* 0x0C */
    struct MapItem *next;       /* 0x14 */
    union {                     /* 0x18 */
        char  text[32];         /* sub_322260 */
        int   setting[8];       /* by kind of item */
        float settingF[2];      /* kinds 27, 28 and 29: sub_316D80. Kinds 50 to 55: the range to both sides of unk08 (steps of 45
                                   degrees), [0] and for 53 to 55 [1] times 180 degrees: sub_30D4D0 */
        int   number;           /* of the objective, items 5 and 6: sub_31E490 */
        struct { int unk18[2]; int unk20; };    /* 0x20 from PlacedEntry.unk08, sub_304330 */
    };
    char  drop;                 /* 0x38 height above the ground, sub_2FB930 */
    char  pad39[3];
} MapItem;

ASSERT_SIZE(MapItem, 60);
ASSERT_OFFSET(MapItem, drop, 0x38);

/* lighting of a tile, 20 bytes */
typedef struct TileLight {
    unsigned char colour;       /* 0x00 */
    char  flags;                /* 0x01 */
    int   unk04;
    int   unk08;
    float unk0C;
    float unk10;                /* 0x10 0-1 */
} TileLight;

ASSERT_SIZE(TileLight, 20);

/* 72 bytes */
typedef struct MapTile {
    float x, y, z;              /* 0x00 */
    int   rot;                  /* 0x0C 0-3 */
    int   type;                 /* 0x10 */
    union {                     /* 0x14 */
        char  flags;
        struct { unsigned char unk14_0 : 1, selected : 1, marked : 1; };
    };
    char  pad15[3];
    TileLight light;            /* 0x18 */
    TileShape *shape[4];        /* 0x2C one per rotation */
    MapItem *items;             /* 0x3C */
    struct MapTile *next;       /* 0x40 */
    int   unk44;                /* 0x44 */
} MapTile;

ASSERT_SIZE(MapTile, 72);
ASSERT_OFFSET(MapTile, light, 0x18);
ASSERT_OFFSET(MapTile, items, 0x3C);

typedef struct ObjectTarget { MapTile *tile; ItemPos pos; short pad0A; int unk0C; } ObjectTarget;   /* 16 bytes */

/* object of the edited map, 228 bytes. l/mapmaker.h called it Objective. */
typedef struct EditorObject {
    char  name[32];             /* 0x00 sub_337D80 */
    int   unk20;                /* 0x20 colour or look of the name, passed to sub_7D560 like EditorGroup.unk78: 0x328EDE */
    int   unk24;                /* 0x24 SavedObject.index; this one and those up to 0x4C go to the map file and back, sub_3006C0, sub_301A90 */
    int   unk28;                /* 0x28 */
    int   unk2C, unk30;         /* 0x2C */
    int   kind;                 /* 0x34 */
    int   unk38, unk3C, unk40, unk44, unk48, unk4C;     /* 0x38 */
    char  pad50[4];
    int   direction;            /* 0x54 0-7, sub_303B10 */
    int   numTargets;           /* 0x58 */
    int   unk5C;                /* 0x5C */
    int   type;                 /* 0x60 index into dword_52CE00 */
    ObjectTarget target[8];     /* 0x64 */
} EditorObject;
ASSERT_SIZE(EditorObject, 228);
ASSERT_OFFSET(EditorObject, target, 0x64);

/* 180 bytes; a condition or action of a mission script */
typedef struct EditorAction {
    int   category;             /* 0x00 0 at most 30, 1 and 2 at most 50 */
    int   type;                 /* 0x04 */
    int   verb;                 /* 0x08 */
    short group;                /* 0x0C */
    short target;               /* 0x0E */
    int   unk10;                /* 0x10 60, 10 or 1 at first, sub_3208F0 */
    char  pad14[4];
    unsigned char unk18;        /* 0x18 */
    int   unk1C;                /* 0x1C */
    char  name[64];             /* 0x20 sub_337BD0 */
    char  text[64];             /* 0x60 */
    int   unkA0;                /* 0xA0 */
    int   objective;            /* 0xA4 */
    int   unkA8;                /* 0xA8 */
    int   unkAC;                /* 0xAC */
    unsigned char users;        /* 0xB0 one bit per user */
    char  padB1[3];
} EditorAction;

ASSERT_SIZE(EditorAction, 180);
ASSERT_OFFSET(EditorAction, objective, 0xA4);

/* the conditions of an objective, 60 bytes, passed by address: objectiveStartsWith */
typedef struct ObjectiveConditions {
    int   unk00;
    int   count;                /* 0x04 */
    int   actions[10];          /* 0x08 index into Editor.actions */
    unsigned char unk30[12];    /* 0x30 0-3, one for each: sub_31F7D0 */
} ObjectiveConditions;
ASSERT_SIZE(ObjectiveConditions, 60);

/* 544 bytes */
typedef struct EditorObjective {
    int   action;               /* 0x000 */
    unsigned char type;         /* 0x004 index into unk_52E8C0 */
    char  pad005[3];
    int   unk008;               /* 0x008 65000 and above: not in the script, sub_33AA80 */
    char  pad00C[0x40];
    ObjectiveConditions conditions; /* 0x04C */
    int   numResults;           /* 0x088 */
    int   results[50];          /* 0x08C index into Editor.actions; sub_321EF0, sub_323220 */
    int   unk154[50];           /* 0x154 one for each result */
    int   unk21C;               /* 0x21C */
} EditorObjective;

ASSERT_SIZE(EditorObjective, 544);
ASSERT_OFFSET(EditorObjective, conditions, 0x4C);
ASSERT_OFFSET(EditorObjective, results, 0x8C);
ASSERT_OFFSET(EditorObjective, unk21C, 0x21C);

typedef struct GroupTile { MapTile *tile; int unk04; } GroupTile;
typedef struct GroupTiles { GroupTile tile[10]; int count; } GroupTiles;
typedef struct GroupTiles3 { int count; GroupTile tile[9]; } GroupTiles3;      /* the same for kind 3, sub_2F9650; the length is what fits */

/* a group of tiles, items or objects that scripts refer to; 140 bytes. l/mapmaker.h called it Action. */
typedef struct EditorGroup {
    char  name[32];             /* 0x00 sub_337BD0 */
    union {                     /* 0x20 */
        int   amount;           /* kind 3 */
        GroupTiles tiles;       /* kind 10; the count is at 0x70 */
        GroupTiles3 tiles3;     /* kind 3; its count is amount */
        int   hasText[3];       /* kinds with texts: one for each of the buffers 0x778D40, 0x778D80, 0x778DC0, sub_3256E0 */
    };
    short index;                /* 0x74 */
    unsigned char count;        /* 0x76 */
    char  pad77;
    int   unk78;                /* 0x78 1 at first */
    int   unk7C;                /* 0x7C 0, 1, -1 = none: sub_31DDA0, sub_31E060 */
    int   kind;                 /* 0x80 */
    int   item;                 /* 0x84 */
    int   unk88;
} EditorGroup;
ASSERT_SIZE(EditorGroup, 140);
ASSERT_OFFSET(EditorGroup, index, 0x74);
ASSERT_OFFSET(EditorGroup, kind, 0x80);

/* text and options per group kind, 76 bytes */
typedef struct GroupKind {
    int   text;                 /* 0x00 */
    int   unk04[2];
    int   text2;                /* 0x0C */
    int   conditionVerbs;       /* 0x10 one bit for each verb, and the first choice */
    int   conditionVerb;
    int   resultVerbs;          /* 0x18 the same for results */
    int   resultVerb;
    int   flags;                /* 0x20 2, 0x100 */
    int   help;                 /* 0x24 text of the line */
    int (*size)(int kind, int n); /* 0x28 bytes in the map file, sub_32A230 */
    int (*allowed)(int kind);   /* 0x2C */
    int (*unk30)(EditorAction *action); /* 0x30 a count */
    void (*update)(EditorAction *action, EditorGroup *groups, EditorObject *objects); /* 0x34 sub_321B80, sub_325230 */
    int (*unk38)(EditorAction *action); /* 0x38 flags */
    int (*unk3C)(void);         /* 0x3C sub_3226C0 */
    int   max;                  /* 0x40 */
    int   fullText;             /* 0x44 */
    int   unk48;                /* 0x48 its entries have texts, sub_338040 */
} GroupKind;
ASSERT_SIZE(GroupKind, 76);
ASSERT_OFFSET(GroupKind, update, 0x34);
ASSERT_OFFSET(GroupKind, unk48, 0x48);

/* things placed on the map, sorted in three kinds; m/editor.h saw the entries as one array of zones */
typedef struct PlacedEntry {    /* 12 bytes */
    short x, y, z;              /* 0x00 sub_2F9440 */
    unsigned char unk06, kind, unk08, unk09;
    short id;                   /* 0x0A */
} PlacedEntry;
typedef struct PlacedList {     /* 2048 bytes */
    unsigned short count[3];
    unsigned short total;       /* 0x06 */
    PlacedEntry entry[169];     /* 0x08 */
    int   unk7F4[3];
} PlacedList;
ASSERT_SIZE(PlacedEntry, 12);
ASSERT_SIZE(PlacedList, 0x800);

typedef struct MenuGroup { int text; int *items; int count; } MenuGroup;       /* a group of items in the menus of the map maker, 12 bytes */


/* 24 bytes, sub_31DE40 */
typedef struct EditorUser {
    int   unk00, unk04;
    int   unk08[3];
    unsigned char flags;        /* 0x14 */
} EditorUser;
ASSERT_SIZE(EditorUser, 24);

/* what dword_7844A8 points to */
typedef struct Editor {
    char  text[0x200];          /* 0x00000 */
    int   gameMode;             /* 0x00200 0 = multiplayer, 1 = story */
    int   tileSet;              /* 0x00204 */
    int   unk00208;             /* 0x00208 compared with dword_78402C in sub_313310 */
    int   unk0020C;             /* 0x0020C sub_321F50 */
    int   unk00210, unk00214, unk00218, unk0021C, unk00220, weather;     /* 0x00224 MapHeader.weather */
    int   unk00228;             /* 0x00228 MapHeader.unk242 */
    float unk0022C;             /* 0x0022C */
    int   unk00230;             /* 0x00230 */
    int   soundOn;              /* 0x00234 */
    int   flags;                /* 0x00238 0x20 = message already shown */
    int   unk0023C;
    int   previewFloor;         /* 0x00240 floor of the preview, sub_306460 */
    int   unk00244;             /* 0x00244 */
    int   mission;              /* 0x00248 */
    int   unk0024C;
    int   prevScreen;           /* 0x00250 the screen before */
    int   screen;               /* 0x00254 */
    int   unk00258;
    int   flags2;               /* 0x0025C */
    float unk00260;             /* 0x00260 counts to 0 by 3 per second, sub_306460 */
    int   floor;                /* 0x00264 */
    int   unk00268;             /* 0x00268 */
    int   unk0026C;             /* 0x0026C height at which the held tiles do not fit, sub_306460 */
    float used;                 /* 0x00270 share of the limits that the map uses, sub_2FA720 */
    float heldUsed;             /* 0x00274 the same for the held tiles */
    int   memory;               /* 0x00278 of both */
    int   step;                 /* 0x0027C of the start-up, sub_2FC200 */
    int   numObjects;           /* 0x00280 */
    int   unk00284;             /* 0x00284 */
    EditorObject objects[50];   /* 0x00288 */
    short curObject;            /* 0x02F10 -1 = none */
    short curSlot;              /* 0x02F12 */
    char  pad02F14[4];
    MapTile *selTile;           /* 0x02F18 */
    MapItem *selItem;           /* 0x02F1C */
    int   selObject;            /* 0x02F20 */
    char  pad02F24[4];
    ItemPos selPos;             /* 0x02F28 place inside the selected tile */
    short x, y;                 /* 0x02F2E */
    char  pad02F32[2];
    MapItem newItem;            /* 0x02F34 item to place, type -1 = none */
    MapTile *linkTile;          /* 0x02F70 tile and link under the cursor when an entry is placed, sub_304330 */
    int   link;
    int   selZone;              /* 0x02F78 selected entry of the first list */
    MapTile *held;              /* 0x02F7C tiles being placed */
    MapTile *hoverTile;         /* 0x02F80 */
    float heldX, heldY;         /* 0x02F84 cursor on the screen where the held tiles are put down, sub_3037A0 (names are guesses) */
    char  pad02F8C[8];
    float cursorX, cursorY;     /* 0x02F94 */
    int   numSelected;          /* 0x02F9C */
    int   unk02FA0[50];         /* 0x02FA0 sub_2F9E90 */
    PlacedList list[2];         /* 0x03068 */
    union { int unk04068[29]; struct Prop *setModels[29]; };             /* 0x04068 */
    union { int unk040DC[29]; struct Prop *setModels2[29]; };            /* 0x040DC */
    struct Prop *previewProp;   /* 0x04150 the item in the preview, and a second part of it (items 70 and 71): sub_3170A0 */
    struct Prop *previewProp2;
    struct Prop *linkModels[32];        /* 0x04158 the links of the tile that is shown */
    int   objectivesUsed;       /* 0x041D8 at most 10, sub_321E60 */
    unsigned char unk041DC;     /* 0x041DC a count, sub_321C00 clears it */
    char  pad041DD[3];
    int   numObjectives;        /* 0x041E0 */
    EditorObjective objectives[30]; /* 0x041E4 */
    int   numActions;           /* 0x081A4 */
    EditorAction actions[130];  /* 0x081A8 */
    int   numGroups;            /* 0x0DD10 */
    EditorGroup groups[100];    /* 0x0DD14 sub_321C00 clears 14000 bytes */
    EditorUser user[2][4];      /* 0x113C4 */
    int   unk11484;
    int   unk11488[100];        /* 0x11488 */
    EditorAction actionCopy;    /* 0x11618 sub_322540 */
    EditorGroup groupCopy;      /* 0x116CC */
    EditorObject objectCopy;    /* 0x11758 */
    Score score;                /* 0x1183C */
    signed char helpState;      /* 0x11854 */
    char  pad11855[3];
    EditorAction *editAction;   /* 0x11858 */
    int   state;                /* 0x1185C -1 = none */
    WeaponSet weapons;          /* 0x11860 */
    IdSet characters;           /* 0x11904 */
} Editor;
ASSERT_SIZE(Editor, 72008);
ASSERT_OFFSET(Editor, flags, 0x238);
ASSERT_OFFSET(Editor, objects, 0x288);
ASSERT_OFFSET(Editor, newItem, 0x2F34);
ASSERT_OFFSET(Editor, selZone, 0x2F78);
ASSERT_OFFSET(Editor, list, 0x3068);
ASSERT_OFFSET(Editor, numObjectives, 0x41E0);
ASSERT_OFFSET(Editor, groups, 0xDD14);
ASSERT_OFFSET(Editor, objectivesUsed, 0x41D8);
ASSERT_OFFSET(Editor, actionCopy, 0x11618);
ASSERT_OFFSET(Editor, objectCopy, 0x11758);
ASSERT_OFFSET(Editor, helpState, 0x11854);
ASSERT_OFFSET(Editor, characters, 0x11904);

/* look of an item in one tile set, 28 bytes */
typedef struct ItemVariant {
    int   unk00;                /* 0x00 */
    int   unk04;
    unsigned char flags;        /* 0x08 1, 2 */
    int   unk0C;
    float unk10[2];             /* 0x10 for the view of the preview, sub_32D950 */
    int   unk18;
} ItemVariant;
ASSERT_SIZE(ItemVariant, 28);

/* everything that can be placed: 80 entries of 196 bytes at word_524F58 */
typedef struct ItemDef {
    short text;                 /* 0x00 */
    short category;             /* 0x02 */
    int   unk04, unk08;
    ItemVariant variant[6];     /* 0x0C one for each tile set when flags & 4 */
    int   model;                /* 0xB4 */
    int   flags;                /* 0xB8 0x400 is tested in sub_315D20 */
    int   help;                 /* 0xBC text id */
    int   unkC0;
} ItemDef;
ASSERT_SIZE(ItemDef, 196);
ASSERT_OFFSET(ItemDef, model, 0xB4);

typedef struct SavedWeapons {   /* 42 bytes */
    unsigned char count;
    char  pad01;
    struct { short weapon; char pad02; signed char ammo; } slot[10];
} SavedWeapons;
ASSERT_SIZE(SavedWeapons, 42);

#define MAP_CHUNK_HEADER 0xC77668
/* chunk MAP_CHUNK_HEADER of a map file, sub_32A5B0(map, tag), 988 bytes. Was LevelSettings and SavedSets. */
typedef struct MapHeader {
    int   lacks;                /* 0x00 what the map lacks, sub_2FDB40 */
    int   numTiles;             /* 0x04 */
    char  unk08;                /* 0x08 */
    char  pad09;
    unsigned short tileSet;     /* 0x0A */
    unsigned char unk0C;        /* 0x0C dword_78402C */
    char  pad0D;
    short song;                 /* 0x0E */
    short unk10;                /* 0x10 Editor.unk00220 */
    unsigned char weather;      /* 0x12 Editor.weather: 0 none, 1 and 2 rain, 3 snow, by dword_5196DC. Name: TS2 demo (A) */
    char  pad13;
    short weaponSet;            /* 0x14 12 and up: the map's own set below */
    SavedWeapons weapons;       /* 0x16 */
    short itemSet;              /* 0x40 */
    SavedIds characters;        /* 0x42 */
    char  name[32];             /* 0x62 */
    char  text[224], text2[224]; /* 0x82 a description and a briefing? sub_337A50 fills all three from the localised text */
    char  unk242;               /* 0x242 Editor.unk00228, signed: sub_301A90 */
    char  pad243;
    int   flags;                /* 0x244 */
    int   size;                 /* 0x248 offset of the end of the chunks */
    int   unk24C[100];          /* 0x24C Editor.unk11488 */
} MapHeader;
ASSERT_SIZE(MapHeader, 988);
ASSERT_OFFSET(MapHeader, flags, 0x244);
ASSERT_OFFSET(MapHeader, weapons, 0x16);
ASSERT_OFFSET(MapHeader, characters, 0x42);

/* view of the map maker, 32 bytes */
/* one screen of the map maker, 24 bytes, by Editor.screen */
typedef struct EditorScreen {
    int   name;                 /* 0x00 text */
    int   unk04;
    int   help;                 /* 0x08 */
    void (*enter)(void);        /* 0x0C */
    void (*leave)(void);        /* 0x10 */
    int  (*changed)(void);      /* 0x14 */
} EditorScreen;
ASSERT_SIZE(EditorScreen, 24);
extern EditorScreen dword_52CD78[];

typedef struct MapView { float unk00[7]; int floor; } MapView;
ASSERT_SIZE(MapView, 32);

/* a map found on the hard disk or a memory unit, 108 bytes; the one being loaded or saved is byte_765A88 */
typedef struct SavedMap {
    char  name[32];             /* 0x00 */
    char  path[64];             /* 0x20 for sub_25280 */
    int   date;                 /* 0x60 for sub_150460 */
    unsigned short index;       /* 0x64 number of the file, 0-49 */
    unsigned short size;        /* 0x66 */
    char  unk68;
    char  pad69[3];
} SavedMap;
ASSERT_SIZE(SavedMap, 108);
ASSERT_OFFSET(SavedMap, index, 0x64);

/* the maps found; sub_32A860 allocates and clears 5424 bytes */
typedef struct MapList {
    int   unk00;
    int   state;                /* 0x04 */
    int   count;                /* 0x08 */
    SavedMap map[50];           /* 0x0C */
    char  pad1524[12];          /* not seen in use; perhaps only the size rounded up to 16 */
} MapList;
ASSERT_SIZE(MapList, 5424);
ASSERT_OFFSET(MapList, map, 0x0C);

/* story and arcade stages, 88 bytes each: src/m/stageTable.c */
typedef struct StageInfo { int data[15]; } StageInfo;
typedef struct StageDef {
    int   text;                 /* 0x00 */
    int   unk04;
    unsigned short unk08;       /* 0x08 */
    unsigned char unk0A, unk0B, unk0C;
    unsigned char unk0D;        /* 0x0D */
    unsigned char unk0E, pad0F;
    StageInfo unk10;            /* 0x10 */
    int   unk4C, unk50;
    int   unk54;                /* 0x54 */
} StageDef;
ASSERT_SIZE(StageDef, 88);
typedef struct TextValue { int value; int text; } TextValue;

extern StageDef dword_52CF38[6];
extern TextValue dword_52D150[11];
extern MapList *dword_778D38;
extern SavedMap byte_765A88;
extern Editor *dword_7844A8;
extern ItemDef word_524F58[80];
extern MapTile *dword_78400C;           /* tiles in use */
extern int         dword_784034[4];     /* team of each player for the mission, 0 the first */
extern void       *g_mapData;           /* loaded map file */
extern int         dword_784020;        /* game type */
extern int         dword_784024;
extern int         dword_784028;
extern int         dword_78402C;
extern Menu   *dword_7842A8;

void  sub_335840(int panel);
void  sub_3356F0(int panel);

/* shows a help message once */
void  sub_3370A0(int message);
static __inline void showHelp(int message)
{
    if (!(dword_7844A8->flags & 0x20)) {
        sub_3370A0(message);
        dword_7844A8->flags |= 0x20;
    }
}

MapHeader *sub_32A5B0(void *map, int chunk);       /* other chunks need a cast */
WeaponSet *weaponSetGet(void);
void sub_2FB090(Menu *menu);
int sub_2FE0C0(void *map);
void sub_2FE270(void);

extern MapTile *dword_783FFC;                               /* all tiles, 1024 */
extern MapItem *dword_784008;                               /* all items, 530 */
extern MapView dword_7840A0;
extern MapView unk_784080;
int sub_190530(SavedMap *entry, void *map);
MapTile *sub_2FDF20(MapItem *item);                         /* the tile it is on */
MapItem *sub_2FE700(int variant);
MapItem *mapItemFind(MapTile *tile, ItemPos pos, int type);
int sub_314FE0(Menu *menu);
MapTile *sub_3162E0(MapTile *tile, int kind);               /* the tile above (5) or below (6) */

void sub_2FB3C0(Menu *menu);
void sub_300580(void);
int sub_3006C0(void *map, int flags);                        /* the size of the map file */
int sub_301A90(void *map, int flags);
void mapItemFree(MapTile *tile, MapItem *item);
int mapCountItemsOf(int type);
void sub_30CD40(int, int);
int stageUnk08(int i);
int sub_3118D0(void);
int sub_3118E0(int i);
int sub_3118F0(void);
void sub_311930(void);
void sub_3170A0(int item);
void sub_32DBA0(void);
void sub_336640(int save);

char *stageName(int i);
int sub_32A650(void *a, int b);

int sub_31C930(void);
void *sub_31E430(void);
void *sub_3210C0(void);

extern TileShape dword_529510[45];
extern void *off_52CD50[];
extern int dword_52CE00[50];
extern int dword_762F34[15];
extern float dword_783CC0;
extern char byte_783CE0[];
extern int dword_783DC4;
extern float dword_783DD8;
extern char byte_783E00[];
extern int dword_783EE0;
extern TileShape *dword_783F40[45];
extern int dword_784000;
extern int dword_784010;
extern int dword_78407C;
int sub_2F8020(int kind);
int editorObjectColour(int i);
EditorUser *sub_31FD60(unsigned char flag, int *type, int *n);
void sub_325E80(void);
void sub_2FB930(int kind);
MapTile *mapTileAt(float x, float y, float z);
int sub_32A370(int on);
extern float dword_783DD4;
extern char byte_783F00[];
extern float dword_783F20;
void sub_2F9440(MapTile *tile, PlacedList *list);
extern MenuDef off_52EA58[];
MapItem *sub_2FE480(MapTile **owner, int group);
int sub_2FE4E0(int group);
int sub_2FE520(int group);                                  /* is it on the map? */
void sub_2FE570(int group);
void sub_2FF9D0(int id);
void sub_2FFA50(int id);
void sub_2FB0B0(void);
void sub_2FB1F0(ItemPos *pos);
void sub_2FB230(MenuDef *def);
void sub_2FB750(Menu *menu);
int sub_300670(int size);                                   /* is there room for so many bytes in the map file? */
MenuGroup *sub_315D10(void);

/* the groups of items a map can hold, 24 bytes, by ItemDef.category */
typedef struct Colours { int c[64]; } Colours;       /* palette of light colours, 0x783A80 */

typedef struct ItemGroup {
    int   unk00;
    int   max;                  /* 0x04 how many of them a map may have */
    void *screen;               /* 0x08 the screen for one */
    int   unk0C;
    int (*allowed)(void);       /* 0x10 */
    int   unk14;
} ItemGroup;
ASSERT_SIZE(ItemGroup, 24);
extern ItemGroup dword_524BE0[37];
ItemGroup *sub_2F7770(int item);
int sub_315D20(int item);                                   /* picture of an item */
void sub_316D80(void);
int sub_317D60(void);
void sub_314BD0(Menu *menu, int force);

int sub_314F80(int help);
char *sub_3031B0(int group);
int sub_2FE450(EditorGroup *group);
ItemPos sub_2FE610(int group);
void sub_2F7A20(void);
void sub_2F7AF0(float mapX, float mapY, int floor, float screenX, float screenY);

void mapGridAlloc(void);
void tileShapesAlloc(void);
void tileShapesClear(void);
void tileShapesBuild(void);
void tileLightInit(TileLight *light, int useCurrent);
#endif
