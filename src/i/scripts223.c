#include <math.h>
#include <string.h>
#include "i.h"
#include "../g/scripts.h"
#include "actors.h"
#include "effects.h"
#include "game.h"
#include "level.h"
#include "maths.h"
#include "model.h"
#include "net.h"
#include "physics.h"
#include "rooms.h"
#include "sound.h"
#include "weapons.h"
#include "effects.h"
#include "loadList.h"
#include "system.h"
#include "paths.h"
#include "chrcalls.h"
#include "hits.h"
#include "propcalls.h"
#include "matchvars.h"

/* level scripts, 0x2238D0 to 0x226F60 */

typedef struct LoopPair {
    int   a, b;
    int   turning[4];           /* 0x08 the four parts of the prop of sub_2249E0 */
} LoopPair;
typedef struct Pool223 { Vec3 pos; float radiusSq, height; } Pool223;     /* 20 bytes, an upright cylinder players can be in */

typedef struct CrossFade { float level; int a, b; } CrossFade;      /* two loops, one fades out while the other comes, sub_225840 */
static CrossFade *dword_75C124;
static LoopSound dword_75C128;
void sub_2257D0(void);
extern CsPak dword_50BAC0[1], dword_50BAD8[1];
extern int dword_50D078[];      /* rooms */
#define ALIGN16(x) (((x) + 15) & ~15)
static LoopPair *dword_75C120;  /* handles of two sounds */
extern Pool223 dword_50D408[4];

void sub_223C50(Prop *prop);
void sub_2249E0(Prop *prop);
void sub_226F40(Damage *hit);

extern int unk_50D47C[5];       /* numbers of emitters */
extern int dword_50D458[9];     /* rooms */
static struct { float volume; int sounds[2]; } *dword_75C130;

/* Prop.data of the crane, model 282 */
typedef struct Crane {
    unsigned short state;       /* 0x00 */
    char  holds;                /* 0x02 the bomb hangs on it */
    char  letGo;                /* 0x03 the bomb was shot: go and fetch another */
    float y, z;                 /* 0x04 how far it is let down, and across */
    unsigned int bomb;          /* 0x0C id */
} Crane;
ASSERT_SIZE(Crane, 16);
extern struct { int a, b; } unk_50D4B0[2];      /* numbers of path nodes */

/* the prop with this id; the id is cleared when it is gone */
static __inline Prop *propFromId(unsigned int *id)
{
    unsigned int n = *id;
    Prop *prop;

    if (!n)
        return 0;
    prop = &g_props[n >> 22];
    if (prop->id == n)
        return prop;
    *id = 0;
    return 0;
}

static __inline void soundPlayLoud(int id, float volume, Vec3 *pos)
{
    SoundRequest sound;

    sub_45390(&sound);
    sound.volume = volume;
    sound.hasPos = 1;
    sound.id = id;
    sound.pos.x = pos->x;
    sound.pos.y = pos->y;
    sound.pos.z = pos->z;
    sub_45820(&sound);
}

void sub_222EB0(void)
{
    dword_75C120 = memAlloc(ALIGN16(sizeof(LoopPair)), 1);
    sub_A5E40(720);
    sub_A5E40(736);
    sub_45590(81);
    sub_45590(53);
    sub_45590(8);
}

/* path nodes the characters must not use at the start */
void sub_222EF0(void)
{
    memset(dword_75C120, 0, sizeof(*dword_75C120));
    dword_75C120->a = -1;
    dword_75C120->b = -1;
    g_pathNodes[sub_9CC40(1406)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1407)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1410)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1411)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1420)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1421)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1422)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1423)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1435)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1436)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1437)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1438)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1449)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1456)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1454)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1668)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1672)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1728)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1736)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1152)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1745)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1151)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1148)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1752)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1674)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1762)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1750)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1759)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1126)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1464)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1722)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1708)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1803)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1495)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1494)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1801)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1799)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1806)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1823)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1541)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1542)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1816)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1814)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1812)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1513)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1486)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1560)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1531)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1702)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1882)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1883)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1884)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1885)].flags |= 0x20000;
}

void sub_223630(void)
{
    dword_75C120 = 0;
    sub_45590(81);
}

void sub_223650(void)
{
    sub_616D0(0, dword_50BAC0, 1);
    sub_616D0(1, dword_50BAD8, 1);
    sub_61720(dword_50BAC0, dword_50BAD8);
}

/* turns down by 90 degrees (state set) or back, unevenly; shakes the players near it */
void sub_223680(Prop *prop)
{
    int i;

    if (dword_4E7944) {
        float volume = -1.0f;
        int still = 0;
        Vec3 *pos = &prop->pos;

        if (prop->state) {
            prop->heading -= (syncRand() * (1.0f / 4294967296.0f) + 0.5f) * (1.0f / dword_4E8CEC) * dword_4E794C * 10.0f;
            if (prop->heading < -90.0f) {
                prop->heading = -90.0f;
                still = 1;
            }
        } else {
            prop->heading += (syncRand() * (1.0f / 4294967296.0f) + 0.5f) * (1.0f / dword_4E8CEC) * dword_4E794C * 10.0f;
            if (prop->heading > 0.0f) {
                prop->heading = 0.0f;
                still = 1;
            }
        }
        if (!still) {
            for (i = 0; i < g_numPlayers; i++) {
                if (g_players[i].controller > -1) {
                    float z = g_players[i].unk0B0 - prop->pos.z;
                    float y = g_players[i].unk0AC - prop->pos.y;
                    float x = g_players[i].unk0A8 - prop->pos.x;

                    if (x * x + y * y + z * z < prop->unk1C0.x * prop->unk1C0.x) {
                        playerSetShake(&g_players[i], 0.1f, 0.015f, 0.007f);
                        g_players[i].unkFBC = 0.45f;
                        g_players[i].unkFC0 = 0.35f;
                    }
                }
            }
            volume = 2.0f;
        }
        sub_468A0(&prop->sound22C, pos, 886, volume, 50.0f, 1.0f, 0);
    }
}

/* spins freely and slows down; unk0E0 is the speed in degrees */
void sub_2238D0(Prop *prop)
{
    float volume = prop->unk0E0 / (dword_4E8CEC * 0.5235988f);
    float dt;
    int i;

    for (i = 0; i < dword_4E7944; i++)
        prop->unk0E0 *= 0.99974f;
    dt = 1.0f / dword_4E8CEC;
    prop->unk0C8 += dt * dword_4E794C * prop->unk0E0;
    if (sub_468A0(&prop->sound22C, &prop->pos, 883, volume * 2.0f - 0.5f, 35.0f, 1.0f, 0)) {
        sub_454B0(prop->sound22C, volume * 0.5f + (prop->setup->unk00 & 1 ? 0.5f : 0.6f));
        prop->flags018 |= 0x40;
    }
}

