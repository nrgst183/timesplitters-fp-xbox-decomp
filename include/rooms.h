#ifndef ROOMS_H
#define ROOMS_H
#include "types.h"
#include "model.h"
/* Level background. Rooms are numbered from 1 to g_numRooms. */

/* a floor polygon of a model part, copied for each prop that uses it (Prop.unk1F0): what characters, drops and lights stand on (Chr.unkC00, sub_C53F0).
   The names Wall and Piece mislead and are to be changed. Only the offsets are certain, the names are guesses */
/* 24 bytes. The second part is moved as three floats in sub_83E30, the third of them is an int elsewhere */
typedef struct WallPoint { Vec3 pos; union { Vec3 vec0C; struct { float unk0C, unk10; int unk14; }; }; } WallPoint;
typedef struct Wall {
    unsigned int numPoints;
    int   unk04;
    short unk08, unk0A;
    int   unk0C;
    float unk10;                /* 0x10 its share of the area of the room (guess), sub_118620 */
    float minX, minZ, maxX, maxZ;
    WallPoint points[1];
} Wall;

/* a wall of a model part, 60 bytes, copied in the same way (Prop.unk1F4): it is met sideways, between its ends (sideDistance, c/chrmove.c). a and b are opposite corners, b.y the top: sub_A5F40 */
typedef struct Piece {
    int   unk00, unk04;
    Vec3  a, b;                 /* 0x08, 0x14 */
    float minX, minZ, maxX, maxZ;   /* 0x20 */
    int   unk30;
    struct Piece *unk34, *unk38;    /* 0x34 other pieces, of the same part when inside its list */
} Piece;
ASSERT_SIZE(Piece, 60);

/* glass in props and in model parts, src/d/glass.c */
typedef struct PaneVertex {          /* 28 bytes */
    Vec3  pos;
    float uv[3];                /* 0x0C the third for a texture with perspective: sub_1028E0 */
    int   unk18;
} PaneVertex;

typedef struct Pane {       /* 64 bytes and 28 for each corner, see Prop.panes */
    float time;             /* 00 below 0: gone */
    int   unk04[2];
    short portal;           /* 0C sub_88E90 */
    signed char shards[2];  /* 0E entries of unk_7ABFA0, -1 = none */
    int   unk10[4];
    float unk20[2];             /* 20 added to the place in the picture, sub_12AA90 */
    unsigned short flags;   /* 28 0x40C: does not break, 1: stops the ray, 2: from one side only, 0x4000 */
    unsigned short numCorners;  /* 2A */
    int   parts;            /* 2C one bit per part of the prop: only there while one of them is shown, 0 = always */
    Vec3  normal;           /* 30 */
    signed char axis[4];    /* 3C which two coordinates are used, and the third */
    PaneVertex v[4];        /* 40 */
} Pane;

typedef struct PropHit {    /* 52 bytes, a prop that a ray goes through */
    struct Prop *prop;
    Vec3  pos;              /* 04 */
    Vec3  dir;              /* 10 */
    Vec3  normal;           /* 1C */
    float t;                /* 28 */
    int   roomNum;          /* 2C */
    Pane *pane;             /* 30 */
} PropHit;

typedef struct PropHits {
    int   count;            /* at most 5 */
    int   stop;             /* 04 */
    PropHit hit[5];         /* 08 */
} PropHits;

/* solid shape of a part, 28 bytes */
typedef struct Shape {
    int   type;                 /* 0x00 0 sphere, 1 box, 2 capsule (guess, from the formulas of the mass) */
    Vec3  pos;                  /* 0x04 */
    Vec3  size;                 /* 0x10 radius; half the edges; radius and length */
} Shape;
ASSERT_SIZE(Shape, 28);

