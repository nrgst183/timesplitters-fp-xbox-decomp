#ifndef BOXTREE_H
#define BOXTREE_H
#include "types.h"
/* a tree of boxes in which rooms and lamps are found by their place, src/e/misc15.c */

/* something in the tree, with its box: a room (sub_86FC0) or what a lamp reaches (sub_86130) */
typedef struct BspItem {
    unsigned short index;       /* 0x00 */
    float min[3], max[3];       /* 0x04 */
} BspItem;                      /* 0x1C, checked in misc15.c */

/* makes the tree; limits: a part of that many boxes stays whole, how deep it may go; alloc: for what stays */
void sub_157970(void *out, int *limits, BspItem *items, int count, void *(*alloc)(int));
#endif
