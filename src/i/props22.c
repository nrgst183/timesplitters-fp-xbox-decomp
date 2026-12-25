/* prop scripts, 0x220760 - 0x226F40 */
#include <math.h>
#include "i.h"
#include "actors.h"
#include "level.h"
#include "sound.h"
#include "weapons.h"
#include "game.h"
#include "text.h"
#include "rooms.h"
#include "effects.h"
#include "random.h"
#include "../g/scripts.h"
#include "menu.h"
#include "loadList.h"
#include "system.h"
#include "net.h"
#include <stdio.h>
#include <string.h>
#include "maths.h"
#include "scenes.h"
#include "paths.h"
#include "animcalls.h"
#include "chrcalls.h"
#include "hits.h"
#include "gamecalls.h"
#include "worldcalls.h"


extern int dword_507DB8;
void sub_215790(int unused, int msg);
void sub_216810(void);
void sub_218AB0(void);
void sub_218C50(void);
void sub_218DB0(void);
void sub_218DC0(void);
void sub_220AF0(void);

extern int   dword_75C114;
extern float dword_50A69C;


/* two path nodes with a link between them */
typedef struct NodePair { int a, b; } NodePair;
extern NodePair dword_509720[11], dword_509778[5], unk_50ADC8[2], dword_50ADD8[3];

/* what swings after a shot */
typedef struct Swing {
    float amount;               /* 0x00 1 when it is hit, falls to 0 */
    float angle;                /* 0x04 */
} Swing;

/* the thing of sub_2218B0 that sounds and swings where it is shot */
typedef struct Chimes {
    int   sounds[8];            /* 0x00 */
    Swing swings[3];            /* 0x20 */
} Chimes;
static Chimes *dword_75C10C;
extern float dword_75C110;      /* a phase, 0 to 2 pi */

typedef struct FadeSound { float level; int sound; } FadeSound;
static FadeSound *dword_75C108;

typedef struct Reminder { int count; float time; } Reminder;     /* count: of the props of sub_2229A0 */
static Reminder *dword_75C118;
extern CsPak unk_50A640[1], unk_50A658[1];
#define ALIGN16(x) (((x) + 15) & ~15)
extern int   dword_50B6B0;
extern float dword_75C11C;

int  sub_35DE70();                                          /* empty in the original, was perhaps a mark at the place */

void sub_A9030(Prop *p, int b, int c, int d, int e, int f, int g, int h);

static __forceinline float floaterSpeed(Vec3 *v)
{
    float z = v->z, y = v->y, x = v->x;

    return ((float)sqrt(x * x + y * y + z * z));
}

static __inline float clampSpeed(float x, float lo, float hi)
{
    return MAX(lo, MIN(hi, x));
}

int sub_220760(Prop *prop)
{
    return sub_468A0(&prop->sound22C, &prop->pos, 5490, 2.0f, 65.0f, 1.0f, 0);
}

void sub_220790(void)
{
    sub_A5E40(1226);
    sub_45590(28);
    sub_45590(29);
    sub_45590(5490);
    sub_45590(423);
    sub_45590(422);
    sub_45590(486);
    sub_D8C30();
}

void sub_2207E0(void)
{
    g_pathNodes[sub_9CC40(1143)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1144)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1145)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1146)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1151)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1153)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1155)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1157)].flags |= 0x20000;
}

/* close some ways for characters */
void sub_220900(void)
{
    int i;

    for (i = 0; i < 11; i++) {
        PathLink *link = sub_9D740(&g_pathNodes[sub_9CC40(dword_509720[i].a)], &g_pathNodes[sub_9CC40(dword_509720[i].b)]);

        if (link)
            link->flags &= ~0x10000;
    }
}

void sub_220960(void)
{
    int i;

    for (i = 0; i < 5; i++) {
        PathLink *link = sub_9D740(&g_pathNodes[sub_9CC40(dword_509778[i].a)], &g_pathNodes[sub_9CC40(dword_509778[i].b)]);

        if (link)
            link->flags &= ~0x10000;
    }
}