/* the flat pieces of a part of a model, sub_112A40 */
typedef struct Face {           /* 12 bytes */
    signed char numCorners;
    signed char normal[3];      /* 0x01 127 = 1 */
    unsigned char unk04;        /* 0x04 upper two bits: which of the lists of vertices */
    unsigned char numSides;     /* 0x05 */
    unsigned short strip;       /* 0x06 record of 10 bytes with the first vertex */
    unsigned short corners;     /* 0x08 first entry of PartFaces.corners */
    unsigned short sides;       /* 0x0A first entry of PartFaces.sides */
} Face;
ASSERT_SIZE(Face, 12);

typedef struct PartFaces {
    Vec3  box[2];
    int   unk18;
    Face *faces;                /* 0x1C */
    int   unk20;
    void *tree;                 /* 0x24 of the faces, sub_919D0 */
    int   unk28;
    signed char *corners;       /* 0x2C vertices, counted from the first one of the strip */
    int   unk30;
    unsigned short *sides;      /* 0x34 low four bits a corner, the rest the face on the other side */
} PartFaces;
ASSERT_OFFSET(PartFaces, sides, 0x34);

/* two lists of a RoomMesh, sub_8E800; the rest of them is unknown */
/* a light with a glow around it, 180 bytes: RoomMesh.lights, sub_8EAC0 */
typedef struct MeshGlow {
    int   kind;                 /* 0x00 1: never drawn here; 3: a label in place of the glow; 0 and 3 are measured at their middle */
    int   unk04;
    int   material;             /* 0x08 -1 none */
    short type;                 /* 0x0C of the glow, sub_17C30; of the label */
    short cone;                 /* 0x0E not 0: it shines only one way */
    char  pad10[0x3C];
    Vec3  middle;               /* 0x4C in the part, sub_8C690 */
    Vec3  corners[4];           /* 0x58 */
    Vec3  way;                  /* 0x88 */
    union { unsigned int colour; unsigned char bytes[4]; };      /* 0x94 */
    unsigned int colour2;       /* 0x98 the other end of a flickering one */
    float size;                 /* 0x9C */
    float cosine;               /* 0xA0 of the cone */
    float range[2];             /* 0xA4 as a lamp: full strength up to here, none from here */
    char  on;                   /* 0xAC */
    unsigned char onNow;        /* 0xAD how strong it is now, sub_8D560 */
    char  padAE;
    unsigned char bright;       /* 0xAF */
    signed char shown[4];       /* 0xB0 by view: how much of it is seen, follows slowly */
} MeshGlow;
ASSERT_SIZE(MeshGlow, 180);
typedef struct MeshRec48 {      /* a lamp of a part (guess), sub_12C1F0 */
    int   unk00;
    int   material;
    Vec3  pos;                  /* 0x08 */
    Vec3  dir;                  /* 0x14 */
    char  pad20[16];
} MeshRec48;
/* one of Prop.unk200: a lamp of a part of its model, and where it is now (guess) */
typedef struct PropLamp {
    MeshRec48 *def;             /* 0x00 */
    Vec3  pos;                  /* 0x04 */
    Vec3  dir;                  /* 0x10 */
    float level;                /* 0x1C */
} PropLamp;
ASSERT_SIZE(PropLamp, 32);
ASSERT_SIZE(MeshRec48, 48);

/* the indices of a ModelSurface */
typedef struct SurfaceIndices {
    unsigned short *index;
    int   count;
} SurfaceIndices;
ASSERT_SIZE(SurfaceIndices, 8);

