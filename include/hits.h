#ifndef HITS_H
#define HITS_H
/* what hits do to characters: used from several areas */
#include "actors.h"

struct Damage;
void sub_BC470(struct Damage *hit);
void sub_11E7B0(Prop *prop, float seconds, Vec3 *pos);      /* src/d/chrfx.c */
void sub_121BF0(ChrFx *f);
void sub_228B40(Prop *prop);

void sub_D7D10(Prop *prop, struct Damage *hit);
void sub_5F570(Prop *prop, int how, struct Damage *hit);
void sub_11ECE0(Prop *prop, float seconds, Vec3 *unused);

void sub_AE830(struct Damage *hit);
void sub_BC140(struct Damage *hit);
void sub_B2FD0(Prop *p, int gradual);

#endif