/* the rooms some props touch */
void sub_2209C0(Prop *prop)
{
    switch (prop->modelNum) {
    case 1221:
        prop->flags |= 0x20000;
        prop->rooms[0] = 6;
        prop->rooms[1] = 15;
        prop->rooms[2] = 25;
        prop->rooms[3] = 13;
        prop->roomNum = 6;
        prop->numRooms = 4;
        break;
    case 1222:
        prop->flags |= 0x20000;
        prop->rooms[0] = 5;
        prop->rooms[1] = 20;
        prop->rooms[2] = 4;
        prop->rooms[3] = 21;
        prop->roomNum = 5;
        prop->numRooms = 4;
        break;
    case 1224:
        prop->flags |= 0x20000;
        prop->rooms[0] = 18;
        prop->rooms[1] = 16;
        prop->rooms[2] = 15;
        prop->roomNum = 18;
        prop->numRooms = 3;
        break;
    case 1225:
        prop->flags |= 0x20000;
        prop->rooms[0] = 21;
        prop->rooms[1] = 22;
        prop->rooms[2] = 23;
        prop->roomNum = 21;
        prop->numRooms = 3;
        break;
    case 1223:
        prop->flags |= 0x20000;
        prop->rooms[0] = 3;
        prop->rooms[1] = 12;
        prop->rooms[2] = 10;
        prop->rooms[3] = 2;
        prop->roomNum = 3;
        prop->numRooms = 4;
        break;
    case 1226:
        prop->roomNum = 213;
        prop->numRooms = 1;
        prop->flags |= 0x40000000;
        sub_A5CE0(prop, 3, sub_220760);
        break;
    }
}

static __inline int soundPlay(int id)
{
    SoundRequest sound;

    sub_45390(&sound);
    sound.id = id;
    return sub_45820(&sound);
}

#define SINE(x)   dword_7A38A0[(int)((x) * 325.94931f + 0.5f) & 0x7FF]
#define COSINE(x) dword_7A38A0[((int)((x) * 325.94931f + 0.5f) + 512) & 0x7FF]

/* something falls from the sky, once a second on average, where the player does not stand near */
void sub_220AF0(void)
{
    if (syncRand() % (unsigned int)(dword_4E8CEC * 1.0f) < (unsigned int)dword_4E7944) {
        Vec3 from, dir, pos, normal;
        float angle, distance;
        int room, hitRoom;

        from.x = 36.78f;
        from.y = 40.0f;
        from.z = -30.0f;
        angle = randomFloat() * 6.2831855f;
        distance = randomFloat() * 70.0f;
        from.x += COSINE(angle) * distance;
        from.z += SINE(angle) * distance;
        room = sub_C3C50(&from, 1.0f, 0.5f);
        dir.x = 0.0f;
        dir.y = -60.0f;
        dir.z = 0.0f;
        if (room > 0 && sub_88C60(room, &from, &dir, 0, &pos, &normal, (int)&hitRoom, 0x2010018, 0, 0) && normal.y > 0.1f) {
            float z = pos.z - dword_7B0CC0->unk27C.z;
            float y = pos.y - dword_7B0CC0->unk27C.y;
            float x = pos.x - dword_7B0CC0->unk27C.x;

            if ((x * x) + (y * y) + (z * z) > 400.0f) {
                dir.x = 0.0f;
                dir.y = 1.0f;
                dir.z = 0.0f;
                if (!sub_88C60(hitRoom, &pos, &dir, 1, 0, 0, 0, 0x2010018, 0, 0)) {
                    RayHit ray;
                    int type = 12;

                    rayHitGet(&ray);
                    pos.x += normal.x * 0.1f;
                    pos.y += normal.y * 0.1f;
                    pos.z += normal.z * 0.1f;
                    if (ray.material == 1)
                        type = 14;
                    sub_EFBD0(type, 0, &pos, &normal, 0, 0, 2.0f, 1);
                    sub_21BB0(5489, 30.0f, &pos);
                }
            }
        }
    }
}

void sub_220DC0(void)
{
    sub_220AF0();
}

void sub_220DD0(void)
{
    soundPlay(28);
    if (byte_7DE455 == 3)
        sub_220900();
    else if (dword_7DE494)
        sub_220960();
}

void sub_220E20(void)
{
    dword_75C108 = memAlloc(ALIGN16(sizeof(FadeSound)), 1);
    sub_45590(24);
}

void sub_220E40(void)
{
    memset(dword_75C108, 0, sizeof(*dword_75C108));
    dword_75C108->sound = -1;
}

/* is the node inside the building? */
static int sub_220E60(int node)
{
    int inside = 0;
    int n;

    switch (sub_9D4A0(pathGetNode(node))) {
    case 5:
        n = sub_9A4C0(node);
        if (n >= 1094 && n <= 1101)
            inside = 1;
        break;
    case 18:
        n = sub_9A4C0(node);
        if (n >= 1400 && n <= 1406)
            inside = 1;
        break;
    case 26:
        n = sub_9A4C0(node);
        if (n >= 1383 && n <= 1386)
            inside = 1;
        break;
    case 11:
        n = sub_9A4C0(node);
        if (n >= 1074 && n <= 1075)
            break;
        return 1;
    case 13:
    case 14:
    case 15:
    case 16:
    case 29:
        return 1;
    case 19:
        n = sub_9A4C0(node);
        if (n >= 1288 && n <= 1294)
            inside = 1;
        break;
    case 30:
        return sub_9A4C0(node) == 1126;
    }
    if (inside)
        return 1;
    return 0;
}

