/* 0x043B70-0x04518A: the sounds that belong to places of a level; the names are guesses. sub_43C50 reads them */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "types.h"
#include "game.h"
#include "maths.h"
#include "sound.h"
#include "system.h"
#include "storage.h"
#include "pak.h"
#include "actors.h"
#include "rooms.h"
#include "token.h"
#include "loading.h"
#include "nearby.h"
#include "soundcalls.h"

typedef struct SoundZone {      /* 44 bytes */
    int   id;                   /* 0x00 */
    short room;                 /* 0x04 */
    Vec3  pos;                  /* 0x08 */
    float floor, roof;          /* 0x14 from pos */
    float radius;               /* 0x1C */
    float turn;                 /* 0x20 degrees */
    unsigned int mask;          /* 0x24 the players who are on its side */
    int   flags;                /* 0x28 0x10 in no room */
} SoundZone;
ASSERT_SIZE(SoundZone, 44);

typedef struct PadSound {       /* 8 bytes */
    short zone;                 /* 0x00 index of the SoundZone */
    short pad;                  /* 0x02 index of the SoundPad */
    char  flags;                /* 0x04 */
    char  unk05[3];
} PadSound;
typedef struct ZoneLink { short from, to, unk04, unk06; } ZoneLink;

static int dword_6B990C, dword_6B9910, dword_6B9914, dword_6B9918, dword_6B991C, dword_6B9920, dword_6B9924, dword_6B9928;     /* how many of each, and room for them (guess) */
static SoundPad *dword_6B9908;
static SoundZone *dword_6B98B8;
static PadSound *dword_6B98BC;
static ZoneLink *dword_6B98C0;

void debugNull();
extern char byte_6B98C8[];

/* marks the places that have a sound without flag 8 */
void sub_43B70(void)
{
    int i;

    for (i = 0; i < dword_6B990C; i++)
        dword_6B9908[i].flags &= ~2;
    for (i = 0; i < dword_6B991C; i++) {
        if (!(dword_6B98BC[i].flags & 8))
            dword_6B9908[dword_6B98BC[i].pad].flags |= 2;
    }
}

/* both lists are sorted by number: the index of an entry, -1 when there is none */
static int sub_43BD0(int id)
{
    int low = 0, high = dword_6B9914, last = -1, i;

    for (;;) {
        i = low + ((high - low) >> 1);
        if (i == last)
            return -1;
        if (id < dword_6B98B8[i].id)
            high = i;
        else if (id > dword_6B98B8[i].id)
            low = i;
        else
            return i;
        last = i;
    }
}

static int sub_43C10(int id)
{
    int low = 0, high = dword_6B990C, last = -1, i;

    for (;;) {
        i = low + ((high - low) >> 1);
        if (i == last)
            return -1;
        if (id < dword_6B9908[i].id)
            high = i;
        else if (id > dword_6B9908[i].id)
            low = i;
        else
            return i;
        last = i;
    }
}

static __inline char *padFile(void)
{
    sprintf(byte_6B98C8, "host0:pad/soundpaddata/level%d.s", dword_79094C);
    return byte_6B98C8;
}

#define ROOM(count, type) (((count) * sizeof(type) + 15) & ~15)

