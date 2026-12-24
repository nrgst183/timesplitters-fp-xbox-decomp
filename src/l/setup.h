#ifndef L_SETUP_H
#define L_SETUP_H
/* records of the setup screens of a multiplayer game: setupMenu.c, frontStart.c */
#include "actors.h"

typedef struct {                /* one bot, 28 bytes */
    int   chr;                  /* 0x00 -1 = none */
    int   team;                 /* 0x04 */
    int   unk08;
    int   on;                   /* 0x0C */
    int   player;               /* 0x10 -1 = computer */
    int   unk14, unk18;
} BotSlot;

/* the character that a player has chosen and that turns in his part of the setup screen, 364 bytes */
typedef struct {
    int   chr;                  /* 0x000 */
    int   variant;              /* 0x004 */
    int   place[64];            /* 0x008 by group: which of its characters */
    int   group;                /* 0x108 */
    int   team;                 /* 0x10C line of the list of teams */
    int   line;                 /* 0x110 line of the list of modes (guess) */
    signed char repeat[4];      /* 0x114 for how long up, down, left and right have been held */
    int   unk118;
    float bars;                 /* 0x11C how far the bars of its values are out */
    int   unk120;
    float unk124;
    float unk128;               /* 0x128 it is drawn with (1 - unk128) * unk12C */
    float unk12C;
    int   unk130, unk134, unk138, unk13C;
    Prop *weapon;               /* 0x140 */
    float unk144;               /* 0x144 place[group] while the list moves */
    float unk148;               /* 0x148 the same of the group */
    float unk14C;               /* 0x14C first group on the screen */
    int   unk150;
    Prop *prop;                 /* 0x154 */
    int   unk158;               /* 0x158 variant of the model that is loaded */
    int   unk15C;
    int   first, count;         /* 0x160 blocks for its model */
    int   sound;                /* 0x168 its voice, as it is loaded */
} ChrPreview;
ASSERT_SIZE(ChrPreview, 364);
ASSERT_OFFSET(ChrPreview, group, 0x108);
ASSERT_OFFSET(ChrPreview, unk12C, 0x12C);
ASSERT_OFFSET(ChrPreview, prop, 0x154);

/* the weapon in the hand of a character of the setup screen */
typedef struct { int anim[3]; int model; } WeaponPose;

extern BotSlot    dword_75FD90[10];
extern ChrPreview dword_78A140[4];
extern WeaponPose unk_521888[25];
#endif
