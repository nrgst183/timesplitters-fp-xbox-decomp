/* level scripts, 0x210270 - 0x214FF0 */
#include "i.h"
#include "../g/scripts.h"
#include "screen.h"
#include "game.h"
#include "physics.h"
#include "actors.h"
#include "level.h"
#include "weapons.h"
#include "model.h"
#include "maths.h"
#include "cpu.h"
#include "text.h"
#include "random.h"
#include "sound.h"
#include "effects.h"
#include "sqrt.h"
#include "rooms.h"
#include "draw.h"
#include "texture.h"
#include "system.h"
#include "loadList.h"
#include "curves.h"
#include <stdio.h>
#include <float.h>
#include <string.h>
#include "animcalls.h"
#include "chrcalls.h"
#include "propcalls.h"
#include "soundcalls.h"
#include "hits.h"
#include "uicalls.h"


/* what the level with these scripts keeps */
typedef struct LevelState210 {
    float level;                /* 0x00 of the looping sound 6: by room, sub_210470 */
    int   sound;                /* 0x04 */
    float speed;                /* 0x08 of the machine, 0 to 1, for sound 1390 */
    int   sound2;               /* 0x0C */
    int   sound3;               /* 0x10 */
    Prop *rider;                /* 0x14 the player on the machine */
    int   ticks;                /* 0x18 since he got on */
    Vec3  prevPos;              /* 0x1C of the rider */
    int   numCues;              /* 0x28 sounds of unk_506B78 played */
    int   numMessages;          /* 0x2C */
} LevelState210;

static LevelState210 *dword_75C0B0;
extern int dword_75C0C8;
extern int unk_75C0B4;          /* a picture of 128 by 128 */
extern int dword_75C0C4;
extern int dword_75C0AC;
static int dword_75C0A8, dword_75C0CC, dword_75C0D8;
extern TextOverlay *dword_75C0B8;
static float dword_75C0BC;
void debugNull();
extern CsPak dword_5069F8[8], dword_506AB8[8];
extern EmitterDef dword_78D940, dword_78DAC0;
extern ParticleDef dword_78D8A0, dword_78DA20;
extern Emitter *dword_78DA0C, *dword_78DA10;
static int dword_75C0C0;

static __forceinline void normalize(Vec3 *v)
{
    float lenSq = v->x * v->x + v->y * v->y + v->z * v->z;

    if (lenSq > 0.0000001f) {
        float s = divSqrt(1.0f, lenSq);

        v->x *= s;
        v->y *= s;
        v->z *= s;
    }
}

static __forceinline void addScaled(Vec3 *v, float s, Vec3 *d)
{
    v->x += s * d->x;
    v->y += s * d->y;
    v->z += s * d->z;
}

/* the prop with this id; the id is cleared when it is gone */
static __inline Prop *propFromId(unsigned int *id)
{
    unsigned int n = *id;
    Prop *prop;

    if (n == 0)
        return 0;
    prop = &g_props[n >> 22];
    if (prop->id != n) {
        *id = 0;
        return 0;
    }
    return prop;
}

/* a path the machine that belongs to a prop of the group BELT carries things along, 124 bytes */
typedef struct Belt {
    int   count;                /* 0x00 of points */
    Vec3  points[8];            /* 0x04 */
    unsigned short rooms[8];    /* 0x64 of each piece, sub_2113E0 */
    float radiusSq;             /* 0x74 */
    float speed;                /* 0x78 */
} Belt;
ASSERT_SIZE(Belt, 124);
extern Belt unk_506C20[4];

/* sounds along the way of the machine, 12 bytes; node 0 ends them */
typedef struct SoundCue { int node, sound; float volume; } SoundCue;
extern SoundCue dword_506B78[];

/* what a character says when it is shot at; two tables of three */
typedef struct Line { int sound, flag; } Line;
extern Line dword_506E10[3], dword_506E28[3];

/* a character that is waited for, 12 bytes */
typedef struct Awaited { int name; unsigned int id; int state; } Awaited;
extern Awaited dword_506E40[10];

/* 20 bytes, up to 300 in the block dword_75C0CC */
typedef struct Blob { Vec3 pos; float time; int unk10; } Blob;
ASSERT_SIZE(Blob, 20);

/* of a lift, 60 bytes */
typedef struct LiftData {
    int   unk00[2];
    int   unk08;                /* 0x08 a state, 0 or 3 at the start */
    float unk0C;
    float unk10;
    float unk14;
    float height;               /* 0x18 */
    Vec3  from, to;             /* 0x1C, 0x28 */
    int   unk34, unk38;         /* 0x34 */
} LiftData;
ASSERT_SIZE(LiftData, 60);

/* points a wire or tongue jumped to, 72 bytes */
typedef struct Trail {
    Vec3  points[5];            /* 0x00 */
    int   next;                 /* 0x3C */
    int   full;                 /* 0x40 all five are set */
    float time;                 /* 0x44 until the next one */
} Trail;
ASSERT_SIZE(Trail, 72);
extern Trail *dword_78DAB0[4];
int dword_75C0D4;

void sub_167AB0(int body, float *);
void sub_167B40(int body, float *m);
void sub_210860(Prop *prop);
void sub_211AC0();
void sub_212220(Prop *);
void sub_2126D0();
void sub_2130D0();

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

void sub_351260(Damage *hit);
void sub_3734E0(Prop *screen);
void sub_373500(void);

/* put a marker on the player's character, once */
void sub_210270(void)
{
    Chr *chr = sub_277FE0();

    if (chr) {
        sub_227650(1, 3.0f);
        if (!dword_75C0B0->numMessages) {
            Prop *prop = chr->prop;

            prop->unk268 = messageAlloc();
            sub_12C830(prop->unk268, prop);
            dword_7B0C7C->target = prop;
            dword_75C0B0->numMessages++;
        }
    }
}

/* hang two characters up by a joint, each on its own bone */
void sub_2102D0(Prop *prop)
{
    Chr *chr = prop->chr;
    Vec3 pos;

    if (chr->def) {
        switch (chr->def->team) {
        case 'HGZ1':
            vecCopy(&pos, sub_877C0(19, 0));
            pos.y -= 0.5f;
            sub_352120(prop, 'sc1j', 1, prop->obj->bones->neck, &pos);
            break;
        case 'HGZ2':
            vecCopy(&pos, sub_877C0(19, 1));
            pos.y += 0.5f;
            sub_352120(prop, 'sc2j', 7, prop->obj->bones->unk50, &pos);
            break;
        }
    }
}

/* a shot at the right part cuts the first of them loose */
void sub_2103C0(Damage *hit)
{
    Prop *prop = hit->target;
    Chr *chr = prop->chr;
    int joint = -1;

    if (chr->def) {
        int part = sub_D6A80();
        if (chr->def->team == 'HGZ1' && prop->obj->bones->nodes[part] == 4) {
            joint = sub_16B8C0('sc1j');
            dword_75C0C4 = 0;
            sub_9E720(prop, sub_351260);
            sub_A5CE0(prop, 3, 0);
            if (joint >= 0)
                jointFree(joint);
        }
    }
    if (chr->ragdoll) {
        if (joint < 0)
            sub_351260(hit);
        else
            sub_3516A0(chr->ragdoll);
    }
}

/* how loud the sound of the place is in the room of a player */
static float sub_210470(Player *player)
{
    switch (player->prop->roomNum) {
    case 1:
    case 28:
    case 33:
    case 38:
    case 66:
        return 0.5f;
    case 93:
        sub_2274C0(11, 0);
    case 3:
    case 5: case 6: case 7:
    case 19: case 20:
    case 31:
    case 36: case 37:
    case 43:
    case 46: case 47: case 48:
    case 50: case 51: case 52: case 53: case 54: case 55: case 56: case 57: case 58: case 59:
    case 60: case 61: case 62: case 63: case 64: case 65:
    case 69: case 70: case 71: case 72: case 73: case 74: case 75: case 76: case 77: case 78:
    case 79: case 80: case 81: case 82: case 83:
    case 85: case 86: case 87: case 88: case 89: case 90: case 91: case 92:
    case 94:
    case 97: case 98:
        return 1.0f;
    case 8:
        return 0.8f;
    case 9:
        return 0.6f;
    case 10:
        return 0.4f;
    case 29:
    case 34:
    case 35:
        return 0.25f;
    case 2:
    case 4:
    case 30:
    case 32:
    case 39:
    case 95:
        return 0.75f;
    case 11:
    case 12:
    case 41:
    case 42:
        return 0.2f;
    default:
        return -0.1f;
    }
}

/* guns that go with animations */
void sub_2106A0(Prop *prop)
{
    if (sub_61570(prop, 1)) {
        AnimSlot *slot = modelGetAnimSlot(prop);

        if (slot->anim == 557) {
            Chr *chr = prop->chr;
            chr->unk094 = 62;
            chr->unk54C[0] = 0;
        }
        if (slot->anim == 383) {
            Chr *chr = prop->chr;
            chr->unk094 = 62;
            chr->unk54C[0] = 0;
        }
        if (slot->anim == 558) {
            Chr *chr = prop->chr;
            chr->unk54C[62] = 0;
            chr->unk094 = 0;
        }
        if (slot->anim == 391) {
            Chr *chr = prop->chr;
            chr->unk54C[62] = 0;
            chr->unk094 = 0;
        }
        if (slot->anim == 511) {
            Chr *chr = prop->chr;
            chr->unk54C[53] = 0;
            chr->unk094 = 0;
        }
        if (slot->anim == 510) {
            Chr *chr = prop->chr;
            chr->unk094 = 53;
            chr->unk54C[0] = 0;
            sub_1BA220(chr, 9, 1000);
        }
    }
}