/* reads the file of the level: a header with the numbers, then the places, the zones and what belongs together */
void sub_43C50(void)
{
    Tokens t;
    int size, pads, zones, sounds, links, loaded = 0;
    char *text = 0;

    size = pakFileSize(padFile());
    if (size > 0) {
        char *data = pakGetFile(padFile(), &size);
        if (data) {
            text = data;
        } else {
            text = pakLoadFile(padFile(), 0, &size);
            loaded = 1;
        }
        if (size > 0)
            debugNull(padFile(), 0);
        sub_63C60(&t, text, size);
    }
    sounds = 0;
    zones = 0;
    pads = 0;
    links = 0;
    if (size <= 0)
        return;
    while (!sub_63BF0(&t)) {
        sub_63E70(&t);
        if (sub_63C00(&t, "headerBegin")) {
            while (!sub_63BF0(&t)) {
                if (sub_63C00(&t, "headerEnd"))
                    break;
                sub_63E70(&t);
                if (sub_63C00(&t, "numSoundPads")) {
                    dword_6B9910 = dword_6B990C = atoi(sub_63E70(&t));
                } else if (sub_63C00(&t, "numSwitchPads")) {
                    dword_6B9918 = dword_6B9914 = atoi(sub_63E70(&t));
                } else if (sub_63C00(&t, "numSwitch2SoundLinks")) {
                    dword_6B9920 = dword_6B991C = atoi(sub_63E70(&t));
                } else if (sub_63C00(&t, "numSwitch2SwitchLinks")) {
                    dword_6B9928 = dword_6B9924 = atoi(sub_63E70(&t));
                }
            }
            if (dword_6B990C > 0) {
                dword_6B9908 = memAlloc(ROOM(dword_6B990C, SoundPad), 1);
                memset(dword_6B9908, 0, ROOM(dword_6B990C, SoundPad));
            }
            if (dword_6B9914 > 0) {
                dword_6B98B8 = memAlloc(ROOM(dword_6B9914, SoundZone), 1);
                memset(dword_6B98B8, 0, ROOM(dword_6B9914, SoundZone));
            }
            if (dword_6B991C > 0) {
                dword_6B98BC = memAlloc(ROOM(dword_6B991C, PadSound), 1);
                memset(dword_6B98BC, 0, ROOM(dword_6B991C, PadSound));
            }
            if (dword_6B9924 > 0) {
                dword_6B98C0 = memAlloc(ROOM(dword_6B9924, ZoneLink), 1);
                memset(dword_6B98C0, 0, ROOM(dword_6B9924, ZoneLink));
            }
        }
        if (sub_63C00(&t, "soundPadBegin") && pads < dword_6B990C) {
            SoundPad *pad = &dword_6B9908[pads];
            pads++;
            while (!sub_63BF0(&t)) {
                if (sub_63C00(&t, "soundPadEnd"))
                    break;
                sub_63E70(&t);
                if (sub_63C00(&t, "extref")) {
                    pad->id = atoi(sub_63E70(&t));
                } else if (sub_63C00(&t, "room")) {
                    pad->room = (short)atoi(sub_63E70(&t));
                } else if (sub_63C00(&t, "sound")) {
                    pad->sound = (short)atoi(sub_63E70(&t));
                } else if (sub_63C00(&t, "env")) {
                    pad->env[0] = (short)atof(sub_63E70(&t));
                    pad->env[1] = (short)atof(sub_63E70(&t));
                    pad->env[2] = (short)atof(sub_63E70(&t));
                    pad->env[3] = (short)atof(sub_63E70(&t));
                    pad->env[4] = (short)atof(sub_63E70(&t));
                } else if (sub_63C00(&t, "pitch")) {
                    pad->pitch = (float)atof(sub_63E70(&t));
                } else if (sub_63C00(&t, "pos")) {
                    pad->pos.x = (float)atof(sub_63E70(&t));
                    pad->pos.y = (float)atof(sub_63E70(&t));
                    pad->pos.z = (float)atof(sub_63E70(&t));
                } else if (sub_63C00(&t, "rect")) {
                    pad->rect[0] = (float)atof(sub_63E70(&t));
                    pad->rect[1] = (float)atof(sub_63E70(&t));
                    pad->rect[2] = (float)atof(sub_63E70(&t));
                    pad->rect[3] = (float)atof(sub_63E70(&t));
                } else if (sub_63C00(&t, "floor")) {
                    pad->floor = (float)atof(sub_63E70(&t));
                } else if (sub_63C00(&t, "roof")) {
                    pad->roof = (float)atof(sub_63E70(&t));
                } else if (sub_63C00(&t, "radius")) {
                    pad->radius = (float)atof(sub_63E70(&t));
                } else if (sub_63C00(&t, "roty")) {
                    pad->turn = (float)atof(sub_63E70(&t));
                } else if (sub_63C00(&t, "falloff")) {
                    pad->falloff = (float)atof(sub_63E70(&t));
                } else if (sub_63C00(&t, "falloffxz")) {
                    pad->falloffSide[0] = (float)atof(sub_63E70(&t));
                    pad->falloffSide[1] = (float)atof(sub_63E70(&t));
                    pad->falloffSide[2] = (float)atof(sub_63E70(&t));
                    pad->falloffSide[3] = (float)atof(sub_63E70(&t));
                } else if (sub_63C00(&t, "minvol")) {
                    pad->minVolume = (unsigned char)atoi(sub_63E70(&t));
                } else if (sub_63C00(&t, "maxvol")) {
                    pad->maxVolume = (unsigned char)atoi(sub_63E70(&t));
                } else if (sub_63C00(&t, "flags")) {
                    pad->flags = atoi(sub_63E70(&t));
                }
            }
            if (!sub_C3C50(&pad->pos, 1.25f, 0.0f))
                pad->flags |= 0x10;
            pad->handle = -1;
        }
        if (sub_63C00(&t, "switchPadBegin") && zones < dword_6B9914) {
            SoundZone *zone = &dword_6B98B8[zones];
            zones++;
            while (!sub_63BF0(&t)) {
                if (sub_63C00(&t, "switchPadEnd"))
                    break;
                sub_63E70(&t);
                if (sub_63C00(&t, "extref")) {
                    zone->id = atoi(sub_63E70(&t));
                } else if (sub_63C00(&t, "room")) {
                    zone->room = (short)atoi(sub_63E70(&t));
                } else if (sub_63C00(&t, "pos")) {
                    zone->pos.x = (float)atof(sub_63E70(&t));
                    zone->pos.y = (float)atof(sub_63E70(&t));
                    zone->pos.z = (float)atof(sub_63E70(&t));
                } else if (sub_63C00(&t, "floor")) {
                    zone->floor = (float)atof(sub_63E70(&t));
                } else if (sub_63C00(&t, "roof")) {
                    zone->roof = (float)atof(sub_63E70(&t));
                } else if (sub_63C00(&t, "radius")) {
                    zone->radius = (float)atof(sub_63E70(&t));
                } else if (sub_63C00(&t, "roty")) {
                    zone->turn = (float)atof(sub_63E70(&t));
                }
            }
            if (!sub_C3C50(&zone->pos, 1.25f, 0.0f))
                zone->flags |= 0x10;
        }
        if (sub_63C00(&t, "switch2SoundLinkBegin") && sounds < dword_6B991C) {
            PadSound *link = &dword_6B98BC[sounds];
            sounds++;
            while (!sub_63BF0(&t)) {
                if (sub_63C00(&t, "switch2SoundLinkEnd"))
                    break;
                sub_63E70(&t);
                if (sub_63C00(&t, "switchref")) {
                    link->zone = (short)sub_43BD0(atoi(sub_63E70(&t)));
                } else if (sub_63C00(&t, "soundref")) {
                    link->pad = (short)sub_43C10(atoi(sub_63E70(&t)));
                }
            }
        }
        if (sub_63C00(&t, "switch2SwitchLinkBegin") && links < dword_6B9924) {
            ZoneLink *link = &dword_6B98C0[links];
            links++;
            while (!sub_63BF0(&t)) {
                if (sub_63C00(&t, "switch2SwitchLinkEnd"))
                    break;
                sub_63E70(&t);
                if (sub_63C00(&t, "switchref1")) {
                    link->from = (short)sub_43BD0(atoi(sub_63E70(&t)));
                } else if (sub_63C00(&t, "switchref2")) {
                    link->to = (short)sub_43BD0(atoi(sub_63E70(&t)));
                }
            }
        }
    }
    if (loaded)
        memFree(text);
}

