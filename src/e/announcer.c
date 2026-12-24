/* Speech of characters (0x1642C0-0x164E00) and the announcer of the matches (0x1649E0, 0x164A30-0x165390) */
#include "actors.h"
#include "game.h"
#include "level.h"
#include "maths.h"
#include "sound.h"
#include "text.h"
#include "weapons.h"
#include "random.h"
#include <string.h>
#include "effects.h"
#include "chrcalls.h"
#include "soundcalls.h"
#include "gamecalls.h"

typedef struct TalkSet {        /* 44 bytes */
    int count;
    int text[10];
} TalkSet;

typedef struct Announcement {   /* 12 bytes */
    int sound;
    int priority;               /* from 50 on it may come at any time and cut others short */
    int last;                   /* 0x08 tick */
} Announcement;

#define NUM_ANNOUNCEMENTS 55
#define QUEUED (NUM_ANNOUNCEMENTS - 1)

extern TalkSet dword_4E7CE8[17];                /* what characters of a level say by themselves */
extern Announcement dword_4E7FD8[NUM_ANNOUNCEMENTS];
extern int dword_7A2800[4][2];                  /* queue: sound, priority */
static float dword_74C3C8;                      /* seconds until sub_164920 works again */
static float dword_74C3CC, dword_74C408;        /* distances at which speech is heard */
static float dword_74C3D0;                      /* seconds until dword_74C3F0 speaks */
static int dword_74C3D4;                        /* next announcement, -1 none */
static int dword_74C3D8;                        /* the sound that is running */
static int dword_74C3DC;                        /* its number */
static float dword_74C3E0;                      /* volume of the announcer; it depends on the language */
static struct { int sound, number; } dword_74C3E4, dword_74C400;
static int dword_74C3EC, dword_74C3F0;          /* ids of props that are to speak */
static int dword_74C3F4;                        /* priority of the one from the queue */
static int dword_74C3F8, dword_74C3FC;          /* dword_74C3FC: length of the queue */
static int dword_74C40C;                        /* announcer off */
extern int dword_5236B0;

void  emitterHandleRelease(Emitter **handle);
void  sub_12D2A0(int number);
char *sub_148A90(int player, int number, int kind, int id, int lines, float delay, float seconds, int unk160);
float sub_45620(int sound);
void  lipSyncStart(Chr *chr, char *text, int sound, float length);

void sub_1642C0(Prop *prop)
{
    Chr *chr = prop->chr;

    emitterHandleRelease((Emitter **)&chr->lipSync);
    if (chr->unkE8C >= 0) {
        sub_45460(chr->unkE8C);
        chr->unkE8C = -1;
        sub_12D2A0(chr->index);
    }
}

/* speech without a speaker, over the radio */
void sub_164310(int text, int flags, int arg)
{
    Action    *action = (Action *)arg;
    ActionDef *def = action ? action->def : 0;
    int   sound = sub_461C0(text);
    int   handle, i, lines;
    int  *slot;
    float seconds, pitch;

    slot = (flags & 0x40000000) ? &dword_74C400.sound : &dword_74C3E4.sound;
    if (*slot >= 0) {
        sub_45460(*slot);
        *slot = -1;
        sub_12D2A0(-2);
    }
    if (sound >= 0) {
        pitch = (flags & 0x200) ? 0.625f : 1.25f;
        seconds = sub_45620(sound);
        handle = sub_46D80(sound, 0.0f, 1.0f, pitch, 0, 1);
        *slot = handle;
        if (flags & 0x10000)
            sub_454B0(handle, 0.0f);
        if (action)
            action->sound = handle;
        if (sub_64CD0() && text) {
            lines = action ? action->def->unk1C : 0;
            for (i = 0; i < g_numPlayers; i++)
                sub_148A90(i, -2, 9, text, lines, 0.0f, seconds, handle);
            slot[1] = -2;
        }
    }
    if (def && def->call)
        def->call(action);
}