void sub_2239F0(Prop *prop)
{
    sub_153240(prop->obj->mtx);
    sub_153440(prop->obj->mtx + 16, DEG(prop->unk0E0));
    sub_153440(prop->obj->mtx + 32, DEG(F32(prop, 0xE4)));
    sub_153440(prop->obj->mtx + 48, DEG(F32(prop, 0xE8)));
    sub_153440(prop->obj->mtx + 64, DEG(prop->unk0D0));
    sub_153240(prop->obj->mtx + 80);
    prop->flags |= 0x200000;
}

/* the character gets his weapon at a point of his animation */
void sub_223AD0(void)
{
    Prop *prop = sub_15BA10('WORK');

    if (prop && sub_61570(prop, 1) && modelGetAnimSlot(prop)->anim == 1761) {
        Chr *chr = prop->chr;

        chr->unk094 = 5;
        chr->unk54C[0] = 0;
        sub_1BA220(chr, 2, 1000);
    }
}

/* spins faster and faster while state is set */
void sub_223B30(Prop *prop)
{
    float volume = -1.0f;
    int i;

    if (prop->state) {
        float dt;

        for (i = 0; i < dword_4E7944; i++)
            prop->timer *= 1.01f;
        if (prop->timer > 1.0f)
            prop->timer = 1.0f;
        dt = 1.0f / dword_4E8CEC;
        volume = (float)sqrt(prop->timer);
        prop->heading += dt * prop->timer * dword_4E794C * 1256.6371f;
    }
    if (sub_468A0(&prop->sound22C, sub_A5A60(prop), 894, volume, 13.0f, 1.0f, 0))
        prop->flags018 |= 0x40;
    if (prop->sound22C >= 0)
        sub_454B0(prop->sound22C, (volume + 1.0f) * 0.5f);
}

/* the needle 'NDL1', 'NDL2'... of a gauge: its place depends on the lever 'LBO' and the switch, its height on both */
void sub_223C90(Prop *prop)
{
    float target = 0.0f;
    float step;
    Prop *lever = propFindByName((prop->name & 0xFF) | 0x4C424F00);
    Prop *lamp = propFindByName((prop->name & 0xFF) | 0x544C4F00);
    Prop *fire = propFindByName((prop->name & 0xFF) | 0x42465200);
    Prop *panel = propFindByName('CSLL');
    int number = prop->name - 'NDL1';

    if (lever && lever->state) {
        KeyedProp *keyed = sub_B7600('TDLV');

        if (keyed && keyed->on)
            prop->state = 2;
        else
            prop->state = 1;
    } else {
        prop->state = 0;
    }
    switch (prop->state) {
    case 0:
        target = 18.0f;
        ownerDisableEmitters(fire);
        sub_46570(&fire->sound22C, 1.5f, 0.01f, 0);
        sub_A5CE0(fire, 3, 0);
        break;
    case 1:
        target = (randf() * 10.0f + 320.0f);
        ownerEnableEmitters(fire);
        sub_A5CE0(fire, 3, sub_223C50);
        break;
    case 2:
        target = (randf() * 5.0f + 265.0f);
        break;
    }
    step = (dword_7DE318 - prop->handlerTime) * (1.0f / dword_4E8CEC) * 75.0f;
    if (absf(target - prop->unk0C0) > step) {
        if (target > prop->unk0C0) {
            step += prop->unk0C0;
            prop->unk0C0 = step;
            if (lamp) {
                lamp->obj->shownParts = 2;
                panel->obj->shownParts |= 1 << number;
            }
        } else {
            prop->unk0C0 -= step;
        }
    } else {
        prop->unk0C0 = target;
    }
}

/* turns a wheel; the KeyedProp of it follows until it is all the way round */
void sub_223EE0(Prop *prop)
{
    KeyedProp *keyed = prop->keyed;
    float dt = 1.0f / dword_4E8CEC;
    float step;

    dt *= dword_4E794C;
    prop->timer -= dt;
    step = (sineOf(prop->timer * 5.0265484f) + 1.3f) * prop->unk0D0 * dt;
    prop->unk0CC += step;
    keyed->unk40 += prop->unk1C0.y * step;
    if (keyed->unk40 >= keyed->holdOn) {
        prop->timer = 0.0f;
        keyed->unk40 = 1.0f;
        sub_A5CE0(prop, 3, 0);
    }
}

/* two sounds, mixed by the part of the level the players are in. */
void sub_223FB0(void)
{
    float a = 0.0f, b = 0.0f;
    int i, n;

    if (igcsGetCurrent() == -1) {
        n = 0;
        for (i = 0; i < g_numPlayers; i++) {
            if (g_players[i].controller > -1) {
                Chr *chr = g_players[i].prop->chr;
                int node = chr->node;

                switch (sub_9D4A0(pathGetNode(node))) {
                case 8: {
                    float z = chr->prop->pos.z;

                    a -= (MAX(100.0f, MIN(113.0f, z)) - 113.0f) * 0.07692308f;
                    break;
                }
                case 0: case 1: case 2: case 3: case 4: case 5: case 6: case 7: case 35: case 44: case 52: case 53:
                case 54: case 55: case 56:
                    a += 1.0f;
                    break;
                }
                n++;
            }
        }
        a /= n;
        b = 1.0f - a;
    }
    sub_468A0(&dword_75C120->a, 0, 53, a, 50.0f, 1.0f, 0);
    sub_468A0(&dword_75C120->b, 0, 8, b, 50.0f, 1.0f, 0);
}

void sub_224160(void)
{
    sub_223AD0();
    sub_223FB0();
}

/* a gate that turns by 91 degrees: state 0 back to 0, 1 up */
void sub_224170(Prop *prop)
{
    if (dword_4E7944) {
        float dt, end, heading;
        int done = 0;

        prop->flags |= 0x4000000;
        switch (prop->state) {
        case 0:
            dt = 1.0f / dword_4E8CEC;
            heading = prop->heading - dt * dword_4E794C * 6.0f;
            end = 0.0f;
            prop->heading = heading;
            if (heading < end)
                done = 1;
            break;
        case 1:
            dt = 1.0f / dword_4E8CEC;
            heading = dt * dword_4E794C * 6.0f + prop->heading;
            end = 91.0f;
            prop->heading = heading;
            if (heading > end)
                done = 1;
            break;
        }
        if (done) {
            prop->flags &= ~0x4000000;
            prop->heading = end;
            if (prop->sound22C >= 0) {
                sub_45540(prop->sound22C);
                sub_45460(prop->sound22C);
                prop->sound22C = -1;
                sub_217B0(889, &prop->pos);
            }
        } else if (prop->sound22C < 0) {
            prop->sound22C = sub_217B0(888, &prop->pos);
        }
        prop->flags018 |= 2;
    }
}

