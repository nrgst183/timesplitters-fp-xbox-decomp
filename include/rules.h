#ifndef RULES_H
#define RULES_H
#include "actors.h"
#include "profile.h"
/* players, points, rules, statistics and what is unlocked, for the screens and the network: src/b/game.c, score.c, stage.c, src/g/unlocks.c,
   src/i/stats.c. A header of its own, so that the number of declarations in the large ones stays */

int sub_64DD0(int second, int id);
int sub_64E20(int id);
int sub_64EA0(int rules);
float sub_65270(void);
int sub_641C0(int i);
void sub_644D0(Chr *chr, int victim, int points);
char *sub_69720(int slot);
PlayerSlot *sub_69D90(int i, char *name, SlotInfo *info);
int sub_696D0(int slot);
int sub_6B2B0(int filter);
void challengeStatAdd(int stat, int player, float value);
float challengeStatGet(int stat, int player);
void sub_238670(StatTotals *totals, int player);                    /* the results of a game */
int sub_1CD2A0(int unused);
int sub_1CD980(int id, int group);
void sub_35E6A0(int publicSlots, int privateSlots, int filled);
int padUpdateMapping(void);
#endif
