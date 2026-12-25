#ifndef PROPCALLS_H
#define PROPCALLS_H
#include "actors.h"
#include "physics.h"
#include "effects.h"
/* props: handlers, kinds, bodies, casings and texts at a place, for several areas: src/c, src/d/casing.c, src/e/physbody.cpp, src/j/kind1b2.c.
   A header of its own, so that the number of declarations in the large ones stays */

int sub_9E2A0(void);
Prop *sub_9E2B0(int i);
int propHasHandler(int kind, int event);
int sub_AEBC0(Prop *p);
int sub_A2430(Prop *p);                                     /* 1 = outside the view */
void sub_B2D20(Prop *p);
TypeDef *propGetTypeDef(Prop *p);
void sub_A7070(Prop *p, int a);
void sub_A2C00(Prop *p, ObjInst *obj, int part, int c, int d);
int sub_12FA0(int a, int b);
int sub_12E10(int type);
UnitDef *sub_242C00(int i);
int sub_242EC0(Prop *p);
int sub_242EE0(Prop *p);
int sub_15C390(Prop *obj);
void sub_9E4B0(void);
void casingSetScale(float scale);
void sub_12B940(float a);
void fxSetPos(Fx *fx, Vec3 *pos);
Contact *contactAlloc(void);
void sub_1665F0(Contact *c, Vec3 *pos, Vec3 *normal, float depth, float unk18, int flags, Prop *a, Prop *b, int part);
void sub_167C00(int body, float *v);
void sub_167CE0(int body, Vec3 *speed);
int bodySetFlags(int body, int flags);
void sub_168160(int body, int value);
int sub_16C020(unsigned char kind);
TextOverlay *sub_341850(int id, float *pos, float turn, int unk10, float unk25C);

/* src/c/damage.c, src/e/vehicle.c, physbody.cpp, src/j/level25.c, props24.c */
void sub_BC670(Prop *prop);
void sub_16CA00(Body *b, float seconds);
int sub_25EF30(int bit);
Prop *sub_2401F0(int name);
#endif
