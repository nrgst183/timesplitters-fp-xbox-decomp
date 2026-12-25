#ifndef SOUND_H
#define SOUND_H
#include "types.h"

/* Request to play a sound: defaults from sub_45390, played by sub_45820. 48 bytes. Was Sound and SoundParams. */
typedef struct SoundRequest {
    int   id;                   /* 0x00 */
    int   delay;                /* 0x04 ticks until it starts, counted down at 0x458ED */
    float unk08;                /* 0x08 1.0 */
    union { int unk0C; struct { char env0, env4; }; };          /* 0x0C the first and the fifth of the numbers of a sound pad */
    int   flags;                /* 0x10 20 */
    float unk14;                /* 0x14 1.0; volume in g/weaponScripts2.c, pitch in j/propsound.c: not settled */
    float volume;               /* 0x18 1.0 (sub_21860, sub_218A0) */
    Vec3  pos;                  /* 0x1C */
    char  hasPos;               /* 0x28 */
    float range;                /* 0x2C 50.0 */
} SoundRequest;
ASSERT_SIZE(SoundRequest, 48);
ASSERT_OFFSET(SoundRequest, pos, 0x1C);
ASSERT_OFFSET(SoundRequest, range, 0x2C);

/* a song or stream started for a prop, 12 bytes, 4 at dword_6D6028 */
typedef struct SoundRef { int unk00, handle; short unk08, unk0A; } SoundRef;     /* unk08: 1 has a place, 2 */
ASSERT_SIZE(SoundRef, 12);

extern int dword_535EA8[87][14];                            /* songs by stage: sub_6A590 gives the place in g_stages, 0 to 86 */
void sub_45390(SoundRequest *request);                      /* defaults */
int sub_45820(SoundRequest *request);                       /* play; returns a handle */
int sub_21780(int sound);
void sub_45460(int handle);                                 /* stop */
void sub_454B0(int handle, float pitch);
int sub_45500(int handle);
int sub_45540(int handle);
void sub_45590(int sound);                                  /* preload */
void sub_45AB0(void);
void sub_45AF0(void);
int sub_468A0(int *handle, Vec3 *pos, int sound, float volume, float range, float pitch, int flags);
void musicOpen(int slot, int track);
void musicPlay(int slot, int loop);
void sub_28A80(float percent);

void sub_46570(int *handle, float, float, Vec3 *pos);       /* let go of a running sound; pos 0: stop it at once */
int sub_46D80(int, float, float, float, int, int);

struct Chr;
int stateGet(int state);
int stateSet(int state, int value);                         /* the old value */
void sub_214C0(void);
int sub_217B0(int sound, Vec3 *pos);
int sub_21910(int sound, float volume, Vec3 *pos);
int sub_21D00(int sound, float range, float unk14, float volume, Vec3 *pos);
void sub_22FF0(void);
void sub_459D0(void);
void sub_459E0(void);
int sub_45AA0(void);
void sub_45CF0(struct Chr *chr, Vec3 *pos);
void sub_46280(int track);
void sub_46A00(int sound, float a, float b, float c);
void sub_46AB0(int sound, float range, float volume, Vec3 *pos);

extern float dword_7E71F0;                                  /* sound volume */
void sub_462B0(int);
extern int dword_4CB54C;
extern float dword_4D1838;
extern float dword_4D183C;
extern float dword_4D1840;
extern float dword_4D1848;
extern int dword_4D184C;
extern int dword_4D1850;
extern int dword_4D1854;
extern int dword_5236B4;
extern int dword_5236B8;
extern int dword_6D5EBC;
extern int dword_6D5EC0;
extern SoundRef dword_6D6028[4];
extern int dword_7613D0;
extern int dword_761404;
int sub_21800(int sound, Vec3 *pos);
int sub_21C10(int sound, float range, float volume, Vec3 *pos);
int sub_461C0(int text);
typedef struct SoundInfo {
    int   size;                 /* 0x00 bytes */
    unsigned char rate;         /* 0x04 index into 0x4CA9B8 */
    unsigned char volume;       /* 0x05 percent */
    short unk06;
    int   flags;                /* 0x08 */
    int   loaded;               /* 0x0C more than 0: loaded */
    int   unk10;
} SoundInfo;     /* 20 bytes, 5703 at off_4CA9B4; flags 0x10: goes on until it is stopped */
#endif