/* take something out during an animation and throw it */
void sub_210770(Prop *prop)
{
    if (modelGetAnimSlot(prop)->anim == 563) {
        if (sub_61570(prop, 0x8000)) {
            Chr *chr = prop->chr;
            chr->unk094 = 63;
            chr->unk54C[0] = 0;
        }
        if (sub_61570(prop, 0x4000)) {
            Chr *chr = prop->chr;
            Prop *thrown = sub_1727A0(chr->prop->obj, 8, 1873, 0, 0.0f, 0.0f, 0.0f, 17, 0x400000, 3.66f);
            if (thrown)
                sub_AE240(thrown, 10.0f, 8);
            chr->unk094 = 0;
            chr->unk54C[63] = 0;
        }
    }
}

/* load what the level needs */
void sub_210580(void)
{
    dword_75C0B0 = memAlloc(48, 1);
    sub_18680(128, 128, &unk_75C0B4);
    sub_A5E40(572);
    sub_A5E40(576);
    sub_A5E40(579);
    sub_A5E40(574);
    sub_A5E40(581);
    sub_A5E40(506);
    sub_A5E40(586);
    sub_A5E40(588);
    sub_A5E40(585);
    sub_A5E40(582);
    sub_A5E40(587);
    sub_A5E40(1483);
    sub_A5E40(229);
    texLoad(482);
    sub_45590(1390);
    sub_45590(81);
    sub_45590(1585);
    sub_45590(1609);
    sub_45590(1610);
    sub_45590(325);
    sub_45590(5666);
}

int sub_210680(Prop *prop, int msg)
{
    switch (msg) {
    case 3:
    case 5:
        dword_7B0C7C->target = 0;
        break;
    }
    return 0;
}

void sub_210820(void)
{
    sub_3445E0(dword_75C0B8, 0.5f);
}

void sub_210840(void)
{
    sub_341A10(dword_75C0B8, 0.5f);
}

#define RANDOM() (syncRand() * 2.3283064e-10f)
#define SECOND_PART() ((1.0f / dword_4E8CEC) * dword_7DE318 - dword_7DE318 / dword_4E8CEC)      /* how far the present second is, 0 to 1 */
#define PART_FLAGS(obj, part) (((Material *)(obj)->partAnim)[part].flags)

/* the four letters of a name */
typedef struct Letters { unsigned int d : 8, c : 8, b : 8, a : 8; } Letters;

/* the pictures on a screen or a wall of screens. Prop.state: 0xFF 1 flickers; 0xFF00 what it shows: 1 noise, 2 the picture of this level, 3 none, 4 a camera;
   0xF0000 how the picture moves; 0xF00000 8: a quarter of it, by the last two letters of the name */
void sub_210860(Prop *prop)
{
    int lamp = 0, screen = -1, part = -1;
    int name = prop->name;
    int count;

    if (((Letters *)&name)->a == 'V') {
        Prop *first = propFindByName(((Letters *)&name)->b << 16 | 0x56003030);
        if (first) {
            prop->unk1A4 = first->unk1A4;
            prop->state = first->state;
        }
    }
    if (!prop->state)
        return;
    switch (prop->modelNum) {
    case 494:
        if (prop->obj->shownParts & 1) {
            lamp = 2;
            screen = 3;
        } else if (prop->obj->shownParts & 2) {
            lamp = 3;
            screen = 3;
        } else if (prop->obj->shownParts & 4) {
            lamp = 4;
            screen = 3;
        } else if (prop->obj->shownParts & 8) {
            lamp = 5;
            screen = 3;
        } else {
            if (prop->obj->shownParts & 0x10)
                lamp = 6;
            screen = 3;
        }
        part = screen;
        break;
    case 491:
        if (prop->obj->shownParts & 1)
            lamp = 1;
        else if (prop->obj->shownParts & 2)
            lamp = 2;
        else if (prop->obj->shownParts & 4)
            lamp = 3;
        else if (prop->obj->shownParts & 8)
            lamp = 4;
        else if (prop->obj->shownParts & 0x10)
            lamp = 5;
        else if (prop->obj->shownParts & 0x20)
            lamp = 6;
        else if (prop->obj->shownParts & 0x40)
            lamp = 7;
        screen = 4;
        part = screen;
        break;
    }
    switch (prop->state & 0xFF) {
    case 1:
        if (prop->timer > 1.0f)
            prop->timer += (1.0f / dword_4E8CEC) * dword_4E7944;
        else
            prop->timer -= (1.0f / dword_4E8CEC) * dword_4E7944;
        if (prop->timer > 2.0f)
            prop->timer = RANDOM() * 0.1f;
        else if (prop->timer < 0.0f)
            prop->timer = 2.0f - RANDOM() * 0.1f;
        if (prop->timer < 1.0f) {
            int i;
            int *colours;

            sub_96A40(prop->obj, lamp, 0, 4);
            colours = (int *)sub_968C0(prop->obj, lamp, 0, 4, 0, 0, &count);
            for (i = 0; i < count; i++)
                *colours++ = 0;
        }
        break;
    }
    if (prop->state & 0xFF00)
        prop->obj->shownParts = (prop->obj->shownParts & 0x80) | 1;
    switch (prop->state & 0xFF00) {
    case 0x100: {
        void *m = sub_151640();
        ObjPartTex *tex = objMakePartTex(prop->obj);

        tex[screen].texture = texGetId(822);
        if (prop->obj->partAnim && (PART_FLAGS(prop->obj, part) & 0x8000)) {
            sub_153550(m, RANDOM(), RANDOM(), 0.0f);
            objSetPartAnim(prop->obj, part, m);
        }
        break;
    }
    case 0x200: {
        ObjPartTex *tex = objMakePartTex(prop->obj);

        tex[screen].texture = unk_75C0B4;
        dword_75C0C8 = 1;
        break;
    }
    case 0x300:
        objMakePartTex(prop->obj)[screen].texture = -5;
        break;
    case 0x400: {
        ObjPartTex *tex = objMakePartTex(prop->obj);

        sub_CEED0(sub_C6100('MVTS'), 0.1f);
        tex[screen].texture = sub_C9B50();
        break;
    }
    }
    if ((prop->state & 0xFF00) != 0x100 && prop->obj->partAnim && (PART_FLAGS(prop->obj, part) & 0x8000)) {
        int quarter = 0;
        float base[16];

        if ((prop->state & 0xF00000) == 0x800000) {
            float x = (float)(((prop->name >> 8) & 0xFF) - '0');
            float y = (float)((prop->name & 0xFF) - '0');

            sub_153600(base, 0.5f, 0.5f, 1.0f);
            matSetPosition(base, x * 0.5f, y * 0.5f, 0.0f);
            quarter = 1;
        } else
            sub_153240(base);
        switch (prop->state & 0xF0000) {
        case 0x10000: {
            float *m = sub_151640();
            float size = SECOND_PART() * 0.25f + 0.75f;

            sub_153600(m, 1.0f, size, 1.0f);
            matSetPosition(m, 0.0f, (1.0f - size) * 0.5f, 0.0f);
            if (quarter)
                sub_153650(m, base);
            objSetPartAnim(prop->obj, part, m);
            break;
        }
        case 0x20000: {
            float *m = sub_151640();
            float lean = (RANDOM() - 0.5f) * 0.1f;

            sub_153240(m);
            m[4] = lean * -2.0f;
            matSetPosition(m, lean, 0.0f, 0.0f);
            if (quarter)
                sub_153650(m, base);
            objSetPartAnim(prop->obj, part, m);
            break;
        }
        case 0x30000: {
            float *m = sub_151640();
            float lean = (SECOND_PART() - 0.5f) * 0.01f;

            sub_153240(m);
            if (dword_7DE318 / dword_4E8CEC % 2)
                lean = 0.0f - lean;
            m[4] = lean * -2.0f;
            matSetPosition(m, lean, 0.0f, 0.0f);
            if (quarter)
                sub_153650(m, base);
            objSetPartAnim(prop->obj, part, m);
            break;
        }
        case 0x40000: {
            float *m = sub_151640();

            sub_153550(m, 0.0f, SECOND_PART(), 0.0f);
            if (quarter)
                sub_153650(m, base);
            objSetPartAnim(prop->obj, part, m);
            break;
        }
        default:
            if (quarter) {
                float *m = sub_151640();

                sub_1531D0(m, base);
                objSetPartAnim(prop->obj, part, m);
            }
            break;
        }
    }
}

void sub_210FF0(void)
{
    dword_75C0A8 = 0;
    dword_75C0CC = 0;
}

void sub_211000(Prop *prop, int *pad)
{
    if (padGetButtons(pad[0]) & pad[9]) {
        heapFree((void *)dword_75C0CC);
        dword_75C0A8 = 0;
        dword_75C0CC = 0;
    }
}

void sub_211040(void)
{
    int i;

    dword_75C0CC = (int)heapAlloc(6000, 1, &dword_75C0CC, sub_210FF0);
    dword_75C0A8 = dword_75C0CC != 0;
    for (i = 0; i < dword_75C0A8; i++) {
        Blob *blob = (Blob *)dword_75C0CC + i;

        blob->pos.x = syncRand() % 20 - 10.0f;
        blob->pos.y = syncRand() % 20 - 10.0f;
        blob->pos.z = randomFloat();
        blob->time = randomRange(0.75f, 1.25f) * 4.0f;
        blob->unk10 = 1;
    }
}

void sub_211150(int unused, Prop *who)
{
    if ((byte_7DE455 != 10 || g_numPlayers <= 1) && who && who->player && who->player->state != 0x100) {
        sub_211040();
        sub_D4B00(who->player, sub_C6100('MVTS'), sub_211000, 2, 34, 0);
    }
}

