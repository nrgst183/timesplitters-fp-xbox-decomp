#ifndef CHRMOVE_H
#define CHRMOVE_H
/* characters against walls and the pieces of props (src/c/chrmove.c) */
#include "rooms.h"

/* what a move meets, 44 bytes; sub_C5B50 fills it in */
typedef struct MoveHit {
    Piece *piece;               /* 0x00 on the way */
    float x, z;                 /* 0x04 */
    float t;                    /* 0x0C part of the way */
    Prop *prop;                 /* 0x10 */
    Piece *nearPiece;           /* 0x14 closer than the radius */
    float nearX, nearZ;         /* 0x18 */
    float distance;             /* 0x20 */
    Prop *nearProp;             /* 0x24 */
    Wall *floor;                /* 0x28 */
} MoveHit;
ASSERT_SIZE(MoveHit, 44);

/* a move of a character, copied from its Chr and back. num -1: nobody's */
typedef struct ChrMove {
    int   num;                  /* 0x00 of the character */
    int   room;
    float floor;                /* 0x08 Chr.floorHeight */
    Wall *wall;                 /* 0x0C Chr.unkC00 */
    int   touched;              /* 0x10 Chr+0xC1C: ran into a character */
    int   who;                  /* 0x14 Chr+0xC20 */
    int   stopped;              /* 0x18 Chr+0xBF8 */
    Prop *carrier;              /* 0x1C Chr.unkC04 */
} ChrMove;
#endif
