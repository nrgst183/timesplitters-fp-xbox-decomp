/* game modes: per mode state and the mode table, 0x228B40 - 0x231FB0 */
#include <math.h>
#include <string.h>
#include <stdio.h>
#include "system.h"
#include "texture.h"
#include "i.h"
#include "sound.h"
#include "actors.h"
#include "text.h"
#include "game.h"
#include "modes.h"
#include "sqrt.h"
#include "effects.h"
#include "level.h"
#include "maths.h"
#include "cpu.h"
#include "random.h"
#include "draw.h"
#include "hud.h"
#include "model.h"
#include "rooms.h"
#include "weapons.h"
#include "physics.h"
#include "menu.h"
#include "boxes.h"
#include "racestate.h"
#include "hits.h"
#include "chrcalls.h"
#include "chrFlags.h"
#include "drawcalls.h"
#include "paths.h"
#include "blast.h"
#include "animcalls.h"
#include "nearby.h"
#include "propcalls.h"
#include "rules.h"
#include "uicalls.h"
#include "contact.h"
#include "matchvars.h"
#include "gamecalls.h"
#include "menucalls.h"
#include "worldcalls.h"

void sub_24A0C0(float x, float y, float z);

void sub_CCA90(CameraDef *a, Prop *b);

#define NUM_MODES 21

extern ModeDef *off_510788[NUM_MODES];
extern ModeDef *dword_513D58[];         /* custom modes */
extern ChallengeSet unk_5107E0[7];
extern ChallengeSet unk_513B60[];

typedef struct HordeState {
    int   score;
    short step;                 /* 0x04 index of a HordeStep */
    short unk06;                /* 0x06 points of this wave */
    short wave;                 /* 0x08 waves done */
    unsigned char unk0A;        /* 0x0A how many came, compared with goal */
    unsigned char unk0B;
    char  unk0C;                /* 0x0C one less with each that dies, sub_22DD10 */
    char  pad0D[3];
    float unk10;                /* 0x10 seconds, counts down */
    float health;               /* 0x14 of the player when the wave began */
    unsigned char place;        /* 0x18 index of a HordePlace */
    char  pad19[3];
    int   unk1C;                /* 0x1C and one more */
    int   started;              /* 0x20 */
    int   goal;                 /* 0x24 */
    int   unk28;
    int   unk2C;                /* 0x2C */
    int   limit;                /* 0x30 seconds */
    int   time;                 /* 0x34 ticks of this wave */
    Prop *last;                 /* 0x38 who was shot last */
    int   unk3C;                /* 0x3C */
    int   combo;                /* 0x40 how many were shot in the head in a row, a guess */
    int   comboPoints;          /* 0x44 */
    char  told;                 /* 0x48 the end of the wave was shown */
    char  pad49[3];
} HordeState;
ASSERT_SIZE(HordeState, 76);

/* dword_75CC8C, 0x19D4 bytes: things to defend or fetch, one record for each in the level */
typedef struct GoalPlace {      /* 64 bytes, at 0xFC of LevelSetup */
    char  unk00;
    char  pad01[3];
    int   model;                /* 0x04 */
    char  unk08;
    char  pad09[3];
    Vec3  pos;                  /* 0x0C */
    float heading;              /* 0x18 */
    float unk1C, unk20;
    float speed;                /* 0x24 */
    float unk28, unk2C;
    int   unk30, unk34, unk38;
    int   unk3C;
} GoalPlace;
ASSERT_SIZE(GoalPlace, 64);
typedef struct GoalObject {     /* 88 bytes */
    Prop *prop;                 /* 0x00 */
    GoalPlace *place;           /* 0x04 */
    unsigned char state;        /* 0x08 0 moves, 1 waits, 2 moves back, 3 is done, 4 fades */
    char  next;                 /* 0x09 the state after waiting */
    char  pad0A[2];
    float time;                 /* 0x0C seconds since it was made */
    float waitStart;            /* 0x10 */
    unsigned char unk14;        /* 0x14 ticks, up to half a second */
    char  pad15[3];
    int   special;              /* 0x18 by its model */
    int   unk1C, unk20;
    int   unk24;
    unsigned char unk28;        /* 0x28 flags */
    unsigned char motion;       /* 0x29 1 along its heading, 2 up, 4 and 5 round an edge */
    char  pad2A[2];
    Vec3  pos;                  /* 0x2C where it starts */
    float heading;              /* 0x38 */
    float unk3C, unk40;         /* 0x3C how far it goes: degrees, seconds or a distance */
    float speed;                /* 0x44 */
    float unk48, unk4C;         /* 0x48 seconds it waits before it goes back, and before it starts again */
    int   unk50, unk54;
} GoalObject;
ASSERT_SIZE(GoalObject, 88);
typedef struct DefendState {
    int   unk00;
    int   count;                /* 0x04 */
    int   unk08;
    GoalObject objects[75];     /* 0x0C */
} DefendState;
ASSERT_SIZE(DefendState, 0x19D4);

/* dword_75CC94, 480 bytes */
typedef struct BurnState {
    int   started;              /* 0x00 */
    float untilNext;            /* 0x04 seconds until the next of them comes */
    float waveTime;             /* 0x08 seconds, a wave lasts 60 */
    int   left;                 /* 0x0C */
    int   wave;                 /* 0x10 */
    int   active;               /* 0x14 how many were made to walk, sub_22A4E0 */
    int   waveSize;             /* 0x18 how many come in this wave */
    int   numShot;              /* 0x1C characters shot while they carried one, sub_22AD60 */
    int   numQuick;             /* 0x20 props shot within two seconds of the last */
    int   numHit;               /* 0x24 props shot */
    int   unk28;
    Vec3  lastPos;              /* 0x2C where that was */
    float quick;                /* 0x38 seconds left */
    float unk3C;                /* 0x3C */
    Prop *carried[10];          /* 0x40 props of model 277, sub_22AF40 */
    int   unk68[10];            /* 0x68 */
    ParticleDef smoke;          /* 0x90 */
    EmitterDef smokeLook;       /* 0x114 */
} BurnState;
ASSERT_SIZE(BurnState, 480);

/* the waves of each mode, and the place the player must not leave (a guess) */
typedef struct HordeStep { int goal; float unk04; int limit; } HordeStep;
typedef struct HordePlace { Vec3 pos; float radius; HordeStep *steps; int numSteps; } HordePlace;
extern HordePlace dword_50E030[3];
extern int   dword_50E078;          /* ticks left to go back */

extern Prop *dword_78CE90[4], *dword_78CEA0[10];
static HordeState *dword_75CC88;
static DefendState *dword_75CC8C;
static BurnState *dword_75CC94;
extern int   dword_50FA54[5];                           /* BurnState.waveSize by wave */
/* dword_75CC9C, 292 bytes: nets and balls */
typedef struct Net { Prop *prop; float box[6]; } Net;       /* 28 bytes; the smallest corner, then the largest */
typedef struct NetState {
    Net   nets[10];
    int   updates;              /* 0x118 how often the boxes were worked out */
    int   over;                 /* 0x11C no ball is left */
    int   numNets;              /* 0x120 */
} NetState;
ASSERT_SIZE(NetState, 292);
static NetState *dword_75CC9C;
/* dword_75CCA0, 20 bytes: characters that come in waves, and two guns to stop them */
typedef struct WaveState {
    int   started;
    float timer;                /* 0x04 until the next character wakes */
    int   wave;                 /* 0x08 */
    int   woken;                /* 0x0C in this wave */
    PlayerView *second;         /* 0x10 the view of the second gun */
} WaveState;
ASSERT_SIZE(WaveState, 20);
static WaveState *dword_75CCA0;
void sub_CCA90(CameraDef *a, Prop *b);
typedef struct HordeWave { int count; float time; int unk08; } HordeWave;
extern HordeWave dword_5104FC[4];
extern int   dword_5104EC[4];           /* path nodes, two for each gun */
static int   dword_75C984;          /* points */
extern int   dword_75C974, dword_75C970;
extern int   dword_75C368[];
extern int   dword_75C360[];
extern int   dword_510774[];           /* flags of ModeGoal, for sub_2306B0 */
extern char  byte_75C160[][255], byte_75C370[][2][255], unk_75C770[][255], byte_75C988[255], byte_75CA88[][255];
/* how the pins stand in one round, 76 bytes */
typedef struct PinSet { int count; Vec3 pins[6]; } PinSet;
extern PinSet dword_50FEB8[5];
extern int dword_7A614C;
extern int   dword_7A6140;          /* margin of the HUD on the screen */
extern float dword_4E68F4, dword_4E68F8;    /* scale of the HUD */
void sub_C9F60(float a, float b);
extern int   dword_75C158;
extern int   dword_51034C[2];           /* models */
static int   dword_75C978;
extern int   dword_75C97C, dword_75C980;

/* what a cannon has to do next: 32 bytes, tables for each of the three modes */
typedef struct GunStep { Vec3 from, to; int unk18; int node; } GunStep;
extern GunStep dword_50E930[], dword_50E9F0[], dword_50EA70[];

/* dword_75CC90: a record of 52 bytes for each player at its start, and the rest lies in the second of them */
typedef struct GunPlayer {
    int   unk00;
    int   step;                 /* 0x04 index of a GunStep */
    Prop *gun;                  /* 0x08 */
    int   unk0C, unk10, unk14, unk18, unk1C;
    char  pad20[0x14];
} GunPlayer;
ASSERT_SIZE(GunPlayer, 52);
typedef struct GunState {       /* 84 bytes */
    GunPlayer first;
    int   unk34;
    int   secondStep;           /* 0x38 */
    Prop *secondGun;            /* 0x3C */
    int   unk40;
    int   numSteps;             /* 0x44 */
    GunStep *steps;             /* 0x48 */
    float unk4C, unk50;
} GunState;
ASSERT_SIZE(GunState, 84);
static GunState *dword_75CC90;
#define GUN_PLAYER(n) (((GunPlayer *)dword_75CC90)[n])

#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif
#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#define ALIGN16(x) (((x) + 15) & ~15)




static __inline ModeDef *modeDef(int mode)
{
    if (mode < NUM_MODES)
        return off_510788[mode];
    return dword_513D58[mode - NUM_MODES];
}

void sub_12D760(int player, char *text, int, float, int);
void sub_33E560(Prop *);
void sub_1E4030(struct Projectile *shot);
void sub_229840(void);
int  panesCountIntact(Prop *o, int (*filter)(Prop *, Pane *));
void sub_451F0(int a);
void sub_22A580(Prop *prop);
void sub_389B0(int);
void sub_9E690(Prop *p);
void sub_66E90(void);
int  sub_247C60(int body);
void sub_1E8FF0(Prop *prop, PropSetup *setup);
void sub_247EF0(Prop *p, Prop *user);
extern int dword_510334[6];             /* animations */
void sub_66FC0(void);
void sub_425E0(void);
void sub_1A4D0(float x0, float y0, float x1, float y1, unsigned int colour, float z);
int  sub_64650(Chr *chr);
void sub_1BFA60(Chr *chr, int item);
void sub_229480(void);
void sub_22A160(void);
void sub_22AF40(void);
void sub_22AD60();
void sub_22AAC0(Damage *hit);
void debugNull();

static __inline int soundPlayAt(int id, Vec3 *pos)
{
    SoundRequest sound;

    sub_45390(&sound);
    sound.hasPos = 1;
    sound.id = id;
    sound.pos.x = pos->x;
    sound.pos.y = pos->y;
    sound.pos.z = pos->z;
    return sub_45820(&sound);
}
void sub_24A130(void);
void sub_24A170(int a);
int  sub_24C6A0(void);
int  sub_13DCD0(void);
void sub_13D090(int points, int bonus, int limit, int time, int flags, int unused);
void sub_13D150(int points, int unhurt, int unused);
void sub_CB2E0(PlayerView *v, Vec3 *pos, int room);
int  sub_228D90(ChrDef *def);
void sub_230F80(void);

void sub_228B40(Prop *prop)
{
    if (dword_79094C == 100)
        sub_33E560(prop);
}

void sub_228B50(Prop *prop)
{
    if (dword_79094C == 4)
        sub_1E4030((struct Projectile *)prop);
}

/* load and allocate for the modes with points */
void sub_228B60(void)
{
    dword_75CC88 = memAlloc(ALIGN16(sizeof(HordeState)), 1);
    sub_45590(3402);
    sub_A5E40(474);
    if (dword_7DE470 == 1)
        sub_45590(1585);
}

int sub_228C20(Prop *prop)
{
    switch (prop->modelNum) {
    case 1479:
    case 1490:
    case 1505:
        return 100;
    }
    return 75;
}

void sub_228C50(Vec3 *pos)
{
    HordeState *state;
    sub_13BF40(pos, 50);
    state = dword_75CC88;
    state->score += 50;
    state->unk06 += 50;
}

int sub_228D80(void)
{
    return dword_75CC88->score;
}

void sub_228F60(void)
{
    dword_75CC8C = memAlloc(ALIGN16(sizeof(DefendState)), 1);
    sub_45590(3398);
    sub_45590(3439);
    sub_45590(3440);
}

void sub_228FA0(int *p)
{
    sub_A5E40(p[1]);
}

void sub_228FB0(void)
{
    DefendState *state = dword_75CC8C;
    memset(state, 0, sizeof(DefendState));
    memset(state->objects, 0, sizeof(state->objects));
    if (dword_7DE470 == 4)
        g_players->flags |= 0x8000;
}

int sub_228FF0(void)
{
    return dword_75CC8C->unk00;
}

/* points for a hit: kind 0 the body, 1 the head, 2 the rest; a guess. */
void sub_228C80(int kind, Damage *hit)
{
    HordeState *state;
    int points;

    if (hit->attacker != dword_7B0C7C->prop && hit->weapon != dword_7B0C7C->prop)
        return;
    if (dword_7DE470 == 2 && kind == 1) {
        if (hit->attacker) {
            points = sub_228C20(hit->attacker);
            dword_75CC88->combo++;
            if (dword_75CC88->comboPoints == 0)
                dword_75CC88->comboPoints = points;
            else
                dword_75CC88->comboPoints *= dword_75CC88->combo + 1;
            dword_75CC88->last = hit->attacker;
            if (hit->position) {
                challengeStatAdd(0, dword_7B0C7C->num, 1.0f);
                sub_13BF40(hit->position, points);
            }
        }
    } else {
        switch (kind) {
        case 0:
            points = 75;
            challengeStatAdd(0, dword_7B0C7C->num, 1.0f);
            break;
        case 1:
            points = 100;
            challengeStatAdd(0, dword_7B0C7C->num, 1.0f);
            break;
        default:
            points = 50;
            break;
        }
        if (hit->position)
            sub_13BF40(hit->position, points);
        state = dword_75CC88;
        state->score += points;
        state->unk06 += points;
    }
    dword_75CC88->unk3C = 0;
}

int sub_228D90(ChrDef *def)
{
    int name;

    switch (dword_75CC88->step) {
    case 0:  name = 'CZS1'; break;
    case 1:  name = 'CZS2'; break;
    case 2:  name = 'CZS3'; break;
    case 3:  name = 'CZS4'; break;
    default: name = 'CZS5'; break;
    }
    if (dword_75CC88->unk10 <= 0.0f && dword_75CC88->unk0A < dword_75CC88->goal && def->type <= name && dword_74C37C < 12) {
        dword_75CC88->unk10 = (float)dword_75CC88->unk2C;
        dword_75CC88->unk0C++;
        dword_75CC88->unk0A++;
        if (dword_7DE470 == 0 && dword_75CC88->wave >= 3 && dword_75CC88->unk0B < dword_75CC88->wave - 2
            && dword_75CC88->unk0A == dword_75CC88->goal / (dword_75CC88->wave - 1) * (dword_75CC88->unk0B + 1)) {
            sub_24A0C0(7.63f, 0.0f, -2.26f);
            dword_75CC88->unk0B++;
        }
        return 1;
    }
    return 0;
}

/* a character of the mode is hit; at 0 it blows up */
void sub_228E90(Damage *hit)
{
    Prop *prop = hit->target;

    if (hit->unk24 == 25) {
        prop->health -= hit->amount;
        if (prop->health <= 0.0f) {
            Chr *chr = prop->chr;
            Vec3 pos, up;

            prop->health = 0.0f;
            pos.x = prop->centre.x + prop->pos.x;
            pos.y = prop->centre.y + prop->pos.y;
            pos.z = prop->centre.z + prop->pos.z;
            up.x = 0.0f;
            up.y = 1.0f;
            up.z = 0.0f;
            sub_EFBD0(45, 23, &pos, &up, prop, prop, 0.0f, 1);
            chr->flags2C |= 0x100000;
        }
    }
}

/* how good a hit is, by its distance from the middle: 25, 50, 75 or 100 */
int sub_229000(Damage *hit, int unused)
{
    Vec3 p, d;
    int points;

    p.x = hit->target->centre.x;
    p.y = hit->target->centre.y;
    p.z = hit->target->centre.z;
    p.x += hit->target->pos.x;
    p.y += hit->target->pos.y;
    p.z += hit->target->pos.z;
    d.x = p.x - hit->position->x;
    d.y = p.y - hit->position->y;
    d.z = p.z - hit->position->z;
    points = (int)((1.0f - (float)sqrt(d.z * d.z + d.y * d.y + d.x * d.x)) * 125.0f);
    if (points > 75)
        return 100;
    if (points > 50)
        return 75;
    return points > 25 ? 50 : 25;
}

/* has the object got to where it should be: turned far enough, enough seconds, or far enough from a place */
int sub_2290C0(GoalObject *object)
{
    Prop *prop = object->prop;

    switch (object->unk28 & 7) {
    case 1:
        if (object->speed > 0.0f) {
            if (object->heading + object->unk3C >= prop->heading)
                return 0;
            return 1;
        } else if (object->speed < 0.0f) {
            if (object->heading - object->unk3C >= prop->heading)
                return 1;
        }
        break;
    case 2:
        if (object->time >= object->unk3C)
            return 1;
        break;
    case 4: {
        float dx = prop->pos.x - object->pos.x;
        float dy = prop->pos.y - object->pos.y;
        float dz = prop->pos.z - object->pos.z;
        float away = (float)sqrt(dx * dx + dy * dy + dz * dz);

        if (away >= object->unk3C)
            return 1;
        break;
    }
    }
    return 0;
}

/* fades out when it is gone */
void sub_229170(Prop *prop)
{
    if (prop->state) {
        float left = (float)prop->unk1A4;
        float time = dword_4E8CEC * 1.5f;

        if (left <= time)
            objSetTint(prop->obj, 15, -1, -1, (int)((left * 127.0f) / time));
    } else {
        prop->flags018 |= 2;
    }
}

