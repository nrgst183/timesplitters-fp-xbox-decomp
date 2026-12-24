#ifndef CONTACT_H
#define CONTACT_H
#include "actors.h"
#include "rooms.h"
#include "physics.h"
#include "boxes.h"
#include "capsule.h"
/* balls, boxes and capsules against models, panes and each other: src/b/bbox.c, geometry.c, capsule.c, src/c/objhit.c, propsys.c, src/d/glass.c.
   A box is its smallest corner, then the largest; `without`: flags of the faces that do not count (guess). A header of its own, so that the number of
   declarations in the large ones stays */

/* does the box round it touch the other? src/b/bbox.c */
int  sub_4A210(MovingBall *ball, Vec3 *box);
int  sub_4C3E0(TurnedBox *turned, Vec3 *box);
int  sub_524F0(Capsule *capsule, Vec3 *box);

int  sub_4A670(Vec3 *a, float radiusA, Vec3 *b, float radiusB, Vec3 *pos, Vec3 *normal, float *depth);      /* two balls */
void sub_4BBD0(TurnedBox *out, Vec3 *pos, Vec3 *half, float *matrix);
int  sub_50630(Vec3 *a, Vec3 *halfA, float *matrixA, Vec3 *b, Vec3 *halfB, float *matrixB, Vec3 *points, Vec3 *normal, float *depths, int max, int stride);
int  sub_52DE0(Vec3 *boxAt, Vec3 *half, float *boxMatrix, Vec3 *at, Vec3 *size, float *matrix, Vec3 *points, Vec3 *normal, float *depths, int max, int stride);

/* against the parts of a model; the contacts go into the query */
int  sub_92360(ObjInst *obj, Vec3 *from, Vec3 *way, float radius, int shape, Prop *other, ContactQuery *query, int glass, int without);     /* a ball on its way */
int  sub_929C0(ObjInst *obj, Vec3 *pos, float radius, int shape, Prop *other, ContactQuery *query, int glass, int without);
int  sub_92F30(ObjInst *obj, Vec3 *pos, Vec3 *half, float *matrix, int shape, Prop *other, ContactQuery *query, int glass, int without);    /* a box */
int  sub_93BB0(ObjInst *obj, Vec3 *pos, Vec3 *half, float *matrix, int shape, Prop *other, ContactQuery *query, int glass, int without);    /* a capsule */
int  sub_A3050(int room, Vec3 *from, Vec3 *way, float radius, int shape, ContactQuery *query, int skipKinds, int without);                 /* the room and its props */

int  sub_48FE0(Vec3 *from, Vec3 *way, Vec3 *a, Vec3 *b, float radiusSquare, Vec3 *point, Vec3 *normal);      /* a line and a cylinder, src/b/cylinder.c */

/* the panes of a prop, src/d/glass.c */
void sub_12AA90(Prop *prop, int unused);        /* draws them */
int  sub_128760(Prop *prop, Prop *other, Vec3 *from, Vec3 *dir, float length, PropHits *hits, Contact **list);
int  sub_128910(Prop *prop, Prop *other, TurnedBox *box, PropHits *hits, Contact **list);
int  sub_128AC0(Prop *prop, Prop *other, Capsule *capsule, PropHits *hits, Contact **list);
void sub_129F50(Prop *prop, Pane *pane, Vec3 *pos, Vec3 *normal, Vec3 *dir, float force);

/* bodies and timers, src/e/physbody.cpp */
int  sub_1654A0(int kind, float seconds, int arg, void (*func)(int));   /* a timer */
int  sub_1656D0(int body);
void sub_167780(Prop *prop);
float *sub_167A90(int body);
void sub_167BC0(int body, float *v);
int  sub_167D20(int *model, int shape);
int  sub_168090(int body);
void sub_16C820(int body, Vec3 *pos, Vec3 *force);
#endif
