#ifndef SERVERMAPS_H
#define SERVERMAPS_H
#include "front.h"

/* the maps on the server, src/a/servermaps.cpp */
int sub_32FB0(int *error, __int64 *id);
int sub_33080(__int64 *id, int *error);
void sub_33BA0(SharedMap *map);
void sub_33CD0(char *name);
void sub_327E0(void);
int sub_2E500(void);

/* what the server is asked for, 36 bytes; the names are guesses */
typedef struct MapQuery {
    int   unk00;                /* 0x00 kind of list, 0 to 5 (guess) */
    int   unk04;
    int   max08;                /* 0x08 0x7FFFFFFF */
    int   unk0C;
    int   max10;                /* 0x10 0x7FFFFFFF */
    int   unk14;                /* 0x14 10000 */
    int   unk18;                /* 0x18 1 to 6, what the list is sorted by (guess) */
    int   unk1C;
    SharedMap *pattern;         /* 0x20 only its name is set */
} MapQuery;
ASSERT_SIZE(MapQuery, 36);
void sub_33880(MapQuery *query, SharedMap *out, int max);
void sub_33800(SharedMap *out, int max);
#endif