/* has the goal been reached? */
int sub_2291E0(GoalObject *object)
{
    if (object->unk28 & 0x40) {
        if ((unsigned int)dword_75C368[dword_7B0C7C->controller] > (unsigned int)(object->unk50 * dword_4E8CEC))
            return 1;
    } else if (object->unk50 == sub_9A4C0(g_chrs[0].node) || object->unk54 == sub_9A4C0(g_chrs[0].node)) {
        return 1;
    }
    return 0;
}

int sub_229250(void)
{
    switch (dword_7DE470) {
    case 4:
        if (sub_9A4C0(g_chrs->node) == 1022)
            return 1;
        break;
    case 3:
        if (sub_9A4C0(g_chrs->node) == 1065)
            return 1;
        break;
    }
    return 0;
}

/* a record for each goal of the level */
void sub_2292B0(void)
{
    LevelSetup *setup = sub_6A850(dword_79094C);
    int i;

    if (dword_7DE470 == 4 || dword_7DE470 == 3 || dword_7DE470 == 5) {
        for (i = 0; i < setup->numUnkFC; i++) {
            GoalPlace *list = setup->unkFC;
            GoalPlace *place = &list[i];
            int model = place->model;
            GoalObject *object = &dword_75CC8C->objects[dword_75CC8C->count];

            object->prop = 0;
            object->place = place;
            object->time = 0.0f;
            object->waitStart = 0.0f;
            object->unk14 = 0;
            object->state = 0;
            if (model == 241 || model == 243 || model == 244 || model == 246
                || model == 247 || model == 248)
                object->special = 1;
            else
                object->special = 0;
            object->unk1C = 0;
            object->unk20 = 0;
            object->unk24 = place->unk30;
            object->unk28 = place->unk08;
            object->motion = place->unk00;
            object->pos.x = place->pos.x;
            object->pos.y = place->pos.y;
            object->pos.z = place->pos.z;
            object->heading = place->heading;
            object->unk3C = place->unk1C;
            object->unk40 = place->unk20;
            object->speed = place->speed;
            object->unk48 = place->unk28;
            object->unk4C = place->unk2C;
            object->unk50 = place->unk34;
            object->unk54 = place->unk38;
            dword_75CC8C->count++;
        }
    }
}

/* five more seconds */
static __forceinline void addFiveSeconds(void)
{
    dword_75C368[dword_7B0C7C->controller] += dword_4E8CEC * 5;
    sub_12D350(0, 3, strFormat("%s +%d %s", sub_3D7B0(1741), 5, sub_3D7B0(5873)), 0.0f);
}

void sub_229C30(void)
{
    addFiveSeconds();
}

/* for panesCountIntact. It looks at the kind of the prop, not at the pane */
int sub_229C90(Prop *prop, Pane *pane)
{
    return prop->kind == 2 || prop->kind == 4;
}

/* let go of what a character carries: it is put into the list and thrown forward */
static void sub_229DA0(Prop *carrier, Prop *prop)
{
    int i;

    for (i = 0; i < 10; i++) {
        if (!dword_78CEA0[i]) {
            Vec3 dir;

            dword_78CEA0[i] = prop;
            prop->pos.x = prop->parent->prop->pos.x + prop->unk248.x;
            prop->pos.y = prop->parent->prop->pos.y + prop->unk248.y;
            prop->pos.z = prop->parent->prop->pos.z + prop->unk248.z;
            prop->parent = 0;
            prop->unk128 = 0;
            prop->node = -1;
            prop->unk0C0 = 0.0f;
            prop->heading = 0.0f;
            prop->unk0C8 = 0.0f;
            prop->unk032 = 2;
            prop->flags &= ~0x40000000;
            prop->state = 1;
            carrier->unk20C = 0;
            dir.x = 0.0f;
            dir.y = 0.0f;
            dir.z = 1.0f;
            matTransformPoint(carrier->matrix, &dir);
            prop->unk0B4 = dir.x * 2.0f;
            prop->unk0B8 = dir.y * 2.0f;
            prop->unk0BC = dir.z * 2.0f;
            break;
        }
    }
}

/* plates and panes that are still whole */
int sub_229CB0(void)
{
    Prop *list[60];
    int count = 0;
    int n = propGroupList('PLAT', list, 60);
    int i;

    for (i = 0; i < n; i++)
        if (list[i]->obj->shownParts == 2)
            count++;

    count += panesCountIntact(g_roomObjs[27], sub_229C90);
    count += panesCountIntact(g_roomObjs[28], sub_229C90);
    count += panesCountIntact(g_roomObjs[29], sub_229C90);
    count += panesCountIntact(g_roomObjs[10], sub_229C90);
    count += panesCountIntact(g_roomObjs[11], sub_229C90);
    count += panesCountIntact(g_roomObjs[14], sub_229C90);
    count += panesCountIntact(g_roomObjs[1], sub_229C90);
    return count;
}

int sub_229ED0(void)
{
    Prop *list[60];
    int count = 0;
    int n = propGroupList('APOT', list, 60);
    int i;

    for (i = 0; i < n; i++)
        if (list[i]->obj->shownParts == 2)
            count++;
    return count;
}

/* load and allocate for the three modes with the cannons */
void sub_229400(void)
{
    sub_A5E40(229);
    sub_A5E40(901);
    sub_45590(3441);
    sub_45590(3442);
    sub_45590(3444);
    sub_45590(3447);
    sub_45590(3448);
    sub_45590(3449);
    sub_45590(3450);
    sub_45590(946);
    sub_45590(947);
    dword_75CC90 = memAlloc(ALIGN16(sizeof(GunState)), 1);
}

/* the marker of the step the player's gun is at: a sheet that moves */
void sub_229840(void)
{
    GunPlayer *player = &GUN_PLAYER(dword_7B0C7C->num);
    int colour;
    int texture;
    Vec3 from, to;
    float dt;

    if (dword_7DE470 == 8) {
        colour = 0x7800003C;
        texture = texGetId(262);
    } else {
        colour = 0x6464643C;
        texture = texGetId(262);
    }
    from.x = dword_75CC90->steps[player->step].from.x;
    from.y = dword_75CC90->steps[player->step].from.y;
    from.z = dword_75CC90->steps[player->step].from.z;
    to.x = dword_75CC90->steps[player->step].to.x;
    to.y = dword_75CC90->steps[player->step].to.y;
    to.z = dword_75CC90->steps[player->step].to.z;
    from.y += 1.5f;
    to.y += 1.5f;
    dt = 1.0f / dword_4E8CEC;
    dword_75CC90->unk4C += dt * dword_4E794C;
    dt = 1.0f / dword_4E8CEC;
    dword_75CC90->unk50 += dt * dword_4E794C;
    if (dword_75CC90->unk4C > 2.0f)
        dword_75CC90->unk4C -= 2.0f;
    if (dword_75CC90->unk50 > 2.0f)
        dword_75CC90->unk50 -= 2.0f;
    debugNull(1);
    sub_19D70(1);
    sub_1ED50(texture);
    sub_1F0F0(texture, &dword_75CC90->steps[player->step].from, &from, &dword_75CC90->steps[player->step].to, &to, colour, colour, colour, colour,
        0.0f, dword_75CC90->unk4C, dword_75CC90->unk50, 1.0f);
}

/* did the prop go through the sheet of the step in this tick? */
int sub_2299F0(Prop *prop)
{
    GunPlayer *player = &GUN_PLAYER(dword_7B0C7C->num);
    Vec3 speed;
    float box[6];
    MovingBall ball;

    sub_247B30(prop, &speed);
    box[0] = dword_75CC90->steps[player->step].to.x > dword_75CC90->steps[player->step].from.x
        ? dword_75CC90->steps[player->step].from.x : dword_75CC90->steps[player->step].to.x;
    box[3] = dword_75CC90->steps[player->step].from.x > dword_75CC90->steps[player->step].to.x
        ? dword_75CC90->steps[player->step].from.x : dword_75CC90->steps[player->step].to.x;
    box[1] = dword_75CC90->steps[player->step].from.y;
    box[4] = dword_75CC90->steps[player->step].to.y + 1.5f;
    box[2] = dword_75CC90->steps[player->step].to.z > dword_75CC90->steps[player->step].from.z
        ? dword_75CC90->steps[player->step].from.z : dword_75CC90->steps[player->step].to.z;
    box[5] = dword_75CC90->steps[player->step].from.z > dword_75CC90->steps[player->step].to.z
        ? dword_75CC90->steps[player->step].from.z : dword_75CC90->steps[player->step].to.z;
    sub_4A800(&ball, &prop->pos, &speed, prop->unk1C0.x * 0.5f);
    return sub_4A210(&ball, (Vec3 *)box) != 0;
}

/* start of the three modes with a gun: one for each player */
void sub_229480(void)
{
    memset(dword_75CC90, 0, sizeof(GunState));
    dword_75CC90->first.unk00 = 3;
    dword_75CC90->secondGun = (Prop *)-1;
    dword_75CC90->unk50 = 1.0f;
    switch (dword_7DE470) {
    case 8: {
        Vec3 pos, rot;

        rot.x = 0.0f;
        rot.y = -90.0f;
        rot.z = 0.0f;
        pos.x = -68.1f;
        pos.y = 0.0f;
        pos.z = 133.07f;
        dword_75CC90->first.gun = sub_A6EC0(0x10000000, 901, &pos, &rot, 0, 0);
        S32(dword_75CC90->first.gun->data, 0x24) |= 1;
        if (g_numPlayers > 1) {
            Vec3 pos, rot;

            rot.x = 0.0f;
            rot.y = -90.0f;
            rot.z = 0.0f;
            pos.x = -69.1f;
            pos.y = 0.0f;
            pos.z = 133.07f;
            dword_75CC90->secondGun = sub_A6EC0(0x10000000, 901, &pos, &rot, 0, 0);
            S32(dword_75CC90->secondGun->data, 0x24) |= 1;
        }
        dword_75CC90->steps = dword_50EA70;
        dword_75CC90->numSteps = 7;
        dword_75CC90->secondStep = 1;
        break;
    }
    case 7: {
        Vec3 pos, rot;

        rot.x = 0.0f;
        rot.y = 90.0f;
        rot.z = 0.0f;
        pos.x = 0.46f;
        pos.y = -13.48f;
        pos.z = -19.65f;
        dword_75CC90->first.gun = sub_A6EC0(0x10000000, 901, &pos, &rot, 0, 0);
        S32(dword_75CC90->first.gun->data, 0x24) |= 1;
        sub_167880(dword_75CC90->first.gun->body);
        if (g_numPlayers > 1) {
            Vec3 pos, rot;

            rot.x = 0.0f;
            rot.y = 90.0f;
            rot.z = 0.0f;
            pos.x = 1.46f;
            pos.y = -13.48f;
            pos.z = -19.65f;
            dword_75CC90->secondGun = sub_A6EC0(0x10000000, 901, &pos, &rot, 0, 0);
            S32(dword_75CC90->secondGun->data, 0x24) |= 1;
        }
        dword_75CC90->steps = dword_50E9F0;
        dword_75CC90->numSteps = 4;
        dword_75CC90->secondStep = 1;
        break;
    }
    case 6: {
        Vec3 pos, rot;

        rot.x = 0.0f;
        rot.y = -90.0f;
        rot.z = 0.0f;
        pos.x = 19.56f;
        pos.y = 9.83f;
        pos.z = 45.9f;
        dword_75CC90->first.gun = sub_A6EC0(0x10000000, 901, &pos, &rot, 0, 0);
        S32(dword_75CC90->first.gun->data, 0x24) |= 1;
        if (g_numPlayers > 1) {
            Vec3 pos, rot;

            rot.x = 0.0f;
            rot.y = -90.0f;
            rot.z = 0.0f;
            pos.x = 20.3f;
            pos.y = 9.83f;
            pos.z = 45.9f;
            dword_75CC90->secondGun = sub_A6EC0(0x10000000, 901, &pos, &rot, 0, 0);
            S32(dword_75CC90->secondGun->data, 0x24) |= 1;
        }
        dword_75CC90->steps = dword_50E930;
        dword_75CC90->numSteps = 6;
        dword_75CC90->secondStep = 1;
        break;
    }
    }
}

int sub_229B70(void)
{
    int i;

    dword_75C360[dword_7B0C7C->num] = GUN_PLAYER(dword_7B0C7C->num).unk00;
    for (i = 0; i < 2; i++) {
        strcpy(unk_75C770[i], sub_3D7B0(1736));
        sprintf(byte_75C370[dword_7B0C7C->controller][i], "%d", dword_75C360[dword_7B0C7C->controller]);
    }
    return GUN_PLAYER(dword_7B0C7C->num).unk00;
}

/* how many bottles are left */
int sub_229C10(void)
{
    Prop *list[35];
    return propGroupList('BTTL', list, 35);
}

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

/* start of a mode: the characters are shown, those of type 93 begin again, and four props of model 160 are made */
void sub_229F20(void)
{
    Vec3 pos, rot;
    int i;

    memset(dword_78CEA0, 0, sizeof(dword_78CEA0));
    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = 0.0f;
    rot.x = 0.0f;
    rot.y = 0.0f;
    rot.z = 0.0f;
    for (i = g_numPlayers; i < dword_74C37C; i++) {
        Chr *chr = dword_7A3580[i];

        chr->prop->flags &= ~0x61;
        if (chr->type48 == 93 && chr->state)
            chr->nextState = 0;
    }
    for (i = 0; i < 4; i++) {
        Prop *prop = propCreate(160, &pos, &rot, 0, 0);

        if (prop) {
            prop->flags = prop->flags & ~0x4000061 | 0x10;
            dword_78CE90[i] = prop;
            prop->obj->shownParts = 2;
            prop->maxHealth = 0.05f;
            prop->health = 0.05f;
            sub_240360('APOT', prop);
        }
    }
}

/* start of the mode: its state and the effect of the smoke */
void sub_22A160(void)
{
    BurnState *state = dword_75CC94;

    memset(state, 0, sizeof(BurnState));
    state->waveSize = dword_50FA54[0];
    {
        float values[5] = { 1.0f, 0.0f };
        float times[5] = { 0.186f, 1.0f };

        emitterDefInit(&dword_75CC94->smokeLook, 0, 0, 1, 0.9f, 771, 0, 1.0f);
        sub_111680(0x0E0E0E00, 0x0E0E0E00, 0x1B1B1B00, 1.0f, 0.0f, 0.185714f, 0.185714f);
        sub_111710(times, values, 2);
        sub_111860(0.0f, 360.0f, 2.0f, 1.0f);
        sub_111920(10.0f, 0.0f, -44.462f, 1.24f);
        sub_1117F0(0.4f, 0.0f, 0.7f, 0.5f, 1.0f, 1.0f);
        particleDefInit(&dword_75CC94->smoke, (int)&dword_75CC94->smokeLook, 0, 1, 10.0f, 0.0f, 0.314f);
        sub_111510(0.0f, 0.0f, 1.0f, 0.0f);
    }
    dword_75CC94->left = 6;
}

int sub_22A040(void)
{
    int node;

    switch (dword_79094C) {
    case 74: node = 1187; break;
    case 73: node = 1306; break;
    case 72: node = 1157; break;
    default: return 0;
    }
    if (dword_7A3580[0]->node == sub_9CC40(node) && dword_7A3580[0]->unk080)
        return 1;
    return 0;
}

/* says where to go once the player has met the first of them */
void sub_22A090(void)
{
    int number = -1;
    int text = -1;

    if (dword_7A3580[0]->unk080 && !dword_75C980) {
        TextOverlay *overlay;
        PathNode *node;
        Vec3 pos;

        switch (dword_79094C) {
        case 72:
            number = 1157;
            text = 6;
            break;
        case 73:
            number = 1306;
            text = 12;
            break;
        case 74:
            number = 1187;
            text = 19;
            break;
        }
        node = pathGetNode(sub_9CC40(number));
        pos.x = node->pos.x;
        pos.y = node->pos.y + 2.5f;
        pos.z = node->pos.z;
        overlay = sub_341850(3, &pos.x, node->heading, text, 15.0f);
        sub_3445E0(overlay, 0.0f);
        dword_75C980 = 1;
    }
}

/* a character that swells smokes */
void sub_22A2C0(Prop *prop)
{
    Chr *chr = prop->chr;
    Vec3 dir;

    dir.x = -0.998763f;
    dir.y = 0.049725f;
    dir.z = 0.4f;
    normalize(&dir);
    if (chr->unk9E0 > 1.6f && chr->unk9E0 < 1.9f) {
        sub_111AE0(0, &dword_75CC94->smoke, 0, &prop->pos, &dir);
        sub_10EB30(1.0f);
    }
}

/* it is hit: it swells, and bursts when it is large enough */
void sub_22A3B0(Damage *hit)
{
    Prop *prop = hit->target;
    Chr *chr = prop->chr;

    if (chr->state == 3) {
        /* the original loads the type and does not use it: a test with two equal sides. What it was compared with is not known */
        if (hit->type == 0)
            hit->amount *= 2.0f;
        else
            hit->amount *= 2.0f;
        if (chr->unk9E0 < 2.0f) {
            chr->unk9E0 += hit->amount * 0.25f;
            sub_58670(prop->obj, chr->unk9E0 * 2.0f);
        }
        if (chr->unk9E0 >= 1.9f) {
            chr->unk9E0 += 0.1f;
            sub_1252C0(&chr->fx, 1.0f, 0);
            sub_A5CE0(prop, 3, 0);
            if (chr->unk9E0 > 3.5f) {
                Vec3 up;

                up.x = 0.0f;
                up.y = 1.0f;
                up.z = 0.0f;
                sub_EFBD0(32, -1, &prop->pos, &up, 0, prop, 0.0f, 1);
                if (chr->state != 0)
                    chr->nextState = 0;
                dword_75CC94->left--;
                sub_9E720(prop, 0);
            }
        }
        sub_BC470(hit);
    }
}

/* the next character that waits comes */
void sub_22A4E0(void)
{
    int i;

    for (i = g_numPlayers; i < dword_74C37C; i++) {
        Chr *chr = dword_7A3580[i];

        if (chr->type48 == 94 && chr->state == 0) {
            Prop *prop = chr->prop;

            if (prop) {
                sub_9E720(prop, sub_22A3B0);
                sub_A5CE0(prop, 3, sub_22A2C0);
                prop->flags |= 0x4000001;
                prop->room |= 0xFFFF;
                if (chr->state != 1)
                    chr->nextState = 1;
                dword_75CC94->active++;
            }
            return;
        }
    }
}

