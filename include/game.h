#ifndef GAME_H
#define GAME_H
#include "types.h"
/* State of the running game that every system looks at. */

/* What is being played, 160 bytes. Three copies: being set up at 0x78AD58, saved at 0x7DE340, and in use at 0x7DE400.
   Sent to clients as NetSession.rules. The one in use is still declared field by field: byte_7DE402, byte_7DE414[] (chr),
   byte_7DE424[] (team), byte_7DE454 (stage), byte_7DE455 (mode), byte_7DE456 (rules), byte_7DE457 (difficulty),
   g_gameFlags (flags), dword_7DE45C (flags2), dword_7DE470, dword_7DE474, byte_7DE499. */
typedef struct GameSetup {
    char  unk00, unk01;
    char  unk02;                /* 0x02 */
    unsigned char numUnk04;     /* 0x03 */
    unsigned char unk04[16];    /* 0x04 numbers from 1, sub_670C0 */
    unsigned char chr[16];      /* 0x14 character of each player */
    char  team[16];             /* 0x24 */
    char  unk34[16];            /* 0x34 a number for each player */
    signed char unk44[16];      /* 0x44 per player */
    char  stage;                /* 0x54 signed: movsx in 11 places */
    unsigned char mode;         /* 0x55 10 = story */
    unsigned char rules;        /* 0x56 */
    unsigned char difficulty;   /* 0x57 */
    int   flags;                /* 0x58 */
    int   flags2;               /* 0x5C */
    int   unk60, unk64, unk68;  /* 0x60 */
    union { int unk6C[2]; struct { int unk6C_, challenge; }; };     /* 0x70 number of the challenge */
    int   unk74;                /* 0x74 */
    unsigned char unk78[16];    /* 0x78 set by the numbers in unk04 */
    char  pad88[4];
    float unk8C;                /* 0x8C */
    int   unk90;                /* 0x90 -1, sub_1B52B0 */
    int   unk94;
    char  pad98;
    unsigned char unk99;        /* 0x99 */
    char  pad9A;
    signed char cutscene;       /* 0x9B sub_65940, -1 none: sub_1B52B0 */
    char  slots[3];             /* 0x9C public, private and filled, for sub_35E6A0: signed there */
    char  unk9F;
} GameSetup;
ASSERT_SIZE(GameSetup, 160);
ASSERT_OFFSET(GameSetup, stage, 0x54);
ASSERT_OFFSET(GameSetup, unk74, 0x74);
ASSERT_OFFSET(GameSetup, unk99, 0x99);
ASSERT_OFFSET(GameSetup, slots, 0x9C);
ASSERT_OFFSET(GameSetup, unk78, 0x78);
typedef struct CutsceneActor {
    int   anim;                 /* 0x00 animation number */
    float start, end;           /* 0x04 seconds; start taken from Clock.unk08, sub_60670 */
    int   unk0C[2];
    char *data;                 /* 0x14 sub_60880 */
    struct Prop *prop;          /* 0x18 sub_257F10 */
    struct Pose *pose;          /* 0x1C sub_3471E0 */
    int   started;              /* 0x20 */
    int   other;                /* 0x24 the actor whose data it takes, -1 its own */
    int   flags;                /* 0x28 1: drawn by h/phase.c instead, sub_347DD0 */
} CutsceneActor;
ASSERT_SIZE(CutsceneActor, 44);

/* the running cut-scene, returned by sub_98DA0; was also AnimPos and Cutscene */
typedef struct Clock {
    int   length;               /* 0x00 frames */
    int   start;                /* 0x04 tick */
    float unk08;                /* 0x08 seconds since */
    int   frame;                /* 0x0C */
    float unk10;                /* 0x10 sub_6F150 */
    float unk14;                /* 0x14 seconds at the end in which it is ending */
    float unk18;                /* 0x18 seconds that it still waits at the end */
    int   unk1C;                /* 0x1C it is ending(?) */
    int   unk20;                /* 0x20 it is running; no black at the end */
    int   numActors;            /* 0x24 */
    int   unk28;
    int   numPoses;             /* 0x2C > 0: some are poses (guess) */
    CutsceneActor actors[60];   /* 0x30 numActors; the whole is 0xA80 bytes, sub_6EE10 */
} Clock;

