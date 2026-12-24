#ifndef WORLDCALLS_H
#define WORLDCALLS_H
#include "types.h"
#include "actors.h"
#include "texture.h"
#include "effects.h"
#include "level.h"
#include "model.h"
/* rooms, props, doors, vehicles and effects, for other areas. A header of its own, so that the number of declarations in the large ones stays */

/* src/c/accessors.c */
int sub_83970(int i);
void sub_D6A90(int a);

/* src/c/bg.c */
void sub_86C40(void);
void sub_89700(void);
int sub_89BF0(int room, Vec3 *pos, Vec3 *way);

/* src/c/breakable.c */
void sub_ABF70(struct Damage *hit);
Prop *sub_AB590(int model, Vec3 *pos, Vec3 *rot, int a, int b, int c, int setup);
void sub_ABB50(Prop *p);

/* src/c/csplay.c */
void sub_99280(void);

/* src/c/door.c */
void sub_B0DD0(Prop *p);
void sub_B0E30(Prop *p);

/* src/c/lift.c */
int sub_AEB80(int key);
void sub_AF010(Prop *p);

/* src/c/objective.c */
int sub_B3C60(Prop *p);
int sub_B3CF0(Prop *p, int part, int mode, Vec3 *out);

/* src/c/objinst.c */
void sub_8DF60(ObjModel *m, int *data);
void sub_8E380(void *header);
void sub_942D0(ObjInst *o, short bits);

/* src/c/pathnode.c */
int sub_9A390(int i, int **list);
int sub_9A3C0(int id);
void sub_9DA10(void);

/* src/c/pickup.c */
int sub_BDA80(int id);

/* src/c/popup.c */
int sub_82840(void);

/* src/c/prop.c */
int sub_B0770(Prop *p);

/* src/c/prophandler.c */
void sub_9E650(Prop *prop);
int sub_9E6F0(Prop *prop);

/* src/c/proplight.c */
void sub_8C690(void);

/* src/c/propsys.c */
void sub_A2900(int room, int pass);
void sub_A2B50(Prop *p);
void sub_A5720(Vec3 *out, Prop *prop, int part, int point);

/* src/c/switch.c */
void sub_B7830(KeyedProp *k, int target);
void sub_B8C60(Prop *p, Prop *user);

/* src/c/texture.c */
void screenSetRect(float x0, float y0, float x1, float y1);
void sub_81480(void);
void sub_81E40(int x0, int y0, int x1, int y1, unsigned int colour, unsigned char first, unsigned char second);

/* src/c/unit.c */
Prop *sub_B3B80(UnitSetup *setup, Vec3 *pos, float heading);

/* src/d/chrfx.c */
void chrFadeIn(ChrFx *f, float length, float a);
void sub_11F710(ChrFx *f);
void sub_1213D0(ChrFx *f);
int sub_124C70(char *a);

/* src/d/emitter.c */
void ownerFreeEmitters(Prop *o);
void emitterSetFlags2(Emitter *e, int set, int clear);
void emitterSetPlayerMask(Emitter *e, int mask);
void sub_111A30(void);
int sub_111DF0(Emitter **handle, void *def, Prop *owner, int part);
void sub_111FC0(Emitter *e);

/* src/d/fx.c */
void fxSetColour(Fx *fx, Vec3 *colour);
Fx *sub_1001D0(Fx **handle, int subType, int flags, Vec3 *pos);
void sub_10ADF0(void);

/* src/d/hud.c */
void letterboxEnd(int time, int off);
void letterboxStop(void);
void sub_148A40(int player, int kind, int id, float seconds);

/* src/d/hud_overlay.c */
Overlay *overlayGet(int player);
void sub_F9CB0(int count, unsigned int colour, float step);

/* src/d/misc12.c */
void sub_11D990(char *obj, int a, int unused);

/* src/d/room_light.c */
int sub_1164C0(int colour, int room);

/* src/d/weather.c */
int sub_119B50(Vec3 *pos, int count, int *rooms, Player *player);

/* src/e/quat.c */
void quatRotateVec(float *q, float *v, float *out);

/* src/e/vehicle.c */
int sub_177950(Prop *obj);
int sub_177E90(Prop *obj);
void sub_177EC0(Prop *obj, int a, int b, int c);

/* src/g/misc.c */
int sub_1C5250(void);

/* src/g/scripts1D5.c */
void sub_1D1E80(void);

/* src/g/scripts1DE.c */
void sub_1E1EE0(Prop *prop);
void sub_1E5300(void *camera, Player *player);

/* src/g/scripts1F8.c */
void sub_1FE500(float x, float y, float z, float x2, float y2, float z2, unsigned int colour, unsigned int colour2, float width, float width2);

/* src/h/flyer.c */
void sub_37A6F0(Prop *prop, Vec3 *pos);

/* a normal in one word, models with flag 0x40 */
typedef struct PackedNormal { int x : 11, y : 11, z : 10; } PackedNormal;

/* src/a/math.c: the place of vertex number `index` of a strip */
void vtxReadPos4(float *out, ObjModel *model, void *vertices, void *strip, int index);

/* src/c/bg.c, objinst.c, material.c: textures of a model that was loaded at `data` */
void texRefsFixup(TexRef *refs, void *data);
void sub_8DD10(Material *materials, void *data, TexRef *refs);
int materialGetTex0(Material *material, ObjPartTex *unused);

/* src/c/view.c */
void sub_C7910(PlayerView *v, float a, float b, float c, float d);

/* src/c/texture.c */
int worldToScreenXY(Vec3 *pos, int *x, int *y);
#endif