static void sub_224290(Prop *prop)
{
    Vec3 pos;

    pos.x = prop->centre.x + prop->pos.x;
    pos.y = prop->centre.y + prop->pos.y;
    pos.z = prop->centre.z + prop->pos.z;
    if (prop->modelNum == 707)
        soundPlayAt(880, &pos);
}

/* plays its animation forward (state 2, then 1) or backward (3, then 0) */
void sub_224330(Prop *prop)
{
    AnimSlot *slot = &prop->obj->slot[0];
    AnimHeader *header = g_animHeaders[slot->index];
    float dt = 1.0f / dword_4E8CEC;

    dt *= dword_4E794C;
    prop->flags018 |= 0x82;
    prop->timer += prop->unk0D0 * dt * slot->unk34;
    slot->frame2 = slot->frame;
    slot->frame = prop->timer * header->numFrames;
    if (prop->state == 2) {
        if (slot->frame > header->numFrames - dt) {
            sub_A5CE0(prop, 3, 0);
            prop->state = 1;
            sub_224290(prop);
            prop->timer = 1.0f;
            slot->frame = header->numFrames;
            slot->unk34 = 0.0f;
        } else {
            slot->unk34 = 1.0f;
            prop->flags018 |= 0x40;
        }
    } else if (prop->state == 3) {
        if (slot->frame < dt) {
            sub_A5CE0(prop, 3, 0);
            prop->state = 0;
            sub_224290(prop);
            prop->timer = 0.0f;
            slot->frame = 0.0f;
            slot->unk34 = 0.0f;
        } else {
            prop->flags018 |= 0x40;
            slot->unk34 = -1.0f;
        }
    } else {
        slot->unk34 = 0.0f;
    }
}

/* open or close 'STRS' */
void sub_224480(void)
{
    Prop *prop = propFindByName('STRS');
    Vec3 pos;

    if (prop) {
        int state = prop->state;

        pos.x = prop->centre.x + prop->pos.x;
        pos.y = prop->centre.y + prop->pos.y;
        pos.z = prop->centre.z + prop->pos.z;
        switch (state) {
        case 0:
        case 3:
            prop->state = 2;
            sub_21800(884, &pos);
            break;
        case 1:
        case 2:
            prop->state = 3;
            sub_21800(884, &pos);
            break;
        }
        prop->flags018 |= 0x40;
        sub_A5CE0(prop, 3, sub_224330);
    }
}

void sub_224550(void)
{
    Prop *prop = propFindByName('SRMP');
    Vec3 pos;

    if (prop) {
        int state = prop->state;

        pos.x = prop->centre.x + prop->pos.x;
        pos.y = prop->centre.y + prop->pos.y;
        pos.z = prop->centre.z + prop->pos.z;
        switch (state) {
        case 0:
        case 3:
            prop->state = 2;
            sub_21800(879, &pos);
            break;
        case 1:
        case 2:
            prop->state = 3;
            break;
        }
        prop->flags018 |= 0x40;
        sub_A5CE0(prop, 3, sub_224330);
    }
}

void sub_224610(Prop *prop)
{
    float m[16];
    Vec3 c;

    c.x = 0.0f;
    c.y = prop->timer;
    c.z = 0.0f;
    sub_153240(prop->obj->mtx);
    sub_153550(prop->obj->mtx + 32, c.x, c.y, c.z);
    c.x = partPoints(prop->obj->model, 0)->x;
    c.y = partPoints(prop->obj->model, 0)->y;
    c.z = partPoints(prop->obj->model, 0)->z;
    sub_151790(prop->obj->mtx + 16, c.x, c.y, c.z, 0.0f, 0.0f, DEG(prop->unk0E0));
    sub_153550(m, 0.0f - c.x, 0.0f - c.y, 0.0f - c.z);
    sub_153650(prop->obj->mtx + 16, m);
    prop->flags |= 0x200000;
}

/* turn one of the four rings one way or the other */
static __forceinline void turnRing(float *angle, int back)
{
    float turn;
    float dt = 1.0f / dword_4E8CEC;

    dt *= dword_4E794C;
    dt *= 22.5f;
    turn = back ? 0.0f - dt : dt;
    *angle += turn;
    if (*angle > 360.0f)
        *angle -= 360.0f;
    else if (*angle < 0.0f)
        *angle = 360.0f;
}

/* the bits of state say which way each ring turns */
void sub_224730(Prop *prop, void *value)
{
    KeyedProp *keyed = sub_B7600('DRLP');

    if (!prop->handler[2])
        sub_A5CE0(prop, 2, sub_2239F0);
    if (!keyed->prop->handler[2])
        sub_A5CE0(keyed->prop, 2, sub_224610);
    keyed->prop->timer = F32(value, 0x0C) / F32(value, 0x18) * 1.5397f;
    if (keyed->prop->unk0E0 < 70.0f)
        keyed->prop->unk0E0 += dword_4E794C;
    turnRing(&prop->unk0E0, prop->state & 1);
    turnRing(&F32(prop, 0xE4), prop->state & 2);
    turnRing(&F32(prop, 0xE8), prop->state & 4);
    turnRing(&prop->unk0D0, prop->state & 8);
}

/* switch the state of the prop the action names */
void sub_224980(Action *action)
{
    int bits = action->def->unk0C;
    Prop *prop = propFindByName(action->def->target);

    if (prop) {
        prop->state ^= bits;
        if (prop->modelNum == 715 && bits == 1)
            sub_21910(895, 1.5f, sub_A5A60(prop));
    }
}

/* a prop with four parts that turn (what it is, is a guess): bit i of state is the way part i turns. With bit 0x10 it falls, and its path nodes with it.
   NONMATCHING: registers in the loop (31 instructions, 3 of them without registers) and 8 bytes; it is exact with seven unread locals in front of the loop, and what
   stands for them is not known. Differential test INCOMPLETE: seeds 1, 77 and 5303 without a difference, 65 to 76% executed; on made-up valid records
   1,000 runs the same, all of the code (evidence, not a verdict) */
