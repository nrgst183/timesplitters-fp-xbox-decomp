#ifndef GAMECALLS_H
#define GAMECALLS_H
#include "types.h"
#include "actors.h"
#include "game.h"
#include "loadList.h"
/* the running game: players, goals, modes, files, controllers, music, for other areas. A header of its own, so that the number of declarations in the large ones stays */

/* src/a/online.cpp: the size of the picture */
int sub_3C400(void);
int sub_3C410(void);

/* src/b/circle.c */
float sub_471A0(float x, float z, float radius, float dx, float dz, float ax, float az, float bx, float bz, float *normal);
int sub_477B0(Vec3 *from, Vec3 *way, Vec3 *a, Vec3 *b, Vec3 *c, Vec3 *hit, Vec3 *normal);

/* src/b/csstream.c */
void sub_61910(void);
void sub_61E60(void);
void *sub_6F960(void);

/* src/b/cutscene.c, small.c */
int sub_6F5C0(char *name);
void sub_6F4B0(char *name, char *streams);
int sub_646A0(Chr *chr);

/* src/b/game.c */
void sub_64FC0(char *dst, int time);
void sub_65940(GameSetup *setup);
void sub_65C70(void);
void sub_65D20(void);
int sub_66520(int i, float alpha);

/* src/b/loadlist.c */
LoadFile *sub_631C0(char *name);
LoadFile *sub_63310(char *name);
void sub_63730(void);

/* src/b/music.c */
void sub_454E0(int handle, int a, int b);
int sub_45A60(void);   /* the track that is played */
void sub_45B30(float a);

/* src/b/music2.c */
void sub_46C40(int a, int all);

/* src/b/pad.c */
int padGetPressed(int player);
void sub_428D0(void);
void sub_42920(int player, float a);
void sub_42FD0(void);
void sub_438B0(void);
void sub_43AF0(int player, void *data, int size);

/* src/b/small.c */
void sub_69E80(int unused);

/* src/b/stage.c */
void playerSlotMove(int dst, int src);
void sub_6B2D0(Callback *a);
int sub_6C890(int filter, int sections);

/* src/c/csplay.c, src/h/screenText.c: an actor of the running cut-scene, in one pass; drawn over the picture */
void sub_99D50(CutsceneActor *actor, int pass);
void sub_344290(CutsceneActor *actor);

/* src/e/loadbar.c */
unsigned int sub_154B50(float *hsv);
void loadProgressSet(float progress);

/* src/g/unlocks.c */
int levelFinished(int level, int difficulty, int exact, int mode);
int sub_1CD890(int level, int unused, int mode);
int sub_1CD9F0(int i);
int sub_1CDA20(int set);

/* src/h/phase.c: for the effects of a cut-scene */
void sub_347DD0(int kind, float amount, struct Clock *scene, int *actors);
void sub_347EF0(int kind, float amount, struct Clock *scene, int actor, Prop *prop);
void sub_347FA0(float amount);

/* src/i/gamemode.c */
void sub_22CD30(void);
int sub_22DEC0(void);
void sub_22B410(int *kind, float *turn, float *raise);
char *sub_2306B0(int mode, int which);
char *sub_231FB0(int mode);

/* src/i/igcs.c */
int igcsIsSeen(int igcs);

/* src/i/objective.c */
int sub_227750(int objective, int text, int easy, int normal, int hard, int filter);
int sub_227880(int target);
void sub_227C50(void);
void sub_228180(void);

/* src/i/scripts207.c */
void sub_20AA40(Prop *prop);

/* src/i/scripts210.c */
void sub_2113E0(Vec3 *pos, Vec3 *push, Vec3 *angles, Vec3 *place, int *room, float *seconds);

/* src/i/scripts218.c */
void sub_218EB0(void);
void sub_219CA0(void);

/* src/i/stats.c */
void challengeStatSet(int stat, int player, float value);
float statGet(int stat, int player);

/* src/i/zone.c */
int sub_232100(void);
int sub_232F40(int *nodes, Vec3 *points, Prop **props, int max);
int sub_233250(int node);

/* src/j/anim25.c */
int sub_257900(int level);
#endif
