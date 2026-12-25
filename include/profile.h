#ifndef PROFILE_H
#define PROFILE_H
/* Saved profiles and the 16 player slots that hold them. */
#include "types.h"
#include "actors.h"
#include "game.h"
#include "level.h"

/* kind of multiplayer game, 32 bytes, array at 0x4D1F78 by GameSetup.rules */
typedef struct ModeInfo {
    int   unk00;                /* 0x00 0 or 1 */
    int   mode;                 /* 0x04 for GameSetup.mode */
    int   flags;                /* 0x08 single bit, sub_2C9F00 */
    int   unk0C;                /* 0x0C 1 always, 2 only when the player slot has a value (src/k/mpmenu.c) */
    int   unk10, unk14;         /* 0x10 sub_2D2BE0 */
    short name, unk1A, unk1C;   /* 0x18 texts */
    short texture;              /* 0x1E */
} ModeInfo;
ASSERT_SIZE(ModeInfo, 32);
ASSERT_OFFSET(ModeInfo, name, 0x18);

/* set of characters or items, 68 bytes; earlier names: BotSet, CharacterSet, MpItemSet */
typedef struct IdSet {
    short id;                   /* 0x00 */
    short pad02;
    int   count;                /* 0x04 */
    int   item[15];             /* 0x08 -1 = none */
} IdSet;
ASSERT_SIZE(IdSet, 68);

/* weapon or character that can be chosen in a multiplayer game, 48 bytes, 150 at 0x521A18 */
typedef struct MpItem {
    char  unk00;
    char  group;                /* 0x01 */
    short unk02;
    int   id;                   /* 0x04 */
    short name;                 /* 0x08 text */
    short unk0A;
    int   value;                /* 0x0C returned by sub_2BE670 and sub_2BE690 */
    int   unk10;
    Cond  cond;                 /* 0x14 sub_2BE5E0 returns its address */
    union {
        int unk28[2];           /* old name of both, in src/l/setupMenu.c */
        struct {
            int voice;          /* 0x28 sound */
            int pose;           /* 0x2C into 0x5210F0 */
        };
    };
} MpItem;
ASSERT_SIZE(MpItem, 48);
ASSERT_OFFSET(MpItem, cond, 0x14);

/* the same packed, as saved in maps; 32 bytes. Was SavedCharacters and MpItemSetPacked. */
typedef struct SavedIds {
    unsigned char count;
    char  pad01;
    short item[15];
} SavedIds;
ASSERT_SIZE(SavedIds, 32);

typedef struct WeaponSet {      /* 164 bytes */
    int   count;                /* 0x00 */
    struct { short weapon, unk02, unk04, ammo; } slot[20];
} WeaponSet;
ASSERT_SIZE(WeaponSet, 164);

/* a bot set of the rules screen, 160 bytes, by GameSettings.weaponSet: one entry for each BotSlot */
typedef struct BotRow {
    int   on[10];
    int   strength[10];         /* 0x28 one of five steps, 0 to 4 (sub_2C1130), not kept while the handicap sets it; the word is a guess */
    int   team[10];             /* 0x50 */
    int   variant[10];          /* 0x78 of the character, which stands in weaponSets (sub_2BFFD0) (guess) */
} BotRow;
ASSERT_SIZE(BotRow, 160);

typedef struct GameLimits { int unk00, unk04, unk08, unk0C, unk10; } GameLimits;   /* limits of a game type, 20 bytes */

/* multiplayer settings of a profile, returned by sub_69640; ends at 0x1210 at the latest */
typedef struct GameSettings {
    int   unk000[3];
    int   unk00C;               /* 0x00C */
    int   unk010, unk014;
    int   unk018;               /* 0x018 0 and 2 become flag4 and flag5 of NetSettings, sub_196DE0 */
    int   unk01C, unk020;
    GameLimits types[12];       /* 0x024 by game type */
    int   music[8];             /* 0x114 */
    IdSet sets[6];              /* 0x134 own bot sets, numbered from 10 */
    WeaponSet weaponSets[6];    /* 0x2CC own weapon sets, numbered from 12 */
    int   itemSet;              /* 0x6A4 */
    int   weaponSet;            /* 0x6A8 */
    int   unk6AC;               /* 0x6AC line 18 of the rules screen */
    BotRow bots[18];            /* 0x6B0 by weaponSet */
    char  pad11F0[0x20];
} GameSettings;
ASSERT_SIZE(GameSettings, 0x1210);
ASSERT_OFFSET(GameSettings, music, 0x114);
ASSERT_OFFSET(GameSettings, sets, 0x134);
ASSERT_OFFSET(GameSettings, weaponSets, 0x2CC);
ASSERT_OFFSET(GameSettings, itemSet, 0x6A4);
ASSERT_OFFSET(GameSettings, bots, 0x6B0);

/* best result, 24 bytes; sub_69930(slot, n) returns the n-th */
typedef struct Score {
    int   unk00;
    int   unk04, unk08;         /* 0x04 byte_545D00 chooses the one that is uploaded, sub_35FA30 */
    int   value;                /* 0x0C */
    int   unk10;
    unsigned char flags;        /* 0x14 1 changed since the last upload; 3 bytes nobody uses behind it */
} Score;
ASSERT_SIZE(Score, 24);