/* is the point near a belt? Gives the nearest point on it and the number of the piece. */
int sub_211240(Vec3 *pos, Vec3 *out, int *piece, int index)
{
    Belt *belt = &unk_506C20[index];
    float best = FLT_MAX;
    Vec3 nearest;
    int i;
    int found = -1;

    for (i = 0; i < belt->count - 1; i++) {
        Vec3 d, r, q;
        float t, dist;

        d.x = belt->points[i + 1].x - belt->points[i].x;
        d.y = belt->points[i + 1].y - belt->points[i].y;
        d.z = belt->points[i + 1].z - belt->points[i].z;
        r.x = belt->points[i].x - pos->x;
        r.y = belt->points[i].y - pos->y;
        r.z = belt->points[i].z - pos->z;
        t = -((r.x * d.x + r.y * d.y + r.z * d.z) / (d.x * d.x + d.y * d.y + d.z * d.z));
        t = MAX(0.0f, MIN(1.0f, t));
        q.x = t * d.x + belt->points[i].x;
        q.y = t * d.y + belt->points[i].y;
        q.z = t * d.z + belt->points[i].z;
        dist = (q.x - pos->x) * (q.x - pos->x) + (q.y - pos->y) * (q.y - pos->y) + (q.z - pos->z) * (q.z - pos->z);
        if (dist < best) {
            nearest.x = q.x;
            nearest.y = q.y;
            nearest.z = q.z;
            best = dist;
            found = i;
        }
    }
    if (found != -1 && best < belt->radiusSq) {
        if (out) {
            out->x = nearest.x;
            out->y = nearest.y;
            out->z = nearest.z;
        }
        *piece = found;
        return 1;
    }
    return 0;
}

/* what the nearest belt does to a thing at pos: push for this tick, its direction as angles, the nearest point on it, the room of that piece and
   the seconds since its start. Belt 1 is left out. 0, room 524 and FLT_MAX when the thing is not near one.
   Each part of the middle of a belt is divided in its own line: with one local for 1 / count the additions in the loop in front take their operands the other way round (0x2114D0) */
void sub_2113E0(Vec3 *pos, Vec3 *push, Vec3 *angles, Vec3 *place, int *room, float *seconds)
{
    float best = FLT_MAX;
    int nearest = 0;
    int i, j, piece;
    Vec3 at;

    for (i = 0; i < 4; i++) {
        Belt *belt = &unk_506C20[i];
        Vec3 sum;

        sum.x = 0.0f;
        sum.y = 0.0f;
        sum.z = 0.0f;
        if (i != 1) {
            float dist;

            for (j = 0; j < belt->count; j++) {
                sum.x += belt->points[j].x;
                sum.y += belt->points[j].y;
                sum.z += belt->points[j].z;
            }
            sum.x /= belt->count;
            sum.y /= belt->count;
            sum.z /= belt->count;
            dist = (sum.x - pos->x) * (sum.x - pos->x) + (sum.y - pos->y) * (sum.y - pos->y) + (sum.z - pos->z) * (sum.z - pos->z);
            if (dist < best) {
                best = dist;
                nearest = i;
            }
        }
    }
    angles->x = 0.0f;
    angles->y = 0.0f;
    angles->z = 0.0f;
    if (sub_211240(pos, &at, &piece, nearest)) {
        Belt *belt = &unk_506C20[nearest];
        Vec3 way;
        float lenSq;

        way.x = belt->points[piece + 1].x - belt->points[piece].x;
        way.y = belt->points[piece + 1].y - belt->points[piece].y;
        way.z = belt->points[piece + 1].z - belt->points[piece].z;
        lenSq = way.z * way.z + way.y * way.y + way.x * way.x;
        if (lenSq > 0.0000001f) {
            float s = divSqrt(1.0f, lenSq);

            way.x = s * way.x;
            way.y = s * way.y;
            way.z = s * way.z;
        }
        push->x = (0.0f - (1.0f / dword_4E8CEC) * dword_4E7944 * belt->speed) * way.x;
        push->y = (0.0f - (1.0f / dword_4E8CEC) * dword_4E7944 * belt->speed) * way.y;
        push->z = (0.0f - (1.0f / dword_4E8CEC) * dword_4E7944 * belt->speed) * way.z;
        *room = belt->rooms[piece];
        {
            float z = at.z - belt->points[piece].z, y = at.y - belt->points[piece].y, x = at.x - belt->points[piece].x;

            *seconds = (float)sqrt(x * x + y * y + z * z) / belt->speed;
        }
        sub_153CD0(&way, &angles->x, &angles->y);
        if (*seconds < 0.2f && piece - 1 >= 0) {
            float yaw;

            way.x = belt->points[piece].x - belt->points[piece - 1].x;
            way.y = belt->points[piece].y - belt->points[piece - 1].y;
            way.z = belt->points[piece].z - belt->points[piece - 1].z;
            sub_153CD0(&way, 0, &yaw);
            yaw -= angles->y;
            while (yaw <= -180.0f)
                yaw += 360.0f;
            while (yaw > 180.0f)
                yaw -= 360.0f;
            angles->y += (1.0f - *seconds * 5.0f) * yaw;
        }
        place->x = at.x;
        place->y = at.y;
        place->z = at.z;
    } else {
        push->x = 0.0f;
        push->y = 0.0f;
        push->z = 0.0f;
        *room = 524;
        *seconds = FLT_MAX;
        place->x = 0.0f;
        place->y = 0.0f;
        place->z = 0.0f;
    }
}

/* direction of the belt at a point; returns its speed, 0 when the point is not on it */
float sub_211890(Vec3 *pos, Vec3 *dir, int index)
{
    Belt *belt = &unk_506C20[index];
    int piece;

    if (sub_211240(pos, 0, &piece, index)) {
        float lenSq;

        dir->x = belt->points[piece + 1].x - belt->points[piece].x;
        dir->y = belt->points[piece + 1].y - belt->points[piece].y;
        dir->z = belt->points[piece + 1].z - belt->points[piece].z;
        lenSq = dir->x * dir->x + dir->y * dir->y + dir->z * dir->z;
        if (lenSq > 0.0000001f) {
            float s = divSqrt(1.0f, lenSq);

            dir->x *= s;
            dir->y *= s;
            dir->z *= s;
        }
        return belt->speed;
    }
    return 0.0f;
}

/* asked about a contact of a body: a belt adds its speed */
int sub_211990(int body, Contact *contact, int unused, int unused2, Vec3 *velocity)
{
    Prop *prop = sub_1656B0(body);
    Prop *belt;

    if (contact->a->setup && contact->a->setup->unk04 == 'BELT')
        belt = contact->a;
    else
        belt = contact->b;
    if (contact->a && contact->b) {
        if (belt->setup && belt->setup->unk04 == 'BELT') {
            Vec3 dir;
            float speed = sub_211890(&contact->pos, &dir, belt->state);

            if (speed != 0.0f) {
                velocity->x += dir.x * speed;
                velocity->y += dir.y * speed;
                velocity->z += dir.z * speed;
            }
        } else {
            sub_165D50(prop->body, 0, 0);
        }
    }
    return 0;
}

void sub_211A80(Prop *prop, Prop **p)
{
    Prop *other = p[0];
    if (other && other->body) {
        sub_165D50(other->body, sub_211990, 0);
        sub_167880(other->body);
    }
}

void sub_211AC0(Prop *prop) { sub_167F90(prop); }

/* while the second after the second hit still runs, the joint of the same name can break at random */
void sub_211AD0(Prop *prop)
{
    if (prop->state == 1) {
        prop->timer -= dword_4E7944 * (1.0f / dword_4E8CEC);
        if (prop->timer > 0.0f && syncRand() % (unsigned int)(float)(2 * dword_4E8CEC) < (unsigned int)dword_4E7944) {
            jointFree(sub_16B8C0(prop->name));
            prop->state = 2;
        }
    }
}

/* a prop that hangs by its corner from the place where it is */
static __forceinline int hangProp(Prop *prop)
{
    float m[16];
    Vec3 v;
    int joint;

    sub_1531D0(m, bodyGet(prop->body)->unk000);
    v.x = prop->centre.x + prop->pos.x;
    v.y = prop->centre.y + prop->pos.y;
    v.z = prop->centre.z + prop->pos.z;
    matSetPosition(m, v.x, v.y, v.z);
    v.x = -0.5f;
    v.y = 0.2f;
    v.z = 0.0f;
    matTransformPoint(m, &v);
    joint = sub_16B1C0(prop->body, 0, &v.x);
    sub_16B7E0(joint, 0.05f);
    sub_16B830(joint, 0.4f);
    return joint;
}

/* a hit on a sign: it hangs by one corner, then falls */
void sub_211B70(Damage *hit)
{
    Prop *prop = hit->target;

    if (prop->body) {
        switch (prop->state) {
        case 0:
            if ((int)(syncRand() % 10) < 7) {
                sub_1711D0(hit, 0);
            } else {
                jointFree(sub_16B8C0(prop->name));
                sub_16B850(hangProp(prop), prop->name);
                sub_167880(prop->body);
                prop->state = 1;
                prop->timer = 1.0f;
            }
            break;
        case 1:
            if ((int)(syncRand() % 10) < 7) {
                sub_1711D0(hit, 0);
                prop->timer = 1.0f;
            } else {
                jointFree(sub_16B8C0(prop->name));
                prop->state = 2;
            }
            break;
        }
    }
}