typedef struct RoomMesh {       /* 200 bytes; the parts of a room sit just before its RoomModel */
    int   unk00[3][6];          /* 0x00 */
    char  type;                 /* 0x48 0 rigid, 1 to 3 joins (guess): sub_8FB20 counts only 0 as bones */
    signed char matrix;         /* 0x49 number in ObjInst.mtx, sub_292FA0 */
    char  parent;               /* 0x4A part. Names: TS2 demo (A), sub_8FB20 */
    signed char child, next;    /* 0x4B parts, -1 = none: sub_582A0, sub_583E0 */
    char  pad4D;
    signed char numLights;      /* 0x4E */
    signed char numPoints;      /* 0x4F of points, sub_8FF30 */
    short unk50;                /* 0x50 how many of unk7C, unk80, panes, unk88 (sub_9EF60) */
    short unk52, numPanes, numEmitters;
    short numShapes;            /* 0x58 */
    short unk5A;                /* 0x5A how many of unkB4 */
    int   parts;                /* 0x5C bits as in ObjInst.shownParts: drawn only while one of them is shown, 0 = always. sub_112EA0 */
    struct ModelSurface *unk60[3];      /* 0x60 a list for each of unk00, effects.h */
    MeshGlow *lights;           /* 0x6C numLights of them. Name: TS2 demo (A), sub_9EF60 */
    unsigned short unk70, unk72;        /* 0x70 vertices and triangles, only counted: a guess, sub_18EA90 */
    char  pad74[4];
    PartPoint *points;          /* 0x78 */
    Wall **unk7C;               /* 0x7C pieces that each prop gets a copy of */
    Piece **unk80;              /* 0x80 */
    Pane **panes;               /* 0x84 */
    void **unk88;               /* 0x88 definitions of the emitters */
    Shape *shapes;              /* 0x8C sub_16B990 */
    Vec3  centre;               /* 0x90 FLT_MAX in x: not worked out, c/propcreate.c */
    Vec3  half;                 /* 0x9C half its size */
    union {                     /* 0xA8 */
        Vec3  *box;             /* two corners, least and greatest: sub_221500 */
        PartFaces *faces;       /* the record that begins with them, sub_1134D0 */
    };
    Vec3  *box2;                /* 0xAC another one, sub_286D30 */
    int  *flicker;              /* 0xB0 curve of a flickering lamp, sub_94A00 */
    MeshRec48 *unkB4;           /* 0xB4 */
    float weight;               /* 0xB8 */
    SurfaceIndices *unkBC[3];   /* 0xBC one for each ModelSurface of unk60 */
} RoomMesh;

typedef ObjModel RoomModel;     /* the same record: sub_9EF60 and sub_A0C50 use an ObjInst's as one */

typedef struct Room {           /* 180 bytes, array g_rooms */
    RoomModel *model;           /* 0x00 */
    union { int unk04[2]; int *portals; };      /* 0x04 how many, and their numbers in dword_70878C */
    Vec3 **boxes;               /* 0x0C two corners each, ends with 0: which walls lie inside, sub_89170 */
    Vec3  least, most;          /* 0x10 */
    Vec3  unk28, unk34;         /* 0x28 another box, sub_874B0 */
    Vec3  unk40, unk4C;         /* 0x40 another, sub_87630 */
    char  pad58[0x18];
    Vec3  unk70, unk7C;         /* 0x70 another box, sub_86F20 */
    Vec3  half, centre;         /* 0x88 of the box at 0x70, sub_89280 */
    float radius;               /* 0xA0 */
    float volume;               /* 0xA4 */
    float area;                 /* 0xA8 of its walls */
    float unkAC;                /* 0xAC of the walls inside of boxes; weight for a random choice, sub_1189C0 */
    short numWalls;             /* 0xB0 */
    unsigned short flags;       /* 0xB2 0x40: geometry must be uploaded again */
} Room;
ASSERT_SIZE(Room, 180);
ASSERT_OFFSET(Room, unkAC, 0xAC);

/* what joins two rooms, dword_70878C[i]; as long as its corners */
typedef struct Portal {
    int   room;                 /* 0x00 */
    int   unk04;
    Vec3  normal;               /* 0x08 */
    short numCorners;           /* 0x14 */
    unsigned short unk16;       /* 0x16 0xFFFF = disabled */
    Vec3  corners[1];           /* 0x18 */
} Portal;

typedef struct StreamEntry {    /* 24 bytes; rooms start at entry 2312 */
    int   flags;                /* 2 = loaded */
    int   unk04[2];
    struct { int textures, model; } *data;      /* 0x0C the file, which begins with the places of its textures and its model */
    int   size;                 /* 0x10 of the buffer */
    char *buffer;               /* 0x14 */
} StreamEntry;