/* the best times for a level, one for each difficulty (sub_668F0). Kept twice so that a changed one shows: `seconds` beside `samples`, sub_173E0 and
   sub_17440; `best` is the one without a check, which the page of statistics shows (sub_2CD7D0). The names are guesses */
typedef struct TimeCheck {
    float seconds[3];           /* 0x00 checked against samples */
    float best[3];              /* 0x0C */
    unsigned char changed;      /* 0x18 one bit for each of `seconds`, sub_35FA30 */
    int   samples[3];           /* 0x1C */
} TimeCheck;
ASSERT_SIZE(TimeCheck, 40);                                 /* the step in sub_69980 */

/* results of a player, 104 bytes, 16 at 0x6F0B08; filled by sub_63EB0 from the characters, or by sub_64C60 from a packet */
typedef struct Name17 { short c[17]; } Name17;
typedef struct PlayerResult {
    char  unk00;                /* 0x00 Chr.index */
    signed char team;           /* 0x01 compared with a team in sub_657A0 */
    union {                     /* 0x02 */
        Name17 name;            /* old name, wrong */
        struct { short kills[16], unk22; }; /* Chr.kills by victim, Chr.unkA50 */
    };
    char  name24[42];           /* 0x24 text at Chr.name */
    short unk4E;                /* 0x4E Chr.unkA52 */
    short score;                /* 0x50 */
    int   unk54;                /* 0x54 Chr.unkA64 */
    int   place;                /* 0x58 Chr.rank */
    int   time, lives;          /* 0x5C */
    short type48;               /* 0x64 */
    char  unk66;                /* 0x66 byte 0xC0D of Chr */
    char  pad67;
} PlayerResult;
ASSERT_SIZE(PlayerResult, 104);
ASSERT_OFFSET(PlayerResult, unk4E, 0x4E);
ASSERT_OFFSET(PlayerResult, place, 0x58);

extern PlayerResult unk_6F0B08[16];
PlayerResult *sub_63EA0(int player);

extern unsigned char byte_7DE455;                           /* game mode, 10 = story. Unsigned: only movzx in the original (27 places) */
extern unsigned char byte_7DE456;                           /* game type; unsigned for the same reason */
extern unsigned int g_gameFlags;       /* 0x7DE458; unsigned: shifted with shr in sub_353400 */
extern char byte_7DE402;                                    /* signed: compared with jle in sub_158C80 */
extern int dword_7DE45C;
extern float dword_4E794C;                                  /* time scale */
extern volatile int dword_7497A8;                           /* frame counter; also counted by the thread of the loading bar */
extern int g_numPlayers;                                    /* local players */
extern Clock *dword_70E164;
extern GameSetup dword_78AD58;                              /* the game being set up */
extern GameSetup dword_7DE340;                              /* the game in use */
extern int dword_78AD24;                                    /* settings changed, bit 16 */
int gameModeGet(void);                                       /* dword_7DE470 */
void sub_658D0(GameSetup *setup);

struct Prop;
int sub_61570(struct Prop *prop, unsigned short flags);
int sub_61D20(int id);
int sub_61E90(int id, int now);
int sub_61EE0(int player);
void sub_63EB0(void);
int sub_64160(int player);
void sub_64180(int player, int a);
int sub_64CE0(void);
int sub_64D10(void);
int sub_64E70(int a, int b);
int sub_65250(void);
void sub_653B0(int a);
void sub_65420(void);
void sub_65470(void);
int sub_66560(void);
void sub_668F0(void);
TimeCheck *sub_69980(int slot, int n);                      /* times of a level */
void sub_67450(int places);
void sub_69A60(int);
Clock *sub_98DA0(void);
void sub_1C4400(void);
int sub_1CD040(void);
void sub_1CD200(int on);
int sub_1CD940(int cheat);
int sub_1CD9D0(int i);
int sub_1CEB00(int level);
void sub_235630(void);
void statAdd(int stat, int player, float value);
int igcsGetCurrent(void);