void sub_2249E0(Prop *prop)
{
    int *data = prop->data;
    int still = 0;
    int i;

    if (sub_AEBC0(prop) || !dword_4E7944)
        return;
    for (i = 0; i < 4; i++) {
        float lo, hi;
        float dt = 1.0f / dword_4E8CEC;
        float turn, old;
        float *angle;

        dt *= dword_4E794C;
        dt *= 22.5f;
        lo = 0.0f;
        hi = 45.0f;
        turn = prop->state & (1 << i) ? 0.0f - dt : dt;
        if (!(i & 1)) {
            lo = -45.0f;
            hi = 0.0f;
        } else if (i == 1) {
            hi = 50.0f;
        }
        angle = i < 3 ? &(&prop->unk0E0)[i] : &prop->unk0D0;
        old = *angle;
        *angle += turn;
        if (*angle > hi)
            *angle = hi;
        else if (*angle < lo)
            *angle = lo;
        if (data[2] == 3 && old == *angle)
            still++;
        if (absf(old - *angle) < dt * 0.5f) {
            if (dword_75C120->turning[i]) {
                soundPlayLoud(896, 1.5f, sub_A5A60(prop));
                dword_75C120->turning[i] = 0;
            }
        } else {
            dword_75C120->turning[i] = 1;
        }
    }
    if (still == 4)
        prop->obj->shownParts &= ~1;
    if (prop->state & 0x10) {
        SoundRequest sound;
        int *nodes;
        int count;
        float dt;

        if (!(prop->state & 0x20)) {
            prop->state |= 0x20;
            sub_45390(&sound);
            sound.id = 897;
            prop->sound22C = sub_45820(&sound);
        }
        if (0.0f - prop->unk0B8 > prop->pos.y - -341.1f) {
            dt = 1.0f / dword_4E8CEC;
            prop->unk0B8 = (1.0f - dt * 0.5f) * prop->unk0B8;
        } else {
            dt = 1.0f / dword_4E8CEC;
            prop->unk0B8 -= dt * dword_4E794C * 9.8f;
        }
        prop->unk0B8 = MAX(prop->unk0B8, dword_4E8CEC * -0.45f);
        dt = 1.0f / dword_4E8CEC;
        prop->pos.y += dt * prop->unk0B8 * dword_4E794C;
        if (prop->pos.y < -341.1f) {
            prop->pos.y = -341.1f;
            if (prop->sound22C >= 0) {
                sub_46570(&prop->sound22C, 1.0f, 0.1f, 0);
                sub_45390(&sound);
                sound.id = 896;
                sub_45820(&sound);
            }
        }
        count = sub_9C550(29, &nodes);
        for (i = 0; i < count; i++) {
            PathNode *node = pathGetNode(nodes[i]);

            node->room = prop->roomNum;
            node->pos.y = prop->pos.y + 0.48759f;
        }
        count = sub_9C550(45, &nodes);
        for (i = 0; i < count; i++) {
            PathNode *node = pathGetNode(nodes[i]);

            node->room = prop->roomNum;
            node->pos.y = prop->pos.y + 0.48759f;
        }
        prop->flags018 |= 2;
    }
}

/* state 1: starts with a noise; 2: runs up to full speed */
void sub_224DA0(Prop *prop)
{
    float volume = -1.0f;
    int i;

    switch (prop->state) {
    case 1:
        soundPlayLoud(892, 1.5f, sub_A5A60(prop));
        prop->state = 2;
        break;
    case 2:
        for (i = 0; i < dword_4E7944; i++)
            prop->timer *= 1.01f;
        if (prop->timer > 1.0f)
            prop->timer = 1.0f;
        sub_58670(prop->obj, prop->timer);
        volume = (float)sqrt(prop->timer) * 2.5f;
        if (volume > 1.5f)
            volume = 1.5f;
        break;
    }
    if (sub_468A0(&prop->sound22C, sub_A5A60(prop), 893, volume, 40.0f, 1.0f, 0))
        prop->flags018 |= 0x40;
    if (prop->sound22C >= 0)
        sub_454B0(prop->sound22C, volume * 0.3f + 0.7f);
}

void sub_224F30(Prop *prop)
{
    float m[16];
    Vec3 c;

    c.x = (partPoints(prop->obj->model, 0) + 2)->x;
    c.y = (partPoints(prop->obj->model, 0) + 2)->y;
    c.z = (partPoints(prop->obj->model, 0) + 2)->z;
    sub_151790(prop->obj->mtx + 32, c.x, c.y, c.z, 0.0f, 0.0f, 0.0f - prop->timer);
    sub_153550(m, 0.0f - c.x, 0.0f - c.y, 0.0f - c.z);
    sub_153650(prop->obj->mtx + 32, m);
    c.x = partPoints(prop->obj->model, 0)->x;
    c.y = partPoints(prop->obj->model, 0)->y;
    c.z = partPoints(prop->obj->model, 0)->z;
    sub_151790(prop->obj->mtx + 16, c.x, c.y, c.z, 0.0f, 0.0f, prop->timer);
    sub_153550(m, 0.0f - c.x, 0.0f - c.y, 0.0f - c.z);
    sub_153650(prop->obj->mtx + 16, m);
    sub_153240(prop->obj->mtx);
    prop->flags |= 0x200000;
}

/* after 0.7 seconds: the part is gone and its emitters stop */
void sub_2250F0(Prop *prop)
{
    if (prop->timer < 0.698f) {
        float dt = 1.0f / dword_4E8CEC;

        prop->timer += dt * dword_4E794C;
    } else {
        SoundRequest sound;

        prop->obj->shownParts &= ~1;
        prop->state = 1;
        sub_A5CE0(prop, 3, 0);
        ownerDisableEmitters(prop);
        sub_45390(&sound);
        sound.id = 907;
        sub_45820(&sound);
    }
}

void sub_225190(Prop *prop)
{
    sub_A5CE0(prop, 3, sub_2250F0);
    sub_A5CE0(prop, 2, sub_224F30);
    ownerEnableEmitters(prop);
    soundPlayAt(905, sub_A5A60(prop));
    soundPlayAt(906, sub_A5A60(prop));
}

void sub_225260(Prop *prop)
{
    float m[16];
    Vec3 c;

    c.x = partPoints(prop->obj->model, 0)->x;
    c.y = partPoints(prop->obj->model, 0)->y;
    c.z = partPoints(prop->obj->model, 0)->z;
    sub_153240(prop->obj->mtx);
    sub_151790(prop->obj->mtx + 16, c.x, c.y, c.z, 0.0f, 0.0f, prop->unk0CC);
    sub_153550(m, 0.0f - c.x, 0.0f - c.y, 0.0f - c.z);
    sub_153650(prop->obj->mtx + 16, m);
    prop->flags |= 0x200000;
}

void sub_225350(Action *action)
{
    KeyedProp *keyed = sub_B7600(action->unk40);
    Prop *prop = keyed->prop;

    sub_966E0(prop->obj, 1, 0.0f);
    prop->timer = 0.0f;
    sub_A5CE0(prop, 3, sub_223EE0);
    sub_A5CE0(prop, 2, sub_225260);
    prop->unk0D0 = 3.0f;
    keyed->unk40 = 0.0f;
}