/* the bar above a character that burns: how far it is.
   NONMATCHING: the order of the instructions that put the colour of the bar together, between the arguments of the first call; the same size.
   colour as an array is a guess (as two variables it is put together after the call). Differential test INCOMPLETE with seeds 1, 77 and 5303:
   20% executed, 359, 359 and 360 runs the same, none different */
void sub_22A580(Prop *prop)
{
    Chr *chr = prop->chr;
    Vec3 pos;
    float clip[4];

    if (chr->state != 3)
        return;
    pos.x = prop->pos.x;
    pos.y = prop->pos.y;
    pos.z = prop->pos.z;
    sub_389B0(1);
    matTransformPoint(dword_7B0CC0->mtx208, &pos);
    matTransformPoint4(dword_7B0CC0->mtx204, &pos, (Vec4 *)clip);
    {
        float inv = 1.0f / clip[3];
        float depth = inv * clip[2];

        if (clip[2] > -clip[3] && clip[2] < clip[3]) {
            float left = (float)dword_7E71C8->x0;
            float top = (float)dword_7E71C8->y0;
            float right = (float)dword_7E71C8->x1;
            float bottom = (float)dword_7E71C8->y1;
            float x = (1.0f / clip[3] * clip[0]) * dword_7E71C8->halfWidth + dword_7E71C8->cx;
            float y = dword_7E71C8->cy - (1.0f / clip[3] * clip[1]) * dword_7E71C8->halfHeight;
            float part = MAX(0.0f, MIN(1.0f, MIN(chr->unk9E0, 1.5f) * 0.6666667f));
            float width, height, dx, dy, x1, y1;

            pos.x = 384.0f;
            pos.y = 16.0f;
            pos.z = clip[3];
            matTransformPoint(dword_7B0CC0->mtx204, &pos);
            inv = 1.0f / clip[3];
            width = inv * pos.y;
            height = inv * pos.x;
            pos.x = 80.0f;
            pos.y = -10.0f;
            pos.z = clip[3];
            matTransformPoint(dword_7B0CC0->mtx204, &pos);
            inv = 1.0f / clip[3];
            dx = inv * pos.x;
            dy = inv * pos.y;
            sub_19D70(1);
            x -= dx + width;
            y -= dy + height;
            x1 = width + x;
            if (x1 > left && x < right) {
                y1 = height + y;
                if (y1 > top && y < bottom && depth < 1.0f) {
                    int c = (int)((prop->chr->unk9E0 * 0.6666667f) * 127.0f);
                    unsigned int colour[2];     /* behind the bar, the bar */

                    colour[0] = 0x3C3C3C3C;
                    colour[1] = ((127 - c) << 24) | ((c & 0xFF) << 16) | 0x5A;
                    sub_1A4D0(x, y, x1, y1, colour[0], depth);
                    sub_1A4D0(x, y1 - height * part, x1, y1, colour[1], depth);
                }
            }
        }
    }
}

/* the mode, every tick: waves of a minute with more of them each time */
void sub_22A940(void)
{
    float dt = (1.0f / dword_4E8CEC) * dword_4E794C;
    int i;

    if (!dword_75CC94->started) {
        for (i = g_numPlayers; i < dword_74C37C; i++) {
            Chr *chr = dword_7A3580[i];
            Prop *prop = chr->prop;

            sub_A5CE0(prop, 10, sub_22A580);
            if (chr->type48 == 94)
                chr->state = 0;
            prop->flags &= ~0x10;
            sub_DA280(chr, sub_9CC40(1054), 1);
            dword_75CC94->started = 1;
        }
    }
    dword_75CC94->waveTime += dt;
    if (dword_75CC94->waveTime > 60.0f) {
        dword_75CC94->wave++;
        dword_75CC94->waveTime = 0.0f;
        dword_75CC94->active = 0;
        if (dword_75CC94->wave <= 4)
            dword_75CC94->waveSize = dword_50FA54[dword_75CC94->wave];
        else
            dword_75CC94->waveSize += 3;
        sub_12D350(dword_7B0C7C->controller, 3, strFormat(sub_3D7B0(1756), dword_75CC94->wave + 1), 0.0f);
    }
    dword_75CC94->untilNext -= dt;
    if (dword_75CC94->active < dword_75CC94->waveSize && dword_75CC94->untilNext < 0.0f) {
        sub_22A4E0();
        dword_75CC94->untilNext = 10.0f;
    }
}

void sub_22AAA0(void)
{
    dword_75CC94->left--;
}

int sub_22AAB0(void)
{
    return dword_75CC94->left;
}

/* the sticks turn the view of a player on a fixed place: 35 degrees down, and 20 to both sides of the way the place faces */
void sub_22B1A0(float *move)
{
    int id = g_pathNodes[dword_7B0C7C->prop->chr->node].id;
    PathNode *node = sub_9CCA0(id);
    float stick[2];

    stick[0] = sub_42970(dword_7B0C7C->num, 3);
    stick[1] = sub_42970(dword_7B0C7C->num, 4);

    dword_7B0C7C->unk104 -= ((dword_7B0CC0->unk384 / viewGetFov(dword_7B0CC0)) * ((1.0f / dword_4E8CEC) * dword_7B0CBC) * dword_4E794C * stick[1]);
    dword_7B0C7C->unk104 = sub_153F90(dword_7B0C7C->unk104, -35.0f, 0.0f);
    dword_7B0C7C->unk100 -= (dword_7B0CC0->unk384 / viewGetFov(dword_7B0CC0)) * ((1.0f / dword_4E8CEC) * dword_7B0CBC) * dword_4E794C * stick[0];
    dword_7B0C7C->unk100 = sub_153F90(dword_7B0C7C->unk100, node->heading - 20.0f, node->heading + 20.0f);
}

/* the sound of a body that rolls: volume and pitch by its speed */
void sub_22B300(Prop *prop)
{
    float speed = (float)sqrt(prop->velocity.x * prop->velocity.x + prop->velocity.y * prop->velocity.y + prop->velocity.z * prop->velocity.z)
        * dword_4E8CEC;
    int flags = sub_1679A0(prop->body) ? 1 : 5;

    speed *= 1.0f / 7.0f;
    speed = MAX(0.0f, MIN(1.0f, speed));
    approachValue(&prop->unk0E0, speed, 0.05f);
    if (sub_468A0(&prop->sound22C, &prop->pos, 3452, prop->unk0E0 * 1.5f - 0.1f, 50.0f, prop->unk0E0 * 0.75f + 0.5f, flags))
        prop->flags018 |= 0x40;
}

void sub_22B410(int *a, float *b, float *c)
{
    *a = dword_75CC98->unk08;
    *b = (float)dword_75CC98->unk04;
    *c = (float)dword_75CC98->unk00;
}

/* a prop that is carried is shot: the one who carries it loses it */
void sub_22AAC0(Damage *hit)
{
    Prop *prop = hit->target;

    sub_1129B0(prop);
    prop->flags &= ~0x4000061;
    prop->unk0B4 = 0.0f;
    prop->unk0B8 = 0.0f;
    prop->unk0BC = 0.0f;
    if (hit->attacker) {
        dword_75CC94->numHit++;
        dword_75CC94->lastPos.x = prop->pos.x;
        dword_75CC94->lastPos.y = prop->pos.y;
        dword_75CC94->lastPos.z = prop->pos.z;
        if (dword_75CC94->quick > 0.0f)
            dword_75CC94->numQuick++;
        dword_75CC94->quick = 2.0f;
        if (hit->attacker->player)
            statAdd(68, hit->attacker->player->num, 1.0f);
    }
    if (prop->parent) {
        sub_5F460(prop->parent->prop, 38, 0.333f, randomFloat() * 0.2f + 1.5f);
        prop->parent->prop->unk20C = 0;
        prop->parent = 0;
        prop->unk128 = 0;
        prop->node = -1;
    }
    prop->obj->shownParts = 2;
    soundPlayAt(3451, &dword_7B0C7C->prop->pos);
}

/* a carried prop falls out of the hands of its carrier, along with his speed */
static void sub_22AC30(Prop *carrier, Prop *prop)
{
    int i;

    for (i = 0; i < 10; i++) {
        if (!dword_75CC94->unk68[i]) {
            Vec3 way;

            dword_75CC94->unk68[i] = (int)prop;
            prop->pos.x = prop->parent->prop->pos.x + prop->unk248.x;
            prop->pos.y = prop->parent->prop->pos.y + prop->unk248.y;
            prop->pos.z = prop->parent->prop->pos.z + prop->unk248.z;
            prop->unk0C0 = 0.0f;
            prop->heading = 0.0f;
            prop->unk0C8 = 0.0f;
            prop->parent = 0;
            prop->unk128 = 0;
            prop->node = -1;
            prop->unk032 = 2;
            prop->flags &= ~0x40000000;
            prop->state = 1;
            carrier->unk20C = 0;
            way.x = 0.0f;
            way.y = 0.0f;
            way.z = 1.0f;
            matTransformPoint(carrier->matrix, &way);
            prop->unk0B4 = way.x * 2.0f;
            prop->unk0B8 = way.y * 2.0f;
            prop->unk0BC = way.z * 2.0f;
            return;
        }
    }
}

/* a character that carries something is hit */
void sub_22AD60(Damage *hit)
{
    Prop *prop = hit->target;
    Prop *carried = prop->unk20C;
    Chr *chr = prop->chr;

    if (carried && carried->parent) {
        sub_22AC30(prop, carried);
        dword_75CC94->numShot++;
        dword_75CC94->lastPos.x = chr->unkBB4.x;
        dword_75CC94->lastPos.y = chr->unkBB4.y;
        dword_75CC94->lastPos.z = chr->unkBB4.z;
    }
    sub_5F460(prop, 38, 0.333f, randomFloat() * 0.2f + 1.5f);
    sub_BC470(hit);
}

/* a character that waits takes one of the free props into its hands and sets out */
void sub_22AE00(void)
{
    Prop *prop = 0;
    Prop *carried = 0;
    Chr *chr = 0;
    int i;

    for (i = g_numPlayers; i < dword_74C37C; i++) {
        chr = dword_7A3580[i];
        if (chr->type48 == 93 && chr->state == 0) {
            prop = chr->prop;
            break;
        }
    }
    for (i = 0; i < 10; i++) {
        if (dword_75CC94->carried[i] && !(dword_75CC94->carried[i]->flags & 1)) {
            carried = dword_75CC94->carried[i];
            break;
        }
    }
    if (prop && carried) {
        sub_9E720(prop, sub_22AD60);
        sub_9E720(carried, sub_22AAC0);
        carried->flags |= 0x4000061;
        prop->flags |= 0x4000061;
        prop->room |= 0xFFFF;
        carried->room |= 0xFFFF;
        carried->parent = prop->obj;
        carried->node = S32(prop->obj->bones, 0x30);
        prop->unk20C = carried;
        carried->unk134[0] = carried->unk1C0.x - 0.1f;
        carried->unk134[1] = carried->unk1C0.y - 0.2f;
        carried->unk134[2] = 0.2f;
        carried->obj->shownParts = 1;
        if (chr->state != 4)
            chr->nextState = 4;
    }
}

/* start of the mode in which characters carry things: ten of them, hidden */
void sub_22AF40(void)
{
    BurnState *state = dword_75CC94;
    Vec3 rot, pos;
    int i;

    memset(state, 0, sizeof(BurnState));
    memset(state->unk68, 0, sizeof(state->unk68));
    state->unk3C = 7.0f;
    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = 0.0f;
    rot.x = 0.0f;
    rot.y = 0.0f;
    rot.z = 0.0f;
    for (i = 0; i < 10; i++) {
        Prop *prop = propCreate(277, &pos, &rot, 0, 0);

        if (prop) {
            prop->flags = prop->flags & ~0x4000061 | 0x10;
            dword_75CC94->carried[i] = prop;
            prop->obj->shownParts = 1;
        }
    }
    for (i = g_numPlayers; i < dword_74C37C; i++) {
        Chr *chr = dword_7A3580[i];

        chr->prop->flags &= ~0x61;
        if (chr->type48 == 93 && chr->state != 0)
            chr->nextState = 0;
    }
    dword_75C158 = 0;
}

/* start of the race */
void sub_22B050(void)
{
    memset(dword_75CC98, 0, sizeof(RaceState));
    dword_75CC98->camera.type = 4;
    dword_75CC98->unk08 = 1;
    sub_451F0(0);
    dword_75CC98->dir.x = -0.36f;
    dword_75CC98->dir.y = 0.01f;
    dword_75CC98->dir.z = -0.93f;
}

void sub_22B0C0(void)
{
    dword_75CC98 = memAlloc(ALIGN16(sizeof(RaceState)), 1);
    sub_A5E40(273);
    sub_A5E40(274);
    sub_A5E40(275);
    sub_A5E40(276);
    sub_45590(3453);
    sub_45590(3452);
    sub_45590(3454);
    sub_45590(3455);
    sub_45590(5667);
}

void sub_22B130(Prop *prop)
{
    dword_75CC98->camera.pos.x = prop->pos.x;
    dword_75CC98->camera.pos.y = prop->pos.y;
    dword_75CC98->camera.pos.z = prop->pos.z;
    dword_75CC98->camera.pos.z += 2.5f;
    dword_75CC98->camera.pos.y += 1.0f;
}

static __inline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

static __inline float distanceTo(float x, float y, float z, Prop *prop)
{
    float dx = x - prop->pos.x;
    float dy = y - prop->pos.y;
    float dz = z - prop->pos.z;
    return mathSqrt(dz * dz + dy * dy + dx * dx);
}

/* the first round: the balls, the pins and the marker */
void sub_22B450(void)
{
    Vec3 zero, rot, start, at;
    int i;

    zero.x = 0.0f;
    zero.y = 0.0f;
    zero.z = 0.0f;
    rot.x = 0.0f;
    rot.y = 201.0f;
    rot.z = 0.0f;
    start.x = 78.67f;
    start.y = 0.0f;
    start.z = 161.96f;
    at.x = 78.67f;
    at.y = 0.0f;
    at.z = 161.96f;
    dword_75CC98->unk6C = 1;
    playerSetState(dword_7B0C7C, 0x20000);
    sub_C9F60((dword_7E71C8->x0 + dword_7A6140) + dword_4E68F4 * 20.0f, (dword_7E71C8->y1 - dword_7A614C) - dword_4E68F8 * 220.0f);
    at.y += 0.01f;
    dword_75CC98->marker = propCreate(275, &at, &rot, 0, 0);
    dword_75CC98->marker->flags &= ~1;
    for (i = 0; i < 3; i++) {
        dword_75CC98->balls[i] = propCreate(273, &zero, &rot, 0, 0);
        dword_75CC98->balls[i]->body = sub_16C170(dword_75CC98->balls[i], 1);
        dword_75CC98->balls[i]->flags &= ~0x61;
        sub_172760(dword_75CC98->balls[i]->body, dword_75CC98->balls[i], 24, -1, 0x800100);
        sub_A5CE0(dword_75CC98->balls[i], 3, sub_22B300);
    }
    dword_75CC98->balls[0]->flags |= 0x61;
    dword_75CC98->balls[0]->pos.x = start.x;
    dword_75CC98->balls[0]->pos.y = start.y;
    dword_75CC98->balls[0]->pos.z = start.z;
    sub_167CA0(dword_75CC98->balls[0]->body, &start.x);
    dword_75F6EC = 0;
    for (i = 0; i < 6; i++) {
        Vec3 at;

        at.x = 0.0f;
        at.y = 0.0f;
        at.z = 0.0f;
        if (i < dword_50FEB8[0].count) {
            at.x = dword_50FEB8[0].pins[i].x + 46.35f;
            at.y = dword_50FEB8[0].pins[i].y;
            at.z = dword_50FEB8[0].pins[i].z + 80.0f;
        }
        dword_75CC98->props44[i] = propCreate(274, &at, &rot, 0, 0);
        dword_75CC98->props44[i]->body = sub_16C170(dword_75CC98->props44[i], 1);
        sub_172760(dword_75CC98->props44[i]->body, dword_75CC98->props44[i], 24, -1, 0x800100);
        sub_167880(dword_75CC98->props44[i]->body);
        dword_75CC98->props44[i]->flags |= 0x10;
        dword_75CC98->props44[i]->flags &= ~0x61;
    }
    for (i = 0; i < dword_50FEB8[0].count; i++)
        dword_75CC98->props44[i]->flags |= 0x61;
    dword_75CC98->numPins = dword_50FEB8[0].count;
}

/* points for how close a prop landed to a fixed spot. */
int sub_22B7D0(Prop *prop)
{
    int points = 0;
    float distance = absf(distanceTo(46.35f, 0.0f, 80.0f, prop));
    if (distance < 1.33f)
        points = 500;
    else if (distance < 2.66f)
        points = 400;
    else if (distance < 4.0f)
        points = 200;
    else if (distance < 5.33f)
        points = 100;
    else if (distance < 10.66f)
        points = 50;
    else if (distance < 16.0f)
        points = 20;
    else if (distance < 20.0f)
        points = 10;
    return points;
}

/* the points of all balls thrown so far */
int sub_22B8B0(void)
{
    int i;
    dword_75CC98->unk0C = 0;
    if (!dword_75CC98->unk6C) {
        dword_75C360[dword_7B0C7C->controller] = 0;
        dword_75C984 = 0;
        return 0;
    }
    for (i = 0; i <= dword_75CC98->laps; i++) {
        if (i < 3)
            dword_75CC98->unk0C += sub_22B7D0(dword_75CC98->balls[i]);
    }
    dword_75C360[dword_7B0C7C->controller] = dword_75CC98->unk14 + dword_75CC98->unk0C;
    dword_75C984 = dword_75C360[dword_7B0C7C->controller];
    return dword_75CC98->unk0C + dword_75CC98->unk14;
}

int sub_22B960(void)
{
    int total = 0;
    int i;
    if (!dword_75CC98->unk6C)
        return 0;
    for (i = 0; i < dword_50FEB8[dword_75CC98->unk2C].count; i++)
        total += sub_22B7D0(dword_75CC98->props44[i]);
    return total;
}