/* a sign that swings on its upper edge */
static void sub_211D10(Prop *prop, int *setup)
{
    float m[16];
    Vec3 axis, pos;
    int joint;

    axis.x = 0.0f;
    axis.y = 1.0f;
    axis.z = 0.0f;
    prop->state = 0;
    sub_A14B0((Mtx *)m, prop, 1, 0);
    pos.x = -0.5f;
    pos.y = -0.5f;
    pos.z = 0.0f;
    matTransformPoint(m, &pos);
    prop->body = sub_16C170(prop, 1);
    sub_172760(prop->body, prop, 1, 26, 0x200100);
    joint = sub_16B380(prop->body, 0, &pos.x, &axis.x);
    sub_16B870(joint, -1.5707964f, 0.0f);
    sub_16B7E0(joint, 0.05f);
    sub_16B830(joint, 0.4f);
    sub_16B850(joint, setup[0]);
    prop->flags |= 0x10;
    sub_A5CE0(prop, 3, sub_211AD0);
    sub_9E720(prop, sub_211B70);
}

/* a sliding part of three doors: moves two matrices */
void sub_211E10(Prop *prop, float open)
{
    if (prop->modelNum == 568) {
        sub_153240(prop->obj->mtx);
        sub_153550(prop->obj->mtx + 16, 0.0f, open * 0.85f, 0.0f);
        sub_153550(prop->obj->mtx + 32, 0.0f, open, 0.0f);
    }
    if (prop->modelNum == 569) {
        sub_153240(prop->obj->mtx);
        sub_153550(prop->obj->mtx + 16, 0.0f, open * 0.85f, 0.0f);
        sub_153550(prop->obj->mtx + 32, 0.0f, open, 0.0f);
    }
    if (prop->modelNum == 570) {
        sub_153240(prop->obj->mtx);
        sub_153550(prop->obj->mtx + 16, 0.0f, open * 0.85f, 0.0f);
        sub_153550(prop->obj->mtx + 32, 0.0f, open, 0.0f);
    }
    prop->flags |= 0x200000;
    prop->flags018 |= 0x82;
}

static __inline float wrap180(float x)
{
    float turns = (float)floor((x - -180.0f) * (1.0f / 360.0f));

    return x - turns * 360.0f;
}

/* take the angles of the machine from its matrix */
static void sub_211F50(Prop *prop, int moving)
{
    float m[16];
    Vec3 v;
    float heading, roll;

    v.x = 0.0f;
    v.y = 1.0f;
    v.z = 0.0f;
    sub_1531D0(m, prop->obj->mtx);
    sub_152EC0(m, &v);
    sub_1528A0(m, &v.x, &v.y, &v.z);
    v.x = v.x * 57.2957764f;
    heading = v.y * 57.2957764f - 90.0f;
    v.y = wrap180(heading);
    roll = v.z * 57.2957764f;
    prop->unk0D0 = moving ? v.y - prop->unk0D4.y : 0.0f;
    prop->unk0D4.x = v.x;
    prop->unk0D4.y = v.y;
    prop->unk0D4.z = roll;
}

/* the player leaves the machine */
void sub_212060(void)
{
    Prop *machine = propFindByName('MCHT');
    Prop *control = propFindByName('MINC');
    Player *player = dword_7B0C7C ? dword_7B0C7C : &g_players[0];
    Chr *chr = player->prop->chr;

    if (machine)
        machine->flags &= ~0x61;
    if (control && control->state != 0) {
        playerSetState(player, 2);
        chr->unkC04 = 0;
        sub_A5CE0(control, 3, 0);
        chr->floorHeight = sub_C3E60((Vec3 *)&player->unk0A8, player->height, dword_53A3C8[chr->type48].unk24,
                                    &chr->unkC00, 0, 1);
        control->state = 0;
    }
    dword_75C0B0->rider = 0;
}

/* end the round in failure, with a message */
void sub_212160(int unused)
{
    char text[256];
    int i;

    if (byte_7DE455 == 10 && g_numPlayers > 1)
        sprintf(text, sub_3D7B0(5702), sub_3D7B0(7397));
    else
        sprintf(text, sub_3D7B0(5702), sub_3D7B0(3479));
    for (i = 0; i < sub_1CDAE0(); i++)
        sub_12D350(i, 4, text, 1.6f);
    dword_7DE45C |= 0x10000;
    sub_67450(0);
}

void sub_212130(Action *action)
{
    /* the kind of the prop is not known: could be Pickup.node */
    int *data = propFindByName(action->def->name)->data;
    if (!data[14])
        data[14] = 1;
}

static __inline int secondStandsOn(Wall *wall)
{
    if (byte_7DE455 == 10 && g_numPlayers > 1)
        return wall == g_players[1].prop->unk21C;
    return 0;
}

/* once somebody stands on one of its pieces it breaks, and what has the same name falls */
void sub_212220(Prop *prop)
{
    if (dword_7B0C7C && dword_7B0C7C->prop) {
        Prop *other = sub_15BA10('JBTH');
        Prop *group[9];
        int i, count;

        for (i = 0; i < prop->numUnk1F0; i++) {
            int second = secondStandsOn(prop->unk1F0[i]);

            if (prop->unk1F0[i] == g_players[0].prop->unk21C || second || (other && prop->unk1F0[i] == other->unk21C)) {
                prop->state = 1;
                break;
            }
        }
        if (prop->state) {
            count = propGroupList(prop->name, group, 9);
            if (prop->modelNum == 557) {
                prop->timer -= (1.0f / dword_4E8CEC) * dword_4E7944;
                if (prop->timer > 0.0f)
                    return;
                prop->timer = 0.05f;
            }
            for (i = 0; count > 0; i++) {
                count--;
                if (!group[i]->body) {
                    group[i]->body = sub_16C170(group[i], 2);
                    if (group[i]->body) {
                        if (group[i]->modelNum == 542)
                            sub_172760(group[i]->body, group[i], 9, 26, 0);
                        else
                            sub_172760(group[i]->body, group[i], 9, -1, 0);
                        sub_16B790(group[i]->body, 8, 1);
                        sub_167880(group[i]->body);
                    }
                    sub_AE240(group[i], 5.0f, 8);
                    if (prop->modelNum == 557) {
                        if (count > 0)
                            return;
                        break;
                    }
                } else {
                    sub_167880(group[i]->body);
                }
            }
            propFree(prop);
        }
    }
}

void sub_212440(void)
{
    Prop *prop = propFindByName('JBPK');
    sub_A5CE0(prop, 3, sub_212220);
    prop->state = 0;
    prop->timer = 0;
}

void sub_212480(void)
{
    dword_75C0C0 = 1;
}

/* steam round the player while dword_75C0C0 is set */
void sub_212490(void)
{
    if (dword_75C0C0 && dword_4E7944) {
        dword_75C0BC += dword_4E794C * (1.0f / dword_4E8CEC);
        if (syncRand() % 5 == 0) {
            Vec3 dir, pos, away;
            float part;

            dir.x = 0.0f;
            dir.y = 1.0f;
            dir.z = 0.0f;
            part = dword_75C0BC * (1.0f / 6.5f);
            part = 1.0f - MIN(part, 1.0f);
            pos.x = dword_7B0C7C->unk0A8;
            pos.y = dword_7B0C7C->unk0AC;
            pos.z = dword_7B0C7C->unk0B0;
            away.x = (randomFloat() - 0.5f) * 2.0f;
            away.y = (randomFloat() - 0.5f) * 2.0f;
            away.z = (randomFloat() - 0.5f) * 2.0f;
            normalize(&away);
            away.y *= 0.1f;
            addScaled(&pos, part * 18.0f, &away);
            sub_EFBD0(18, -1, &pos, &dir, 0, 0, 0, 1);
        }
    }
}

/* mesh of the first part of a model */
static __inline RoomMesh *firstMesh(ObjInst *obj)
{
    return (RoomMesh *)obj->model - obj->model->numParts;
}

/* a lift that goes from one end to the other and slows down near it; three wheels turn with it */
void sub_2130D0(Prop *prop)
{
    LiftData *lift = prop->data;
    float step = (1.0f / dword_4E8CEC) * dword_4E794C;
    int slow = prop->name == 'ZLFT';
    float most, gain, near, angle, back;
    float m[16];
    PartPoint *point;

    most = slow ? 1.5f : 6.0f;
    gain = slow ? 0.05f : 0.1f;
    switch (lift->unk08) {
    case 0:
        if (lift->unk38)
            lift->unk08 = 2;
        lift->unk14 = 0.0f;
        prop->flags &= ~0x4000000;
        break;
    case 3:
        if (lift->unk38)
            lift->unk08 = 1;
    case 4:
        lift->unk14 = 0.0f;
        prop->flags &= ~0x4000000;
        break;
    case 1:
        near = (lift->height * 0.125f);
        if (lift->unk0C > near * 7.0f && lift->unk14 > 0.0f) {
            lift->unk14 = ((lift->height - lift->unk0C) * most) / near;
            if (lift->unk14 < 0.001f)
                lift->unk14 = 0.0f;
        } else if (lift->unk14 < most) {
            lift->unk14 += gain;
        }
        lift->unk10 = lift->unk0C;
        lift->unk0C += step * lift->unk14;
        prop->pos.y = lift->to.y + lift->unk0C;
        if (lift->unk0C > lift->height) {
            lift->unk0C = 0.0f;
            lift->unk14 = 0.0f;
            if (lift->unk08 == 1) {
                if (lift->unk34) {
                    lift->unk08 = 2;
                } else {
                    lift->unk08 = 0;
                    lift->unk38 = 0;
                }
            }
        }
        break;
    case 2:
        near = lift->height * 0.125f;
        if (lift->unk0C < 0.0f - (near * 7.0f) && lift->unk14 > 0.0f) {
            lift->unk14 = ((lift->unk0C + lift->height) * most) / near;
            if (lift->unk14 < 0.001f)
                lift->unk14 = 0.0f;
        } else if (lift->unk14 < most) {
            lift->unk14 += gain;
        }
        lift->unk10 = lift->unk0C;
        lift->unk0C -= step * lift->unk14;
        prop->pos.y = lift->from.y + lift->unk0C;
        if (lift->unk0C < 0.0f - lift->height) {
            lift->unk0C = 0.0f;
            lift->unk14 = 0.0f;
            if (lift->unk08 == 2) {
                if (lift->unk34) {
                    lift->unk08 = 1;
                } else {
                    lift->unk08 = 3;
                    lift->unk38 = 0;
                }
            }
        }
        break;
    }
    prop->flags018 |= 2;
    sub_153240(prop->obj->mtx);
    angle = (prop->pos.y - lift->to.y) * 10.0f;
    point = &firstMesh(prop->obj)->points[0];
    sub_153550(prop->obj->mtx + 2 * 16, point->pos.x, point->pos.y, point->pos.z);
    sub_153490(m, angle);
    sub_153650(prop->obj->mtx + 2 * 16, m);
    sub_153550(m, 0.0f - point->pos.x, 0.0f - point->pos.y, 0.0f - point->pos.z);
    sub_153650(prop->obj->mtx + 2 * 16, m);
    point = &firstMesh(prop->obj)->points[1];
    sub_153550(prop->obj->mtx + 3 * 16, point->pos.x, point->pos.y, point->pos.z);
    back = -angle;
    sub_1533E0(m, back);
    sub_153650(prop->obj->mtx + 3 * 16, m);
    sub_153550(m, 0.0f - point->pos.x, 0.0f - point->pos.y, 0.0f - point->pos.z);
    sub_153650(prop->obj->mtx + 3 * 16, m);
    point = &firstMesh(prop->obj)->points[2];
    sub_153550(prop->obj->mtx + 4 * 16, point->pos.x, point->pos.y, point->pos.z);
    sub_153490(m, back);
    sub_153650(prop->obj->mtx + 4 * 16, m);
    sub_153550(m, 0.0f - point->pos.x, 0.0f - point->pos.y, 0.0f - point->pos.z);
    sub_153650(prop->obj->mtx + 4 * 16, m);
    sub_468A0(&prop->sound22C, &prop->pos, 1495, lift->unk14 / most - 0.05f, 25.0f, 1.0f, 0);
}