/* a prop of the level was made: its handlers and state, by its model */
void sub_2253C0(Prop *prop, PropSetup *setup)
{
    switch (prop->modelNum) {
    case 709:
        prop->unk032 = 1;
        if (sub_25EE80(0) >= 2 || byte_7DE455 == 10 && g_numPlayers > 1) {
            prop->state = 1;
            prop->heading = 91.0f;
        } else {
            prop->state = 0;
        }
        sub_A5CE0(prop, 3, sub_224170);
        break;
    case 706:
        sub_5F460(prop, 1724, 0.0f, 0.0f);
        sub_A5CE0(prop, 2, sub_5CEF0);
        prop->state = 0;
        prop->timer = 0.0f;
        prop->unk0D0 = 1.5f;
        break;
    case 707:
        sub_5F460(prop, 1725, 0.0f, 0.0f);
        sub_A5CE0(prop, 2, sub_5CEF0);
        prop->state = 0;
        prop->timer = 0.0f;
        prop->unk0D0 = 0.05f;
        break;
    case 711:
        prop->state = 0;
        sub_A5CE0(prop, 3, sub_223680);
        break;
    case 724:
        if (setup->unk04 == 'CHAN')
            prop->state = 1;
        sub_9E720(prop, sub_AE830);
        break;
    case 715: {
        int *nodes;
        int count, i;

        prop->state = 5;
        prop->unk0E0 = -45.0f;
        prop->unk0E4 = 50.0f;
        prop->unk0E8 = -45.0f;
        prop->unk0D0 = 45.0f;
        sub_A5CE0(prop, 4, sub_2249E0);
        sub_A5CE0(prop, 2, sub_2239F0);
        count = sub_9C550(29, &nodes);
        for (i = 0; i < count; i++) {
            PathNode *node = pathGetNode(nodes[i]);

            node->room = prop->roomNum;
            node->pos.y = prop->pos.y + 0.48759f;
        }
        count = sub_9C550(45, &nodes);
        for (i = 0; i < count; i++) {
            PathNode *node = pathGetNode(nodes[i]);

            node->room = prop->roomNum;
            node->pos.y = prop->pos.y + 0.48759f;
        }
        break;
    }
    case 712:
    case 713:
        prop->timer = 0.001f;
        if (setup->unk00 == 'ENM1') {
            prop->timer = 1.0f;
            prop->state = 2;
        }
        sub_A5CE0(prop, 4, sub_224DA0);
        break;
    case 721:
        prop->timer = 0.001f;
        if (setup->unk00 == 'GOV1') {
            prop->timer = 1.0f;
            prop->state = 1;
        }
        sub_A5CE0(prop, 3, sub_223B30);
        break;
    case 714:
        prop->unk032 = 2;
        prop->state = 0;
        sub_A5CE0(prop, 3, sub_223C90);
        break;
    case 719:
        prop->unk032 = 2;
        prop->unk0E0 = dword_4E8CEC * 0.5235988f;
        sub_A5CE0(prop, 3, sub_2238D0);
        break;
    case 726:
        sub_A5CE0(prop, 0, sub_225190);
        prop->flags |= 4;
        prop->obj->shownParts = 0;
        prop->state = 0;
        if (setup && setup->unk00 == 'LBO1') {
            sub_A5CE0(prop, 0, 0);
            prop->timer = 0.698f;
            prop->state = 1;
            sub_A5CE0(prop, 2, sub_224F30);
        }
        /* and on */
    case 737:
        ownerDisableEmitters(prop);
        break;
    case 717:
        prop->obj->shownParts = 0;
        break;
    }
}

/* closes the ways between these nodes */
extern int dword_50C530[5][2];                  /* pairs of node numbers */
void sub_2257D0(void)
{
    int i;

    for (i = 0; i < 5; i++) {
        PathLink *link = sub_9D740(&g_pathNodes[sub_9CC40(dword_50C530[i][0])], &g_pathNodes[sub_9CC40(dword_50C530[i][1])]);
        if (link)
            link->flags &= ~0x10000;
    }
}

void sub_225830(void)
{
    if (byte_7DE455 == 13)
        sub_2257D0();
}

void sub_225840(void)
{
    float total = 0.0f, step;
    int i, count = 0;

    for (i = 0; i < g_numPlayers; i++) {
        if (g_players[i].controller > -1) {
            float level;

            switch (g_players[i].prop->chr->prop->roomNum) {
            case 13: case 14: case 15: case 16: level = 0.0f; break;
            case 12: case 19:                   level = 0.65f; break;
            case 6: case 18:                    level = 0.95f; break;
            default:                            level = 1.0f; break;
            }
            total += level;
            count++;
        }
    }
    total /= count;
    step = absf(dword_75C124->level - total) * 0.05f;
    if ((1.0f / dword_4E8CEC) * 0.25f > step)
        step = (1.0f / dword_4E8CEC) * 0.25f;
    if (absf(total - dword_75C124->level) < step)
        dword_75C124->level = total;
    else if (dword_75C124->level > total)
        dword_75C124->level -= step;
    else
        dword_75C124->level += step;
    sub_468A0(&dword_75C124->b, 0, 27, dword_75C124->level, 50.0f, 1.0f, 0);
    sub_468A0(&dword_75C124->a, 0, 25, 1.0f - dword_75C124->level, 50.0f, 1.0f, 0);
}

void sub_2259D0(void)
{
    dword_75C124 = memAlloc(ALIGN16(sizeof(CrossFade)), 1);
    sub_45590(27);
    sub_45590(25);
}

void sub_2259F0(void)
{
    memset(dword_75C124, 0, sizeof(*dword_75C124));
    dword_75C124->a = -1;
    dword_75C124->b = -1;
}

void sub_225A10(void)
{
    sub_225840();
}

/* break prop i of an objective, as if the player had done it */
void sub_225A50(int *objective, int i)
{
    Damage hit;
    Prop *prop;

    switch (*objective) {
    case 1:
        if (i >= 0 && i < 6) {
            prop = sub_227980(1, 207, i);
            sub_B91F0(&hit);
            hit.amount = prop->health + 1.0f;
            hit.attacker = hit.weapon = g_players[sub_356800(0)].prop;
            hit.target = prop;
            sub_BB6C0(&hit);
        }
        break;
    case 2:
        if (i >= 0 && i < 4) {
            prop = dword_78CECC[2].targets->prop[i];
            if (prop) {
                sub_B91F0(&hit);
                hit.amount = prop->health + 1.0f;
                hit.attacker = hit.weapon = g_players[sub_356800(0)].prop;
                hit.target = prop;
                sub_BB6C0(&hit);
            }
        }
        break;
    }
}