SoundPad *sub_44850(int id)
{
    int i;

    for (i = 0; i < dword_6B990C; i++) {
        if (dword_6B9908[i].id == id)
            return &dword_6B9908[i];
    }
    return 0;
}

/* volume: 0 to 1 between the two of the place. Starts its sound, or moves it on */
static void sub_44890(SoundPad *pad, float volume)
{
    float low = pad->minVolume * 0.01f;

    volume = (pad->maxVolume - pad->minVolume) * volume * 0.01f + low;
    if (pad->handle == -1) {
        SoundRequest request;
        sub_45390(&request);
        request.id = pad->sound;
        ((char *)&request.unk0C)[0] = (char)pad->env[0];
        ((char *)&request.unk0C)[1] = (char)pad->env[4];
        request.pos.x = pad->pos.x;
        request.pos.y = pad->pos.y;
        request.pos.z = pad->pos.z;
        request.unk14 = pad->pitch;
        request.unk08 = low;
        request.volume = volume;
        request.hasPos = 1;
        pad->handle = sub_45820(&request);
        if (pad->handle < 0)
            pad->handle = -1;
    } else {
        sub_45600(pad->handle, &pad->pos, volume);
    }
}

/* sets a bit in a zone and in all it is linked to */
void sub_44980(int zone, int bit)
{
    int mask = 1 << bit;
    int i = dword_6B9924;

    dword_6B98B8[zone].mask |= mask;
    while (i > 0) {
        i--;
        if (dword_6B98C0[i].from == zone && !(dword_6B98B8[dword_6B98C0[i].to].mask & mask))
            sub_44980(dword_6B98C0[i].to, bit);
        else if (dword_6B98C0[i].to == zone && !(dword_6B98B8[dword_6B98C0[i].from].mask & mask))
            sub_44980(dword_6B98C0[i].from, bit);
    }
}

