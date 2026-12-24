#ifndef CHRCALLS_H
#define CHRCALLS_H
#include "actors.h"
#include "chrmove.h"
#include "level.h"
#include "weapons.h"
/* characters, for the scripts of several areas: src/e/chrlife.c, chrstate.c, objective.c, src/j, src/i/props21.c. A header of its own, so
   that the number of declarations in the large ones stays */

int   sub_350E70(Chr *chr, int mask);
int   sub_124F30(ChrFx *f);
void  sub_11F670(ChrFx *f, float a, float b);
int   sub_267710(Chr *c);
int   sub_5B720(Prop *prop, int anim, float part, Vec3 *out);
int   sub_2663D0(Prop *prop);
int   sub_2A5C30(Prop *prop);
int   sub_15B670(Prop *prop);
void  sub_161430(Prop *prop, Vec3 *out);
Prop *sub_22C410(Chr *chr);
Prop *sub_276F80(Prop *prop, int any);
void  sub_277E00(Prop *prop, Chr *leader);
Prop *sub_21BCA0(Prop *prop);
Prop *sub_21BE30(Prop *prop);
Prop *sub_1E2890(Prop *prop, int blind, float factor);
void  sub_15D490(Prop *prop);
void  sub_160B00(int enable);
void  sub_15A050(Prop *prop);
int   sub_15A180(Prop *prop, int from, int to);
void  sub_15A2E0(Prop *prop);
void  sub_1642C0(Prop *prop);
void  sub_1648D0(Prop *prop);
int   sub_160F50(Prop *prop);
float sub_15A2D0(Prop *unused);                             /* always 0.5 */
int   sub_D6EA0(int type);
void  sub_D4EA0(Player *player, float x, float y, float z);
void  sub_D9050(Vec3 *pos, float angle, void *dst, int unused, void *mtx);
void  sub_D9080(Prop *p, Vec3 *pos, void *matrix);
void  sub_3797B0(Prop *prop, Vec3 *dir);
extern Prop *(*dword_520648[])(Prop *prop);                 /* who a step of a script aims at, by ChrSetup.aim */
extern unsigned int dword_7A3520[16];                       /* flags by team: 1 took a bag, 2 its own, 4 and 8 the others */
extern Vec3 unk_7A37C0[17];                                 /* the line that sub_1580A0 lays */
int sub_D6DC0(int type);
void sub_D8C30(void);
void sub_1260C0(ChrFx *f);
void sub_126740(ChrFx *f);
float chrFadeAlpha(ChrFx *f);
Prop *sub_15BA90(int id, int flags);
int sub_159150(Prop *prop, Vec3 *pos, int atOnce);
int sub_17A0A0(Chr *chr);
void sub_27C9A0(Prop *prop);
int sub_27D510(Chr *chr);
float sub_275F40(int a, int b);
void sub_2B7750(Prop *prop);
int sub_1B5630(int type);
void sub_3515A0(int owner);
int sub_351740(Ragdoll *r);
Ragdoll *sub_352200(Prop *prop, int anim, int type);
int sub_25EE80(int i);

/* src/c/chr.c */
int sub_D6ED0(int type);
void sub_D74D0(Chr *c);
int sub_D7640(int type);
void sub_D83D0(Prop *user, Prop *item, int taken);
void sub_DA2A0(Chr *chr, int toNode);

/* src/c/chrhits.c */
void chrHitsRemoveKind(ChrHits *h, int kind, int index);

/* src/c/chrmove.c */
int sub_C45F0(Chr *chr);
int sub_C4700(ChrMove *m, Vec3 *from, Vec3 *to, float height, float radius, Vec3 *slide, MoveHit *hit, int store, int flags);

/* src/c/damage.c */
float sub_B9A90(Prop *prop);
float difficultyValueB(void);
void sub_BC210(Damage *hit);
void sub_BC3C0(Damage *hit);
void sub_BC520(Damage *hit);
void sub_BD0F0(Damage *hit);

