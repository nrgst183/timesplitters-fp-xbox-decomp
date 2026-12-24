#ifndef NEARBY_H
#define NEARBY_H
#include "actors.h"
#include "rooms.h"
/* rooms and props around a place, and where things are on the screen: src/c/bg.c, propcreate.c, view.c. A header of its own, so
   that the number of declarations in the large ones stays */

Prop *sub_A3500(int room, Vec3 *pos, Vec3 *way, int endless, Vec3 *hitPos, Vec3 *hitNormal, Piece **hit, int flags);
Vec3 **sub_87880(int room);                                 /* the boxes of a room, Room.boxes */
int   sub_87720(int room, int *rooms, int max);
int   sub_86F20(Vec3 *pos, int *rooms, int max);
int   sub_A2EE0(int room, float *box, void **list, int first, int max, int skipKinds);
int   sub_A4D70(Prop *prop, int *x0, int *y0, int *x1, int *y1, float *depth, int);
int   propCanAlloc(int n);

int sub_874B0(int from, Vec3 *box, int *rooms, int max);
int sub_87800(int room, int useObj);
int sub_87840(int room, int useObj);
void sub_879C0(int portal);
int sub_CB0F0(void);
void sub_C6390(int a);
void sub_C9C90(void);

Prop *sub_A2CD0(Prop *p, Vec3 *from, Vec3 *dir, Vec3 *way, Vec3 *to, int endless, Prop *best, Vec3 *pos, Vec3 *normal, float *dist, int flags, PropHits *hits);    /* the nearer of a prop and `best` on a line */
Prop *sub_A7A00(int room, Vec3 *from, Vec3 *dir, int endless, Vec3 *pos, Vec3 *normal, int kinds, int flags, PropHits *hits);
Prop *sub_A4B40(Prop *prop, Vec3 *from, Vec3 *by, Vec3 *to, Vec3 *hitPos, Vec3 *hitNormal);
#endif
