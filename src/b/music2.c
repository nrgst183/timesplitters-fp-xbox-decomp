/* 0x045D60-0x046CB0: current track state. sub_45A00 calls into here without inlining,
   so this is a separate translation unit from music.c */
#include <string.h>
#include "types.h"

#include "sound.h"
#include "editor.h"
#include "maths.h"
#include "random.h"
#include "profile.h"
#include "game.h"
#include "pak.h"
#include "text.h"
#include "actors.h"
#include "level.h"
#include "system.h"
#include "scenes.h"
#include <math.h>
#include "soundcalls.h"
#include "gamecalls.h"

extern float dword_4D1844;

extern struct { int track; int unk04; } dword_537210[];
extern int dword_5371B0[];
extern int dword_4CB548;

int sub_45790(float a), sub_45A50(void);
void sub_46BC0(int sound, int *handle, int hasPos);
void sub_454C0(int handle, float a), sub_454D0(int handle, float a);
int sub_21ED0(int sound, float range, float volume, float unk08, float unk14, Vec3 *pos, int flags);
int sub_21F60(int sound, float volume, float unk14, int flags);

typedef struct FadingSound {    /* 28 bytes: a sound nobody holds any more, that gets quieter until it ends */
    int   handle;               /* 0x00 -1: free */
    float volume;               /* 0x04 */
    float step;                 /* 0x08 for each unit of time */
    short hasPos;               /* 0x0C */
    Vec3  pos;                  /* 0x10 */
} FadingSound;
extern FadingSound dword_6D5EC8[10];

typedef struct RecentSound { int handle; float volume, weight; } RecentSound;
extern RecentSound dword_6D5FE0[6];

static __forceinline float absf(float f)
{
    int bits = *(int *)&f & 0x7FFFFFFF;
    return *(float *)&bits;
}

int sub_45D60(int i) { return (dword_4CB54C & (1 << i)) != 0; }

void sub_46260(float a) { dword_4D1838 = a; }
void sub_46270(int a) { dword_6D5EC0 = a; }
void sub_46280(int track)
{
    dword_4D184C = track;
    dword_4D1850 = track;
    dword_4D183C = dword_4D1840 * dword_4D1848;
}

void sub_462B0(int a) { dword_4D1850 = a; }
void sub_462C0(float a) { dword_4D1848 = a; }

int  sub_462D0(void) { return dword_4D1854; }
void sub_462E0(void) { dword_4D1854 = dword_4D1850; }

/* the louder something else(?), the quieter the music */
void sub_462F0(float loud)
{
    loud = (float)sqrt(loud);
    loud = loud > 1.0f ? 1.0f : loud < 0.0f ? 0.0f : loud > 1.0f ? 1.0f : loud;
    dword_4D1840 = 1.0f - loud * 0.4f;
}

/* each tick: the volume of the music goes towards where it should be, and the track changes when it is silent */
void sub_46350(void)
{
    int playing;
    float target;

    sub_45790(dword_4D1840 * 0.75f + 0.25f);
    if (sub_45A50()) {
        if (!dword_6D5EC0)
            sub_45AF0();
        return;
    }
    playing = sub_45AA0();
    if (dword_4D1850 != dword_4D184C || dword_6D5EC0)
        target = 0.0f;
    else
        target = dword_4D1848 * dword_4D1840;
    if (playing)
        approachValue(&dword_4D183C, target, dword_4D1838);
    else
        dword_4D183C = target;
    if (dword_4D183C <= 0.01f) {
        if (dword_4D1850 != dword_4D184C)
            sub_45A00(dword_4D1850, 1);
        if (dword_6D5EC0)
            sub_45AB0();
    }
    if (!(absf(dword_4D183C - dword_4D1844) < 0.005f) && playing) {
        sub_45B30(dword_4D183C * 100.0f);
        dword_4D1844 = dword_4D183C;
    }
}

void sub_464A0(void)
{
    int i;

    dword_7E71F0 = 1.0f;
    for (i = 0; i < 10; i++)
        dword_6D5EC8[i].handle = -1;
    for (i = 0; i < 6; i++) {
        dword_6D5FE0[i].handle = -1;
        dword_6D5FE0[i].volume = 0.0f;
        dword_6D5FE0[i].weight = 0.0f;
    }
}