/* show the eleven characters only during their animations */
void sub_213580(void)
{
    Prop *crowd[11];
    Prop *screen, *who;
    int i;

    crowd[0] = propFindByName('CZ01');
    crowd[1] = propFindByName('CZ02');
    crowd[2] = propFindByName('CZ03');
    crowd[3] = propFindByName('CZ04');
    crowd[4] = propFindByName('CZ05');
    crowd[5] = propFindByName('CZ06');
    crowd[6] = propFindByName('CZ07');
    crowd[7] = propFindByName('CZ08');
    crowd[8] = propFindByName('CZ09');
    crowd[9] = propFindByName('CZ10');
    crowd[10] = propFindByName('CZ11');
    for (i = 0; i < 11; i++) {
        if (crowd[i]) {
            int anim = modelGetAnimSlot(crowd[i])->anim;

            if (anim == 554)
                crowd[i]->flags &= ~1;
            else if (anim == 552 || anim == 553)
                crowd[i]->flags |= 1;
        }
    }
    screen = propFindByName('Lcp2');
    who = sub_15BA10('JBTH');
    if (who) {
        AnimSlot *slot = modelGetAnimSlot(who);

        if (slot->anim == 549)
            sub_3734E0(screen);
        if (slot->anim == 551)
            sub_373500();
    }
}

/* one of three lines, not the last one again */
static __forceinline int nextLine(void)
{
    int n = (unsigned int)(randomFloat() * 2.0f + 0.5f);

    if (n == dword_75C0D8)
        n = (n + 1) % 3;
    dword_75C0D8 = n;
    return n;
}

void sub_2136D0(Prop *prop, BodyPush *push)
{
    if (push->prop->player) {
        sub_168500(prop, push);
        sub_2274C0(9, 0);
    }
}

void sub_213710(Damage *hit)
{
    sub_172170(hit);
    sub_2274C0(9, 0);
}

/* handler of the prisoners: they complain when a character that is not a player shoots at them; the shots of a player give no line */
int sub_213730(Prop *prop, int msg, Damage *hit)
{
    int result = 0, sound = 0, flag;

    switch (msg) {
    case 1: {
        Chr *chr = prop->chr;
        Prop *weapon = hit->weapon;

        if (weapon && weapon->kind == 8) {
            Chr *who = weapon->chr;

            if (!sub_45540(chr->unkE8C)) {
                if (who->index >= g_numPlayers) {
                    if (sub_17510(who, 0x40000000)) {
                        int n = nextLine();

                        flag = dword_506E10[n].flag;
                        sound = dword_506E10[n].sound;
                    } else if (chr->def->team == 'PCZ1') {
                        int n = nextLine();

                        flag = dword_506E28[n].flag;
                        sound = dword_506E28[n].sound;
                    }
                    if (sound) {
                        if (flag)
                            sub_164C40(chr, sound, 0x4000, 0);
                        else
                            sub_164C40(chr, sound, 0, 0);
                    }
                }
                result = -2;
            }
        }
        break;
    }
    case 6:
        prop->unk268 = messageAlloc();
        sub_12C830(prop->unk268, prop);
        dword_7B0C7C->target = prop;
        result = -2;
        break;
    case 3:
    case 5:
        dword_7B0C7C->target = 0;
        result = -2;
        break;
    }
    return result;
}

/* ten characters attack one: he loses health with each of their blows, and the objective ends when all are gone */
void sub_213900(void)
{
    int gone = 0;
    float amount = 0.0f;
    Prop *victim = propFindByName('JBTH');
    Prop *first = 0;
    int i;

    for (i = 0; i < 10; i++) {
        switch (dword_506E40[i].state) {
        case 0: {
            Prop *prop = sub_15BA10(dword_506E40[i].name);

            if (prop) {
                dword_506E40[i].id = prop->id;
                dword_506E40[i].state = 1;
                if (!first)
                    first = prop;
            }
            break;
        }
        case 1: {
            Prop *prop = propFromId(&dword_506E40[i].id);

            if (!prop || prop->health <= 0.0f || prop->chr->flags24 & 8) {
                dword_506E40[i].state = 2;
                gone++;
            } else {
                if (!first)
                    first = prop;
                if ((modelIsPlaying(prop, 278) || modelIsPlaying(prop, 279) || modelIsPlaying(prop, 281) || modelIsPlaying(prop, 280))
                    && prop->chr->target == victim && modelGetAnimProgress(prop) > 0.9f)
                    amount += 0.8f;
            }
            break;
        }
        case 2:
            gone++;
            break;
        }
    }
    if (gone == 10) {
        sub_2274C0(1, 3.0f);
        dword_7B0C7C->target = 0;
        return;
    }
    if (victim) {
        Damage hit;

        sub_B91F0(&hit);
        hit.target = victim;
        hit.attacker = hit.weapon = first ? first : victim;
        if (dword_7B0C7C && dword_7B0C7C->unkF54 != 7 && dword_7B0C7C->unkF54 != 6) {
            hit.amount = 8.0f;
            sub_BB6C0(&hit);
        } else if (amount > 0.0f) {
            switch (byte_7DE457) {
            case 0:
                amount *= 0.5f;
                break;
            case 2:
                amount *= 1.5f;
                break;
            }
            hit.amount = amount;
            sub_BB6C0(&hit);
        }
        if (victim->health <= 0.0f)
            sub_2276E0(1, 0);
    }
}

void sub_213B40(float a, int b) { sub_282FF0((Prop *)b, 1, a); }

void sub_213B60(float a, int b) { sub_282FF0((Prop *)b, 2, a); }

void sub_213B80(float a, int b) { sub_282FF0((Prop *)b, 8, a); }

void sub_213BA0(float a, int b) { sub_282FF0((Prop *)b, 3, a); }

void sub_213BC0(float a, int b) { sub_282FF0((Prop *)b, 4, a); }

void sub_213BE0(float a, int b) { sub_282FF0((Prop *)b, 6, a); }

void sub_213C20(float a, int b) { sub_282FF0((Prop *)b, 0, a); }

static __inline void playCue(int sound, float unk14, float volume)
{
    SoundRequest request;

    sub_45390(&request);
    request.id = sound;
    request.unk14 = unk14;
    request.volume = volume;
    sub_45820(&request);
}

void sub_213C00(float a, int b)
{
    sub_282FF0((Prop *)b, 7, a);
}

