#ifndef SOUNDCALLS_H
#define SOUNDCALLS_H
#include "actors.h"
/* sounds, music and speech started from several areas: src/a/tex.c, src/b/music.c, music2.c, src/e/announcer.c. A header of its own, so that
   the number of declarations in the large ones stays */

/* a place that sounds, src/b/soundpads.c */
typedef struct SoundPad {       /* 100 bytes */
    int   id;                   /* 0x00 */
    int   handle;               /* 0x04 of the sound that plays, -1 = none */
    short room, sound;          /* 0x08 */
    short env[5];               /* 0x0C the first and the last go to the SoundRequest */
    float pitch;                /* 0x18 */
    Vec3  pos;                  /* 0x1C */
    float rect[4];              /* 0x28 left, right, front and back from pos */
    float floor, roof;          /* 0x38 from pos */
    float radius;               /* 0x40 without the flag 4 */
    float turn;                 /* 0x44 degrees */
    float falloff;              /* 0x48 how far it is heard outside */
    float falloffSide[4];       /* 0x4C more of it for each side of rect */
    unsigned char minVolume, maxVolume;     /* 0x5C percent */
    int   flags;                /* 0x60 1 heard, 2 belongs to a place without the flag 8, 4 a rectangle, 0x10 in no room */
} SoundPad;
ASSERT_SIZE(SoundPad, 100);
SoundPad *sub_44850(int id);    /* 0: there is none */

/* the music that can be chosen for a game */
typedef struct TrackChoice {
    int   track;                /* 0x00 -1, -2: worked out, src/b/music2.c */
    int   text;                 /* 0x04 its name */
} TrackChoice;
extern TrackChoice dword_537210[58];                        /* the loop of the menu in 0x2C78F0 ends behind 58 */

int sub_218D0(int sound, float volume);
int sub_21C80(int sound, float range, float volume, Vec3 *pos);
int sub_21E00(int sound, float volume, Vec3 *pos);
void sub_45A00(int track, int a);
void sub_46270(int a);
void sub_46CB0(int sound, int hasPos, int b);
void sub_45600(int handle, Vec3 *pos, float volume);
void sub_45610(int handle, Vec3 *pos);
void sub_164C40(Chr *chr, int text, int flags, int arg);
#endif