void sub_46570(int *handle, float volume, float step, Vec3 *pos)
{
    int i;

    if (*handle >= 0) {
        for (i = 0; i < 10; i++) {
            if (dword_6D5EC8[i].handle < 0) {
                dword_6D5EC8[i].handle = *handle;
                dword_6D5EC8[i].volume = volume;
                dword_6D5EC8[i].step = step;
                dword_6D5EC8[i].hasPos = 0;
                if (pos) {
                    dword_6D5EC8[i].pos.x = pos->x;
                    dword_6D5EC8[i].pos.y = pos->y;
                    dword_6D5EC8[i].pos.z = pos->z;
                    dword_6D5EC8[i].hasPos = 1;
                }
                *handle = -1;
                return;
            }
        }
        sub_45460(*handle);
        *handle = -1;
    }
}

/* each tick: the volume for players at a screen, and the sounds that fade */
void sub_46610(void)
{
    float sum = 0.0f, count = 0.0f;
    int i;

    for (i = 0; i < g_numPlayers; i++) {
        if (g_players[i].controller > -1) {
            float volume = 1.0f;
            if (S32(&g_players[i], 0x114) == 0x2000) {
                Prop *screen = sub_36CF00(dword_7B0C7C);
                if (screen && (U8(screen->data, 0x1A) & 4))
                    volume = 0.4f;
            }
            sum += volume;
            count += 1.0f;
        }
    }
    if (count != 0.0f)
        approachValue(&dword_7E71F0, sum / count, dword_4E794C * 0.05f);
    for (i = 0; i < 10; i++) {
        FadingSound *fade = &dword_6D5EC8[i];
        if (fade->handle >= 0) {
            fade->volume -= fade->step * dword_4E7948;
            if (!sub_45540(fade->handle)) {
                fade->handle = -1;
            } else if (fade->volume <= 0.0f) {
                sub_45460(fade->handle);
                fade->handle = -1;
            } else if (fade->hasPos & 1) {
                sub_45600(fade->handle, &fade->pos, fade->volume);
            } else {
                sub_45600(fade->handle, 0, fade->volume);
            }
        }
    }
}

/* a place for a new sound of sub_46AB0: a free one, or the one that counts least, which fades out */
static RecentSound *sub_467A0(void)
{
    RecentSound *best = dword_6D5FE0;
    float least = 3.4028235e38f;
    int i;

    for (i = 0; i < 6; i++) {
        RecentSound *r = &dword_6D5FE0[i];
        if (r->handle <= -1) {
            best = r;
            least = -1.0f;
        } else if (!sub_45540(r->handle)) {
            best = r;
            least = -1.0f;
            r->handle = -1;
        } else {
            if (r->weight < least) {
                best = r;
                least = r->weight;
            }
            r->weight *= 0.7f;
        }
    }
    sub_46570(&best->handle, best->volume, 0.26f, 0);
    return best;
}

/* keeps a sound going while it can be heard: flags 1 = the pitch changes, 2 = keep it silently when out of range, 4 = always; 1 when it can be heard */
int sub_468A0(int *handle, Vec3 *pos, int sound, float volume, float range, float pitch, int flags)
{
    int always = ((unsigned int)flags >> 2) & 1;

    if (sound <= -1)
        return 0;
    if (!always && !(volume > 0.001f))
        goto silent;
    if (pos) {
        if (!always && !sub_45310(pos, range))
            goto silent;
        if (*handle >= 0) {
            sub_45600(*handle, pos, volume);
            if ((flags & 1) && *handle >= 0)
                sub_454B0(*handle, pitch);
        } else {
            *handle = sub_46D80(sound, range, pitch, volume, (int)pos, 0);
        }
    } else {
        if (*handle >= 0) {
            sub_45600(*handle, 0, volume);
            if ((flags & 1) && *handle >= 0)
                sub_454B0(*handle, pitch);
        } else {
            *handle = sub_46D80(sound, 0.0f, pitch, volume, 0, 0);
        }
    }
    return 1;
silent:
    if (*handle >= 0) {
        if (flags & 2) {
            sub_46BC0(sound, handle, pos != 0);
        } else {
            sub_45460(*handle);
            *handle = -1;
        }
    }
    return 0;
}

