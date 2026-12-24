#ifndef PREVIEW_H
#define PREVIEW_H
#include "types.h"
/* the tile or the item that a menu of the map maker shows from all sides; src/m, src/l */

typedef struct PreviewPart { int unk00; struct Prop *prop; int unk08[3]; } PreviewPart;       /* 20 bytes */

/* a tile of the map in the view, 120 bytes, sorted by sub_32D780 */
typedef struct PreviewTile {
    Vec3  pos;                  /* 0x00 */
    Vec3  low, high;            /* 0x0C its corners */
    int   alpha;                /* 0x24 127 = solid, below 25 it is not drawn */
    int   unk28;
    int   shownParts;           /* 0x2C for ObjInst */
    struct MapTile *tile;       /* 0x30 */
    float matrix[16];           /* 0x34 */
    int   unk74;
} PreviewTile;
ASSERT_SIZE(PreviewTile, 120);

typedef struct Preview {        /* 0x1E5B0 bytes */
    int   on;                   /* 0x00 */
    int   x, y, width, height;  /* 0x04 the window as it is now: place of its middle and size */
    int   asked[4];             /* 0x14 as it was asked for */
    int   toX, toY, toWidth, toHeight;  /* 0x24 where it goes */
    int   time;                 /* 0x34 ticks until it is there */
    float distance;             /* 0x38 */
    float angle;                /* 0x3C */
    float pitch;                /* 0x40 */
    Vec3  centre;               /* 0x44 */
    Vec3  home;                 /* 0x50 where the camera began */
    Vec3  place;                /* 0x5C */
    Vec3  unk68;                /* 0x68 a copy of place */
    float turn;                 /* 0x74 degrees left to turn, 15656.342 = none */
    float toAngle;              /* 0x78 */
    float toLevel;              /* 0x7C height to reach */
    int   flags;                /* 0x80 */
    struct Prop *prop;          /* 0x84 */
    int   item;                 /* 0x88 */
    struct MapTile *tile;       /* 0x8C */
    int   shape;                /* 0x90 */
    int   shape2;               /* 0x94 */
    int   level;                /* 0x98 floor */
    int   climb;                /* 0x9C 1 up, -1 down */
    PreviewPart parts[64];      /* 0xA0 */
    int   numParts;             /* 0x5A0 */
    int   unk5A4;
    PreviewTile tiles[1024];    /* 0x5A8 */
    int   numTiles;             /* 0x1E5A8 */
    int   unk1E5AC;
} Preview;
ASSERT_SIZE(Preview, 0x1E5B0);
ASSERT_OFFSET(Preview, numParts, 0x5A0);
ASSERT_OFFSET(Preview, shape, 0x90);

extern Preview *dword_778D34;
void sub_32CFE0(int type);
void sub_32D1A0(int x, int y, int width, int height);
void sub_32D260(int x, int y, int width, int height, int time);
void sub_32D320(void);
void sub_32F360(int);
#endif