/* the sounds of the place and of the machine */
void sub_213C40(void)
{
    if (dword_4E7944) {
        float level = -0.1f;
        float speed;
        int i;

        if (igcsGetCurrent() == -1) {
            for (i = 0; i < g_numPlayers; i++) {
                Player *player = &g_players[i];

                if (player->controller > -1) {
                    float here = sub_210470(player);

                    if (here > level)
                        level = here;
                }
            }
        }
        approachValue(&dword_75C0B0->level, level, dword_4E794C * (1.0f / dword_4E8CEC) * 1.5f);
        sub_468A0(&dword_75C0B0->sound, 0, 6, dword_75C0B0->level, 50.0f, 1.0f, 0);
        if (dword_75C0B0->rider) {
            Chr *chr = dword_75C0B0->rider->chr;
            float now = -0.1f;      /* what it moved in this tick */

            if (dword_75C0B0->ticks > 3) {
                int node = sub_9A4C0(chr->node);
                SoundCue *cue = &dword_506B78[dword_75C0B0->numCues];

                if (node != 1077 && node != 1412) {
                    Vec3 d;

                    d.x = dword_75C0B0->rider->pos.x - dword_75C0B0->prevPos.x;
                    d.y = dword_75C0B0->rider->pos.y - dword_75C0B0->prevPos.y;
                    d.z = dword_75C0B0->rider->pos.z - dword_75C0B0->prevPos.z;
                    d.x *= 1.0f / dword_4E794C;
                    d.y *= 1.0f / dword_4E794C;
                    d.z *= 1.0f / dword_4E794C;
                    now = (float)sqrt(d.x * d.x + d.y * d.y + d.z * d.z) * (1.0f / 0.56f);
                } else {
                    now = 0.45f;
                }
                if (node == cue->node) {
                    playCue(cue->sound, cue->volume, cue->volume);
                    dword_75C0B0->numCues++;
                }
            }
            dword_75C0B0->ticks++;
            dword_75C0B0->prevPos.x = dword_75C0B0->rider->pos.x;
            dword_75C0B0->prevPos.y = dword_75C0B0->rider->pos.y;
            dword_75C0B0->prevPos.z = dword_75C0B0->rider->pos.z;
            speed = MAX(-0.1f, MIN(1.0f, now));
        } else {
            speed = -0.1f;
        }
        approachValue(&dword_75C0B0->speed, speed, dword_4E794C * (1.0f / dword_4E8CEC) * 2.5f);
        sub_468A0(&dword_75C0B0->sound2, 0, 1390, dword_75C0B0->speed * 1.5f, 50.0f, dword_75C0B0->speed * 0.5f + 0.75f, 1);
    }
}

/* a hit on something light: it falls off, and one kind hangs by a corner first */
void sub_214600(Damage *hit)
{
    Prop *prop = hit->target;

    if (prop) {
        if (!prop->body) {
            sub_167F90(prop);
            prop->body = sub_16C170(prop, 1);
            if (prop->body)
                sub_172760(prop->body, prop, 1, -1, 0xC00);
            soundPlayAt(1372, &prop->pos);
            if (prop->body && syncRand() % 10 > 8 && (prop->modelNum == 489 || prop->modelNum == 491)) {
                hangProp(prop);
                sub_167880(prop->body);
            }
            sub_A5CE0(prop, 3, 0);
            sub_A5CE0(prop, 8, 0);
            prop->obj->shownParts = 0;
            if (!prop->body)
                return;
        }
        sub_1711D0(hit, 0);
    }
}

/* the machine carries the player until its animation ends */
void sub_214DA0(Prop *prop)
{
    if (prop->state) {
        AnimSlot *slot = prop->obj->slot;
        float dt = dword_4E794C * (1.0f / dword_4E8CEC);
        Prop *seat;

        sub_211F50(prop, 1);
        if (slot->unk34 < 0.8f) {
            float rest = 1.0f - slot->unk34;
            float step = (slot->unk34 + 0.1f) * dt;

            if (step > rest)
                step = rest;
            slot->unk34 += step;
        }
        if (sub_59DD0(prop->obj)) {
            sub_212060();
            return;
        }
        seat = propFindByName('MCHT');
        if (seat) {
            float m[16];
            Vec3 v;

            sub_1531D0(m, prop->obj->mtx);
            v.x = prop->unk134[0];
            v.y = prop->unk134[1];
            v.z = prop->unk134[2];
            matRotateVec(m, &v);
            seat->pos.x = m[12] + v.x;
            seat->pos.y = m[13] + v.y;
            seat->pos.z = m[14] + v.z;
            seat->flags018 |= 0x80;
            seat->heading = prop->unk0D4.y + 90.0f;
        }
    }
}

/* the player gets on the machine */
static void sub_214F10(Prop *prop)
{
    Prop *seat = propFindByName('MCHT');
    Player *player;

    dword_75C0AC = 0;
    sub_5F460(prop, 560, 0.0f, 0.0f);
    sub_A5CE0(prop, 3, sub_214DA0);
    sub_211F50(prop, 0);
    propSetName('MINC', prop);
    if (seat)
        seat->flags |= 0x61;
    prop->unk134[0] = -1.6f;
    prop->unk134[1] = 0.45f;
    prop->unk134[2] = 0.0f;
    player = dword_7B0C7C ? dword_7B0C7C : g_players;
    playerSetState(player, 0x4000);
    sub_5F460(player->prop, 37, 0.33f, 1.0f);
    player->prop->chr->unkC04 = prop;
    prop->state = 1;
    dword_75C0B0->rider = player->prop;
}

static __inline void readPoint(float *out, void *in, float *origin, int packed, int index)
{
    if (packed) {
        short *v = (short *)((char *)in + index * 8);
        out[0] = v[0] * (1.0f / 1024) + origin[0];
        out[1] = v[1] * (1.0f / 1024) + origin[1];
        out[2] = v[2] * (1.0f / 1024) + origin[2];
    } else {
        float (*v)[4] = in;
        out[0] = v[index][0];
        out[1] = v[index][1];
        out[2] = v[index][2];
    }
}

static __inline int countSurfaces(ModelSurface *s)
{
    int n = 0;

    while (s && s->last >= 0) {
        n++;
        s++;
    }
    return n;
}

#define DISTANCE_SQ(a, b) (((a).x - (b).x) * ((a).x - (b).x) + ((a).y - (b).y) * ((a).y - (b).y) + ((a).z - (b).z) * ((a).z - (b).z))

/* where a point of the model near pos is, picked at random; 1 when there is one within 20 */
int sub_212A70(Prop *prop, Vec3 *pos, Vec3 *out)
{
    ObjModel *model = prop->obj->model;
    RoomMesh *meshes = (RoomMesh *)model - model->numParts;
    float best = FLT_MAX;
    int i, j, k;

    for (i = 0; i < model->numParts; i++) {
        RoomMesh *mesh = &meshes[i];
        ModelSurface *s = mesh->unk60[0];
        int n = countSurfaces(s);

        for (j = 0; j < n; j++, s++) {
            if (s->count == 0)
                continue;
            for (k = 0; k < s->count; k++) {
                Vec3 p;

                readPoint(&p.x, model->flags & 0x10 ? (char *)mesh->unk00[0][1] + s->first * 8 : (char *)mesh->unk00[0][1] + s->first * 16,
                          &model->origin.x, model->flags & 0x10, k);
                if (best > DISTANCE_SQ(p, *pos) && syncRand() % 30 == 0) {
                    best = DISTANCE_SQ(p, *pos);
                    out->x = p.x;
                    out->y = p.y;
                    out->z = p.z;
                }
            }
        }
    }
    return best < 20.0f * 20.0f;
}

#define PUT_FLOAT(v) { *g_vtxOut = (v); g_vtxOut++; }
#define PUT_INT(v)   { *(int *)g_vtxOut = (v); g_vtxOut++; }

/* a glow that flickers at the end of the last part */
void sub_2126D0(Prop *prop)
{
    int alpha = (int)((randomFloat() * 0.9f + 0.1f) * 127.0f);
    unsigned int colour = (alpha << 24) | 0x7F6450;
    float *end = prop->obj->mtx + (prop->obj->model->numMatrices - 1) * 16;
    Vec3 tip, pos;

    tip.x = 0.2f;
    tip.y = 0.0f;
    tip.z = 0.0f;
    matTransformPoint(end, &tip);
    pos.x = prop->pos.x + tip.x;
    pos.y = prop->pos.y + tip.y;
    pos.z = prop->pos.z + tip.z;
    sub_19650(2);
    sub_19D70(2);
    sub_1CD90(2, 146, 0, 4, texGetId(656));
    pos.x -= dword_7B0CC0->unk364.x * 0.5f;
    pos.y -= dword_7B0CC0->unk364.y * 0.5f;
    pos.z -= dword_7B0CC0->unk364.z * 0.5f;
    pos.x -= dword_7B0CC0->unk370.x * 0.5f;
    pos.y -= dword_7B0CC0->unk370.y * 0.5f;
    pos.z -= dword_7B0CC0->unk370.z * 0.5f;
    PUT_FLOAT(pos.x);
    PUT_FLOAT(pos.y);
    PUT_FLOAT(pos.z);
    PUT_INT(colour);
    PUT_FLOAT(0.0f);
    PUT_FLOAT(0.0f);
    pos.x += dword_7B0CC0->unk370.x;
    pos.y += dword_7B0CC0->unk370.y;
    pos.z += dword_7B0CC0->unk370.z;
    PUT_FLOAT(pos.x);
    PUT_FLOAT(pos.y);
    PUT_FLOAT(pos.z);
    PUT_INT(colour);
    PUT_FLOAT(1.0f);
    PUT_FLOAT(0.0f);
    pos.x -= dword_7B0CC0->unk370.x;
    pos.y -= dword_7B0CC0->unk370.y;
    pos.z -= dword_7B0CC0->unk370.z;
    pos.x += dword_7B0CC0->unk364.x;
    pos.y += dword_7B0CC0->unk364.y;
    pos.z += dword_7B0CC0->unk364.z;
    PUT_FLOAT(pos.x);
    PUT_FLOAT(pos.y);
    PUT_FLOAT(pos.z);
    PUT_INT(colour);
    PUT_FLOAT(0.0f);
    PUT_FLOAT(1.0f);
    pos.x += dword_7B0CC0->unk370.x;
    pos.y += dword_7B0CC0->unk370.y;
    pos.z += dword_7B0CC0->unk370.z;
    PUT_FLOAT(pos.x);
    PUT_FLOAT(pos.y);
    PUT_FLOAT(pos.z);
    PUT_INT(colour);
    PUT_FLOAT(1.0f);
    PUT_FLOAT(1.0f);
    sub_1D380();
}

