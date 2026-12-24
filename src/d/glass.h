/* Panes of glass that break: src/d/glass.c, and the pieces in src/d/fx.c */
#ifndef GLASS_H
#define GLASS_H
#include "types.h"
#include "effects.h"
#include "rooms.h"

typedef struct Shard {      /* 76 bytes, the part of a pane beside a hole that is still in its frame (guess) */
    Pane *pane;
    int   active;           /* 04 */
    float time;             /* 08 */
    float x, y;             /* 0C the hole, 0 to 1 along the two edges, measured from the corner */
    int   corner;           /* 14 0-3; 1 and 3: x runs backwards, 2 and 3: y */
    int  *texture;          /* 18 */
    float unk1C, unk20;     /* 1C */
    float unk24, unk28;     /* 24 size */
    float uv[4][2];         /* 2C */
} Shard;
ASSERT_SIZE(Shard, 76);

typedef struct BrokenPane { /* 108 bytes */
    int   active;
    Pane *pane;             /* 04 */
    int   flags;            /* 08 Pane.flags; 0x200: the prop is not of kind 2, 1: groundY is set */
    int   texture;          /* 0C -1 = none */
    int   unk10;            /* 10 Pane.unk04[1] */
    PaneVertex *corner[4];  /* 14 0, 1, 3, 2 */
    Vec3  vel;              /* 24 of the pieces */
    float force;            /* 30 */
    int   numShards;        /* 34 */
    Shard *shards[2];       /* 38 */
    float groundY;          /* 40 (guess) */
    Vec3  side, up;         /* 44 the edges from corner 0 to corners 1 and 2 */
    float hole[2];          /* 5C where it was hit */
    float away[2];          /* 64 direction from the hole of the pieces that are made at the moment */
} BrokenPane;
ASSERT_SIZE(BrokenPane, 108);

Fx *sub_103A00(Fx **handle, BrokenPane *b);

#endif