/* what a profile adds up over all games, 736 bytes: sub_238670 */
typedef struct StatTotals {
    int   games;                /* 0x000 */
    int   unk04;                /* 0x004 of them, in the story (guess) */
    int   unk08;                /* 0x008 levels finished */
    float unk0C;                /* 0x00C seconds */
    int   unk10, unk14;         /* 0x010 opponents beaten, times beaten */
    int   unk18, unk1C;         /* 0x018 the most in a row, the most in a short time */
    int   unk20, unk24;         /* 0x020 shots, hits */
    float unk28, unk2C, unk30, unk34;
    int   unk38, unk3C, unk40, unk44, unk48;
    int   hits[71];             /* 0x04C by weapon; 70 stands for something else */
    float time[71];             /* 0x168 */
    int   unk284, unk288;
    int   unk28C, unk290;
    float unk294;               /* 0x294 metres */
    float unk298;               /* 0x298 seconds */
    float seconds;              /* 0x29C as the character that belongs to the level, sub_652C0 (guess) */
    float unk2A0;               /* 0x2A0 seconds */
    char  medals[59];           /* 0x2A4 1 = won */
} StatTotals;
ASSERT_OFFSET(StatTotals, medals, 0x2A4);
ASSERT_SIZE(StatTotals, 0x2E0);

/* what a profile has achieved, 3148 bytes: sub_69900(slot), or the spare copy at 0x6F11C0. Was Profile in g and l. */
typedef struct Progress {
    int   unk000;
    int   unk004;               /* 0x004 */
    int   items[160];   /* 0x008 counts by MpItem, sub_668F0 */
    TimeCheck times[13];        /* 0x288 sub_69980 */
    Score best[16][3];          /* 0x490 rows 0-6 (sub_66100) and 7-15 (sub_660C0) */
    StatTotals totals;          /* 0x910 */
    int   unlocked;             /* 0xBF0 one bit per feature */
    int   levels[2][3];         /* 0xBF4 bits of finished levels per difficulty */
    int   challenges[4][4];     /* 0xC0C bits of won challenges per medal */
} Progress;
ASSERT_SIZE(Progress, 3148);
ASSERT_OFFSET(Progress, best, 0x490);
ASSERT_OFFSET(Progress, totals, 0x910);
ASSERT_OFFSET(Progress, unlocked, 0xBF0);

/* where the profile in a slot came from, 64 bytes. Was PlayerData (b) and ProfileInfo (f). */
typedef struct SlotInfo {
    int   active;               /* 0x00 */
    char  name[32];             /* 0x04 */
    int   unk24, unk28;         /* 0x24 device and checksum, sub_697D0 */
    int   unk2C;                /* 0x2C */
    int   unk30;
    int   loaded;               /* 0x34 */
    int   unk38;
    struct PlayerSlot *slot;    /* 0x3C */
} SlotInfo;
ASSERT_SIZE(SlotInfo, 64);

/* 8020 bytes, 16 at 0x7BEDC0; the saved profile is the same record (checksummed with info cleared). Was Profile in f. */
typedef struct PlayerSlot {
    SlotInfo *info;             /* 0x0000 0 = free */
    PlayerSettings settings;    /* 0x0004 */
    GameSettings game;          /* 0x0080 */
    Progress progress;          /* 0x1290 */
    int   unk1EDC;
    int   version;              /* 0x1EE0 must be 2 */
    char  pad1EE4[0x70];
} PlayerSlot;
ASSERT_SIZE(PlayerSlot, 8020);
ASSERT_OFFSET(PlayerSlot, progress, 0x1290);
ASSERT_OFFSET(PlayerSlot, version, 0x1EE0);

/* start of a recorded game, dword_6F1E10; the recording follows at 0x140 */
typedef struct ReplayHeader {
    unsigned int crcAll;        /* 0x00 from size to the end of the recording */
    unsigned int crcStart;      /* 0x04 the header from size on, 308 bytes */
    unsigned int crcData;       /* 0x08 the recording */
    int   size;                 /* 0x0C */
    GameSetup setup;            /* 0x10 sub_67280 */
    PlayerSettings settings;    /* 0xB0 */
    unsigned char aspectX, aspectY;         /* 0x12C dword_4C0458, dword_4C045C */
    unsigned char ticksPerSecond;   /* 0x12E dword_4E8CEC */
    unsigned char dateOrder;    /* 0x12F dword_74CF60 + 1 */
    int   score;                /* 0x130 of a challenge, sub_19FF60 */
    char  pad134[0xC];
} ReplayHeader;
ASSERT_SIZE(ReplayHeader, 0x140);
ASSERT_OFFSET(ReplayHeader, settings, 0xB0);

PlayerSettings *sub_69620(int slot);
GameSettings *sub_69640(void);
Progress *sub_69900(int slot);
ReplayHeader *sub_69E60(void);

extern PlayerSlot g_playerSlots[16];
extern Progress *dword_6F1E0C;                              /* progress of the current profile: sub_1CD560 and others read fields through sub_69630() */
extern Progress dword_6F11C0;                               /* used when a slot is empty */
extern ReplayHeader *dword_6F1E10;
extern MpItem unk_521A18[150];
extern ModeInfo dword_4D1F78[20];
Cond *sub_2BE5E0(int weapon, int variant);
void sub_2D39E0(IdSet *bots);
IdSet *sub_2D3A30(int local);
PlayerSlot *playerSlotGet(int player);
void playerSlotRelease(PlayerSlot *slot);                         /* free it */

void sub_697D0(int slot, int device, int checksum);

int sub_69750(int slot);
IdSet *sub_6BD30(void);
extern IdSet unk_518BF8[41];                                /* by LevelSetup.botSet, up to 40; 13 to 21 can be chosen, as the sets 1 to 9 */
#endif
