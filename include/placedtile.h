#ifndef PLACEDTILE_H
#define PLACEDTILE_H
#include "types.h"
/* a tile of a map from the editor where it stands in the level, as sub_8A780 collects them for src/c/bg.c and src/c/pathnode.c */

/* a pair of node ids from the level file */
typedef struct PathPair { unsigned short a, b; unsigned char flags; char pad05; } PathPair;

typedef struct PlacedTile {
    int   type;                 /* 0x000 index of dword_529510 */
    Vec3  pos;                  /* 0x004 */
    int   turn;                 /* 0x010 0 to 3, quarters */
    int   open;                 /* 0x014 bits as in SavedTile */
    int   unk18, unk1C, unk20;  /* 0x018 */
    float unk24, unk28;
    int   numPairs;             /* 0x02C */
    PathPair pairs[32];         /* 0x030 */
    int   numBlocked;           /* 0x0F0 */
    unsigned short blocked[32]; /* 0x0F4 ids of nodes under something that stands on the tile */
    int   numTaken;             /* 0x134 */
    unsigned short taken[32];   /* 0x138 ids of nodes that get an area of their own */
    int   unk178;               /* 0x178 not 0: its rooms get a list with one box */
} PlacedTile;
ASSERT_OFFSET(PlacedTile, numBlocked, 0xF0);
ASSERT_OFFSET(PlacedTile, unk178, 0x178);
#endif