/* the round is over: the next one, or the end after five or when too few points were made; a guess */
void sub_22B9A0(void)
{
    Vec3 zero, rot, start;
    int i;

    zero.x = 0.0f;
    zero.y = 0.0f;
    zero.z = 0.0f;
    rot.x = 0.0f;
    rot.y = 201.0f;
    rot.z = 0.0f;
    start.x = 78.67f;
    start.y = 0.0f;
    start.z = 161.96f;
    dword_75CC98->unk14 += dword_75CC98->unk0C;
    if (dword_75CC98->unk2C + 1 < 5 && dword_75CC98->unk0C > sub_22B960()) {
        dword_75CC98->unk2C++;
        sub_12D350(dword_7B0C7C->controller, 11, strFormat(sub_3D7B0(1738), dword_75CC98->unk2C + 1), 0.0f);
        for (i = 0; i < 3; i++) {
            if (dword_75CC98->balls[i])
                propFree(dword_75CC98->balls[i]);
            dword_75CC98->balls[i] = propCreate(273, &zero, &rot, 0, 0);
            dword_75CC98->balls[i]->body = sub_16C170(dword_75CC98->balls[i], 1);
            sub_172760(dword_75CC98->balls[i]->body, dword_75CC98->balls[i], 24, -1, 0x800100);
            dword_75CC98->balls[i]->flags |= 0x10;
            dword_75CC98->balls[i]->flags &= ~0x61;
            sub_A5CE0(dword_75CC98->balls[i], 3, sub_22B300);
        }
        dword_75CC98->balls[0]->flags |= 0x61;
        dword_75CC98->balls[0]->pos.x = start.x;
        dword_75CC98->balls[0]->pos.y = start.y;
        dword_75CC98->balls[0]->pos.z = start.z;
        sub_167CA0(dword_75CC98->balls[0]->body, &start.x);
        for (i = 0; i < 6; i++) {
            Vec3 at;

            at.x = 0.0f;
            at.y = 0.0f;
            at.z = 0.0f;
            if (dword_75CC98->props44[i])
                propFree(dword_75CC98->props44[i]);
            if (i < dword_50FEB8[dword_75CC98->unk2C].count) {
                at.x = dword_50FEB8[dword_75CC98->unk2C].pins[i].x + 46.35f;
                at.y = dword_50FEB8[dword_75CC98->unk2C].pins[i].y;
                at.z = dword_50FEB8[dword_75CC98->unk2C].pins[i].z + 80.0f;
            }
            dword_75CC98->props44[i] = propCreate(274, &at, &rot, 0, 0);
            dword_75CC98->props44[i]->body = sub_16C170(dword_75CC98->props44[i], 1);
            sub_172760(dword_75CC98->props44[i]->body, dword_75CC98->props44[i], 24, -1, 0x800100);
            sub_167880(dword_75CC98->props44[i]->body);
            dword_75CC98->props44[i]->flags |= 0x10;
            dword_75CC98->props44[i]->flags &= ~0x61;
        }
        for (i = 0; i < dword_50FEB8[dword_75CC98->unk2C].count; i++)
            dword_75CC98->props44[i]->flags |= 0x61;
        dword_75CC98->numPins = dword_50FEB8[dword_75CC98->unk2C].count;
    } else {
        dword_75CC98->unk30 = 1;
        for (i = 0; i < 3; i++) {
            dword_75CC98->balls[i]->pos.x = zero.x;
            dword_75CC98->balls[i]->pos.y = zero.y;
            dword_75CC98->balls[i]->pos.z = zero.z;
            sub_167CA0(dword_75CC98->balls[i]->body, &zero.x);
            dword_75CC98->balls[i]->flags &= ~0x61;
        }
    }
}

int sub_22B950(void)
{
    return dword_75CC98->unk0C;
}

int sub_22BDB0(void)
{
    return dword_75CC98->unk2C;
}

int sub_22BDC0(void)
{
    return 3 - dword_75CC98->laps;
}

int sub_22BDE0(void)
{
    return dword_75CC98->unk30;
}

void sub_22BDF0(int model, Vec3 *pos)
{
    if (model == 251) {
        dword_75C984 += 100;
        sub_13BF40(pos, 100);
    } else {
        dword_75C984 += 25;
        sub_13BF40(pos, 25);
    }
}

void sub_22BE30(void)
{
    int i;

    for (i = 0; i < 2; i++)
        sub_A5E40(dword_51034C[i]);
    sub_A5E40(251);
}

/* the box of every net; 0 when one is not drawn yet */
int sub_22BE70(void)
{
    Prop *list[10];
    int i;

    dword_75CC9C->numNets = propGroupList('BNET', list, 10);
    for (i = 0; i < dword_75CC9C->numNets; i++) {
        Vec3 a, b;

        if (!list[i]->obj->mtx)
            return 0;
        sub_A5720(&a, list[i], 0, 1);
        sub_A5720(&b, list[i], 0, 0);
        dword_75CC9C->nets[i].box[0] = MIN(a.x, b.x);
        dword_75CC9C->nets[i].box[3] = MAX(a.x, b.x);
        dword_75CC9C->nets[i].box[1] = MIN(a.y, b.y);
        dword_75CC9C->nets[i].box[4] = MAX(a.y, b.y);
        dword_75CC9C->nets[i].box[2] = MIN(a.z, b.z);
        dword_75CC9C->nets[i].box[5] = MAX(a.z, b.z);
        dword_75CC9C->nets[i].prop = list[i];
    }
    dword_75CC9C->updates++;
    return 1;
}

/* the net a ball went through on its way, or -1 */
static int sub_22BFC0(Vec3 *to, Vec3 *from, float radius)
{
    Vec3 d;
    MovingBall ball;
    int i;

    d.x = from->x - to->x;
    d.y = from->y - to->y;
    d.z = from->z - to->z;
    sub_4A800(&ball, to, &d, radius);
    for (i = 0; i < dword_75CC9C->numNets; i++)
        if (sub_4A210(&ball, (Vec3 *)dword_75CC9C->nets[i].box))
            return i;
    return -1;
}

/* the balls, every tick: points for each that goes through a net, by where the net is */
void sub_22C060(void)
{
    Prop *list[25];
    int count = propGroupList('BALL', list, 25);
    Prop *lift = (Prop *)sub_AEB80('INTL');
    int i;

    if (dword_7DE30C != 5 && !sub_AEBC0(lift))
        sub_AF010(lift);
    if (dword_75CC9C->updates < 5) {
        sub_22BE70();
        for (i = 0; i < count; i++) {
            Prop *ball = list[i];

            if (ball && ball->body && sub_1679A0(ball->body))
                sub_167880(ball->body);
        }
    }
    if (count == 0 || lift->pos.y < 41.0f)
        dword_75CC9C->over = 1;
    for (i = 0; i < count; i++) {
        Prop *ball = list[i];

        if (!ball)
            continue;
        if (ball->pos.y < 40.81f) {
            Vec3 down;

            down.x = 0.0f;
            down.y = -1.0f;
            down.z = 0.0f;
            sub_EFBD0(34, -1, &ball->pos, &down, 0, ball, 0.0f, 1);
            bodyClearFlags(ball->body, 0x4000000);
            propFree(ball);
        } else {
            int n = sub_22BFC0(&ball->pos, &ball->unk0A8, ball->unk1C0.y * 0.5f);

            if (n != -1) {
                Prop *net = dword_75CC9C->nets[n].prop;
                float score;
                int points;

                if (net->unk0C8 != 0.0f)
                    points = 10;
                else if (net->pos.x > -105.0f)
                    points = 20;
                else if (net->pos.x < -140.0f)
                    points = 100;
                else
                    points = 50;
                if (dword_7B0C7C->unk0AC > net->pos.y)
                    points /= 2;
                score = (float)points;
                if (score <= 0.0f)
                    score = 1.0f;
                dword_75C984 = (int)(dword_75C984 + score);
                sub_46A00(3458, 0.1f, 0.96f, 1.04f);
                if (dword_7DE470 == 18) {
                    Vec3 down;

                    down.x = 0.0f;
                    down.y = -1.0f;
                    down.z = 0.0f;
                    sub_13BF40(&ball->pos, score);
                    sub_EFBD0(34, -1, &ball->pos, &down, 0, ball, 0.0f, 1);
                    bodyClearFlags(ball->body, 0x4000000);
                    propFree(ball);
                    continue;
                }
            }
            ball->unk0A8.x = ball->pos.x;
            ball->unk0A8.y = ball->pos.y;
            ball->unk0A8.z = ball->pos.z;
            if (!ball->body)
                propFree(ball);
        }
    }
}

int sub_22BE60(void)
{
    return dword_75CC9C->over;
}

PlayerView *sub_22C340(void)
{
    if ((g_gameFlags & 0x40) && dword_7DE470 == 19)
        return dword_75CCA0->second;
    return 0;
}

int sub_22C360(void)
{
    Prop *a = propFindByName('SPRG');
    Prop *b = propFindByName('SPR2');

    if (a->health <= 0.0f && b->health <= 0.0f)
        return 1;
    return 0;
}

void sub_22C3A0(Prop *prop, Chr *chr)
{
    if (prop->name == 'SPRG')
        sub_12D6B0(dword_7B0C7C->controller, sub_3D7B0(5706), chr->index, 0, 0);
    else
        sub_12D760(dword_7B0C7C->controller, sub_3D7B0(5706), chr->index, 0, 0);
}

/* chooses the gun a character goes for: one of the two that still work */
Prop *sub_22C410(Chr *chr)
{
    Prop *a = propFindByName('SPRG');
    Prop *b = propFindByName('SPR2');
    int n;

    if (chr->target) {
        if (chr->target == a && a->health <= 0.0f)
            chr->target = 0;
        else if (chr->target == b && b->health <= 0.0f)
            chr->target = 0;
    }
    if (chr->target && (chr->target == a || chr->target == b))
        return chr->target;
    if (a->health <= 0.0f && b->health <= 0.0f)
        return 0;
    if (a->health <= 0.0f)
        n = (int)(randomFloat() + 0.5f) + 2;
    else if (b->health <= 0.0f)
        n = (int)(randomFloat() + 0.5f);
    else
        n = (int)(randomFloat() * 3.0f + 0.5f);
    if (n < 2) {
        chr->target = a;
        chr->unk9DC = 'SPRG';
    } else {
        chr->target = b;
        chr->unk9DC = 'SPR2';
    }
    if (sub_9CC40(dword_5104EC[n]) < 0)
        chr->unk684 = g_players[0].prop->chr->node;
    else
        chr->unk684 = sub_9CC40(dword_5104EC[n]);
    chr->unk9A8 = chr->unk9AC = 0;
    return chr->target;
}

/* one of the characters that wait is woken */
void sub_22C5A0(void)
{
    int i;

    for (i = g_numPlayers; i < dword_74C37C; i++) {
        Chr *chr = dword_7A3580[i];

        if (chr->type48 == 78 && ((byte_7DE455 == 10 ? chr->flags10 : chr->flags18) & 0x10000000) && chr->state == 1) {
            if (chr->prop) {
                chr->prop->health = 0.1f;
                if (chr->state != 2)
                    chr->nextState = 2;
                dword_75CCA0->woken++;
            }
            return;
        }
    }
}

/* the waves, every tick: at the first the player gets the two guns, each with a view of its own; then characters wake one after the
   other until the wave is complete, and the next wave comes when none of them is left */
void sub_22C640(void)
{
    float dt = 1.0f / dword_4E8CEC;
    int i, count, alive;
    float time;

    dt *= dword_4E794C;
    alive = 0;
    if (!dword_75CCA0->started) {
        Unit *unit = propDataByName('SPRG');
        Chr *chr = dword_7B0C7C->prop->chr;

        playerSetState(dword_7B0C7C, 0x10000);
        dword_7B0C7C->flags |= 0x80;
        sub_243AE0(unit);
        if (dword_7B0C7C->view)
            sub_CBCF0(dword_7B0C7C->view, 2, unit->prop);
        if (chr->unk094 == chr->unk098)
            chr->unk098 = chr->unk094;
        chr->unk094 = 0;
        if (dword_7B0C7C->view) {
            UnitDef *def = sub_242C00(unit->type);
            float fov = def->fov > 0.0f ? def->fov : viewGetFov(dword_7B0CC0);

            dword_7B0C7C->view->unk388 = fov;
            dword_7B0C7C->view->unk384 = fov;
        }
        chr->unkC14 = unit->prop;
        unit->prop->maxHealth = 14.0f;
        unit->prop->health = 14.0f;
        unit->prop->unk268 = messageAlloc();
        sub_12C830(unit->prop->unk268, unit->prop);
        unit->unkD8 = dword_7B0C7C->prop;
        unit->unkDC = 0.0f;
        unit->prop->flags |= 0x4000000;
        dword_75CCA0->second = sub_CCA10(0);
        if (dword_75CCA0->second) {
            Unit *unit = propDataByName('SPR2');
            Chr *chr = dword_7B0C7C->prop->chr;
            UnitDef *def = sub_242C00(unit->type);
            float fov = def->fov > 0.0f ? def->fov : viewGetFov(dword_7B0CC0);
            float depth = dword_4D1920 + 8355841.0f;

            sub_55E40(&dword_75CCA0->second->camera, depth, 0.0f - depth, 256.0f);
            sub_55D90(&dword_75CCA0->second->camera, (dword_4E8CF0 - 1) / 2 + 1, 0, dword_4E8CF0 - 1, dword_4E8CF4 - 1);
            sub_243AE0(unit);
            sub_CBCF0(dword_75CCA0->second, 2, unit->prop);
            dword_75CCA0->second->unk388 = fov;
            dword_75CCA0->second->unk384 = fov;
            chr->unkC18 = unit->prop;
            unit->prop->maxHealth = 14.0f;
            unit->prop->health = 14.0f;
            unit->prop->unk268 = messageAlloc();
            sub_12C830(unit->prop->unk268, unit->prop);
            unit->unkD8 = dword_7B0C7C->prop;
            unit->unkDC = 0.0f;
            unit->prop->flags |= 0x4000000;
        }
        for (i = g_numPlayers; i < dword_74C37C; i++)
            if (dword_7A3580[i]->type48 == 78)
                dword_7A3580[i]->state = 1;
        dword_75CCA0->started = 1;
    }
    for (i = g_numPlayers; i < dword_74C37C; i++) {
        Chr *chr = dword_7A3580[i];

        if (chr->type48 == 78 && !(((byte_7DE455 == 10 ? chr->flags10 : chr->flags18) & 0x10000000) && chr->state == 1)) {
            alive++;
            if (chr->prop->health <= 0.0f && !((byte_7DE455 == 10 ? chr->flags10 : chr->flags18) & 1)) {
                dword_75C984 += 25;
                if (chr->state != 1)
                    chr->nextState = 1;
            }
        }
    }
    if (dword_75CCA0->wave >= 4) {
        count = dword_5104FC[3].count + (dword_75CCA0->wave - 4) * 3;
        time = 3.0f;
    } else {
        count = dword_5104FC[dword_75CCA0->wave].count;
        time = dword_5104FC[dword_75CCA0->wave].time;
    }
    dword_75CCA0->timer -= dt;
    if (dword_75CCA0->timer <= 0.0f && dword_75CCA0->woken < count) {
        sub_22C5A0();
        dword_75CCA0->timer = time;
    } else if (dword_75CCA0->woken >= count && alive == 0) {
        SoundRequest sound;

        sub_12D350(dword_7B0C7C->controller, 11, strFormat(sub_3D7B0(1755), dword_75CCA0->wave + 1), 0.0f);
        sub_45390(&sound);
        sound.id = 3433;
        sub_45820(&sound);
        dword_75CCA0->wave++;
        sub_12D350(dword_7B0C7C->controller, 11, strFormat(sub_3D7B0(1756), dword_75CCA0->wave + 1), 0.0f);
        dword_75CCA0->woken = 0;
    }
}

int sub_22CB50(void)
{
    return dword_75C984;
}

int sub_22CB60(void)
{
    return dword_75C974;
}

int gameModeGet(void)
{
    return dword_7DE470;
}

/* a value of a challenge as text, by its kind */
void sub_22CB70(char *dst, int value, int kind)
{
    switch (kind) {
    case 1:
        sub_656A0(dst, value, 0, 2);
        break;
    case 2:
        sub_65040(dst, value);
        break;
    case 3:
        sprintf(dst, "%d %s", value, sub_3D7B0(1712));
        break;
    case 4:
        sprintf(dst, "%s %.1f%%", sub_3D7B0(1713), (value * (1.0f / 65536.0f)) * 100.0f);
        break;
    case 7:
        sprintf(dst, "%d", (int)(value * (1.0f / 65536.0f)));
        break;
    case 8:
        sprintf(dst, "%d %s", value, sub_3D7B0(1725));
        break;
    case 11:
        sprintf(dst, "%d %s", value, sub_3D7B0(1722));
        break;
    case 10:
        sprintf(dst, "%d %s", value, sub_3D7B0(1723));
        break;
    case 9:
        sprintf(dst, "%d %s", value, sub_3D7B0(1724));
        break;
    case 14:
        sprintf(dst, "%d %s", value, sub_3D7B0(value == 1 ? 1734 : 1733));
        break;
    case 16:
        sprintf(dst, "%d %s", value, sub_3D7B0(1736));
        break;
    case 12:
        sprintf(dst, "%d %s", value, sub_3D7B0(1721));
        break;
    case 5:
    case 13:
        sprintf(dst, "%d %s", value, sub_3D7B0(value == 1 ? 1731 : 1730));
        break;
    default:
        sprintf(dst, "%d", value);
        break;
    }
}

/* load and allocate for the mode of the challenge */
void sub_22CD30(void)
{
    dword_75CC90 = 0;
    if (g_gameFlags & 0x40) {
        switch (dword_7DE470) {
        case 12:
        case 13:
        case 14:
            sub_45590(3376);
            sub_45590(5104);
            sub_45590(5105);
            sub_45590(5106);
            sub_45590(5107);
            sub_45590(5108);
            sub_45590(5109);
            sub_45590(129);
            break;
        case 0:
        case 1:
        case 2:
            sub_228B60();
            break;
        case 3:
        case 4:
        case 5:
            sub_228F60();
            break;
        case 6:
        case 7:
        case 8:
            sub_229400();
            break;
        case 15:
        case 16:
            dword_75CC94 = memAlloc(ALIGN16(sizeof(BurnState)), 1);
            sub_A5E40(277);
            break;
        case 17:
            sub_22B0C0();
            break;
        case 18:
            dword_75CC9C = memAlloc(ALIGN16(sizeof(NetState)), 1);
            sub_45590(3458);
            break;
        case 19:
            dword_75CCA0 = memAlloc(ALIGN16(sizeof(WaveState)), 1);
            break;
        case 20:
            sub_22BE30();
            break;
        }
    }
}

