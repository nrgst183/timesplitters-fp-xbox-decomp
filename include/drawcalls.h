#ifndef DRAWCALLS_H
#define DRAWCALLS_H
#include "actors.h"
/* squares, textures and models drawn from several areas: src/a/prims.c, tex.c, math.c, src/c/objinst.c. A header of its own, so that the
   number of declarations in the large ones stays */

void  sub_1CD50(Mtx *m);
int   sub_1CD60(int value);
void  sub_8F6B0(ObjInst *o, int pass, int arg);
void  sub_8E970(ObjInst *o);
int   sub_19B10(int alphaTest, int alpha, int unused1, int unused2, int depthTest, int depthWrite);
void  sub_1BE80(float x0, float y0, float x1, float y1, int u0, int v0, int u1, int v1, int colour);
void  sub_1F0F0(int texture, Vec3 *a, Vec3 *b, Vec3 *c, Vec3 *d, int c0, int c1, int c2, int c3, float u0, float v0, float u1, float v1);
void  sub_1F430(int texture, Vec3 *a, Vec3 *b, Vec3 *c, Vec3 *d, int c0, int c1, int c2, int c3, float u0, float v0, float u1, float v1, float u2, float v2, float u3, float v3);
void  sub_107B60(int texture, Vec3 *pos, float width, float height, float angle, unsigned int colour, int unused);
void  vtxWriteUV(float u, float v);
void  pushFloat3(float a, float b, float c);

void sub_22790(struct TexInfo *texture, int stage);
int sub_22B40(void);
void sub_235E0(void);
void sub_167B0(int width, int height, unsigned int colour, Vec3 *a, Vec3 *b, Vec3 *c, Vec3 *d);
void sub_19C60(int on);
int sub_19D60(void);
void sub_2A5DF0(float x0, float y0, float z0, int colour0, float u0, float v0, float x1, float y1, float z1, int colour1, float u1, float v1, float x2, float y2, float z2, int colour2, float u2, float v2, float x3, float y3, float z3, int colour3, float u3, float v3);

void  sub_1FFA0(int source, int unused1, int target, int unused2, int x0, int y0, int x1, int y1, int u0, int v0);
void  sub_36BAB0(void);
void  sub_34C0F0(int x, int y, int width, int height, int fromX, int fromY, unsigned int colour);

void  sub_1E680(unsigned int v);

/* src/d/hud_overlay.c, src/b/anim.c, src/a/prims.c */
void sub_F9250(Vec3 *p0, int c0, float u0, float v0, Vec3 *p1, int c1, float u1, float v1, Vec3 *p2, int c2, float u2, float v2, Vec3 *p3, int c3, float u3, float v3);
void sub_56660(float radius, Vec3 *points, float *strength, int count, int texture, unsigned int colour, int fade);
void sub_1E5C0(Vec3 *v);
void sub_20060(int *record);

/* src/a/db.c */
void sub_3E820(int mode);

/* src/a/flush.c */
void sub_22560(void);
int sub_22950(void);
void sub_232A0(void);
void sub_23300(void);
void sub_23570(int on, float slope, float offset);

/* src/a/game1.c */
int sub_12E30(Prop *a, int slot);
int sub_12FC0(int a, int b);
int sub_12FE0(int a, int b);
int sub_18000(int kind, void *key, int index);

/* src/a/gametext.c */
void sub_3DD20(void);

/* src/a/math.c */
float mathStepClamped(float a, float b, float t, float lo, float hi);

/* src/a/flush.c: programs of the graphics chip */
void sub_226E0(void *program, int address, int select);     /* for vertices; select: use it at once */
void sub_22720(void *program);                              /* for pixels */

/* src/a/prims.c: vertices drawn by index; the first says where one part of them lies: 0 place, 1 picture, 2 and 3 colours, 4 normal, 6 matrices */
void sub_1E7F0(int which, void *data, unsigned char stride, int unused);
int sub_1E7D0(int type, void *indices, int count);
void sub_204B0(int format);
void sub_2A340(void);

/* src/a/game1.c: how much of a light can be seen; its glow */
int sub_17A80(int kind, void *key, int index);
void sub_17B10(void);
void sub_17B50(float x, float y, float depth, int count);
void sub_17C30(int view, int texture, int type, float x, float y, int width, int height, int colour);

/* src/a/prims.c */
void sub_1A990(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, unsigned int c0, unsigned int c1, unsigned int c2, unsigned int c3);
void sub_1C780(int stage, int texture);

/* src/a/state.c */
int sub_22030(void);

/* src/a/tex.c */
void sub_18910(int texture, int x, int y);
void sub_1A210(int left, int top, int right, int bottom, unsigned int colour);
int sub_218A0(int sound, float volume);

/* src/a/text.c */
void sub_40C10(char *text, float width, char *out);
void sub_41D20(float x, float y, float z, char *text, unsigned int colour, float inTop, float inBottom, float outTop, float outBottom);

/* src/d/room_light.c, label.c */
int sub_115EC0(int room, unsigned int *a, int *b);
void labelAdd(int player, int a, Vec3 *pos, int b);

/* src/f/gun.c, src/h/gunScreen.c */
void sub_1B73F0(void *matrix);
void sub_34CAA0(float *world, float *local, Vec3 *pos);

/* src/h/phase.c */
void sub_347CD0(void);
#endif
