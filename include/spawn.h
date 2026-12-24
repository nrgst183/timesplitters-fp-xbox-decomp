#ifndef SPAWN_H
#define SPAWN_H
/* emitters, props and characters for the scripts of several areas: src/d/emitter.c, src/f/pools.c, src/j. Needs actors.h */
struct Emitter;
void  sub_10EB50(struct Emitter *e, float a);
float emitterProgress(struct Emitter *e);
int   sub_1838B0(Prop *prop, int kind, int unk0C, int flags, int max);
int   sub_1879B0(Vec3 *pos, int rate, int owner);
int   sub_186480(Vec3 *pos, float square);
int   sub_87590(int room, float *box, int *rooms, int max);
void  sub_1B6010(int weapon);
void  sub_1B6030(int weapon);
Prop *sub_17C6A0(Vec3 *pos, float distance);
Prop *sub_2B3F80(Prop *prop);
int   sub_274330(int player);
int   sub_274380(int player);
#endif
