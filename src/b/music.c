/* 0x045090-0x045B60: sound slots and music volume */
#include <string.h>
#include "types.h"
#include "sound.h"
#include "maths.h"
#include "editor.h"
#include "pak.h"
#include "game.h"
#include "text.h"
#include "actors.h"
#include "net.h"
#include "soundcalls.h"

extern int dword_6D5EB8;
static Vec3 *dword_6D5EB0;          /* the listener; 0: the players */
extern float dword_4CAA04, dword_6B9930;

extern int dword_6D5EA8;

typedef struct SoundSlot {      /* 64 bytes: a sound that starts later */
    SoundRequest request;
    int handle;                 /* 0x30 handle handed out, with flag 0x20000000 */
    int playing;                /* 0x34 handle of the sound that was started */
    int delay;                  /* 0x38 ticks left */
    int state;                  /* 0x3C 0 = free, 1 = ended, 2 = waiting, 3 = due, 4 = started and goes on until it is stopped */
} SoundSlot;
extern SoundSlot unk_6D5868[25];


void debugNull();
void musicStartStage(void);
int sub_28A40(void), sub_28A50(void);
void musicAlloc(void);
void sub_27980(void);
int sub_45E60(void);
void sub_273E0(int handle);
int sub_28000(int handle), sub_27BB0(int handle);
int sub_27F80(int sound), sub_28240(SoundRequest *request, int handle);
void sub_28760(void);
void sub_27690(int handle, int a, int b), sub_27F70(void);
int musicIsPlaying(void);
void musicStop(void);
void musicUpdate(void);
void musicShutdown(void);
void musicInit(void);
void sub_279C0(void);
float sub_27FA0(int sound);
void sub_27C20(int id, Vec3 *pos);
void sub_27CC0(int id, Vec3 *pos, float factor);
void sub_271A0(void);
void sub_270D0(void);
void sub_27700(void);
void sub_28070(int id, float distance);
void sub_28110(int id, float fade);
void sub_274A0(int id, float pitch);

#define SOUND_INFO(i) (&((SoundInfo *)off_4CA9B4)[i])

extern int dword_4CA9B0;                /* number of the next request */
extern int dword_4CAA00;
extern int dword_6B9938[100], dword_6D5EAC;     /* sounds started in this tick */
extern int dword_6D5EB4;
extern int dword_5236BC, dword_5236C0;  /* volume of the music and of the sounds, to 16 */
extern int dword_535858[202], dword_4CB548;

/* 1 when a sound may start: each only once in a tick, without the flags 0x510 */
static int sub_45190(SoundRequest *request)
{
    int i, count;
    int sound = request->id;

    if (SOUND_INFO(sound)->flags & 0x510)
        return 1;
    if (dword_7497B0 != dword_4CAA00) {
        count = 0;
        dword_4CAA00 = dword_7497B0;
    } else {
        count = dword_6D5EAC;
        for (i = 0; i < count; i++) {
            if (dword_6B9938[i] == sound)
                return 0;
        }
    }
    if (count < 100) {
        dword_6B9938[count] = sound;
        dword_6D5EAC = count + 1;
        return 1;
    }
    return 0;
}

void sub_451F0(Vec3 *a) { dword_6D5EB0 = a; }

/* the listener nearest to a place */
void sub_45200(Vec3 *pos, Vec3 *out)
{
    float best = 3.4028235e38f;
    int i;

    out->x = pos->x;
    out->y = pos->y;
    out->z = pos->z;
    if (dword_6D5EB0) {
        out->x = dword_6D5EB0->x;
        out->y = dword_6D5EB0->y;
        out->z = dword_6D5EB0->z;
    } else if (!(g_gameFlags & 0x20000000)) {
        for (i = 0; i < sub_1CDAE0(); i++) {
            PlayerView *view = g_players[sub_356800(i)].view;
            if (view) {
                float d = ((view->unk27C.x - pos->x) * (view->unk27C.x - pos->x)) + ((view->unk27C.y - pos->y) * (view->unk27C.y - pos->y)) + ((view->unk27C.z - pos->z) * (view->unk27C.z - pos->z));
                if (d < best) {
                    out->x = view->unk27C.x;
                    out->y = view->unk27C.y;
                    best = d;
                    out->z = view->unk27C.z;
                }
            }
        }
    }
}

int sub_45310(Vec3 *pos, float range)
{
    Vec3 at;
    sub_45200(pos, &at);
    return (pos->x - at.x) * (pos->x - at.x) + (pos->y - at.y) * (pos->y - at.y) + (pos->z - at.z) * (pos->z - at.z) <= range * range;
}

void sub_45590(int i)
{
    if (i >= 0)
        S32(off_4CA9B4, i * 20 + 12) = -1;
}

void sub_455B0(void) { sub_270D0(); }

void sub_455C0(void) { sub_271A0(); }


int sub_45D60(int track);
int sub_45A50(void) { return dword_6D5EB8; }
int sub_45A60(void) { return dword_7613D0; }