/* called for a new prop */
void sub_225B60(Prop *prop)
{
    switch (prop->modelNum) {
    case 200:
        break;
    case 207:
        prop->obj->shownParts = 3;
        break;
    case 201:
    case 203:
    case 204:
    case 205:
    case 208:
        prop->obj->shownParts = 3;
        break;
    default:
        return;
    }
    sub_9E720(prop, sub_BD190);
    prop->maxHealth = 2.0f;
    prop->health = 2.0f;
    prop->unk1DC = 0.5f;
}

/* a player in one of the pools goes into state 0x800 */
static __forceinline void poolUpdate(int i, float share)
{
    int k;

    for (k = 0; k < 4; k++) {
        if (g_players[i].unk0AC >= dword_50D408[k].pos.y &&
            dword_50D408[k].height * share + dword_50D408[k].pos.y >= g_players[i].unk0AC) {
            float z = dword_50D408[k].pos.z - g_players[i].unk0B0;
            float x = dword_50D408[k].pos.x - g_players[i].unk0A8;

            if (dword_50D408[k].radiusSq >= x * x + z * z) {
                F32(g_players[i].prop->chr, 0xB20) =
                    (dword_50D408[k].pos.y + dword_50D408[k].height - g_players[i].unk0AC) / dword_50D408[k].height;
                if (g_players[i].state != 0x800) {
                    if (g_players[i].state != 4)
                        F32(g_players[i].prop->chr, 0xB1C) = 0.0f;
                    playerSetState(&g_players[i], 0x800);
                }
                return;
            }
        }
    }
    F32(g_players[i].prop->chr, 0xB20) = 0.0f;
    if (g_players[i].state == 0x800)
        playerSetState(&g_players[i], 4);
}

void sub_225BF0(void)
{
    Prop *room;
    int i;

    dword_75C128.volume = 0.0f;
    dword_75C128.handle = -1;
    room = bgGetRoomObj(7);
    for (i = 0; i < room->numEmitters; i++)
        sub_10EB10(room->emitters[i], 0.8f, 1.0f);
}

void sub_225C50(void)
{
    sub_46F40(55, &dword_75C128, dword_50D078, 1.0f);
}

void sub_225C70(void)
{
    int i;

    for (i = 0; i < g_numPlayers; i++) {
        float share = 1.0f;

        if (g_players[i].state != 0x800 && g_players[i].state != 4)
            share = 0.4f;
        poolUpdate(i, share);
    }
}

/* move an angle towards another one; 1 when it is there */
int sub_225DF0(float *angle, float to, float speed)
{
    float dt = 1.0f / dword_4E8CEC;
    float step = dt * dword_4E794C * speed;
    float d = *angle - to;

    if (d > step) {
        *angle -= step;
        return 0;
    }
    if (d < 0.0f - step) {
        *angle += step;
        return 0;
    }
    *angle = to;
    return 1;
}

/* let the characters use the two links between the nodes of unk_50D4B0, or not */
static void sub_225E60(int open)
{
    int i;

    for (i = 0; i < 2; i++) {
        PathLink *link = sub_9D780(&g_pathNodes[sub_9CC40(unk_50D4B0[i].a)], &g_pathNodes[sub_9CC40(unk_50D4B0[i].b)]);

        if (link) {
            if (open)
                link->flags |= 0x10000;
            else
                link->flags &= ~0x10000;
        }
    }
}

/* the bomb is shot: it falls, and the crane 'GRAB' goes back for another */
void sub_225ED0(Damage *hit)
{
    Prop *prop = hit->target;

    if (byte_7DE456 != 5 && byte_7DE456 != 6 && prop->state == 1) {
        Prop *crane = propFindByName('GRAB');
        Prop *door = propFindByName('BBDR');

        if (door)
            door->state = 1;
        if (crane)
            ((Crane *)crane->data)->letGo = 1;
        prop->state = 2;
        sub_225E60(0);
    }
}

/* falls and turns once its state is 2 */
void sub_225F40(Prop *prop)
{
    if (prop->state == 2) {
        float dt;

        prop->roomNum = 213;
        prop->rooms[0] = 213;
        prop->numRooms = 1;
        prop->unk032 = 2;
        prop->flags |= 0x40020000;
        dt = 1.0f / dword_4E8CEC;
        prop->unk0B8 -= dt * dword_4E794C * 9.8f;
        dt = 1.0f / dword_4E8CEC;
        prop->pos.y += dt * prop->unk0B8 * dword_4E794C;
        dt = 1.0f / dword_4E8CEC;
        F32(prop, 0xE8) -= dt * dword_4E794C * 10.0f;
        dt = 1.0f / dword_4E8CEC;
        prop->unk0C8 += dt * F32(prop, 0xE8) * dword_4E794C;
        if (prop->pos.y < -200.0f)
            propFree(prop);
    }
    prop->flags018 |= 2;
}

/* flaps: state 0 closing, 1 opening to 70 degrees, 2 waiting */
void sub_226050(Prop *prop)
{
    float dt;
    int i;

    for (i = 0; i < prop->numUnk1F0; i++)
        U8(prop->unk1F0[i], 9) |= 0x20;
    switch (prop->state) {
    case 0:
        dt = 1.0f / dword_4E8CEC;
        prop->timer -= dt * dword_4E794C * 20.0f;
        if (prop->timer < 0.0f)
            prop->timer = 0.0f;
        break;
    case 1:
        dt = 1.0f / dword_4E8CEC;
        prop->timer += dt * dword_4E794C * 90.0f;
        if (prop->timer >= 70.0f) {
            prop->timer = 2.0f;
            prop->state = 2;
        }
        break;
    case 2:
        dt = 1.0f / dword_4E8CEC;
        prop->timer -= dt * dword_4E794C;
        if (prop->timer < 0.0f) {
            prop->timer = 70.0f;
            prop->state = 0;
        }
        break;
    }
    prop->flags018 |= 2;
}

void sub_2261A0(Prop *prop)
{
    Vec3 axis, centre;
    float angle;

    axis.x = 1.0f;
    axis.y = 0.0f;
    axis.z = 0.0f;
    centre.x = 0.0f;
    centre.y = 0.0f;
    centre.z = 0.0f;
    angle = 0.0f;
    switch (prop->state) {
    case 0:
    case 1:
        angle = prop->timer;
        break;
    case 2:
        angle = 70.0f;
        break;
    }
    sub_153240(prop->obj->mtx);
    centre.z += prop->unk1C0.z;
    sub_1536E0(prop->obj->mtx + 16, 0.0f - DEG(angle), &axis, &centre);
    centre.z -= prop->unk1C0.z * 2.0f;
    sub_1536E0(prop->obj->mtx + 32, DEG(angle), &axis, &centre);
    prop->flags |= 0x200000;
}