static TalkSet *sub_164470(Prop *prop)
{
    Chr *chr = prop->chr;
    int  set = -1;

    switch (dword_79094C) {
    case 2:
        set = 0;
        break;
    case 4:
        if (sub_278040(chr))
            set = 1;
        break;
    case 18:
        if (sub_278040(chr))
            set = 2;
        break;
    case 11:
        if (sub_278040(chr))
            set = 3;
        else
            set = 4;
        break;
    case 6:
        if (sub_278040(chr))
            set = 5;
        break;
    case 5:
        if (sub_350E70(chr, 1))
            set = 7;
        if (S32(chr->def, 8) == 'RSBG' || S32(chr->def, 8) == 'RS02')
            set = 6;
        break;
    case 26:
        if (S32(chr->def, 8) == 'PTCZ')
            set = 9;
        else
            set = 8;
        break;
    case 14:
        if (sub_278040(chr) && sub_2273C0(11))
            set = 10;
        break;
    case 9:
        if (sub_278040(chr))
            set = 11;
        break;
    case 81:
        if (sub_278040(chr) || S32(chr->def, 8) == 'R11B')
            set = 12;
        if (S32(chr->def, 8) == 'CRTZ')
            set = 13;
        break;
    case 1:
        if (sub_278040(chr))
            set = 14;
        break;
    case 17:
        if (sub_278040(chr))
            set = 15;
        break;
    case 22:
        if (sub_278040(chr))
            set = 16;
        break;
    }
    if (set >= 0)
        return &dword_4E7CE8[set];
    return 0;
}

static void sub_164730(int set)
{
    TalkSet *talk = &dword_4E7CE8[set];
    int      i;

    for (i = 0; i < talk->count; i++)
        sub_45590(sub_461C0(talk->text[i]));
}

void sub_164770(void)
{
    switch (dword_79094C) {
    case 2:
        sub_164730(0);
        break;
    case 4:
        sub_164730(1);
        break;
    case 18:
        sub_164730(2);
        break;
    case 11:
        sub_164730(3);
        sub_164730(4);
        break;
    case 6:
        sub_164730(5);
        break;
    case 5:
        sub_164730(7);
        sub_164730(6);
        break;
    case 26:
        sub_164730(8);
        sub_164730(9);
        break;
    case 14:
        sub_164730(10);
        break;
    case 9:
        sub_164730(11);
        break;
    case 81:
        sub_164730(12);
        sub_164730(13);
        break;
    case 1:
        sub_164730(14);
        break;
    case 17:
        sub_164730(15);
        break;
    case 22:
        sub_164730(16);
        break;
    }
}

void sub_1648D0(Prop *prop)
{
    if (sub_164470(prop)) {
        dword_74C3F0 = prop->id;
        dword_74C3D0 = 1.0f;
    }
}

int sub_164900(void)
{
    switch (dword_79094C) {
    case 4:
        return 6950;
    case 6:
        return 4328;
    }
    return 0;
}

void sub_164920(char *obj)
{
    switch (dword_79094C) {
    case 4:
    case 6:
        if (dword_74C3C8 > 0.0f)
            break;
        dword_74C3EC = *(int *)(obj + 44);
        dword_74C3C8 = 0.2f;
    }
}

void sub_164960(void)
{
    dword_74C3F0 = 0;
    dword_74C3EC = 0;
    memset(&dword_74C400, 0, sizeof(dword_74C400));
    memset(&dword_74C3E4, 0, sizeof(dword_74C3E4));
    dword_74C400.sound = -1;
    dword_74C3E4.sound = -1;
    if (dword_79094C != 4) {
        dword_74C3CC = 30.0f;
        dword_74C408 = 50.0f;
    } else {
        dword_74C3CC = 50.0f;
        dword_74C408 = 80.0f;
    }
}

/* queue of up to four messages with priorities */
void sub_1649E0(int message, int priority)
{
    int i;
    for (i = 0; i < dword_74C3FC; i++) {
        if (dword_7A2800[i][1] < priority) {
            dword_74C3FC = i;
            break;
        }
        if (dword_7A2800[i][1] < 10)
            return;
    }
    if (dword_74C3FC < 4) {
        dword_7A2800[dword_74C3FC][1] = priority;
        dword_7A2800[dword_74C3FC][0] = message;
        dword_74C3FC++;
    }
}

/* asks for an announcement; the most important one is taken at the next tick */
void sub_164A30(int number)
{
    Announcement *a;

    if (byte_7DE455 == 10 && !(g_gameFlags & 0x40))
        return;
    if (number < 0 || number >= NUM_ANNOUNCEMENTS)
        return;
    if (dword_7DE30C != 5 && dword_74C40C)
        return;
    if (dword_74C3FC > 0)
        return;
    a = &dword_4E7FD8[number];
    if (a->priority < 50 && (float)(dword_7DE318 - a->last) < (float)dword_4E8CEC * 30.0f)
        return;
    if (sub_45540(dword_74C3D8) && dword_74C3DC >= 0 && dword_74C3DC < NUM_ANNOUNCEMENTS && dword_4E7FD8[dword_74C3DC].priority > a->priority)
        return;
    if (dword_74C3D4 >= 0 && dword_74C3D4 < NUM_ANNOUNCEMENTS) {
        Announcement *next = &dword_4E7FD8[dword_74C3D4];
        if (next->priority > a->priority)
            return;
        if (a->priority < 50 && next->priority == a->priority && !(int)(syncRand() * 2.3283064e-10f + 0.5f))
            return;
    }
    dword_74C3D4 = number;
}