/* a sound twice, each louder on one side */
void sub_46A00(int sound, float a, float b, float c)
{
    SoundRequest request;
    int volume = ((SoundInfo *)off_4CA9B4)[sound].volume;
    int left, right;

    sub_45390(&request);
    request.id = sound;
    request.unk14 = b;
    left = sub_45820(&request);
    sub_45390(&request);
    request.id = sound;
    request.unk14 = c;
    right = sub_45820(&request);
    if (left >= 0)
        sub_454E0(left, volume, (int)(volume * a));
    if (right >= 0)
        sub_454E0(right, (int)(volume * a), volume);
}

void sub_46AB0(int sound, float range, float volume, Vec3 *pos)
{
    if (sub_45310(pos, range)) {
        SoundRequest request;
        RecentSound *r = sub_467A0();
        float pitch = (float)(syncRand() * 2.3283064e-10f) * 0.2f + 0.9f;

        sub_45390(&request);
        request.hasPos = 1;
        request.id = sound;
        request.range = range;
        request.pos.x = pos->x;
        request.pos.y = pos->y;
        request.unk14 = pitch;
        request.pos.z = pos->z;
        request.volume = volume;
        r->handle = sub_45820(&request);
        r->weight = volume;
        r->volume = volume;
    }
}

void sub_46B80(void)
{
    int i;
    memset(dword_6D6028, 0, sizeof(dword_6D6028));
    for (i = 0; i < 4; i++) {
        dword_6D6028[i].unk00 = -1;
        dword_6D6028[i].handle = -1;
    }
}

static __inline SoundRef *freeRef(void)
{
    int i;
    for (i = 0; i < 4; i++) {
        if (dword_6D6028[i].unk00 == -1)
            return &dword_6D6028[i];
    }
    return 0;
}

/* puts a sound that nobody hears aside, silent, to go on with it later */
void sub_46BC0(int sound, int *handle, int hasPos)
{
    SoundRef *ref = freeRef();

    if (!ref) {
        sub_45460(*handle);
        *handle = -1;
        return;
    }
    sub_454B0(*handle, 0.0f);
    if (*handle >= 0) {
        ref->handle = *handle;
        ref->unk00 = sound;
        ref->unk08 = hasPos != 0;
    }
    *handle = -1;
}

void sub_46C40(int a, int all)
{
    int i;
    if (a > -1) {
        for (i = 0; i < 4; i++) {
            if (dword_6D6028[i].unk00 == a) {
                sub_45460(dword_6D6028[i].handle);
                dword_6D6028[i].unk00 = -1;
                if (!all)
                    break;
            }
        }
    }
}

void sub_46C80(void)
{
    int i;
    for (i = 0; i < 4; i++) {
        sub_45460(dword_6D6028[i].handle);
        dword_6D6028[i].unk00 = -1;
    }
}

/* starts a sound silently and puts it aside */
void sub_46CB0(int sound, int hasPos, int b)
{
    SoundRef *ref = freeRef();
    int flags = 0x20, handle;

    if (ref && sound > -1) {
        if (b)
            flags = 0x2A0;
        if (hasPos) {
            Vec3 pos;
            pos.x = 0.0f;
            pos.y = 0.0f;
            pos.z = 0.0f;
            handle = sub_21ED0(sound, 1050.0f, 1.0f, 90.0f, 0.0f, &pos, flags);
        } else {
            handle = sub_21F60(sound, 0.0f, 0.0f, flags);
        }
        if (handle >= 0) {
            ref->unk00 = sound;
            ref->handle = handle;
            ref->unk08 = (hasPos != 0) | (b ? 2 : 0);
        }
    }
}

