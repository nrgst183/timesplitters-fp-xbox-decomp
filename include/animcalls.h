#ifndef ANIMCALLS_H
#define ANIMCALLS_H
#include "actors.h"
#include "model.h"
/* animations of characters and props, for several areas: src/b/anim.c. A header of its own, so that the number of declarations in the large
   ones stays */

void sub_55EA0(void);
void sub_55EC0(void);
void sub_565D0(void);
void sub_56630(void);
AnimHeader *animGetHeader(int anim);
int animSlotIsFinished(ObjInst *state);
void sub_58C70(Chr *chr, float scale);
void sub_58D30(Chr *chr);
float modelGetAnimProgress(Prop *model);
float sub_5A180(void *p);
void sub_5F430(void *p);

/* src/b/anim.c */
void sub_55F00(Vec3 *out, Vec4 *p);   /* from the picture, -1 to 1, to the screen */
void sub_561C0(float x0, float y0, float x1, float y1, int u0, int v0, int u1, int v1, unsigned int colour, float inTop, float inBottom, float outTop, float outBottom);
void sub_56F30(void);
void sub_585B0(AnimSlot *slot, int *from, int *to);
float sub_58690(AnimHeader *header, float time);
void sub_59B00(Prop *prop, float *first, float *last, float *frames, int axis);
void sub_5A2F0(Prop *model, float frame);
void sub_5F260(AnimSlot *slot, float *mtx);

/* src/b/csanim.c */
void sub_60740(int frame, Quat *rot, Vec3 *pos, int *unk1C);

/* src/b/anim.c, small.c, src/g/hitAnim.c */
float sub_5A220(Prop *model);
void sub_58C50(void *p, int a, int b);
struct Damage;
int sub_1C8EE0(Prop *prop, struct Damage *hit);
#endif
