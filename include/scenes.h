#ifndef SCENES_H
#define SCENES_H

/* what the scripts of several areas call: places, sounds, effects and characters. Needs actors.h. A header of its own, so that the
   number of declarations in the large ones stays */
void  sub_345B60(int kind, Prop *prop, struct Emitter **handle, Vec3 *pos, Vec3 *rot);
void  emitterSetOwnerNoFollow(struct Emitter *e, void *owner);
float sub_1570B0(int *keys, int count);
float mathMoveClamped(float a, float b, float step, float lo, float hi);
int   sub_158F80(Prop *prop, Prop *other, int);
void  sub_160F80(Prop *prop, int hand, int kind);
int   propGroupCount(int);
int   sub_2AEFB0(int kind, int which);
int   sub_45310(Vec3 *pos, float range);
int   sub_879A0(int portal);
int   sub_183E50(Vec3 *pos, float radius);
float sub_42AE0(int player, int axis, int more, int less);
int   sub_C1360(Prop *prop, Prop *user);
void  sub_18AC60(int id);
void  sub_18AC80(int id);
void  sub_1FE920(float a, float b, float c, float d, float e, float f, int g, int h);
int   sub_179F70(Prop *obj, Prop **driver);
int   sub_21BB0(int sound, float range, Vec3 *pos);
int   sub_88430(Vec3 *pos, Vec3 *delta, int room, int notThis, int endless, Vec3 *pos2, Vec3 *delta2);
int sub_17540(Chr *chr, __int64 mask);
int sub_2744C0(int player);
Prop *sub_2744E0(int player);
void sub_15BD30(int a, int b, int hostile, int unused);
int sub_160AF0(void);
int sub_2B2390(void);
void sub_FAC30(int player);
#endif