void sub_220F60(Prop *prop)
{
    switch (prop->modelNum) {
    case 0x105:
    case 0x106:
        prop->flags = prop->flags & ~0x8000 | 0x4000;
        break;
    }
}

/* the sound of outside, softer when all players are inside */
void sub_220F90(void)
{
    int i;
    int inside = 1;
    float step, level;

    for (i = 0; i < g_numPlayers && inside; i++) {
        if (g_players[i].controller > -1) {
            Prop *prop = g_players[i].prop;
            inside &= sub_220E60(prop->chr->node);
        }
    }
    if (inside) {
        step = 0.8f * (1.0f / dword_4E8CEC);
    } else {
        step = 0.8f * (1.0f / dword_4E8CEC);
        step = 0.0f - step;
    }
    dword_75C108->level += step;
    level = dword_75C108->level;
    dword_75C108->level = MAX(0.0f, MIN(0.75f, level));
    sub_468A0(&dword_75C108->sound, 0, 24, 1.0f - dword_75C108->level, 50.0f, 1.0f, 0);
}

void sub_2210A0(void)
{
    sub_220F90();
}

void sub_2210B0(void)
{
    dword_75C10C = memAlloc(ALIGN16(sizeof(Chimes)), 1);
}

/* the swinging gets less */
void sub_2210D0(Prop *prop)
{
    int done = 1;
    Swing *w;

    w = &dword_75C10C->swings[0];
    done &= approachValue(&w->amount, 0.0f, (0.25f * (1.0f / dword_4E8CEC)) * dword_4E794C);
    w = &dword_75C10C->swings[1];
    done &= approachValue(&w->amount, 0.0f, ((1.0f / 3.5f) * (1.0f / dword_4E8CEC)) * dword_4E794C);
    w = &dword_75C10C->swings[2];
    done &= approachValue(&w->amount, 0.0f, dword_4E794C * (1.0f / dword_4E8CEC));
    if (!done)
        prop->flags018 |= 0x40;
}

void sub_2211A0(void)
{
    memset(dword_75C10C, 0, sizeof(*dword_75C10C));
    memset(dword_75C10C->sounds, -1, sizeof(dword_75C10C->sounds));
}

void sub_2211D0(Prop *prop)
{
    float angle = dword_4E794C * prop->unk0D0 + prop->heading;
    prop->heading = angle - (float)floor(angle * (1.0f / 360.0f)) * 360.0f;
}

/* shot down, with one of four sounds */
void sub_221210(Damage *hit)
{
    Prop *prop = hit->target;

    prop->health -= hit->amount;
    if (prop->health <= 0.0f) {
        int id = (unsigned int)((syncRand() * (1.0f / 4294967296.0f)) * 3.0f + 0.5f) + 3533;

        soundPlayAt(id, &prop->pos);
        propFree(prop);
    }
}

static void sub_2212C0(int index, Vec3 *pos)
{
    SoundRequest sound;

    sub_46570(&dword_75C10C->sounds[index], 1.5f, 0.2f, 0);
    sub_45390(&sound);
    sound.flags |= 0xA0;
    sound.range = 40.0f;
    sound.volume = 1.5f;
    sound.hasPos = 1;
    sound.id = index + 1646;
    sound.pos.x = pos->x;
    sound.pos.y = pos->y;
    sound.pos.z = pos->z;
    dword_75C10C->sounds[index] = sub_45820(&sound);
}

/* start to swing round a point of the model, away from pos */
static void sub_221360(int point, Prop *prop, Swing *swing, Vec3 *pos)
{
    float m[16];
    Vec3 v;
    Vec3 *at = &((PartPoint *)PART_POINTS(prop->obj->model, point >> 16) + (point & 0xFFFF))->pos;

    float angle;

    v.x = at->x;
    v.y = at->y;
    v.z = at->z;
    sub_A14B0((Mtx *)m, prop, 1, 0);
    matTransformPoint(m, &v);
    sub_35DE70(pos, &v, 0x80000080);
    angle = (float)atan2(pos->z - v.z, pos->x - v.x);
    swing->angle = angle;
    swing->angle = angle - DEG(prop->heading);
    swing->amount = 1.0f;
}