/* next free sound slot, round robin; -1 when all are busy */
int sub_453D0(void)
{
    int i, slot = dword_6D5EA8;
    i = 0;
    do {
        if (i >= 25) {
            dword_6D5EA8 = slot;
            return -1;
        }
        i++;
        slot = (slot + 1) % 25;
    } while (unk_6D5868[slot].state != 0);
    dword_6D5EA8 = slot;
    return slot;
}

static int sub_45410(SoundRequest *request, int handle)
{
    SoundSlot *slot;
    int i = sub_453D0();

    if (i < 0)
        return -2;
    slot = &unk_6D5868[i];
    slot->delay = request->delay;
    slot->handle = handle;
    slot->request = *request;
    slot->request.delay = 0;
    slot->state = 2;
    return handle;
}

void sub_45460(int handle)
{
    int i;

    if (handle & 0x20000000) {
        for (i = 0; i < 25; i++) {
            if (unk_6D5868[i].handle == handle) {
                if (unk_6D5868[i].state == 4)
                    sub_273E0(handle);
                unk_6D5868[i].state = 1;
            }
        }
    } else {
        sub_273E0(handle);
    }
}

void sub_454B0(int handle, float pitch) { sub_274A0(handle, pitch); }

void sub_454C0(int handle, float fade) { sub_28110(handle, fade); }

void sub_454D0(int handle, float distance) { sub_28070(handle, distance); }

void sub_454E0(int handle, int a, int b)
{
    if (dword_5236B8)
        sub_27690(handle, a, b);
}

void sub_454F0(void) { sub_27700(); }

int sub_45500(int handle)
{
    int i;

    if (handle <= 0)
        return 0;
    if (handle & 0x20000000) {
        for (i = 0; i < 25; i++) {
            if (unk_6D5868[i].handle == handle && unk_6D5868[i].state == 2)
                return 0;
        }
    }
    return sub_28000(handle);
}

int sub_45540(int handle)
{
    int i;

    if (handle <= 0)
        return 0;
    if (handle & 0x20000000) {
        for (i = 0; i < 25; i++) {
            if (unk_6D5868[i].handle == handle && (unk_6D5868[i].state == 1 || unk_6D5868[i].state == 2))
                return 1;
        }
    }
    return sub_27BB0(handle);
}

void sub_455D0(void)
{
    int i;
    for (i = 0; i < 25; i++)
        unk_6D5868[i].state = 0;
}

void sub_45600(int handle, Vec3 *pos, float volume) { sub_27CC0(handle, pos, volume); }

void sub_45610(int handle, Vec3 *pos) { sub_27C20(handle, pos); }

float sub_45620(int sound) { return sub_27FA0(sound); }

void sub_45630(void) { sub_279C0(); }

void sub_45640(void)
{
    sub_455D0();
    sub_27F70();
}

/* how a sound may be loaded in this stage: 4, 32, 0x80000004 or not */
int sub_45670(int sound)
{
    if (dword_79094C != 102 && dword_79094C != 101) {
        SoundInfo *info = SOUND_INFO(sound);
        if (info->flags & 0x20) {
            if (byte_7DE455 != 10 || (g_gameFlags & 0x40))
                return 0x20;
        } else if ((!(info->flags & 4) || info->flags >> 24 == dword_79094C) && (!(info->flags & 3) || info->loaded == -1)) {
            return 4;
        }
    } else {
        int flags = SOUND_INFO(sound)->flags;

        if (flags & 4) {
            unsigned int level = (flags >> 24) & 0xFF;
            if (level == (dword_79094C == 102 ? 127 : 128))
                return 0x80000004;
        }
    }
    return 0;
}

/* the handle for a request */
int sub_45710(SoundRequest *request)
{
    int handle = dword_4CA9B0++;
    int flags;

    if (dword_4CA9B0 > 0x3FFFFFF)
        dword_4CA9B0 = 1;
    flags = SOUND_INFO(request->id)->flags;
    if (flags & 0x1000)
        handle |= 0x2000000;
    if (flags & 0x40)
        handle |= 0x10000000;
    if (flags & 0x400)
        handle |= 0x4000000;
    if (flags & 0x10)
        handle |= 0x40000000;
    if (request->delay)
        handle |= 0x20000000;
    return handle;
}

void sub_45780(float a) { dword_4CAA04 = a; }
int  sub_45790(float a) { return approachValue(&dword_6B9930, a, 0.025f); }

/* the volume of a sound; music(?) */
float sub_457B0(int music)
{
    float volume, result;

    if (dword_5236B8)
        volume = dword_5236C0 * 0.0625f;
    else
        volume = 0.0f;
    volume = dword_4CAA04 * volume;
    if (!music)
        result = dword_6B9930 * volume;
    else
        result = (1.0f - dword_6B9930 + 1.0f) * volume;
    return result;
}