/* a tongue that jumps between points of the room and hurts players near its end. */
void sub_212CB0(Prop *prop)
{
    Trail *trail = dword_78DAB0[prop->state];
    float m[16];
    float *end;
    Vec3 tip, point;
    Prop *room;
    int i;

    end = prop->obj->mtx + (prop->obj->model->numMatrices - 1) * 16;
    tip.x = 0.2f;
    tip.y = 0.0f;
    tip.z = 0.0f;
    matTransformPoint(end, &tip);
    sub_A14B0((Mtx *)m, prop, 1, 0);
    matTransformPoint(m, &tip);
    trail->time -= dword_4E7944 * (1.0f / dword_4E8CEC);
    if (trail->time <= 0.0f) {
        room = bgGetRoomObj(prop->roomNum);
        if (prop->roomNum > 17)
            room = bgGetRoomObj(16);
        if (room && sub_212A70(room, &tip, &point)) {
            trail->time = randomFloat() * 0.05f + 0.025f;
            trail->points[trail->next].x = point.x;
            trail->points[trail->next].y = point.y;
            trail->points[trail->next].z = point.z;
            trail->next++;
            if (trail->next >= 5) {
                trail->next = 0;
                trail->full = 1;
            }
        }
    }
    for (i = 0; i < (trail->full ? 5 : trail->next); i++) {
        sub_12B840(&tip, &trail->points[i], 3.0f * (1.0f / dword_4E8CEC));
        casingSetScale(0.2f);
    }
    for (i = 0; i < g_numPlayers; i++) {
        Player *player = &g_players[i];
        Vec3 mid, d;

        mid.x = (player->unk0B4.x + player->unk0A8) * 0.5f;
        mid.y = (player->unk0B4.y + player->unk0AC) * 0.5f;
        mid.z = (player->unk0B4.z + player->unk0B0) * 0.5f;
        d.z = tip.z - mid.z;
        d.y = tip.y - mid.y;
        d.x = tip.x - mid.x;
        if (d.x * d.x + d.y * d.y + d.z * d.z < 0.8f * 0.8f) {
            Vec3 dir;
            Damage hit;
            float lenSq;

            dir.x = (randomFloat() - 0.5f) * 2.0f;
            dir.y = (randomFloat() - 0.5f) * 2.0f;
            dir.z = (randomFloat() - 0.5f) * 2.0f;
            lenSq = dir.x * dir.x + dir.y * dir.y + dir.z * dir.z;
            if (lenSq > 0.0000001f) {
                float s = divSqrt(1.0f, lenSq);

                dir.x *= s;
                dir.y *= s;
                dir.z *= s;
            }
            sub_B91F0(&hit);
            hit.target = g_players[i].prop;
            hit.amount = 0.1f;
            hit.unk14 = 26;
            hit.type = 26;
            hit.position = &tip;
            hit.unk2C = &dir;
            hit.direction = &dir;
            sub_BB6C0(&hit);
        }
    }
    sub_468A0(&prop->sound22C, &tip, 1496, 1.0f, 10.0f, 1.0f, 0);
}

/* both ends of a way at one point */
static __forceinline void setEnds(Vec3 *to, Vec3 *from, Vec3 *pos)
{
    to->x = pos->x;
    from->x = pos->x;
    to->y = pos->y;
    from->y = pos->y;
    to->z = pos->z;
    from->z = pos->z;
}

/* a lift of 59.8 (LLFT) or 16.2 that starts at the top or at the bottom */
static __forceinline void liftInit(Prop *prop, int *setup)
{
    LiftData *data = (LiftData *)(prop->data = sub_A59F0((int)prop, (int)setup, sizeof(LiftData)));
    Vec3 *pos;

    memset(data, 0, sizeof(*data));
    prop->flags018 |= 2;
    data = prop->data;
    if (setup[0] == 'LLFT') {
        data->unk38 = 0;
        data->unk0C = 0.0f;
        data->unk14 = 0.0f;
        data->unk08 = 3;
        data->height = 59.8f;
        pos = sub_877C0(93, 0);
        setEnds(&data->to, &data->from, pos);
        data->from.y += data->height;
        data->unk34 = 0;
    } else {
        data->unk38 = 0;
        data->unk0C = 0.0f;
        data->unk14 = 0.0f;
        data->unk08 = 0;
        data->height = 16.2f;
        pos = sub_877C0(42, 0);
        setEnds(&data->to, &data->from, pos);
        data->to.y -= data->height;
        data->unk34 = 1;
    }
    sub_966E0(prop->obj, 1, 0);
    sub_A5CE0(prop, 4, sub_2130D0);
    prop->roomNum = 213;
    prop->flags = prop->flags & ~0x4000000 | 0x40000000;
}

/* set up the props of this level that need it */
void sub_214FF0(Prop *prop, int *setup)
{
    switch (prop->modelNum) {
    case 488:
        sub_211D10(prop, setup);
        break;
    case 15:
        prop->flags &= ~1;
        break;
    case 493:
    case 494:
    case 495:
        sub_9E720(prop, sub_214600);
        prop->flags |= 0x10;
        prop->obj->shownParts = syncRand() & 0x80;
        if (prop->modelNum == 493) {
            if (setup[0] == 'NOSG')
                prop->obj->shownParts |= 0x20;
            else
                prop->obj->shownParts |= 1 << syncRand() % 7;
        } else {
            if (setup[0] == 'NOSG')
                prop->obj->shownParts |= 4;
            else
                prop->obj->shownParts |= 1 << syncRand() % 5;
        }
        break;
    case 497:
    case 498:
        prop->flags |= 0x10;
        prop->health = prop->maxHealth = 4.0f;
        prop->flags09C |= 0x38;
        break;
    case 489:
    case 499:
    case 500: {
        int bits, low;

        /* the low byte of the state has one kind only (one case in the switch): the dropped number (0x215142) fits syncRand() % 1 + 1, as the two fields behind it have % 4 + 1; guess */
        syncRand();
        bits = ((syncRand() & 3) + 1) << 16;
        low = ((syncRand() & 3) + 1) << 8;
        bits = low | bits | 1;
        prop->timer = 0.0f;
        prop->state = bits;
        if ((setup[0] & 0xFF000000) == 0x56000000)
            prop->state |= 0x800000;
        sub_A5CE0(prop, 3, sub_210860);
        prop->flags |= 0x10;
        break;
    }
    case 550:
        prop->state = 0;
        sub_A5CE0(prop, 3, sub_212220);
        break;
    case 540:
        prop->state = 1;
        sub_A5CE0(prop, 7, sub_211A80);
        sub_A5CE0(prop, 3, sub_211AC0);
        break;
    case 539:
        if (absf(prop->heading + 90.0f) < 10.0f)
            prop->state = 2;
        else
            prop->state = 3;
        sub_A5CE0(prop, 7, sub_211A80);
        sub_A5CE0(prop, 3, sub_211AC0);
        break;
    case 504:
        liftInit(prop, setup);
        break;
    case 525:
    case 526:
        sub_9E720(prop, sub_BD190);
        if (prop->body)
            sub_168160(prop->body, 0x700);
        break;
    case 588:
        prop->flags |= 0x40000000;
        prop->roomNum = 213;
        break;
    case 558:
    case 567:
        if (byte_7DE455 != 10 || g_numPlayers <= 1)
            prop->flags |= 4;
        sub_A5CE0(prop, 0, sub_211150);
        break;
    case 561:
    case 562:
    case 565:
    case 566:
        prop->flags |= 0x10;
        prop->health = prop->maxHealth = 4.0f;
        prop->flags09C |= 0x38;
        break;
    case 563:
    case 564:
        prop->flags |= 0x10;
        prop->health = prop->maxHealth = 10.0f;
        prop->flags09C |= 0x30;
        break;
    case 583:
        prop->flags |= 0x10;
        break;
    case 576:
        sub_214F10(prop);
        break;
    case 577:
        prop->flags &= ~0x61;
        break;
    case 574: {
        Trail *trail = (Trail *)sub_A59F0((int)prop, (int)setup, sizeof(Trail));

        dword_78DAB0[dword_75C0D4] = trail;
        prop->state = dword_75C0D4;
        dword_75C0D4 = (dword_75C0D4 + 1) % 4;
        trail->next = 0;
        trail->time = 0.1f;
        trail->full = 0;
        sub_A5CE0(prop, 3, sub_212CB0);
        sub_A5CE0(prop, 10, sub_2126D0);
        break;
    }
    case 580: {
        float m[16];

        sub_167AB0(prop->body, m);
        m[0] = 0.0f;
        m[1] = 0.0f;
        m[2] = 0.0f;
        m[8] = 0.0f;
        m[9] = 0.0f;
        m[10] = 0.0f;
        sub_167B40(prop->body, m);
        sub_A5CE0(prop, 7, sub_2136D0);
        sub_9E720(prop, sub_213710);
        break;
    }
    case 578:
        prop->flags &= ~1;
        break;
    }
}