/* a part was hit; 0 when it makes no sound */
static int sub_221410(Prop *prop, int part, Vec3 *pos)
{
    int index;

    switch (part) {
    case 1:
        index = 1;
        break;
    case 2:
        index = 0;
        break;
    case 4:
        index = 6;
        break;
    case 5:
        index = 5;
        break;
    case 6:
        index = 4;
        break;
    case 7:
        index = 2;
        sub_221360(0x70000, prop, &dword_75C10C->swings[0], pos);
        break;
    case 9:
        index = 3;
        sub_221360(0x90000, prop, &dword_75C10C->swings[1], pos);
        break;
    case 8:
    case 10:
        index = 7;
        sub_221360(0xA0000, prop, &dword_75C10C->swings[2], pos);
        break;
    default:
        return 0;
    }
    prop->flags018 |= 0x40;
    sub_2212C0(index, pos);
    return 1;
}

void sub_2214E0(Damage *hit)
{
    if (hit->unk38 && hit->position)
        sub_221410(hit->target, hit->unk38[1], hit->position);
}

static __inline RoomMesh *modelPart(ObjModel *model, int i)
{
    return (RoomMesh *)model + (i - model->numParts);
}


/* sound one of the parts at random */
void sub_221500(Prop *prop)
{
    float m[16];
    Vec3 mid, v, t;
    int part;

    do {
        RoomMesh *mesh;
        int count = prop->obj->model->numParts;

        part = syncRand() % (unsigned int)count;
        mesh = part >= 0 && part < count ? modelPart(prop->obj->model, part) : 0;
        mid.x = (mesh->box[1].x + mesh->box[0].x) * 0.5f;
        mid.y = (mesh->box[1].y + mesh->box[0].y) * 0.5f;
        mid.z = (mesh->box[1].z + mesh->box[0].z) * 0.5f;
        sub_A14B0((Mtx *)m, prop, 1, 0);
        matTransformPoint(m, &mid);
        v.x = (randomFloat() - 0.5f) * 2.0f;
        v.y = (randomFloat() - 0.5f) * 2.0f;
        v.z = (randomFloat() - 0.5f) * 2.0f;
        t.x = v.x * 0.1f;
        t.y = v.y * 0.1f;
        t.z = v.z * 0.1f;
        v.x = t.x + mid.x;
        v.y = t.y + mid.y;
        v.z = t.z + mid.z;
    } while (!sub_221410(prop, part, &v));
}

#define TURNS(x) (6.2831855f * (x))

/* turn a part round its point */
static void sub_2216A0(int part, int point, Prop *prop, float scale, Swing *swing, float turns)
{
    float m[16];
    float k = ((float)cos(TURNS((1.0f - swing->amount) * turns)) * swing->amount) * scale;
    float c = (float)cos(swing->angle);
    float x = (float)sin(swing->angle) * k, z = c * k;
    Vec3 *at = &((PartPoint *)PART_POINTS(prop->obj->model, point >> 16))[point & 0xFFFF].pos;

    sub_153550(m, at->x, at->y, at->z);
    sub_153650(prop->obj->mtx + part * 16, m);
    matFromEuler(m, x, 0.0f, z);
    sub_153650(prop->obj->mtx + part * 16, m);
    sub_153550(m, -at->x, -at->y, -at->z);
    sub_153650(prop->obj->mtx + part * 16, m);
}

void sub_2217B0(Prop *prop)
{
    dword_75C110 += dword_4E794C * (1.0f / dword_4E8CEC);
    if (dword_75C110 > 3.1415927f)
        dword_75C110 -= 6.2831855f;
    sub_153200(prop->obj->mtx, prop->obj->model->numMatrices);
    sub_2216A0(9, 0x90000, prop, 0.2f, &dword_75C10C->swings[1], 3.25f);
    sub_2216A0(7, 0x70000, prop, 0.2f, &dword_75C10C->swings[0], 3.25f);
    sub_2216A0(10, 0xA0000, prop, 0.1f, &dword_75C10C->swings[2], 1.0f);
    sub_2216A0(8, 0x80000, prop, 0.1f, &dword_75C10C->swings[2], 1.0f);
    prop->flags |= 0x200000;
}