int sub_45820(SoundRequest *request)
{
    int handle;

    if (request->id == -1 || request->id < 0 || request->id > 5704 || !sub_27F80(request->id))
        return -1;
    handle = sub_45710(request);
    if (handle & 0x40000000) {
        request->flags |= 0x20;
        request->unk08 = 0.0f;
    }
    if (handle & 0x20000000)
        return sub_45410(request, handle);
    if (!sub_45190(request))
        return -3;
    if (sub_28240(request, handle))
        return -1;
    return handle;
}

/* each tick: starts the sounds whose time has come */
void sub_458B0(void)
{
    int i;

    for (i = 0; i < 25; i++) {
        SoundSlot *slot = &unk_6D5868[i];
        switch (slot->state) {
        case 1:
            slot->state = 0;
            break;
        case 2:
            slot->delay -= dword_4E7944;
            if (slot->delay <= 0) {
                slot->state = 3;
                slot->delay = 0;
            }
            break;
        case 3:
            slot->playing = sub_45820(&slot->request);
            if (slot->playing >= 0)
                slot->state = (slot->playing & 0x40000000) ? 4 : 1;
            else
                slot->state = 1;
            break;
        }
    }
    debugNull();
    sub_28760();
}

void sub_45930(void)
{
    int i;
    for (i = 0; i < 5704; i++)
        S32(off_4CA9B4, i * 20 + 12) = 0;
    sub_27980();
    dword_6D5EB0 = 0;
    dword_4CAA04 = 1.0f;
}

void sub_45970(void)
{
    dword_4CAA04 = 1.0f;
    debugNull();
    dword_6B9930 = 1.0f;
}

void sub_459A0(void) { musicInit(); }

void sub_45A00(int track, int a)
{
    if (track != -1 && !sub_45D60(track)) {
        musicPlay(track, a);
    } else {
        musicStop();
    }
    sub_46280(track);
}

void sub_45A40(void) { musicStop(); }

int musicIsMuted(void)
{
    if (sub_1CEB00(dword_79094C))
        return dword_5236B8 == 0;
    return dword_5236B4 == 0;
}

int sub_45AA0(void) { return musicIsPlaying(); }

void sub_45AB0(void)
{
    dword_6D5EB8 = 1;
    if (!musicIsMuted())
        sub_28A40();
}

void sub_45AF0(void)
{
    dword_6D5EB8 = 0;
    if (!musicIsMuted())
        sub_28A50();
}

void sub_45B30(float a)
{
    if (!musicIsMuted())
        sub_28A80(a);
}


void sub_45390(SoundRequest *p)
{
    memset(p, 0, sizeof(*p));
    p->flags = 20;
    p->hasPos = 0;
    p->unk08 = 1.0f;
    p->volume = 1.0f;
    p->range = 50.0f;
    p->unk14 = 1.0f;
}

void sub_459B0(void)
{
    pakOpen("pak/musicts.pak", 0, 1);
    musicAlloc();
    musicStartStage();
}

void sub_459D0(void) { debugNull(); }

void sub_459E0(void) { musicShutdown(); }

void sub_459F0(void) { musicUpdate(); }

static __inline int isSoundChannel(int channel) { return channel == 5 || channel == 6 || channel == 7; }

int sub_45B60(int channel)
{
    int percent, result;

    if (isSoundChannel(channel)) {
        if (!dword_5236B8)
            return 0;
        return (int)((float)(dword_5236C0 * 0.0625f) * 100.0f);
    }
    if (dword_79094C >= 83)
        percent = dword_535858[24];
    else if (byte_7DE455 == 10 && !(g_gameFlags & 0x40))
        percent = dword_535858[dword_535EA8[sub_6A590()][channel]];
    else
        percent = dword_535858[dword_4CB548];
    result = (int)((float)((float)(dword_5236BC * 0.0625f) * 100.0f) * (float)(percent * 0.01f));
    if (musicIsMuted())
        result = 0;
    if (dword_79094C == 101)
        result /= 2;
    return result;
}

void sub_45C60(void)
{
    dword_6D5EB4 = dword_5236BC;
    if (!musicIsMuted())
        sub_28A80(100.0f);
    if (musicIsMuted()) {
        sub_28A80(0.0f);
        dword_6D5EB4 = 0;
    }
    if (dword_79094C == 101)
        dword_6D5EB4 >>= 1;
}

/* where a figure is heard: the eyes(?) of a player, the prop of the rest */
void sub_45CF0(struct Chr *chr, Vec3 *pos)
{
    if (chr && chr->prop) {
        if (chr->prop->player && chr->prop->player->view) {
            pos->x = chr->prop->player->view->unk27C.x;
            pos->y = chr->prop->player->view->unk27C.y;
            pos->z = chr->prop->player->view->unk27C.z;
        } else {
            pos->x = chr->prop->pos.x;
            pos->y = chr->prop->pos.y;
            pos->z = chr->prop->pos.z;
        }
    }
}