int sub_164B60(void)
{
    return dword_74C3D8 >= 0 || dword_74C3FC;
}

/* loads a sound in the language of the game, in this table one of five in a row, and puts its number into the entry */
static void sub_164B80(int *entry, int sound)
{
    switch (sub_350C60()) {
    case 1:
        *entry = sound - 4;
        break;
    case 2:
        *entry = sound - 3;
        break;
    case 3:
        *entry = sound - 2;
        break;
    case 4:
        *entry = sound - 1;
        break;
    default:
        *entry = sound;
        break;
    }
    sub_45590(*entry);
}

void sub_164BF0(void)
{
    int i;
    dword_74C3D8 = -1;
    dword_74C3DC = -1;
    dword_74C3D4 = -1;
    dword_74C3FC = 0;
    dword_74C3F4 = 0;
    for (i = 0; i < NUM_ANNOUNCEMENTS; i++)
        dword_4E7FD8[i].last = -1000;
}

/* speech of a character */
void sub_164C40(Chr *chr, int text, int flags, int arg)
{
    Action    *action = (Action *)arg;
    ActionDef *def = action ? action->def : 0;
    int     sound = sub_461C0(text);
    float   seconds = 3.0f;
    __int64 state = byte_7DE455 == 10 ? chr->flags10 : chr->flags18;

    if (state & 1)
        return;
    if (sound >= 0) {
        float distance = (flags & 0x800) ? dword_74C408 : dword_74C3CC;
        int   handle, i, lines;
        sub_1642C0(chr->prop);
        seconds = sub_45620(sound);
        if (flags & 0x4000)
            handle = sub_46D80(sound, 0.0f, 1.0f, 1.25f, 0, 1);
        else
            handle = sub_46D80(sound, distance, 1.0f, 1.75f, (int)&chr->prop->pos, 1);
        if (action)
            action->prop = chr->prop->id;
        if (flags & 0x10000)
            sub_454B0(handle, 0.0f);
        if (action)
            action->sound = handle;
        chr->unkE8C = handle;
        if (sub_64CD0() && text) {
            lines = action ? action->def->unk1C : 0;
            for (i = 0; i < g_numPlayers; i++)
                sub_148A90(i, chr->index, 9, text, lines, 0.0f, seconds, handle);
        }
    }
    lipSyncStart(chr, sub_3D7B0(text), chr->unkE8C, seconds);
    if (def && def->call)
        def->call(action);
}

void sub_164E00(void)
{
    if (!dword_4E7944)
        return;
    if (dword_74C3F0) {
        dword_74C3D0 -= (1.0f / (float)dword_4E8CEC) * dword_4E794C;
        if (dword_74C3D0 <= 0.0f) {
            Prop *prop = &g_props[(unsigned int)dword_74C3F0 >> 22];
            if (prop->id == dword_74C3F0) {
                Chr     *chr = prop->chr;
                TalkSet *talk = sub_164470(prop);
                int      text = talk->text[syncRand() % (unsigned int)talk->count];
                if (text == 4104 || text == 6949)
                    sub_164310(text, 0x100, 0);
                else
                    sub_164C40(chr, text, 0x900, 0);
            }
            dword_74C3F0 = 0;
        }
    }
    if (dword_74C3C8 > 0.0f)
        dword_74C3C8 -= (1.0f / (float)dword_4E8CEC) * dword_4E794C;
    if (dword_74C3EC && dword_74C3C8 <= 0.0f) {
        Prop *prop = &g_props[(unsigned int)dword_74C3EC >> 22];
        if (prop->id == dword_74C3EC) {
            sub_164C40(prop->chr, sub_164900(), 0x100, 0);
            dword_74C3C8 = 5.0f;
        }
        dword_74C3EC = 0;
    }
}

/* asks for one of the announcements first to last: a random one, or one that was not heard for longer */
static void sub_164F60(int first, int last)
{
    float f = randomFloat();
    float range = (float)(last - first);
    int number = first + (int)(f * range + 0.5f);
    int best = -1;
    int oldest = 0x7FFFFFFF;
    Announcement *a;
    int i;

    if (number < 0 || number >= NUM_ANNOUNCEMENTS)
        return;
    a = &dword_4E7FD8[number];
    for (i = first; i <= last; i++) {
        if (i != number) {
            if (dword_4E7FD8[i].last > a->last) {
                best = number;
                break;
            }
            if (dword_4E7FD8[i].last < oldest) {
                oldest = dword_4E7FD8[i].last;
                best = i;
            }
        }
    }
    if (best != -1)
        sub_164A30(best);
}