void sub_2218B0(Prop *prop, int *setup)
{
    switch (prop->modelNum) {
    case 173:
        prop->flags |= 0x40020000;
        prop->rooms[0] = 2;
        prop->rooms[1] = 3;
        prop->roomNum = 2;
        prop->numRooms = 2;
        break;
    case 175:
        prop->roomNum = 213;
        prop->numRooms = 1;
        prop->rooms[0] = 213;
        prop->flags |= 0x40020000;
        break;
    case 176:
        prop->flags |= 0x10;
        prop->flags09C |= 0x4000;
        sub_9E720(prop, sub_221210);
        prop->health = prop->maxHealth = 0.1f;
        break;
    case 177:
        if (setup[0] == 'NOHT')
            prop->flags &= ~0x60;
        break;
    case 183:
        sub_9E720(prop, sub_2214E0);
        sub_A5CE0(prop, 0, sub_221500);
        sub_A5CE0(prop, 2, sub_2217B0);
        sub_A5CE0(prop, 3, sub_2210D0);
        prop->flags |= 0x14;
        break;
    case 174:
    case 912:
        prop->roomNum = 213;
        prop->numRooms = 1;
        prop->rooms[0] = 213;
        prop->flags |= 0x40020000;
        prop->unk0D0 = 1.0f;
        sub_A5CE0(prop, 3, sub_2211D0);
        break;
    }
}

void sub_221A10(int unused, int msg)
{
    Prop *prop;
    switch (msg) {
    case 1:
        return;
    case 2:
        prop = sub_163730('PTCZ');
        if (prop)
            dword_50A69C = prop->health;
        return;
    }
}

/* guns that change hands during two animations */
void sub_221A40(void)
{
    Prop *who = sub_163730('RBS1');

    if (who) {
        if (sub_61570(who, 1) && modelGetAnimSlot(who)->anim == 2711) {
            Chr *chr = who->chr;

            sub_1BA130(chr, 27);
            sub_1BFC00(chr, 25);
        }
        if (sub_61570(who, 0x2000) && modelGetAnimSlot(who)->anim == 2711) {
            Chr *other = sub_163730('PTCZ')->chr;
            Chr *chr = who->chr;

            other->unk094 = 25;
            other->unk54C[0] = 0;
            sub_1BA220(other, 18, 1000);
            sub_1BA130(chr, 25);
            sub_1BFC00(chr, 27);
        }
    }
    who = sub_163730('PTCZ');
    if (who && sub_61570(who, 1) && modelGetAnimSlot(who)->anim == 2707) {
        Chr *chr = who->chr;

        if (chr->unk094 != 25) {
            chr->unk094 = 25;
            chr->unk54C[0] = 0;
            sub_1BA220(chr, 18, 1000);
        }
    }
}

/* handler of the character that has to live */
int sub_221B60(Prop *prop, int msg, Damage *hit)
{
    int result = 0;

    switch (msg) {
    case 1:
        if (hit->weapon == prop)
            result = -1;
        break;
    case 6:
        sub_9E720(prop, sub_BC3C0);
        prop->unk268 = messageAlloc();
        sub_12C830(prop->unk268, prop);
        dword_7B0C7C->target = prop;
        result = -2;
        if (sub_25EE60(0))
            prop->health = dword_50A69C;
        break;
    case 3:
    case 5:
        dword_7B0C7C->target = 0;
        result = -2;
        break;
    }
    return result;
}

void sub_221C20(int a)
{
    dword_75C114 = sub_9CC40(a);
}

int sub_221C40(void)
{
    return dword_75C114;
}

void sub_221C50(void)
{
    sub_218AB0();
    sub_A5E40(1343);
    sub_A5E40(229);
}

void sub_221C70(void)
{
    sub_218DC0();
    sub_219CA0();
    sub_216810();
    sub_221A40();
    sub_218C50();
}

void sub_221C90(void)
{
    sub_616D0(0, unk_50A640, 1);
    sub_616D0(1, unk_50A658, 1);
    sub_61720(unk_50A640, unk_50A658);
    dword_507DB8 = -1;
    sub_218EB0();
    sub_218DB0();
    sub_227850(2, 0, 2, 2, 2);
    sub_227A50((int)sub_215790);
    g_pathNodes[sub_9CC40(1244)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1513)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1514)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1517)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1519)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1521)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1587)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1585)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1590)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1594)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1596)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1598)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1608)].flags |= 0x20000;
    dword_75C114 = sub_9CC40(1408);
}

/* open ways for characters */
void sub_221EC0(void)
{
    int i;

    for (i = 0; i < 2; i++) {
        PathLink *link = sub_9D780(&g_pathNodes[sub_9CC40(unk_50ADC8[i].a)], &g_pathNodes[sub_9CC40(unk_50ADC8[i].b)]);

        if (link)
            link->flags |= 0x10000;
    }
}

void sub_221F20(void)
{
    int i;

    for (i = 0; i < 3; i++) {
        PathLink *link = sub_9D780(&g_pathNodes[sub_9CC40(dword_50ADD8[i].a)], &g_pathNodes[sub_9CC40(dword_50ADD8[i].b)]);

        if (link)
            link->flags |= 0x10000;
    }
}