/* starts a sound, or goes on with one that was put aside */
int sub_46D80(int sound, float range, float pitch, float volume, int at, int b)
{
    Vec3 *pos = (Vec3 *)at;
    SoundRequest request;
    int i, flags = 0;
    float unk08 = b ? 5.0f : 0.0f;

    if (sound <= -1)
        return -1;
    for (i = 0; i < 4; i++) {
        if (dword_6D6028[i].unk00 == sound) {
            sub_454B0(dword_6D6028[i].handle, pitch);
            if (pos) {
                sub_454C0(dword_6D6028[i].handle, unk08);
                sub_454D0(dword_6D6028[i].handle, range);
                sub_45600(dword_6D6028[i].handle, pos, volume);
            } else {
                sub_45600(dword_6D6028[i].handle, 0, volume);
            }
            dword_6D6028[i].unk00 = -1;
            return dword_6D6028[i].handle;
        }
    }
    if (b)
        flags = 0x280;
    if (pos) {
        sub_45390(&request);
        request.id = sound;
        request.range = range;
        request.hasPos = 1;
        request.unk08 = unk08;
        request.volume = volume;
        request.unk14 = pitch;
        request.pos.x = pos->x;
        request.pos.y = pos->y;
        request.pos.z = pos->z;
        request.flags |= flags;
        return sub_45820(&request);
    }
    sub_45390(&request);
    request.id = sound;
    request.volume = volume;
    request.unk14 = 1.0f;
    request.flags |= flags;
    return sub_45820(&request);
}

void sub_46210(void)
{
    dword_4D1838 = 0.02f;
    dword_4D1844 = 100.0f;
    dword_4D183C = 1.0f;
    dword_4D1840 = 1.0f;
    dword_4D1848 = 1.0f;
    dword_6D5EC0 = 0;
}

/* channel 0 is the song, 1 and 2 are the stingers(?); tracks 75-174 are shuffled */
static void musicSetChannel(int track, int channel)
{
    if (track >= 75 && track <= 174)
        track += sub_350C60();
    if (track == 0)
        dword_4CB54C |= 1 << channel;
    else
        dword_4CB54C &= ~(1 << channel);
    musicOpen(channel, track);
}

/* choice: -1 = the stage's own song, -2 = one of songs 1 to 56 at random */
static void musicSetAll(int choice, int song, int track2, int track1)
{
    dword_4CB548 = choice;
    switch (dword_4CB548) {
    case -1:
        dword_4CB548 = song;
        break;
    case -2:
        dword_4CB548 = (int)(randomFloat() * 55.0f + 0.5f) + 1;
        dword_4CB548 = dword_537210[dword_4CB548].track;
        break;
    }
    musicSetChannel(dword_4CB548, 0);
    musicSetChannel(track2, 2);
    musicSetChannel(track1, 1);
}

static int musicGetStorySong(void)
{
    MapHeader *object = sub_32A5B0(g_mapData, 0xC77668);
    if (dword_761404 && byte_7DE455 != 10) {
        int choice = sub_69640()->music[0];
        if (dword_537210[choice].track != -1)
            return choice;
    }
    return object->song;
}

void musicStartStage(void)
{
    int i, choice, song = -1;

    dword_4CB54C = -1;
    pakOpen("pak/musicts.pak", 0, 1);
    dword_6D5EBC = sub_6A590();
    if (dword_79094C != 100) {
        if (dword_6D5EBC >= 0) {
            if (dword_79094C <= 100 && (byte_7DE455 != 10 || (g_gameFlags & 0x40))) {
                if (g_gameFlags & 0x40)
                    musicSetAll(dword_5371B0[gameModeGet()], dword_535EA8[dword_6D5EBC][0], 193, 43);
                else
                    musicSetAll(dword_537210[sub_45A60()].track, dword_535EA8[dword_6D5EBC][0], 51, 43);
            } else {
                for (i = 0; i < 14; i++)
                    musicSetChannel(dword_535EA8[dword_6D5EBC][i], i);
            }
        }
    } else {
        choice = musicGetStorySong();
        if (choice != -1)
            song = choice ? dword_537210[choice].track : 0;
        musicSetAll(song, stageUnk08(sub_32A5B0(g_mapData, 0xC77668)->tileSet), 51, 43);
    }
}