#define IS_LOCAL(prop) ((prop)->player && (prop)->player->controller >= 0)

/* what the announcer says about a hit */
void sub_165010(Damage *hit)
{
    Chr *victim, *attacker;

    if (g_gameFlags & 0x40)
        return;
    if (!hit->target || hit->target->kind != 8)
        return;
    victim = hit->target->chr;
    if (!hit->weapon || hit->weapon->kind != 8)
        return;
    attacker = hit->weapon->chr;
    if (dword_7DE318 - dword_74C3F8 < dword_4E8CEC * 8)
        return;
    if (IS_LOCAL(victim->prop)) {
        if (attacker == victim) {
            sub_164F60(38, 39);
            return;
        }
        sub_164F60(47, 48);
    }
    if (IS_LOCAL(attacker->prop)) {
        if (sub_D6C90(victim->type48))
            sub_164A30(53);
        switch (hit->unk24) {
        case -1:
        case 0:
        case 21:
        case 22:
        case 23:
        case 30:
            break;
        default:
            if (hit->unk44 >= 3 && hit->unk44 <= 4)
                sub_164F60(31, 34);
            break;
        }
    }
    if (IS_LOCAL(attacker->prop) || IS_LOCAL(victim->prop)) {
        if (hit->unk44 >= 0 && hit->unk44 <= 1)
            sub_164F60(49, 51);
        switch (hit->unk14) {
        case 0:
            sub_164A30(35);
            break;
        case 33:
            sub_164A30(40);
            break;
        }
        if (hit->unk24 == 21)
            sub_164F60(44, 45);
        if (hit->unk3C & 1)
            sub_164A30(41);
    }
}

void sub_1651C0(void)
{
    if (byte_7DE455 == 10 && !(g_gameFlags & 0x40))
        return;
    if (dword_74C3FC > 0) {
        if (dword_74C3DC != QUEUED || dword_74C3F4 < dword_7A2800[0][1]) {
            sub_46570(&dword_74C3D8, 1.0f, 1.0f / (float)dword_4E8CEC, 0);
            dword_74C3D8 = dword_74C3DC = -1;
        }
        if (!sub_45540(dword_74C3D8)) {
            int i, count;
            dword_74C3D8 = sub_218D0(dword_7A2800[0][0], dword_74C3E0);
            dword_74C3DC = QUEUED;
            dword_74C3F4 = dword_7A2800[0][1];
            i = 0;
            count = dword_74C3FC - 1;
            for (; i < count; i++) {
                dword_7A2800[i][0] = dword_7A2800[i + 1][0];
                dword_7A2800[i][1] = dword_7A2800[i + 1][1];
            }
            dword_74C3FC = count;
        }
    } else if (dword_74C3D4 >= 0 && dword_74C3D4 < NUM_ANNOUNCEMENTS) {
        Announcement *a = &dword_4E7FD8[dword_74C3D4];
        if (sub_45540(dword_74C3D8)) {
            if (a->priority < 50) {
                dword_74C3D4 = -1;
                return;
            }
            sub_46570(&dword_74C3D8, 1.0f, 1.0f / (float)dword_4E8CEC, 0);
        }
        a->last = dword_7DE318;
        dword_74C3D8 = sub_218D0(a->sound, dword_74C3E0);
        dword_74C3DC = dword_74C3D4;
        dword_74C3D4 = -1;
    } else if (!sub_45540(dword_74C3D8))
        dword_74C3D8 = dword_74C3DC = -1;
}

void sub_165390(void)
{
    if (dword_79094C <= 100) {
        if (byte_7DE455 != 10 || ((g_gameFlags & 0x40) && sub_22DEC0())) {
            sub_164B80(&dword_4E7FD8[4].sound, 5678);
            sub_164B80(&dword_4E7FD8[5].sound, 5683);
            sub_164B80(&dword_4E7FD8[6].sound, 5688);
            sub_164B80(&dword_4E7FD8[7].sound, 5693);
        }
        if (!(g_gameFlags & 0x40)) {
            if (g_gameFlags & 0x8000000) {
                dword_74C40C = 0;
                goto language;
            }
            if (!(g_gameFlags & 0x4000000)) {
                dword_74C40C = dword_5236B0 == 0;
                goto language;
            }
        }
    }
    dword_74C40C = 1;
language:
    switch (sub_350C60()) {
    case 0:
        dword_74C3E0 = 1.1f;
        break;
    case 4:
        dword_74C3E0 = 1.43f;
        break;
    default:
        dword_74C3E0 = 1.32f;
        break;
    }
    sub_164BF0();
}