void sub_221F80(void)
{
    int i;

    propFindByName('DOR1')->obj->shownParts |= 2;
    for (i = 0; i < 2; i++) {
        PathLink *link = sub_9D740(&g_pathNodes[sub_9CC40(unk_50ADC8[i].a)], &g_pathNodes[sub_9CC40(unk_50ADC8[i].b)]);

        if (link)
            link->flags &= ~0x10000;
    }
}

void sub_221FF0(void)
{
    int i;

    for (i = 0; i < 3; i++) {
        PathLink *link = sub_9D740(&g_pathNodes[sub_9CC40(dword_50ADD8[i].a)], &g_pathNodes[sub_9CC40(dword_50ADD8[i].b)]);

        if (link)
            link->flags &= ~0x10000;
    }
}

/* the last door blows up */
static void sub_222050(Prop *prop)
{
    Vec3 dir;

    dir.x = 0.0f;
    dir.y = -1.0f;
    dir.z = 0.0f;
    sub_EFBD0(33, 23, &prop->pos, &dir, 0, prop, 0, 1);
    sub_A5CE0(prop, 3, 0);
    sub_A5CE0(prop, 2, 0);
    sub_A5CE0(prop, 10, 0);
    sub_9E720(prop, 0);
    sub_46A00(1264, 0.1f, 1.0f, 0.95f);
    propFree(prop);
}

void sub_2220E0(Prop *prop, Vec3 *pos)
{
    sub_A5720(pos, prop, 0, 0);
}

void sub_222100(Prop **p)
{
    if (p[0])
        p[0]->health -= ((float *)p)[8];
}

void sub_222120(void)
{
    if (byte_7DE455 == 3) {
        sub_221F80();
        sub_221FF0();
    }
}

/* an objective of this level: 15 is done, 0 and 1 are failures */
void sub_222140(int *objective, int event)
{
    switch (objective[0]) {
    case 0:
        if (event == 15) {
            Prop *door = propFindByName('DOR1');

            if (door)
                propFree(door);
            sub_221EC0();
            sub_21780(1671);
        }
        break;
    case 1:
        if (event == 15) {
            Prop *door = propFindByName('DOR2');

            if (door)
                propFree(door);
        } else if ((event == 0 || event == 1) && !(FIELD(unsigned short, objective, 8) & 0x8000)) {
            int i;

            for (i = 0; i < g_numPlayers; i++) {
                if (g_players[i].controller > -1)
                    sub_12D350(g_players[i].controller, 3, sub_3D7B0(4568), 0.0f);
            }
        }
        break;
    case 2:
        if (event == 15) {
            Prop *door = propFindByName('DOR3');

            if (door)
                propFree(door);
        }
        break;
    case 3:
        if (event == 15) {
            Prop *target = sub_227980(3, 195, 0);
            Prop *door = propFindByName('DOR5');

            if (door)
                propFree(door);
            door = propFindByName('DOR4');
            if (door)
                propFree(door);
            if (target) {
                Damage hit;

                sub_B91F0(&hit);
                hit.amount = target->health + 1.0f;
                hit.attacker = hit.weapon = g_players[sub_356800(0)].prop;
                hit.target = target;
                sub_BB6C0(&hit);
            }
            sub_21780(1672);
            sub_221F20();
        }
        break;
    case 4:
        if (event == 15) {
            Prop *target = sub_227980(4, 196, 0);

            if (target)
                sub_222050(target);
        }
        break;
    }
}

static __inline int isBot(Prop *prop)
{
    return prop && prop->player && prop->player->controller < 0;
}

/* may this hit break the prop of model 196? A player has to throw his thing (weapon 14) close to its middle or its point 1; 1: yes */
int sub_222340(Damage *hit)
{
    Prop *prop = hit->target;

    if (byte_7DE455 == 3) {
        if (isBot(hit->attacker)) {
            hit->amount = prop->health + 1.0f;
            return 1;
        }
        if (hit->attacker && hit->attacker->kind == 8 && hit->attacker->chr) {
            if (hit->attacker->chr->index >= g_numPlayers)
                return 1;
            if (hit->attacker->chr->team == 2) {
                sub_2321C0(hit->attacker->player);
                return 0;
            }
            if (hit->type == 23 && hit->unk14 == 14) {
                Vec3 middle, point, a, b;

                sub_2220E0(prop, &middle);
                a.x = middle.x - hit->position->x;
                a.y = middle.y - hit->position->y;
                a.z = middle.z - hit->position->z;
                sub_A5720(&point, prop, 0, 1);
                b.x = point.x - hit->position->x;
                b.y = point.y - hit->position->y;
                b.z = point.z - hit->position->z;
                if (!(absf(a.x * a.x + a.y * a.y + a.z * a.z) > 1.6f * 1.6f) || !(absf(b.x * b.x + b.y * b.y + b.z * b.z) > 0.8f)) {
                    hit->amount = prop->health + 1.0f;
                    return 1;
                }
                if (hit->attacker->player->controller < 0)
                    return 0;
            }
            sub_12D350(hit->attacker->player->controller, 3, sub_3D7B0(4607), 0.0f);
        }
    }
    return 0;
}

