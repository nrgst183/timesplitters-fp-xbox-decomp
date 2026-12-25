#ifndef MATCHVARS_H
#define MATCHVARS_H
#include "types.h"
#include "actors.h"
#include "level.h"
#include "game.h"
#include "profile.h"
/* variables and functions of a running game that several areas use: src/b/game.c, src/c/playerstate.c, src/e/objlists.c. A header of its own, so that
   the number of declarations in the large ones stays */

extern int dword_6D60A8, dword_6D60D8, dword_6D7C5C, dword_6F11B8, dword_6F11BC, dword_7B65C0;
extern int dword_75F6EC;                                    /* 1: the ball is carried by its character: a guess */
extern int dword_7DE464;                                    /* points that end the game */
extern int dword_7DE468;
extern short word_513DE8[59];                                /* names of the medals */
extern int dword_4D1938;
extern float dword_7B0CBC;                                  /* how fast the view turns, degrees per second (guess) */
extern GameSetup dword_7EB300;                              /* the game the command line asks for */
/* the weapon sets that can be chosen, 0 to 11: the entries 27 to 38 of the table that LevelSetup.chrSet, up to 29, goes through; needs level.h and profile.h */
#define WEAPON_SETS ((WeaponSet *)&dword_53D2D0[27])
extern WeaponSet unk_53E41C[];                              /* the same place, used by nobody: without this name here sub_15E4F0 has other code */
extern Pickup *g_pickups;
extern int g_numPickups;
extern NamedObj dword_7A3620[20], dword_7A36E0[25];         /* named props; dword_74C398 and dword_74C390 count them */
extern int dword_74C390, dword_74C398;
int  sub_60920(Clock *scene);
void sub_CF370(Player *p, float speed);
void sub_D7BC0(Chr *chr);
void sub_B80A0(KeyedProp *keyed);
extern float dword_7A36C0;                                  /* seconds of the mode in b/game.c with one player who gets faster */
/* what the search for the best prop at a place of the picture asks, src/j/level25.c (sub_25B770) and pickprop.c (sub_25B910); 0: does not ask.
   In this order: which props count, a factor for the distance (taken squared), something taken off it, the test at the end instead of the line of sight, a second test with the
   place on the screen */
extern int   (*dword_78B540)(int, Prop *prop);
extern float (*dword_78B544)(int, Prop *prop, float square, float x, float y);
extern float (*dword_78B548)(int, Prop *prop, float x, float y);
extern int   (*dword_78B54C)(int, Prop *prop, float x, float y, float reach);
extern int   (*dword_78B550)(int, Prop *prop, float x, float y, float reach);
#endif