typedef struct Block { void *data; int expire; } Block;

typedef struct HeapNode {       /* streaming heap: 0x500000 bytes at g_streamHeap */
    int   isFree;
    int   locked;
    int   unk08;
    int   size;                 /* 0x0C to the next node */
    int   prevSize;             /* 0x10 */
} HeapNode;
#define STREAM_HEAP_SIZE 0x500000

extern Room        *g_rooms;            /* 708788 */
extern struct Prop **g_roomObjs;        /* 7B9784 the prop of each room itself: sub_A2EE0 lists it with the props in the room. flags & 1: loaded */
extern int          g_numRooms;         /* 7B975C */
extern char        *g_roomVisible;      /* 7B977C */
extern int          g_bgStreaming;      /* 7B9778 */
extern HeapNode    *g_streamHeap, *g_streamRover;   /* 703834, 703838 */
extern int          g_numBlocks;                    /* 7087C4 */
extern int         *g_blockOfRoom;      /* 7087B8 */
extern int dword_7087A8, dword_7087AC, dword_7087CC;
extern void        *dword_7087B4;
extern int          dword_4D96FC;
ASSERT_SIZE(RoomMesh, 200);
ASSERT_SIZE(Room, 180);
ASSERT_OFFSET(Room, flags, 0xB2);
ASSERT_SIZE(PropHit, 52);
Portal *sub_88E90(int portal);
int sub_919D0(ObjInst *obj, Vec3 *from, Vec3 *dir, int, Vec3 *pos, Vec3 *normal, int flags);
int sub_128C60(struct Prop *prop, Vec3 *from, Vec3 *dir, int unused, PropHits *hits, Vec3 *pos, Vec3 *normal, float *t);
void sub_128E90(PropHits *hits, float t);
ASSERT_SIZE(StreamEntry, 24);

/* the last surface hit by a ray, a 32-byte record */
typedef struct RayHit {
    int  *obj;                  /* 0x00 */
    int   part;                 /* 0x04 -1 = none */
    int   unk08, unk0C, unk10;
    int   tex;                  /* 0x14 */
    int   material;             /* 0x18 */
    int   materialFlags;        /* 0x1C */
} RayHit;
ASSERT_SIZE(RayHit, 32);

void rayHitSet(RayHit *h);
void rayHitGet(RayHit *h);
void sub_91370(ObjInst *obj, RoomMesh *part, void *matrix);

struct Prop;
int sub_827F0(void);
struct Prop *bgGetRoomObj(int room);
void sub_879E0(int i);
void sub_8E3D0(int a);
void sub_8E9D0(void *anim);
void sub_8F950(ObjInst *o, int pass, int);
void objSetTint(ObjInst *o, char a, int unused, char b, unsigned char c);

int worldToScreenI(float *pos, int *x, int *y, float *z, int);
int bgFindRooms(int unused, Vec3 *box, int *rooms, int max);         /* the rooms that a box (two corners) touches, and their number */
int sub_888A0(Vec3 *pos, int room, Vec3 *delta, int a);
int bgCountRooms(int unused, void *box);                    /* only the number */
void objSetPartAnim(ObjInst *o, int part, void *anim);

struct Prop *sub_88C60(int room, Vec3 *from, Vec3 *dir, int, Vec3 *hitPos, Vec3 *hitNormal, int, int flags, int, int);
int sub_87450(int room, float *pos);
void sub_873F0(int room, Vec3 *least, Vec3 *most);
float sub_C38F0(int count, Wall **walls, int parts, Vec3 *pos, float radius, Wall **hit);
float sub_C3B10(int room, Vec3 *pos, float, Wall **surface, struct Prop **on, int);
float sub_A46A0(int room, Vec3 *pos, Wall **wall, struct Prop **on);
#endif