void sub_222540(Prop *prop)
{
    switch (prop->modelNum) {
    case 191:
    case 192:
    case 193:
    case 194:
        prop->obj->shownParts |= 2;
        prop->obj->shownParts &= ~4;
        break;
    case 196:
        prop->flags09C |= 0x30;
        prop->flags |= 0x70;
        prop->health = prop->maxHealth = 1.0f;
        prop->unk032 = 2;
        prop->unk0D0 = 0.1f;
        sub_A5CE0(prop, 3, sub_2211D0);
        if (byte_7DE455 == 3)
            sub_9E720(prop, sub_222100);
        break;
    case 195:
        sub_9E720(prop, sub_BD190);
        prop->health = prop->maxHealth = 6.0f;
        prop->unk1DC = 5.0f;
        break;
    case 264:
    case 265:
        prop->flags = prop->flags & ~0x8000 | 0x4000;
        break;
    }
}

void sub_2226A0(Prop *prop)
{
    sub_5F430(prop);
    prop->pos.x += prop->unk0A8.x;
    prop->pos.y += prop->unk0A8.y;
    prop->pos.z += prop->unk0A8.z;
}

/* Prop.data of model 284, a thing that floats (a guess) */
typedef struct Floater { int unk00[4]; int number; } Floater;       /* 20 bytes; the number shifts its animation, -1: 'BOBG' */

void sub_2226F0(void)
{
    dword_75C118 = memAlloc(ALIGN16(sizeof(Reminder)), 1);
    sub_45590(5487);
    sub_45590(5488);
    sub_45590(1523);
    sub_45590(1524);
    sub_45590(1525);
}

void sub_222740(void)
{
    memset(dword_75C118, 0, sizeof(*dword_75C118));
    dword_75C118->time = 6.0f;
}

/* its colour follows the frame of its animation, its sound its speed */
void sub_222760(Prop *prop)
{
    Floater *data = prop->data;

    if (onlineIsLive() && !(g_gameFlags & 0x40)) {
        float time = (float)fmod((double)dword_7DE318 / dword_4E8CEC, sub_59D50(prop));

        prop->obj->slot[0].frame = (float)fmod((float)(sub_59D50(prop) * data->number * 0.33333334f + time), sub_59D50(prop));
    }
    if (!prop->setup || prop->setup->unk04 != 'BOBG') {
        int light = 0;

        if (prop->obj->slot[0].frame < 8.08f) {
            light = MAX(-127, -127 - (int)((prop->obj->slot[0].frame - 6.77f) * -96.94657f));
        } else if (prop->obj->slot[0].frame > 47.12f) {
            light = MAX(-127, (int)((prop->obj->slot[0].frame - 47.12f) * -104.95843f));
        }
        if (light < 0) {
            sub_A9030(prop, 0, light, light, light, 0, 0, 0);
            sub_A9030(prop, 1, light, light, light, 0, 0, 0);
        }
    }
    prop->flags018 |= 2;
    if (!prop->state) {
        float speed = floaterSpeed(&prop->velocity) * dword_4E8CEC * 0.33333334f;

        speed = clampSpeed(speed, 0.0f, 1.0f);
        sub_468A0(&prop->sound22C, sub_A5A60(prop), 5488, speed * 2.0f, 20.0f, 1.0f, 0);
        if (prop->sound22C >= 0)
            sub_454B0(prop->sound22C, speed * 0.75f + 0.5f);
    } else {
        prop->state = 0;
    }
}