/* takes it out again */
void sub_44A20(int zone, int bit)
{
    int mask = 1 << bit;
    int i = dword_6B9924;

    dword_6B98B8[zone].mask &= ~mask;
    while (i > 0) {
        i--;
        if (dword_6B98C0[i].from == zone && (dword_6B98B8[dword_6B98C0[i].to].mask & mask))
            sub_44A20(dword_6B98C0[i].to, bit);
        else if (dword_6B98C0[i].to == zone && (dword_6B98B8[dword_6B98C0[i].from].mask & mask))
            sub_44A20(dword_6B98C0[i].from, bit);
    }
}

#define DEG 0.017453292f
#define ANGLE_INDEX(angle) (int)((angle) * 325.94931f + 0.5f)

static __inline void stopPad(SoundPad *a)
{
    if (a->handle >= 0) {
        sub_45460(a->handle);
        a->handle = -1;
    }
}

/* each tick: which zones the players are in, and how loud each place is for the nearest player.
   The rooms next to the player are compared with that of the zone, but the result is not used: the original only stores their number */
void sub_44AC0(void)
{
    int i = dword_6B9914;

    if (gameIsPaused())
        return;
    while (i > 0) {
        SoundZone *zone = &dword_6B98B8[--i];
        if (!(zone->flags & 0x18)) {
            int k = g_numPlayers;
            while (k > 0) {
                Player *p = &g_players[--k];
                int room = p->prop->roomNum;
                float dx, dz, up;
                if (room != zone->room) {
                    int rooms[10], count, j, near = 0;
                    if (room <= 0 || room > g_numRooms)
                        continue;
                    count = sub_87720(room, rooms, 10);
                    for (j = 0; j < count; j++)
                        if (rooms[j] == zone->room)
                            near = 1;
                }
                dx = zone->pos.x - p->unk0B4.x;
                dz = zone->pos.z - p->unk0B4.z;
                up = p->unk0B4.y - zone->pos.y;
                if (dz * dz + dx * dx <= zone->radius * zone->radius && zone->roof > up && up > zone->floor) {
                    int angle = ANGLE_INDEX(zone->turn * DEG);
                    if ((p->unk0B4.z - zone->pos.z) * dword_7A38A0[(angle + 512) & 0x7FF] + (p->unk0B4.x - zone->pos.x) * dword_7A38A0[angle & 0x7FF] > 0.0f)
                        sub_44980(i, k);
                    else
                        sub_44A20(i, k);
                }
            }
        }
    }
    i = dword_6B990C;
    while (i > 0) {
        float nearest = 3.4028235e38f, extra = 0.0f;
        SoundPad *pad = &dword_6B9908[--i];
        int playing, n;

        if ((pad->flags & 0x18) || !(pad->flags & 0x20))
            continue;
        playing = pad->flags & 1;
        pad->flags &= ~1;
        if (pad->flags & 2) {
            int inside = 0;
            int j = dword_6B991C;
            while (j > 0) {
                j--;
                if (dword_6B98BC[j].pad == i && dword_6B98B8[dword_6B98BC[j].zone].mask > 0)
                    inside = 1;
            }
            if (!inside) {
                if (playing)
                    stopPad(pad);
                continue;
            }
        }
        n = g_numPlayers;
        while (n > 0) {
            Player *p = &g_players[--n];
            int room = p->prop->roomNum;
            if (room != pad->room) {
                int rooms[10], count, j, near = 0;
                if (room <= 0 || room > g_numRooms)
                    continue;
                count = sub_87720(room, rooms, 10);
                for (j = 0; j < count; j++)
                    if (rooms[j] == pad->room)
                        near = 1;
            }
            if (pad->flags & 4) {
                int angle = ANGLE_INDEX((360.0f - pad->turn) * DEG);
                float c = dword_7A38A0[(angle + 512) & 0x7FF];
                float s = dword_7A38A0[angle & 0x7FF];
                float dx = p->unk0B4.x - pad->pos.x;
                float up = p->unk0B4.y - pad->pos.y;
                float dz = p->unk0B4.z - pad->pos.z;
                float x = (dz * s) + (dx * c);
                float z = (dz * c) - (dx * s);
                float edge = pad->falloff;
                if (x > (pad->rect[0] - edge) - pad->falloffSide[0] && (pad->rect[1] + pad->falloffSide[1]) + edge > x && up > pad->floor && pad->roof > up &&
                    z > (pad->rect[2] - edge) - pad->falloffSide[2] && (pad->rect[3] + pad->falloffSide[3]) + edge > z) {
                    if ((((pad->falloffSide[3] + pad->falloffSide[1]) + pad->falloff) + pad->falloffSide[2]) + pad->falloffSide[0] > 0.01f) {
                        int side = 0;
                        float way = 0.0f;
                        if (pad->rect[0] > x) {
                            if (pad->rect[0] - x > way)
                                way = pad->rect[0] - x;
                        } else if (x > pad->rect[1]) {
                            if (x - pad->rect[1] > way) {
                                way = x - pad->rect[1];
                                side = 1;
                            }
                        }
                        if (pad->rect[2] > z) {
                            if (pad->rect[2] - z > way) {
                                way = pad->rect[2] - z;
                                side = 2;
                            }
                        } else if (z > pad->rect[3]) {
                            if (z - pad->rect[3] > way) {
                                way = z - pad->rect[3];
                                side = 3;
                            }
                        }
                        if (nearest > way) {
                            nearest = way;
                            extra = pad->falloffSide[side];
                        }
                    }
                    pad->flags |= 1;
                }
            } else {
                float dx = pad->pos.x - p->unk0B4.x;
                float dz = pad->pos.z - p->unk0B4.z;
                float away = dz * dz + dx * dx;             /* squared at first */
                float range = pad->falloff + pad->radius;
                float up = p->unk0B4.y - pad->pos.y;
                if (range * range >= away && pad->roof > up && up > pad->floor) {
                    away = (float)sqrt(away);
                    if (nearest > away)
                        nearest = away;
                    pad->flags |= 1;
                }
            }
        }
        if (pad->flags & 1) {
            float range = pad->falloff + extra;
            if (range < 0.01f) {
                sub_44890(pad, 1.0f);
            } else if (pad->flags & 4) {
                sub_44890(pad, 1.0f - nearest / range);
            } else {
                nearest = nearest - pad->radius > 0.0f ? nearest - pad->radius : 0.0f;
                sub_44890(pad, 1.0f - nearest / range);
            }
        } else if (playing) {
            stopPad(pad);
        }
    }
}

/* stops them all */
void sub_45090(void)
{
    int i;

    for (i = 0; i < dword_6B990C; i++) {
        if (dword_6B9908[i].handle >= 0)
            stopPad(&dword_6B9908[i]);
    }
}

/* reads those of the level */
void sub_450E0(void)
{
    dword_6B9928 = 0;
    dword_6B9924 = 0;
    dword_6B9920 = 0;
    dword_6B991C = 0;
    dword_6B9918 = 0;
    dword_6B9914 = 0;
    dword_6B9910 = 0;
    dword_6B990C = 0;
    if (dword_79094C != 100) {
        sub_43C50();
        if (dword_6B990C > 0 && (dword_6B990C > 1000 || dword_6B9914 > 1000 || dword_6B991C > 500))
            debugNull(-1);
        sub_43B70();
    }
}

void sub_45160(void)
{
    sub_45090();
    if (!dword_6B7AA8) {
        dword_6B9908 = 0;
        dword_6B98B8 = 0;
        dword_6B98BC = 0;
        dword_6B98C0 = 0;
        dword_6B990C = 0;
    }
}