/* the same for every mode, then the textures */
void sub_22CE60(void)
{
    int flags = g_gameFlags;
    int mode = dword_7DE470;
    int i;

    g_gameFlags |= 0x40;
    for (i = 0; i < 21; i++) {
        dword_7DE470 = i;
        sub_22CD30();
    }
    g_gameFlags = flags;
    dword_7DE470 = mode;
    texLoadGroup(0x400000);
}

/* start of the mode of the challenge: its state */
void sub_22CEB0(void)
{
    TextOverlay *text;
    Vec3 pos;
    PathNode *node;

    dword_75C984 = 0;
    dword_75C974 = 0;
    dword_7DE45C |= 0x4000;
    dword_75C978 = 0;
    dword_75C980 = 0;
    dword_75C360[0] = 0;
    dword_75C368[0] = 0;
    dword_75C360[1] = 0;
    dword_75C368[1] = 0;
    switch (dword_7DE470) {
    case 0:
    case 1:
    case 2:
        memset(dword_75CC88, 0, sizeof(HordeState));
        break;
    case 3:
    case 4:
    case 5:
        sub_228FB0();
        break;
    case 6:
    case 7:
    case 8:
        sub_229480();
        break;
    case 12:
        node = pathGetNode(sub_9CC40(1001));
        pos.x = node->pos.x;
        pos.y = node->pos.y + 3.5f;
        pos.z = node->pos.z;
        text = sub_341850(3, &pos.x, node->heading, 32, 15.0f);
        sub_3445E0(text, 0.0f);
        break;
    case 13:
        node = pathGetNode(sub_9CC40(1002));
        pos.x = node->pos.x;
        pos.y = node->pos.y + 3.5f;
        pos.z = node->pos.z;
        text = sub_341850(3, &pos.x, node->heading, 18, 15.0f);
        sub_3445E0(text, 0.0f);
        break;
    case 14:
        node = pathGetNode(sub_9CC40(1024));
        pos.x = node->pos.x;
        pos.y = node->pos.y + 3.5f;
        pos.z = node->pos.z;
        text = sub_341850(3, &pos.x, node->heading, 1, 15.0f);
        sub_3445E0(text, 0.0f);
        break;
    case 15:
        sub_22A160();
        break;
    case 16:
        sub_22AF40();
        break;
    case 17:
        sub_22B050();
        break;
    case 18:
        memset(dword_75CC9C, 0, sizeof(NetState));
        break;
    case 19:
        memset(dword_75CCA0, 0, sizeof(WaveState));
        break;
    case 20:
        sub_1BFA60(g_players[0].prop->chr, 0);
        dword_75C970 = 0;
        dword_75C97C = 0;
        break;
    }
}

void sub_22D100(void)
{
    if (dword_7DE470 == 10)
        sub_229F20();
}

void sub_22D110(char **a, char **b, int n)
{
    *a = 0;
    *b = 0;
    if (unk_75C770[n][0])
        *a = unk_75C770[n];
    if (byte_75C370[dword_7B0C7C->controller][0][n * 255])
        *b = &byte_75C370[dword_7B0C7C->controller][0][n * 255];
}

/* the two results of the current challenge, as names and as numbers */
void sub_22D170(void)
{
    int i;

    for (i = 0; i < 2; i++) {
        unk_75C770[i][0] = 0;
        byte_75C370[dword_7B0C7C->controller][i][0] = 0;
        switch (dword_7DE470) {
        case 0:
        case 1:
        case 2:
            strcpy(unk_75C770[i], sub_3D7B0(i ? 1758 : 1759));
            sprintf(byte_75C370[dword_7B0C7C->controller][i], "%d", dword_75C360[dword_7B0C7C->controller]);
            break;
        case 3:
        case 4:
        case 5:
            strcpy(unk_75C770[i], sub_3D7B0(i ? 1758 : 1759));
            sprintf(byte_75C370[dword_7B0C7C->controller][i], "%d", dword_75C360[dword_7B0C7C->controller]);
            break;
        case 6:
        case 7:
        case 8:
            strcpy(unk_75C770[i], sub_3D7B0(1736));
            sprintf(byte_75C370[dword_7B0C7C->controller][i], "%d", dword_75C360[dword_7B0C7C->controller]);
            break;
        case 11:
            strcpy(unk_75C770[i], sub_3D7B0(i ? 1717 : 1718));
            sprintf(byte_75C370[dword_7B0C7C->controller][i], "%d", dword_75C360[dword_7B0C7C->controller]);
            break;
        case 9:
            strcpy(unk_75C770[i], sub_3D7B0(i ? 1719 : 1720));
            sprintf(byte_75C370[dword_7B0C7C->controller][i], "%d", dword_75C360[dword_7B0C7C->controller]);
            break;
        case 10:
            strcpy(unk_75C770[i], sub_3D7B0(i ? 1715 : 1716));
            sprintf(byte_75C370[dword_7B0C7C->controller][i], "%d", dword_75C360[dword_7B0C7C->controller]);
            break;
        case 15:
            strcpy(unk_75C770[i], sub_3D7B0(i ? 1732 : 1733));
            sprintf(byte_75C370[dword_7B0C7C->controller][i], "%d", dword_75C360[dword_7B0C7C->controller]);
            break;
        case 16:
            strcpy(unk_75C770[i], sub_3D7B0(i ? 1758 : 1730));
            sprintf(byte_75C370[dword_7B0C7C->controller][i], "%d", dword_75C360[dword_7B0C7C->controller]);
            break;
        case 17:
            strcpy(unk_75C770[i], sub_3D7B0(1728));
            sprintf(byte_75C370[dword_7B0C7C->controller][i], "%d", dword_75C360[dword_7B0C7C->controller]);
            break;
        case 18:
        case 19:
        case 20:
            strcpy(unk_75C770[i], sub_3D7B0(i ? 1758 : 1730));
            sprintf(byte_75C370[dword_7B0C7C->controller][i], "%d", dword_75C360[dword_7B0C7C->controller]);
            break;
        }
    }
}

void sub_22D410(char **a, char **b)
{
    *a = 0;
    *b = 0;
    if (byte_75C988[0])
        *a = byte_75C988;
    if (byte_75CA88[dword_7B0C7C->controller][0])
        *b = byte_75CA88[dword_7B0C7C->controller];
}

void sub_22D460(char **a, char **b, char **c)
{
    *a = 0;
    *b = 0;
    *c = 0;
    if (byte_75C988[0])
        *a = byte_75C988;
    if (byte_75CA88[dword_7B0C7C->controller][0])
        *b = byte_75CA88[dword_7B0C7C->controller];
    if (byte_75C160[dword_7B0C7C->controller][0])
        *c = byte_75C160[dword_7B0C7C->controller];
}

/* ticks to tenths of a second and back: cuts them off there */
#define TICKS_TO_TENTHS(ticks) ((int)((float)(int)(((ticks) * 10.0f) / dword_4E8CEC) * dword_4E8CEC * 0.1f))

/* a value that a goal looks at, by its kind */
int sub_22D570(int kind, int arg)
{
    switch (kind) {
    case 0:
        return TICKS_TO_TENTHS(dword_75C368[dword_7B0C7C->controller]);
    case 1:
        return TICKS_TO_TENTHS(g_chrs[arg].unkA64);
    case 2:
        return g_chrs[arg].rank;
    case 3:
        return g_chrs[arg].rank;
    case 5:
        return sub_640C0(&g_chrs[arg]);
    case 6:
        return sub_64650(&g_chrs[arg]);
    case 11:
        return sub_646A0(&g_chrs[arg]);
    case 4:
        return (int)(g_chrs[arg].prop->health * 65536.0f);
    case 7:
        return sub_64160(g_chrs[arg].team);
    case 8:
        return sub_641C0(arg);
    case 9:
        return (unsigned int)(statGet(arg & 0xFFFF, (arg >> 16) & 0xFFFF) * 65536.0f);
    case 10:
        return ((int (*)(void))arg)();
    case 12:
        return dword_7DE30C == 8;
    case 13:
        return (g_chrs[arg].fx.flags >> 2) & 1;
    case 14:
        return 0;
    }
    return 0;
}

int sub_22D790(ModeDef *def)
{
    int i;
    for (i = 0; i < def->numGoals; i++)
        if (def->goals[i].flags & 0x200)
            return 1;
    return 0;
}

/* lists the conditions of a mode with flag 0x200 with their amounts, or only measures: the height it takes */
int sub_22D7C0(ModeDef *def, Menu *menu, int unused, float *box, int y, int draw)
{
    unsigned int colour = ((unsigned int)(menu->alpha * 127.0f) & 0xFF) | 0x64646400;
    unsigned int edge = ((unsigned int)(menu->alpha * 35.0f) & 0xFF) | 0x5A144600;
    float right = box[2];
    char value[256], name[256];
    int i;

    for (i = 0; i < def->numGoals; i++) {
        ModeGoal *goal = &def->goals[i];

        if (goal->flags & 0x200) {
            char *space = g_language == 1 ? " " : "";         /* French puts one before a colon */

            switch (goal->unk02) {
            case 16:
                strcpy(name, strFormat("%s%s:", sub_3D7B0(1210), space));
                strcpy(value, strFormat("%d", goal->amount));
                break;
            case 2:
                strcpy(name, strFormat("%s%s:", sub_3D7B0(1211), space));
                sub_65040(value, goal->amount * dword_4E8CEC);
                break;
            case 13:
                strcpy(name, strFormat("%s%s:", sub_3D7B0(1212), space));
                strcpy(value, strFormat("%d", goal->amount));
                break;
            case 8:
                strcpy(name, strFormat("%s%s:", sub_3D7B0(1725), space));
                strcpy(value, strFormat("%d", goal->amount));
                break;
            case 11:
                strcpy(name, strFormat("%s%s:", sub_3D7B0(1722), space));
                strcpy(value, strFormat("%d", goal->amount));
                break;
            case 9:
                strcpy(name, strFormat("%s%s:", sub_3D7B0(1724), space));
                strcpy(value, strFormat("%d", goal->amount));
                break;
            case 10:
                strcpy(name, strFormat("%s%s:", sub_3D7B0(1723), space));
                strcpy(value, strFormat("%d", goal->amount));
                break;
            case 15:
                strcpy(name, strFormat("%s%s:", sub_3D7B0(1213), space));
                strcpy(value, strFormat("%d", goal->amount));
                break;
            case 14:
                strcpy(name, strFormat("%s%s:", sub_3D7B0(1733), space));
                strcpy(value, strFormat("%d", goal->amount));
                break;
            }
            if (draw) {
                float at = (float)y;

                sub_41E30(box[0] + 10.0f, at, name, colour, edge);
                sub_41E30(right - textWidth(value) - 10.0f, at, value, colour, edge);
            }
            y = (int)(textHeight(name) + y + 5.0f);
        }
    }
    return (int)((float)y - box[1]);
}

int goalCompare(int a, int b, int op)
{
    int result = 0;
    switch (op) {
    case 0: result = a < b; break;
    case 1: result = a <= b; break;
    case 2: result = a == b; break;
    case 3: result = a > b; break;
    case 5: result = a >= b; break;
    case 4: result = a >= b; break;
    }
    return result;
}

/* what the player's gun has, for the HUD; the second player's values lie in the common part of the record */
int sub_22DC60(int *out, int unused)
{
    if (dword_7DE470 == 6 || dword_7DE470 == 7 || dword_7DE470 == 8) {
        out[0] = GUN_PLAYER(dword_7B0C7C->num).unk0C;
        out[1] = GUN_PLAYER(dword_7B0C7C->num).unk14;
        out[2] = GUN_PLAYER(dword_7B0C7C->num).unk1C;
        return 1;
    }
    return 0;
}

int sub_22DCC0(ChrDef *def)
{
    switch (dword_7DE470) {
    case 0:
    case 1:
    case 2:
        return sub_228D90(def);
    case 4:
    case 15:
    case 18:
        return 0;
    case 17:
        return 1;
    }
    return 1;
}

/* a character died of this hit */
void sub_22DD10(Damage *hit)
{
    switch (dword_7DE470) {
    case 0:
    case 1:
    case 2:
        dword_75CC88->unk0C--;
        dword_75CC88->unk1C++;
        if (dword_7DE470 == 1 && (hit->attacker == dword_7B0C7C->prop || hit->weapon == dword_7B0C7C->prop)) {
            if (hit->position)
                sub_13BF40(hit->position, 50);
            dword_75CC88->score += 50;
            dword_75CC88->unk06 += 50;
            dword_75CC88->unk3C = 0;
        }
        break;
    case 11:
        sub_229C30();
        break;
    }
}

/* what a character leaves behind in this mode, -1 nothing special; a guess */
int sub_22DD90(Chr *chr)
{
    if (chr && chr->index < g_numPlayers)
        return -1;
    if (chr->def && ((char)chr->def->flags & 0x80))
        return -1;
    switch (dword_7DE470) {
    case 0:
    case 2:
    case 12:
    case 13:
    case 14:
        return 5;
    case 1:
        return 7;
    }
    return -1;
}

/* the path node of the step the player is at */
int sub_22DE00(void)
{
    switch (dword_7DE470) {
    case 8:
        return sub_9CC40(dword_50EA70[GUN_PLAYER(dword_7B0C7C->num).step].node);
    case 7:
        return sub_9CC40(dword_50E9F0[GUN_PLAYER(dword_7B0C7C->num).step].node);
    case 6:
        return sub_9CC40(dword_50E930[GUN_PLAYER(dword_7B0C7C->num).step].node);
    }
    return -1;
}

int sub_22DE90(void)
{
    return !sub_64D40() && dword_7DE470 >= 6 && dword_7DE470 <= 8;
}

int sub_22DEC0(void)
{
    switch (dword_7DE470) {
    case 0: case 1: case 2: case 3: case 4: case 5: case 6: case 7: case 8: case 9: case 10: case 11:
    case 15: case 16: case 18: case 19: case 20:
        return 1;
    }
    return 0;
}

int sub_22DF30(int **p)
{
    if (g_gameFlags & 0x40) {
        switch (dword_7DE470) {
        case 15:
            if (p[8] == (int *)3 || p[8] == (int *)2)
                return 1;
        case 10:
        case 11:
            return 0;
        case 16:
            if (p[8] == (int *)5 && p[0][131])
                return 1;
            return 0;
        }
    }
    return 1;
}

int sub_22DF10(int *p, int bit)
{
    if (p[40] & (1 << bit))
        return 1;
    return 0;
}

/* place and direction of the player's gun */
void sub_22DFA0(Vec3 *pos, float *heading, int unused)
{
    float yaw = 180.0f;
    float *mtx = GUN_PLAYER(dword_7B0C7C->num).gun->obj->mtx;

    pos->x = GUN_PLAYER(dword_7B0C7C->num).gun->pos.x;
    pos->y = GUN_PLAYER(dword_7B0C7C->num).gun->pos.y;
    pos->z = GUN_PLAYER(dword_7B0C7C->num).gun->pos.z;
    if (mtx)
        sub_153CD0((Vec3 *)(mtx + 8), 0, &yaw);
    *heading = yaw - 90.0f;
}

void sub_22E030(void)
{
    if (dword_7DE470 >= 6 && dword_7DE470 <= 8)
        sub_229840();
}

ModeDef *gameModeGetDef(int mode)
{
    return modeDef(mode);
}

ChallengeSet *sub_22E070(int mode)
{
    if (mode < 7)
        return &unk_5107E0[mode];
    return &unk_513B60[mode - 7];
}

ModeDef *gameModeGetCurrentDef(void)
{
    return modeDef(dword_7DE470);
}

/* the number of a prop among the things to defend, -1 when it is none of them */
static __inline int goalObjectOf(Prop *prop)
{
    int i;

    for (i = 0; i < 75; i++) {
        if (dword_75CC8C->objects[i].prop == prop)
            return i;
    }
    return -1;
}

/* count 9 follows count 8 of the attacker, one for each hit */
static __forceinline void countHit(Prop *attacker)
{
    if (attacker && attacker->kind == 8) {
        Chr *chr = attacker->chr;
        float old = statGet(9, chr->index);

        if (statGet(8, chr->index) > old)
            statAdd(9, chr->index, 1.0f);
    }
}

/* one of the things that should not be shot was shot */
void sub_22E5C0(Damage *hit)
{
    int i = goalObjectOf(hit->target);

    if (i >= 0) {
        soundPlayAt(3398, hit->position);
        if (dword_7DE470 == 4 || dword_7DE470 == 5) {
            dword_75CC8C->unk00 -= 100;
            sub_13BF40(hit->position, -100);
        } else if (dword_7DE470 == 3) {
            sub_13BF40(hit->position, -100);
        }
        sub_9E720(hit->target, 0);
        dword_75CC8C->objects[i].state = 4;
        countHit(hit->weapon);
    }
}

/* one of the others was shot: points. */
void sub_22E6E0(Damage *hit)
{
    DefendState *state = dword_75CC8C;
    int i = goalObjectOf(hit->target);

    if (i >= 0) {
        if (dword_7DE470 == 4) {
            int points = sub_229000(hit, i);

            state->unk00 += points;
            sub_13BF40(hit->position, points);
        } else if (dword_7DE470 == 3) {
            sub_13BF40(hit->position, dword_75CC8C->objects[i].unk24);
        } else if (dword_7DE470 == 5) {
            int points = sub_229000(hit, i);

            state->unk00 += points;
            sub_13BF40(hit->position, points);
        }
        sub_9E720(hit->target, 0);
        dword_75CC8C->objects[i].state = 4;
        countHit(hit->weapon);
    }
}

/* a character that carries something away was hit: it drops it, and the player gets five seconds */
void sub_22F7C0(Damage *hit)
{
    Prop *prop = hit->target;
    Prop *carried = prop->unk20C;
    Chr *chr = prop->chr;

    if (carried && carried->parent)
        sub_229DA0(prop, carried);
    if (sub_9CC40(chr->unk9DC) < 0)
        chr->unk684 = g_players->prop->chr->node;
    else
        chr->unk684 = sub_9CC40(chr->unk9DC);
    chr->unk9AC = 0;
    chr->unk9A8 = 0;
    sub_5F460(prop, 38, 0.333f, 1.5f);
    sub_BC470(hit);
    if (chr->state != 14) {
        addFiveSeconds();
        if (chr->state != 14)
            chr->nextState = 14;
    }
}

static __inline float lengthSq3(Vec3 *v)
{
    return v->z * v->z + v->y * v->y + v->x * v->x;
}

static __inline int playSound(int id, float volume)
{
    SoundRequest sound;

    sub_45390(&sound);
    sound.id = id;
    sound.unk14 = volume;
    return sub_45820(&sound);
}