/* sets up the props of the models 158, 159 and 284 */
void sub_2229A0(Prop *prop, PropSetup *setup)
{
    switch (prop->modelNum) {
    case 158:
        prop->roomNum = 213;
        prop->flags |= 0x40000000;
        break;
    case 159:
        prop->roomNum = 213;
        prop->flags |= 0x40000000;
        break;
    case 284: {
        int hide = 0;

        if (!netIsActive()) {
            switch (byte_7DE455) {
            case 1:
            case 2:
            case 5:
                hide = 1;
            }
            switch (byte_7DE456) {
            case 5:
            case 6:
            case 7:
            case 11:
            case 12:
                hide = 1;
                break;
            }
        }
        if (hide) {
            prop->flags &= ~0x61;
        } else {
            Floater *data;

            prop->data = sub_A59F0((int)prop, (int)setup, sizeof(Floater));
            memset(prop->data, 0, sizeof(Floater));
            data = prop->data;
            if (setup->unk04 == 'BOBG') {
                sub_5F460(prop, 257, 0.0f, 1.0f);
                sub_A5CE0(prop, 2, sub_2226A0);
                data->number = -1;
            } else {
                if (g_gameFlags & 0x40) {
                    sub_5F460(prop, 256, 0.0f, 0.3f);
                    sub_5A2F0(prop, sub_59D50(prop) * dword_75C118->count * 0.33333334f + 10.0f);
                } else {
                    sub_5F460(prop, 256, 0.0f, 1.0f);
                    sub_5A2F0(prop, (float)(dword_7DE318 % (int)sub_59D50(prop)));
                }
                sub_A5CE0(prop, 2, sub_5F430);
                data->number = dword_75C118->count++;
            }
            prop->state = 1;
            sub_A5CE0(prop, 3, sub_222760);
            prop->flags |= 0x4000000;
        }
        break;
    }
    }
}

/* sound 5487 every 15 minutes */
void sub_222B60(void)
{
    if (dword_4E7944) {
        dword_75C118->time -= dword_4E794C * (1.0f / dword_4E8CEC);
        if (dword_75C118->time <= 0.0f) {
            dword_75C118->time += 900.0f;
            soundPlay(5487);
        }
    }
}

void sub_222BE0(void)
{
    sub_45590(59);
    sub_45590(81);
}

void sub_222C00(void)
{
    int rooms[4];
    unsigned int i;

    dword_50B6B0 = -1;
    dword_75C11C = 0.0f;
    rooms[0] = 49;
    rooms[1] = 50;
    rooms[2] = 51;
    rooms[3] = 52;
    for (i = 0; i < 4; i++) {
        Prop *room = bgGetRoomObj(rooms[i]);
        int k = 0;

        while (room && k < room->numEmitters) {
            sub_10EB10(room->emitters[k], 0.75f, 1.0f);
            k++;
        }
    }
}

void sub_222C90(void)
{
    float loudest = 0.0f;
    int i;

    for (i = 0; i < g_numPlayers; i++) {
        if (g_players[i].controller > -1) {
            float volume;

            switch (g_players[i].prop->roomNum) {
            case 49: case 50: case 51: case 52: volume = 1.0f; break;
            case 46: case 48:                   volume = 0.7f; break;
            case 45: case 47:                   volume = 0.4f; break;
            case 40: case 44:                   volume = 0.2f; break;
            default:                            volume = 0.0f; break;
            }
            if (volume > loudest)
                loudest = volume;
        }
    }
    approachValue(&dword_75C11C, loudest, (1.0f / dword_4E8CEC) * 0.44444445f);
    sub_468A0(&dword_50B6B0, 0, 59, dword_75C11C, 50.0f, 1.0f, 0);
}

void sub_222D90(void)
{
    sub_222C90();
}

/* tell everyone who is down, then end the round */
int sub_222DA0(Prop *prop, int msg, Damage *hit)
{
    int result = 0;

    if (msg == 3) {
        Chr *chr = prop->chr;
        char text[256];
        int i;

        if (hit->weapon && hit->weapon->player)
            sprintf(text, sub_3D7B0(5701), chr->name);
        else
            sprintf(text, sub_3D7B0(5702), chr->name);
        for (i = 0; i < sub_1CDAE0(); i++)
            sub_12D350(i, 4, text, 1.6f);
        dword_7DE45C |= 0x10000;
        sub_67450(0);
        result = -1;
    }
    return result;
}

int sub_222E70(Prop *prop, int msg)
{
    Chr *chr;
    int result = 0;
    switch (msg) {
    case 3:
        chr = prop->chr;
        prop->heading = prop->unk0C4 = pathGetNode(chr->node)->heading;
        result = -2;
        break;
    }
    return result;
}

void sub_223890(int a, int b)
{
    if (sub_234290('BAGB')) {
        Prop *prop = propFindByName('THDR');
        sub_2345B0(a, b);
        if (prop)
            prop->obj->shownParts &= ~1;
    }
}

void sub_223C50(Prop *prop)
{
    if (sub_468A0(&prop->sound22C, sub_A5A60(prop), 909, 1.5f, 30.0f, 1.0f, 0))
        prop->flags018 |= 0x40;
}

void sub_225A20(Prop *prop, void *update)
{
    if (prop->modelNum == 0xA0)
        sub_9E720(prop, sub_BD650);
}

void sub_226F40(Damage *hit)
{
    sub_257760(hit);
    sub_1711D0(hit, 0);
}