/* reached places switch the objectives 4 to 8 on; at the end they are failed */
void sub_213F50(void)
{
    Prop *prop;
    int i;

    dword_75C0BC = 0.0f;
    for (i = 0; i < g_numPlayers; i++) {
        if (g_players[i].prop->health > 0.0f) {
            int node = g_players[i].prop->chr->node;

            if (node == sub_9CC40(1012))
                sub_210270();
            if (node == sub_9CC40(1082) || node == sub_9CC40(1110))
                sub_2274C0(4, 0.0f);
            if (node == sub_9CC40(1084) || node == sub_9CC40(1112))
                sub_2274C0(5, 0.0f);
            if (node == sub_9CC40(1086) || node == sub_9CC40(1115))
                sub_2274C0(6, 0.0f);
            if (node == sub_9CC40(1087) || node == sub_9CC40(1116))
                sub_2274C0(7, 0.0f);
            if (node == sub_9CC40(1089) || node == sub_9CC40(1118))
                sub_2274C0(8, 0.0f);
            if (node == sub_9CC40(1096)) {
                sub_227710(4, 0.0f);
                sub_227710(5, 0.0f);
                sub_227710(6, 0.0f);
                sub_227710(7, 0.0f);
                sub_227710(8, 0.0f);
            }
        }
    }
    prop = sub_15BA10('JBTH');
    if (prop && !prop->handler[3])
        sub_A5CE0(prop, 3, sub_2106A0);
    prop = sub_15BA10('JANI');
    if (prop && !prop->handler[3])
        sub_A5CE0(prop, 3, sub_210770);
    prop = sub_15BA90('HGZ1', 2);
    if (dword_75C0C4 && prop) {
        if (!prop->handler[3])
            sub_A5CE0(prop, 3, sub_2102D0);
        sub_9E720(prop, sub_2103C0);
    }
    prop = sub_15BA90('HGZ2', 2);
    if (prop) {
        if (!prop->handler[3])
            sub_A5CE0(prop, 3, sub_2102D0);
        sub_9E720(prop, sub_2103C0);
    }
    if ((byte_7DE455 != 10 || g_numPlayers <= 1) && dword_7B0C7C && sub_227400(1) && !sub_2273C0(1))
        sub_213900();
    if (dword_7B0C7C && dword_7B0C7C->unkF54 == 18)
        sub_213580();
    sub_213C40();
}

/* start of the level: its paks, objectives and effects */
void sub_214220(void)
{
    Vec3 dir, pos;
    int i;

    memset(dword_75C0B0, 0, sizeof(LevelState210));
    dword_75C0B0->sound = -1;
    dword_75C0B0->sound2 = -1;
    dword_75C0B0->sound3 = -1;
    dword_75C0BC = 0.0f;
    dword_75C0C0 = 0;
    sub_616D0(0, dword_5069F8, 8);
    sub_616D0(1, dword_506AB8, 8);
    sub_61720(dword_5069F8, dword_506AB8);
    sub_36CEA0(2);
    sub_227850(0, 4816, 0, 0, 0);
    sub_227A50((int)debugNull);
    sub_227620(dword_78CED0);
    if (byte_7DE455 != 10 || g_numPlayers <= 1) {
        sub_227850(1, 4817, 0, 0, 0);
        sub_227620(dword_78CED0);
    }
    sub_227850(2, 4818, 0, 0, 0);
    sub_227620(dword_78CED0);
    sub_227850(3, 4819, 0, 0, 0);
    sub_227620(dword_78CED0);
    sub_227850(4, 0, 2, 2, 2);
    sub_227850(5, 0, 2, 2, 2);
    sub_227850(6, 0, 2, 2, 2);
    sub_227850(7, 0, 2, 2, 2);
    sub_227850(8, 0, 2, 2, 2);
    sub_227850(9, 0, 2, 2, 2);
    sub_227850(10, 0, 2, 2, 2);
    sub_227850(11, 0, 2, 2, 2);
    for (i = 0; i < 10; i++)
        dword_506E40[i].state = 0;
    dword_75C0C4 = 1;
    emitterHandleInit(&dword_78DA10);
    emitterDefInit(&dword_78DAC0, 0, 0, 1, 1.0f, 809, 0, 1.0f);
    sub_111680(0x70707FFF, 0x7F7F7FFF, 0, 0.6f, 0.0f, 0.0f, 0.5f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(0.001f, 0.75f, -4.0f, 0.0f);
    sub_1117F0(0.0f, 0.0f, 2.0f, 0.1f, 1.0f, 3.0f);
    sub_111960(20.0f);
    particleDefInit(&dword_78DA20, (int)&dword_78DAC0, 1, 0, 3.0f, 0.0f, 0.01f);
    sub_111510(5.0f, 0.0f, 100.0f, 0.0f);
    sub_1114F0(0.5f, 0.0f);
    emitterHandleInit(&dword_78DA0C);
    emitterDefInit(&dword_78D940, 0, 0, 1, 1.0f, 778, 0, 1.0f);
    sub_111680(0x7F4F5F7F, 0x7F4F5F7F, 0, 0.6f, 0.0f, 0.0f, 0.5f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(0.001f, 0.75f, -4.0f, 0.0f);
    sub_1117F0(0.0f, 0.0f, 1.0f, 0.1f, 1.0f, 1.0f);
    sub_111960(20.0f);
    particleDefInit(&dword_78D8A0, (int)&dword_78D940, 0, 0, 3.0f, 0.0f, 0.01f);
    sub_111510(15.0f, 0.0f, 7.0f, 0.0f);
    sub_1114F0(1.0f, 0.0f);
    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = 0.0f;
    dir.x = 0.0f;
    dir.y = 0.0f;
    dir.z = 0.0f;
    sub_111AE0(&dword_78DA10, &dword_78DA20, 0, &pos, &dir);
    emitterDisable(dword_78DA10);
    sub_111AE0(&dword_78DA0C, &dword_78D8A0, 0, &pos, &dir);
    emitterDisable(dword_78DA0C);
}

extern int dword_75C0D0;        /* counts the calls of sub_2147E0 */

/* a new life for a blob: the more there are, the likelier it only fades out */
static void sub_2111B0(Blob *blob)
{
    float life;

    blob->unk10 = randomFloat() > dword_75C0A8 * 0.0016666667f ? 1 : 0;
    if (blob->unk10)
        life = randomRange(0.75f, 1.25f) * 4.0f;
    else
        life = 4.0f;
    blob->time = life;
}

static __inline float squareSum(float x, float y)
{
    return x * x + y * y;
}

/* the blobs on the screen: they divide, push each other away and fade */
void sub_2147E0(void)
{
    int centre[2];                  /* of the picture */
    int width, height, i, k;

    centre[0] = dword_7E71C8->cx;
    centre[1] = dword_7E71C8->cy;
    dword_75C0D0++;
    sub_1ED60(1);
    sub_19D70(1);
    sub_19650(0);
    sub_1EFB0(dword_7E71C8->x0, dword_7E71C8->y0, dword_7E71C8->x1, dword_7E71C8->y1, 0x507F);
    sub_1ED50(texGetId(949));
    width = g_texTable->info[texGetId(949)].width << 4;
    height = g_texTable->info[texGetId(949)].height << 4;
    for (i = 0; i < dword_75C0A8; i++) {
        Blob *blob = &((Blob *)dword_75C0CC)[i];
        float size = 15.0f;

        blob->time -= (1.0f / dword_4E8CEC) * dword_4E7944;
        blob->pos.x *= 0.9999f;
        blob->pos.y *= 0.9999f;
        if (blob->time < 0.0f) {
            if (!blob->unk10) {
                *blob = ((Blob *)dword_75C0CC)[dword_75C0A8 - 1];
                dword_75C0A8--;
                i--;
                continue;
            }
            if (dword_75C0A8 < 299) {
                SoundRequest sound;
                float f = RANDOM();
                float volume = f * 0.6f + 0.7f;
                int handle;

                sub_45390(&sound);
                sound.id = 5666;
                sound.unk14 = volume;
                handle = sub_45820(&sound);
                if (handle >= 0) {
                    sub_46570(&dword_75C0B0->sound3, 1.0f, 0.1f, 0);
                    dword_75C0B0->sound3 = handle;
                }
                ((Blob *)dword_75C0CC)[dword_75C0A8].pos.x = RANDOM() + blob->pos.x;
                ((Blob *)dword_75C0CC)[dword_75C0A8].pos.y = RANDOM() + blob->pos.y;
                ((Blob *)dword_75C0CC)[dword_75C0A8].pos.z = RANDOM();
                blob->pos.z = RANDOM();
                sub_2111B0(&((Blob *)dword_75C0CC)[dword_75C0A8]);
                sub_2111B0(blob);
                dword_75C0A8++;
            }
        }
        for (k = i + 1; k < dword_75C0A8; k++) {
            if (k % 5 != dword_75C0D0 % 5) {
                Blob *other = &((Blob *)dword_75C0CC)[k];
                float way[2];
                float dist = squareSum(blob->pos.x - other->pos.x, blob->pos.y - other->pos.y);

                if (dist < 400.0f) {
                    if (dist < 0.001f) {
                        way[0] = RANDOM() * 0.001f;
                        way[1] = RANDOM() * 0.001f;
                    } else {
                        dist = MAX(1.0f, dist);
                        way[0] = (1.0f / dist) * (blob->pos.x - other->pos.x);
                        way[1] = (1.0f / dist) * (blob->pos.y - other->pos.y);
                    }
                    blob->pos.x += way[0] * 0.5f;
                    blob->pos.y += way[1] * 0.5f;
                    other->pos.x -= way[0] * 0.5f;
                    other->pos.y -= way[1] * 0.5f;
                }
            }
        }
        if (!blob->unk10)
            size = (blob->time * 0.25f) * 15.0f;
        sub_1C140(0.001f,
            (float)cos(blob->pos.z) * size + blob->pos.x + centre[0], (float)sin(blob->pos.z) * size + blob->pos.y + centre[1],
            (float)cos(blob->pos.z + 1.5707964f) * size + blob->pos.x + centre[0], (float)sin(blob->pos.z + 1.5707964f) * size + blob->pos.y + centre[1],
            (float)cos(blob->pos.z + 3.1415927f) * size + blob->pos.x + centre[0], (float)sin(blob->pos.z + 3.1415927f) * size + blob->pos.y + centre[1],
            (float)cos(blob->pos.z + 4.712389f) * size + blob->pos.x + centre[0], (float)sin(blob->pos.z + 4.712389f) * size + blob->pos.y + centre[1],
            0, 0, width, 0, 0, height, width, height, 0x3F7F7F3F, 0x3F7F7F3F, 0x3F7F7F3F, 0x3F7F7F3F);
    }
}