/* modes 6 to 8: a player at his gun, the time of each of his three tries and whether he goes the wrong way.
   GunPlayer 0x24 is set for the last step, 0x28 and 0x2C are the seconds he went wrong and that he was told. */
void sub_22EFF0(void)
{
    GunPlayer *player = &GUN_PLAYER(dword_7B0C7C->num);
    Prop *gun = player->gun;
    int hits = sub_247C60(gun->body);
    int tries = 3 - player->unk00;
    Vec3 pos, offset, now, before;

    if (!dword_7B0C7C->num) {
        sub_468A0(&S32(dword_75CC90, 0x3C), 0, 3442, F32(dword_75CC90, 0x40), 50.0f, 1.0f, 0);
        approachValue(&F32(dword_75CC90, 0x40), -0.1f, (1.0f / dword_4E8CEC) * dword_4E794C * 0.75f);
    }
    if (tries < 3 && dword_7DE30C != 5 && g_huds[g_players[0].controller].weapon != 11)
        S32(player, 0x0C + tries * 8) += dword_4E7944;
    if (hits && !S32(player, 0x30)) {
        SoundRequest sound;
        int id = (unsigned int)((syncRand() * 2.3283064e-10f) * 3.0f + 0.5f) + 3447;

        sub_45390(&sound);
        sound.id = id;
        sub_45820(&sound);
    }
    S32(player, 0x30) = hits;
    if (sub_2299F0(gun)) {
        player->step++;
        playSound(3444, dword_7B0C7C->num ? 0.9f : 1.0f);
        if (S32(player, 0x24)) {
            SoundRequest last;
            int best = 0x7FFFFFFF;
            int i;

            S32(player, 0x24) = 0;
            player->unk00--;
            sub_45390(&last);
            last.id = 3441;
            sub_45820(&last);
            player->step = 0;
            for (i = 0; i < 3; i++) {
                if (S32(player, 0x0C + i * 8) > 0 && S32(player, 0x0C + i * 8) < best)
                    best = S32(player, 0x0C + i * 8);
            }
            if (best == 0x7FFFFFFF) {
                best = 0;
            } else if (best) {
                if ((float)best < challengeStatGet(10, dword_7B0C7C->num))
                    sub_12D350(dword_7B0C7C->controller, 3, strFormat("%s", sub_3D7B0(1754)), 0.0f);
            }
            challengeStatSet(10, dword_7B0C7C->num, (float)best);
        }
        if (player->step == dword_75CC90->numSteps - 1)
            S32(player, 0x24) = 1;
    }
    pos.x = gun->pos.x;
    pos.y = gun->pos.y;
    pos.z = gun->pos.z;
    sub_247B30(gun, &offset);
    before.x = gun->pos.x - offset.x;
    before.y = gun->pos.y - offset.y;
    before.z = gun->pos.z - offset.z;
    now.x = pos.x - dword_75CC90->steps[player->step].from.x;
    now.y = pos.y - dword_75CC90->steps[player->step].from.y;
    now.z = pos.z - dword_75CC90->steps[player->step].from.z;
    before.x -= dword_75CC90->steps[player->step].from.x;
    before.y -= dword_75CC90->steps[player->step].from.y;
    before.z -= dword_75CC90->steps[player->step].from.z;
    if (lengthSq3(&now) > lengthSq3(&before)) {
        F32(player, 0x28) += (1.0f / dword_4E8CEC) * dword_4E794C;
        if (F32(player, 0x28) >= 1.0f) {
            sub_12D350(dword_7B0C7C->controller, 1, sub_3D7B0(1711), 0.0f);
            F32(player, 0x28) = 0.0f;
            S32(player, 0x2C) = 1;
        }
        if (S32(player, 0x2C))
            F32(dword_75CC90, 0x40) = 1.0f;
    } else {
        F32(player, 0x28) = 0.0f;
        S32(player, 0x2C) = 0;
    }
}

/* the thing that a character carried was shot: he turns round */
static void sub_22F710(Damage *hit)
{
    Prop *prop = hit->target;

    hit->amount = 1.0f;
    sub_BD650(hit);
    if (prop->parent && prop->parent->prop) {
        Prop *carrier = prop->parent->prop;
        Chr *chr = carrier->chr;

        sub_5F460(carrier, 3069, 0.0f, 2.0f);
        if (sub_9CC40(chr->unk9DC) < 0)
            chr->unk684 = g_players->prop->chr->node;
        else
            chr->unk684 = sub_9CC40(chr->unk9DC);
        chr->unk9AC = 0;
        chr->unk9A8 = 0;
        if (chr->state != 14)
            chr->nextState = 14;
    }
}

/* let a waiting character carry the next free thing */
static void sub_22F8D0(int index)
{
    Chr *chr = dword_7A3580[index];
    Prop *person = 0;
    Prop *item = 0;
    int i;

    if (chr->type48 == 93 && !chr->state)
        person = chr->prop;
    for (i = 0; i < 4; i++) {
        if (dword_78CE90[i] && !(dword_78CE90[i]->flags & 1)) {
            item = dword_78CE90[i];
            break;
        }
    }
    if (person && item) {
        sub_9E690(person);
        sub_9E720(person, sub_22F7C0);
        sub_9E720(item, sub_22F710);
        item->flags |= 0x4000061;
        person->flags |= 0x4000061;
        person->room |= 0xFFFF;
        item->room |= 0xFFFF;
        item->parent = person->obj;
        item->node = S32(person->obj->bones, 0x30);
        person->unk20C = item;
        item->unk134[0] = 0.11f;
        item->unk134[1] = -0.02f;
        item->unk134[2] = 0.15f;
        item->unk134[3] = 34.0f;
        item->unk134[5] = 296.0f;
        item->obj->shownParts = 2;
        if (chr->state != 12)
            chr->nextState = 12;
    }
}

/* a prop falls; the ground below it is kept in unk218 */
static __forceinline float propFall(Prop *prop, float dt)
{
    float ground = sub_C38F0(sub_87800(prop->roomNum, 1), (Wall **)sub_87840(prop->roomNum, 1),
        g_roomObjs[prop->roomNum]->obj->shownParts, &prop->pos, 0.0f, 0);

    prop->unk218 = ground;
    prop->unk0B8 -= dt * 9.8f;
    {
        Vec3 way;

        way.x = prop->unk0B4 * dt;
        way.y = prop->unk0B8 * dt;
        way.z = prop->unk0BC * dt;
        prop->pos.x += way.x;
        prop->pos.y += way.y;
        prop->pos.z += way.z;
    }
    return ground;
}

/* where a prop is that hangs on another one. A guess that this was a macro: with the three sums written out 13 instructions of propFall differ,
   which the compiler writes in further down in 0x22F400 (0x22F5F3 to 0x22F667) */
#define HANGS_AT(prop, axis) ((prop)->unk248.axis + (prop)->parent->prop->pos.axis)

/* mode 11: the characters let go of what they carry, which breaks when it reaches the ground */
void sub_22F400(void)
{
    int i;
    Prop *spinning;

    if (!dword_75C978) {
        for (i = g_numPlayers; i < dword_74C37C; i++) {
            dword_75C978 = 1;
            if (dword_7A3580[i]->state != 10)
                dword_7A3580[i]->nextState = 10;
        }
    }
    for (i = g_numPlayers; i < dword_74C37C; i++) {
        Chr *chr = dword_7A3580[i];

        if (chr) {
            Prop *prop = propFindByName(chr->index + 'BTL0');

            if (sub_174E0(chr, 1) && prop && prop->parent) {
                prop->pos.x = HANGS_AT(prop, x);
                prop->pos.y = HANGS_AT(prop, y);
                prop->pos.z = HANGS_AT(prop, z);
                prop->parent = 0;
                prop->unk128 = 0;
                prop->node = -1;
                prop->unk0C0 = 0.0f;
                prop->heading = 0.0f;
                prop->unk0C8 = 0.0f;
                prop->unk032 = 2;
                prop->flags &= ~0x40000000;
                prop->state = 1;
            }
        }
    }
    for (i = 0; i < 5; i++) {
        Prop *prop = propFindByName(i + 'BTL1');

        if (prop && prop->state == 1) {
            float dt = (1.0f / dword_4E8CEC) * dword_4E794C;
            float ground = propFall(prop, dt);
            float bottom = prop->pos.y - prop->unk1C0.y;

            if (ground >= bottom || bottom <= 0.0f) {
                Damage hit;

                sub_B91F0(&hit);
                hit.target = prop;
                hit.amount = 5.0f;
                hit.attacker = dword_7B0C7C->prop;
                if (prop->onHit)
                    prop->onHit(&hit);
            }
        }
    }
    spinning = propFindByName('SPIN');
    if (spinning)
        spinning->heading -= (1.0f / dword_4E8CEC) * dword_4E7940 * 200.0f;
}

/* mode 10: what fell reaches the ground, and characters start where the player walks */
void sub_22FA00(void)
{
    float dt = (1.0f / dword_4E8CEC) * dword_4E794C;
    Chr *chr = g_players[0].prop->chr;
    int i;

    for (i = 0; i < 10; i++) {
        Prop *prop = dword_78CEA0[i];

        if (prop) {
            if (propFall(prop, dt) >= prop->pos.y) {
                Damage hit;

                sub_B91F0(&hit);
                hit.amount = 1.0f;
                hit.target = prop;
                hit.attacker = 0;
                sub_22F710(&hit);
                dword_78CEA0[i] = 0;
            }
        }
    }
    if (chr->node == sub_9CC40(1172) || chr->node == sub_9CC40(1159))
        sub_22F8D0(1);
    if (chr->node == sub_9CC40(1011) || chr->node == sub_9CC40(1104))
        sub_22F8D0(3);
    if (chr->node == sub_9CC40(1153))
        sub_22F8D0(2);
    if (chr->node == sub_9CC40(1095) || chr->node == sub_9CC40(1103) || chr->node == sub_9CC40(1089))
        sub_22F8D0(4);
    S32(g_players, 0xF78) = 0;
}

/* tell how many points the pins of a throw gave */
void sub_22FC50(void)
{
    int points = sub_22B8B0();
    int gained = points - dword_75CC98->unk10;
    char *after = "";
    char *before = "";

    if (gained) {
        if (gained >= 500) {
            SoundRequest sound;

            sub_45390(&sound);
            sound.id = 3455;
            sub_45820(&sound);
            after = "!";
            before = g_language == 4 ? "\xA1" : "";
        } else if (gained > 0) {
            SoundRequest sound;

            sub_45390(&sound);
            sound.id = 3454;
            sub_45820(&sound);
        }
        dword_75CC98->unk10 = points;
        sub_12D350(dword_7B0C7C->controller, 11, strFormat("%s%s%d%s", gained >= 0 ? "+" : "", before, gained, after), 0.0f);
    }
}

ModeGoal *sub_230530(int mode)
{
    ModeDef *def = modeDef(mode);
    int i;
    for (i = 0; i < def->numGoals; i++) {
        ModeGoal *goal = &def->goals[i];
        if (goal->flags & 0x80)
            return goal;
    }
    return 0;
}

ModeGoal *sub_230570(int mode)
{
    ModeDef *def = modeDef(mode);
    int i;
    for (i = 0; i < def->numGoals; i++) {
        ModeGoal *goal = &def->goals[i];
        if (goal->flags & 0x100)
            return goal;
    }
    return 0;
}

#define GOAL_AMOUNT(goal) ((goal)->type == 0 || (goal)->type == 1 ? (goal)->amount * dword_4E8CEC : (goal)->amount)

/* the time that is left, in ticks. -1 when the mode has no limit */
int sub_2305B0(void)
{
    ModeDef *def = modeDef(dword_7DE470);
    int i;

    if (!(def->flags & 1)) {
        for (i = 0; i < def->numGoals; i++) {
            ModeGoal *goal = &def->goals[i];

            if (goal->type == 0 && (goal->flags & 0x41)) {
                int left = GOAL_AMOUNT(goal) - dword_75C368[dword_7B0C7C->controller];

                if (left < 0)
                    left = 0;
                return left;
            }
        }
    }
    return -1;
}

int sub_230630(void)
{
    if (modeDef(dword_7DE470)->flags & 1)
        return dword_75C368[dword_7B0C7C->controller];
    return -1;
}

int sub_230670(void)
{
    ModeDef *def = modeDef(dword_7DE470);
    int n = 0;
    while (def->items[n].id != -1)
        n++;
    return n;
}

/* the text of a goal of a mode, together with the goal with flag 4 when that is of another kind. 0 when there is none */
char *sub_2306B0(int mode, int which)
{
    ModeDef *def = modeDef(mode);
    ModeGoal *other = 0;
    int i;

    for (i = 0; i < def->numGoals; i++) {
        if (def->goals[i].flags & 4)
            other = &def->goals[i];
    }
    for (i = 0; i < def->numGoals; i++) {
        ModeGoal *goal = &def->goals[i];

        if ((unsigned short)goal->flags & dword_510774[which]) {
            char text[256], otherText[256], both[256];
            int amount = GOAL_AMOUNT(goal);

            if (other && goal->unk02 != other->unk02) {
                int join = (goal->unk02 == 2) + 1073;

                sub_22CB70(otherText, GOAL_AMOUNT(other), other->unk02);
                sub_22CB70(text, amount, goal->unk02);
                sprintf(both, "%s %s %s", otherText, sub_3D7B0(join), text);
                return strFormat("%s", both);
            }
            sub_22CB70(text, amount, goal->unk02);
            if (goal->param == -3)
                return strFormat("%s %s", text, sub_3D7B0(1742));
            return strFormat("%s", text);
        }
    }
    return 0;
}

/* say that ten seconds are left */
void sub_230850(void)
{
    ModeDef *def = modeDef(dword_7DE470);
    int i;
    for (i = 0; i < def->numGoals; i++) {
        ModeGoal *goal = &def->goals[i];
        if (goal->type == 0 && (goal->flags & 1)
            && goal->amount * dword_4E8CEC - dword_75C368[dword_7B0C7C->controller] < dword_4E8CEC * 10
            && !(dword_7DE45C & 2)) {
            SoundRequest request;
            sub_12D350(0, 3, sub_3D7B0(3739), 0);
            sub_45390(&request);
            request.id = 3402;
            sub_45820(&request);
            dword_7DE45C |= 2;
        }
    }
}

/* does a goal hold now? With param -1 for one of all characters, -2 for one player, -3 against everybody of another team */
static __forceinline int goalMet(ModeGoal *goal)
{
    int met = 0;
    int i;

    if (goal->type != 10 && goal->type != 9 && goal->param == -3) {
        int team = g_chrs[0].team;
        int mine = sub_22D570(goal->type, 0);

        for (i = 0; i < g_numPlayers + dword_7A2958; i++) {
            if (g_chrs[i].team != team) {
                int other = sub_22D570(goal->type, i);

                if (goalCompare(mine, other + GOAL_AMOUNT(goal), goal->compare))
                    met = 1;
            }
        }
    } else if (goal->type != 10 && goal->type != 9 && goal->param == -1) {
        for (i = 0; i < g_numPlayers + dword_7A2958; i++) {
            int value = sub_22D570(goal->type, i);

            if (goalCompare(value, GOAL_AMOUNT(goal), goal->compare))
                met = 1;
        }
    } else if (goal->type != 10 && goal->type != 9 && goal->param == -2) {
        for (i = 0; i < g_numPlayers; i++) {
            int value = sub_22D570(goal->type, i);

            if (goalCompare(value, GOAL_AMOUNT(goal), goal->compare))
                met = 1;
        }
    } else {
        int value = sub_22D570(goal->type, goal->param);

        met = goalCompare(value, GOAL_AMOUNT(goal), goal->compare);
    }
    return met;
}

/* the value of a goal; for one that looks at several characters the first player's */
static __forceinline int goalValue(ModeGoal *goal)
{
    int param = goal->param;

    if (goal->type != 10 && goal->type != 9 && (param == -1 || param == -2 || param == -3))
        param = 0;
    return sub_22D570(goal->type, param);
}

/* how well the mode would be done if it ended now: a bit of dword_7DE45C, 0 when it is lost */
int sub_230920(void)
{
    ModeDef *def = modeDef(dword_7DE470);
    int first = 1, second = 1, third = 1, fourth = 0;
    int i;

    for (i = 0; i < def->numGoals; i++) {
        if (def->goals[i].flags & 0x20) {
            fourth = 1;
            break;
        }
    }
    for (i = 0; i < def->numGoals; i++) {
        ModeGoal *goal = &def->goals[i];
        int met = goalMet(goal);

        if ((goal->flags & 2) && !met) {
            first = 0;
            second = 0;
            third = 0;
            fourth = 0;
        }
        if ((goal->flags & 4) && !met)
            first = 0;
        if ((goal->flags & 8) && !met)
            second = 0;
        if ((goal->flags & 0x10) && !met)
            third = 0;
        if ((goal->flags & 0x20) && !met)
            fourth = 0;
        if ((goal->flags & 0x80) || (goal->flags & 0x100)) {
            int value = goalValue(goal);

            if (goal->flags & 0x80)
                dword_75C984 = value;
            if (goal->flags & 0x100)
                dword_75C974 = value;
        }
    }
    if (first) {
        if (fourth)
            return 0x800000;
        if (third)
            return 0x400000;
        return second ? 0x200000 : 0x100000;
    }
    return 0;
}

int sub_230CC0(int mode)
{
    return modeDef(mode)->unk14;
}

/* mode 16, every tick: things that fell, the points of the last shots, and the next ones that carry something */
void sub_230CE0(void)
{
    float dt = (1.0f / dword_4E8CEC) * dword_4E794C;
    int points, i;

    for (i = 0; i < 10; i++) {
        Prop *prop = (Prop *)dword_75CC94->unk68[i];

        if (prop) {
            if (propFall(prop, dt) >= prop->pos.y - prop->unk1C0.y) {
                Damage hit;

                sub_B91F0(&hit);
                hit.amount = 1.0f;
                hit.target = prop;
                hit.attacker = 0;
                sub_22AAC0(&hit);
                dword_75CC94->unk68[i] = 0;
            }
        }
    }
    dword_75CC94->unk28 += dword_75CC94->numHit;
    points = dword_75CC94->numHit * 50;
    if (dword_75CC94->numQuick && dword_75CC94->numHit)
        points += dword_75CC94->numQuick * 100;
    points -= dword_75CC94->numShot * 75;
    points = MIN(points, 500) * 2;
    dword_75CC94->numHit = 0;
    dword_75CC94->numShot = 0;
    if (points) {
        sub_13BF40(&dword_75CC94->lastPos, points);
        dword_75C984 += points;
    }
    if (dword_75CC94->quick > 0.0f) {
        dword_75CC94->quick -= dt;
        if (dword_75CC94->quick <= 0.0f) {
            dword_75CC94->quick = 0.0f;
            dword_75CC94->numQuick = 0;
        }
    }
    if (sub_2305B0() > 5) {
        dword_75CC94->untilNext -= dt;
        if (dword_75CC94->untilNext <= 0.0f) {
            sub_22AE00();
            dword_75C158++;
            dword_75CC94->untilNext = dword_75CC94->unk3C;
            if (dword_75CC94->unk3C > 2.0f)
                dword_75CC94->unk3C -= dt * 6.0f;
        }
    } else if (sub_2305B0() < dword_4E8CEC / 2) {
        for (i = 0; i < 10; i++) {
            Prop *prop = dword_75CC94->carried[i];

            if (prop && (prop->flags & 1) && prop->unk20C)
                sub_22AC30(prop->unk20C, prop);
        }
    }
}

