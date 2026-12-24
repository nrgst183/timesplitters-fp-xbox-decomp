#ifndef PICKUPLOOK_H
#define PICKUPLOOK_H
#include "types.h"
/* what pick-ups of each kind look like: records of 84 bytes, except for ammunition, where it is the one inside its AmmoDef */
typedef struct PickupLook {
    int   unk00;
    int   id;                   /* 0x04 */
    char  pad08[4];
    int   flags;                /* 0x0C 2 turns, 4 moves up and down */
    char  pad10[0x10];
    float scale, height;        /* 0x20 in story mode, and for one made while the game runs; height above its path node */
    Vec3  rot;                  /* 0x28 */
    float scale2, height2;      /* 0x34 the same otherwise */
    Vec3  rot2;                 /* 0x3C */
    char  pad48[0xC];
} PickupLook;
ASSERT_SIZE(PickupLook, 84);
PickupLook *sub_BE860(int kind, int type);
#endif