/* src/c/player.c */
void sub_CF4A0(Prop *p);
int sub_D00F0(Player *player, Prop *prop);
void playerAddShake(Player *p, float time, float amount, float type);
void playersSetShake(float time, float amount, float type);

/* src/c/playerstate.c */
void sub_CF5A0(AimTarget *target, Vec3 *pos, float width, float height, int aimed);
void sub_CF510(Vec3 *from, Vec3 *dir, AimMark *out);
void sub_D1E20(Player *p, float x, float y, float z);
int sub_D6F00(Player *player, Chr *chr);

/* src/c/view.c */
void sub_CAFB0(PlayerView *view, float a, float b, float c, float d, float e, float f, float g, float h, float i, float j, float k, float l);
void sub_CCAB0(void);
float sub_CF200(Player *player, int axis);

/* src/e/announcer.c */
void sub_164920(char *obj);
void sub_1649E0(int message, int priority);
void sub_164BF0(void);

/* src/e/chrlife.c */
int sub_15A270(Prop *prop);

/* src/e/chrnodes.c */
void sub_160CF0(Prop *prop, int mask);

/* src/e/chrstate.c */
void sub_15B580(Prop *prop);
void sub_15C430(void);
void sub_15C4E0(void);
Prop *sub_15D870(Prop *prop);
void sub_15F8C0(Prop *prop);

/* src/e/chrtarget.c */
Prop *sub_163AF0(Prop *prop);

/* src/e/misc15.c */
int sub_157CC0(void);
int sub_15BE50(void);
NamedObj *sub_15BE60(int i);

/* src/e/objective.c */
int sub_160EC0(int mask);
int sub_161570(float *from, float *dir, float *to, float minDot);
int sub_161B50(Prop *prop, Vec3 *way, int byNode);   /* from which side, 1-4 (guess) */
int sub_163810(void);

/* src/e/objlight.c */
int sub_18E910(float *out, int on, Vec3 *dir, Vec3 *colour);

/* src/e/objlists.c */
void sub_15C120(Prop *target);

/* src/f/gun.c */
int sub_1B5880(Gun *gun);
int sub_1B58E0(int ammo);
void sub_1B62D0(Gun *gun, float a);
void sub_1B7A30(HeldGun *held);
int sub_1BA2B0(Chr *chr, int item, int clips);
void sub_1BB030(Gun *gun, int point, Vec3 *out);

/* src/h/chrtables.c */
int sub_350D40(Chr *chr);

/* src/h/ragdoll.c */
int sub_351580(void);
void sub_3516A0(Ragdoll *r);
void sub_351AF0(Prop *prop, Ragdoll *r, float dt);
void sub_351F30(Prop *a, Ragdoll *r);

/* src/j/assault27.c */
void sub_2740F0(int id, int recId);

/* src/j/checkpoint25.c */
void sub_25F0C0(void);

/* src/j/chrscript26_b19.c */
void sub_2649D0(Prop *p);
void sub_267790(Prop *prop);

/* src/j/kind1b2.c */
float sub_243920(Prop *p, Vec3 *from);

/* src/j/level25.c */
void sub_25C120(Player *player);

/* src/j/level25b.c */
int sub_257A40(int level);

/* src/j/monitor.c */
void sub_246E40(void);
void sub_247B30(Prop *p, Vec3 *out);

/* src/j/monitor2.c */
Prop *sub_248910(Prop *o);

/* src/j/patrol26.c */
void sub_26DE30(Prop *prop, ScriptStep *steps);

/* src/j/props24.c */
Prop *propGroupFirst(int name);

/* src/j/turret2.c */
void sub_249940(int unit);
void sub_24ABA0(void);

/* src/k/bossreact.c */
void sub_27FE90(Prop *prop);
void sub_2836D0(Prop *prop);
void sub_283ED0(Prop *prop);

/* src/k/chrscript2B.c */
void sub_2B53F0(Prop *prop);
#endif