void sub_2262C0(void)
{
    if (dword_7EB300.unk60 > 0 && dword_7B0CC0 && dword_7B0CC0->sky && dword_7DE460)
        F32(dword_7B0CC0->sky, 0x68) += dword_4E7944 * 63.0f / dword_7EB300.unk60;
}

static __inline float clampf(float x, float lo, float hi)
{
    return MAX(lo, MIN(hi, x));
}

void sub_226310(void)
{
    sub_45590(81);
    sub_45590(1585);
    sub_A5E40(20);
    sub_A5E40(21);
    sub_A5E40(22);
    dword_75C130 = memAlloc(ALIGN16(sizeof(*dword_75C130)), 1);
}

/* how loud a player hears the machine, 0 to 1, by the group of nodes he is in */
static float sub_226350(Chr *chr)
{
    Prop *prop = chr->prop;

    if (modelIsPlaying(prop, 255))
        return 1.0f;
    switch (sub_9D4A0(pathGetNode(chr->node))) {
    case 7:
    case 8:
    case 9: {
        Vec3 a, b;
        float da, db;

        a.x = 16.72f - prop->pos.x;
        a.y = -17.0f - prop->pos.y;
        a.z = 2.4f - prop->pos.z;
        b.x = 24.97f - prop->pos.x;
        b.y = -17.0f - prop->pos.y;
        b.z = 3.76f - prop->pos.z;
        da = (float)sqrt(a.x * a.x + a.y * a.y + a.z * a.z);
        db = (float)sqrt(b.x * b.x + b.y * b.y + b.z * b.z);
        return 1.0f - mathClamp((da + db - 20.0f) * 0.033333335f, 0.0f, 1.0f);
    }
    case 2:
    case 26:
        return clampf((prop->pos.y - 9.0f) * 0.125f, 0.0f, 1.0f);
    case 31:
    case 34:
    case 35:
    case 36:
    case 37:
    case 38:
    case 39:
        return 1.0f;
    }
    return 0.0f;
}

/* two loops that are mixed by where the players are */
void sub_2264F0(void)
{
    float total = 0.0f;
    int count = 0;
    int i;

    for (i = 0; i < g_numPlayers; i++) {
        if (g_players[i].controller > -1) {
            total += sub_226350(g_players[i].prop->chr);
            count++;
        }
    }
    approachValue(&dword_75C130->volume, total / count, (1.0f / dword_4E8CEC) * dword_4E794C * 3.0f);
    sub_468A0(&dword_75C130->sounds[0], 0, 37, 0.99f - dword_75C130->volume, 50.0f, 1.0f, 0);
    sub_468A0(&dword_75C130->sounds[1], 0, 36, dword_75C130->volume - 0.01f, 50.0f, 1.0f, 0);
}

void sub_226600(void)
{
    sub_2264F0();
}

/* at the start of the level: move a path node, and put five emitters into nine rooms */
void sub_226610(void)
{
    Prop *owner = bgGetRoomObj(19);
    PathNode *node = sub_9CCA0(1349);
    int i;

    if (node) {
        node->pos.x = -20.71f;
        node->pos.y = 3.75f;
        node->pos.z = 0.0f;
    }
    memset(dword_75C130, 0, sizeof(*dword_75C130));
    for (i = 0; i < 5; i++) {
        Emitter *e = unk_50D47C[i] < owner->numEmitters ? owner->emitters[unk_50D47C[i]] : dword_7AD288;

        emitterSetFlags(e, 0x10000000, 0);
        if (emitterValid(e))
            emitterSetRooms(e, 9, dword_50D458);
    }
    dword_75C130->sounds[0] = -1;
    dword_75C130->sounds[1] = -1;
}

/* stretched the more it is away from its place; F32(data, 4) is how far it hangs down */
void sub_2266D0(Prop *prop)
{
    float y = F32(prop->data, 0x04);

    sub_153240(prop->obj->mtx);
    sub_153600(prop->obj->mtx + 16, 1.0f, absf(y * 2.0661156f) + 1.0f, 1.0f);
    sub_153550(prop->obj->mtx + 32, 0.0f, y, 0.0f);
    prop->flags |= 0x200000;
}

/* the crane that brings the bombs: it takes hold of one (states 0 to 5), carries it out (6, 7), and comes back once it is told to (8, 9) */
void sub_226770(Prop *prop)
{
    Crane *crane = prop->data;
    Prop *bomb = propFromId(&crane->bomb);
    PathNode *node;
    int i;

    switch (crane->state) {
    case 0: {
        int name = 'BMB1';
        Prop *next;

        next = propFindByName(name);
        while (!(next && !next->state) && name != 'BMB5') {
            name++;
            next = propFindByName(name);
        }
        if (next && !next->state) {
            crane->state = 1;
            crane->bomb = next->id;
            crane->letGo = 0;
        } else {
            crane->state = 6;
            crane->bomb = 0;
            crane->letGo = 0;
        }
        break;
    }
    case 1:
        if (sub_225DF0(&crane->z, bomb->pos.z - prop->unk0A8.z, 6.0f))
            crane->state = 2;
        break;
    case 2:
        if (sub_225DF0(&crane->y, bomb->pos.y - prop->unk0A8.y + bomb->unk1C0.y + 0.6924499f, 6.0f))
            crane->state = 3;
        break;
    case 3:
        crane->holds = 1;
        crane->state = 4;
        break;
    case 4:
        if (sub_225DF0(&crane->y, 0.0f, 6.0f))
            crane->state = 5;
        break;
    case 5:
        if (sub_225DF0(&crane->z, 0.0f, 6.0f))
            crane->state = 6;
        break;
    case 6:
        if (prop->pos.x > -64.5f) {
            prop->pos.y = 16.14f;
            if (!bomb) {
                Vec3 rot;

                rot.x = 0.0f;
                rot.y = 0.0f;
                rot.z = 0.0f;
                bomb = propCreate(281, &prop->pos, &rot, 0, 0);
                crane->bomb = bomb->id;
                crane->holds = 1;
            }
        }
        if (sub_225DF0(&prop->pos.x, -20.711014f, 6.0f))
            crane->state = 7;
        break;
    case 7:
        if (sub_225DF0(&crane->y, -11.72f, 6.0f)) {
            crane->holds = 0;
            if (bomb && !bomb->state) {
                bomb->state = 1;
                sub_225E60(1);
            }
            if (crane->letGo)
                crane->state = 8;
        }
        break;
    case 8:
        if (sub_225DF0(&crane->y, 0.0f, 6.0f))
            crane->state = 9;
        break;
    case 9:
        if (prop->pos.x < -64.5f)
            prop->pos.y = prop->unk0A8.y;
        if (sub_225DF0(&prop->pos.x, prop->unk0A8.x, 6.0f))
            crane->state = 0;
        break;
    }
    prop->pos.z = prop->unk0A8.z + crane->z;
    if (bomb && crane->holds) {
        bomb->pos.x = prop->pos.x - 1.7889862f;
        bomb->pos.y = prop->pos.y + crane->y - bomb->unk1C0.y - 0.6924499f;
        bomb->pos.z = prop->pos.z;
    }
    node = sub_9CCA0(1349);
    if (node) {
        node->pos.x = -20.71f;
        node->pos.y = 3.75f;
        node->pos.z = 0.0f;
    }
    for (i = 0; i < prop->unk1E4; i++)
        F32(prop->unk1F4[i], 0x0C) = F32(prop->unk1F4[i], 0x18) + crane->y - 0.6924499f;
    prop->centre.y = crane->y * 0.5f - 0.6924499f - 0.5f;
    prop->unk1C0.y = absf(crane->y * 0.5f - 0.6924499f - 0.5f);
    sub_9FBE0(prop);
}

