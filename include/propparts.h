#ifndef PROPPARTS_H
#define PROPPARTS_H
#include "types.h"
#include "actors.h"
/* which parts of a door or switch are shown and moved, src/h/mapScript.c */

/* parts of a switch that change when it is used and when it breaks, 24 bytes, 5 at 0x52EE20, found by its model with sub_33D1E0 */
typedef struct SwitchParts {
    int   model;                /* 0x00 */
    int   hide[3];              /* 0x04 part numbers; the third may be -1. The first is shown while it is on, the second while it is off */
    int   show;                 /* 0x10 -1 none */
    int   unk14;
} SwitchParts;

/* parts of the double doors of the map maker, 76 bytes, 10 of them */
typedef struct PartChoice {
    int   model;                /* 0x00 */
    int   part;                 /* 0x04 -1 = none */
    int   part2;                /* 0x08 */
    int   unk0C;
    int   slide[4];             /* 0x10 matrices that move: by the opening, twice as far, and both the other way */
    int   unk20;                /* 0x20 1 or 2, how many groups below */
    int   follow[8];            /* 0x24 matrices that move with the second and the fourth */
    unsigned char flags;        /* 0x44 1: they do */
    int   other;                /* 0x48 the entry whose parts the second door uses */
} PartChoice;
ASSERT_SIZE(PartChoice, 76);
extern PartChoice dword_52EE98[10];
SwitchParts *sub_33D1E0(int model);
void sub_A1B80(Prop *prop);
float sub_A22A0(Prop *prop, float *box);
void objDrawAllPasses(ObjInst *obj);
#endif
