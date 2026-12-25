/* 0x26B00-0x28889, part of soundXB.cpp: the sounds that are playing, from memory (two lists) or streamed (ten) */
#include <string.h>
#include <math.h>
#include "soundstream.h"

extern "C" {
#include "actors.h"
#include "draw.h"
#include "maths.h"
#include "sound.h"
#include "system.h"
#include "text.h"
#include "level.h"
#include "net.h"
#include "profile.h"

#define SOUND_INFO(i) (&((SoundInfo *)off_4CA9B4)[i])

typedef struct VoiceSlot {      /* 56 bytes */
    void *buffer;               /* 0x00 */
    int   id;                   /* 0x04 number of the request */
    Vec3  pos;                  /* 0x08 */
    char  hasPos;               /* 0x14 */
    unsigned char state;        /* 0x15 0 waits, 1 may start, 2 plays, 3 was just started */
    char  wait;                 /* 0x16 ticks to the next state */
    char  paused;               /* 0x17 2 = with the game */
    int   sound;                /* 0x18 */
    int   flags;                /* 0x1C */
    float volume;               /* 0x20 */
    float fade;                 /* 0x24 the least volume (guess) */
    float factor;               /* 0x28 */
    int   level;                /* 0x2C volume of the driver, hundredths of a decibel */
    struct VoiceSlot *next;     /* 0x30 */
    struct VoiceSlot *prev;     /* 0x34 */
} VoiceSlot;

extern VoiceSlot dword_5659C4, dword_583690;    /* heads of the lists */
extern VoiceSlot dword_5819B8[];
extern int dword_5657C0[], dword_565B40;        /* free slots and their number */
extern void *dword_5835F0[40], *dword_5818E8[40];
extern int dword_565A00[40], dword_565AA0[40];
extern int dword_581990[10];                    /* request of each stream */
extern SoundStream data_5836D0[10];

int __stdcall IDirectSoundBuffer_GetStatus(void *buffer, unsigned long *status);
int __stdcall IDirectSoundBuffer_Stop(void *buffer);
int __stdcall IDirectSoundBuffer_Pause(void *buffer, int pause);
int __stdcall IDirectSoundBuffer_SetMaxDistance(void *buffer, float distance, int apply);

int __stdcall IDirectSoundBuffer_SetPosition(void *buffer, float x, float y, float z, int apply);
int __stdcall IDirectSoundBuffer_SetVolume(void *buffer, int level);
int __stdcall IDirectSoundBuffer_Play(void *buffer, int, int, int flags);
int __stdcall IDirectSoundBuffer_SetFrequency(void *buffer, unsigned int hz);
int __stdcall IDirectSoundBuffer_SetLoopRegion(void *buffer, int start, int size);
int __stdcall IDirectSound_CommitDeferredSettings(void *sound);
int __stdcall DirectSoundDoWork(void);
int __stdcall IDirectSoundBuffer_SetBufferData(void *buffer, void *data, int size);
int __stdcall IDirectSoundBuffer_SetMinDistance(void *buffer, float distance, int apply);
int __stdcall IDirectSoundBuffer_SetRolloffCurve(void *buffer, float *curve, int count, int apply);
int __stdcall IDirectSoundBuffer_SetI3DL2Source(void *buffer, void *source, int apply);
int __stdcall DirectSoundCreate(void *, void **sound, void *);
void __stdcall DirectSoundUseLightHRTF(void);
int __stdcall IDirectSound_CreateSoundBuffer(void *sound, void *description, void **buffer, void *);
int __stdcall IDirectSound_SetDopplerFactor(void *sound, float factor, int apply);
int __stdcall IDirectSound_SetPosition(void *sound, float x, float y, float z, int apply);
int __stdcall IDirectSound_SetOrientation(void *sound, float x, float y, float z, float ux, float uy, float uz, int apply);
int __stdcall IDirectSound_DownloadEffectsImage(void *sound, void *image, int size, int *places, int *description);
void *__stdcall XGetSectionHandleA(char *name);
void *__stdcall XLoadSectionByHandle(void *section);
int __stdcall XFreeSectionByHandle(void *section);
int __stdcall XGetSectionSize(void *section);
int pakGetSortKey(char *name, int mode, char *file, int line);
extern float unk_4B9114[4], unk_4B9124[4];      /* how sounds get quieter with the distance; the second for flag 0x200 */
extern float byte_64BC98[];
void sub_462F0(float loud);
void pakSetExcluded(int);
int  pakClearExcluded(void);
void loadProgressSet(float);
int  sub_45670(int sound);
void sub_350C70(char *from, char *to);

extern void *dword_581988;                      /* the driver */
extern int dword_7DE510;

extern int dword_5836C8, dword_58198C;          /* the effects are loaded; what the driver says about them */
extern unsigned short word_4CA9B8[];            /* the frequencies, 4096 = 48000 */
typedef struct LoopName { char *name; float start, end; } LoopName;      /* seconds */
extern LoopName off_4B90B0[];                   /* samples that are repeated (guess) */
extern int dword_4B9110;

/* what is loaded of a sound, 20 bytes */
typedef struct Sample {
    void *data;                 /* 0x00 */
    char *file;                 /* 0x04 of a stream */
    int   stream;               /* 0x08 -1 = no stream, else 1 for flag 0x40 alone */
    int   size;                 /* 0x0C */
    LoopName *loop;             /* 0x10 */
} Sample;
extern Sample dword_565B48[];

int sub_28180(int player, float volume, float least, float factor, int flags);

void debugNull(...);
void sub_45200(Vec3 *pos, Vec3 *out);
float sub_457B0(int music);
void *pakGetFile(char *name, int *outSize);
int  pakFileSize(char *name);
void *pakLoadFile(char *name, int, int *size);

static VoiceSlot *sub_26BB0(int id)
{
    VoiceSlot *s;
    if (id < 0)
        return 0;
    for (s = dword_583690.next; s != &dword_583690; s = s->next) {
        if (s->id == id)
            return s;
    }
    for (s = dword_5659C4.next; s != &dword_5659C4; s = s->next) {
        if (s->id == id)
            return s;
    }
    return 0;
}

/* a buffer that nobody uses, or 0; placed: one for sounds with a place */
static void *sub_26B00(int placed)
{
    int i;
    if (placed) {
        for (i = 0; i < 40; i++) {
            if (!dword_565A00[i]) {
                dword_565A00[i] = 1;
                return dword_5835F0[i];
            }
        }
        return 0;
    }
    for (i = 0; i < 40; i++) {
        if (!dword_565AA0[i]) {
            dword_565AA0[i] = 1;
            return dword_5818E8[i];
        }
    }
    return 0;
}

static void sub_26B70(void *buffer)
{
    int i;
    for (i = 0; i < 40; i++) {
        if (buffer == dword_5835F0[i]) {
            dword_565A00[i] = 0;
            return;
        }
    }
    for (i = 0; i < 40; i++) {
        if (buffer == dword_5818E8[i]) {
            dword_565AA0[i] = 0;
            return;
        }
    }
}

static void sub_26C00(int i)
{
    dword_5819B8[i].buffer = 0;
    dword_5657C0[dword_565B40] = i;
    dword_565B40++;
}

static __inline int getStatus(void *b, unsigned long *status) { return IDirectSoundBuffer_GetStatus(b, status) == 0; }
/* all slots are free */
static void sub_26C30(void)
{
    int i;
    for (i = 0; i < 128; i++) {
        dword_5657C0[i] = i + 1;
        dword_5819B8[i + 1].buffer = 0;
    }
    dword_5659C4.next = &dword_5659C4;
    dword_5659C4.prev = &dword_5659C4;
    dword_565B40 = 128;
    dword_583690.next = &dword_583690;
    dword_583690.prev = &dword_583690;
}

void sub_26C90(WaveFormat *w, unsigned int rate, int bits, int channels)
{
    memset(w, 0, sizeof(*w));
    w->channels = channels;
    w->rate = rate;
    w->bits = bits;
    if ((unsigned short)bits == 4) {
        w->block = channels * 36;
        w->tag = 105;
        w->extra = 2;
        w->samples = 64;
        w->bytes = w->block * rate >> 6;
    } else {
        w->tag = 1;
        w->extra = 0;
        w->samples = 0;
        w->block = (unsigned short)bits * (unsigned short)channels / 8;
        w->bytes = w->block * rate;
    }
}

/* where a sound is, seen from the nearest of the local players */
void sub_26D20(Vec3 *out, Vec3 *pos)
{
    float nearest = 3.4028235e38f;
    PlayerView *view = 0;
    Vec3 ear;
    int i;

    sub_45200(pos, &ear);
    for (i = 0; i < sub_1CDAE0(); i++) {
        PlayerView *v = g_players[sub_356800(i)].view;
        if (v) {
            float square;
            out->x = pos->x - v->unk27C.x;
            out->y = pos->y - v->unk27C.y;
            out->z = pos->z - v->unk27C.z;
            square = out->x * out->x + out->y * out->y + out->z * out->z;
            if (nearest > square) {
                nearest = square;
                view = v;
            }
        }
    }
    if (nearest == 3.4028235e38f)
        return;
    if (nearest > 0.1f) {
        out->x = pos->x - ear.x;
        out->y = pos->y - ear.y;
        out->z = pos->z - ear.z;
        if (view && view->mtx208)
            matRotateVec(view->mtx208, out);
    } else {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = 0.1f;
    }
}

LoopName *sub_26E80(char *name)
{
    int i;

    for (i = 0; i < dword_4B9110; i++) {
        LoopName *n = &off_4B90B0[i];
        if (strstr(name, n->name))
            return n;
    }
    return 0;
}

#define MIN(a, b) ((a) > (b) ? (b) : (a))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

static void sub_26EC0(Vec3 *pos, void *buffer)
{
    Vec3 at;
    sub_26D20(&at, pos);
    IDirectSoundBuffer_SetPosition(buffer, at.x, at.y, 0.0f - at.z, 1);
}

/* a volume in hundredths of a decibel */
static int sub_26F00(int on, float volume)
{
    if (on) {
        volume = MAX(0.0f, MIN(volume, 1.0f));
        if (volume > 1e-5f)
            return (int)(log10(volume) * 2000.0f);
    }
    return -10000;
}

/* a sample from the open pak or from its own file */
void *sub_26F70(char *file, int *outSize)
{
    char name[256];
    int size;
    char *end;
    void *data;

    strcpy(name, file);
    end = strstr(name, ".vag");
    if (end)
        strcpy(end, ".xbs");
    data = pakGetFile(name, 0);
    if (data)
        size = pakFileSize(name);
    else
        data = pakLoadFile(name, 1, &size);
    debugNull(name, 1);
    if (size > 0) {
        *outSize = size;
        return data;
    }
    return 0;
}

int sub_27030(void) { return dword_5836C8 ? dword_58198C : 0; }

/* loads the effects of the driver */
static void sub_27050(char *name)
{
    void *section = XGetSectionHandleA(name);
    void *image;
    int size;

    if (section == (void *)-1) {
        debugNull(1);
        return;
    }
    image = XLoadSectionByHandle(section);
    size = XGetSectionSize(section);
    if (image) {
        if (size > 0) {
            int places[2];
            places[0] = 3;
            places[1] = 4;
            IDirectSound_DownloadEffectsImage(dword_581988, image, size, places, &dword_58198C);
            dword_5836C8 = 1;
        }
        XFreeSectionByHandle(section);
    }
}

/* stops all sounds for a while but those with 0x800 */
void sub_270D0(void)
{
    VoiceSlot *s, *next;
    int i;

    for (s = dword_5659C4.next; s != &dword_5659C4; s = next) {
        next = s->next;
        if (s->buffer && !(SOUND_INFO(s->sound)->flags & 0x800)) {
            IDirectSoundBuffer_Pause(s->buffer, 1);
            s->paused = 2;
        }
    }
    for (s = dword_583690.next; s != &dword_583690; s = next) {
        next = s->next;
        if (s->buffer && !(SOUND_INFO(s->sound)->flags & 0x800)) {
            IDirectSoundBuffer_Pause(s->buffer, 1);
            s->paused = 2;
        }
    }
    for (i = 0; i < 10; i++) {
        int sound = data_5836D0[i].unk4C;
        if (sound != -1 && !(SOUND_INFO(sound)->flags & 0x800))
            data_5836D0[i].pause();
    }
}

/* and goes on with them */
void sub_271A0(void)
{
    VoiceSlot *s, *next;
    int i;

    for (s = dword_5659C4.next; s != &dword_5659C4; s = next) {
        next = s->next;
        if (s->buffer && s->paused) {
            IDirectSoundBuffer_Pause(s->buffer, 0);
            s->paused = 0;
        }
    }
    for (s = dword_583690.next; s != &dword_583690; s = next) {
        next = s->next;
        if (s->buffer && s->paused) {
            IDirectSoundBuffer_Pause(s->buffer, 0);
            s->paused = 0;
        }
    }
    for (i = 0; i < 10; i++) {
        int sound = data_5836D0[i].unk4C;
        if (sound != -1 && !(SOUND_INFO(sound)->flags & 0x800) && !data_5836D0[i].unk24)
            data_5836D0[i].resume();
    }
}

char *sub_27250(char *text)
{
    char *copy = (char *)memAlloc((strlen(text) + 16) & ~15, 1);
    strcpy(copy, text);
    return copy;
}

/* loads a sound, or notes the file it is streamed from */
static void sub_27290(int sound, char *file)
{

    if (SOUND_INFO(sound)->flags & 0x240) {
        int plain = (SOUND_INFO(sound)->flags & 0x240) == 0x40;
        char name[256];
        char *end;

        strcpy(name, file);
        end = strstr(name, plain ? ".vag" : ".MIB");
        if (end)
            strcpy(end, plain ? ".xbs" : ".xbm");
        dword_565B48[sound].data = 0;
        dword_565B48[sound].file = sub_27250(name);
        dword_565B48[sound].stream = plain;
        dword_565B48[sound].size = pakFileSize(name);
        SOUND_INFO(sound)->loaded = 1;
        SOUND_INFO(sound)->size = dword_565B48[sound].size;
    } else {
        pakSetExcluded(dword_7DE510);
        dword_565B48[sound].data = sub_26F70(file, &dword_565B48[sound].size);
        dword_565B48[sound].file = 0;
        dword_565B48[sound].stream = -1;
        SOUND_INFO(sound)->loaded = 1;
        SOUND_INFO(sound)->size = dword_565B48[sound].size;
        pakClearExcluded();
    }
    dword_565B48[sound].loop = sub_26E80(file);
}

/* a file of samples; several sounds can use it */
typedef struct SoundFile { char name[200]; int used, unkCC, sound; } SoundFile;     /* 212 bytes */
static __inline unsigned short readShort(unsigned char **p)
{
    unsigned short n = *(*p)++;
    n |= *(*p)++ << 8;
    return n;
}

#define NUM_SOUNDS 5703

/* reads the table of all sounds and loads those of the level */
void sub_27700(void)
{
    int size, count, i, sound;
    unsigned char *table, *p, *second;
    SoundFile *files;

    debugNull();
    if (dword_79094C == 103 || dword_79094C == 104 || dword_79094C == 106)
        return;
    loadProgressSet(0.0f);
    table = (unsigned char *)pakLoadFile("host0:sound/sounddata", 0, &size);
    if (size == -1)
        return;
    p = table;
    count = readShort(&p);
    files = (SoundFile *)memAlloc((count * sizeof(SoundFile) + 15) & ~15, 0);
    for (i = 0; i < count; i++) {
        char name[200];
        unsigned char length = *p++;

        memcpy(name, p, length);
        name[length] = 0;
        if (name[length - 3] == 'v') {
            name[length - 3] = 'x';
            name[length - 2] = 'b';
            name[length - 1] = 's';
        } else {
            name[length - 3] = 'x';
            name[length - 2] = 'b';
            name[length - 1] = 'm';
        }
        sub_350C70(name, files[i].name);
        files[i].used = 0;
        p += length;
    }
    second = p;
    for (i = 0; i < NUM_SOUNDS; i++) {
        p += *p + 3;
        if (SOUND_INFO(i)->loaded > 0)
            SOUND_INFO(i)->loaded = 0;
        SOUND_INFO(i)->unk10 = 0;
        SOUND_INFO(i)->size = 0;
        *(short *)&SOUND_INFO(i)->rate = *(short *)p;
        p += 2;
        SOUND_INFO(i)->flags = *(int *)p;
        p += 4;
        SOUND_INFO(i)->unk06 = *(short *)p;
        p += 2;
        sub_45670(i);
    }
    p = second;
    for (sound = 0; sound < NUM_SOUNDS; sound++) {
        int file;
        p += *p + 1;
        file = *p++;
        file |= *p++ << 8;
        p += 8;
        if (sub_45670(sound)) {
            if (!files[file].used) {
                files[file].used = 1;
                files[file].sound = sound;
                sub_27290(sound, files[file].name);
            } else {
                dword_565B48[sound] = dword_565B48[files[file].sound];
                SOUND_INFO(sound)->loaded = 1;
                SOUND_INFO(sound)->size = dword_565B48[files[file].sound].size;
            }
        }
    }
    memFree(files);
    memFree(table);
}

static __inline int findStream(int id)
{
    int i;
    if (id >= 0) {
        for (i = 0; i < 10; i++) {
            if (dword_581990[i] == id)
                return i;
        }
    }
    return -1;
}

/* frequency of a sound at a pitch */
#define FREQUENCY(sound, pitch) ((unsigned int)((int)(word_4CA9B8[SOUND_INFO(sound)->rate] * (pitch)) * 48000 * (1.0f / 4096)))
#define BLOCKS(seconds, hz) ((int)((seconds) * (hz)) / 64 * 36)

/* the pitch of a sound; 0 stops it for a while */
void sub_274A0(int id, float pitch)
{
    VoiceSlot *s = sub_26BB0(id);
    if (s) {
        if (pitch != 0.0f) {
            unsigned int hz = FREQUENCY(s->sound, pitch);
            if (s->paused != 2) {
                IDirectSoundBuffer_Pause(s->buffer, 0);
                s->paused = 0;
            }
            if (hz < 188)
                hz = 188;
            else if (hz > 191983)
                hz = 191983;
            IDirectSoundBuffer_SetFrequency(s->buffer, hz);
            if (SOUND_INFO(s->sound)->flags & 0x10) {
                LoopName *loop = dword_565B48[s->sound].loop;
                if (loop) {
                    int start = BLOCKS(loop->start, (int)hz);
                    IDirectSoundBuffer_SetLoopRegion(s->buffer, start, BLOCKS(loop->end, (int)hz) - start);
                } else {
                    IDirectSoundBuffer_SetLoopRegion(s->buffer, 0, 0);
                }
            }
        } else {
            if (!s->paused) {
                IDirectSoundBuffer_Pause(s->buffer, 1);
                s->paused = 1;
            }
        }
    } else {
        int i = findStream(id);
        if (i != -1) {
            if (pitch != 0.0f) {
                if (data_5836D0[i].unk4C >= 0) {
                    unsigned int hz = FREQUENCY(data_5836D0[i].unk4C, pitch);
                    data_5836D0[i].resume();
                    data_5836D0[i].setFrequency(hz);
                }
            } else {
                data_5836D0[i].pause();
            }
        }
    }
}

void sub_27690(int id, int a, int b)
{
    VoiceSlot *s = sub_26BB0(id);
    if (s) {
        s->volume = (a > b ? a : b) * 0.01f;
    } else {
        int i = findStream(id);
        if (i != -1)
            data_5836D0[i].setVolume(a, b);
    }
}

static __inline int isPlaying(void *buffer)
{
    unsigned long status;
    return IDirectSoundBuffer_GetStatus(buffer, &status) == 0 && (status & 1);
}

int sub_27BB0(int id)
{
    VoiceSlot *s = sub_26BB0(id);
    int i;
    if (s)
        return isPlaying(s->buffer);
    i = findStream(id);
    if (i != -1)
        return data_5836D0[i].isPlaying();
    return 0;
}

static __forceinline void freeSlot(VoiceSlot *s)
{
    s->prev->next = s->next;
    s->next->prev = s->prev;
    s->prev = 0;
    s->next = 0;
    sub_26C00(s - dword_5819B8);
}

/* stops one sound */
void sub_273E0(int id)
{
    VoiceSlot *s = sub_26BB0(id);
    if (s) {
        if (s->state == 2 || s->state == 3) {
            IDirectSoundBuffer_Stop(s->buffer);
        } else {
            sub_26B70(s->buffer);
            freeSlot(s);
        }
    } else {
        int i = findStream(id);
        if (i != -1)
            data_5836D0[i].stop();
    }
}

void sub_27980(void)
{
    int i;

    for (i = 0; i < 10; i++)
        data_5836D0[i].allocBuffer();
    for (i = 0; i < NUM_SOUNDS; i++) {
        SOUND_INFO(i)->loaded = 0;
        SOUND_INFO(i)->unk10 = 0;
    }
}

void sub_27C20(int id, Vec3 *pos)
{
    VoiceSlot *s = sub_26BB0(id);
    if (s) {
        s->pos.x = pos->x;
        s->pos.y = pos->y;
        s->pos.z = pos->z;
        sub_26EC0(&s->pos, s->buffer);
    } else {
        int i = findStream(id);
        if (i != -1)
            data_5836D0[i].setPosition(&pos->x);
    }
}

/* place, or 0, and volume of a sound that plays */
void sub_27CC0(int id, Vec3 *pos, float factor)
{
    VoiceSlot *s = sub_26BB0(id);
    if (s) {
        if (s->hasPos) {
            if (pos) {
                s->pos.x = pos->x;
                s->pos.y = pos->y;
                s->pos.z = pos->z;
            }
            sub_26EC0(&s->pos, s->buffer);
        }
        s->factor = factor;
    } else {
        int i = findStream(id);
        if (i != -1) {
            if (pos && data_5836D0[i].is3D)
                data_5836D0[i].setPosition(&pos->x);
            data_5836D0[i].setUnk58(factor);
        }
    }
}

/* stops everything */
void sub_27DA0(void)
{
    int i;
    VoiceSlot *s, *next;
    for (i = 0; i < 10; i++)
        data_5836D0[i].stop();
    for (s = dword_5659C4.next; s != &dword_5659C4; s = next) {
        next = s->next;
        if (s->buffer) {
            IDirectSoundBuffer_Stop(s->buffer);
            sub_26B70(s->buffer);
            freeSlot(s);
        }
    }
    for (s = dword_583690.next; s != &dword_583690; s = next) {
        next = s->next;
        if (s->buffer) {
            IDirectSoundBuffer_Stop(s->buffer);
            sub_26B70(s->buffer);
            freeSlot(s);
        }
    }
    for (i = 0; i < 10; i++) {
        if (data_5836D0[i].unk4C != -1)
            data_5836D0[i].stop();
    }
}

void sub_27F70(void)
{
    sub_27DA0();
}

/* starts the driver and makes all buffers */
void sub_279C0(void)
{
    struct BufferDesc { int size, flags, bytes; WaveFormat *wave; void *mixBins; int input; } desc;
    struct Source { int direct, directHF, room, roomHF; float roomRolloff; int obstruction; float obstructionLF; int occlusion; float occlusionLF; } source;
    WaveFormat wave;
    int i;

    DirectSoundCreate(0, &dword_581988, 0);
    DirectSoundUseLightHRTF();
    sub_27050("dsstdfx");
    for (i = 0; i < 10; i++)
        data_5836D0[i].init(i < 5);
    memset(&wave, 0, sizeof(wave));
    wave.channels = 1;
    wave.rate = 44000;
    wave.bits = 4;
    wave.tag = 105;
    wave.extra = 2;
    wave.samples = 64;
    wave.block = 36;
    wave.bytes = 24750;
    for (i = 0; i < 40; i++) {
        desc.size = sizeof(desc);
        desc.flags = 16;
        desc.bytes = 0;
        desc.wave = &wave;
        desc.mixBins = 0;
        desc.input = 0;
        IDirectSound_CreateSoundBuffer(dword_581988, &desc, &dword_5835F0[i], 0);
        source.direct = 0;
        source.directHF = 0;
        source.room = -3000;
        source.roomHF = 0;
        source.roomRolloff = 0.0f;
        source.obstruction = 0;
        source.obstructionLF = 0.0f;
        source.occlusion = 0;
        source.occlusionLF = 0.0f;
        IDirectSoundBuffer_SetI3DL2Source(dword_5835F0[i], &source, 0);
        IDirectSoundBuffer_SetMinDistance(dword_5835F0[i], 1.0f, 0);
        IDirectSoundBuffer_SetRolloffCurve(dword_5835F0[i], byte_64BC98, 1, 0);
        dword_565A00[i] = 0;
    }
    for (i = 0; i < 40; i++) {
        desc.size = sizeof(desc);
        desc.flags = 0;
        desc.bytes = 0;
        desc.wave = &wave;
        desc.mixBins = 0;
        desc.input = 0;
        IDirectSound_CreateSoundBuffer(dword_581988, &desc, &dword_5818E8[i], 0);
        dword_565AA0[i] = 0;
    }
    sub_26C30();
    IDirectSound_SetDopplerFactor(dword_581988, 0.0f, 0);
    IDirectSound_SetPosition(dword_581988, 0.0f, 0.0f, 0.0f, 0);
    IDirectSound_SetOrientation(dword_581988, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0);
}

/* is it loaded? */
int sub_27F80(int sound) { return SOUND_INFO(sound)->loaded >= 1; }

/* how long a sound is, in seconds (guess) */
float sub_27FA0(int sound)
{
    SoundInfo *info = SOUND_INFO(sound);
    int bytes = (int)(word_4CA9B8[info->rate] * 48000 * (1.0f / 4096)) * ((info->flags & 0x200) ? 68 : 36);
    return info->size / (bytes * (1.0f / 64));
}

int sub_28000(int id)
{
    VoiceSlot *s = sub_26BB0(id);
    int i;
    if (s)
        return isPlaying(s->buffer);
    i = findStream(id);
    if (i != -1)
        return data_5836D0[i].isStarving();
    return 0;
}

/* how far away a sound can be heard */
void sub_28070(int id, float distance)
{
    VoiceSlot *s = sub_26BB0(id);
    if (s) {
        if (s->flags & 0x200)
            distance *= 1.5f;
        IDirectSoundBuffer_SetMaxDistance(s->buffer, distance < 1.5f ? 1.5f : distance, 1);
    } else {
        int i = findStream(id);
        if (i != -1) {
            if (data_5836D0[i].flags & 0x200)
                distance *= 1.5f;
            data_5836D0[i].setMaxDistance(distance);
        }
    }
}

void sub_28110(int id, float fade)
{
    VoiceSlot *s = sub_26BB0(id);
    if (s) {
        s->fade = fade * (1.0f / 15.0f);
    } else {
        int i = findStream(id);
        if (i != -1)
            data_5836D0[i].setFade(fade * (1.0f / 15.0f));
    }
}

/* the volume for the driver; player: his settings count, -1 = nobody's */
int sub_28180(int player, float volume, float least, float factor, int flags)
{
    volume = (volume * factor) * (1.0f - least) + least;
    if (player >= 0) {
        volume = sub_457B0(flags & 0x200) * volume;
        GameSettings *g = sub_69640();
        return sub_26F00(g->music[2], volume);
    }
    return sub_26F00(1, volume);
}

static __inline float clamp(float x, float lo, float hi) { return MAX(lo, MIN(x, hi)); }
/* starts a sound: from memory, or as a stream when there is no slot or no sample. -1 = it does not play */
int sub_28240(SoundRequest *request, int id)
{
    void *data = dword_565B48[request->id].data;
    int i;

    if (data && dword_565B40) {
        dword_565B40--;
        i = dword_5657C0[dword_565B40];
        dword_5819B8[i].id = id;
        if (i != -1) {
            VoiceSlot *s = &dword_5819B8[i];
            void *buffer = sub_26B00((unsigned char)request->hasPos);
            if (buffer) {
                IDirectSoundBuffer_SetBufferData(buffer, data, dword_565B48[request->id].size);
                s->volume = SOUND_INFO(request->id)->volume * 0.01f;
                s->factor = request->volume;
                s->fade = clamp(request->unk08 * (1.0f / 15.0f), 0.0f, 1.0f);
                s->level = sub_28180(s->sound, s->volume, s->fade, s->factor, s->flags);
                IDirectSoundBuffer_SetVolume(buffer, s->level);
                s->hasPos = request->hasPos;
                s->flags = request->flags;
                s->buffer = buffer;
                s->sound = request->id;
                s->state = 0;
                s->wait = 2;
                s->paused = 0;
                if (request->hasPos) {
                    s->pos.x = request->pos.x;
                    s->pos.y = request->pos.y;
                    s->pos.z = request->pos.z;
                    IDirectSoundBuffer_SetMinDistance(buffer, 1.0f, 1);
                    if (s->flags & 0x200)
                        IDirectSoundBuffer_SetRolloffCurve(buffer, unk_4B9124, 4, 1);
                    else
                        IDirectSoundBuffer_SetRolloffCurve(buffer, unk_4B9114, 4, 1);
                    sub_26EC0(&request->pos, buffer);
                    dword_583690.next->prev = s;
                    s->next = dword_583690.next;
                    s->prev = &dword_583690;
                    dword_583690.next = s;
                    sub_28070(id, request->range);
                } else {
                    dword_5659C4.next->prev = s;
                    s->next = dword_5659C4.next;
                    s->prev = &dword_5659C4;
                    dword_5659C4.next = s;
                }
                sub_274A0(id, request->unk14);
                return 0;
            }
            sub_26C00(i);
        }
    }
    if (dword_565B48[request->id].file) {
        for (i = 0; i < 10; i++) {
            int is3D = (SOUND_INFO(request->id)->flags & 0x200) == 0;
            if (data_5836D0[i].is3D == is3D && !data_5836D0[i].isPlaying()) {
                float volume = SOUND_INFO(request->id)->volume * 0.01f;
                int handle = pakGetSortKey(dword_565B48[request->id].file, 0, "d:/build/game/sound/soundXB.cpp", 762);
                int loop = ((unsigned int)SOUND_INFO(request->id)->flags >> 4) & 1;
                int paused = request->unk14 < 0.001f;
                if (request->unk14 < 0.001f)
                    request->unk14 = 1.0f;
                dword_581990[i] = id;
                data_5836D0[i].start(request->id, handle, dword_565B48[request->id].size, volume, request->unk08 * (1.0f / 15.0f), loop,
                                     (int)((int)(word_4CA9B8[SOUND_INFO(request->id)->rate] * request->unk14) * 48000 * (1.0f / 4096)),
                                     dword_565B48[request->id].stream, 1);
                sub_28070(id, request->range);
                data_5836D0[i].setUnk58(request->volume);
                data_5836D0[i].flags = request->flags;
                if (request->hasPos) {
                    data_5836D0[i].setUnk64(is3D);
                    data_5836D0[i].setPosition(&request->pos.x);
                    data_5836D0[i].setRolloff();
                }
                if (paused) {
                    data_5836D0[i].pause();
                    data_5836D0[i].unk24 = 1;
                }
                return 0;
            }
        }
    }
    return -1;
}

/* a sound from memory, once in each tick; placed: it is in the list of those with a place (guess) */
static void sub_28610(VoiceSlot *s, int placed)
{
    unsigned long status;
    int level = sub_28180(s->sound, s->volume, s->fade, s->factor, s->flags);

    if (level != s->level) {
        s->level = level;
        IDirectSoundBuffer_SetVolume(s->buffer, level);
    }
    if (s->paused)
        return;
    switch (s->state) {
    case 0:
        if (--s->wait == 0)
            s->state = 1;
        break;
    case 1:
        IDirectSoundBuffer_Play(s->buffer, 0, 0, ((SOUND_INFO(s->sound)->flags & 0x10) | 0x20u) >> 4);
        s->state = 3;
        s->wait = 2;
        break;
    case 3:
        if (--s->wait == 0)
            s->state = 2;
        break;
    case 2:
        if (getStatus(s->buffer, &status)) {
            if (!(status & 3)) {
                sub_26B70(s->buffer);
                s->prev->next = s->next;
                s->next->prev = s->prev;
                s->prev = 0;
                s->next = 0;
                sub_26C00(s - dword_5819B8);
            } else if (placed && ((status & 4) || (SOUND_INFO(s->sound)->flags & 0x100))) {
                sub_26EC0(&s->pos, s->buffer);
            }
        }
        break;
    }
}

/* all sounds, once in each tick */
void sub_28760(void)
{
    float loud = 0.0f;          /* of those with the flag 0x200 */
    VoiceSlot *s, *next;
    int i;

    for (s = dword_5659C4.next; s != &dword_5659C4; s = next) {
        next = s->next;
        if (s->buffer) {
            sub_28610(s, 0);
            if (s->flags & 0x200)
                loud += (s->level + 10000) * 0.0001f;
        }
    }
    for (s = dword_583690.next; s != &dword_583690; s = next) {
        next = s->next;
        if (s->buffer) {
            sub_28610(s, 1);
            if (s->flags & 0x200)
                loud += (s->level + 10000) * 0.0001f;
        }
    }
    for (i = 0; i < 10; i++) {
        data_5836D0[i].update();
        if (data_5836D0[i].isPlaying() && (data_5836D0[i].flags & 0x200))
            loud += (data_5836D0[i].unk60 + 10000) * 0.0001f;
    }
    sub_462F0(loud);
    IDirectSound_CommitDeferredSettings(dword_581988);
    DirectSoundDoWork();
}

}