#define RANDOM() (syncRand() * 2.3283064e-10f)     /* 0 to 1 */
#define ROUNDED(x) ((unsigned int)((x) + 0.5f))

/* mode 20: throw a target with one of its animations; the last one, with less than 30 seconds left, is a special one */
void sub_230F80(void)
{
    Vec3 pos, rot;
    unsigned int anim, model;
    Prop *prop;
    float m[16];

    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = 0.0f;
    rot.x = 0.0f;
    rot.y = 0.0f;
    rot.z = 0.0f;
    anim = ROUNDED(RANDOM() * 5.0f);
    model = ROUNDED(RANDOM());
    if (sub_2305B0() / dword_4E8CEC < 30 && !dword_75C97C) {
        prop = sub_A6EC0(0x80, 251, &pos, &rot, 0, 0);
        sub_1E8FF0(prop, 0);
        dword_75C97C = 1;
    } else {
        prop = sub_A6EC0(0x80, dword_51034C[model], &pos, &rot, 0, 0);
    }
    if (!prop->handler[2] && !propHasHandler(prop->kind, 2))
        sub_A5CE0(prop, 2, sub_5F430);
    sub_A5CE0(prop, 3, sub_1E1EE0);
    sub_966E0(prop->obj, dword_510334[anim], 0.7f);
    sub_5F260(&prop->obj->slot[0], m);
    {
        Vec3  box[2];
        float x = prop->centre.x + m[12];
        float y = prop->centre.y + m[13];
        float z = prop->centre.z + m[14];

        box[1].x = x + prop->unk1C0.x;
        x -= prop->unk1C0.x;
        box[1].y = y + prop->unk1C0.y;
        y -= prop->unk1C0.y;
        box[1].z = z + prop->unk1C0.z;
        z -= prop->unk1C0.z;
        box[0].x = x;
        box[0].y = y;
        box[0].z = z;
        prop->numRooms = bgFindRooms(0, box, prop->rooms, 10);
    }
    if (prop->numRooms) {
        prop->roomNum = prop->rooms[0];
    } else {
        prop->roomNum = sub_C3C50((Vec3 *)&m[12], 0.1f, 0.1f);
        prop->flags |= 0x40000000;
    }
    prop->flags |= 0x40000000;
    prop->roomNum = 213;
    prop->flags018 |= 2;
    sub_240360('PLNE', prop);
}

void sub_2311F0(void)
{
    dword_75C970 += dword_4E7944;
    if (dword_75C970 > dword_4E8CEC * 5) {
        sub_230F80();
        dword_75C970 = 0;
    }
}

/* compare the second value of the mode with the best one: 3 it is better, 1 it is not */
int sub_231220(void)
{
    if (!(modeDef(dword_7DE470)->flags & 8) || (dword_7DE45C & 0xC00000)) {
        Score *best = sub_69930(0, dword_7DE470);
        ModeGoal *goal = sub_230570(dword_7DE470);

        if (goal) {
            int value = dword_75C974;
            int old = best->unk08;

            if (goal->unk02 == 2)
                value = (int)(dword_4E8CEC != 60 ? value * 960.0f : value * 800.0f);
            if (!best->unk10)
                return 3;
            switch (sub_230570(dword_7DE470)->compare) {
            case 0:
            case 1:
                if (value < old)
                    return 3;
                break;
            case 2:
                if (value == old)
                    return 3;
                break;
            case 3:
            case 4:
            case 5:
                if (value > old)
                    return 3;
                break;
            }
        }
    }
    return 1;
}

/* is the result a record? 0 no, 1 by the first value, 2 by the second one, 3 by both */
int sub_231310(void)
{
    Score *best = sub_69930(0, dword_7DE470);

    if (dword_7DE45C & 0x8000) {
        int points = dword_75C984;
        int old, result, compare;
        ModeGoal *goal;

        if (!best->unk00)
            return sub_231220();
        old = best->unk04;
        goal = sub_230530(dword_7DE470);
        compare = goal->compare;
        if (goal->unk02 == 2)
            old = (int)(dword_4E8CEC != 60 ? old * 0.0010416667f : old * 0.00125f);
        switch (compare) {
        case 0:
        case 1:
            if (points < old)
                return sub_231220();
            break;
        case 2:
            if (points == old) {
                result = sub_231220();
                if (result == 1)
                    return 0;
                if (result == 3)
                    return 2;
                return result;
            }
            break;
        case 5:
            result = sub_231220();
            if (result == 1) {
                if (best->unk00 > 0)
                    return 0;
            } else if (result == 3) {
                if (best->unk00 > 0)
                    return 2;
            }
            return result;
        case 4:
            if (points >= old) {
                result = sub_231220();
                if (result == 1) {
                    if (points == old)
                        return 0;
                } else if (result == 3) {
                    if (points == old)
                        return 2;
                }
                return result;
            }
            break;
        case 3:
            if (points > old)
                return sub_231220();
            break;
        }
    }
    return 0;
}

static __inline ModeGoal *goalOf(int mode, int flag)
{
    ModeDef *def = modeDef(mode);
    int i;

    for (i = 0; i < def->numGoals; i++) {
        ModeGoal *goal = &def->goals[i];

        if (goal->flags & flag)
            return goal;
    }
    return 0;
}

/* a first value of a mode as text */
char *sub_231430(int mode, int value)
{
    char text[256];

    sub_22CB70(text, value, goalOf(mode, 0x80)->unk02);
    return strFormat("%s", text);
}

/* a second value of a mode as text */
char *sub_2314A0(int mode, int value)
{
    char text[256];

    sub_22CB70(text, value, goalOf(mode, 0x100)->unk02);
    return strFormat("%s", text);
}

/* the texts under the result: the player's own value */
void sub_231560(void)
{
    int record = sub_231310();
    int mode = dword_7DE470;
    ModeGoal *goal = goalOf(mode, 0x80);

    byte_75C988[0] = 0;
    byte_75CA88[dword_7B0C7C->controller][0] = 0;
    if (record == 2)
        goal = sub_230570(mode);
    if (goal->type == 1)
        sub_65040(byte_75CA88[dword_7B0C7C->controller], dword_75C984);
    else if (goal->unk02 == 2)
        sub_65040(byte_75CA88[dword_7B0C7C->controller], dword_75C368[dword_7B0C7C->controller]);
    else
        strcpy(byte_75CA88[dword_7B0C7C->controller], sub_231430(mode, dword_75C984));
}

/* the same from what the mode has written, or with "score" (text 3737) */
void sub_231650(void)
{
    byte_75C988[0] = 0;
    byte_75CA88[dword_7B0C7C->controller][0] = 0;
    byte_75C160[dword_7B0C7C->controller][0] = 0;
    if (dword_7DE470 >= 9 && (dword_7DE470 <= 14 || dword_7DE470 == 17)) {
        strcpy(byte_75C988, unk_75C770[1]);
        strcpy(byte_75CA88[dword_7B0C7C->controller], byte_75C370[dword_7B0C7C->controller][1]);
    }
    if (!byte_75C160[dword_7B0C7C->controller][0] && !byte_75C988[0] && !byte_75CA88[dword_7B0C7C->controller][0]) {
        strcpy(byte_75C988, sub_3D7B0(3737));
        strcpy(byte_75CA88[dword_7B0C7C->controller], sub_231430(dword_7DE470, dword_75C984));
    }
}

/* the best result of a mode as text */
char *sub_231FB0(int mode)
{
    Score *best = sub_69930(0, mode);
    int value = best->unk04;
    char *text;
    ModeGoal *second;

    if (goalOf(mode, 0x80)->unk02 == 2)
        value = (int)(dword_4E8CEC != 60 ? value * 0.0010416667f : value * 0.00125f);
    text = sub_231430(mode, value);
    second = goalOf(mode, 0x100);
    if (second) {
        char first[128], other[128];
        int value2 = best->unk08;

        strcpy(first, text);
        if (second->unk02 == 2)
            value2 = (int)(dword_4E8CEC != 60 ? value2 * 0.0010416667f : value2 * 0.00125f);
        strcpy(other, sub_2314A0(mode, value2));
        return strFormat("%s %s", other, first);
    }
    return text;
}

/* the same as a number, 0 to 4 */
int sub_231510(void)
{
    int result = 0;
    int medal = sub_230920();

    if (medal) {
        if (medal == 0x100000)
            result = 1;
        else if (medal == 0x200000)
            result = 2;
        else if (medal == 0x400000)
            result = 3;
        else if (medal == 0x800000)
            result = 4;
    }
    return result;
}

/* the mode, every tick: is it won or lost? */
void sub_231A20(void)
{
    ModeDef *def = modeDef(dword_7DE470);
    int first = 1, second = 1, third = 1, fourth = 0;
    int needed = 0;
    unsigned int any = 0;
    int timeUp = 0;
    int isTime = 0;
    int i;

    sub_22D170();
    for (i = 0; i < def->numGoals; i++) {
        if (def->goals[i].flags & 0x20)
            fourth = 1;
    }
    for (i = 0; i < def->numGoals; i++) {
        ModeGoal *goal = &def->goals[i];
        unsigned int met = goalMet(goal);
        short flags = goal->flags;

        if ((flags & 2) && !met) {
            first = 0;
            second = 0;
            third = 0;
            fourth = 0;
        }
        if ((flags & 4) && !met)
            first = 0;
        if ((flags & 8) && !met)
            second = 0;
        if ((flags & 0x10) && !met)
            third = 0;
        if ((flags & 0x20) && !met)
            fourth = 0;
        if ((flags & 0x80) || (flags & 0x100)) {
            int value = goalValue(goal);

            flags = goal->flags;
            if (flags & 0x80) {
                dword_75C984 = value;
                if (goal->unk02 == 2)
                    isTime = 1;
            }
            if (flags & 0x100)
                dword_75C974 = value;
        }
        if ((flags & 1) && met) {
            if (goal->type == 0)
                timeUp = 1;
            goto lost;
        }
        if (flags & 0x40) {
            needed = 1;
            any = MAX(any, met);
        }
    }
    if (first) {
        if (!needed || any) {
            if (def->flags & 4)
                sub_66E90();
            else
                sub_12D350(0, dword_7DE470 == 19 || dword_7DE470 == 17 ? 11 : 4, sub_3D7B0(1760), 0.0f);
            dword_7DE45C |= 0x108000;
            if (second)
                dword_7DE45C |= 0x200000;
            if (third)
                dword_7DE45C |= 0x400000;
            if (fourth)
                dword_7DE45C |= 0x800000;
            sub_231560();
            sub_66FC0();
            sub_425E0();
            if (isTime) {
                dword_75C984 = (int)(dword_4E8CEC != 60 ? dword_75C984 * 960.0f : dword_75C984 * 800.0f);
                S32(sub_69E60(), 0x130) = dword_75C984 / 800;
            } else {
                S32(sub_69E60(), 0x130) = dword_75C984;
            }
            return;
        }
    } else if (any) {
        goto lost;
    }
    sub_230850();
    return;
lost:
    sub_231650();
    if (timeUp) {
        if (def->flags & 4)
            sub_66E90();
        else
            sub_12D350(0, 4, sub_3D7B0(6170), 0.0f);
        dword_7DE45C |= 0x20000;
    } else {
        if (def->flags & 4)
            sub_66E90();
        else
            sub_12D350(0, dword_7DE470 == 19 || dword_7DE470 == 17 ? 11 : 4, sub_3D7B0(6168), 0.0f);
    }
    if (sub_69E60()) {
        S32(sub_69E60(), 0x0C) = 0;
        S32(sub_69E60(), 0x130) = 0;
    }
    dword_7DE45C |= 0x10000;
    sub_66FC0();
}

/* is the player outside of the place */
static int sub_228BA0(int place)
{
    switch (place) {
    case 0:
        if (dword_7B0C7C->unk0AC > dword_50E030[0].pos.y)
            return 1;
        if (dword_7B0C7C->unkF54 != 1 && dword_7B0C7C->unkF54 != 2)
            return 1;
        break;
    case 1:
        if (dword_7B0C7C->unk0AC > dword_50E030[1].pos.y)
            return 1;
        return dword_7B0C7C->unkF54 != 16;
    case 2:
        if (dword_7B0C7C->unk0AC > dword_50E030[2].pos.y)
            return 1;
        return 0;
    }
    return 0;
}

static __inline void soundPlayId(int id)
{
    SoundRequest sound;

    sub_45390(&sound);
    sound.id = id;
    sub_45820(&sound);
}

/* modes 0 to 2: waves of attackers */
void sub_22E090(void)
{
    switch (dword_7DE470) {
    case 0:
        dword_75CC88->place = 0;
        if (!dword_75CC88->started) {
            sub_249940(1);
            sub_249940(2);
            sub_24A170(2);
            sub_24A130();
            dword_75CC88->started = 1;
        }
        break;
    case 1:
        dword_75CC88->place = 1;
        break;
    case 2:
        dword_75CC88->unk3C += dword_4E7944;
        if (dword_75CC88->unk3C > dword_4E8CEC / 2) {
            if (dword_75CC88->comboPoints) {
                dword_75CC88->score += dword_75CC88->comboPoints;
                dword_75CC88->unk06 += dword_75CC88->comboPoints;
                if (dword_75CC88->combo >= 2) {
                    int best = (int)challengeStatGet(2, dword_7B0C7C->num);

                    sub_12D350(dword_7B0C7C->controller, 1, strFormat(sub_3D7B0(1735), dword_75CC88->combo), 0.0f);
                    challengeStatAdd(1, dword_7B0C7C->num, 1.0f);
                    if (best < dword_75CC88->combo)
                        challengeStatSet(2, dword_7B0C7C->num, (float)dword_75CC88->combo);
                }
                dword_75CC88->comboPoints = 0;
                dword_75CC88->last = 0;
                dword_75CC88->combo = 0;
            }
        }
        dword_75CC88->place = 2;
        break;
    }
    if (dword_75CC88->step == 0) {
        dword_75CC88->wave = 0;
        dword_75CC88->goal = dword_50E030[dword_75CC88->place].steps[0].goal;
        dword_75CC88->unk2C = (int)dword_50E030[dword_75CC88->place].steps[0].unk04;
        dword_75CC88->limit = dword_50E030[dword_75CC88->place].steps[0].limit;
    }
    dword_75CC88->time += dword_4E7944;
    if (dword_75CC88->unk10 != 0.0f)
        dword_75CC88->unk10 -= dword_4E794C / (float)dword_4E8CEC;
    if (dword_75CC88->health == 0.0f)
        dword_75CC88->health = dword_7B0C7C->prop->health;
    if (dword_75CC88->unk0A == dword_75CC88->goal && dword_75CC88->unk0C == 0 && dword_75CC88->told == 0 && !sub_24C6A0()) {
        int unhurt = 0;

        sub_12D350(dword_7B0C7C->controller, 1, strFormat(sub_3D7B0(1755), dword_75CC88->wave + 1), 0.0f);
        if (dword_7DE470 == 1) {
            int time = dword_75CC88->time;
            int bonus = (dword_75CC88->limit * dword_4E8CEC - time) / dword_4E8CEC;

            dword_75CC88->unk06 = dword_75CC88->goal * 100;
            bonus *= 100;
            if (time < dword_75CC88->limit * dword_4E8CEC)
                dword_75CC88->unk06 += bonus;
            sub_13D090(dword_75CC88->goal * 100, bonus, dword_75CC88->limit * dword_4E8CEC, time, 4, 0);
        } else {
            if (dword_7B0C7C->prop->health == dword_75CC88->health) {
                unhurt = 1;
                dword_75CC88->unk06 *= 2;
                sub_21780(3428);
            }
            sub_13D150(dword_75CC88->unk06, unhurt, 0);
        }
        dword_75CC88->told = 1;
    }
    if (dword_75CC88->unk0A == dword_75CC88->goal && dword_75CC88->unk0C == 0 && sub_13DCD0() && dword_75CC88->told && !sub_24C6A0()) {
        if (dword_75CC88->step + 1 < dword_50E030[dword_75CC88->place].numSteps) {
            dword_75CC88->step++;
            dword_75CC88->wave++;
            dword_75CC88->goal = dword_50E030[dword_75CC88->place].steps[dword_75CC88->step].goal;
            dword_75CC88->unk2C = (int)dword_50E030[dword_75CC88->place].steps[dword_75CC88->step].unk04;
            dword_75CC88->limit = dword_50E030[dword_75CC88->place].steps[dword_75CC88->step].limit;
        } else {
            dword_75CC88->goal += 7;
            dword_75CC88->wave++;
            dword_75CC88->unk2C = (int)((float)dword_75CC88->unk2C - 0.1f);
            dword_75CC88->unk2C = (int)MAX(1.0f, (float)dword_75CC88->unk2C);
            dword_75CC88->limit = (int)((float)dword_75CC88->limit + 10.0f);
        }
        sub_12D350(dword_7B0C7C->controller, 1, strFormat(sub_3D7B0(1756), dword_75CC88->wave + 1), 0.0f);
        sub_21780(3433);
        dword_75CC88->health = dword_7B0C7C->prop->health;
        dword_75CC88->score += dword_75CC88->unk06;
        dword_75CC88->unk0A = 0;
        dword_75CC88->unk1C = 0;
        dword_75CC88->unk06 = 0;
        dword_75CC88->time = 0;
        dword_75CC88->told = 0;
        dword_75CC88->unk0B = 0;
    }
    if (sub_228BA0(dword_75CC88->place)) {
        if (dword_50E078 % dword_4E8CEC == 0) {
            sub_12D350(dword_7B0C7C->controller, 2, strFormat(sub_3D7B0(1757), dword_50E078 / dword_4E8CEC), 0.0f);
            soundPlayId(3402);
        }
        dword_50E078 -= dword_4E7944;
        if (dword_50E078 == 0)
            sub_BD090(dword_7B0C7C->prop);
    } else {
        dword_50E078 = dword_4E8CEC * 3;
    }
    if (dword_7DE470 == 0)
        sub_24ABA0();
}

