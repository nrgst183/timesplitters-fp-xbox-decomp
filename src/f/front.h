#ifndef FRONT_H
#define FRONT_H

#include "menu.h"
#include "weapons.h"

/* a map shared through the server, 368 bytes; sent by 0x19D510, listed by 0x1B2A40 */
typedef struct SharedMap {
    char  author[32];
    char  name[33];             /* 0x20 */
    char  text[255];            /* 0x41 */
    float rating;               /* 0x140 */
    int   unk144;
    int   unk148;               /* 0x148 the first word of the map */
    int   unk14C;
    __int64 owner;              /* 0x150 compared with the player's own number */
    void *data;                 /* 0x158 the map, 0x8000 bytes, and its picture (guess) */
    int   size;                 /* 0x15C */
    unsigned char flags;        /* 0x160 */
    char  pad161[7];
    __int64 id;                 /* 0x168 number on the server (guess) */
} SharedMap;
ASSERT_SIZE(SharedMap, 368);
ASSERT_OFFSET(SharedMap, data, 0x158);

/* sharedMaps.c */
void sub_1B2820(char own);
int sub_1B2850(void);
int sub_1B2880(__int64 id);
int sub_1B28E0(void *dst);
char *sub_1B2950(void);
int sub_1B29B0(float *progress);

#endif