void *sub_69E70(void);
int propNameIndex(unsigned int name);

struct Score;
struct Score *sub_69930(int slot, int n);

struct Chr;
void sub_64460(struct Chr *chr, int points);

extern int dword_79094C;                                    /* level number; 100 and above are menus */
extern int dword_4E8CEC;                                    /* ticks per second */
extern int dword_7DE318;                                    /* tick */
extern int dword_4E7944;                                    /* ticks since the last update */
extern float dword_4E7948;                                  /* length of this tick, not slowed down */
extern int dword_7DE30C;                                    /* stage of the match, 7 = playing */
extern int dword_7DE304;
extern int dword_6B7AA8;                                    /* set while memory is kept over a level change */
extern int dword_78AD2C;                                    /* kind of game being set up */
extern int dword_78AD20;                                    /* kind of game to go back to */
extern int dword_78AD34;                                    /* profile (player slot) being edited */
extern int dword_5236C4;                                    /* number of players who joined */
extern int dword_7A2958;                                    /* number of bots */
extern int dword_7A2BC8;                                    /* one bit for each player that is out: a guess */
extern int dword_7497B0;
extern int dword_790954;                                    /* cheats chosen, one bit each */
extern int dword_790958;
extern signed char byte_7DE454;                             /* stage of the game in use */
extern unsigned char byte_7DE457;                           /* difficulty */
extern int dword_7DE470;                                    /* game mode, gameModeGet */
extern int dword_7DE474;
extern int dword_7DE494;
extern unsigned char byte_7DE498;                           /* the player who may not pick up guns in game type 17 */
extern unsigned char byte_7DE499;
extern unsigned char byte_7DE49A;
extern signed char byte_7DE49B;                             /* cut-scene */
extern int dword_7DE4C0[16];
int sub_230670(void);
int sub_2BEAA0(void);
extern int dword_4E7940;                                    /* frames elapsed in this update */
extern int dword_519750;
extern int g_padMap[4];
extern int dword_6B98A4;
extern int dword_6F1188;                                    /* the results are final */
extern int dword_6F118C;
extern int dword_6F11A4;
extern int dword_6F11B0;
extern int dword_6F11B4;
extern int dword_74CF60;                                    /* date order: 0 = month first */
extern int g_allUnlocked;
extern int dword_75AF14;
extern int dword_75AF18;
extern int dword_75C088[2];
extern int dword_7613DC;
extern int dword_78AD48;
extern int dword_78AD4C;
extern int dword_78AD54;
extern int dword_78AE00;                                    /* title state: 0 running, 1 timed out, 2 finished */
extern int dword_7BB248;
extern float dword_7DE300;
extern int dword_7DE310;
extern int dword_7DE314;
extern signed char byte_7DE444[16];                         /* GameSetup.unk44 of the game in use */
extern char byte_7DE400;
extern unsigned char byte_7DE424[];
extern int dword_7DE460;
extern float dword_7DE4A4;
extern int dword_7DE500[4];
extern unsigned short word_7E7240;
int sub_64CD0(void);
extern Clock dword_7BB260;                                 /* the one cut-scene */
extern unsigned char byte_7DE414[];                         /* character of each player in the game in use */
float sub_17440(int i, TimeCheck *times);
void sub_64810(int loaded);
void sub_65040(char *dst, int time);
float sub_350CF0(int type);
extern int dword_7E7260;
void statAddWeapon(int stat, int player, int weapon, float value);
extern unsigned char byte_7DE403;
extern int dword_6D6138;
extern int dword_74CF64;
extern float dword_7AD290;                                  /* like dword_7AD294 */
extern float dword_7AD294;                                  /* ticks per second */
float levelTimerSeconds(void);
#endif