/* modes 3 to 5: things that move to and fro */
void sub_22E7E0(void)
{
    int i;

    for (i = 0; i < dword_75CC8C->count; i++) {
        GoalObject *object = &dword_75CC8C->objects[i];
        Prop *prop;

        if (object->unk20 == 0 && sub_2291E0(object)) {
            Vec3 rot;
            int model;

            rot.x = 0.0f;
            rot.y = 0.0f;
            rot.z = 0.0f;
            model = object->place->model;
            dword_75CC8C->unk08++;
            rot.y = object->heading;
            prop = propCreate(model, &object->pos, &rot, 0, 0);
            prop->flags |= 0x70;
            sub_966E0(prop->obj, 1, 0.0f);
            object->prop = prop;
            if (object->place->model == 241 || object->place->model == 243 || object->place->model == 244 || object->place->model == 246
                || object->place->model == 247 || object->place->model == 248)
                sub_9E720(prop, sub_22E6E0);
            else
                sub_9E720(prop, sub_22E5C0);
            sub_A5CE0(prop, 3, sub_229170);
            if (object->motion == 2)
                soundPlayAt(3439, &prop->pos);
            else
                soundPlayAt(3440, &prop->pos);
            object->unk20 = 1;
        }
        prop = object->prop;
        if (!prop)
            continue;
        object->time += dword_4E794C;
        switch (object->state) {
        case 0:
            if (sub_2290C0(object)) {
                object->next = 2;
                object->state = 1;
                break;
            }
            switch (object->motion) {
            case 1:
                object->prop->pos.x += (float)cos((360.0f - object->prop->heading) * 0.017453292f) * object->speed * dword_4E794C;
                object->prop->pos.z += (float)sin((360.0f - object->prop->heading) * 0.017453292f) * object->speed * dword_4E794C;
                break;
            case 2:
                object->prop->pos.y += object->speed * dword_4E794C;
                break;
            case 4:
            case 5: {
                float angle = prop->heading * 0.017453292f;
                Vec3 pos, edge, offset;
                float matrix[16];
                float step;
                Vec3 to;

                pos.x = prop->pos.x;
                pos.y = prop->pos.y;
                pos.z = prop->pos.z;
                if (object->motion == 5) {
                    if (object->speed >= 0.0f) {
                        edge.x = pos.x - (float)cos(angle) * 0.48f;
                        edge.z = pos.z + (float)sin(angle) * 0.48f;
                    } else {
                        edge.x = pos.x + (float)cos(angle) * 0.48f;
                        edge.z = pos.z - (float)sin(angle) * 0.48f;
                    }
                } else {
                    if (object->speed >= 0.0f) {
                        edge.x = pos.x + (float)cos(angle) * 0.48f;
                        edge.z = pos.z - (float)sin(angle) * 0.48f;
                    } else {
                        edge.x = pos.x - (float)cos(angle) * 0.48f;
                        edge.z = pos.z + (float)sin(angle) * 0.48f;
                    }
                }
                edge.y = pos.y;
                step = object->speed * dword_4E794C;
                offset.x = pos.x - edge.x;
                offset.y = 0.0f;
                offset.z = pos.z - edge.z;
                sub_153440(matrix, step);
                matTransformPoint(matrix, &offset);
                to.x = offset.x + edge.x;
                to.y = offset.y + edge.y;
                to.z = offset.z + edge.z;
                object->prop->pos.x = to.x;
                object->prop->pos.y = to.y;
                object->prop->pos.z = to.z;
                object->prop->heading += step * 57.295776f;
                break;
            }
            case 0:
                object->next = 2;
                object->state = 1;
                break;
            }
            break;
        case 1:
            if (object->waitStart <= 0.0f)
                object->waitStart = object->time;
            if (!(object->unk28 & 0x20)) {
                if (object->time - object->waitStart >= (object->next == 2 ? object->unk48 : object->unk4C))
                    object->state = object->next;
            } else {
                if (object->time - object->waitStart >= object->unk48)
                    object->state = 3;
            }
            break;
        case 2: {
            float dx, dy, dz;

            switch (object->motion) {
            case 1:
                object->prop->pos.x -= (float)cos((360.0f - object->prop->heading) * 0.017453292f) * object->speed * dword_4E794C;
                object->prop->pos.z -= (float)sin((360.0f - object->prop->heading) * 0.017453292f) * object->speed * dword_4E794C;
                break;
            case 2:
                object->prop->pos.y -= object->speed * dword_4E794C;
                break;
            case 4:
            case 5: {
                float angle = prop->heading * 0.017453292f;
                Vec3 pos, edge, offset;
                float matrix[16];
                float step;
                Vec3 to;

                pos.x = prop->pos.x;
                pos.y = prop->pos.y;
                pos.z = prop->pos.z;
                if (object->motion == 5) {
                    if (object->speed >= 0.0f) {
                        edge.x = pos.x - (float)cos(angle) * 0.48f;
                        edge.z = pos.z + (float)sin(angle) * 0.48f;
                    } else {
                        edge.x = pos.x + (float)cos(angle) * 0.48f;
                        edge.z = pos.z - (float)sin(angle) * 0.48f;
                    }
                } else {
                    if (object->speed >= 0.0f) {
                        edge.x = pos.x + (float)cos(angle) * 0.48f;
                        edge.z = pos.z - (float)sin(angle) * 0.48f;
                    } else {
                        edge.x = pos.x - (float)cos(angle) * 0.48f;
                        edge.z = pos.z + (float)sin(angle) * 0.48f;
                    }
                }
                step = -object->speed * dword_4E794C;
                edge.y = pos.y;
                offset.x = pos.x - edge.x;
                offset.y = 0.0f;
                offset.z = pos.z - edge.z;
                sub_153440(matrix, step);
                matTransformPoint(matrix, &offset);
                to.x = offset.x + edge.x;
                to.y = offset.y + edge.y;
                to.z = offset.z + edge.z;
                object->prop->pos.x = to.x;
                object->prop->pos.y = to.y;
                object->prop->pos.z = to.z;
                object->prop->heading += step * 57.295776f;
                break;
            }
            }
            dx = object->prop->pos.x - object->pos.x;
            dy = object->prop->pos.y - object->pos.y;
            dz = object->prop->pos.z - object->pos.z;
            if ((float)sqrt(dx * dx + dy * dy + dz * dz) < 0.01f) {
                object->prop->pos.x = object->pos.x;
                object->prop->pos.y = object->pos.y;
                object->prop->pos.z = object->pos.z;
                object->waitStart = 0.0f;
                object->next = 3;
                object->state = 1;
            }
            break;
        }
        case 3:
            switch (object->unk28 & 0x38) {
            case 8:
                object->state = 4;
                break;
            case 0x10:
                object->time = 0.0f;
                object->waitStart = 0.0f;
                object->state = 0;
                break;
            case 0x20:
                if (dword_7DE470 == 3 && object->special) {
                    object->unk14++;
                    if (object->unk14 == dword_4E8CEC / 2) {
                        object->unk14 = 0;
                        object->unk24 = MAX(0, object->unk24--);
                    }
                }
                break;
            }
            break;
        case 4:
            if (dword_7DE470 == 3) {
                if (!object->special && !object->unk1C) {
                    object->unk1C = 1;
                    dword_75CC8C->unk00 -= object->unk24;
                } else if (object->special && !object->unk1C) {
                    object->unk1C = 1;
                    dword_75CC8C->unk00 += object->unk24;
                }
            }
            if (object->prop) {
                object->prop->flags &= ~0x60;
                if (!object->prop->state) {
                    object->prop->state = 1;
                    object->prop->unk1A4 = (int)(dword_4E8CEC * 1.5f);
                } else {
                    object->prop->unk1A4 -= dword_4E7944;
                    if (object->prop->unk1A4 <= 0) {
                        propFree(object->prop);
                        object->prop = 0;
                    }
                }
            }
            break;
        }
    }
}

static __inline float wrap360(float angle)
{
    return angle - (float)floor(angle * (1.0f / 360.0f)) * 360.0f;
}

#define TO_FLOAT(x) ((float)(x))
#define RADIANS(d) ((float)(d) * 0.017453292f)

/* mode 17: aim the ball, choose how hard, let it roll.
   TO_FLOAT and RADIANS are guesses at the original's macros: written out, 0.25f is loaded in front of dir.x where the original loads it behind, two instructions at another place.
   spin is a guess too: the original multiplies by 64 and by 3.5 one after the other (0x23022B, 0x230231), which the compiler joins to one factor of 224 when both stand in one product */
void sub_22FD30(void)
{
    Player *player = g_players;
    Vec3 torque = { 0.0f, 0.0f, 0.0f };
    float power;
    int i;

    power = MAX(0.0f, MIN(1.0f, (dword_7A38A0[(int)(RADIANS(dword_75CC98->unk00) * 325.9493f + 0.5f) & 0x7FF] + 1.0f) * 0.5f));
    if (dword_4E8CEC == 50)
        power = power * 450.0f + 1000.0f;
    else
        power = power * 450.0f + 1360.0f;
    if (!dword_75CC98->unk6C)
        sub_22B450();
    if (!dword_75CC98->unk70) {
        for (i = g_numPlayers; i < dword_74C37C; i++) {
            Chr *chr = dword_7A3580[i];

            if (chr->type48 == 93) {
                Vec3 zero = { 0.0f, 0.0f, 0.0f };
                Prop *prop = propCreate(276, &zero, &zero, 0, 0);

                if (chr->state != 6)
                    chr->nextState = 6;
                prop->parent = chr->prop->obj;
                prop->node = chr->prop->obj->bones->hand[1];
                prop->unk134[3] = 76.0f;
                prop->unk134[4] = 87.0f;
                prop->unk134[5] = 3.0f;
            }
            dword_75CC98->unk70 = 1;
        }
    }
    if (g_gameFlags & 0x40000000)
        return;
    dword_75CC98->unk00 = (int)wrap360((float)dword_75CC98->unk00);
    dword_75CC98->unk04 = (int)wrap360((float)dword_75CC98->unk04);
    {
        char buttons = padGetButtons(dword_7B0C7C->num);

        if (dword_75CC98->unk08 && (buttons & 0x80)) {
            soundPlayId(3453);
            dword_75CC98->unk08++;
        }
    }
    if (dword_75CC98->laps < 3) {
        if (sub_1679A0(dword_75CC98->balls[dword_75CC98->laps]->body) && player->view && player->view->unk218 == 4
            && player->view->unk2AC == dword_75CC98->balls[dword_75CC98->laps]) {
            Vec3 start;
            PlayerView *view;

            start.x = 78.67f;
            start.y = 0.0f;
            start.z = 161.96f;
            sub_CBCF0(player->view, 0, player->prop);
            view = sub_C9F50();
            view->flags &= ~0x10000;
            dword_75CC98->laps++;
            if (dword_75CC98->laps < 3) {
                dword_75CC98->balls[dword_75CC98->laps]->flags |= 0x61;
                dword_75CC98->balls[dword_75CC98->laps]->pos.x = start.x;
                dword_75CC98->balls[dword_75CC98->laps]->pos.y = start.y;
                dword_75CC98->balls[dword_75CC98->laps]->pos.z = start.z;
                sub_167CA0(dword_75CC98->balls[dword_75CC98->laps]->body, &start.x);
            }
            dword_75CC98->unk08 = 1;
            sub_451F0(0);
            sub_22FC50();
            sub_C9C90();
            playerSetState(player, 0x20000);
            if (dword_75CC98->laps >= 3) {
                dword_75CC98->laps = 0;
                sub_22B9A0();
            }
        } else if (player->view && player->view->unk218 == 4 && player->view->unk2AC == dword_75CC98->balls[dword_75CC98->laps]) {
            sub_22B130(dword_75CC98->balls[dword_75CC98->laps]);
        }
        if (dword_75CC98->unk08 == 3) {
            Vec3 axis = { 1.0f, 0.0f, 0.0f };
            CameraDef *camera = sub_C6100('TGTC');
            Vec3 dir, force;
            float turn[4];
            float spin;
            PlayerView *view;

            dir.x = -0.36f;
            dir.y = 0.01f;
            dir.z = -0.93f;
            dword_75CC98->marker->flags &= ~1;
            dword_75CC98->unk08 = 0;
            sub_451F0((int)&dword_75CC98->balls[dword_75CC98->laps]->pos);
            sub_BA700(93, 0, 1.0f, sub_A5A60(dword_75CC98->balls[dword_75CC98->laps]));
            force.x = dword_75CC98->dir.x * power;
            force.y = dword_75CC98->dir.y * power;
            force.z = dword_75CC98->dir.z * power;
            spin = TO_FLOAT(sin(RADIANS(dword_75CC98->unk04))) * 64.0f;
            torque.y = -(spin * 3.5f);
            quatFromAxisAngle(turn, &axis.x, 1.50707f);
            quatRotateVec(turn, &force.x, &dir.x);
            dir.x *= 0.25f;
            dir.y *= 0.25f;
            dir.z *= 0.25f;
            sub_16C6A0(dword_75CC98->balls[dword_75CC98->laps]->body, &torque.x);
            sub_16C630(dword_75CC98->balls[dword_75CC98->laps]->body, &force.x);
            sub_CB450(player->view, camera, dword_75CC98->balls[dword_75CC98->laps]);
            sub_CCA90(&dword_75CC98->camera, dword_75CC98->balls[dword_75CC98->laps]);
            view = sub_C9F50();
            view->unk2AC = dword_75CC98->balls[dword_75CC98->laps];
            sub_CEED0(&dword_75CC98->camera, 60.0f);
            sub_CB2E0(view, &dword_75CC98->balls[dword_75CC98->laps]->pos, dword_75CC98->balls[dword_75CC98->laps]->roomNum);
            dword_75CC98->ballPos.x = dword_75CC98->balls[dword_75CC98->laps]->pos.x;
            dword_75CC98->ballPos.y = dword_75CC98->balls[dword_75CC98->laps]->pos.y;
            dword_75CC98->ballPos.z = dword_75CC98->balls[dword_75CC98->laps]->pos.z;
            playerSetState(player, 0x20000);
        }
        if (dword_75CC98->unk08 == 1)
            dword_75CC98->unk00 += 4;
        if (dword_75CC98->unk08 == 2) {
            PathNode *node = sub_9CCA0(g_pathNodes[dword_7B0C7C->prop->chr->node].id);
            Vec3 dir;
            float matrix[16];

            dir.x = -0.36f;
            dir.y = 0.01f;
            dir.z = -0.93f;
            dword_75CC98->unk04 += 3;
            dword_75CC98->marker->flags |= 1;
            dword_75CC98->marker->heading = TO_FLOAT(sin(RADIANS(dword_75CC98->unk04))) * 20.0f + node->heading;
            dword_75CC98->angle = TO_FLOAT(sin(RADIANS(dword_75CC98->unk04))) * 20.0f;
            dword_75CC98->angle = sub_153F90(dword_75CC98->angle, -20.0f, 20.0f);
            sub_153440(matrix, RADIANS(dword_75CC98->angle));
            matRotateVec(matrix, &dir);
            dword_75CC98->dir.x = dir.x;
            dword_75CC98->dir.y = dir.y;
            dword_75CC98->dir.z = dir.z;
        }
    }
    dword_75CC98->ballPos.x = dword_75CC98->balls[dword_75CC98->laps]->pos.x;
    dword_75CC98->ballPos.y = dword_75CC98->balls[dword_75CC98->laps]->pos.y;
    dword_75CC98->ballPos.z = dword_75CC98->balls[dword_75CC98->laps]->pos.z;
}

/* the mode, every tick: its own function, and the result so far */
void sub_231760(void)
{
    switch (dword_7DE470) {
    case 0:
    case 1:
    case 2:
        dword_75C360[dword_7B0C7C->controller] = dword_75CC88->score;
        sub_22E090();
        break;
    case 3:
    case 4:
    case 5:
        dword_75C360[dword_7B0C7C->controller] = dword_75CC8C->unk00;
        sub_22E7E0();
        break;
    case 6:
    case 7:
    case 8: {
        GunState *state = dword_75CC90;

        if (state->secondStep) {
            int i;

            for (i = 0; i < g_numPlayers; i++)
                g_players[i].prop->flags &= ~0x61;
            if (g_players[0].prop)
                sub_247EF0(state->first.gun, g_players[0].prop);
            switch (dword_7DE470) {
            case 6: {
                SoundRequest sound;

                sub_45390(&sound);
                sound.id = 17;
                sub_45820(&sound);
                break;
            }
            case 8: {
                SoundRequest sound;

                sub_45390(&sound);
                sound.id = 24;
                sub_45820(&sound);
                break;
            }
            }
        }
        dword_75CC90->secondStep = 0;
        sub_22EFF0();
        break;
    }
    case 12:
    case 13:
    case 14:
        sub_22A090();
        break;
    case 11:
        sub_22F400();
        dword_75C360[dword_7B0C7C->controller] = sub_229C10();
        break;
    case 9:
        dword_75C360[dword_7B0C7C->controller] = sub_229CB0();
        break;
    case 10:
        dword_75C360[dword_7B0C7C->controller] = sub_229ED0();
        sub_22FA00();
        break;
    case 15:
        dword_75C360[dword_7B0C7C->controller] = dword_75CC94->left;
        sub_22A940();
        break;
    case 16:
        dword_75C360[dword_7B0C7C->controller] = dword_75C984;
        sub_230CE0();
        break;
    case 17:
        sub_22B8B0();
        sub_22FD30();
        break;
    case 18:
        dword_75C360[dword_7B0C7C->controller] = dword_75C984;
        sub_22C060();
        break;
    case 19:
        dword_75C360[dword_7B0C7C->controller] = dword_75C984;
        sub_22C640();
        break;
    case 20:
        dword_75C360[dword_7B0C7C->controller] = dword_75C984;
        sub_2311F0();
        break;
    default:
        dword_75C360[dword_7B0C7C->controller] = dword_75C984;
        break;
    }
    if (dword_7DE30C != 5 && g_huds[g_players[0].controller].weapon != 11 && !(g_gameFlags & 0x40000000))
        dword_75C368[dword_7B0C7C->controller] += dword_4E7944;
}