/* kills every character that touches its box */
void sub_226B70(Prop *prop)
{
    float box[2][3];
    int i;

    box[0][0] = prop->pos.x - prop->unk1C0.x;
    box[0][1] = prop->pos.y - prop->unk1C0.y;
    box[0][2] = prop->pos.z - prop->unk1C0.z;
    box[1][0] = prop->pos.x + prop->unk1C0.x;
    box[1][1] = prop->pos.y + prop->unk1C0.y;
    box[1][2] = prop->pos.z + prop->unk1C0.z;
    box[0][0] -= 0.1f;
    box[1][0] += 0.1f;
    for (i = 0; i < dword_74C37C; i++) {
        Chr *chr = dword_7A3580[i];
        Vec3 pos;
        Vec3 low, high;

        if ((!chr->prop->player || !playerIsDead(chr->prop->player)) && !(chr->flags24 & 8)) {
            pos.x = chr->prop->centre.x + chr->prop->pos.x;
            pos.y = chr->prop->centre.y + chr->prop->pos.y;
            pos.z = chr->prop->centre.z + chr->prop->pos.z;
            low.x = pos.x - chr->prop->unk1C0.x;
            low.y = pos.y - chr->prop->unk1C0.y;
            low.z = pos.z - chr->prop->unk1C0.z;
            high.x = pos.x + chr->prop->unk1C0.x;
            high.y = pos.y + chr->prop->unk1C0.y;
            high.z = pos.z + chr->prop->unk1C0.z;
            if (!(box[0][0] > high.x) && !(low.x > box[1][0]) && !(box[0][1] > high.y) && !(low.y > box[1][1]) && !(box[0][2] > high.z) &&
                box[1][2] >= low.z) {
                Vec3 dir;

                dir.x = 1.0f;
                dir.y = 0.0f;
                dir.z = 0.0f;
                sub_EFBD0(44, 23, &pos, &dir, chr->prop, chr->prop, 0.0f, 1);
                chr->prop->flags &= ~1;
                sub_BD090(chr->prop);
            }
        }
    }
}

/* called for a new prop: the crane, its bombs, the flaps and the things that crush */
void sub_226D50(Prop *prop, int key)
{
    Crane *crane;

    switch (prop->modelNum) {
    case 282:
        prop->data = sub_A59F0((int)prop, key, sizeof(Crane));
        memset(prop->data, 0, sizeof(Crane));
        crane = prop->data;
        crane->z = prop->pos.z;
        crane->y = prop->pos.y;
        crane->state = 0;
        sub_A5CE0(prop, 3, sub_226770);
        sub_A5CE0(prop, 2, sub_2266D0);
        break;
    case 281:
        prop->flags |= 0x10;
        prop->state = 0;
        prop->unk0B8 = 0.0f;
        sub_A5CE0(prop, 3, sub_225F40);
        sub_9E720(prop, sub_225ED0);
        break;
    case 283:
        prop->state = 0;
        prop->timer = 0.0f;
        sub_A5CE0(prop, 3, sub_226050);
        sub_A5CE0(prop, 2, sub_2261A0);
        break;
    case 279:
    case 280:
        sub_A5CE0(prop, 3, sub_226B70);
        break;
    }
}

static __forceinline void breakUp(Damage *hit, int pieces)
{
    hit->target->health -= hit->amount;
    if (hit->target->health <= 0.0f) {
        Vec3 *pos = 0;
        Vec3 *dir = 0;

        if (hit->position)
            pos = hit->position;
        if (hit->unk2C)
            dir = hit->unk2C;
        sub_16F470(hit->target, pieces, 6, 0, pos, dir, hit->unk34);
        sub_9E720(hit->target, 0);
        propFree(hit->target);
    }
}

void sub_226E60(Damage *hit)
{
    breakUp(hit, 0x5C);
}

void sub_226ED0(Damage *hit)
{
    breakUp(hit, 0x0C);
}

/* called for a new prop: things that hang on a joint, and things that break */
void sub_226F60(Prop *prop, int *setup)
{
    int joint;

    switch (prop->modelNum) {
    case 223:
    case 224:
        prop->flags |= 0x10;
        sub_9E720(prop, sub_226E60);
        break;
    case 222:
        prop->flags |= 0x10;
        sub_9E720(prop, sub_226ED0);
        prop->maxHealth = 0.2f;
        prop->health = 0.2f;
        prop->unk1DC = 0.1f;
        break;
    case 212:
        if (prop->body) {
            Vec3 axis;

            axis.x = 0.0f;
            axis.y = 0.5f;
            axis.z = 0.5f;
            joint = sub_16B380(prop->body, 0, &(dword_79094C == 70 ? sub_877C0(14, 0) : sub_877C0(20, 0))->x, &axis.x);
            sub_16B870(joint, -0.5f, 0.5f);
            sub_16B7E0(joint, 0.05f);
            sub_16B830(joint, 0.4f);
            sub_16B850(joint, *setup);
            sub_9E720(prop, sub_226F40);
        }
        break;
    case 215:
    case 216:
    case 221:
        if (prop->body) {
            joint = sub_16B1C0(prop->body, 0, &prop->pos.x);
            sub_16B7E0(joint, 0.05f);
            sub_16B850(joint, *setup);
        }
        break;
    }
}
